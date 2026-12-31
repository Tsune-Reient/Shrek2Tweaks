#pragma once
#include <algorithm>
#include <cwctype>
#include <functional>
#include <string>
#include <vector>

// Line editing, history and completion for the console. No game or Windows types.
namespace shell {
using String=std::wstring;
struct Item { String text,note; };
enum Values { None, Maps, Tags, Classes }; // what the first argument names
struct Command {
    String name,usage,owner;
    std::vector<String> choices; // fixed first arguments
    Values values=None;
};
enum Key { Left, Right, WordLeft, WordRight, Home, End, Up, Down, Tab, BackTab,
           Backspace, Delete, KillWord, KillNext, KillStart, KillEnd, Yank, Enter, Escape };

inline bool same(const String& a,const String& b) {
    return a.size()==b.size() && std::equal(a.begin(),a.end(),b.begin(),
        [](wchar_t x,wchar_t y){ return std::towlower(x)==std::towlower(y); });
}
inline bool starts(const String& text,const String& prefix) {
    return text.size()>=prefix.size() && same(text.substr(0,prefix.size()),prefix);
}
inline bool contains(const String& text,const String& part) {
    return std::search(text.begin(),text.end(),part.begin(),part.end(),
        [](wchar_t x,wchar_t y){ return std::towlower(x)==std::towlower(y); })!=text.end();
}

struct Editor {
    static constexpr size_t limit=500;
    String line;
    size_t caret=0;
    std::vector<String> history; // oldest first
    std::vector<Item> items;     // completion list, empty when closed
    int pick=-1;
    std::vector<Command> commands; // sorted by name
    std::function<std::vector<Item>(Values)> arguments;

    const Command* find(const String& name) const {
        for(auto& c:commands) if(same(name,c.name)) return &c;
        return nullptr;
    }

    void set(const String& text) { line=text; caret=line.size(); reset(); }
    void insert(const String& text) {
        line.insert(caret,text);
        caret+=text.size();
        reset();
    }
    // The command containing the caret. A line may chain several with '|'.
    size_t commandStart() const {
        auto bar=caret ? line.rfind(L'|',caret-1) : String::npos;
        size_t i=bar==String::npos ? 0 : bar+1;
        while(i<caret && line[i]==L' ') ++i;
        return i;
    }
    size_t wordStart() const {
        size_t i=caret,first=commandStart();
        while(i>first && line[i-1]!=L' ') --i;
        return i;
    }
    String command() const {
        size_t from=commandStart();
        return line.substr(from,line.find_first_of(L" |",from)-from);
    }
    std::vector<Item> candidates() const {
        size_t from=commandStart(),word=wordStart();
        String typed=line.substr(word,caret-word);
        std::vector<Item> all,out;
        if(word==from) for(auto& c:commands) all.push_back({c.name,usage(c)});
        else {
            // Only the first argument has known values.
            String before=line.substr(from,word-from);
            auto space=before.find(L' ');
            auto c=before.find_first_not_of(L' ',space)==String::npos ? find(before.substr(0,space)) : nullptr;
            if(c && c->values && arguments) all=arguments(c->values);
            if(c) for(auto& choice:c->choices) all.push_back({choice,L""});
        }
        for(auto& i:all) if(starts(i.text,typed)) out.push_back(i);
        if(out.empty()) for(auto& i:all) if(contains(i.text,typed)) out.push_back(i);
        return out;
    }
    // Dimmed text after the caret; Right or End accepts it.
    String suggestion() const {
        if(line.empty() || caret!=line.size() || !items.empty()) return {};
        for(auto h=history.rbegin();h!=history.rend();++h)
            if(h->size()>line.size() && starts(*h,line)) return h->substr(line.size());
        size_t typed=caret-wordStart();
        if(typed) for(auto& i:candidates())
            if(i.text.size()>typed && starts(i.text,line.substr(caret-typed))) return i.text.substr(typed);
        return {};
    }
    // Expected arguments, shown after "command " and never inserted.
    String hint() const {
        if(caret!=line.size() || !caret || line.back()!=L' ' || !suggestion().empty()) return {};
        auto c=find(command());
        return c && line.find_first_not_of(L' ',commandStart()+command().size())==String::npos ? c->usage : L"";
    }
    void remember() {
        auto first=line.find_first_not_of(L' ');
        if(first==String::npos) return;
        history.erase(std::remove(history.begin(),history.end(),line),history.end());
        history.push_back(line);
        if(history.size()>limit) history.erase(history.begin());
    }
    // Enter and Escape return false when the game should run or close.
    bool key(Key k) {
        if(!items.empty()) {
            if(k==Tab || k==Down) { choose(1); return true; }
            if(k==BackTab || k==Up) { choose(-1); return true; }
            if(k==Escape) { replace(original); reset(); return true; }
            if(k==Enter && pick>=0) { reset(); return true; }
        }
        if(k==Up || k==Down) { search(k==Up); return true; }
        if(k==Tab || k==BackTab) { complete(); return true; }
        if(k==Enter || k==Escape) { reset(); return false; }
        String rest=suggestion();
        reset();
        switch(k) {
        case Left: if(caret) --caret; break;
        case Right: if(caret<line.size()) ++caret; else insert(rest); break;
        case WordLeft: caret=previousWord(); break;
        case WordRight:
            if(!rest.empty()) insert(rest.substr(0,nextWord(rest,0)));
            else caret=nextWord(line,caret);
            break;
        case Home: caret=0; break;
        case End: if(caret<line.size()) caret=line.size(); else insert(rest); break;
        case Backspace: if(caret) line.erase(--caret,1); break;
        case Delete: if(caret<line.size()) line.erase(caret,1); break;
        case KillWord: kill(previousWord(),caret); break;
        case KillNext: kill(caret,nextWord(line,caret)); break;
        case KillStart: kill(0,caret); break;
        case KillEnd: kill(caret,line.size()); break;
        case Yank: insert(killed); break;
        default: break;
        }
        return true;
    }

private:
    size_t from=0;        // word replaced by the completion list
    String original;
    int recalled=-1;      // history index while searching
    String query;
    String killed;        // last text removed by a Kill key
    void kill(size_t a,size_t b) {
        if(a==b) return;
        killed=line.substr(a,b-a);
        line.erase(a,b-a);
        caret=a;
    }
    static String usage(const Command& c) {
        return c.usage.empty() || c.owner.empty() ? c.usage+c.owner : c.usage+L"  "+c.owner;
    }
    void reset() { items.clear(); pick=-1; recalled=-1; }
    size_t previousWord() const {
        size_t i=caret;
        while(i && line[i-1]==L' ') --i;
        while(i && line[i-1]!=L' ') --i;
        return i;
    }
    static size_t nextWord(const String& s,size_t i) {
        while(i<s.size() && s[i]==L' ') ++i;
        while(i<s.size() && s[i]!=L' ') ++i;
        return i;
    }
    void replace(const String& word) {
        line.replace(from,caret-from,word);
        caret=from+word.size();
    }
    void choose(int step) {
        int n=int(items.size());
        pick=pick<0 ? (step>0?0:n-1) : (pick+step+n)%n;
        replace(items[pick].text);
    }
    void complete() {
        reset();
        auto found=candidates();
        if(found.empty()) return;
        from=wordStart();
        bool name=from==commandStart();
        if(found.size()==1) {
            replace(found[0].text);
            auto c=name ? find(found[0].text) : nullptr;
            if(c && !c->usage.empty() && caret==line.size()) insert(L" ");
            return;
        }
        String common=found[0].text,typed=line.substr(from,caret-from);
        for(auto& i:found) {
            size_t n=0;
            while(n<common.size() && n<i.text.size() && std::towlower(common[n])==std::towlower(i.text[n])) ++n;
            common.resize(n);
        }
        if(common.size()>typed.size() && starts(common,typed)) replace(common);
        original=line.substr(from,caret-from);
        items=std::move(found);
    }
    // Up and Down visit the entries containing what was typed.
    void search(bool older) {
        if(recalled<0) { query=line; recalled=int(history.size()); }
        int i=recalled+(older?-1:1);
        while(i>=0 && i<int(history.size()) && (!contains(history[i],query) || history[i]==line)) i+=older?-1:1;
        if(i<0) return;
        recalled=std::min(i,int(history.size()));
        line=recalled<int(history.size()) ? history[recalled] : query;
        caret=line.size();
    }
};
}

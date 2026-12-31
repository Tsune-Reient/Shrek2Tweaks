#pragma once
#include <algorithm>
#include <cwctype>
#include <functional>
#include <string>
#include <vector>

namespace shell {
using String=std::wstring;
struct Item {
    String text;
    String note;
};
enum Values { None, Maps, Tags, Classes };
struct Command {
    String name;
    String usage;
    String owner;
    std::vector<String> choices;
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
    std::vector<String> history;
    std::vector<Item> items;
    int pick=-1;
    std::vector<Command> commands;
    std::function<std::vector<Item>(Values)> arguments;

    const Command* find(const String& name) const {
        for(auto& command:commands) if(same(name,command.name)) return &command;
        return nullptr;
    }

    void set(const String& text) {
        line=text;
        caret=line.size();
        reset();
    }
    void insert(const String& text) {
        line.insert(caret,text);
        caret+=text.size();
        reset();
    }
    size_t commandStart() const {
        auto separator=caret ? line.rfind(L'|',caret-1) : String::npos;
        size_t start=separator==String::npos ? 0 : separator+1;
        while(start<caret && line[start]==L' ') ++start;
        return start;
    }
    size_t wordStart() const {
        const size_t first=commandStart();
        size_t start=caret;
        while(start>first && line[start-1]!=L' ') --start;
        return start;
    }
    String commandName() const {
        size_t start=commandStart();
        return line.substr(start,line.find_first_of(L" |",start)-start);
    }
    std::vector<Item> candidates() const {
        size_t word=wordStart();
        String typed=line.substr(word,caret-word);
        auto all=word==commandStart() ? commandItems() : argumentItems(word);
        std::vector<Item> matches;
        for(auto& item:all) if(starts(item.text,typed)) matches.push_back(item);
        if(!matches.empty()) return matches;
        for(auto& item:all) if(contains(item.text,typed)) matches.push_back(item);
        return matches;
    }
    String suggestion() const {
        if(line.empty() || caret!=line.size() || !items.empty()) return {};
        for(auto entry=history.rbegin();entry!=history.rend();++entry)
            if(entry->size()>line.size() && starts(*entry,line)) return entry->substr(line.size());
        String typed=line.substr(wordStart());
        if(typed.empty()) return {};
        for(auto& item:candidates())
            if(item.text.size()>typed.size() && starts(item.text,typed)) return item.text.substr(typed.size());
        return {};
    }
    String hint() const {
        bool afterSpace=!line.empty() && caret==line.size() && line.back()==L' ';
        if(!afterSpace || !suggestion().empty()) return {};
        auto name=commandName();
        auto command=find(name);
        bool hasArguments=line.find_first_not_of(L' ',commandStart()+name.size())!=String::npos;
        return command && !hasArguments ? command->usage : L"";
    }
    void remember() {
        auto first=line.find_first_not_of(L' ');
        if(first==String::npos) return;
        history.erase(std::remove(history.begin(),history.end(),line),history.end());
        history.push_back(line);
        if(history.size()>limit) history.erase(history.begin());
    }
    // Returns false when the game should handle Enter or Escape.
    bool key(Key pressed) {
        if(!items.empty() && useCompletionList(pressed)) return true;
        switch(pressed) {
        case Up: recall(-1); return true;
        case Down: recall(1); return true;
        case Tab:
        case BackTab: complete(); return true;
        case Enter:
        case Escape: reset(); return false;
        default: edit(pressed); return true;
        }
    }

private:
    size_t completedWord=0;
    String originalWord;
    int recalled=-1;
    String query;
    String killed;

    std::vector<Item> commandItems() const {
        std::vector<Item> list;
        for(auto& command:commands) list.push_back({command.name,describe(command)});
        return list;
    }
    std::vector<Item> argumentItems(size_t word) const {
        size_t start=commandStart();
        String before=line.substr(start,word-start);
        size_t nameEnd=before.find(L' ');
        bool isFirstArgument=before.find_first_not_of(L' ',nameEnd)==String::npos;
        auto command=isFirstArgument ? find(before.substr(0,nameEnd)) : nullptr;
        if(!command) return {};
        std::vector<Item> list;
        if(command->values && arguments) list=arguments(command->values);
        for(auto& choice:command->choices) list.push_back({choice,L""});
        return list;
    }
    bool useCompletionList(Key pressed) {
        switch(pressed) {
        case Tab:
        case Down: choose(1); return true;
        case BackTab:
        case Up: choose(-1); return true;
        case Escape:
            replaceWord(originalWord);
            reset();
            return true;
        case Enter:
            if(pick<0) return false;
            reset();
            return true;
        default: return false;
        }
    }
    void edit(Key pressed) {
        const String rest=suggestion();
        reset();
        switch(pressed) {
        case Left: if(caret) --caret; break;
        case Right:
            if(caret<line.size()) ++caret;
            else insert(rest);
            break;
        case WordLeft: caret=previousWord(); break;
        case WordRight:
            if(rest.empty()) caret=nextWord(line,caret);
            else insert(rest.substr(0,nextWord(rest,0)));
            break;
        case Home: caret=0; break;
        case End:
            if(caret<line.size()) caret=line.size();
            else insert(rest);
            break;
        case Backspace: if(caret) line.erase(--caret,1); break;
        case Delete: if(caret<line.size()) line.erase(caret,1); break;
        case KillWord: kill(previousWord(),caret); break;
        case KillNext: kill(caret,nextWord(line,caret)); break;
        case KillStart: kill(0,caret); break;
        case KillEnd: kill(caret,line.size()); break;
        case Yank: insert(killed); break;
        default: break;
        }
    }
    void kill(size_t start,size_t end) {
        if(start==end) return;
        killed=line.substr(start,end-start);
        line.erase(start,end-start);
        caret=start;
    }
    static String describe(const Command& command) {
        if(command.usage.empty()) return command.owner;
        if(command.owner.empty()) return command.usage;
        return command.usage+L"  "+command.owner;
    }
    void reset() {
        items.clear();
        pick=-1;
        recalled=-1;
    }
    size_t previousWord() const {
        size_t position=caret;
        while(position && line[position-1]==L' ') --position;
        while(position && line[position-1]!=L' ') --position;
        return position;
    }
    static size_t nextWord(const String& text,size_t position) {
        while(position<text.size() && text[position]==L' ') ++position;
        while(position<text.size() && text[position]!=L' ') ++position;
        return position;
    }
    void replaceWord(const String& word) {
        line.replace(completedWord,caret-completedWord,word);
        caret=completedWord+word.size();
    }
    void choose(int step) {
        const int count=int(items.size());
        if(pick<0 && step<0) pick=count;
        pick=(pick+step+count)%count;
        replaceWord(items[pick].text);
    }
    static String commonStart(const std::vector<Item>& list) {
        String common=list[0].text;
        for(auto& item:list) while(!starts(item.text,common)) common.pop_back();
        return common;
    }
    void completeOnly(const Item& item) {
        bool isCommand=completedWord==commandStart();
        replaceWord(item.text);
        auto command=isCommand ? find(item.text) : nullptr;
        bool takesArguments=command && !command->usage.empty();
        if(takesArguments && caret==line.size()) insert(L" ");
    }
    void complete() {
        reset();
        auto found=candidates();
        if(found.empty()) return;
        completedWord=wordStart();
        if(found.size()==1) return completeOnly(found[0]);
        String typed=line.substr(completedWord,caret-completedWord);
        String common=commonStart(found);
        if(common.size()>typed.size() && starts(common,typed)) replaceWord(common);
        originalWord=line.substr(completedWord,caret-completedWord);
        items=std::move(found);
    }
    bool matchesQuery(const String& entry) const { return contains(entry,query) && entry!=line; }
    void recall(int step) {
        const int count=int(history.size());
        if(recalled<0) {
            query=line;
            recalled=count;
        }
        int index=recalled+step;
        while(index>=0 && index<count && !matchesQuery(history[index])) index+=step;
        if(index<0) return;
        recalled=std::min(index,count);
        line=recalled<count ? history[recalled] : query;
        caret=line.size();
    }
};
}

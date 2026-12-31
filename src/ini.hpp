#pragma once
#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace ini {
struct Option {
    std::string section;
    std::string key;
    std::string value;
    std::string comment;
};
using Lines=std::vector<std::string>;

inline std::string trim(const std::string& text) {
    auto first=text.find_first_not_of(" \t\r");
    auto last=text.find_last_not_of(" \t\r");
    return first==std::string::npos ? "" : text.substr(first,last-first+1);
}
inline bool same(const std::string& a,const std::string& b) {
    return a.size()==b.size() && std::equal(a.begin(),a.end(),b.begin(),
        [](unsigned char x,unsigned char y){ return std::tolower(x)==std::tolower(y); });
}
inline Lines split(const std::string& text) {
    Lines lines;
    for(size_t start=0;start<text.size();) {
        size_t end=std::min(text.find('\n',start),text.size());
        auto line=text.substr(start,end-start);
        if(!line.empty() && line.back()=='\r') line.pop_back();
        lines.push_back(line);
        start=end+1;
    }
    return lines;
}
inline std::string join(const Lines& lines) {
    std::string text;
    for(auto& line:lines) text+=line+"\r\n";
    return text;
}
inline size_t findOrAddSection(Lines& lines,const std::string& name) {
    auto header="["+name+"]";
    for(size_t i=0;i<lines.size();++i)
        if(same(trim(lines[i]),header)) return i;
    if(!lines.empty() && !trim(lines.back()).empty()) lines.push_back("");
    lines.push_back(header);
    return lines.size()-1;
}
inline size_t findOrAddKey(Lines& lines,size_t section,const Option& option) {
    size_t afterLastUsedLine=section+1;
    for(size_t i=section+1;i<lines.size();++i) {
        auto line=trim(lines[i]);
        if(line.empty()) continue;
        if(line[0]=='[') break;
        afterLastUsedLine=i+1;
        if(line[0]==';') continue;
        if(same(trim(line.substr(0,line.find('='))),option.key)) return i;
    }
    lines.insert(lines.begin()+afterLastUsedLine,option.key+"="+option.value);
    return afterLastUsedLine;
}
inline bool isComment(const std::string& line) { return trim(line).compare(0,1,";")==0; }

inline std::string merge(const std::string& text,const std::vector<Option>& options) {
    auto lines=split(text);
    for(auto& option:options) {
        size_t section=findOrAddSection(lines,option.section);
        size_t key=findOrAddKey(lines,section,option);
        if(option.comment.empty() || isComment(lines[key-1])) continue;
        lines.insert(lines.begin()+key,"; "+option.comment);
    }
    return join(lines);
}
}

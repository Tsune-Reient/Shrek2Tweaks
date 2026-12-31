#pragma once
#include <cctype>
#include <string>
#include <vector>

// Lists every option in Shrek2Widescreen.ini. Existing values, unknown keys
// and the user's own comments stay as they are.
namespace ini {
struct Option { std::string section,key,value,comment; };

inline std::string trim(const std::string& s) {
    auto a=s.find_first_not_of(" \t\r"),b=s.find_last_not_of(" \t\r");
    return a==std::string::npos ? "" : s.substr(a,b-a+1);
}
inline bool same(const std::string& a,const std::string& b) {
    if(a.size()!=b.size()) return false;
    for(size_t i=0;i<a.size();++i)
        if(std::tolower((unsigned char)a[i])!=std::tolower((unsigned char)b[i])) return false;
    return true;
}
inline std::string merge(const std::string& text,const std::vector<Option>& options) {
    std::vector<std::string> lines;
    for(size_t from=0;from<text.size();) {
        auto to=std::min(text.find('\n',from),text.size());
        lines.push_back(text.substr(from,to-from));
        if(!lines.back().empty() && lines.back().back()=='\r') lines.back().pop_back();
        from=to+1;
    }
    for(auto& o:options) {
        size_t section=0;
        while(section<lines.size() && !same(trim(lines[section]),"["+o.section+"]")) ++section;
        if(section==lines.size()) {
            if(section && !trim(lines.back()).empty()) { lines.push_back(""); ++section; }
            lines.push_back("["+o.section+"]");
        }
        size_t at=section+1,end=at; // end: after the section's last used line
        bool found=false;
        for(;at<lines.size();++at) {
            auto line=trim(lines[at]);
            if(!line.empty() && line[0]=='[') break;
            if(!line.empty()) end=at+1;
            if(line.empty() || line[0]==';') continue;
            if(same(trim(line.substr(0,line.find('='))),o.key)) { found=true; break; }
        }
        if(!found) lines.insert(lines.begin()+(at=end),o.key+"="+o.value);
        if(!o.comment.empty() && (at==0 || trim(lines[at-1]).compare(0,1,";")))
            lines.insert(lines.begin()+at,"; "+o.comment);
    }
    std::string out;
    for(auto& line:lines) out+=line+"\r\n";
    return out;
}
}

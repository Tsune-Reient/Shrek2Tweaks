#pragma once
#include <algorithm>
#include <cwctype>
#include <string>
#include <vector>
#include "shell.hpp"

namespace console_format {
using shell::String;
enum Kind { Command, Result, Problem };
struct Line {
    Kind kind;
    String source;
    std::vector<String> cells;
};

inline String trim(const String& text) {
    size_t first=text.find_first_not_of(L' ');
    size_t last=text.find_last_not_of(L' ');
    return first==String::npos ? L"" : text.substr(first,last-first+1);
}
inline bool isSeparator(const String& text) {
    return std::none_of(text.begin(),text.end(),[](wchar_t character) { return std::iswalnum(character); });
}
inline bool reportsProblem(const String& text) {
    for(auto word:{L"unrecognized",L"not found",L"failed",L"can't",L"error",L"warning"})
        if(shell::contains(text,word)) return true;
    return false;
}
inline std::vector<String> splitCells(const String& text) {
    std::vector<String> cells;
    for(size_t start=0;start<text.size();) {
        size_t end=std::min(text.find(L"  ",start),text.size());
        cells.push_back(text.substr(start,end-start));
        start=std::min(text.find_first_not_of(L' ',end),text.size());
    }
    return cells;
}
inline Line command(const String& text) { return {Command,L"",{L"> "+trim(text)}}; }

// Script messages look like "[Scene.CutScene]:text".
inline Line result(const String& raw) {
    Line line{Result,L"",{}};
    String text=trim(raw);
    size_t sourceEnd=text.find(L"]:");
    if(text[0]==L'[' && sourceEnd!=String::npos) {
        line.source=text.substr(1,sourceEnd-1);
        text=trim(text.substr(sourceEnd+2));
    }
    if(isSeparator(text)) return line;
    if(reportsProblem(text)) line.kind=Problem;
    line.cells=splitCells(text);
    return line;
}
inline bool same(const Line& a,const Line& b) { return a.source==b.source && a.cells==b.cells; }
}

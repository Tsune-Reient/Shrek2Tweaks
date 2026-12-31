#pragma once

namespace console_history {
using shell::String;
wchar_t path[MAX_PATH];

String decode(const std::string& utf8) {
    String text(utf8.size(),L'\0');
    int length=MultiByteToWideChar(CP_UTF8,0,utf8.data(),int(utf8.size()),&text[0],int(text.size()));
    text.resize(length);
    return text;
}
std::string encode(const String& text) {
    constexpr size_t longestCharacter=3;
    std::string utf8(text.size()*longestCharacter,'\0');
    int length=WideCharToMultiByte(CP_UTF8,0,text.data(),int(text.size()),&utf8[0],int(utf8.size()),nullptr,nullptr);
    utf8.resize(length);
    return utf8;
}
std::vector<String> load() {
    if(swprintf(path,MAX_PATH,L"%lsShrek2Widescreen.history",root)<0) *path=0;
    std::string text;
    if(!*path || !options::readFile(path,text)) return {};
    std::vector<String> entries;
    for(auto& line:ini::split(text))
        if(!line.empty()) entries.push_back(decode(line));
    return entries;
}
void save(const std::vector<String>& entries) {
    std::string text;
    for(auto& entry:entries) text+=encode(entry)+"\n";
    if(!*path || !options::writeFile(path,text)) log("Cannot save console history");
}
}

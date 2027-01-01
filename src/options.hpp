#pragma once

namespace options {
std::string narrow(const wchar_t* ascii) { return std::string(ascii,ascii+wcslen(ascii)); }

std::vector<ini::Option> all() {
    std::vector<ini::Option> list{
        {"Video","DisplayMode","Borderless Fullscreen","Borderless Fullscreen, Fullscreen or Windowed"},
        {"Video","ResolutionWidth","0","Game resolution. 0 selects it automatically"},
        {"Video","ResolutionHeight","0",""},
        {"Video","RefreshRate","0","Refresh rate in Hz for Fullscreen. 0 follows the desktop"},
        {"Video","RenderScale","100","Rendering resolution in percent, 100 to 400 in steps of 25. Needs d3d8to9"},
        {"Video","Sharpness","0","Sharpening in percent, 0 to 100 in steps of 10. Needs RenderScale above 100"},
        {"Video","ReversedDepth","1","1 reduces z-fighting, 0 uses the original depth buffer. Needs d3d8to9"},
        {"HUD","Position","Screen Edges","Screen Edges or Centered"},
        {"Language","Text","English","Menus and subtitles: English or the name of a folder in Languages"},
        {"Language","Voice","English","Spoken dialogue: English or the name of a folder in Languages"},
        {"Language","Font","Automatic","Automatic, Original or Russian"},
        {"Game","SkipIntroMovies","0","1 skips the opening movies"},
        {"Game","SkipBookIntro","0","1 skips the camera flight to the menu book"},
        {"Game","ImprovedPuss","1","1 makes Puss in Boots fight without pauses and at double speed, 0 keeps the original fight"},
        {"Game","Difficulty","Vanilla","Vanilla, Easy, Normal, Hard, Shrek Must Die or Happily Ever After... or Not"},
        {"Game","ChainJumpAttack","1","1 lets the playable hero defeat regular enemies on chained jump attacks until landing, 0 keeps the original damage"},
        {"Gamepad","Sensitivity","100","Camera speed of the right stick in percent, 25 to 250 in steps of 25"}
    };
    std::string comment="Buttons: Unbound, JUMP, ATTACK, POTION MENU, PAUSE or QUIT GAME";
    for(auto& button:pad::buttons) {
        list.push_back({"Gamepad",narrow(button.name),narrow(pad::labels[button.initial]),comment});
        comment.clear();
    }
    return list;
}
bool readFile(const wchar_t* path,std::string& text) {
    auto file=_wfopen(path,L"rb");
    if(!file) return GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES;
    char block[4096];
    while(size_t count=fread(block,1,sizeof block,file)) text.append(block,count);
    bool complete=!ferror(file);
    fclose(file);
    return complete;
}
bool writeFile(const wchar_t* path,const std::string& text) {
    auto file=_wfopen(path,L"wb");
    if(!file) return false;
    bool written=fwrite(text.data(),1,text.size(),file)==text.size();
    bool closed=fclose(file)==0;
    return written && closed;
}
// Replacing the file in one step means a failed write cannot lose settings.
bool replaceFile(const wchar_t* path,const std::string& text) {
    auto temporary=std::wstring(path)+L".tmp";
    constexpr DWORD replace=MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH;
    if(writeFile(temporary.c_str(),text) && MoveFileExW(temporary.c_str(),path,replace)) return true;
    DeleteFileW(temporary.c_str());
    return false;
}
bool isUtf16(const std::string& text) {
    return text.size()>1 && (text[0]=='\xff' || text[0]=='\xfe');
}
void addMissing() {
    std::string text;
    if(!readFile(settings,text) || isUtf16(text)) return;
    auto merged=ini::merge(text,all());
    if(merged==text) return;
    if(!replaceFile(settings,merged)) log("Cannot list options in Shrek2Widescreen.ini");
}
}

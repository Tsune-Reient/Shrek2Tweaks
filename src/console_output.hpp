#pragma once

namespace console_output {
using shell::String;
constexpr size_t longestOutput=2000;
std::deque<String> lines;
bool shown;
bool capturing;
int scroll;
int written;

bool repeatsLastLine(const String& line) {
    return line==lines.back() || L"> "+line==lines.back();
}
void addLine(String line) {
    for(auto& character:line) if(character<L' ') character=L' ';
    line.erase(line.find_last_not_of(L' ')+1);
    if(line.empty() || repeatsLastLine(line)) return;
    lines.push_back(line);
    if(lines.size()>longestOutput) lines.pop_front();
    ++written;
}
void write(const wchar_t* message) {
    if(!capturing || !message) return;
    String text=message;
    for(size_t start=0;start<text.size();) {
        size_t end=std::min(text.find(L'\n',start),text.size());
        addLine(text.substr(start,end-start));
        start=end+1;
    }
}
void clear() {
    lines.clear();
    shown=false;
}
void scrollBy(int step) {
    int oldest=std::max(0,int(lines.size())-1);
    scroll=shown ? std::clamp(scroll+step,0,oldest) : 0;
    shown=!lines.empty();
}

void evaluate(ScriptFrame* frame,void* result) {
    static auto operations=ue::Export<void*>(L"Core.dll","?GNatives@@3PAP8UObject@@AEXAAUFFrame@@QAX@ZA");
    int operation=*frame->code++;
    ue::ThisCall<void>(operations[operation],frame->object,frame,result);
}
void release(FStringView& text) {
    static auto destroy=ue::Export<void>(L"Core.dll","??1FString@@QAE@XZ");
    ue::ThisCall<void>(destroy,&text);
}
void __fastcall __attribute__((force_align_arg_pointer)) onMessage(void*,void*,ScriptFrame* frame,void*) {
    constexpr Byte debugInfo=0x42;
    FStringView text{};
    float seconds=0;
    evaluate(frame,&text);
    evaluate(frame,&seconds);
    ++frame->code;
    if(*frame->code==debugInfo) evaluate(frame,nullptr);
    if(text.size>1) write(text.data);
    release(text);
}
void* originalLog;
void __fastcall __attribute__((force_align_arg_pointer)) onLog(void* device,void*,const wchar_t* text,int type) {
    write(text);
    ue::ThisCall<void>(originalLog,device,text,type);
}
void replaceMessageFunction(const wchar_t* path) {
    auto function=ue::find<ue::Function>(path);
    if(!function) return;
    function->flags|=ue::functionIsNative;
    function->code=reinterpret_cast<void*>(onMessage);
}
void hookLog() {
    if(originalLog) return;
    auto device=ue::Export<void***>(L"Core.dll","?GLog@@3PAVFOutputDevice@@A");
    if(!device || !*device) return;
    void** serialize=**device;
    void* hook=reinterpret_cast<void*>(onLog);
    originalLog=*serialize;
    if(!writeBytes(serialize,&hook,sizeof hook)) originalLog=nullptr;
}
void begin(const String& command) {
    replaceMessageFunction(L"Engine.Console.Message");
    replaceMessageFunction(L"Engine.Interaction.Message");
    hookLog();
    lines.push_back(L"> "+command);
    written=0;
    scroll=0;
    capturing=true;
}
void end() { capturing=false; }
}

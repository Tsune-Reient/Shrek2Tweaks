#pragma once
namespace bindings {
using Text=const wchar_t*;
constexpr Text skip=L"BypassCutscene | StopMoviePlayback", potion=L"LoadPotionSelectMenu";
constexpr Text stopMovie=L"StopMoviePlayback";

// Change only intact stock pairs. A potion key moved by a previous version
// stays on that key, but no longer doubles as a movie/cutscene command.
template<class Read,class Write>
void defaults(Read read,Write write) {
    if(!_wcsicmp(read(VK_SPACE),skip) && !_wcsicmp(read(VK_CONTROL),L"Jump")) {
        write(VK_SPACE,L"Jump");
        write(VK_CONTROL,potion);
    }
    if(!_wcsicmp(read(VK_RETURN),L"Use | Fire") && !*read('E')) {
        write(VK_RETURN,L"Use");
        write('E',L"Fire");
    }
    for(int key=0;key<255;key++)
        if(!_wcsicmp(read(key),skip)) write(key,potion);
}

FStringView* keys(Byte* input) { return reinterpret_cast<FStringView*>(input+0x2b0); }
Text command(Byte* input,int key) {
    auto& binding=keys(input)[key];
    return binding.size ? binding.data : L"";
}
using Init=void (__thiscall *)(Byte*,void*);
using Process=int (__thiscall *)(Byte*,void*,int,int,float);
using Assign=FStringView* (__thiscall *)(FStringView*,Text);
using Exec=void (__thiscall *)(Byte*,Text,void*);
using GetEntry=Text (__cdecl *)(Text,Text,Text);
Init init;
Process process;
Assign assign;
Exec exec;
GetEntry getEntry;

// Apply after UE loads User.ini, including on the very first launch before
// there is a Documents profile. FString storage belongs to Core.dll.
void __fastcall initialize(Byte* input,void*,void* viewport) {
    init(input,viewport);
    defaults([&](int key){ return command(input,key); },
             [&](int key,Text value){ assign(keys(input)+key,value); });
}

// The viewport's Console is the GUI controller. The actual typing console
// belongs to InteractionMaster, and gets key events before UInput.
void consoleKey(Byte* viewport) {
    if(!viewport) return;
    auto master=*reinterpret_cast<Byte**>(viewport+88);
    auto input=*reinterpret_cast<Byte**>(viewport+0x70);
    if(!master || !input) return;
    auto console=*reinterpret_cast<Byte**>(master+52);
    if(!console) return;
    int code=console[56] ? console[56] : VK_TAB;
    for(int i=1;i<255;i++)
        if(!_wcsicmp(command(input,i),L"Type")) return;
    if(code<255 && !*command(input,code)) assign(keys(input)+code,L"Type");
}

using KeyEvent=int (__thiscall *)(Byte*,int,int,float);
KeyEvent keyEvent;
int __fastcall routeKey(Byte* master,void*,int key,int action,float delta) {
    auto console=*reinterpret_cast<Byte**>(master+52);
    auto vp=display::viewportPtr;
    // The script handles Escape on release too, clearing and closing in one tap.
    if(key==VK_ESCAPE && action!=1 && ::console::typing(console)) return 1;
    if(action!=1 || !console || !vp || key<=0 || key>=255)
        return keyEvent(master,key,action,delta);
    // While typing, the key bound to Type is an ordinary character.
    const bool typing=::console::typing(console);
    if(typing && ::console::press(console,key)) return 1;
    if(typing && key==VK_RETURN) return ::console::run(master,console);
    auto input=*reinterpret_cast<Byte**>(vp+0x70);
    if(!input) return keyEvent(master,key,action,delta);
    Byte saved=console[56];
    // The draw hook can retain the last visible page after the stack closes.
    auto gui=*reinterpret_cast<Byte**>(vp+56);
    bool menu=gui && *reinterpret_cast<int*>(gui+0x54)>0;
    console[56]=!menu && !typing && !_wcsicmp(command(input,key),L"Type") ? key : 0;
    int handled=keyEvent(master,key,action,delta);
    console[56]=saved;
    return handled;
}

// Tab_OptionsGame.RestoreOriginalMapping queries the template for each key.
Text __cdecl resetEntry(Text section,Text key,Text file) {
    if(!_wcsicmp(file,L"DefUser.ini") && !_wcsicmp(section,L"Engine.Input")) {
        if(!_wcsicmp(key,L"Space")) return L"Jump";
        if(!_wcsicmp(key,L"Ctrl")) return potion;
        if(!_wcsicmp(key,L"Enter")) return L"Use";
        if(!_wcsicmp(key,L"E")) return L"Fire";
        if(!_wcsicmp(key,L"Tab")) return L"Type";
    }
    return getEntry(section,key,file);
}

// UInput::Process runs after GUI/console handling. Preserve the gameplay
// binding (even if empty); the stock EscHandler already handles both skips.
int __fastcall handle(Byte* input,void*,void* out,int key,int action,float delta) {
    if((action==1 && (key<200 || key==236 || key==237)) ||
       ((key==228 || key==229) && delta!=0 && !display::menuVisible)) pad::mouseKeyboard();
    if(action==1 && (key==VK_ESCAPE || key==VK_SPACE) && tutorial::skipBook()) return 1;
    int result=process(input,out,key,action,delta);
    if(action!=1 || (key!=VK_SPACE && key!=VK_ESCAPE) || !_wcsicmp(command(input,key),L"EscHandler"))
        return result;
    // Movie playback is independent of the scripted camera.
    auto& current=*reinterpret_cast<int*>(input+0xeac);
    current=action;
    exec(input,camera::cinematic() ? skip : stopMovie,out);
    current=0;
    return 1;
}

bool install(Byte* engine,Byte* core) {
    auto table=reinterpret_cast<DWORD*>(engine+0x356120);
    init=Init(table[0x70/4]);
    process=Process(table[0x78/4]);
    exec=Exec(table[0x9c/4]);
    assign=Assign(core+0x3fbc);
    getEntry=GetEntry(core+0x2f54);
    DWORD initHook=DWORD(initialize),processHook=DWORD(handle);
    keyEvent=KeyEvent(engine+0xcf59);
    return branch(engine+0x104803,routeKey,5) && branch(core+0x3fbde,resetEntry,5) &&
           writeBytes(table+0x78/4,&processHook,4) && writeBytes(table+0x70/4,&initHook,4);
}
}

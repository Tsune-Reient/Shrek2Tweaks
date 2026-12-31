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
Byte* inputOf(Byte* viewport) { return *reinterpret_cast<Byte**>(viewport+0x70); }
bool opensConsole(Byte* input,int key) { return !_wcsicmp(command(input,key),L"Type"); }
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

// The viewport's own Console is the menu controller, not the typing console.
void consoleKey(Byte* viewport) {
    if(!viewport) return;
    auto interactions=reinterpret_cast<ue::Viewport*>(viewport)->interactions;
    auto console=interactions ? interactions->console : nullptr;
    auto input=inputOf(viewport);
    if(!console || !input) return;
    for(int key=1;key<255;key++)
        if(opensConsole(input,key)) return;
    int key=console->consoleKey ? console->consoleKey : VK_TAB;
    bool isFree=key<255 && !*command(input,key);
    if(isFree) assign(keys(input)+key,L"Type");
}

constexpr int wheelUp=236;
constexpr int wheelDown=237;
constexpr int keyPressed=1;
using KeyEvent=int (__thiscall *)(Byte*,int,int,float);
KeyEvent keyEvent;
int pressKey(ue::InteractionMaster* interactions,int key) {
    return keyEvent(reinterpret_cast<Byte*>(interactions),key,keyPressed,0);
}
int __fastcall routeKey(Byte* master,void*,int key,int action,float delta) {
    auto interactions=reinterpret_cast<ue::InteractionMaster*>(master);
    auto console=interactions->console;
    const bool typing=::console::typing(console);
    const bool pressed=action==keyPressed;
    // The script also handles Escape on release, clearing and closing in one tap.
    if(typing && key==VK_ESCAPE && !pressed) return 1;
    const bool validKey=key>0 && key<255;
    if(!pressed || !console || !ue::viewport() || !validKey) return keyEvent(master,key,action,delta);
    if(typing && ::console::press(console,key)) return 1;
    if(typing && key==VK_RETURN) return ::console::run(interactions,console);
    auto input=inputOf(display::viewportPtr);
    if(!input) return keyEvent(master,key,action,delta);
    const bool opens=!typing && !ue::menuIsOpen() && opensConsole(input,key);
    const Byte savedKey=console->consoleKey;
    console->consoleKey=opens ? key : 0;
    int handled=keyEvent(master,key,action,delta);
    console->consoleKey=savedKey;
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

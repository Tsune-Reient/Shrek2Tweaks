#pragma once

// The stock Typing state still opens, closes and executes. This edits its
// TypedStr, and printText hands over the "(>" prompt to draw.
namespace console {
using shell::String;
shell::Editor editor;
Byte* level;
wchar_t historyPath[MAX_PATH];

Byte* current() {
    auto vp=display::viewportPtr;
    auto master=vp ? *reinterpret_cast<Byte**>(vp+88) : nullptr;
    return master ? *reinterpret_cast<Byte**>(master+52) : nullptr;
}
// UInteraction.bVisible: the Typing state sets it in BeginState and clears it in EndState.
bool typing(Byte* c) { return c && *reinterpret_cast<DWORD*>(c+44)&2; }
FStringView* typed(Byte* c) {
    static int offset;
    if(!offset && findObject)
        if(auto field=static_cast<Byte*>(findObject(nullptr,nullptr,L"Engine.Console.TypedStr",0)))
            offset=*reinterpret_cast<int*>(field+76);
    return offset ? reinterpret_cast<FStringView*>(c+offset) : nullptr;
}
String text(FStringView* s) { return s->size>1 ? String(s->data,s->size-1) : String(); }

std::vector<shell::Item> maps() {
    std::vector<shell::Item> out;
    WIN32_FIND_DATAW entry;
    wchar_t path[MAX_PATH];
    if(swprintf(path,MAX_PATH,L"%ls..\\Maps\\*.unr",root)<0) return out;
    auto scan=FindFirstFileW(path,&entry);
    if(scan==INVALID_HANDLE_VALUE) return out;
    do out.push_back({String(entry.cFileName,wcslen(entry.cFileName)-4),L""}); while(FindNextFileW(scan,&entry));
    FindClose(scan);
    return out;
}
std::vector<shell::Item> tags() {
    std::vector<shell::Item> out;
    auto field=findObject ? static_cast<Byte*>(findObject(nullptr,nullptr,L"Engine.Actor.Tag",0)) : nullptr;
    if(!level || !field) return out;
    int offset=*reinterpret_cast<int*>(field+76),count=*reinterpret_cast<int*>(level+52);
    auto actors=*reinterpret_cast<Byte***>(level+48);
    for(int i=0;i<count;++i) if(actors[i]) {
        String tag=sequenceName(actors[i]+offset),cls=materialName(objectClass(actors[i]));
        // An actor without its own tag has its class name.
        if(!shell::same(tag,cls) && !shell::same(tag,L"None")) out.push_back({tag,cls});
    }
    auto less=[](const shell::Item& a,const shell::Item& b){ return _wcsicmp(a.text.c_str(),b.text.c_str())<0; };
    std::sort(out.begin(),out.end(),less);
    out.erase(std::unique(out.begin(),out.end(),
        [](const shell::Item& a,const shell::Item& b){ return shell::same(a.text,b.text); }),out.end());
    return out;
}
// Actor classes in memory, for Summon and similar.
std::vector<shell::Item> classes() {
    std::vector<shell::Item> out;
    auto objects=reinterpret_cast<FStringView*>(GetProcAddress(GetModuleHandleW(L"Core.dll"),
        "?GObjObjects@UObject@@0V?$TArray@PAVUObject@@@@A")); // the same three fields
    auto actor=findObject ? static_cast<Byte*>(findObject(nullptr,nullptr,L"Engine.Actor",0)) : nullptr;
    if(!objects || !actor) return out;
    auto list=reinterpret_cast<Byte* const*>(objects->data);
    for(int i=0;i<objects->size;++i) {
        if(!list[i] || objectClass(list[i])!=objectClass(actor)) continue;
        Byte* super=list[i];
        while(super && super!=actor) super=*reinterpret_cast<Byte**>(super+0x2c);
        if(super) out.push_back({String(materialName(getOuter(list[i])))+L"."+materialName(list[i]),L""});
    }
    std::sort(out.begin(),out.end(),[](const shell::Item& a,const shell::Item& b){ return _wcsicmp(a.text.c_str(),b.text.c_str())<0; });
    return out;
}
std::vector<shell::Item> arguments(shell::Values values) {
    return values==shell::Maps ? maps() : values==shell::Tags ? tags() : classes();
}

String lower(String s) { for(auto& c:s) c=std::towlower(c); return s; }
String choiceUsage(const std::vector<String>& choices) {
    String s=L"<";
    for(auto& c:choices) {
        if(s.size()>60) { s+=L"|..."; break; }
        if(s.size()>1) s+=L'|';
        s+=c;
    }
    return s+L">";
}
// An exec function's signature gives its usage and the values of its first argument.
shell::Command describe(Byte* function) {
    shell::Command c;
    c.name=materialName(function);
    if(auto owner=getOuter(function)) c.owner=materialName(owner);
    bool first=true;
    for(auto p=*reinterpret_cast<Byte**>(function+0x40);p;p=*reinterpret_cast<Byte**>(p+0x30)) {
        String type=lower(materialName(objectClass(p)));
        auto end=type.rfind(L"property");
        if(end==String::npos) continue;
        DWORD flags=*reinterpret_cast<DWORD*>(p+0x40);
        if((flags&0x480)!=0x80) continue; // parameters, not the result or locals
        type.resize(end);
        if(type==L"str") type=L"string";
        String name=materialName(p),key=lower(name);
        bool optional=flags&0x10,flag=type==L"bool";
        if(!c.usage.empty()) c.usage+=L' ';
        c.usage+=(optional?L"[":L"<")+(flag ? name+L": true|false" : type+L" "+name)+(optional?L"]":L">");
        if(first) {
            auto has=[&](const wchar_t* part) { return key.find(part)!=String::npos; };
            if(flag) c.choices={L"true",L"false"};
            else if(has(L"class")) c.values=shell::Classes;
            else if(has(L"url") || has(L"map")) c.values=shell::Maps;
            else if(type==L"name" || has(L"tag") || has(L"event")) c.values=shell::Tags;
        }
        first=false;
    }
    return c;
}
// Names that the loaded modules pass to ParseCommand.
const std::vector<shell::Command>& natives() {
    static std::vector<shell::Command> out;
    static bool done;
    if(done) return out;
    done=true;
    const char* symbol="?ParseCommand@@YAHPAPBGPBG@Z";
    auto core=GetModuleHandleW(L"Core.dll");
    auto parse=reinterpret_cast<Byte*>(GetProcAddress(core,symbol));
    for(auto name:{L"Core.dll",L"Engine.dll",L"WinDrv.dll",L"D3DDrv.dll",L"ALAudio.dll",L"game.exe"}) {
        auto module=GetModuleHandleW(name);
        auto slot=module && module!=core ? importSlot(module,symbol,"Core.dll") : nullptr;
        if(!module || (module!=core && !slot)) continue;
        auto image=reinterpret_cast<Byte*>(module);
        auto header=reinterpret_cast<IMAGE_NT_HEADERS*>(image+reinterpret_cast<IMAGE_DOS_HEADER*>(image)->e_lfanew);
        auto code=IMAGE_FIRST_SECTION(header);
        auto found=commands::scan(image,header->OptionalHeader.SizeOfImage,DWORD(image),code->VirtualAddress,
            code->VirtualAddress+code->Misc.VirtualSize,slot ? DWORD(reinterpret_cast<Byte*>(slot)-image) : 0,
            module==core ? DWORD(parse-image) : 0);
        String owner(name,wcschr(name,L'.')-name);
        for(size_t i=0;i<found.size();++i) {
            if(found[i].parent>=0) continue;
            shell::Command c{found[i].name,L"",owner,{},shell::None};
            for(auto& child:found) if(child.parent==int(i)) c.choices.push_back(child.name);
            if(!c.choices.empty()) c.usage=choiceUsage(c.choices);
            // Native code has no signatures to tell that these take a map.
            if(c.name==L"open" || c.name==L"start") { c.values=shell::Maps; c.usage=L"<map>"; }
            out.push_back(c);
        }
    }
    return out;
}
// The objects UPlayer::Exec offers a command to. They change with the level and character.
void refresh() {
    static DWORD last;
    if(!editor.commands.empty() && GetTickCount()-last<500) return;
    last=GetTickCount();
    auto vp=display::viewportPtr;
    if(!vp || !materialName || !getOuter) return;
    auto at=[](Byte* p,int offset) { return p ? *reinterpret_cast<Byte**>(p+offset) : nullptr; };
    auto player=at(vp,0x34),pawn=at(player,0x3f0);
    std::map<String,shell::Command> all;
    for(auto object:{at(at(player,0x9c),0x5ec),at(player,0x6d0),at(player,0x80c),player,at(player,0x814),
                     pawn,at(pawn,0x4ac),at(pawn,0x4b4)}) {
        if(!object) continue;
        // A state's own functions come before its class.
        for(auto node:{at(at(object,0xc),0x1c),static_cast<Byte*>(objectClass(object))}) {
            if(!node) continue;
            for(int i=0;i<256;++i)
                for(auto f=at(node,0x9c+i*4);f;f=at(f,0x34))
                    if(!wcscmp(materialName(objectClass(f)),L"Function") && *reinterpret_cast<DWORD*>(f+0x84)&0x200)
                        if(auto key=lower(materialName(f));!all.count(key)) all.emplace(key,describe(f));
        }
    }
    for(auto& c:natives()) {
        auto [entry,added]=all.emplace(c.name,c);
        if(!added && entry->second.usage.empty()) {
            entry->second.usage=c.usage; entry->second.choices=c.choices; entry->second.values=c.values;
        }
    }
    editor.commands.clear();
    for(auto& entry:all) editor.commands.push_back(entry.second);
}

// Output. Message is an empty script function that gets the command's echo, its
// errors, ClientMessage and the viewport's native output. The rest goes to the game log.
std::deque<String> output;
bool running,shown;
int scroll,written;
void write(const wchar_t* s) {
    if(!running || !s) return;
    for(String text=s;!text.empty();) {
        auto end=std::min(text.find(L'\n'),text.size());
        String line=text.substr(0,end);
        text.erase(0,end+1);
        for(auto& c:line) if(c<32) c=L' ';
        line.erase(line.find_last_not_of(L' ')+1);
        // CMAndLog sends the same text both ways.
        if(line.empty() || line==output.back() || L"> "+line==output.back()) continue;
        output.push_back(line);
        if(output.size()>2000) output.pop_front();
        ++written;
    }
}
using Native=void (__thiscall *)(void*,ScriptFrame*,void*);
void __fastcall __attribute__((force_align_arg_pointer)) message(void*,void*,ScriptFrame* frame,void*) {
    static auto core=GetModuleHandleW(L"Core.dll");
    static auto table=reinterpret_cast<Native*>(GetProcAddress(core,"?GNatives@@3PAP8UObject@@AEXAAUFFrame@@QAX@ZA"));
    static auto release=reinterpret_cast<void (__thiscall *)(FStringView*)>(DWORD(GetProcAddress(core,"??1FString@@QAE@XZ")));
    auto step=[&](void* result) { int code=*frame->code++; table[code](frame->object,frame,result); };
    FStringView s{};
    float life=0;
    step(&s); step(&life);
    ++frame->code; // end of parameters
    if(*frame->code==0x42) step(nullptr);
    if(s.size>1) write(s.data);
    release(&s);
}
using Serialize=void (__thiscall *)(void*,const wchar_t*,int);
Serialize logText;
void __fastcall __attribute__((force_align_arg_pointer)) logged(void* device,void*,const wchar_t* text,int type) {
    write(text);
    logText(device,text,type);
}
void capture() {
    // The viewport's Console is the GUI controller, which inherits Interaction's.
    for(auto name:{L"Engine.Console.Message",L"Engine.Interaction.Message"}) {
        auto f=findObject ? static_cast<Byte*>(findObject(nullptr,nullptr,name,0)) : nullptr;
        if(!f) continue;
        *reinterpret_cast<DWORD*>(f+0x84)|=0x400; // native: CallFunction uses the pointer below
        *reinterpret_cast<void**>(f+0x94)=reinterpret_cast<void*>(message);
    }
    if(logText) return;
    auto device=reinterpret_cast<void****>(GetProcAddress(GetModuleHandleW(L"Core.dll"),"?GLog@@3PAVFOutputDevice@@A"));
    if(!device || !*device) return;
    auto slot=**device;
    DWORD hook=DWORD(logged);
    logText=reinterpret_cast<Serialize>(*slot);
    if(!writeBytes(slot,&hook,4)) logText=nullptr;
}
// Runs the script's Enter handling. It closes the console, so reopen it if there is something to read.
int run(Byte* master,Byte* c) {
    auto keyEvent=[&](int key) { return bindings::keyEvent(master,key,1,0); };
    if(editor.line.empty()) return keyEvent(VK_RETURN);
    capture();
    output.push_back(L"> "+editor.line);
    written=scroll=0;
    running=true;
    int handled=keyEvent(VK_RETURN);
    running=false;
    auto gui=*reinterpret_cast<Byte**>(display::viewportPtr+56);
    bool menu=gui && *reinterpret_cast<int*>(gui+0x54)>0;
    shown=written && !menu;
    if(shown && current()==c && !typing(c)) {
        Byte saved=c[56];
        c[56]=VK_TAB;
        keyEvent(VK_TAB);
        c[56]=saved;
    }
    return handled;
}

void load() {
    editor.arguments=arguments;
    if(swprintf(historyPath,MAX_PATH,L"%lsShrek2Widescreen.history",root)<0) { *historyPath=0; return; }
    auto file=_wfopen(historyPath,L"rb");
    if(!file) return;
    std::string bytes;
    char block[4096];
    while(size_t n=fread(block,1,sizeof block,file)) bytes.append(block,n);
    fclose(file);
    for(size_t from=0;from<bytes.size();) {
        auto to=std::min(bytes.find('\n',from),bytes.size());
        wchar_t line[1024];
        int n=MultiByteToWideChar(CP_UTF8,0,bytes.data()+from,int(to-from),line,1024);
        if(n>0) editor.history.emplace_back(line,n);
        from=to+1;
    }
}
void save() {
    std::string bytes;
    for(auto& line:editor.history) {
        char out[3072];
        int n=WideCharToMultiByte(CP_UTF8,0,line.data(),int(line.size()),out,sizeof out,nullptr,nullptr);
        if(n>0) bytes.append(out,n)+='\n';
    }
    auto file=*historyPath ? _wfopen(historyPath,L"wb") : nullptr;
    bool ok=file && fwrite(bytes.data(),1,bytes.size(),file)==bytes.size();
    if(file && fclose(file)) ok=false;
    if(!ok) log("Cannot save console history");
}

void sync(FStringView* s) { if(auto t=text(s);t!=editor.line) editor.set(t); }
void store(FStringView* s) { if(text(s)!=editor.line) bindings::assign(s,editor.line.c_str()); }
void clipboard(bool copy) {
    if(!OpenClipboard(display::window)) return;
    if(copy) {
        size_t bytes=(editor.line.size()+1)*sizeof(wchar_t);
        if(auto memory=GlobalAlloc(GMEM_MOVEABLE,bytes)) {
            if(auto p=GlobalLock(memory)) { memcpy(p,editor.line.c_str(),bytes); GlobalUnlock(memory); }
            EmptyClipboard();
            if(!SetClipboardData(CF_UNICODETEXT,memory)) GlobalFree(memory);
        }
    } else if(auto memory=GetClipboardData(CF_UNICODETEXT)) {
        if(auto p=static_cast<const wchar_t*>(GlobalLock(memory))) {
            String s(p,std::min<size_t>(wcslen(p),500));
            for(auto& c:s) if(c<32) c=L' ';
            editor.insert(s);
            GlobalUnlock(memory);
        }
    }
    CloseClipboard();
}
// True when the key was used here. Enter and Escape may continue to the script.
bool press(Byte* c,int code) {
    auto s=typed(c);
    if(!s) return false;
    sync(s);
    refresh();
    if(code==VK_PRIOR || code==VK_NEXT || code==236 || code==237) { // Page Up and Down, wheel
        int step=code>200 ? 3 : 10;
        if(!shown) scroll=0;
        else scroll+=code==VK_PRIOR || code==236 ? step : -step;
        scroll=std::clamp(scroll,0,std::max(0,int(output.size())-1));
        shown=!output.empty();
        return true;
    }
    bool ctrl=GetKeyState(VK_CONTROL)<0,shift=GetKeyState(VK_SHIFT)<0;
    int k=-1;
    switch(code) {
    case VK_LEFT: k=ctrl?shell::WordLeft:shell::Left; break;
    case VK_RIGHT: k=ctrl?shell::WordRight:shell::Right; break;
    case VK_HOME: k=shell::Home; break;
    case VK_END: k=shell::End; break;
    case VK_UP: k=shell::Up; break;
    case VK_DOWN: k=shell::Down; break;
    case VK_TAB: k=shift?shell::BackTab:shell::Tab; break;
    case VK_BACK: k=ctrl?shell::KillWord:shell::Backspace; break;
    case VK_DELETE: k=ctrl?shell::KillNext:shell::Delete; break;
    case VK_RETURN: k=shell::Enter; break;
    case VK_ESCAPE: k=shell::Escape; break;
    }
    if(ctrl) switch(code) {
    case 'A': k=shell::Home; break;
    case 'E': k=shell::End; break;
    case 'B': k=shell::Left; break;
    case 'F': k=shell::Right; break;
    case 'P': k=shell::Up; break;
    case 'N': k=shell::Down; break;
    case 'H': k=shell::Backspace; break;
    case 'Y': k=shell::Yank; break;
    case 'D':
        if(editor.line.empty()) { // like a shell, leave
            shown=false;
            bindings::keyEvent(*reinterpret_cast<Byte**>(display::viewportPtr+88),VK_ESCAPE,1,0);
            return true;
        }
        k=shell::Delete;
        break;
    case 'W': k=shell::KillWord; break;
    case 'U': k=shell::KillStart; break;
    case 'K': k=shell::KillEnd; break;
    case 'L': output.clear(); shown=false; return true;
    case 'C': clipboard(true); return true;
    case 'V': clipboard(false); store(s); return true;
    }
    if(k<0) return false;
    bool used=editor.key(shell::Key(k));
    store(s);
    if(!used && k==shell::Escape && editor.line.empty()) shown=false;
    if(!used && k==shell::Enter && !editor.line.empty()) { editor.remember(); save(); }
    return used;
}

// The script appends each character. Move it to the caret.
using KeyType=int (__thiscall *)(Byte*,int,int);
KeyType keyType;
int __fastcall type(Byte* master,void*,int key,int character) {
    auto c=current();
    auto s=typing(c) ? typed(c) : nullptr;
    if(!s) return keyType(master,key,character);
    if(character==127) return 1; // Ctrl+Backspace
    sync(s);
    int result=keyType(master,key,character);
    String now=text(s);
    if(now.size()>editor.line.size() && !now.compare(0,editor.line.size(),editor.line)) {
        editor.insert(now.substr(editor.line.size()));
        store(s);
    }
    return result;
}

bool install(Byte* engine) {
    keyType=KeyType(engine+0x4f25);
    load();
    return !memcmp(engine+0x104707,"\xe8\x19\x08\xf0\xff",5) && branch(engine+0x104707,type,5);
}

// The canvas already spans the screen, with the cursor at the prompt.
void draw(Byte* canvas,void* font,float sx,float sy) {
    auto c=current();
    auto s=c ? typed(c) : nullptr;
    if(!s) return;
    sync(s);
    refresh();
    auto p=reinterpret_cast<float*>(canvas+0x38); // OrgX/Y, ClipX/Y, CurX/Y
    auto& color=*reinterpret_cast<DWORD*>(canvas+0x5c);
    const DWORD savedColor=color;
    const float x=p[4],y=p[5],width=p[2];
    auto size=[&](const String& t,int& w,int& h) {
        w=h=0;
        if(t.empty()) return;
        if(nativeExtent(canvas,font,t.c_str(),&w,&h)) { w=std::lround(w*sx); h=std::lround(h*sy); }
        else measure(canvas,font,sx,sy,&w,&h,t.c_str());
    };
    auto extent=[&](const String& t) { int w,h; size(t,w,h); return float(w); };
    auto put=[&](float px,float py,DWORD tint,const String& t) {
        if(t.empty() || px>=width) return;
        color=tint; p[4]=px; p[5]=py;
        print(canvas,font,sx,sy,0,t.c_str());
    };
    int unused,row;
    size(L"W",unused,row);
    constexpr DWORD green=0xff00ff00,white=0xffffffff,gray=0xff808080,red=0xffff5050,cyan=0xff50d0ff,yellow=0xffffe050;

    const String prompt=L"> ";
    const float left=x+extent(prompt);
    // Keep the caret on screen in a long line.
    size_t first=0;
    while(first<editor.caret && left+extent(editor.line.substr(first,editor.caret-first))>width*.9f) ++first;
    put(x,y,green,prompt);
    float at=left;
    // Color each command name by whether the game knows it.
    for(size_t from=0;from<editor.line.size();) {
        size_t bar=std::min(editor.line.find(L'|',from),editor.line.size());
        size_t name=std::min(editor.line.find_first_not_of(L' ',from),bar),end=std::min(editor.line.find(L' ',name),bar);
        DWORD tint=editor.find(editor.line.substr(name,end-name)) ? cyan : red;
        size_t next=std::min(bar+1,editor.line.size());
        for(auto [a,b,shade]:{std::tuple<size_t,size_t,DWORD>{from,end,tint},{end,next,white}}) {
            a=std::max(a,first);
            if(a>=b) continue;
            put(left+extent(editor.line.substr(first,a-first)),y,shade,editor.line.substr(a,b-a));
        }
        from=next;
    }
    at=left+extent(editor.line.substr(first));
    String ghost=editor.suggestion();
    put(at,y,gray,ghost.empty() ? editor.hint() : ghost);
    if(GetTickCount()/500%2==0) put(left+extent(editor.line.substr(first,editor.caret-first)),y,green,L"_");

    auto panel=[&](float top,float height) {
        if(auto back=materialClass ? findObject(materialClass(),reinterpret_cast<void*>(-1),L"ConsoleBK",0) : nullptr)
{
            // One texel per pixel: a stretched tile loses its first texel's share of the height.
            float across=*reinterpret_cast<int*>(canvas+0x64);
            canvasTile(canvas,back,0,top,across,height,0,0,across,height,0,{{1,1,1,1}},{});
        }
    };
    if(int count=int(editor.items.size())) {
        constexpr int visible=10;
        int rows=std::min(count,visible),top=std::clamp(editor.pick-rows/2,0,count-rows);
        bool more=count>rows;
        float height=float(row)*(rows+more),up=y-row*.5f-height;
        panel(up-row*.25f,height+row*.5f);
        float column=0;
        for(int i=0;i<rows;++i) column=std::max(column,extent(editor.items[top+i].text));
        for(int i=0;i<rows;++i) {
            auto& item=editor.items[top+i];
            bool chosen=top+i==editor.pick;
            put(left,up+i*row,chosen?yellow:white,item.text);
            put(left+column+3*row,up+i*row,chosen?yellow:gray,item.note);
        }
        if(more) put(left,up+rows*row,green,std::to_wstring(editor.pick+1)+L" / "+std::to_wstring(count));
    } else if(shown && row>0) {
        // Newest at the bottom, wrapped to the screen.
        size_t rows=std::max(1.f,y*.6f/row);
        std::vector<std::pair<String,DWORD>> lines; // bottom first
        if(scroll) lines.push_back({L"Page Down: "+std::to_wstring(scroll)+L" more",green});
        for(int i=int(output.size())-1-scroll;i>=0 && lines.size()<rows;--i) {
            String rest=output[i];
            DWORD tint=rest.compare(0,2,L"> ") ? white : cyan;
            std::vector<String> parts;
            while(!rest.empty()) {
                size_t n=rest.size();
                for(float w;n>1 && (w=extent(rest.substr(0,n)))>width-left*2;) n=std::clamp<size_t>(n*(width-left*2)/w,1,n-1);
                parts.push_back(rest.substr(0,n));
                rest.erase(0,n);
            }
            for(auto part=parts.rbegin();part!=parts.rend() && lines.size()<rows;++part) lines.push_back({*part,tint});
        }
        float bottom=y-row*.5f;
        panel(bottom-row*(lines.size()+.25f),row*(lines.size()+.5f));
        for(size_t i=0;i<lines.size();++i) put(x+left-extent(prompt),bottom-row*(i+1.f),lines[i].second,lines[i].first);
    }
    color=savedColor; p[4]=x; p[5]=y;
}
}

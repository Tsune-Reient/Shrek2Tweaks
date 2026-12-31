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
std::vector<shell::Item> arguments(const String& command) {
    auto c=shell::find(command);
    if(!c) return {};
    String usage=c->usage;
    if(usage==L"<map>") return maps();
    if(usage==L"<event>" || usage==L"<tag>" || usage==L"<pawn tag>") return tags();
    // <true|false> and similar fixed choices.
    std::vector<shell::Item> out;
    if(usage.find(L'|')!=String::npos)
        for(size_t from=1;from<usage.size();) {
            auto to=usage.find_first_of(L"|>",from);
            out.push_back({usage.substr(from,to-from),L""});
            from=to+1;
        }
    return out;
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
    case VK_DELETE: k=shell::Delete; break;
    case VK_RETURN: k=shell::Enter; break;
    case VK_ESCAPE: k=shell::Escape; break;
    }
    if(ctrl) switch(code) {
    case 'A': k=shell::Home; break;
    case 'E': case 'F': k=shell::End; break;
    case 'W': k=shell::KillWord; break;
    case 'U': k=shell::KillStart; break;
    case 'K': k=shell::KillEnd; break;
    case 'C': clipboard(true); return true;
    case 'V': clipboard(false); store(s); return true;
    }
    if(k<0) return false;
    bool used=editor.key(shell::Key(k));
    store(s);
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
        DWORD tint=shell::find(editor.line.substr(name,end-name)) ? cyan : red;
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

    if(int count=int(editor.items.size())) {
        constexpr int visible=10;
        int rows=std::min(count,visible),top=std::clamp(editor.pick-rows/2,0,count-rows);
        bool more=count>rows;
        float height=float(row)*(rows+more),up=y-row*.5f-height;
        if(auto back=materialClass ? findObject(materialClass(),reinterpret_cast<void*>(-1),L"ConsoleBK",0) : nullptr)
            canvasTile(canvas,back,0,up-row*.25f,float(*reinterpret_cast<int*>(canvas+0x64)),height+row*.5f,
                       0,0,32,32,0,{{1,1,1,1}},{});
        float column=0;
        for(int i=0;i<rows;++i) column=std::max(column,extent(editor.items[top+i].text));
        for(int i=0;i<rows;++i) {
            auto& item=editor.items[top+i];
            bool chosen=top+i==editor.pick;
            put(left,up+i*row,chosen?yellow:white,item.text);
            put(left+column+3*row,up+i*row,chosen?yellow:gray,item.note);
        }
        if(more) put(left,up+rows*row,green,std::to_wstring(editor.pick+1)+L" / "+std::to_wstring(count));
    }
    color=savedColor; p[4]=x; p[5]=y;
}
}

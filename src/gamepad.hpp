#pragma once
namespace pad {
using Text=const wchar_t*;
enum Action { Unbound, Jump, Attack, Potion, Pause, Quit };
constexpr Text labels[]={L"Unbound",L"JUMP",L"ATTACK",L"POTION MENU",L"PAUSE",L"QUIT GAME"};
constexpr Text commands[]={nullptr,L"Jump",L"Fire",bindings::potion,L"EscHandler"};
// Use the two reserved bits for the analog triggers after thresholding.
constexpr WORD lt=0x400,rt=0x800;
int sensitivity=100;
struct Button { Text name; WORD bit; Action initial,action=initial; };
Button buttons[]={
    {L"A",XINPUT_GAMEPAD_A,Jump},{L"B",XINPUT_GAMEPAD_B,Attack},
    {L"X",XINPUT_GAMEPAD_X,Attack},{L"Y",XINPUT_GAMEPAD_Y,Potion},
    {L"LT",lt,Jump},{L"RT",rt,Attack},
    {L"LB",XINPUT_GAMEPAD_LEFT_SHOULDER,Unbound},{L"RB",XINPUT_GAMEPAD_RIGHT_SHOULDER,Unbound},
    {L"L3",XINPUT_GAMEPAD_LEFT_THUMB,Unbound},{L"R3",XINPUT_GAMEPAD_RIGHT_THUMB,Unbound},
    {L"START",XINPUT_GAMEPAD_START,Pause},{L"SHARE / BACK",XINPUT_GAMEPAD_BACK,Unbound}
};
void load() {
    int percent=GetPrivateProfileIntW(L"Gamepad",L"Sensitivity",100,settings);
    sensitivity=percent>=25 && percent<=250 && percent%25==0 ? percent : 100;
    for(auto& b:buttons) {
        wchar_t value[32];
        GetPrivateProfileStringW(L"Gamepad",b.name,L"",value,32,settings);
        b.action=b.initial;
        for(unsigned i=0;i<std::size(labels);i++) if(!_wcsicmp(value,labels[i])) b.action=Action(i);
    }
}
void bind(int index,int action) {
    auto& b=buttons[index];
    if(WritePrivateProfileStringW(L"Gamepad",b.name,labels[action],settings)) b.action=Action(action);
    else log("Cannot save gamepad binding");
}
WORD mask(const XINPUT_GAMEPAD& p) {
    return (p.wButtons&~(lt|rt)) | (p.bLeftTrigger>XINPUT_GAMEPAD_TRIGGER_THRESHOLD?lt:0) |
           (p.bRightTrigger>XINPUT_GAMEPAD_TRIGGER_THRESHOLD?rt:0);
}
unsigned actions(WORD bits) {
    unsigned result=0;
    for(auto& b:buttons) if(bits&b.bit && b.action!=Unbound) result|=1u<<b.action;
    return result;
}
struct Stick { float x,y; };
Stick stick(float x,float y,float dead) {
    float magnitude=std::sqrt(x*x+y*y);
    if(magnitude<=dead) return {};
    float scale=std::min(1.f,(magnitude-dead)/(32767-dead))/magnitude;
    return {x*scale,y*scale};
}
bool hanging(Byte* player) {
    static auto pawn=static_cast<Byte*>(findObject(nullptr,nullptr,L"Engine.Controller.Pawn",0));
    static auto mount=findObject(nullptr,nullptr,L"KWGame.KWPawn.MountHanging",0);
    if(!pawn || !mount) return false;
    auto hero=*reinterpret_cast<Byte**>(player+*reinterpret_cast<int*>(pawn+76));
    // Core!UObject::execGetStateName reads StateFrame->StateNode.
    auto frame=hero ? *reinterpret_cast<Byte**>(hero+12) : nullptr;
    return frame && *reinterpret_cast<void**>(frame+28)==mount;
}
Stick movement(const XINPUT_GAMEPAD& p,bool onVine) {
    int x=bool(p.wButtons&XINPUT_GAMEPAD_DPAD_RIGHT)-bool(p.wButtons&XINPUT_GAMEPAD_DPAD_LEFT);
    int y=bool(p.wButtons&XINPUT_GAMEPAD_DPAD_UP)-bool(p.wButtons&XINPUT_GAMEPAD_DPAD_DOWN);
    if(x || y) return stick(x*32767.f,y*32767.f,0);
    auto walk=stick(p.sThumbLX,p.sThumbLY,XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
    // Climb/drop commits immediately. Require a firm push within 18° of vertical.
    if(onVine && (std::abs(walk.y)<.75f || std::abs(walk.x)*3>std::abs(walk.y))) walk.y=0;
    return walk;
}
using State=DWORD (WINAPI *)(DWORD,XINPUT_STATE*);
State state;
WORD previous;
bool connected;
enum Sony { None, DualShock, DualSense };
Sony sony;
HANDLE device;
XINPUT_GAMEPAD report;
Sony model(DWORD vendor,DWORD product) {
    if(vendor==0x054c) switch(product) {
        case 0x05c4: case 0x09cc: case 0x0ba0: return DualShock;
        case 0x0ce6: case 0x0df2: return DualSense;
    }
    return None;
}
Text buttonName(int index) {
    constexpr Text ps[]={L"CROSS",L"CIRCLE",L"SQUARE",L"TRIANGLE",L"L2",L"R2",L"L1",L"R1",L"L3",L"R3",L"OPTIONS",L"SHARE"};
    static_assert(std::size(ps)==std::size(buttons));
    if(!sony) return buttons[index].name;
    return index==11 && sony==DualSense ? L"CREATE" : ps[index];
}
std::wstring prompt(Text action) {
    if(!wcscmp(action,L"Turn")) return L"RIGHT STICK";
    if(!wcscmp(action,L"Shimmy")) return L"LEFT STICK / D-PAD LEFT OR RIGHT";
    if(!wcscmp(action,L"Move")) return L"LEFT STICK / D-PAD";
    if(!wcscmp(action,L"MoveForward")) return L"LEFT STICK UP / D-PAD UP";
    if(!wcscmp(action,L"MoveBackward")) return L"LEFT STICK DOWN / D-PAD DOWN";
    if(!wcscmp(action,L"StrafeLeft")) return L"LEFT STICK LEFT / D-PAD LEFT";
    if(!wcscmp(action,L"StrafeRight")) return L"LEFT STICK RIGHT / D-PAD RIGHT";
    bool skip=!wcscmp(action,L"Skip");
    std::wstring result;
    for(int i=0;i<int(std::size(buttons));++i) {
        auto& b=buttons[i];
        if(skip ? !(b.bit&(XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_START)) :
           b.action==Unbound || b.action==Quit || wcscmp(commands[b.action],action)) continue;
        if(!result.empty()) result+=L" / ";
        result+=buttonName(i);
    }
    return result.empty()?language::caption(labels[Unbound]):result;
}
// Sony USB, Bluetooth extended and Bluetooth basic reports have different
// prefixes. Normalize them before edge detection so menus share one mapping.
bool decode(Sony kind,const Byte* data,UINT size,XINPUT_GAMEPAD& p) {
    if(!kind || size<10) return false;
    bool sense=kind==DualSense && (*data==0x31 || (*data==1 && size>=64));
    if(*data==0x11 && kind==DualShock && size>=78) data+=3;
    else if(*data==0x31 && sense && size>=78) data+=2;
    else if(*data==1) ++data;
    else return false;
    auto b=data+(sense?7:4);
    constexpr WORD hats[]={1,9,8,10,2,6,4,5};
    int hat=b[0]&15;
    p.wButtons=hat<8? hats[hat]:0;
    if(b[0]&16) p.wButtons|=XINPUT_GAMEPAD_X;
    if(b[0]&32) p.wButtons|=XINPUT_GAMEPAD_A;
    if(b[0]&64) p.wButtons|=XINPUT_GAMEPAD_B;
    if(b[0]&128) p.wButtons|=XINPUT_GAMEPAD_Y;
    if(b[1]&1) p.wButtons|=XINPUT_GAMEPAD_LEFT_SHOULDER;
    if(b[1]&2) p.wButtons|=XINPUT_GAMEPAD_RIGHT_SHOULDER;
    if(b[1]&16) p.wButtons|=XINPUT_GAMEPAD_BACK;
    if(b[1]&32) p.wButtons|=XINPUT_GAMEPAD_START;
    p.wButtons|=b[1]&0xc0;
    p.bLeftTrigger=data[sense?4:7]; p.bRightTrigger=data[sense?5:8];
    p.sThumbLX=data[0]*257-32768; p.sThumbLY=32767-data[1]*257;
    p.sThumbRX=data[2]*257-32768; p.sThumbRY=32767-data[3]*257;
    return true;
}
void listen(HWND window) {
    RAWINPUTDEVICE gamepad{1,5,RIDEV_DEVNOTIFY,window};
    if(!RegisterRawInputDevices(&gamepad,1,sizeof gamepad)) log("PlayStation raw input unavailable");
}
void raw(UINT msg,WPARAM key,LPARAM flags) {
    if(msg==WM_INPUT_DEVICE_CHANGE) {
        if(key==GIDC_REMOVAL && HANDLE(flags)==device) {
            device=nullptr; sony=None; connected=false;
            mouseKeyboard();
        }
        return;
    }
    alignas(RAWINPUT) Byte buffer[1024];
    UINT size=sizeof buffer;
    auto input=reinterpret_cast<RAWINPUT*>(buffer);
    UINT bytes=GetRawInputData(HRAWINPUT(flags),RID_INPUT,buffer,&size,sizeof(RAWINPUTHEADER));
    if(bytes==UINT(-1) || bytes<offsetof(RAWINPUT,data.hid.bRawData) || input->header.dwType!=RIM_TYPEHID) return;
    auto& hid=input->data.hid;
    if(!hid.dwCount || !hid.dwSizeHid || hid.dwCount>(bytes- offsetof(RAWINPUT,data.hid.bRawData))/hid.dwSizeHid) return;
    HANDLE source=input->header.hDevice;
    Sony kind=sony;
    if(source!=device) {
        RID_DEVICE_INFO info{};
        size=info.cbSize=sizeof info;
        if(GetRawInputDeviceInfoW(source,RIDI_DEVICEINFO,&info,&size)==UINT(-1)) return;
        kind=model(info.hid.dwVendorId,info.hid.dwProductId);
    }
    if(!decode(kind,hid.bRawData+(hid.dwCount-1)*hid.dwSizeHid,hid.dwSizeHid,report)) return;
    if(source!=device) {
        log(kind==DualSense?"Gamepad: DualSense":"Gamepad: DualShock 4");
        previous=mask(report);
        device=source; sony=kind;
    }
}
XINPUT_GAMEPAD poll() {
    static DWORD port,nextScan;
    XINPUT_STATE s{};
    if(!display::window || GetForegroundWindow()!=display::window) return {};
    if(sony) { connected=true; return report; }
    if(!state) return {};
    if(connected) {
        if(!state(port,&s)) return s.Gamepad;
        connected=false;
        mouseKeyboard();
    }
    DWORD now=GetTickCount();
    if(nextScan && LONG(now-nextScan)<0) return {};
    nextScan=now+1000;
    for(port=0;port<XUSER_MAX_COUNT;port++) if(!state(port,&s)) {
        connected=true;
        previous=mask(s.Gamepad); // plugging in with Share held must not exit
        return s.Gamepad;
    }
    return {};
}
void observe(const XINPUT_GAMEPAD& p) {
    static Stick left{},right{};
    auto l=stick(p.sThumbLX,p.sThumbLY,XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
    auto r=stick(p.sThumbRX,p.sThumbRY,XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
    auto moved=[](Stick a,Stick b) {
        return (a.x || a.y) && ((!b.x && !b.y) || std::abs(a.x-b.x)>.04f || std::abs(a.y-b.y)>.04f);
    };
    if((mask(p)&~previous) || moved(l,left) || moved(r,right)) active=true;
    left=l; right=r;
}
XINPUT_GAMEPAD sample() {
    auto p=poll();
    observe(p);
    return p;
}
void** output;
using IsA=int (__thiscall *)(void*,void*);
IsA isA;
unsigned held;
// Engine.PlayerInput never copies turn/pitch to the fields BaseCam reads.
// Supply only the stick contribution on those profiles, including release.
bool genericLook(Stick look) {
    auto player=*reinterpret_cast<Byte**>(display::viewportPtr+0x34);
    if(!objectClass || !player) return false;
    static auto shrek=findObject(nullptr,nullptr,L"SHGame.ShrekController",0);
    if(!isA || !shrek || !isA(player,shrek)) return false;
    static auto input=static_cast<Byte*>(findObject(nullptr,nullptr,L"Engine.PlayerController.PlayerInput",0));
    static auto generic=findObject(nullptr,nullptr,L"Engine.PlayerInput",0);
    static auto yaw=static_cast<Byte*>(findObject(nullptr,nullptr,L"KWGame.KWHeroController.savedATurn",0));
    static auto pitch=static_cast<Byte*>(findObject(nullptr,nullptr,L"KWGame.KWHeroController.savedALookUp",0));
    if(!input || !yaw || !pitch) return false;
    auto offset=[](Byte* prop){return *reinterpret_cast<int*>(prop+76);};
    auto instance=*reinterpret_cast<Byte**>(player+offset(input));
    if(!instance || objectClass(instance)!=generic) return false;
    *reinterpret_cast<float*>(player+offset(yaw))=look.x*4320;
    *reinterpret_cast<float*>(player+offset(pitch))=look.y*2100;
    return true;
}
bool looking;
void gameplay(Byte* input,void* out,float dt,const XINPUT_GAMEPAD& p) {
    WORD bits=mask(p);
    constexpr WORD skipButtons=XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_START;
    WORD skipPressed=bits&~previous&skipButtons;
    unsigned down=actions(bits),pressed=down&~actions(previous);
    previous=bits;
    auto& action=*reinterpret_cast<int*>(input+0xeac);
    auto& delta=*reinterpret_cast<float*>(input+0xeb0);
    auto send=[&](Text command,int event,float amount=0) {
        action=event; delta=amount;
        bindings::exec(input,command,out);
    };
    if(skipPressed) {
        // Skip is physical, independent of gameplay remaps. Consume the press
        // through the handoff so it cannot jump or pause on the first frame.
        bool book=tutorial::skipBook();
        if(book || camera::cinematic()) {
            pressed&=actions(bits&~skipPressed);
            if(!book) send(bindings::skip,1);
        } else if(!(pressed&(1u<<Pause))) {
            // EscHandler already stops movies. Never bypass a spoken hint.
            send(bindings::stopMovie,1);
        }
    }
    for(int i=Jump;i<=Pause;i++) {
        unsigned bit=1u<<i;
        if(pressed&bit) send(commands[i],1);
        if(held&bit && !(down&bit)) send(commands[i],3);
    }
    held=(held|pressed)&down&((1u<<Jump)|(1u<<Attack));
    if((pressed&(1u<<Quit)) && !camera::activeScene()) PostMessageW(display::window,WM_CLOSE,0,0);
    auto walk=movement(p,p.sThumbLY && hanging(*reinterpret_cast<Byte**>(display::viewportPtr+0x34)));
    if(walk.x) send(walk.x<0?L"StrafeLeft":L"StrafeRight",2,dt*std::abs(walk.x));
    if(walk.y) send(walk.y<0?L"MoveBackward":L"MoveForward",2,dt*std::abs(walk.y));
    // ReadInput scales by 20/dt; ShPlayerInput multiplies these two axes
    // by dt again before UpdateRotation. Arrow axes can instead steer a pawn.
    auto look=stick(p.sThumbRX,p.sThumbRY,XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
    float rate=sensitivity*.01f;
    if(looking || look.x || look.y) {
        looking=look.x || look.y;
        if(!genericLook({look.x*rate,look.y*rate})) {
            if(look.x) send(L"Axis aTurn Speed=1.2",2,look.x*rate);
            if(look.y) send(L"Axis aLookUp Speed=1.05",2,look.y*rate);
        }
    }
    action=0; delta=0;
}
// Dispatch before the world ticks: entering pause inside ReadInput freezes
// book animation. A closed GUI stack does not necessarily draw a final frame.
void tick(float dt) {
    auto vp=display::viewportPtr;
    if(!vp || !output || !*output || !findObject || !*reinterpret_cast<void**>(vp+0x34)) return;
    auto input=*reinterpret_cast<Byte**>(vp+0x70);
    if(!input) return;
    static auto prop=static_cast<Byte*>(findObject(nullptr,nullptr,L"Engine.Player.GUIController",0));
    if(!prop) return;
    auto gui=*reinterpret_cast<Byte**>(vp+*reinterpret_cast<int*>(prop+76));
    if(gui && *reinterpret_cast<int*>(gui+0x54)>0) {
        if(held || looking) {
            WORD saved=previous;
            gameplay(input,*output,0,{});
            previous=saved;
        }
        return;
    }
    editingSlider=false;
    auto p=sample();
    if(connected || held || looking) gameplay(input,*output,dt,p);
}
void install() {
    isA=reinterpret_cast<IsA>(DWORD(GetProcAddress(GetModuleHandleW(L"Core.dll"),"?IsA@UObject@@QBEHPAVUClass@@@Z")));
    output=reinterpret_cast<void**>(GetProcAddress(GetModuleHandleW(L"Core.dll"),"?GLog@@3PAVFOutputDevice@@A"));
    for(auto name:{L"xinput1_4.dll",L"xinput1_3.dll",L"xinput9_1_0.dll"}) {
        auto dll=LoadLibraryExW(name,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(dll) state=reinterpret_cast<State>(DWORD(GetProcAddress(dll,"XInputGetState")));
        if(state) break;
    }
    if(!output) log("Gamepad input unavailable");
    else log(state?"Gamepad: XInput and PlayStation HID active":"Gamepad: PlayStation HID only");
    load();
}

struct Point {
    float x,y;
    bool slider;
    bool centered(float px,float py) const { return std::abs(x-px)<4 && std::abs(y-py)<4; }
};
using SetFocus=void (__thiscall *)(Byte*,Byte*);
SetFocus focusSlider;
bool requestFocus;
std::vector<Point> targets;
// Record only geometry, never a widget pointer that could outlive its page.
void __fastcall __attribute__((force_align_arg_pointer)) button(void* style,void*,Byte* canvas,int mode,float x,float y,float w,float h) {
    if(connected && !advanced && mode!=4 && w>0 && h>0 && w<*reinterpret_cast<int*>(canvas+0x64)*.9f)
        targets.push_back({x+w/2,y+h/2,false});
    drawStyle(style,canvas,mode,x,y,w,h);
}
int neighbor(float x,float y,int dx,int dy) {
    int best=-1;
    float score=INFINITY;
    for(int i=0;i<int(targets.size());i++) {
        float a=targets[i].x-x,b=targets[i].y-y;
        float along=dx*a+dy*b,across=std::abs(dx*b-dy*a);
        if(along<=2 || across>along*2) continue;
        float cost=along+across*3;
        if(cost<score) { score=cost; best=i; }
    }
    return best;
}
int navigate(float x,float y,int dx,int dy,int shoulder,int width,int height) {
    // Buttons draw back-to-front, not in reading order.
    std::sort(targets.begin(),targets.end(),[](Point a,Point b){
        return a.y==b.y ? a.x<b.x : a.y<b.y;
    });
    int count=int(targets.size());
    auto at=std::find_if(targets.begin(),targets.end(),[&](Point t){ return t.centered(x,y); });
    if(at==targets.end()) return dy<0 || dx<0 || shoulder<0 ? count-1 : 0;
    if(shoulder) return (int(at-targets.begin())+count+shoulder)%count;
    int next=neighbor(x,y,dx,dy);
    if(next<0) next=neighbor(dx>0?0:dx<0?width:x,dy>0?0:dy<0?height:y,dx,dy);
    return next<0?int(at-targets.begin()):next;
}
Byte direction(const XINPUT_GAMEPAD& p,DWORD now) {
    static Byte last;
    static DWORD next;
    Byte key=0;
    if(p.wButtons&XINPUT_GAMEPAD_DPAD_UP) key=VK_UP;
    else if(p.wButtons&XINPUT_GAMEPAD_DPAD_DOWN) key=VK_DOWN;
    else if(p.wButtons&XINPUT_GAMEPAD_DPAD_LEFT) key=VK_LEFT;
    else if(p.wButtons&XINPUT_GAMEPAD_DPAD_RIGHT) key=VK_RIGHT;
    else if(std::max(std::abs(int(p.sThumbLX)),std::abs(int(p.sThumbLY)))>16000)
        key=std::abs(int(p.sThumbLX))>std::abs(int(p.sThumbLY)) ? (p.sThumbLX>0?VK_RIGHT:VK_LEFT) : (p.sThumbLY>0?VK_UP:VK_DOWN);
    if(key==last && LONG(now-next)<0) return 0;
    next=now+(key==last?140:360);
    last=key;
    return key;
}
using NativeKey=int (__thiscall *)(Byte*,Byte*,Byte*,float);
NativeKey nativeKey;
using Click=int (__thiscall *)(Byte*,Byte*);
Click click;
Byte* field(Byte* page,Text type,Text name) {
    wchar_t path[96];
    swprintf(path,96,L"SHGame.%ls.%ls",type,name);
    auto prop=static_cast<Byte*>(findObject(nullptr,nullptr,path,0));
    return prop?*reinterpret_cast<Byte**>(page+*reinterpret_cast<int*>(prop+76)):nullptr;
}
// The gallery is recreated after every popup. Restore the last thumbnail
// by geometry, never by retaining a button from the old page.
const Point* posterTarget(float x,float y) {
    const Point* first=nullptr;
    for(auto& t:targets) {
        if(t.centered(x,y)) return &t;
        if(!first || t.y<first->y || (t.y==first->y && t.x<first->x)) first=&t;
    }
    return first;
}
void move(Byte* controller,Byte* vp,int book,float x,float y) {
    *reinterpret_cast<float*>(controller+0xac)=x;
    *reinterpret_cast<float*>(controller+0xb0)=y;
    // NativeKeyEvent calls LookUnderCursor after updating the two axes.
    // Warping the OS pointer alone skips MenuStateChange and save previews.
    using Look=void (__thiscall *)(Byte*,float,float);
    (*reinterpret_cast<Look**>(controller))[0x88/4](controller,0,0);
    int width=*reinterpret_cast<int*>(vp+0x8c),height=*reinterpret_cast<int*>(vp+0x90);
    x+=(width-book)/2;
    *reinterpret_cast<float*>(vp+0x40)=x;
    *reinterpret_cast<float*>(vp+0x44)=y;
    RECT client;
    if(width && height && GetClientRect(display::window,&client)) {
        POINT pt{LONG(x*client.right/width),LONG(y*client.bottom/height)};
        display::pointer.valid=false;
        warp=pt;
        if(ClientToScreen(display::window,&pt)) SetCursorPos(pt.x,pt.y);
    }
}
}

#pragma once
#include "focus.hpp"
namespace pad {
void listen(HWND);
void raw(UINT,WPARAM,LPARAM);
bool active,editingSlider;
POINT warp;
void mouseKeyboard() {
    active=editingSlider=false;
}
}
namespace display {
enum Mode { borderless, fullscreen, windowed };
constexpr const wchar_t* names[]={L"Borderless Fullscreen",L"Fullscreen",L"Windowed"};
Mode mode=borderless;
HWND window;
Byte *device,*viewportPtr;
int width,height;
bool menuVisible,migrate,restoreBook;
backgroundFocus::Policy focusPolicy;
constexpr UINT change=WM_APP+0x532, refreshGamma=WM_APP+0x533;
constexpr UINT updateSettings=WM_APP+0x534, changeRate=WM_APP+0x535;
std::vector<int> rates{60};
int preferredRate,selectedRate,desktopRate;
using SetRes=int (__thiscall *)(Byte*,Byte*,int,int,int,int,int);
SetRes original;

bool validSize(int w,int h) {
    return w>=320 && h>=200 && w<=16384 && h<=16384;
}

void load() {
    wchar_t value[48];
    GetPrivateProfileStringW(L"Video",L"DisplayMode",names[0],value,48,settings);
    mode=borderless;
    for(int i=0;i<3;i++) if(!_wcsicmp(value,names[i])) mode=Mode(i);
    preferredRate=GetPrivateProfileIntW(L"Video",L"RefreshRate",0,settings);
    if(preferredRate<=1) preferredRate=0;
    width=GetPrivateProfileIntW(L"Video",L"ResolutionWidth",0,settings);
    height=GetPrivateProfileIntW(L"Video",L"ResolutionHeight",0,settings);
    migrate=!width && !height && mode!=fullscreen;
    if(migrate) {
        width=GetPrivateProfileIntW(L"Video",mode==windowed ? L"WindowWidth":L"BorderlessWidth",0,settings);
        height=GetPrivateProfileIntW(L"Video",mode==windowed ? L"WindowHeight":L"BorderlessHeight",0,settings);
    }
    if(!validSize(width,height)) width=height=0;
}

void remember(int w,int h) {
    if(!validSize(w,h) || (!migrate && w==width && h==height)) return;
    width=w; height=h;
    wchar_t x[16],y[16];
    swprintf(x,16,L"%d",w);
    swprintf(y,16,L"%d",h);
    migrate=!WritePrivateProfileStringW(L"Video",L"ResolutionWidth",x,settings) ||
            !WritePrivateProfileStringW(L"Video",L"ResolutionHeight",y,settings);
    if(migrate) log("Unable to save resolution");
}

// WinDrv sets the native cursor inside WM_MOUSEMOVE as well as WM_SETCURSOR.
// Suppress the show itself instead of hiding it again after every mouse event.
HCURSOR WINAPI setCursor(HCURSOR cursor) {
    if(mode==borderless && window && GetForegroundWindow()==window) cursor=nullptr;
    return SetCursor(cursor);
}

MONITORINFOEXW monitor(HWND hwnd) {
    MONITORINFOEXW m{};
    m.cbSize=sizeof m;
    if(!GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&m))
        m.rcWork=m.rcMonitor={0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)};
    return m;
}

int rateCount() { return int(rates.size()); }
int rateIndex() { return selectedRate; }
int rateAt(int index) { return rates[index]; }

void chooseRate(int index) {
    if(mode==fullscreen && window && index>=0 && index<rateCount())
        PostMessageW(window,changeRate,rateAt(index),0);
}

int currentRate(HWND hwnd) {
    auto m=monitor(hwnd);
    DEVMODEW dm{};
    dm.dmSize=sizeof dm;
    if(EnumDisplaySettingsW(*m.szDevice ? m.szDevice : nullptr,ENUM_CURRENT_SETTINGS,&dm)
       && dm.dmDisplayFrequency>1) return int(dm.dmDisplayFrequency);
    return 60;
}

void updateRates(Byte* d,HWND hwnd) {
    rates.clear();
    selectedRate=0;
    if(mode!=fullscreen) {
        desktopRate=0;
        rates.push_back(currentRate(hwnd));
        return;
    }
    // SetRes enumerates IDirect3D8 modes into this TArray. Match the actual
    // backbuffer: the renderer can substitute a nearby resolution.
    auto modes=*reinterpret_cast<D3DDISPLAYMODE**>(d+0x466c);
    int count=*reinterpret_cast<int*>(d+0x4670);
    auto back=reinterpret_cast<UINT*>(d+0x46d0);
    for(int i=0;i<count;i++) {
        const auto& m=modes[i];
        if(m.Width==back[0] && m.Height==back[1] && UINT(m.Format)==back[2] && m.RefreshRate>1)
            rates.push_back(int(m.RefreshRate));
    }
    int hz=*reinterpret_cast<int*>(d+0x46fc);
    if(hz<=1) hz=currentRate(hwnd);
    rates.push_back(hz);
    std::sort(rates.begin(),rates.end());
    rates.erase(std::unique(rates.begin(),rates.end()),rates.end());
    selectedRate=int(std::lower_bound(rates.begin(),rates.end(),hz)-rates.begin());
}

// The renderer builds its mode list inside SetRes, too late to fix a stale request.
template<class Enumerate>
void resolveSize(const MONITORINFOEXW& m,int& w,int& h,Enumerate enumerate) {
    int bestW=m.rcMonitor.right-m.rcMonitor.left,bestH=m.rcMonitor.bottom-m.rcMonitor.top;
    if(w==bestW && h==bestH) return;
    DEVMODEW dm{};
    dm.dmSize=sizeof dm;
    DWORD i=0;
    for(;enumerate(*m.szDevice ? m.szDevice : nullptr,i,&dm);++i) {
        int x=dm.dmPelsWidth,y=dm.dmPelsHeight;
        if(x==w && y==h) return;
        if(validSize(x,y) && x*y>bestW*bestH) { bestW=x; bestH=y; }
    }
    if(i && validSize(bestW,bestH)) { w=bestW; h=bestH; }
}

void fitWindow(RECT work,int& w,int& h) {
    RECT frame{};
    AdjustWindowRect(&frame,WS_OVERLAPPEDWINDOW,FALSE);
    int maxW=work.right-work.left-frame.right+frame.left;
    int maxH=work.bottom-work.top-frame.bottom+frame.top;
    if(w>maxW || h>maxH) {
        double ratio=std::min(double(maxW)/w,double(maxH)/h);
        w=int(w*ratio)&~3; h=int(h*ratio)&~1;
    }
}

int __fastcall __attribute__((force_align_arg_pointer))
setRes(Byte* d,void*,Byte* vp,int w,int h,int full,int bytes,int save) {
    if(!vp) return original(d,vp,w,h,full,bytes,save);
    // UWindowsViewport::OpenWindow stores its WWindow at +0x198.
    auto wrapper=*reinterpret_cast<Byte**>(vp+0x198);
    HWND hwnd=wrapper ? *reinterpret_cast<HWND*>(wrapper+4) : nullptr;
    if(!hwnd) return original(d,vp,w,h,full,bytes,save);
    if(!window || !validSize(w,h)) {
        if(width) {
            w=width; h=height;
            resolveSize(monitor(hwnd),w,h,EnumDisplaySettingsW);
        } else if(mode==borderless || !validSize(w,h)) {
            auto r=monitor(hwnd).rcMonitor;
            w=r.right-r.left; h=r.bottom-r.top;
        }
    }
    // Keep the requested resolution separate from the fitted window. Native
    // D3D8 cannot stretch to the smaller frame without the Present hook.
    int requestedW=w,requestedH=h;
    if(mode==windowed && !scale::factory) fitWindow(monitor(hwnd).rcWork,w,h);
    // D3DDrv SetRes (0x100164e7) ignores DesiredRefreshRate at or below
    // 60 Hz unless OverrideDesktopRefreshRate is set. Keep both changes local.
    int ok;
    if(mode==fullscreen) {
        if(!desktopRate) desktopRate=currentRate(hwnd);
        auto& desired=*reinterpret_cast<int*>(d+0x4158);
        auto& overrideDesktop=*reinterpret_cast<int*>(d+0x4134);
        int oldDesired=desired,oldOverride=overrideDesktop;
        desired=preferredRate ? preferredRate : desktopRate;
        overrideDesktop=1;
        ok=original(d,vp,w,h,1,bytes,save);
        desired=oldDesired;
        overrideDesktop=oldOverride;
    } else ok=original(d,vp,w,h,0,bytes,save);
    if(!ok) return ok;
    restoreBook=menuVisible;
    updateRates(d,hwnd);
    if(!window && advancedConfig::generated) PostMessageW(hwnd,updateSettings,0,1);
    if(hwnd!=window) { pad::listen(hwnd); focusPolicy={}; }
    device=d; viewportPtr=vp; window=hwnd;
    remember(requestedW,requestedH);
    scale::fillClient=mode==borderless;
    if(mode!=fullscreen) {
        // Leaving exclusive fullscreen restores the desktop during SetRes.
        auto m=monitor(hwnd);
        auto rect=m.rcMonitor;
        LONG style=GetWindowLongW(hwnd,GWL_STYLE);
        if(mode==borderless) {
            style=(style & ~WS_OVERLAPPEDWINDOW)|WS_POPUP;
        } else {
            fitWindow(m.rcWork,w,h);
            scale::fillClient=w!=requestedW || h!=requestedH;
            style=(style & ~WS_POPUP)|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
            rect={0,0,w,h};
            AdjustWindowRect(&rect,style,FALSE);
            OffsetRect(&rect,(m.rcWork.left+m.rcWork.right-rect.right-rect.left)/2,
                             (m.rcWork.top+m.rcWork.bottom-rect.bottom-rect.top)/2);
        }
        // Match WinDrv::ResizeViewport's hold around MoveWindow. Otherwise
        // WM_SIZE can re-enter SetRes while the window frame is changing.
        auto& hold=*reinterpret_cast<int*>(vp+0x1a8);
        ++hold;
        SetWindowLongW(hwnd,GWL_STYLE,style);
        SetWindowPos(hwnd,HWND_NOTOPMOST,rect.left,rect.top,rect.right-rect.left,
                     rect.bottom-rect.top,SWP_FRAMECHANGED|SWP_NOACTIVATE);
        --hold;
    }
    if(mode==borderless && GetForegroundWindow()==hwnd) SetCursor(nullptr);
    // D3DDrv applies gamma before the frame and focus changes have settled.
    PostMessageW(hwnd,refreshGamma,0,0);
    char line[120];
    snprintf(line,sizeof line,"Display mode %d: %dx%d at %d Hz",mode,requestedW,requestedH,rateAt(rateIndex()));
    log(line);
    return ok;
}

// Dispatch on the window thread after the GUI input and rendering stack unwinds.
void apply(Mode next) {
    if(!device || !viewportPtr || scale::active || mode==next) return;
    Mode previous=mode;
    mode=next;
    if(setRes(device,nullptr,viewportPtr,width,height,next==fullscreen,0,1)) {
        if(!WritePrivateProfileStringW(L"Video",L"DisplayMode",names[mode],settings))
            log("Unable to save display mode");
    } else {
        mode=previous;
        log("Display mode change failed");
        setRes(device,nullptr,viewportPtr,width,height,mode==fullscreen,0,0);
    }
}

void applyRate(int hz) {
    if(mode!=fullscreen || scale::active || !std::binary_search(rates.begin(),rates.end(),hz)) return;
    int previous=preferredRate,active=rateAt(rateIndex());
    preferredRate=hz;
    if(hz!=active && (!setRes(device,nullptr,viewportPtr,width,height,1,0,0) || rateAt(rateIndex())!=hz)) {
        preferredRate=active;
        log("Refresh rate change failed");
        setRes(device,nullptr,viewportPtr,width,height,1,0,0);
        preferredRate=previous;
        return;
    }
    wchar_t value[16];
    swprintf(value,16,L"%d",hz);
    if(!WritePrivateProfileStringW(L"Video",L"RefreshRate",value,settings))
        log("Unable to save refresh rate");
}

// Core's SET visits existing instances, calls PostEditChange and updates the
// class default. Do this between frames, never inside a GUI draw or input call.
void applySettings(int id,bool initial) {
    using namespace advancedConfig;
    if(initial) {
        advancedConfig::load();
        if(!ready) return;
    }
    auto core=GetModuleHandleW(L"Core.dll");
    using Exec=int (__cdecl *)(Text,void*);
    auto exec=reinterpret_cast<Exec>(DWORD(GetProcAddress(core,"?StaticExec@UObject@@SAHPBGAAVFOutputDevice@@@Z")));
    auto output=reinterpret_cast<void**>(GetProcAddress(core,"?GLog@@3PAVFOutputDevice@@A"));
    if(!exec || !output || !*output) { log("Cannot update live properties"); return; }
    auto set=[&](Text section,Text key,Text value) {
        wchar_t command[192];
        swprintf(command,192,L"SET %ls %ls %ls",wcsrchr(section,L'.')+1,key,value);
        exec(command,*output);
    };
    for(int i=1;i<count;i++) {
        const auto& f=fields[i];
        if((id==i || (!id && (initial || quality(f)))) && f.index<f.count()) {
            set(f.section,f.key,f.values[f.index]);
        }
    }
    if(!id) {
        for(Text key:{L"TextureDetailInterface",L"TextureDetailTerrain",L"TextureDetailWeaponSkin",
                      L"TextureDetailPlayerSkin",L"TextureDetailWorld",L"TextureDetailRenderMap",L"TextureDetailLightmap"})
            set(client,key,L"UltraHigh");
    }
    if((!id || fields[id].page==Video) && device && viewportPtr && !scale::active) {
        if(!setRes(device,nullptr,viewportPtr,width,height,mode==fullscreen,0,0))
            log("Failed to refresh video settings");
    }
}

struct Pointer {
    POINT last{};
    float x=0,y=0;
    bool valid=false;
    POINT move(POINT p,int width,int height) {
        if(!valid || abs(p.x-last.x)>width/3 || abs(p.y-last.y)>height/3) {
            x=p.x; y=p.y; valid=true;
        } else {
            x=std::clamp(x+(p.x-last.x)*width/1920.f,0.f,float(width-1));
            y=std::clamp(y+(p.y-last.y)*height/1080.f,0.f,float(height-1));
        }
        last={LONG(std::lround(x)),LONG(std::lround(y))};
        return last;
    }
} pointer;

LRESULT __fastcall __attribute__((force_align_arg_pointer))
dispatch(Byte* self,void*,UINT msg,WPARAM key,LPARAM flags) {
    HWND hwnd=*reinterpret_cast<HWND*>(self+4);
    if(hwnd==window && window) {
        if(msg==WM_INPUT || msg==WM_INPUT_DEVICE_CHANGE) pad::raw(msg,key,flags);
        if(msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN || msg==WM_LBUTTONDOWN || msg==WM_RBUTTONDOWN ||
           msg==WM_MBUTTONDOWN || msg==WM_XBUTTONDOWN || msg==WM_MOUSEWHEEL) pad::mouseKeyboard();
        if(msg==change && key<3) { apply(Mode(key)); return 0; }
        if(msg==changeRate) { applyRate(int(key)); return 0; }
        if(msg==updateSettings && key<advancedConfig::count) { applySettings(int(key),flags!=0); return 0; }
        if(msg==refreshGamma) {
            if(GetForegroundWindow()==hwnd && !IsIconic(hwnd) &&
               *reinterpret_cast<Byte**>(viewportPtr+0x74)==device) {
                using UpdateGamma=void (__thiscall *)(Byte*,Byte*);
                auto table=*reinterpret_cast<UpdateGamma**>(device);
                table[0x88/4](device,viewportPtr);
            }
            return 0;
        }
        if(msg==WM_DESTROY) { window=nullptr; viewportPtr=device=nullptr; desktopRate=0; focusPolicy={}; }
        if(msg==WM_SIZE && key==SIZE_MINIMIZED) focusPolicy.minimized=true;
        if(msg==WM_KILLFOCUS || msg==WM_SIZE) pointer.valid=false;
        if(msg==WM_SETFOCUS) restoreBook=menuVisible;
        // WinDrv otherwise feeds the restored client size back into SETRES.
        if(msg==WM_SIZE && key==SIZE_RESTORED && scale::fillClient)
            flags=MAKELPARAM(width,height);
        if(msg==WM_SETCURSOR && LOWORD(flags)==HTCLIENT && (mode==borderless || pad::active) && GetForegroundWindow()==hwnd) {
            SetCursor(nullptr);
            return TRUE;
        }
        if(msg==WM_MOUSEMOVE) {
            // WinDrv samples GetCursorPos directly. Keep the system pointer and
            // the game's hover/click position together, only inside the menu.
            RECT r;
            POINT p;
            if(menuVisible && viewportPtr && GetForegroundWindow()==hwnd && GetClientRect(hwnd,&r)
               && GetCursorPos(&p) && ScreenToClient(hwnd,&p) && PtInRect(&r,p)) {
                if(pad::active && (p.x!=pad::warp.x || p.y!=pad::warp.y)) pad::mouseKeyboard();
                POINT next=pointer.move(p,r.right,r.bottom);
                if(!PtInRect(&r,next)) pointer.valid=false;
                else if((next.x!=p.x || next.y!=p.y) && ClientToScreen(hwnd,&next))
                    SetCursorPos(next.x,next.y);
            } else pointer.valid=false;
        }
    }
    auto previousSkip=backgroundFocus::skipViewport;
    backgroundFocus::skipViewport=nullptr;
    if(msg==WM_ACTIVATE && hwnd==window && viewportPtr && focusPolicy.suppress(
        mode==fullscreen || (*reinterpret_cast<DWORD*>(viewportPtr+0x1ac)&1),
        LOWORD(key)!=WA_INACTIVE,HIWORD(key)!=0 || IsIconic(hwnd)))
        backgroundFocus::skipViewport=viewportPtr;
    auto result=viewport::dispatch(self,nullptr,msg,key,flags);
    backgroundFocus::skipViewport=previousSkip;
    if(msg==WM_MOUSEMOVE && hwnd==window && scale::fillClient && viewportPtr && GetForegroundWindow()==hwnd) {
        RECT client;
        POINT p;
        if(GetClientRect(hwnd,&client) && GetCursorPos(&p) && ScreenToClient(hwnd,&p) &&
           PtInRect(&client,p)) {
            *reinterpret_cast<float*>(viewportPtr+0x40)=float(p.x)*(*reinterpret_cast<int*>(viewportPtr+0x8c))/client.right;
            *reinterpret_cast<float*>(viewportPtr+0x44)=float(p.y)*(*reinterpret_cast<int*>(viewportPtr+0x90))/client.bottom;
        }
    }
    return result;
}
}

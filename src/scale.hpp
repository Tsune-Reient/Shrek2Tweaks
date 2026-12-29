#pragma once
// Included with the C Direct3D interfaces. Only the wrapper's Direct3DCreate9
// import is intercepted. Keep the game's swap chain and movie locks native.
namespace scale {
using Device=IDirect3DDevice9;
using Target=IDirect3DSurface9;
using Api=IDirect3D9;
decltype(&Direct3DCreate9) factory;
IDirect3D9Vtbl apiOriginal;
IDirect3DDevice9Vtbl original;
Device* device;
Target* video;
UINT videoWidth,videoHeight;
Target *color, *depth, *intermediate, *back, *z;
D3DSURFACE_DESC output{}, large{};
D3DVIEWPORT9 logical{};
bool active, bound, busy;
int percent=100, scenePercent=100;
int sharpness;
bool reverseDepth=true;
constexpr int step=25, maximum=400;
const wchar_t* multiplier(int value) {
    static constexpr const wchar_t* labels[]={L"1",L"1.25",L"1.5",L"1.75",L"2",
        L"2.25",L"2.5",L"2.75",L"3",L"3.25",L"3.5",L"3.75",L"4"};
    static_assert(sizeof(labels)/sizeof(*labels)==1+(maximum-100)/step);
    return labels[(value-100)/step];
}
void load() {
    UINT p=GetPrivateProfileIntW(L"Video",L"RenderScale",100,settings);
    percent=(p>=100 && p<=maximum && p%step==0) ? p : 100;
    reverseDepth=GetPrivateProfileIntW(L"Video",L"ReversedDepth",1,settings)!=0;
    UINT s=GetPrivateProfileIntW(L"Video",L"Sharpness",0,settings);
    sharpness=s<=100 && s%10==0 ? s : 0;
}
UINT pixels(UINT n,int value=percent) { return (n*value+50)/100; }
// A failed caps query leaves the existing x4 ceiling and allocation fallback.
struct Limits {
    UINT width=UINT_MAX, height=UINT_MAX;
    int maximumFor(UINT w,UINT h) const {
        int p=maximum;
        while(p>100 && (pixels(w,p)>width || pixels(h,p)>height)) p-=step;
        return p;
    }
} limits;

// A click during a scene applies to the next scene, including partial clears.
LONG coordinate(LONG n) { return MulDiv(n,scenePercent,100); }

void save() {
    wchar_t value[8];
    swprintf(value,8,L"%d",percent);
    if(!WritePrivateProfileStringW(L"Video",L"RenderScale",value,settings))
        log("Unable to save render scale");
}
void select(int p) {
    percent=p;
    save();
}

void setSharpness(int strength) {
    wchar_t value[8];
    swprintf(value,8,L"%d",strength);
    if(WritePrivateProfileStringW(L"Video",L"Sharpness",value,settings)) sharpness=strength;
    else log("Unable to save sharpness");
}

template<class T> void drop(T*& t) {
    auto tmp=t;
    t=nullptr;
    if(tmp) tmp->lpVtbl->Release(tmp);
}
#include "depth.hpp"
#include "sharpen.hpp"
void discard() {
    busy=true;
    drop(color); drop(depth); drop(intermediate);
    drop(resolved); drop(sharpenShader);
    busy=false;
}
void fallback() {
    discard();
    log("Render scale unavailable for this mode, reverting to x1");
    select(100);
}

// UE2 can render to smaller textures within a scene. Map only the real
// backbuffer and its matching depth surface, never those auxiliary targets.
HRESULT WINAPI setTarget(Device* d,DWORD index,Target* t) {
    if(d!=device || !active || index) return original.SetRenderTarget(d,index,t);
    if(t==back) t=color;
    HRESULT hr=original.SetRenderTarget(d,index,t);
    if(SUCCEEDED(hr)) {
        bound=t==color;
        if(bound) logical={0,0,output.Width,output.Height,0,1};
    }
    return hr;
}
HRESULT WINAPI setDepth(Device* d,Target* t) {
    return original.SetDepthStencilSurface(d,d==device && active && t==z ? depth:t);
}
HRESULT WINAPI getTarget(Device* d,DWORD index,Target** t) {
    if(d!=device || !bound || index || !t) return original.GetRenderTarget(d,index,t);
    back->lpVtbl->AddRef(back);
    *t=back;
    return D3D_OK;
}
HRESULT WINAPI getDepth(Device* d,Target** t) {
    HRESULT hr=original.GetDepthStencilSurface(d,t);
    if(d==device && active && SUCCEEDED(hr) && *t==depth) {
        drop(*t);
        z->lpVtbl->AddRef(z);
        *t=z;
    }
    return hr;
}
HRESULT WINAPI viewport(Device* d,const D3DVIEWPORT9* v) {
    if(d!=device || !bound || !v) return original.SetViewport(d,v);
    D3DVIEWPORT9 scaled=*v;
    scaled.X=coordinate(v->X); scaled.Y=coordinate(v->Y);
    scaled.Width=coordinate(v->X+v->Width)-scaled.X;
    scaled.Height=coordinate(v->Y+v->Height)-scaled.Y;
    HRESULT hr=original.SetViewport(d,&scaled);
    if(SUCCEEDED(hr)) logical=*v;
    return hr;
}
HRESULT WINAPI getViewport(Device* d,D3DVIEWPORT9* v) {
    if(d!=device || !bound || !v) return original.GetViewport(d,v);
    *v=logical;
    return D3D_OK;
}
HRESULT WINAPI clear(Device* d,DWORD n,const D3DRECT* rects,DWORD flags,D3DCOLOR c,float f,DWORD s) {
    if(d==device && reversed) f=1-f;
    if(d!=device || !bound || !n || !rects) return original.Clear(d,n,rects,flags,c,f,s);
    for(DWORD i=0;i<n;++i) {
        auto r=rects[i];
        r.x1=coordinate(r.x1); r.x2=coordinate(r.x2);
        r.y1=coordinate(r.y1); r.y2=coordinate(r.y2);
        HRESULT hr=original.Clear(d,1,&r,flags,c,f,s);
        if(FAILED(hr)) return hr;
    }
    return D3D_OK;
}

bool allocate(Device* d) {
    D3DSURFACE_DESC ds{};
    if(FAILED(back->lpVtbl->GetDesc(back,&output)) || FAILED(z->lpVtbl->GetDesc(z,&ds))) return false;
    // A saved scale can exceed the new mode's limits after a Reset.
    int limit=limits.maximumFor(output.Width,output.Height);
    if(percent>limit) {
        log("Render scale reduced to fit device limits");
        if(limit==100) return false; // fallback releases surfaces and saves x1
        select(limit);
    }
    UINT w=pixels(output.Width),h=pixels(output.Height);
    if(color && large.Width==w && large.Height==h) return true;
    if(output.MultiSampleType!=D3DMULTISAMPLE_NONE) return false;
    discard();
    if(FAILED(original.CreateRenderTarget(d,w,h,output.Format,D3DMULTISAMPLE_NONE,0,FALSE,&color,nullptr)) ||
       FAILED(original.CreateDepthStencilSurface(d,w,h,reversed ? depthFormat : ds.Format,D3DMULTISAMPLE_NONE,0,FALSE,&depth,nullptr)) ||
       FAILED(color->lpVtbl->GetDesc(color,&large))) return false;
    // Keep each linear reduction at or below 2:1 on both axes. At x4
    // this averages four 2x2 blocks into each output pixel.
    if(percent>200 && FAILED(original.CreateRenderTarget(d,2*output.Width,2*output.Height,
            output.Format,D3DMULTISAMPLE_NONE,0,FALSE,&intermediate,nullptr))) return false;
    char line[128];
    snprintf(line,sizeof line,"Render scale: %ux%u -> %ux%u",w,h,output.Width,output.Height);
    log(line);
    return true;
}
void restore(Device* d) {
    active=bound=false;
    original.SetDepthStencilSurface(d,nullptr);
    original.SetRenderTarget(d,0,back);
    original.SetDepthStencilSurface(d,z);
    original.SetViewport(d,&logical);
}
void prepare(Device* d) {
    if(percent==100) {
        if(color) discard();
        return;
    }
    Target* current=nullptr;
    if(FAILED(original.GetRenderTarget(d,0,&current))) return;
    bool main=SUCCEEDED(original.GetBackBuffer(d,0,0,D3DBACKBUFFER_TYPE_MONO,&back)) && current==back;
    drop(current);
    if(!main) { drop(back); return; }
    if(FAILED(original.GetDepthStencilSurface(d,&z)) || FAILED(original.GetViewport(d,&logical))) {
        drop(back); drop(z);
        fallback();
        return;
    }
    if(allocate(d)) {
        scenePercent=percent;
        active=true;
        if(SUCCEEDED(original.SetDepthStencilSurface(d,nullptr)) &&
           SUCCEEDED(original.SetRenderTarget(d,0,color)) &&
           SUCCEEDED(original.SetDepthStencilSurface(d,depth))) {
            bound=true;
            if(SUCCEEDED(viewport(d,&logical))) return;
        }
        restore(d);
    }
    drop(back); drop(z);
    fallback();
}
HRESULT WINAPI begin(Device* d) {
    HRESULT hr=original.BeginScene(d);
    if(d==device && SUCCEEDED(hr) && !active) prepare(d);
    return hr;
}
HRESULT WINAPI end(Device* d) {
    HRESULT hr=original.EndScene(d);
    if(d==device && active) {
        restore(d);
        // StretchRect must be outside BeginScene/EndScene.
        auto reduce=[&](Target* from,Target* to) {
            return SUCCEEDED(original.StretchRect(d,from,nullptr,to,nullptr,D3DTEXF_LINEAR));
        };
        bool failed=SUCCEEDED(hr) && intermediate && !reduce(color,intermediate);
        if(SUCCEEDED(hr) && !failed) {
            auto source=intermediate ? intermediate : color;
            if(!sharpness || !sharpen(d,source)) failed=!reduce(source,back);
            if(!sharpness && resolved) {
                drop(resolved);
                drop(sharpenShader);
            }
        }
        drop(back); drop(z);
        if(failed) fallback();
    }
    return hr;
}
bool fillClient;
HRESULT WINAPI present(Device* d,const RECT* src,const RECT* dst,HWND win,const RGNDATA* dirty) {
    if(d==device && fillClient) return original.Present(d,nullptr,nullptr,win,nullptr);
    return original.Present(d,src,dst,win,dirty);
}

// D3D8 forces the default interval and one buffer outside exclusive mode.
void presentation(D3DPRESENT_PARAMETERS* p) {
    if(!advancedConfig::ready || !p->Windowed) return;
    auto& vsync=advancedConfig::fields[2];
    auto& triple=advancedConfig::fields[3];
    if(vsync.index<2) p->PresentationInterval=vsync.index?D3DPRESENT_INTERVAL_ONE:D3DPRESENT_INTERVAL_IMMEDIATE;
    if(triple.index<2 && p->SwapEffect==D3DSWAPEFFECT_DISCARD) p->BackBufferCount=1+triple.index;
}
HRESULT WINAPI reset(Device* d,D3DPRESENT_PARAMETERS* p) {
    if(d==device) {
        if(active) restore(d);
        drop(back); drop(z);
        drop(video);
        discard();
    }
    if(d!=device) return original.Reset(d,p);
    presentation(p);
    D3DDEVICE_CREATION_PARAMETERS made{};
    Api* api=nullptr;
    if(SUCCEEDED(original.GetCreationParameters(d,&made))) original.GetDirect3D(d,&api);
    HRESULT hr=withDepth(api,made.AdapterOrdinal,made.DeviceType,p,[&]{ return original.Reset(d,p); });
    if(api) api->lpVtbl->Release(api);
    if(SUCCEEDED(hr)) startDepth(d);
    return hr;
}
ULONG WINAPI release(Device* d) {
    ULONG refs=original.Release(d);
    // Each cached surface holds one device reference. The wrapper also
    // releases temporary device references between frames. Keep the cache
    // until only its own references remain, or until Reset changes the mode.
    unsigned cached=bool(color)+bool(depth)+bool(intermediate)+bool(video)+bool(resolved)+bool(sharpenShader);
    if(d==device && cached && refs==cached && !active && !busy) {
        original.AddRef(d); // keep the device alive during nested Releases
        discard();
        drop(video);
        refs=original.Release(d);
    }
    if(!refs && d==device) device=nullptr;
    return refs;
}

HRESULT WINAPI create(Api* api,UINT adapter,D3DDEVTYPE type,HWND win,DWORD flags,
                      D3DPRESENT_PARAMETERS* p,Device** out) {
    D3DCAPS9 caps{};
    bool known=SUCCEEDED(api->lpVtbl->GetDeviceCaps(api,adapter,type,&caps));
    auto make=[&]{ return apiOriginal.CreateDevice(api,adapter,type,win,flags,p,out); };
    if(device) return make();
    presentation(p);
    HRESULT hr=withDepth(api,adapter,type,p,make);
    if(FAILED(hr)) return hr;
    auto table=(*out)->lpVtbl;
    if(table->BeginScene!=begin) {
        original=*table;
        auto hooks=original;
        hooks.BeginScene=begin; hooks.EndScene=end;
        hooks.Present=present; hooks.Reset=reset; hooks.Release=release;
        hooks.SetViewport=viewport; hooks.GetViewport=getViewport;
        hooks.SetRenderTarget=setTarget; hooks.GetRenderTarget=getTarget;
        hooks.SetDepthStencilSurface=setDepth; hooks.GetDepthStencilSurface=getDepth;
        hooks.Clear=clear; hooks.SetTransform=setTransform; hooks.SetRenderState=setState;
        if(!writeBytes(table,&hooks,sizeof hooks)) return hr;
    }
    limits=known ? Limits{caps.MaxTextureWidth,caps.MaxTextureHeight} : Limits{};
    device=*out;
    startDepth(device);
    log("Render scale: Direct3D 9 device active");
    return hr;
}
Api* WINAPI init(UINT sdk) {
    Api* api=factory(sdk);
    if(api && api->lpVtbl->CreateDevice!=create) {
        apiOriginal=*api->lpVtbl;
        auto fn=create;
        writeBytes(&api->lpVtbl->CreateDevice,&fn,sizeof fn);
    }
    return api;
}
}

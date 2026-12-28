#pragma once
// Reversed Z with a 32-bit float depth buffer. Stock near/far is 1/65536 over
// D24, a step of about 6 units at a distance of 10,000. Near depth maps to 1
// and far to 0, so float precision cancels the perspective falloff.
// D3DDrv is entirely fixed function: projection, clears and render states are
// the only places depth enters. Reversing a UNORM buffer would gain nothing.
// Included in namespace scale, between the hook globals and the hooks.
constexpr D3DFORMAT floatDepth=D3DFMT_D32F_LOCKABLE;
bool reversed;
D3DMATRIX projection;
float bias;
decltype(IDirect3DSurface9Vtbl::GetDesc) surfaceDesc;

constexpr DWORD flipped(DWORD compare) {
    switch(compare) {
        case D3DCMP_LESS: return D3DCMP_GREATER;
        case D3DCMP_GREATER: return D3DCMP_LESS;
        case D3DCMP_LESSEQUAL: return D3DCMP_GREATEREQUAL;
        case D3DCMP_GREATEREQUAL: return D3DCMP_LESSEQUAL;
        default: return compare;
    }
}
// z' = w-z. A constant bias on float depth scales with the primitive's
// exponent, too little for distant decals. Apply it here as a fixed offset.
D3DMATRIX reverse(D3DMATRIX m,float offset) {
    for(auto& row:m.m) row[2]=(row[3]-row[2])-offset*row[3];
    return m;
}
HRESULT applyProjection(Device* d) {
    auto m=reverse(projection,bias);
    return original.SetTransform(d,D3DTS_PROJECTION,&m);
}
HRESULT WINAPI setTransform(Device* d,D3DTRANSFORMSTATETYPE type,const D3DMATRIX* m) {
    if(d!=device || !reversed || type!=D3DTS_PROJECTION || !m) return original.SetTransform(d,type,m);
    projection=*m;
    return applyProjection(d);
}
HRESULT WINAPI setState(Device* d,D3DRENDERSTATETYPE state,DWORD value) {
    if(d==device && reversed) {
        if(state==D3DRS_ZFUNC) value=flipped(value);
        if(state==D3DRS_DEPTHBIAS) {
            std::memcpy(&bias,&value,sizeof bias);
            return applyProjection(d);
        }
    }
    return original.SetRenderState(d,state,value);
}
// The D3D8 wrapper scales ZBIAS by the depth format it recognizes.
HRESULT WINAPI getDesc(Target* t,D3DSURFACE_DESC* desc) {
    HRESULT hr=surfaceDesc(t,desc);
    if(SUCCEEDED(hr) && desc->Format==floatDepth) desc->Format=D3DFMT_D24X8;
    return hr;
}
// Leave stencil and MSAA modes on their native depth buffer.
bool floatSupported(Api* api,UINT adapter,D3DDEVTYPE type,const D3DPRESENT_PARAMETERS& p) {
    auto color=p.BackBufferFormat;
    return p.EnableAutoDepthStencil && p.MultiSampleType==D3DMULTISAMPLE_NONE &&
        (p.AutoDepthStencilFormat==D3DFMT_D24X8 || p.AutoDepthStencilFormat==D3DFMT_D16) &&
        SUCCEEDED(api->lpVtbl->CheckDeviceFormat(api,adapter,type,color,D3DUSAGE_DEPTHSTENCIL,D3DRTYPE_SURFACE,floatDepth)) &&
        SUCCEEDED(api->lpVtbl->CheckDepthStencilMatch(api,adapter,type,color,color,floatDepth));
}
// Run Create or Reset with float depth, then with the game's own format.
template<class F> HRESULT withDepth(D3DPRESENT_PARAMETERS* p,bool supported,F call) {
    reversed=false;
    if(!supported) return call();
    auto native=*p;
    p->AutoDepthStencilFormat=floatDepth;
    p->Flags&=~D3DPRESENTFLAG_DISCARD_DEPTHSTENCIL; // invalid with lockable formats
    HRESULT hr=call();
    reversed=SUCCEEDED(hr);
    p->AutoDepthStencilFormat=native.AutoDepthStencilFormat;
    p->Flags=native.Flags;
    if(reversed || hr==D3DERR_DEVICELOST) return hr;
    *p=native;
    return call();
}
// Create and Reset restore Direct3D's defaults, which assume normal depth.
void startDepth(Device* d) {
    if(!reversed) { log("Depth buffer: native"); return; }
    Target* surface=nullptr;
    if(!surfaceDesc && SUCCEEDED(original.GetDepthStencilSurface(d,&surface))) {
        surfaceDesc=surface->lpVtbl->GetDesc;
        auto fn=getDesc;
        writeBytes(&surface->lpVtbl->GetDesc,&fn,sizeof fn);
        drop(surface);
    }
    projection={};
    for(int i=0;i<4;++i) projection.m[i][i]=1;
    bias=0;
    applyProjection(d);
    original.SetRenderState(d,D3DRS_ZFUNC,D3DCMP_GREATEREQUAL);
    log("Depth buffer: reversed 32-bit float");
}

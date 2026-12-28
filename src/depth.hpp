#pragma once
// Reversed Z with a 32-bit float depth buffer. Stock near/far is 1/65536 over
// D24, a step of about 6 units at a distance of 10,000. Near depth maps to 1
// and far to 0, so float precision cancels the perspective falloff.
// D3DDrv is entirely fixed function: projection, clears and render states are
// the only places depth enters. Reversing a UNORM buffer gains nothing.
// Included in namespace scale, between the hook globals and the hooks.
// Best first. DXVK exposes D24FS8 only on Intel, and stores it as UNORM.
D3DFORMAT floatFormats[]={D3DFMT_D32F_LOCKABLE,D3DFMT_D24FS8};
D3DFORMAT depthFormat;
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
    if(SUCCEEDED(hr) && desc->Format==D3DFMT_D32F_LOCKABLE) desc->Format=D3DFMT_D24X8;
    if(SUCCEEDED(hr) && desc->Format==D3DFMT_D24FS8) desc->Format=D3DFMT_D24S8;
    return hr;
}
bool supported(Api* api,UINT adapter,D3DDEVTYPE type,const D3DPRESENT_PARAMETERS& p,D3DFORMAT format) {
    auto color=p.BackBufferFormat, own=p.AutoDepthStencilFormat;
    bool stencil=own!=D3DFMT_D24X8 && own!=D3DFMT_D16 && own!=D3DFMT_D32;
    if(format==D3DFMT_D32F_LOCKABLE && (stencil || p.MultiSampleType!=D3DMULTISAMPLE_NONE)) return false;
    return SUCCEEDED(api->lpVtbl->CheckDeviceFormat(api,adapter,type,color,D3DUSAGE_DEPTHSTENCIL,D3DRTYPE_SURFACE,format)) &&
        SUCCEEDED(api->lpVtbl->CheckDepthStencilMatch(api,adapter,type,color,color,format));
}
// Run Create or Reset with each float format, then with the game's own.
// Reversing that one is harmless, and helps if the driver stores it as float.
template<class F> HRESULT withDepth(Api* api,UINT adapter,D3DDEVTYPE type,D3DPRESENT_PARAMETERS* p,F call) {
    const auto own=*p;
    reversed=false;
    if(api && reverseDepth && p->EnableAutoDepthStencil) for(auto format:floatFormats) {
        if(!supported(api,adapter,type,own,format)) continue;
        p->AutoDepthStencilFormat=format;
        if(format==D3DFMT_D32F_LOCKABLE) p->Flags&=~D3DPRESENTFLAG_DISCARD_DEPTHSTENCIL; // invalid if lockable
        HRESULT hr=call();
        p->AutoDepthStencilFormat=own.AutoDepthStencilFormat;
        p->Flags=own.Flags;
        if(SUCCEEDED(hr)) { reversed=true; depthFormat=format; }
        if(reversed || hr==D3DERR_DEVICELOST) return hr;
        *p=own;
    }
    HRESULT hr=call();
    reversed=SUCCEEDED(hr) && reverseDepth && own.EnableAutoDepthStencil;
    depthFormat=own.AutoDepthStencilFormat;
    return hr;
}
// Create and Reset restore Direct3D's defaults, which assume normal depth.
void startDepth(Device* d) {
    if(!reversed) { log(reverseDepth ? "Depth buffer: original" : "Depth buffer: original (ReversedDepth=0)"); return; }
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
    log(depthFormat==D3DFMT_D32F_LOCKABLE ? "Depth buffer: reversed 32-bit float" :
        depthFormat==D3DFMT_D24FS8 ? "Depth buffer: reversed 24-bit float" : "Depth buffer: reversed, game's format");
}

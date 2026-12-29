#pragma once
// Included inside scale. Sample the final reduction at display resolution.
IDirect3DTexture9* resolved;
IDirect3DPixelShader9* sharpenShader;

bool createSharpenShader(Device* d) {
    static constexpr char source[]=R"(
        sampler2D frame : register(s0);
        float4 stepSize : register(c0);
        float4 main(float2 uv : TEXCOORD0) : COLOR0 {
            float4 c = tex2D(frame,uv);
            float3 a = tex2D(frame,uv-stepSize.xw).rgb;
            float3 b = tex2D(frame,uv+stepSize.xw).rgb;
            float3 e = tex2D(frame,uv-stepSize.wy).rgb;
            float3 f = tex2D(frame,uv+stepSize.wy).rgb;
            float3 lo = min(c.rgb,min(min(a,b),min(e,f)));
            float3 hi = max(c.rgb,max(max(a,b),max(e,f)));
            // Fade the high-pass boost at strong edges to suppress halos.
            float3 range = hi-lo;
            float gain = 1-max(range.r,max(range.g,range.b));
            c.rgb += (c.rgb-0.25*(a+b+e+f))*stepSize.z*gain*gain;
            return c;
        }
    )";
    auto module=LoadLibraryExW(L"d3dcompiler_47.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!module) return false;
    auto compile=reinterpret_cast<pD3DCompile>(DWORD(GetProcAddress(module,"D3DCompile")));
    ID3DBlob *code=nullptr,*errors=nullptr;
    bool ok=compile && SUCCEEDED(compile(source,sizeof(source)-1,nullptr,nullptr,nullptr,"main","ps_3_0",0,0,&code,&errors)) &&
        SUCCEEDED(original.CreatePixelShader(d,static_cast<DWORD*>(code->lpVtbl->GetBufferPointer(code)),&sharpenShader));
    if(errors) log(static_cast<char*>(errors->lpVtbl->GetBufferPointer(errors)));
    drop(errors); drop(code);
    FreeLibrary(module);
    return ok;
}

bool drawSharpen(Device* d) {
    float w=float(output.Width),h=float(output.Height);
    struct Vertex { float x,y,z,rhw,u,v; };
    const Vertex quad[]={{-.5f,-.5f,0,1,0,0},{w-.5f,-.5f,0,1,1,0},
                         {-.5f,h-.5f,0,1,0,1},{w-.5f,h-.5f,0,1,1,1}};
    D3DVIEWPORT9 full{0,0,output.Width,output.Height,0,1};
    const float params[]={1/w,1/h,sharpness*.01f,0};
    for(auto state:{D3DRS_ZENABLE,D3DRS_ZWRITEENABLE,D3DRS_STENCILENABLE,D3DRS_ALPHABLENDENABLE,
                    D3DRS_ALPHATESTENABLE,D3DRS_SCISSORTESTENABLE,D3DRS_FOGENABLE,D3DRS_SRGBWRITEENABLE,
                    D3DRS_CLIPPLANEENABLE,D3DRS_WRAP0})
        if(FAILED(original.SetRenderState(d,state,0))) return false;
    return SUCCEEDED(original.SetViewport(d,&full)) &&
        SUCCEEDED(original.SetRenderState(d,D3DRS_CULLMODE,D3DCULL_NONE)) &&
        SUCCEEDED(original.SetRenderState(d,D3DRS_FILLMODE,D3DFILL_SOLID)) &&
        SUCCEEDED(original.SetRenderState(d,D3DRS_COLORWRITEENABLE,15)) &&
        SUCCEEDED(original.SetVertexShader(d,nullptr)) &&
        SUCCEEDED(original.SetFVF(d,D3DFVF_XYZRHW|D3DFVF_TEX1)) &&
        SUCCEEDED(original.SetPixelShader(d,sharpenShader)) &&
        SUCCEEDED(original.SetPixelShaderConstantF(d,0,params,1)) &&
        SUCCEEDED(original.SetSamplerState(d,0,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP)) &&
        SUCCEEDED(original.SetSamplerState(d,0,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP)) &&
        SUCCEEDED(original.SetSamplerState(d,0,D3DSAMP_MAGFILTER,D3DTEXF_POINT)) &&
        SUCCEEDED(original.SetSamplerState(d,0,D3DSAMP_MINFILTER,D3DTEXF_POINT)) &&
        SUCCEEDED(original.SetSamplerState(d,0,D3DSAMP_MIPFILTER,D3DTEXF_NONE)) &&
        SUCCEEDED(original.SetSamplerState(d,0,D3DSAMP_SRGBTEXTURE,0)) &&
        SUCCEEDED(original.SetTexture(d,0,reinterpret_cast<IDirect3DBaseTexture9*>(resolved))) &&
        SUCCEEDED(original.DrawPrimitiveUP(d,D3DPT_TRIANGLESTRIP,2,quad,sizeof(Vertex)));
}

bool sharpen(Device* d,Target* source) {
    Target* surface=nullptr;
    IDirect3DStateBlock9* saved=nullptr;
    bool ok=(sharpenShader || createSharpenShader(d)) &&
        (resolved || SUCCEEDED(original.CreateTexture(d,output.Width,output.Height,1,D3DUSAGE_RENDERTARGET,
                                                     output.Format,D3DPOOL_DEFAULT,&resolved,nullptr))) &&
        SUCCEEDED(resolved->lpVtbl->GetSurfaceLevel(resolved,0,&surface)) &&
        SUCCEEDED(original.StretchRect(d,source,nullptr,surface,nullptr,D3DTEXF_LINEAR)) &&
        SUCCEEDED(original.CreateStateBlock(d,D3DSBT_ALL,&saved)) && SUCCEEDED(original.BeginScene(d));
    if(ok) {
        ok=drawSharpen(d);
        if(FAILED(original.EndScene(d))) ok=false;
        if(FAILED(saved->lpVtbl->Apply(saved))) ok=false;
    }
    drop(saved); drop(surface);
    if(!ok) {
        log("Sharpness unavailable; using ordinary render scale");
        sharpness=0;
        drop(sharpenShader);
    }
    return ok;
}

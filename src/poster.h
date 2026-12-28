#pragma once
// Unique, subpixel WinLeft value for both full-screen poster buttons.
// Shared by the private package builder and GUI layout hooks.
#define POSTER_LEFT_BITS 0x30504f53

#if defined(__cplusplus) && defined(_WIN32)
#include <cwchar>
namespace poster {
// GUIGFXButton centers the unscaled texture, cropping it on short screens.
// Keep the original center and the 1024x768 proportions, not the crop.
template<class Name>
bool resize(Name name,void* material,int height,float& x,float& y,float& w,float& h,
            float& u,float& v,float& us,float& vs) {
    if(w!=256 || h!=vs || u!=0 || us!=256 || 2*v+h!=512) return false;
    auto id=name(material);
    if(_wcsnicmp(id,L"poster",6)) return false;
    id+=6;
    if(!((id[0]>=L'1' && id[0]<=L'9' && !id[1]) ||
         (id[0]==L'1' && id[1]>=L'0' && id[1]<=L'2' && !id[2]))) return false;
    float width=height/3.f;
    x+=(w-width)*.5f;
    y+=(h-2*width)*.5f;
    w=width;
    h=2*width;
    v=0;
    vs=512;
    return true;
}
}
#endif

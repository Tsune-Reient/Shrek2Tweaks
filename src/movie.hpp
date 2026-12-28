#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

namespace movie {
using Pixel = std::uint32_t;
struct Tap { int a,b,weight; };

// Sample pixel centers and clamp both edges, including during downscaling.
inline Tap tap(int x,int source,int target) {
    int pos = std::max(0,(2*x+1)*source*128/target-128);
    return {pos>>8,std::min((pos>>8)+1,source-1),pos&255};
}
inline Pixel mix(Pixel a,Pixel b,unsigned w) {
    constexpr Pixel mask = 0xff00ff;
    auto pair = [=](Pixel x,Pixel y) {
        return ((((x&mask)*(256-w)+(y&mask)*w)>>8)&mask);
    };
    return pair(a,b)|(pair(a>>8,b>>8)<<8);
}

// D3DDrv clears the locked surface to black before each movie frame.
template<class T>
void fit(const Pixel* frame,int sw,int sh,T* dest,int pitch,int width,int height) {
    int scaled = std::max(1,(height*sw+sh/2)/sh);
    int visible = std::min(width,scaled);
    std::vector<Tap> columns(visible);
    for(int x=0;x<visible;++x)
        columns[x]=tap(x+(scaled-visible)/2,sw,scaled);
    for(int y=0;y<height;++y) {
        Tap row=tap(y,sh,height);
        auto top=frame+row.a*sw, bottom=frame+row.b*sw;
        auto out=dest+y*(pitch/sizeof(T))+(width-visible)/2;
        for(int x=0;x<visible;++x) {
            Tap col=columns[x];
            Pixel p=mix(mix(top[col.a],top[col.b],col.weight),
                        mix(bottom[col.a],bottom[col.b],col.weight),row.weight);
            if constexpr(sizeof(T)==4) out[x]=p;
            else out[x]=((p>>8)&0xf800)|((p>>5)&0x7e0)|((p>>3)&31);
        }
    }
}
}

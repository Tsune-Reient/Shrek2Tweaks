// Exercise the actual x86 hooks with the register layout used by GUI.dll.
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include "poster.h"

int main() {
    unsigned viewport[40]{}, button[32]{}, canvas[32]{}, controller[48]{};
    for (auto width : {640,1024,1365,1366,1920,2560,3840,5120,7680}) {
        int height = width==640 ? 480 : width<1500 ? 768 : width==3840 ? 2160 :
                     width==7680 ? 4320 : 1080;
        int book = std::min(width,4*height/3);
        viewport[0x8c/4]=width;
        viewport[0x90/4]=height;
        canvas[0x64/4]=book;
        for (bool poster : {false,true}) {
            button[0x74/4]=poster ? POSTER_LEFT_BITS : 0x3e800000; // 0.25
            button[0x78/4]=poster ? 0x3f800000 : 0x3f000000; // 1 or 0.5
            float left, span;
            asm volatile("call _buttonLeft\n\tfstps %0\n\t"
                         "call _buttonWidth\n\tfstps %1"
                         : "=m"(left),"=m"(span) : "S"(button),"d"(viewport) : "memory","cc");
            if (!poster) {
                assert(left==book*0.25f && span==book*0.5f);
                continue;
            }
            assert(left==-((width-book)/2) && span==width);
            for(auto name:{L"poster1_sm",L"poster1",L"Poster12"}) {
                float w=256,h=std::min(height,512);
                float x=left+(span-w)*.5f,y=(height-h)*.5f;
                float u=0,v=(512-h)*.5f,us=w,vs=h;
                bool resized=::poster::resize([name](void*){ return name; },button,height,
                                              x,y,w,h,u,v,us,vs);
                if(name[7]==L'_') {
                    assert(!resized);
                    continue;
                }
                assert(resized && w*3==height && h==2*w);
                assert(x+w*.5f==left+span*.5f && y+h*.5f==height*.5f);
                assert(u==0 && v==0 && us==256 && vs==512);
            }
            for (int x=0;x<width;++x) {
                float physical=x, logical;
                std::memcpy(viewport+0x40/4,&physical,4);
                asm volatile("call _postMouse" : : "S"(canvas),"D"(controller),"d"(viewport)
                             : "ecx","memory","cc");
                std::memcpy(&logical,controller+0xac/4,4);
                assert(logical==left+x && logical>=left && logical<left+span);
            }
        }
        std::printf("%dx%d passed\n",width,height);
    }
}

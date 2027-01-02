#pragma once

namespace backgroundFocus {
struct Policy {
    bool minimized=false;
    bool suppress(bool exclusive,bool active,bool iconic) {
        if(iconic) minimized=true;
        bool skip=!exclusive && !minimized;
        if(active && !iconic) minimized=false;
        return skip;
    }
};

// Only the WM_ACTIVATE call site is redirected, not WM_SIZE or input cleanup.
using Exec=int (__thiscall *)(unsigned char*,const wchar_t*,void*);
inline unsigned char* skipViewport;
inline int __fastcall __attribute__((force_align_arg_pointer))
activation(unsigned char* vp,void*,const wchar_t* command,void* output) {
    if(vp==skipViewport) return 1;
    auto exec=vp+0x30;
    return (*reinterpret_cast<Exec**>(exec))[0](exec,command,output);
}
}

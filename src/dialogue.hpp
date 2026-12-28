#pragma once

namespace dialogue {
using Divide = void (__thiscall *)(void*,ScriptFrame*,float*);
Divide originalDivide;
float elapsed=1.f/60;

// SHHud sets fSlideDivisor to 4: a full slide takes four 60 Hz frames.
constexpr float step(float amount,float dt) { return amount*(60*dt); }
static_assert(step(.25f,1.f/240)*16==1 && step(.25f,1.f/30)*2==1);

void __fastcall __attribute__((force_align_arg_pointer))
divide(void* self,void*,ScriptFrame* frame,float* result) {
    // KWCutTextController.SlideIn/SlideOut.SetCurrBorderHeight: scale only
    // MaxBorderHeight / fSlideDivisor. Script still clamps and changes state.
    auto node=frame->node;
    int size=*reinterpret_cast<int*>(node+80);
    if((size==79 || size==64) &&
       frame->code==*reinterpret_cast<Byte**>(node+76)+(size==79?39:20) &&
       !wcscmp(materialName(node),L"SetCurrBorderHeight")) {
        static bool seen;
        if(!seen) { log("Dialogue: elapsed-time slide active"); seen=true; }
        originalDivide(self,frame,result);
        *result=step(*result,elapsed);
    } else originalDivide(self,frame,result);
}

bool install(Rand* natives) {
    originalDivide=reinterpret_cast<Divide>(DWORD(natives[0xac]));
    DWORD hook=DWORD(divide);
    return originalDivide && writeBytes(natives+0xac,&hook,sizeof hook);
}
}

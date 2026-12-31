#pragma once

namespace factory {
using Update = void (__thiscall *)(Byte*);
Update originalUpdate;

// Only 5_FGM_Donkey uses this KWLight signature. Match it on saves too,
// where the outer package need not have the original map name.
constexpr bool alarm(Byte type,Byte hue,Byte saturation,Byte period,float z) {
    return type==7 && (hue==10 || hue==255) && saturation==1 && period==0 &&
           (z==-811 || z==-828 || z==-117);
}
static_assert(alarm(7,10,1,0,-811) && alarm(7,255,1,0,-828));
static_assert(!alarm(7,30,50,0,-732) && !alarm(7,10,1,0,0));

void __fastcall __attribute__((force_align_arg_pointer))
update(Byte* light,void*) {
    originalUpdate(light);
    auto actor=*reinterpret_cast<Byte**>(light);
    auto& radius=*reinterpret_cast<float*>(light+48);
    if(actor && (radius==825 || radius==1625) &&
       alarm(actor[47],actor[60],actor[61],actor[62],*reinterpret_cast<float*>(actor+344)) &&
       !wcscmp(materialName(*reinterpret_cast<void**>(actor+36)),L"KWLight")) {
        // Use the two smaller alarms' reach, (16+1)*25. Leave actor and pulse intact.
        radius=425;
    }
}

bool install(Byte* b) {
    auto site=b+0x1be381;
    originalUpdate=reinterpret_cast<Update>(b+0x9309);
    return !std::memcmp(site,"\xe8\x83\xaf\xe4\xff",5) && branch(site,update,5);
}
}

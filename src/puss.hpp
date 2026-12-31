#pragma once

// Game > Advanced > Skip Puss Pauses. menu::build puts the stock and the fast
// version of two BossPib states in one script, behind a jump that this flips.
namespace puss {
void apply() {
    if(!findObject) return;
    for(auto& s:menu::pussSwitches) {
        auto state=static_cast<Byte*>(findObject(nullptr,nullptr,s.state,0));
        auto code=state ? *reinterpret_cast<Byte**>(state+0x4c) : nullptr;
        auto target=code ? reinterpret_cast<unsigned short*>(code+s.at+1) : nullptr;
        if(!target || code[s.at]!=6 || (*target!=s.fast && *target!=s.stock)) { log("Puss boss: switch not found"); return; }
        *target=tutorial::skip[2] ? s.fast : s.stock;
    }
    log(tutorial::skip[2] ? "Puss boss: fast" : "Puss boss: original pacing");
}
// Taunts keep their speed to match the speech, and so does his defeat.
bool fast(Byte* actor) {
    if(!tutorial::skip[2] || !objectClass || !materialName || wcscmp(materialName(objectClass(actor)),L"BossPib")) return false;
    auto frame=*reinterpret_cast<Byte**>(actor+0xc);
    auto node=frame ? *reinterpret_cast<Byte**>(frame+0x1c) : nullptr;
    if(!node) return false;
    for(auto name:{L"stateJumpDown",L"stateRunJumpUp",L"stateAttackShrek",L"stateHitAndJumpBack",L"stateMissAndJumpBack",L"stateKnockBack"})
        if(!_wcsicmp(materialName(node),name)) return true;
    return false;
}
// execPlayAnim's call to AActor::PlayAnim
using PlayAnim=void (__thiscall *)(Byte*,int,int,float,float,int);
void __fastcall __attribute__((force_align_arg_pointer)) animate(Byte* actor,void*,int channel,int name,float rate,float tween,int loop) {
    if(fast(actor)) rate*=2;
    (*reinterpret_cast<PlayAnim**>(actor))[0x16c/4](actor,channel,name,rate,tween,loop);
}
bool install(Byte* engine) {
    return !memcmp(engine+0x1cf90f,"\xff\x90\x6c\x01\x00\x00",6) && branch(engine+0x1cf90f,animate,6);
}
}

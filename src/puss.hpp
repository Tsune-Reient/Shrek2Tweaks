#pragma once

namespace puss {
bool improved=true;

void switchScript(const puss_script::Switch& s) {
    auto state=ue::find<ue::State>(s.state);
    auto code=state ? state->base.script.data : nullptr;
    if(!code || code[s.jump]!=puss_script::jumpToken) {
        log("Puss boss: script switch not found");
        return;
    }
    ue::At<unsigned short>(code,s.jump+1)=puss_script::startOf(s,improved);
}
void apply() {
    if(!findObject) return;
    switchScript(puss_script::idleSwitch);
    switchScript(puss_script::tauntSwitch);
    log(improved ? "Puss boss: improved" : "Puss boss: original");
}
void load() {
    improved=GetPrivateProfileIntW(L"Game",L"ImprovedPuss",1,settings)!=0;
}
void select(bool on) {
    if(!WritePrivateProfileStringW(L"Game",L"ImprovedPuss",on?L"1":L"0",settings)) {
        log("Unable to save Improved Puss Boots");
        return;
    }
    improved=on;
    apply();
}

bool isFightMove(const ue::State* state) {
    for(auto move:{L"stateJumpDown",L"stateRunJumpUp",L"stateAttackShrek",
                   L"stateHitAndJumpBack",L"stateMissAndJumpBack",L"stateKnockBack"})
        if(ue::isNamed(state,move)) return true;
    return false;
}
bool shouldSpeedUp(const ue::Object* actor) {
    if(!improved || !ue::ready()) return false;
    if(!ue::isNamed(actor->objectClass,L"BossPib")) return false;
    auto state=ue::stateOf(actor);
    return state && isFightMove(state);
}
void playAnimation(ue::Object* actor,int channel,int name,float rate,float tween,int loop) {
    constexpr size_t playAnimationSlot=0x16c;
    auto methods=ue::At<Byte*>(actor,0);
    ue::ThisCall<void>(ue::At<void*>(methods,playAnimationSlot),actor,channel,name,rate,tween,loop);
}
void __fastcall __attribute__((force_align_arg_pointer))
onPlayAnimation(ue::Object* actor,void*,int channel,int name,float rate,float tween,int loop) {
    if(shouldSpeedUp(actor)) rate*=2;
    playAnimation(actor,channel,name,rate,tween,loop);
}
bool install(Byte* engineModule) {
    auto scriptPlayAnimationCall=engineModule+0x1cf90f;
    if(memcmp(scriptPlayAnimationCall,"\xff\x90\x6c\x01\x00\x00",6)) return false;
    return branch(scriptPlayAnimationCall,onPlayAnimation,6);
}
}

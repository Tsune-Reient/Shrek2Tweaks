#pragma once

// Saves store the position inside a paused script, so BossPib's own script must stay stock.
namespace puss {
bool improved=true;

struct WaitingState {
    const wchar_t* name;
    int scriptSize;
    int nextStep;
    std::initializer_list<int> stops;
};
constexpr int idleFinishAnimation=0xde;
constexpr int idleNextMove=0xdf;
constexpr int tauntPlayAnimation=0x120;
constexpr int tauntSleep=0x144;
constexpr int tauntAfterSleep=0x151;
constexpr int tauntFinishAnimation=0x153;
constexpr int tauntReply=0x154;
constexpr int tauntNextMove=0x25a;
const WaitingState idle{L"StateIdle",0xf8,idleNextMove,{0x94,idleNextMove}};
const WaitingState taunt{L"StateTaunt",0x274,tauntReply,{tauntPlayAnimation,tauntAfterSleep,tauntReply}};

void load() {
    improved=GetPrivateProfileIntW(L"Game",L"ImprovedPuss",1,settings)!=0;
}
void select(bool on) {
    if(!WritePrivateProfileStringW(L"Game",L"ImprovedPuss",on?L"1":L"0",settings)) {
        log("Unable to save Improved Puss Boots");
        return;
    }
    improved=on;
}

bool isPuss(const ue::Object* object) {
    return ue::ready() && ue::isNamed(object->objectClass,L"BossPib");
}
bool isRunning(const ue::StateFrame* frame,const WaitingState& waiting) {
    auto state=frame->state;
    if(!state || reinterpret_cast<ue::State*>(frame->node)!=state) return false;
    return state->base.script.count==waiting.scriptSize && ue::isNamed(state,waiting.name);
}
int positionOf(const ue::StateFrame* frame) {
    return frame->code-frame->state->base.script.data;
}
void moveTo(ue::StateFrame* frame,int position) {
    frame->code=frame->state->base.script.data+position;
}

bool isFighting(ue::Object* puss) {
    auto level=reinterpret_cast<ue::Actor*>(puss)->level;
    auto hero=level ? ue::property<ue::Object*>(level,L"Engine.LevelInfo.PlayerHeroActor") : nullptr;
    auto boss=hero && *hero ? ue::property<ue::Object*>(*hero,L"KWGame.KWPawn.aBoss") : nullptr;
    return boss && *boss;
}
void fadeLandingPose(ue::Object* puss) {
    static Byte arguments[]={0x26, 0x1e,0,0,0,0, 0x1e,0x9a,0x99,0x99,0x3e, 0x16};
    auto fade=ue::find<ue::Function>(L"Engine.Actor.AnimBlendToAlpha");
    if(!fade || !fade->code) return;
    ScriptFrame call{puss->stateFrame->vtable,puss->stateFrame->node,puss,arguments,nullptr};
    ue::ThisCall<void>(fade->code,puss,&call,nullptr);
}
void waitOneMoment(ue::Object* puss) {
    auto seconds=ue::property<float>(puss,L"Engine.Actor.LatentFloat");
    if(!seconds) return;
    *seconds=.01f;
    puss->stateFrame->latentAction=ue::pollSleep;
}

using Native=void (__thiscall *)(ue::Object*,ue::StateFrame*,void*);
Native sleep;
Native finishAnimation;

void __fastcall __attribute__((force_align_arg_pointer))
onSleep(ue::Object* object,void*,ue::StateFrame* frame,void* result) {
    bool isTaunt=improved && frame==object->stateFrame && isPuss(object) && isRunning(frame,taunt)
        && positionOf(frame)==tauntSleep;
    auto speech=isTaunt ? ue::property<float>(object,L"SHGame.BossPib.DialogLenght") : nullptr;
    if(!speech) return sleep(object,frame,result);
    bool isSilent=*speech<=0;
    moveTo(frame,isSilent ? tauntNextMove : tauntAfterSleep);
}
void finishTaunt(ue::Object* puss,ue::StateFrame* frame,void* result) {
    constexpr float animationSeconds=1.7f;
    constexpr float shortestRest=.5f;
    finishAnimation(puss,frame,result);
    auto speech=ue::property<float>(puss,L"SHGame.BossPib.DialogLenght");
    if(!speech) return;
    *speech-=animationSeconds;
    if(*speech>shortestRest) moveTo(frame,tauntPlayAnimation);
}
void __fastcall __attribute__((force_align_arg_pointer))
onFinishAnimation(ue::Object* object,void*,ue::StateFrame* frame,void* result) {
    if(!improved || frame!=object->stateFrame || !isPuss(object)) return finishAnimation(object,frame,result);
    if(isRunning(frame,taunt) && positionOf(frame)==tauntFinishAnimation) return finishTaunt(object,frame,result);
    bool endsIdle=isRunning(frame,idle) && positionOf(frame)==idleFinishAnimation;
    if(!endsIdle || !isFighting(object)) return finishAnimation(object,frame,result);
    moveTo(frame,idleNextMove);
    fadeLandingPose(object);
    waitOneMoment(object);
}

bool isStop(const WaitingState& waiting,int position) {
    return std::find(waiting.stops.begin(),waiting.stops.end(),position)!=waiting.stops.end();
}
// Builds from 31 December 2026 saved positions of a longer script.
void repairPosition(ue::Object* object,int& position) {
    if(position<0 || !isPuss(object)) return;
    for(auto waiting:{&idle,&taunt}) {
        if(!isRunning(object->stateFrame,*waiting) || isStop(*waiting,position)) continue;
        position=waiting->nextStep;
        log("Puss boss: repaired a saved script position");
        return;
    }
}
void* readPosition;
extern "C" void __cdecl __attribute__((used,force_align_arg_pointer))
loadScriptPosition(ue::Object* object,ue::Archive* archive,int* position) {
    reinterpret_cast<void (__cdecl *)(ue::Archive*,int*)>(readPosition)(archive,position);
    if(archive->isLoading) repairPosition(object,*position);
}
// UObject::Serialize keeps the object in ESI at this call.
__attribute__((naked)) void onScriptPosition() {
    asm("pushl 8(%esp)\n pushl 8(%esp)\n pushl %esi\n call _loadScriptPosition\n addl $12,%esp\n ret");
}

bool isFightMove(const ue::State* state) {
    for(auto move:{L"stateJumpDown",L"stateRunJumpUp",L"stateAttackShrek",
                   L"stateHitAndJumpBack",L"stateMissAndJumpBack",L"stateKnockBack"})
        if(ue::isNamed(state,move)) return true;
    return false;
}
bool shouldSpeedUp(const ue::Object* actor) {
    if(!improved || !isPuss(actor)) return false;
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

template<class Hook>
bool replaceNative(int index,Native& original,Hook hook) {
    auto native=ue::natives()+index;
    void* replacement=reinterpret_cast<void*>(hook);
    original=reinterpret_cast<Native>(*native);
    return writeBytes(native,&replacement,sizeof replacement);
}
bool install(Byte* engineModule) {
    auto scriptPlayAnimationCall=engineModule+0x1cf90f;
    auto scriptPositionCall=reinterpret_cast<Byte*>(GetModuleHandleW(L"Core.dll"))+0x5ba2d;
    if(memcmp(scriptPlayAnimationCall,"\xff\x90\x6c\x01\x00\x00",6)) return false;
    if(memcmp(scriptPositionCall,"\xe8\xe0\x75\xfa\xff",5)) return false;
    readPosition=scriptPositionCall+5+ue::At<int>(scriptPositionCall,1);
    return replaceNative(ue::nativeSleep,sleep,onSleep) &&
           replaceNative(ue::nativeFinishAnimation,finishAnimation,onFinishAnimation) &&
           branch(scriptPositionCall,onScriptPosition,5) &&
           branch(scriptPlayAnimationCall,onPlayAnimation,6);
}
}

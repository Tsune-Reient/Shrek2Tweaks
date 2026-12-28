#pragma once

namespace camera {
// FOVController.Tick and Finish write both fields, even if ResetOnEnd
// already ran. Leave PlayerController.AdjustView's own transitions alone.
constexpr bool stale(float angle,float desired,float normal,bool inScene,bool zooming) {
    return !inScene && !zooming && angle==desired && angle!=normal;
}
static_assert(stale(73,73,85,false,false) && !stale(73,73,85,true,false));
static_assert(!stale(73,85,85,false,false) && !stale(73,73,85,false,true));

// Only arm recovery for KWGame's two cinematic writers, not an arbitrary
// steady player FOV. Tick starts with CurTime += dt; Finish ends in Destroy().
Rand addTime,destroy;
bool pending;

template<Rand& original,int size,int position>
void __fastcall __attribute__((force_align_arg_pointer))
track(void* self,void*,ScriptFrame* frame,int* result) {
    auto node=frame->node;
    if(*reinterpret_cast<int*>(node+80)==size &&
       frame->code==*reinterpret_cast<Byte**>(node+76)+position &&
       !wcscmp(materialName(*reinterpret_cast<void**>(static_cast<Byte*>(self)+36)),L"FOVController"))
        pending=true;
    original(self,frame,result);
}

bool install(Rand* natives) {
    addTime=natives[0xb8];
    destroy=natives[0x117];
    if(!addTime || !destroy || !findObject) return false;
    DWORD tickHook=DWORD(track<addTime,133,1>), finishHook=DWORD(track<destroy,54,51>);
    if(!writeBytes(natives+0xb8,&tickHook,4)) return false;
    if(writeBytes(natives+0x117,&finishHook,4)) return true;
    writeBytes(natives+0xb8,&addTime,4);
    return false;
}

Byte* activeScene() {
    auto find=[](const wchar_t* name){ return static_cast<Byte*>(findObject(nullptr,nullptr,name,0)); };
    static auto cls=find(L"KWGame.KWCutScene");
    static auto last=find(L"KWGame.KWCutScene.LastTriggeredCutscene");
    static auto active=find(L"KWGame.KWCutScene.bInCutScene");
    if(!cls || !last || !active) return nullptr;
    auto defaults=*reinterpret_cast<Byte**>(cls+1260);
    if(!defaults) return nullptr;
    auto scene=*reinterpret_cast<Byte**>(defaults+*reinterpret_cast<int*>(last+76));
    return scene && (*reinterpret_cast<DWORD*>(scene+*reinterpret_cast<int*>(active+76)) &
                     *reinterpret_cast<DWORD*>(active+112)) ? scene : nullptr;
}
void afterTick(Byte* viewport) {
    if(!pending) return;
    pending=false;
    if(!viewport) return;
    auto player=*reinterpret_cast<Byte**>(viewport+0x34);
    if(!player) return;
    auto find=[](const wchar_t* name){ return static_cast<Byte*>(findObject(nullptr,nullptr,name,0)); };
    auto offset=[](Byte* field){ return *reinterpret_cast<int*>(field+76); };
    auto flag=[&](Byte* object,Byte* field){
        return *reinterpret_cast<DWORD*>(object+offset(field)) & *reinterpret_cast<DWORD*>(field+112);
    };
    static auto pawn=find(L"Engine.Controller.Pawn");
    static auto normalField=find(L"Engine.PlayerController.DefaultFOV");
    static auto desiredField=find(L"Engine.PlayerController.DesiredFOV");
    static auto zoom=find(L"Engine.PlayerController.bZooming");
    static auto stasis=find(L"Engine.Actor.bStasis");
    if(!pawn || !normalField || !desiredField || !zoom || !stasis ||
       !*reinterpret_cast<void**>(player+offset(pawn))) return;
    auto& angle=*reinterpret_cast<float*>(player+0x3fc);
    float normal=*reinterpret_cast<float*>(player+offset(normalField));
    if(angle==normal || flag(player,stasis)) return;

    // Non-player-controlled shots can retain the pawn. Consult the live
    // KWCutScene instance, not a cached actor from the previous map.
    auto& desired=*reinterpret_cast<float*>(player+offset(desiredField));
    if(activeScene()) {
        // Finish can run before the last cue. Recheck on the handoff to play.
        pending=true;
        return;
    }
    if(stale(angle,desired,normal,false,flag(player,zoom))) angle=desired=normal;
}
}

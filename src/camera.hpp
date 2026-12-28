#pragma once

namespace camera {
// FOVController.Tick and Finish write both fields, even if ResetOnEnd
// already ran. Leave PlayerController.AdjustView's own transitions alone.
constexpr bool stale(float angle,float desired,float normal,bool inScene,bool zooming) {
    return !inScene && !zooming && angle==desired && angle!=normal;
}
static_assert(stale(80,80,85,false,false) && stale(65,65,85,false,false));
static_assert(stale(73,73,85,false,false) && !stale(73,73,85,true,false));
static_assert(!stale(73,85,85,false,false) && !stale(73,73,85,false,true));

// A saved FOVController can resume writing for several seconds after load.
// Tick starts with CurTime += dt; Finish ends in Destroy().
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
    static auto level=find(L"Engine.Actor.Level");
    if(!cls || !last || !active || !level || !display::viewportPtr) return nullptr;
    auto defaults=*reinterpret_cast<Byte**>(cls+1260);
    if(!defaults) return nullptr;
    auto scene=*reinterpret_cast<Byte**>(defaults+*reinterpret_cast<int*>(last+76));
    // LastTriggeredCutscene can retain the running front-end book after loading a save.
    auto player=*reinterpret_cast<Byte**>(display::viewportPtr+0x34);
    auto world=[&](Byte* actor){ return *reinterpret_cast<Byte**>(actor+*reinterpret_cast<int*>(level+76)); };
    if(!scene || !player || world(scene)!=world(player)) return nullptr;
    return (*reinterpret_cast<DWORD*>(scene+*reinterpret_cast<int*>(active+76)) &
            *reinterpret_cast<DWORD*>(active+112)) ? scene : nullptr;
}
// Gameplay hints also run as KWCutScene, but don't possess the camera.
bool cinematic() {
    auto scene=findObject ? activeScene() : nullptr;
    if(!scene) return false;
    static auto field=static_cast<Byte*>(findObject(nullptr,nullptr,L"KWGame.KWCutScene.CameraToBeControlled",0));
    return field && *reinterpret_cast<void**>(scene+*reinterpret_cast<int*>(field+76));
}
void afterTick(Byte* viewport) {
    if(!viewport || !findObject) return;
    auto player=*reinterpret_cast<Byte**>(viewport+0x34);
    auto find=[](const wchar_t* name){ return static_cast<Byte*>(findObject(nullptr,nullptr,name,0)); };
    auto offset=[](Byte* field){ return *reinterpret_cast<int*>(field+76); };
    auto flag=[&](Byte* object,Byte* field){
        return *reinterpret_cast<DWORD*>(object+offset(field)) & *reinterpret_cast<DWORD*>(field+112);
    };
    static auto pawn=find(L"Engine.Controller.Pawn");
    // A save can restore DesiredFOV again when the same controller switches
    // from a temporary pawn to the saved hero (e.g. Shrek to Donkey).
    static Byte *lastPlayer, *lastHero;
    auto hero=player && pawn ? *reinterpret_cast<Byte**>(player+offset(pawn)) : nullptr;
    if(player!=lastPlayer || hero!=lastHero) {
        lastPlayer=player;
        lastHero=hero;
        pending=true;
    }
    if(!hero || !pending) return;
    static auto normalField=find(L"Engine.PlayerController.DefaultFOV");
    static auto desiredField=find(L"Engine.PlayerController.DesiredFOV");
    static auto zoom=find(L"Engine.PlayerController.bZooming");
    static auto stasis=find(L"Engine.Actor.bStasis");
    if(!normalField || !desiredField || !zoom || !stasis) return;
    auto& angle=*reinterpret_cast<float*>(player+0x3fc);
    float normal=*reinterpret_cast<float*>(player+offset(normalField));
    if(flag(player,stasis)) return;

    // Non-player-controlled shots can retain the pawn. Consult the live
    // KWCutScene instance, not a cached actor from the previous map.
    auto& desired=*reinterpret_cast<float*>(player+offset(desiredField));
    bool scene=activeScene()!=nullptr, zooming=flag(player,zoom);
    // AdjustView may still be converging on the saved DesiredFOV.
    pending=scene || (!zooming && angle!=desired && desired!=normal);
    if(stale(angle,desired,normal,scene,zooming)) angle=desired=normal;
}
}

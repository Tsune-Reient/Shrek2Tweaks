#pragma once

// See docs/air-attack.md. Chained contacts keep the stock hero state and
// animation. Only the victim's damage decision changes.
namespace airAttack {
bool chains=true;
const ue::Object* chainingHero;
ue::Object* pendingLandingRestore;
ue::Object *impactHero,*impactVictim,*impactController;
ue::Function *damageEnemy,*pawnBaseChange;
Rand originalIsInState,originalVirtual,originalCast;
ScriptFrame* damageFrame;
const Byte* damageOperand;
int minimumDamage;

struct LandingAnimations {
    int standing;
    int running;
};

void load() {
    chains=GetPrivateProfileIntW(L"Game",L"ChainJumpAttack",1,settings)!=0;
}

bool isInState(const ue::Object* pawn,const wchar_t* name) {
    auto state=ue::stateOf(pawn);
    return state && ue::isNamed(state,name);
}
bool isAttacking(const ue::Object* pawn) {
    return isInState(pawn,L"stateStartAirAttack") || isInState(pawn,L"stateContinueAirAttack");
}
// Only the currently possessed hero, never an NPC of a playable class.
bool isPlayerHero(const ue::Object* pawn) {
    auto viewport=ue::viewport();
    return pawn && viewport && viewport->player &&
        reinterpret_cast<const ue::Object*>(viewport->player->pawn)==pawn &&
        ue::isA(pawn,L"SHGame.ShHeroPawn");
}
void resetIfNotPlayer() {
    if(chainingHero && !isPlayerHero(chainingHero)) chainingHero=nullptr;
    if(pendingLandingRestore && !isPlayerHero(pendingLandingRestore)) pendingLandingRestore=nullptr;
}
void resetLevel() {
    chainingHero=nullptr;
    pendingLandingRestore=nullptr;
    impactHero=impactVictim=impactController=nullptr;
}
bool isCreature(const ue::Object* actor) {
    return ue::isA(actor,L"SHGame.ShEnemyCreature");
}
bool isEnemy(const ue::Object* actor) {
    if(ue::isA(actor,L"SHGame.EnemyBoss")) return false;
    return ue::isA(actor,L"SHGame.ShEnemy") || isCreature(actor);
}
bool eligible(ue::Object* actor) {
    auto health=ue::property<float>(actor,L"Engine.Pawn.Health");
    auto flag=ue::find<ue::Property>(L"SHGame.ShPawn.bCouldBeAttacked");
    return health && std::isfinite(*health) && *health>0 && *health<=10000.f &&
        flag && (ue::At<DWORD>(actor,flag->offset)&ue::At<DWORD>(flag,112));
}
void restoreLandingAnimations(ue::Object* pawn) {
    constexpr auto path=L"KWGame.KWPawn.LandAnims";
    auto current=ue::property<LandingAnimations>(pawn,path);
    auto original=ue::property<LandingAnimations>(pawn->objectClass->defaults,path);
    if(current && original) *current=*original;
}
// The original air-attack notifies use the attack landing sequences. Wait
// until the rebound chain reaches a real non-enemy surface, not each enemy bounce.
void finishTick() {
    resetIfNotPlayer();
    if(chainingHero && ue::At<Byte>(const_cast<ue::Object*>(chainingHero),65)!=2)
        chainingHero=nullptr;
    if(pendingLandingRestore && ue::At<Byte>(pendingLandingRestore,65)!=2 &&
        !isAttacking(pendingLandingRestore)) {
        restoreLandingAnimations(pendingLandingRestore);
        pendingLandingRestore=nullptr;
    }
}

// APawn::processLanded knows the actual hit actor before eventLanded plays
// the landing animation. Resume normal landing only after an enemy rebound.
using ProcessLanded=void (__thiscall *)(ue::Object*,Position,ue::Object*,float,int);
ProcessLanded processLanded;
bool endOnGround(ue::Object* hero,ue::Object* hit) {
    return pendingLandingRestore==hero && isPlayerHero(hero) &&
        !isAttacking(hero) && (!hit || !isEnemy(hit));
}
void __fastcall __attribute__((force_align_arg_pointer))
onProcessLanded(ue::Object* hero,void*,Position normal,ue::Object* hit,float dt,int iteration) {
    bool ending=endOnGround(hero,hit);
    auto landing=ending?ue::property<LandingAnimations>(hero,L"KWGame.KWPawn.LandAnims"):nullptr;
    LandingAnimations saved{};
    if(landing) {
        saved=*landing;
        restoreLandingAnimations(hero);
    }
    processLanded(hero,normal,hit,dt,iteration);
    // A failed native floor validation may leave the pawn falling.
    if(landing && pendingLandingRestore==hero && ue::At<Byte>(hero,65)==2)
        *landing=saved;
}
bool installLandingHook(Byte* engine) {
    auto site=engine+0x63bb;
    if(std::memcmp(site,"\xe9\x10\x1c\x18\x00",5)) return false;
    processLanded=reinterpret_cast<ProcessLanded>(engine+0x187fd0);
    return branch(site,onProcessLanded,5,true);
}

bool landOn(ue::Object* hero,ue::Object* target) {
    if(!isEnemy(target)) {
        chainingHero=nullptr;
        return false;
    }
    if(chainingHero==hero) return true;
    if(isAttacking(hero)) chainingHero=hero;
    return false;
}

// Only the two IsInState(name) queries in ShEnemyController.DamageEnemy's
// Crushed branch. Original evaluator runs once; no actual state change.
bool damageStateSite(void* self,ScriptFrame* sf) {
    if(!impactHero || !impactController || self!=impactHero || !sf ||
       sf->object!=reinterpret_cast<Byte*>(impactController) ||
       sf->node!=reinterpret_cast<Byte*>(damageEnemy) || !damageEnemy)
        return false;
    const auto& script=damageEnemy->base.script;
    if(script.count!=1162 || !script.data) return false;
    if(sf->code!=script.data+828 && sf->code!=script.data+848) return false;
    if(sf->code[0]!=0x21 || sf->code[5]!=0x16) return false;
    auto name=sequenceName(sf->code+1);
    return name && !wcscmp(name,sf->code==script.data+828?
        L"stateStartAirAttack":L"stateContinueAirAttack");
}
void __fastcall __attribute__((force_align_arg_pointer))
stateQuery(void* self,void*,ScriptFrame* sf,int* result) {
    bool chained=damageStateSite(self,sf);
    originalIsInState(self,sf,result);
    if(chained && result) *result=1;
}

// Creatures use HP rather than the regular enemy controller state. Raise
// only the first real TakeDamage argument inside the stock Pawn.BaseChange.
void __fastcall __attribute__((force_align_arg_pointer))
cast(void* self,void*,ScriptFrame* sf,int* result) {
    bool impact=damageFrame==sf && sf->code==damageOperand;
    originalCast(self,sf,result);
    if(impact && result && minimumDamage>0) {
        *result=std::max(*result,minimumDamage);
        damageFrame=nullptr;
        damageOperand=nullptr;
    }
}
void __fastcall __attribute__((force_align_arg_pointer))
virtualCall(void* self,void*,ScriptFrame* sf,int* result) {
    const Byte prefix[]={0x39,0x44,0xac,0xab,0x39,0x3f,0x39,0x44,0xaf,0x39,0x3f,0x26,0xac,0x36};
    bool hit=impactVictim && self==impactVictim && impactHero &&
        sf->object==reinterpret_cast<Byte*>(impactHero) && pawnBaseChange &&
        sf->node==reinterpret_cast<Byte*>(pawnBaseChange) && sf->code &&
        isCreature(impactVictim);
    if(hit) {
        auto name=sequenceName(sf->code);
        hit=name && !wcscmp(name,L"TakeDamage") &&
            !std::memcmp(sf->code+4,prefix,sizeof prefix);
    }
    auto hp=hit?ue::property<float>(impactVictim,L"Engine.Pawn.Health"):nullptr;
    if(!hp || !std::isfinite(*hp) || *hp<=0 || *hp>10000.f) {
        originalVirtual(self,sf,result);
        return;
    }
    auto oldFrame=damageFrame; auto oldOperand=damageOperand; int oldDamage=minimumDamage;
    damageFrame=sf; damageOperand=sf->code+5;
    minimumDamage=static_cast<int>(std::ceil(*hp));
    originalVirtual(self,sf,result);
    damageFrame=oldFrame; damageOperand=oldOperand; minimumDamage=oldDamage;
}

using Event=void (__thiscall *)(ue::Object*,ScriptFrame*,void*);
Event baseChange;
void __fastcall __attribute__((force_align_arg_pointer))
onBaseChange(ue::Object* pawn,void*,ScriptFrame* frame,void* result) {
    auto target=reinterpret_cast<ue::Actor*>(pawn)->base;
    resetIfNotPlayer();
    bool player=isPlayerHero(pawn);
    bool landing=chains && originalIsInState && target && player;
    bool chained=landing && (!isEnemy(target) || eligible(target)) && landOn(pawn,target);
    // Keep the scope on precisely this hero, victim and enemy controller.
    auto oldHero=impactHero,oldVictim=impactVictim,oldController=impactController;
    if(chained) {
        impactHero=pawn;
        impactVictim=target;
        auto controller=ue::property<ue::Object*>(target,L"Engine.Pawn.Controller");
        impactController=controller?*controller:nullptr;
    } else {
        impactHero=impactVictim=impactController=nullptr;
    }
    bool wasAttacking=isAttacking(pawn);
    baseChange(pawn,frame,result);
    impactHero=oldHero;impactVictim=oldVictim;impactController=oldController;
    if(wasAttacking && !isAttacking(pawn)) {
        if(player) pendingLandingRestore=pawn;
        else restoreLandingAnimations(pawn);
    }
}

bool installDamageHooks(Rand* natives,HMODULE core) {
    if(!verify(L"Engine.u","7614103b46331256e28af936d00d7d8fc1355a82323d9c49bdff05f9994244c4")) return false;
    auto state=natives[0x119],virt=natives[0x1b],castNative=natives[0x39];
    auto expected=reinterpret_cast<Rand>(GetProcAddress(core,"?execIsInState@UObject@@QAEXAAUFFrame@@QAX@Z"));
    auto body=reinterpret_cast<Rand>(reinterpret_cast<Byte*>(core)+0x327a0);
    if(!state || (state!=expected && state!=body) || !virt || !castNative) return false;
    originalIsInState=state; originalVirtual=virt; originalCast=castNative;
    DWORD a=DWORD(stateQuery),b=DWORD(virtualCall),c=DWORD(cast);
    if(writeBytes(natives+0x119,&a,4) && writeBytes(natives+0x1b,&b,4) &&
        writeBytes(natives+0x39,&c,4)) return true;
    DWORD oldA=DWORD(state),oldB=DWORD(virt),oldC=DWORD(castNative);
    writeBytes(natives+0x119,&oldA,4);writeBytes(natives+0x1b,&oldB,4);writeBytes(natives+0x39,&oldC,4);
    originalIsInState=nullptr;
    return false;
}
void install() {
    damageEnemy=ue::find<ue::Function>(L"SHGame.ShEnemyController.DamageEnemy");
    pawnBaseChange=ue::find<ue::Function>(L"Engine.Pawn.BaseChange");
    auto event=ue::find<ue::Function>(L"KWGame.KWPawn.BaseChange");
    auto replacement=reinterpret_cast<void*>(onBaseChange);
    if(!event || event->code==replacement) return;
    baseChange=reinterpret_cast<Event>(event->code);
    event->code=replacement;
    log(chains && originalIsInState ? "Air attack: stock visuals, chained enemy damage" : "Air attack: original");
}
}

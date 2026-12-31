#pragma once

// See docs/air-attack.md.
namespace airAttack {
bool chains=true;
const ue::Object* chainingHero;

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
bool isCreature(const ue::Object* actor) {
    return ue::isA(actor,L"SHGame.ShEnemyCreature");
}
bool isEnemy(const ue::Object* actor) {
    if(ue::isA(actor,L"SHGame.EnemyBoss")) return false;
    return ue::isA(actor,L"SHGame.ShEnemy") || isCreature(actor);
}

// Creatures lose health when stomped. Other enemies fall to any air attack.
void weaken(ue::Object* creature) {
    auto health=ue::property<float>(creature,L"Engine.Pawn.Health");
    if(health) *health=std::min(*health,1.f);
}
void restoreLandingAnimations(ue::Object* pawn) {
    constexpr auto path=L"KWGame.KWPawn.LandAnims";
    auto current=ue::property<LandingAnimations>(pawn,path);
    auto original=ue::property<LandingAnimations>(pawn->objectClass->defaults,path);
    if(current && original) *current=*original;
}

bool continueChain(ue::Object* hero,ue::Object* enemy) {
    if(isCreature(enemy)) weaken(enemy);
    if(!isInState(hero,L"StateIdle")) return false;
    ue::enterState(hero,L"SHGame.ShHeroPawn.stateContinueAirAttack");
    return true;
}
bool landOn(ue::Object* hero,ue::Object* target) {
    if(!isEnemy(target)) {
        chainingHero=nullptr;
        return false;
    }
    if(chainingHero==hero) return continueChain(hero,target);
    if(isAttacking(hero)) chainingHero=hero;
    return false;
}

using Event=void (__thiscall *)(ue::Object*,ScriptFrame*,void*);
Event baseChange;

void __fastcall __attribute__((force_align_arg_pointer))
onBaseChange(ue::Object* pawn,void*,ScriptFrame* frame,void* result) {
    auto target=reinterpret_cast<ue::Actor*>(pawn)->base;
    bool isLanding=chains && target && ue::isA(pawn,L"SHGame.PIB");
    bool isChained=isLanding && landOn(pawn,target);
    bool wasAttacking=isAttacking(pawn);
    baseChange(pawn,frame,result);
    if(isChained && isAttacking(pawn)) ue::enterState(pawn,L"SHGame.ShHeroPawn.StateIdle");
    if(wasAttacking && !isAttacking(pawn)) restoreLandingAnimations(pawn);
}

void install() {
    auto event=ue::find<ue::Function>(L"KWGame.KWPawn.BaseChange");
    auto replacement=reinterpret_cast<void*>(onBaseChange);
    if(!event || event->code==replacement) return;
    baseChange=reinterpret_cast<Event>(event->code);
    event->code=replacement;
    log(chains ? "Air attack: chains" : "Air attack: original");
}
}

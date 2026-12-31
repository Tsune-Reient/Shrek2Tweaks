// Continue a lethal Puss air attack through subsequent stock pawn bounces.
// Do not change the attack state, LandAnims, velocity, gravity, or bounce code.
namespace chainAttack {
Rand originalCall, originalCast;
using IsA= int (__thiscall *)(void*,void*);
IsA isA;
Byte *player, *pawnField, *health, *attackable, *baseChange, *pib, *enemy, *creature, *boss;
bool chained=false;
ScriptFrame* damageFrame=nullptr;
const Byte* damageOperand=nullptr;
int minimumDamage=0;

template<class T> T value(const void* p,int offset) {
    return *reinterpret_cast<const T*>(static_cast<const Byte*>(p)+offset);
}
Byte* lookup(const wchar_t* name) { return static_cast<Byte*>(findObject(nullptr,nullptr,name,0)); }
int offset(Byte* property) { return value<int>(property,76); }
bool resolve() {
    if(!pawnField) pawnField=lookup(L"Engine.Controller.Pawn");
    if(!health) health=lookup(L"Engine.Pawn.Health");
    if(!attackable) attackable=lookup(L"SHGame.shpawn.bCouldBeAttacked");
    if(!baseChange) baseChange=lookup(L"Engine.Pawn.BaseChange");
    if(!pib) pib=lookup(L"SHGame.PIB");
    if(!enemy) enemy=lookup(L"SHGame.ShEnemy");
    if(!creature) creature=lookup(L"SHGame.ShEnemyCreature");
    if(!boss) boss=lookup(L"SHGame.EnemyBoss");
    return pawnField&&health&&attackable&&baseChange&&pib&&enemy&&creature&&boss;
}
void updatePlayer(bool reset=false) {
    if(!isA) return;
    Byte* next=nullptr;
    if(resolve() && display::viewportPtr)
        if(auto controller=value<Byte*>(display::viewportPtr,52))
            next=value<Byte*>(controller,offset(pawnField));
    if(reset || next!=player || !next || !isA(next,pib) ||
       value<float>(next,offset(health))<=0 || next[65]!=2) chained=false;
    player=next;
}
bool eligible(void* p) {
    return p && (isA(p,enemy)||isA(p,creature)) && !isA(p,boss) &&
        value<float>(p,offset(health))>0 &&
        (value<DWORD>(p,offset(attackable))&value<DWORD>(attackable,112));
}
bool airAttack() {
    auto f=value<Byte*>(player,12);
    auto node=f?value<Byte*>(f,28):nullptr;
    return node && (!wcscmp(materialName(node),L"stateStartAirAttack") ||
                    !wcscmp(materialName(node),L"stateContinueAirAttack"));
}
void __fastcall __attribute__((force_align_arg_pointer)) cast(void* self,void*,ScriptFrame* sf,int* result) {
    bool impact=damageFrame==sf && sf->code==damageOperand;
    originalCast(self,sf,result);
    if(impact && result && minimumDamage>0) {
        *result=std::max(*result,minimumDamage);
        damageFrame=nullptr; damageOperand=nullptr;
    }
}
void __fastcall __attribute__((force_align_arg_pointer)) call(void* self,void*,ScriptFrame* sf,int* result) {
    if(!player || !sf->code || sf->object!=player || !pib || !isA(player,pib)) {
        originalCall(self,sf,result); return;
    }
    const auto name=sequenceName(sf->code);
    if(!name){originalCall(self,sf,result);return;}
    // A separate jump, including a double jump, ends the old chain.
    if(self==player && (!wcscmp(name,L"DoJump") || !wcscmp(name,L"DoJump_Player"))) chained=false;
    // Exact first TakeDamage argument inside the stock Pawn.BaseChange pawn
    // branch. The engine already selected the real contact and its victim.
    const Byte prefix[]={0x39,0x44,0xac,0xab,0x39,0x3f,0x39,0x44,0xaf,0x39,0x3f,0x26,0xac,0x36};
    if(sf->node!=baseChange || wcscmp(name,L"TakeDamage") ||
       value<Byte*>(player,76)!=self ||
       std::memcmp(sf->code+4,prefix,sizeof prefix)) {
        originalCall(self,sf,result); return;
    }
    if(!eligible(self)) {
        // A live non-enemy pawn breaks the chain; corpses retain stock bounce behavior.
        if(value<float>(self,offset(health))>0) chained=false;
        originalCall(self,sf,result); return;
    }
    const bool initiating=airAttack();
    const float hp=value<float>(self,offset(health));
    bool continuing=chained && !initiating && std::isfinite(hp) && hp<=10000.f;
    auto previousFrame=damageFrame; auto previousOperand=damageOperand; int previousDamage=minimumDamage;
    if(continuing) {
        damageFrame=sf; damageOperand=sf->code+5;
        minimumDamage=static_cast<int>(std::ceil(hp));
    }
    originalCall(self,sf,result);
    damageFrame=previousFrame; damageOperand=previousOperand; minimumDamage=previousDamage;
    // Arm only when a genuine eligible enemy died on the original attack.
    // The following native JumpOffPawn, not this hook, determines the bounce.
    if(initiating) chained=value<float>(self,offset(health))<=0;
    else if(continuing && value<float>(self,offset(health))>0) chained=false;
    else if(continuing) {
        static bool logged=false;
        if(!logged){log("Puss air attack: subsequent enemy impact damage active");logged=true;}
    }
}
bool install(Rand* natives,HMODULE core) {
    if(!verify(L"Engine.u","7614103b46331256e28af936d00d7d8fc1355a82323d9c49bdff05f9994244c4")) return false;
    isA=reinterpret_cast<IsA>(DWORD(GetProcAddress(core,"?IsA@UObject@@QBEHPAVUClass@@@Z")));
    originalCall=natives[0x1b];originalCast=natives[0x39];
    if(!isA||!originalCall||!originalCast)return false;
    DWORD a=DWORD(call),b=DWORD(cast);
    if(!writeBytes(natives+0x1b,&a,4))return false;
    if(!writeBytes(natives+0x39,&b,4)){DWORD old=DWORD(originalCall);writeBytes(natives+0x1b,&old,4);return false;}
    return true;
}
}

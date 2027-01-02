#pragma once

// The save format, default health, motion, animation and damage types are
// untouched. Difficulty is an immediately applied global gameplay option.
namespace difficulty {
enum Mode { Vanilla, Easy, Normal, Hard, ShrekMustDie, HappilyEverAfter, Count };
constexpr const wchar_t* names[]={L"Vanilla",L"Easy",L"Normal",L"Hard",L"Shrek Must Die",L"Happily Ever After... or Not"};
constexpr const wchar_t* russian[]={L"Оригинал",L"Легко",L"Нормально",L"Сложно",L"Шрек должен умереть",L"Долго и счастливо... или нет"};
int mode=Vanilla;
bool installed;
bool checkpointsInstalled;
constexpr bool noCheckpoints(int selected) { return selected==ShrekMustDie || selected==HappilyEverAfter; }

// Only override the stock death-state branch selecting a slotted checkpoint.
// Its existing fallback travels to ?restart. A loaded save needs the original map name.
Rand originalJumpIfNot;
void __fastcall __attribute__((force_align_arg_pointer))
deathJump(void* self,void*,ScriptFrame* frame,int* result) {
    Byte* restart=nullptr;
    if(checkpointsInstalled && noCheckpoints(mode) && frame && frame->node && frame->code &&
       ue::ready()) {
        auto state=reinterpret_cast<ue::State*>(frame->node);
        auto& script=state->base.script;
        if(script.count==532 && script.data && frame->code==script.data+0x15f &&
           !std::memcmp(script.data+0x15e,"\x07\xe0\x01\x6f\x84\x39\x4a",7) &&
           !std::memcmp(script.data+0x1f0,"\x05\x00\x00\x1f?restart",12) &&
           state==ue::find<ue::State>(L"SHGame.ShHeroPawn.stateHeroDying") &&
           airAttack::isPlayerHero(static_cast<ue::Object*>(frame->object)))
            restart=script.data+0x1e0;
    }
    originalJumpIfNot(self,frame,result);
    if(restart) frame->code=restart;
}

// A loaded .usa replaces the engine's LastURL with the save filename.
// LevelEnterText is the original retail map identifier, serialized in saves.
Rand originalStringConst;
using AssignString=ue::Array<wchar_t>* (__thiscall *)(ue::Array<wchar_t>*,const wchar_t*);
AssignString assignString;
std::wstring checkedMapName(const ue::Array<wchar_t>& value) {
    if(!value.data || value.count<2 || value.count>64 || value.data[value.count-1]) return {};
    std::wstring name(value.data,value.count-1);
    if(name.size()>4 && !_wcsicmp(name.c_str()+name.size()-4,L".unr")) name.resize(name.size()-4);
    if(name.empty() || name.find_first_not_of(L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_")!=std::wstring::npos) return {};
    return name;
}
void __fastcall __attribute__((force_align_arg_pointer))
restartString(void* self,void*,ScriptFrame* frame,int* result) {
    std::wstring map;
    if(checkpointsInstalled && noCheckpoints(mode) && result && frame && frame->node && frame->code &&
       ue::ready()) {
        auto state=reinterpret_cast<ue::State*>(frame->node);
        auto& script=state->base.script;
        if(script.count==532 && script.data &&
           (frame->code==script.data+0x14e || frame->code==script.data+0x1f4) &&
           !std::memcmp(frame->code-1,"\x1f?restart",10) &&
           state==ue::find<ue::State>(L"SHGame.ShHeroPawn.stateHeroDying") &&
           airAttack::isPlayerHero(static_cast<ue::Object*>(frame->object))) {
            auto hero=static_cast<ue::Actor*>(frame->object);
            auto text=hero->level?ue::property<ue::Array<wchar_t>>(hero->level,L"Engine.LevelInfo.LevelEnterText"):nullptr;
            if(text) map=checkedMapName(*text);
            if(!map.empty()) {
                auto package=ue::outerOf(&hero->object);
                auto path=std::wstring(root)+L"..\\Maps\\"+map+L".unr";
                DWORD attrs=GetFileAttributesW(path.c_str());
                if(!package || !_wcsicmp(ue::nameOf(package),map.c_str()) ||
                   attrs==INVALID_FILE_ATTRIBUTES || (attrs&FILE_ATTRIBUTE_DIRECTORY)) map.clear();
            }
        }
    }
    originalStringConst(self,frame,result);
    if(!map.empty()) assignString(reinterpret_cast<ue::Array<wchar_t>*>(result),map.c_str());
}

bool checkpointTouch(ue::Function* fn) {
    if(!fn) return false;
    switch(fn->base.script.count) {
    case 225: return fn==ue::find<ue::Function>(L"SHGame.SavePointFairy.Touch");
    case 331: return fn==ue::find<ue::Function>(L"SHGame.SHSavePoint.Touch");
    case 129: return fn==ue::find<ue::Function>(L"KWGame.SavePoint.Touch");
    }
    return false;
}

// Cull only fairies and their owned effects at the native actor draw entry.
// Never change persistent visibility, collision or state fields in a save.
using RenderActor=void (__thiscall *)(ue::Object**,void*,void*,void*,void*);
RenderActor originalRenderActor;
ue::Class* fairyClass;
int fairyOwnerOffset=-1;
void refreshFairyClass() {
    fairyClass=ue::find<ue::Class>(L"SHGame.SavePointFairy");
    auto owner=ue::find<ue::Property>(L"Engine.Actor.Owner");
    fairyOwnerOffset=owner?owner->offset:-1;
}
bool fairyVisual(ue::Object* actor) {
    if(!fairyClass || fairyOwnerOffset<0) return false;
    for(int i=0;actor && i<4;++i) {
        if(ue::derivesFrom(actor->objectClass,fairyClass)) return true;
        actor=ue::At<ue::Object*>(actor,fairyOwnerOffset);
    }
    return false;
}
void __fastcall __attribute__((force_align_arg_pointer))
renderActor(ue::Object** dynamic,void*,void* scene,void* lights,void* projectors,void* ri) {
    if(checkpointsInstalled && noCheckpoints(mode) && dynamic && fairyVisual(*dynamic)) return;
    originalRenderActor(dynamic,scene,lights,projectors,ri);
}
bool installCheckpoints(Rand* natives,HMODULE core,Byte* engine) {
    auto site=engine+0x499e;
    auto jump=natives[7],stringConst=natives[0x1f];
    auto expected=reinterpret_cast<Rand>(reinterpret_cast<Byte*>(core)+0x33b30);
    auto thunk=reinterpret_cast<Rand>(reinterpret_cast<Byte*>(core)+0x2e7d);
    auto stringBody=reinterpret_cast<Rand>(reinterpret_cast<Byte*>(core)+0x3d0e0);
    auto stringThunk=reinterpret_cast<Rand>(reinterpret_cast<Byte*>(core)+0x2d9c);
    if((jump!=expected && jump!=thunk) || (stringConst!=stringBody && stringConst!=stringThunk) || std::memcmp(site,"\xe9\x6d\x7d\x19\x00",5)) return false;
    originalJumpIfNot=jump;
    originalStringConst=stringConst;
    assignString=reinterpret_cast<AssignString>(reinterpret_cast<Byte*>(core)+0x3fbc);
    originalRenderActor=reinterpret_cast<RenderActor>(engine+0x19c710);
    DWORD hook=DWORD(deathJump),old=DWORD(jump),str=DWORD(restartString),oldStr=DWORD(stringConst);
    if(!writeBytes(natives+7,&hook,4)) return false;
    if(!writeBytes(natives+0x1f,&str,4) || !branch(site,renderActor,5,true)) {
        writeBytes(natives+7,&old,4);
        writeBytes(natives+0x1f,&oldStr,4);
        return false;
    }
    checkpointsInstalled=true;
    return true;
}

int parse(const wchar_t* value) {
    for(int i=0;i<Count;++i) if(!_wcsicmp(value,names[i])) return i;
    return Vanilla;
}
void load() {
    wchar_t value[64];
    GetPrivateProfileStringW(L"Game",L"Difficulty",names[Vanilla],value,64,settings);
    mode=parse(value);
}
void select(int item) {
    if(item<0 || item>=Count || !installed) return;
    if(WritePrivateProfileStringW(L"Game",L"Difficulty",names[item],settings)) mode=item;
    else log("Cannot save difficulty");
}
bool validHealth(float hp) { return std::isfinite(hp) && hp>0 && hp<=1000000.f; }
int playerAmount(int selected,int amount,float hp) {
    if(amount<=0 || selected==Vanilla || !validHealth(hp)) return amount;
    if(selected==HappilyEverAfter) return std::max(amount,static_cast<int>(std::ceil(hp)));
    // Calibrate against the stock 100 HP hero and a 5 HP combat hit.
    // Taper the extra damage above 5 HP rather than multiplying powerful
    // hazards into new instant kills. Existing lethal damage is unchanged.
    constexpr int target[]={5,9,17,25,50};
    if(selected<0 || selected>ShrekMustDie || amount>=100) return amount;
    int hit=target[selected];
    if(amount<=5) return (amount*hit+4)/5;
    return std::min(99,amount+((hit-5)*(100-amount)+94)/95);
}
float enemyAmount(int selected,float amount,float hp,bool chained) {
    if(amount<=0 || !std::isfinite(amount) || !validHealth(hp)) return amount;
    if(selected==HappilyEverAfter) return std::max(amount,std::ceil(hp));
    // Half of real HP loss = twice effective health, including odd damage
    // values. No repeated doubling when reloading an existing save.
    if(selected==ShrekMustDie && !chained) return amount*.5f;
    return amount;
}

using ProcessInternal=void (__thiscall *)(ue::Object*,ScriptFrame*,void*);
ProcessInternal originalProcess;
Rand originalCast;
enum Target { None, Hero, Regular, Rat, Creature };
struct Damage {
    ScriptFrame* frame;
    ue::Object* victim;
    Target target;
    float applied;
    bool appliedValid;
};
Damage* active;

bool damageParameter(ue::Function* fn) {
    if(!fn || !fn->base.children) return false;
    auto p=reinterpret_cast<ue::Property*>(fn->base.children);
    return p->offset==0 && (p->flags&ue::propertyIsParameter) &&
        ue::isNamed(p,L"Damage") && !wcscmp(ue::classNameOf(&p->field.object),L"IntProperty") &&
        ue::At<int>(p,56)==1 && ue::At<int>(p,60)==4;
}
Target identify(ue::Function* fn) {
    if(!fn) return None;
    switch(fn->base.script.count) {
    case 714: if(fn==ue::find<ue::Function>(L"SHGame.ShHeroPawn.TakeDamage")) return Hero; break;
    case 1162: if(fn==ue::find<ue::Function>(L"SHGame.ShEnemyController.DamageEnemy")) return Regular; break;
    case 224: if(fn==ue::find<ue::Function>(L"SHGame.Rat.TakeDamage")) return Rat; break;
    case 908: if(fn==ue::find<ue::Function>(L"Engine.Pawn.TakeDamage")) return Creature; break;
    }
    return None;
}
bool regularEnemy(ue::Object* victim) {
    return victim && airAttack::isEnemy(victim);
}
ue::Object* victimOf(ue::Object* self,Target target) {
    if(target==Regular) {
        auto p=ue::property<ue::Object*>(self,L"Engine.Controller.Pawn");
        return p && regularEnemy(*p) ? *p : nullptr;
    }
    if(target==Rat || target==Creature)
        return self && (airAttack::isCreature(self) || ue::isA(self,L"SHGame.Spider")) ? self : nullptr;
    return nullptr;
}

void __fastcall __attribute__((force_align_arg_pointer))
process(ue::Object* self,void*,ScriptFrame* frame,void* result) {
    if(mode==Vanilla || !self || !frame || !frame->node || !frame->locals || !ue::ready()) {
        originalProcess(self,frame,result);
        return;
    }
    auto fn=reinterpret_cast<ue::Function*>(frame->node);
    if(checkpointsInstalled && noCheckpoints(mode) && checkpointTouch(fn)) return;
    auto target=identify(fn);
    if(target==None || !damageParameter(fn)) {
        originalProcess(self,frame,result);
        return;
    }
    if(target==Hero && airAttack::isPlayerHero(self)) {
        auto hp=ue::property<float>(self,L"Engine.Pawn.Health");
        auto& amount=*reinterpret_cast<int*>(frame->locals);
        int saved=amount;
        if(hp) amount=playerAmount(mode,amount,*hp);
        originalProcess(self,frame,result);
        amount=saved;
        return;
    }
    auto victim=victimOf(self,target);
    if((mode==ShrekMustDie || mode==HappilyEverAfter) && victim) {
        Damage scope{frame,victim,target,0,false};
        auto prior=active; active=&scope;
        originalProcess(self,frame,result);
        active=prior;
        return;
    }
    originalProcess(self,frame,result);
}

// In the verified stock scripts these are the actual int-to-float casts for
// Health -= Damage (and the matching Health += Damage for rejected crushes).
// No script code, hero state or other cast is modified.
bool castSite(const Damage& scope,const ScriptFrame* frame,bool& refund) {
    refund=false;
    if(!frame || scope.frame!=frame || !frame->node || !frame->code) return false;
    auto fn=reinterpret_cast<ue::Function*>(frame->node);
    const auto& script=fn->base.script;
    if(!script.data || !damageParameter(fn)) return false;
    int offset=scope.target==Regular?0x15c:scope.target==Rat?7:scope.target==Creature?0x1b6:-1;
    if(offset<0 || script.count<offset+7) return false;
    if(scope.target==Regular && script.count>=0x387+7 && frame->code==script.data+0x387) refund=true;
    else if(frame->code!=script.data+offset) return false;
    auto operand=frame->code;
    return operand[-1]==0x39 && operand[0]==0x3f && operand[1]==0 &&
        *reinterpret_cast<ue::Field* const*>(operand+2)==fn->base.children && operand[6]==0x16;
}
void __fastcall __attribute__((force_align_arg_pointer))
cast(void* self,void*,ScriptFrame* frame,int* result) {
    auto scope=active;
    bool refund=false;
    bool match=scope && result && castSite(*scope,frame,refund);
    auto hp=match?ue::property<float>(scope->victim,L"Engine.Pawn.Health"):nullptr;
    float oldHealth=hp?*hp:0;
    originalCast(self,frame,result);
    if(!match) return;
    auto& amount=*reinterpret_cast<float*>(result);
    if(refund) {
        if(scope->appliedValid) amount=scope->applied;
        return;
    }
    bool chained=airAttack::impactVictim==scope->victim && airAttack::impactHero;
    amount=enemyAmount(mode,amount,oldHealth,chained);
    scope->applied=amount; scope->appliedValid=true;
}
bool install(Rand* natives,HMODULE core) {
    auto site=reinterpret_cast<Byte*>(core)+0x1997;
    // Core's exported ProcessInternal thunk is used by both ProcessEvent
    // and ordinary UnrealScript calls after parameters have been evaluated.
    if(std::memcmp(site,"\xe9\xe4\xa9\x03\x00",5) || !natives[0x39] ||
       !verify(L"Engine.u","7614103b46331256e28af936d00d7d8fc1355a82323d9c49bdff05f9994244c4")) return false;
    originalProcess=reinterpret_cast<ProcessInternal>(reinterpret_cast<Byte*>(core)+0x3c380);
    originalCast=natives[0x39];
    DWORD hook=DWORD(cast),previous=DWORD(originalCast);
    if(!writeBytes(natives+0x39,&hook,4)) return false;
    if(!branch(site,process,5,true)) {
        writeBytes(natives+0x39,&previous,4);
        return false;
    }
    installed=true;
    return true;
}
}

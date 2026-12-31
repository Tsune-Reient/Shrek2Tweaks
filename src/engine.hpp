#pragma once
#include <cstddef>

namespace ue {
template<class Result,class... Args>
Result ThisCall(void* function,void* self,Args... args) {
    return reinterpret_cast<Result (__thiscall *)(void*,Args...)>(function)(self,args...);
}
template<class T>
T& At(void* base,size_t offset) {
    return *reinterpret_cast<T*>(static_cast<Byte*>(base)+offset);
}
template<class T>
T* Export(const wchar_t* module,const char* symbol) {
    return reinterpret_cast<T*>(DWORD(GetProcAddress(GetModuleHandleW(module),symbol)));
}

template<class T>
struct Array {
    T* data;
    int count;
    int capacity;
};

struct Archive {
    Byte unknown00[0x10];
    int isLoading;
};
static_assert(offsetof(Archive,isLoading)==0x10);

struct Object;
struct State;
struct Class;
struct StateFrame {
    void* vtable;
    Byte* node;
    Object* object;
    Byte* code;
    Byte unknown10[0x0c];
    State* state;
    Byte unknown20[8];
    int latentAction;
};
struct Object {
    Byte unknown00[0x0c];
    StateFrame* stateFrame;
    Byte unknown10[0x10];
    int name;
    Class* objectClass;
};
struct Field {
    Object object;
    Byte unknown28[4];
    Field* super;
    Field* next;
    Field* hashNext;
};
struct Property {
    Field field;
    Byte unknown38[8];
    DWORD flags;
    Byte unknown44[8];
    int offset;
};
struct Struct {
    Field field;
    Byte unknown38[8];
    Field* children;
    Byte unknown44[8];
    Array<Byte> script;
};
struct Function {
    Struct base;
    Byte unknown58[0x2c];
    DWORD flags;
    Byte unknown88[0x0c];
    void* code;
};
struct State {
    Struct base;
    Byte unknown58[0x44];
    Function* functions[256];
};
struct Class {
    State state;
    Byte unknown49c[0x50];
    Byte* defaults;
};
static_assert(offsetof(StateFrame,code)==0x0c);
static_assert(offsetof(StateFrame,state)==0x1c);
static_assert(offsetof(StateFrame,latentAction)==0x28);
static_assert(offsetof(Object,stateFrame)==0x0c);
static_assert(offsetof(Object,name)==0x20);
static_assert(offsetof(Object,objectClass)==0x24);
static_assert(offsetof(Field,super)==0x2c);
static_assert(offsetof(Field,next)==0x30);
static_assert(offsetof(Field,hashNext)==0x34);
static_assert(offsetof(Property,flags)==0x40);
static_assert(offsetof(Property,offset)==0x4c);
static_assert(offsetof(Struct,children)==0x40);
static_assert(offsetof(Struct,script)==0x4c);
static_assert(offsetof(Function,flags)==0x84);
static_assert(offsetof(Function,code)==0x94);
static_assert(offsetof(State,functions)==0x9c);
static_assert(sizeof(State)==0x49c);
static_assert(offsetof(Class,defaults)==0x4ec);

constexpr int nativeSleep=256;
constexpr int nativeFinishAnimation=261;
constexpr int pollSleep=384;
constexpr DWORD functionIsExec=0x200;
constexpr DWORD functionIsNative=0x400;
constexpr DWORD propertyIsOptional=0x10;
constexpr DWORD propertyIsParameter=0x80;
constexpr DWORD propertyIsResult=0x400;

struct LevelInfo {
    Object object;
    Byte unknown28[0x5c4];
    Object* game;
};
struct Actor {
    Object object;
    Byte unknown28[0x24];
    Object* base;
    Byte unknown50[0x4c];
    LevelInfo* level;
};
struct Pawn {
    Object object;
    Byte unknown28[0x484];
    Object* weapon;
    Byte unknown4b0[4];
    Object* selectedItem;
};
struct PlayerController {
    Object object;
    Byte unknown28[0x74];
    LevelInfo* level;
    Byte unknowna0[0x350];
    Pawn* pawn;
    Byte unknown3f4[0x2dc];
    Object* hud;
    Byte unknown6d4[0x138];
    Object* cheatManager;
    Byte unknown810[4];
    Object* playerInput;
};
struct Level {
    Byte unknown00[0x30];
    Array<Object*> actors;
};
static_assert(offsetof(LevelInfo,game)==0x5ec);
static_assert(offsetof(Actor,base)==0x4c);
static_assert(offsetof(Actor,level)==0x9c);
static_assert(offsetof(Pawn,weapon)==0x4ac);
static_assert(offsetof(Pawn,selectedItem)==0x4b4);
static_assert(offsetof(PlayerController,level)==0x9c);
static_assert(offsetof(PlayerController,pawn)==0x3f0);
static_assert(offsetof(PlayerController,hud)==0x6d0);
static_assert(offsetof(PlayerController,cheatManager)==0x80c);
static_assert(offsetof(PlayerController,playerInput)==0x814);
static_assert(offsetof(Level,actors)==0x30);

struct Console {
    Byte unknown00[0x2c];
    DWORD flags;
    Byte unknown30[8];
    Byte consoleKey;
};
struct GuiController {
    Byte unknown00[0x50];
    Array<Object*> menuStack;
};
struct InteractionMaster {
    Byte unknown00[0x34];
    Console* console;
};
struct Viewport {
    Byte unknown00[0x34];
    PlayerController* player;
    GuiController* gui;
    Byte unknown3c[0x1c];
    InteractionMaster* interactions;
};
struct Canvas {
    Byte unknown00[0x38];
    float originX;
    float originY;
    float clipX;
    float clipY;
    float cursorX;
    float cursorY;
    Byte unknown50[0x0c];
    DWORD color;
    Byte unknown60[4];
    int width;
};
static_assert(offsetof(Console,flags)==0x2c);
static_assert(offsetof(Console,consoleKey)==0x38);
static_assert(offsetof(GuiController,menuStack)==0x50);
static_assert(offsetof(InteractionMaster,console)==0x34);
static_assert(offsetof(Viewport,player)==0x34);
static_assert(offsetof(Viewport,gui)==0x38);
static_assert(offsetof(Viewport,interactions)==0x58);
static_assert(offsetof(Canvas,originX)==0x38);
static_assert(offsetof(Canvas,cursorY)==0x4c);
static_assert(offsetof(Canvas,color)==0x5c);
static_assert(offsetof(Canvas,width)==0x64);

constexpr DWORD consoleIsVisible=2;

Viewport* viewport() {
    return reinterpret_cast<Viewport*>(display::viewportPtr);
}
bool ready() {
    return findObject && materialName && getOuter && sequenceName;
}
const wchar_t* nameOf(const void* object) {
    return materialName(const_cast<void*>(object));
}
const wchar_t* classNameOf(const Object* object) {
    return nameOf(object->objectClass);
}
Object* outerOf(Object* object) {
    return static_cast<Object*>(getOuter(object));
}
bool isNamed(const void* object,const wchar_t* name) {
    return !_wcsicmp(nameOf(object),name);
}
State* stateOf(const Object* object) {
    return object->stateFrame ? object->stateFrame->state : nullptr;
}
bool derivesFrom(const Class* candidate,const Class* ancestor) {
    for(auto field=&candidate->state.base.field;field;field=field->super)
        if(field==&ancestor->state.base.field) return true;
    return false;
}
template<class T>
T* find(const wchar_t* path) {
    return findObject ? static_cast<T*>(findObject(nullptr,nullptr,path,0)) : nullptr;
}
bool isA(const Object* object,const wchar_t* path) {
    auto ancestor=find<Class>(path);
    return ancestor && derivesFrom(object->objectClass,ancestor);
}
template<class T>
T* property(void* object,const wchar_t* path) {
    auto field=find<Property>(path);
    return field ? &At<T>(object,field->offset) : nullptr;
}
void** natives() {
    return Export<void*>(L"Core.dll","?GNatives@@3PAP8UObject@@AEXAAUFFrame@@QAX@ZA");
}
void callScript(Object* object,Function* function) {
    static auto processEvent=Export<void>(L"Core.dll","?ProcessEvent@UObject@@UAEXPAVUFunction@@PAX1@Z");
    void* const none=nullptr;
    if(processEvent) ThisCall<void>(processEvent,object,function,none,none);
}
void enterState(Object* object,const wchar_t* path) {
    static auto gotoState=Export<void>(L"Core.dll","?GotoState@UObject@@UAE?AW4EGotoState@@VFName@@@Z");
    auto state=find<State>(path);
    if(gotoState && state) ThisCall<int>(gotoState,object,state->base.field.object.name);
}
void* findMaterial(const wchar_t* name) {
    void* const anyPackage=reinterpret_cast<void*>(-1);
    return materialClass ? findObject(materialClass(),anyPackage,name,0) : nullptr;
}
Array<Object*>* allObjects() {
    return Export<Array<Object*>>(L"Core.dll","?GObjObjects@UObject@@0V?$TArray@PAVUObject@@@@A");
}
bool menuIsOpen() {
    auto gui=viewport() ? viewport()->gui : nullptr;
    return gui && gui->menuStack.count>0;
}
const wchar_t* textOfName(void* name) {
    return sequenceName(name);
}
}

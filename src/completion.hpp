#pragma once

namespace completion {
using shell::String;
using Items=std::vector<shell::Item>;
using CommandMap=std::map<String,shell::Command>;
ue::Level* level;

String lower(String text) {
    for(auto& character:text) character=std::towlower(character);
    return text;
}
void sortByText(Items& items) {
    std::sort(items.begin(),items.end(),[](const shell::Item& a,const shell::Item& b) {
        return _wcsicmp(a.text.c_str(),b.text.c_str())<0;
    });
}
void removeRepeats(Items& sorted) {
    auto sameText=[](const shell::Item& a,const shell::Item& b) { return shell::same(a.text,b.text); };
    sorted.erase(std::unique(sorted.begin(),sorted.end(),sameText),sorted.end());
}

Items maps() {
    constexpr size_t extensionLength=4;
    wchar_t pattern[MAX_PATH];
    if(swprintf(pattern,MAX_PATH,L"%ls..\\Maps\\*.unr",root)<0) return {};
    WIN32_FIND_DATAW entry;
    auto search=FindFirstFileW(pattern,&entry);
    if(search==INVALID_HANDLE_VALUE) return {};
    Items items;
    do {
        String file=entry.cFileName;
        items.push_back({file.substr(0,file.size()-extensionLength),L""});
    } while(FindNextFileW(search,&entry));
    FindClose(search);
    return items;
}
Items tags() {
    auto tagProperty=ue::find<ue::Property>(L"Engine.Actor.Tag");
    if(!level || !tagProperty) return {};
    Items items;
    for(int i=0;i<level->actors.count;++i) {
        auto actor=level->actors.data[i];
        if(!actor) continue;
        String tag=ue::textOfName(&ue::At<int>(actor,tagProperty->offset));
        String className=ue::classNameOf(actor);
        bool isDefault=shell::same(tag,className);
        bool isEmpty=shell::same(tag,L"None");
        if(!isDefault && !isEmpty) items.push_back({tag,className});
    }
    sortByText(items);
    removeRepeats(items);
    return items;
}
Items actorClasses() {
    auto objects=ue::allObjects();
    auto actor=ue::find<ue::Class>(L"Engine.Actor");
    if(!objects || !actor) return {};
    auto classOfClasses=reinterpret_cast<ue::Object*>(actor)->objectClass;
    Items items;
    for(int i=0;i<objects->count;++i) {
        auto object=objects->data[i];
        if(!object || object->objectClass!=classOfClasses) continue;
        if(!ue::derivesFrom(reinterpret_cast<ue::Class*>(object),actor)) continue;
        items.push_back({String(ue::nameOf(ue::outerOf(object)))+L"."+ue::nameOf(object),L""});
    }
    sortByText(items);
    return items;
}
Items arguments(shell::Values values) {
    switch(values) {
    case shell::Maps: return maps();
    case shell::Tags: return tags();
    case shell::Classes: return actorClasses();
    default: return {};
    }
}

struct Parameter {
    String type;
    String name;
    bool optional;
};
bool readParameter(ue::Field* field,Parameter& parameter) {
    auto type=lower(ue::classNameOf(&field->object));
    auto suffix=type.rfind(L"property");
    if(suffix==String::npos) return false;
    auto flags=reinterpret_cast<ue::Property*>(field)->flags;
    if(!(flags&ue::propertyIsParameter)) return false;
    if(flags&ue::propertyIsResult) return false;
    type.resize(suffix);
    parameter.type=type==L"str" ? L"string" : type;
    parameter.name=ue::nameOf(field);
    parameter.optional=flags&ue::propertyIsOptional;
    return true;
}
String usageOf(const Parameter& parameter) {
    auto text=parameter.type==L"bool" ? parameter.name+L": true|false" : parameter.type+L" "+parameter.name;
    return parameter.optional ? L"["+text+L"]" : L"<"+text+L">";
}
shell::Values valuesOf(const Parameter& parameter) {
    auto name=lower(parameter.name);
    auto mentions=[&](const wchar_t* word) { return name.find(word)!=String::npos; };
    if(parameter.type==L"bool") return shell::None;
    if(mentions(L"class")) return shell::Classes;
    if(mentions(L"url") || mentions(L"map")) return shell::Maps;
    if(parameter.type==L"name") return shell::Tags;
    if(mentions(L"tag") || mentions(L"event")) return shell::Tags;
    return shell::None;
}
shell::Command describe(ue::Function* function) {
    auto& object=function->base.field.object;
    shell::Command command;
    command.name=ue::nameOf(&object);
    if(auto owner=ue::outerOf(&object)) command.owner=ue::nameOf(owner);
    for(auto field=function->base.children;field;field=field->next) {
        Parameter parameter;
        if(!readParameter(field,parameter)) continue;
        bool isFirst=command.usage.empty();
        if(isFirst) {
            command.values=valuesOf(parameter);
            if(parameter.type==L"bool") command.choices={L"true",L"false"};
        } else command.usage+=L' ';
        command.usage+=usageOf(parameter);
    }
    return command;
}
void addScriptCommands(ue::State* state,CommandMap& commands) {
    if(!state) return;
    for(auto bucket:state->functions)
        for(auto function=bucket;function;function=reinterpret_cast<ue::Function*>(function->base.field.hashNext)) {
            if(!ue::isNamed(function->base.field.object.objectClass,L"Function")) continue;
            if(!(function->flags&ue::functionIsExec)) continue;
            commands.emplace(lower(ue::nameOf(function)),describe(function));
        }
}
void addObjectCommands(ue::Object* object,CommandMap& commands) {
    if(!object) return;
    addScriptCommands(ue::stateOf(object),commands);
    addScriptCommands(&object->objectClass->state,commands);
}
void addPlayerCommands(ue::PlayerController* player,CommandMap& commands) {
    if(!player) return;
    if(player->level) addObjectCommands(player->level->game,commands);
    addObjectCommands(player->hud,commands);
    addObjectCommands(player->cheatManager,commands);
    addObjectCommands(&player->object,commands);
    addObjectCommands(player->playerInput,commands);
    auto pawn=player->pawn;
    if(!pawn) return;
    addObjectCommands(&pawn->object,commands);
    addObjectCommands(pawn->weapon,commands);
    addObjectCommands(pawn->selectedItem,commands);
}

String choiceUsage(const std::vector<String>& choices) {
    constexpr size_t longestUsage=60;
    String usage=L"<";
    for(auto& choice:choices) {
        if(usage.size()>longestUsage) { usage+=L"|..."; break; }
        if(usage.size()>1) usage+=L'|';
        usage+=choice;
    }
    return usage+L">";
}
std::vector<commands::Native> scanModule(HMODULE module) {
    const char* parserSymbol="?ParseCommand@@YAHPAPBGPBG@Z";
    auto core=GetModuleHandleW(L"Core.dll");
    auto bytes=reinterpret_cast<Byte*>(module);
    auto dosHeader=reinterpret_cast<IMAGE_DOS_HEADER*>(bytes);
    auto header=reinterpret_cast<IMAGE_NT_HEADERS*>(bytes+dosHeader->e_lfanew);
    auto code=IMAGE_FIRST_SECTION(header);
    commands::Image image{bytes,header->OptionalHeader.SizeOfImage,DWORD(bytes),0,0};
    if(module==core) image.parserAddress=ue::Export<Byte>(L"Core.dll",parserSymbol)-bytes;
    else {
        auto import=importSlot(module,parserSymbol,"Core.dll");
        if(!import) return {};
        image.parserImport=reinterpret_cast<Byte*>(import)-bytes;
    }
    return commands::scan(image,code->VirtualAddress,code->VirtualAddress+code->Misc.VirtualSize);
}
void addNativeCommands(const wchar_t* moduleName,std::vector<shell::Command>& list) {
    auto module=GetModuleHandleW(moduleName);
    if(!module) return;
    auto found=scanModule(module);
    String fileName=moduleName;
    String owner=fileName.substr(0,fileName.find(L'.'));
    for(size_t i=0;i<found.size();++i) {
        if(found[i].parent>=0) continue;
        shell::Command command;
        command.name=found[i].name;
        command.owner=owner;
        for(auto& child:found)
            if(child.parent==int(i)) command.choices.push_back(child.name);
        if(!command.choices.empty()) command.usage=choiceUsage(command.choices);
        bool loadsMap=command.name==L"open" || command.name==L"start";
        if(loadsMap) {
            command.values=shell::Maps;
            command.usage=L"<map>";
        }
        list.push_back(command);
    }
}
const std::vector<shell::Command>& nativeCommands() {
    static std::vector<shell::Command> list;
    static bool scanned;
    if(scanned) return list;
    scanned=true;
    for(auto module:{L"Core.dll",L"Engine.dll",L"WinDrv.dll",L"D3DDrv.dll",L"ALAudio.dll",L"game.exe"})
        addNativeCommands(module,list);
    return list;
}
void mergeNativeCommands(CommandMap& commands) {
    for(auto& native:nativeCommands()) {
        auto& known=commands.emplace(native.name,native).first->second;
        if(!known.usage.empty()) continue;
        known.usage=native.usage;
        known.choices=native.choices;
        known.values=native.values;
    }
}
void refresh(std::vector<shell::Command>& list) {
    constexpr DWORD interval=500;
    static DWORD lastRefresh;
    if(!list.empty() && GetTickCount()-lastRefresh<interval) return;
    lastRefresh=GetTickCount();
    if(!ue::viewport() || !ue::ready()) return;
    CommandMap commands;
    addPlayerCommands(ue::viewport()->player,commands);
    mergeNativeCommands(commands);
    list.clear();
    for(auto& entry:commands) list.push_back(entry.second);
}
}

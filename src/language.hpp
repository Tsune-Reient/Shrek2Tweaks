#pragma once
namespace language {
using Text=const wchar_t*;
using Dictionary=std::map<std::wstring,std::wstring,std::less<>>;
struct Pack {
    std::wstring name,folder,speech,alias=L"AllDialog";
    Dictionary strings[3],menu;
    explicit Pack(Text label):name(label) {
        if(name!=L"English") {
            folder=L"Languages\\"+name+L"\\";
            speech=folder+L"Voice\\AllDialog.uax";
        }
    }
};
std::vector<Pack> packs{Pack(L"English")};
struct Channel {
    Text key;
    int selected=0;
    Pack& pack() const { return packs[selected]; }
    bool russian() const { return !_wcsicmp(pack().name.c_str(),L"Russian"); }
    void load() {
        wchar_t value[MAX_PATH];
        GetPrivateProfileStringW(L"Language",key,L"",value,MAX_PATH,settings);
        selected=0;
        for(int i=1;i<int(packs.size());++i)
            if(!_wcsicmp(value,packs[i].name.c_str())) selected=i;
    }
    void select(int item) {
        if(WritePrivateProfileStringW(L"Language",key,packs[item].name.c_str(),settings))
            selected=item;
        else log("Unable to save language");
    }
};
Channel text{L"Text"},voice{L"Voice"};
bool installed;
constexpr Text fonts[]={L"Automatic",L"Original",L"Russian"};
int fontIndex;
bool native,ink,menuFace;
void loadFont() {
    wchar_t value[32];
    GetPrivateProfileStringW(L"Language",L"Font",L"",value,32,settings);
    for(int i=0;i<3;i++) if(!_wcsicmp(value,fonts[i])) fontIndex=i;
    native=text.selected || fontIndex==2;
    static HANDLE resource;
    ink=text.russian() && fontIndex==1;
    if(ink && !resource) {
        DWORD count=0;
        resource=AddFontMemResourceEx(inkBegin,DWORD(inkEnd-inkBegin),nullptr,&count);
        if(!resource) { log("Book Ink unavailable; using Tahoma Bold"); ink=false; }
    }
}
HFONT WINAPI createFont(int height,int width,int angle,int orientation,int,DWORD italic,
                        DWORD underline,DWORD strike,DWORD charset,DWORD out,DWORD clip,
                        DWORD quality,DWORD pitch,Text) {
    return CreateFontW(height,width,angle,orientation,ink && !menuFace?FW_NORMAL:FW_BOLD,italic,underline,
                       strike,charset,out,clip,ink?ANTIALIASED_QUALITY:quality,pitch,ink?L"Book Ink":L"Tahoma");
}

// Translate presentation only. INI values and engine identifiers stay in English.
Text caption(Text value) {
    if(!text.russian()) return value;
    static constexpr struct { Text en,ru; } labels[]={
        {L"ADVANCED",L"ДОПОЛНИТЕЛЬНО"},
        {L"SKIP INTRO MOVIES",L"ПРОПУСК ЗАСТАВОК"},
        {L"SKIP BOOK INTRO",L"ПРОПУСК АНИМАЦИИ КНИГИ"},
        {L"IMPROVED PUSS BOOTS",L"УЛУЧШЕННЫЙ КОТ"},
        {L"DIFFICULTY",L"СЛОЖНОСТЬ"},
        {L"ADVANCED VIDEO",L"ВИДЕО"},
        {L"ADVANCED GAME",L"ИГРА"},
        {L"ADVANCED SOUND",L"ЗВУК"},
        {L"TEXT LANGUAGE",L"ЯЗЫК ТЕКСТА"},
        {L"VOICE LANGUAGE",L"ЯЗЫК ОЗВУЧКИ"},
        {L"FONT",L"ШРИФТ"}, {L"Automatic",L"Авто"}, {L"Original",L"Оригинальный"},
        {L"English",L"Английский"}, {L"Russian",L"Русский"},
        {L"POTION MENU",L"МЕНЮ ЗЕЛИЙ"},
        {L"CONSOLE",L"КОНСОЛЬ"},
        {L"SMOOTHING",L"СГЛАЖИВАНИЕ МЫШИ"},
        {L"Normal",L"Обычное"}, {L"Strong",L"Сильное"},
        {L"GAMEPAD",L"ГЕЙМПАД"}, {L"3D SOUND",L"ОБЪЁМНЫЙ ЗВУК"},
        {L"GAMEPAD SENSITIVITY",L"ЧУВСТВ. ГЕЙМПАДА"},
        {L"JUMP",L"ПРЫЖОК"}, {L"ATTACK",L"АТАКА"}, {L"PAUSE",L"ПАУЗА"},
        {L"QUIT GAME",L"ВЫХОД ИЗ ИГРЫ"}, {L"Unbound",L"Не назначено"},
        {L"Choose the gameplay action for this button",L"Выберите игровое действие для этой кнопки"},
        {L"On",L"Вкл."}, {L"Off",L"Выкл."},
        {L"DISPLAY MODE",L"РЕЖИМ ЭКРАНА"},
        {L"REFRESH RATE",L"ЧАСТОТА ОБНОВЛЕНИЯ"},
        {L"Borderless Fullscreen",L"На весь экран без рамки"},
        {L"Fullscreen",L"На весь экран"}, {L"Windowed",L"В окне"},
        {L"HUD POSITION",L"ИНТЕРФЕЙС"},
        {L"Screen Edges",L"По краям экрана"}, {L"Centered",L"По центру"},
        {L"RENDER SCALE",L"МАСШТАБ РЕНДЕРА"}, {L"Needs d3d8to9",L"Нужен d3d8to9"},
        {L"SHARPNESS",L"РЕЗКОСТЬ"},
        {L"QUALITY PRESET",L"КАЧЕСТВО ГРАФИКИ"},
        {L"Low",L"Низкое"}, {L"Medium",L"Среднее"}, {L"High",L"Высокое"},
        {L"Custom",L"Своё"}, {L"ANISOTROPIC FILTER",L"АНИЗОТРОПНЫЙ ФИЛЬТР"},
        {L"V-SYNC",L"ВЕРТ. СИНХРОНИЗАЦИЯ"},
        {L"TRIPLE BUFFERING",L"ТРОЙНАЯ БУФЕРИЗАЦИЯ"}
    };
    for(auto& label:labels) if(!wcscmp(value,label.en)) return label.ru;
    return value;
}

Text optionHint(Text title) {
    static constexpr struct { Text title,en,ru; } hints[]={
        {L"DISPLAY MODE",L"Choose how the game fills the screen",L"Выберите режим отображения игры"},
        {L"REFRESH RATE",L"Choose the refresh rate for fullscreen mode",L"Выберите частоту обновления в полноэкранном режиме"},
        {L"HUD POSITION",L"Place the HUD at the screen edges or closer to the center",L"Расположите интерфейс по краям экрана или ближе к центру"},
        {L"RENDER SCALE",L"Change the rendering resolution without changing the display size",L"Измените разрешение рендеринга без изменения размера экрана"},
        {L"SHARPNESS",L"Sharpen fine detail when Render Scale is above x1",L"Повысить резкость деталей при масштабе рендера выше x1"},
        {L"QUALITY PRESET",L"Apply a set of graphics settings",L"Выберите набор настроек графики"},
        {L"ANISOTROPIC FILTER",L"Sharpen textures viewed at an angle",L"Повысьте чёткость текстур при взгляде под углом"},
        {L"V-SYNC",L"Synchronize frames with the display to reduce tearing",L"Синхронизируйте кадры с экраном для устранения разрывов"},
        {L"TRIPLE BUFFERING",L"Use an extra frame buffer for smoother playback with V-Sync",L"Используйте дополнительный буфер кадров при вертикальной синхронизации"},
        {L"TEXT LANGUAGE",L"Choose the language of menus and subtitles",L"Выберите язык меню и субтитров"},
        {L"VOICE LANGUAGE",L"Choose the language of spoken dialogue",L"Выберите язык озвучки диалогов"},
        {L"FONT",L"Choose the lettering for game text",L"Выберите шрифт игрового текста"},
        {L"SMOOTHING",L"Adjust mouse movement smoothing",L"Настройте сглаживание движений мыши"},
        {L"GAMEPAD SENSITIVITY",L"Change how fast the right stick turns the camera",L"Измените скорость поворота камеры правым стиком"},
        {L"GAMEPAD",L"Change gameplay button bindings",L"Измените назначение кнопок геймпада"},
        {L"SKIP INTRO MOVIES",L"Skip the opening movies when the game starts",L"Пропускайте видеоролики при запуске игры"},
        {L"SKIP BOOK INTRO",L"Skip the camera flight to the menu book",L"Пропускайте полёт камеры к книге меню"},
        {L"IMPROVED PUSS BOOTS",L"Puss fights without stopping between moves and at double speed",L"Кот сражается без остановок и вдвое быстрее"},
        {L"EAX",L"Enable environmental audio effects",L"Включите звуковые эффекты окружения"},
        {L"3D SOUND",L"Enable positional sound effects",L"Включите объёмные звуковые эффекты"}
    };
    for(auto& hint:hints) if(!wcscmp(hint.title,title)) return text.russian()?hint.ru:hint.en;
    return nullptr;
}

bool exists(Text file) {
    DWORD attr=GetFileAttributesW(file);
    return attr!=INVALID_FILE_ATTRIBUTES && !(attr&FILE_ATTRIBUTE_DIRECTORY);
}
bool load() {
    wchar_t file[MAX_PATH];
    if(swprintf(file,MAX_PATH,L"%lsLanguages\\*",root)<0) return false;
    WIN32_FIND_DATAW entry;
    auto scan=FindFirstFileW(file,&entry);
    if(scan==INVALID_HANDLE_VALUE) return false;
    do {
        if(!(entry.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || entry.cFileName[0]=='.' ||
           !_wcsicmp(entry.cFileName,L"English")) continue;
        Pack pack(entry.cFileName);
        bool complete=true;
        for(Text name:{L"pack-v1",L"Text\\HpMenu.int",L"Text\\HpDialog.int",L"Text\\BumpDialog.int",
                       L"Text\\SAPFont.int",L"Voice\\AllDialog.uax"})
            if(swprintf(file,MAX_PATH,L"%ls%ls%ls",root,pack.folder.c_str(),name)<0 || !exists(file)) {
                complete=false; break;
            }
        if(complete) {
            pack.alias=L"S2Dub"+std::to_wstring(packs.size());
            packs.push_back(std::move(pack));
        }
    } while(FindNextFileW(scan,&entry));
    FindClose(scan);
    if(packs.size()==1) return false;
    installed=true;
    text.load(); voice.load();
    for(auto channel:{text,voice}) {
        char msg[512];
        snprintf(msg,sizeof msg,"%ls: %ls",channel.key,channel.pack().name.c_str());
        log(msg);
    }
    return true;
}

Text replacement(Text path,wchar_t (&file)[MAX_PATH]) {
    Text leaf=path;
    for(Text p=path;*p;++p) if(*p=='/' || *p=='\\') leaf=p+1;
    Text ext=wcsrchr(leaf,L'.');
    if(!ext) return nullptr;
    Text folder;
    bool audio=!_wcsicmp(ext,L".int");
    auto& channel=audio?voice:text;
    if(!channel.selected) return nullptr;
    if(audio) folder=L"Voice";
    else if(!_wcsicmp(leaf,L"Logo.bmp") || !_wcsicmp(leaf,L"SafeLogo.bmp")) folder=L"Help";
    // Keep UE's original texture linkers English, including lazy mip reads.
    else if(!_wcsicmp(leaf,L"Credits.txt")) folder=L"Text";
    else return nullptr;
    if(swprintf(file,MAX_PATH,L"%ls%ls%ls\\%ls",root,channel.pack().folder.c_str(),folder,leaf)<0 || !exists(file)) return nullptr;
    return file;
}
using LoadBitmapFile=int (__thiscall *)(void*,Text);
LoadBitmapFile loadBitmap;
int __fastcall bitmap(void* self,void*,Text path) {
    wchar_t file[MAX_PATH];
    if(replacement(path,file) && loadBitmap(self,file)) return 1;
    return loadBitmap(self,path);
}
HANDLE WINAPI openFile(Text path,DWORD access,DWORD share,SECURITY_ATTRIBUTES* sa,DWORD creation,
                       DWORD flags,HANDLE model) {
    if(access==GENERIC_READ && creation==OPEN_EXISTING) {
        wchar_t file[MAX_PATH];
        if(replacement(path,file)) {
            HANDLE h=CreateFileW(file,access,share,sa,creation,flags,model);
            if(h!=INVALID_HANDLE_VALUE) return h;
            log("Cannot open localized asset, using original");
        }
    }
    return CreateFileW(path,access,share,sa,creation,flags,model);
}

// Keep each face rooted separately. UE keys cached strips by UFont pointer.
void* face(Byte* canvas,int height,bool menu=false) {
    static void* cache[3][49]{};
    auto& font=cache[ink?(menu?2:1):0][std::clamp(height,1,48)];
    if(!font) {
        auto vp=*reinterpret_cast<Byte**>(canvas+0x9c);
        using Create=void* (__thiscall *)(void*,Text,int);
        using Root=void (__thiscall *)(void*);
        auto addRoot=reinterpret_cast<Root>(DWORD(GetProcAddress(GetModuleHandleW(L"Core.dll"),
                                                                 "?AddToRoot@UObject@@QAEXXZ")));
        if(!vp || !addRoot) return nullptr;
        auto create=(*reinterpret_cast<Create**>(vp))[0xc8/4];
        menuFace=menu;
        font=create(vp,ink?L"Book Ink":L"Tahoma",height);
        menuFace=false;
        if(font) addRoot(font);
    }
    return font;
}

Text lookup(Pack&,Text,int,Text);
#include "saves.hpp"

// Keep English source strings on persistent widgets. Translating backwards
// loses information: BACK and BACKWARD both become НАЗАД.
Text translated(Text value) {
    if(!installed || !value) return value;
    value=saveTitle(value);
    if(!text.selected) return value;
    if(!wcscmp(value,L"POTION MENU") || !wcscmp(value,L"CONSOLE")) return caption(value);
    auto& menu=text.pack().menu;
    auto it=menu.find(value);
    if(it!=menu.end()) return it->second.c_str();
    // The book appends the slot number and question mark after Localize().
    // Translate only that exact dynamic confirmation; never touch save data.
    constexpr wchar_t erasePrefix[]=L"TO DELETE SAVED GAME";
    constexpr size_t prefixSize=std::size(erasePrefix)-1;
    if(!_wcsnicmp(value,erasePrefix,prefixSize) && value[prefixSize]==L' ') {
        Text suffix=value+prefixSize;
        Text digits=suffix+wcsspn(suffix,L" ");
        Text end=digits+wcsspn(digits,L"0123456789");
        if(end!=digits && *end==L'?' && !end[1]) {
            if(auto label=lookup(text.pack(),L"HpMenu",0,L"menuitems_87"))
                return menu.emplace(value,std::wstring(label)+suffix).first->second.c_str();
        }
    }
    // Remapping joins two localized names before the control is drawn.
    Text sep=wcsstr(value,L" or ");
    if(!sep || sep-value>32 || wcslen(sep+4)>32) return value;
    auto first=menu.find(std::wstring(value,sep));
    auto last=menu.find(sep+4);
    if(first==menu.end() && last==menu.end()) return value;
    std::wstring pair=first==menu.end()?std::wstring(value,sep):first->second;
    pair+=text.russian()?L" или ":L" or ";
    pair+=last==menu.end()?sep+4:last->second;
    return menu.emplace(value,std::move(pair)).first->second.c_str();
}
Text lookup(Pack& pack,Text package,int group,Text key) {
    auto& entries=pack.strings[group];
    if(entries.empty()) {
        wchar_t file[MAX_PATH];
        if(swprintf(file,MAX_PATH,L"%ls%ls%ls%ls.int",root,pack.folder.c_str(),
                    pack.folder.empty()?L"":L"Text\\",package)<0) return nullptr;
        HANDLE in=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
        if(in==INVALID_HANDLE_VALUE) return nullptr;
        DWORD bytes=GetFileSize(in,nullptr),got=0;
        bool valid=bytes>=2 && !(bytes%2) && bytes<=4*1024*1024;
        std::wstring data(valid?bytes/2:0,0);
        bool read=valid && ReadFile(in,data.data(),bytes,&got,nullptr) && got==bytes;
        CloseHandle(in);
        if(!read || data[0]!=0xfeff) return nullptr;
        for(auto p=data.data()+1;*p;) {
            auto end=p+wcscspn(p,L"\r\n");
            auto next=end+wcsspn(end,L"\r\n");
            *end=0;
            if(auto eq=wcschr(p,L'=')) {
                *eq++=0;
                CharLowerBuffW(p,wcslen(p));
                if(*eq) entries.emplace(p,eq);
            }
            p=next;
        }
    }
    auto found=entries.find(key);
    return found==entries.end()?nullptr:found->second.c_str();
}
Text localized(Text package,Text id,Text english) {
    if(!installed || !english || !*english) return english;
    bool label=!_wcsicmp(package,L"HpMenu");
    if(!label && (!text.selected || (_wcsicmp(package,L"HpDialog") && _wcsicmp(package,L"BumpDialog"))))
        return english;
    bool prompt=label && (!_wcsnicmp(id,L"Controls_",9) || !_wcsnicmp(id,L"SkipCS_",7));
    std::wstring key=id;
    CharLowerBuffW(key.data(),key.size());
    if(!label || prompt) {
        if(text.selected)
            if(auto line=lookup(text.pack(),package,label?0:!_wcsicmp(package,L"HpDialog")?1:2,key.c_str())) return line;
        return english;
    }
    for(size_t i=1;i<packs.size();++i) {
        auto& menu=packs[i].menu;
        if(menu.find(english)!=menu.end()) continue;
        if(auto line=lookup(packs[i],package,0,key.c_str())) {
            std::wstring en=english,local=line;
            menu.emplace(en,local);
            CharUpperBuffW(en.data(),en.size());
            CharUpperBuffW(local.data(),local.size());
            menu.emplace(en,local);
        }
    }
    return english;
}

// Only FBinkMovie passes a filename. USound also calls BinkOpen with memory buffers.
using BinkOpen=void* (WINAPI *)(const char*,DWORD);
BinkOpen original;
void* WINAPI movie(const char* path,DWORD flags) {
    const char* leaf=path;
    for(auto p=path;*p;++p) if(*p=='/' || *p=='\\') leaf=p+1;
    if(voice.selected && !_strnicmp(leaf,"FGMcommercial",13)) {
        char file[MAX_PATH];
        int n=snprintf(file,sizeof file,"%lsVoice\\%s",voice.pack().folder.c_str(),leaf);
        if(n>0 && n<int(sizeof file))
            if(auto h=original(file,flags)) return h;
    }
    return original(path,flags);
}
}

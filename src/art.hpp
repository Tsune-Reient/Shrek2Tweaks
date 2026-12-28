#pragma once
namespace art {
using language::Text;
using PathName=Text (__thiscall *)(void*,void*,wchar_t*);
using Root=void (__thiscall *)(void*);
using Interface=void* (__thiscall *)(void*);
PathName pathName;
Root addRoot;
Interface original;

// Only these Russian exports have different mip data. Avoid loading duplicate
// copies of entire levels just to change their signs. HUD cards use drawCard.
bool russianArt(Text path) {
    for(Text prefix:{L"SH_Menu.Wanted_Posters.poster",L"Shrek2_Univ_Tex.PickUps.poster"})
        if(!_wcsnicmp(path,prefix,wcslen(prefix))) return true;
    static constexpr Text changed[]={
        L"10_Castle_Siege_Tex.PaddyWagon_Tpage_tx",L"10_Castle_Siege_Tex.Yelcab_LoPoly_TPage_tx",
        L"1_Shreks_Swamp_Tex.sign_stayout",L"3_The_Hunt_Tex.signs",L"3_The_Hunt_Tex.cauldron",
        L"4_FGM_PIB_Tex.sign_5",L"4_FGM_PIB_Tex.sign_4",L"4_FGM_PIB_Tex.FGM_Banner",
        L"6_Hamlet_Tex.sign_welcome2",L"EnvAnimsTx.FGM_Menu",L"EnvAnimsTx.tour_sign",
        L"EnvAnimsTx.Hero_Arm",L"EnvAnimsTx.flash",L"EnvAnimsTx.Yelcab_LoPoly_TPage_tx",
        L"EnvAnimsTx.PaddyWagon_Tpage_tx",L"FGM_Potion_Menu.new_drivethru.FGM_Drvthru_Main3",
        L"Shrek2_Univ_Tex.PickUps.herobar_tx",L"Shrek2_Univ_Tex.PickUps.herocrate_tx",
        L"storybookanimTX.In-Laws_1a",L"storybookanimTX.In-Laws_1b",L"storybookanimTX.Title_Page",
        L"storybookanimTX.bopeep",L"storybookanimTX.rumple",L"storybookanimTX.tom",
        L"storybookanimTX.marge",L"storybookanimTX.wolf",L"storybookanimTX.Chicken",
        L"storybookanimTX.emperor",L"storybookanimTX.georgie",L"storybookanimTX.goldi",
        L"storybookanimTX.hare",L"storybookanimTX.humpty",L"storybookanimTX.knave"
    };
    for(auto name:changed) if(!_wcsicmp(path,name)) return true;
    return false;
}

void* localized(void* texture) {
    auto& text=language::text;
    auto path=pathName(texture,nullptr,nullptr);
    if(text.russian() && !russianArt(path)) return nullptr;
    auto dot=wcschr(path,L'.');
    if(!dot || !_wcsnicmp(path,L"SH_Hud.",7) || !_wcsnicmp(path,L"SH_Fonts.",9)) return nullptr;
    wchar_t alias[MAX_PATH],file[MAX_PATH];
    if(swprintf(alias,MAX_PATH,L"S2Art%d_%ls",text.selected,path)<0 ||
       swprintf(file,MAX_PATH,L"%lsText\\%.*ls.utx",text.pack().folder.c_str(),int(dot-path),path)<0)
        return nullptr;
    static std::map<std::wstring,void*,std::less<>> rooted;
    auto it=rooted.find(alias);
    if(it!=rooted.end()) return it->second;
    if(!language::exists(file)) return nullptr;
    auto local=loadObject(textureClass(),nullptr,alias,file,0,nullptr);
    if(local) {
        addRoot(local);
        rooted.emplace(alias,local);
    } else log("Cannot load localized texture, using original");
    return local;
}

// D3DDrv asks for this interface before looking up the GPU resource by ID.
// FStaticTexture allocates a fresh ID (counter << 8 | 0xe0) even if UE reuses
// a collected UTexture's address. Cache misses as well as rooted substitutes.
void* __fastcall __attribute__((force_align_arg_pointer)) render(void* texture,void*) {
    auto source=original(texture);
    int selected=language::text.selected;
    if(!selected || !source) return source;
    unsigned long long id;
    std::memcpy(&id,static_cast<Byte*>(source)+4,sizeof id);
    struct Binding { unsigned long long id; int language; void* texture; };
    static Binding bindings[4096]{};
    auto& binding=bindings[(id>>8)%std::size(bindings)];
    if(binding.id!=id || binding.language!=selected)
        binding={id,selected,localized(texture)};
    return binding.texture?original(binding.texture):source;
}

bool install(Byte* engine,HMODULE core) {
    pathName=reinterpret_cast<PathName>(DWORD(GetProcAddress(core,"?GetPathName@UObject@@QBEPBGPAV1@PAG@Z")));
    addRoot=reinterpret_cast<Root>(DWORD(GetProcAddress(core,"?AddToRoot@UObject@@QAEXXZ")));
    auto slot=reinterpret_cast<DWORD*>(engine+0x364af4);
    if(!textureClass || !pathName || !addRoot || *slot!=DWORD(engine+0xa9f2)) return false;
    original=reinterpret_cast<Interface>(*slot);
    DWORD hook=DWORD(render);
    return writeBytes(slot,&hook,sizeof hook);
}
}

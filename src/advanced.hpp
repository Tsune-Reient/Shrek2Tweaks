#pragma once
namespace advancedConfig {
using Text=const wchar_t*;
constexpr Text client=L"WinDrv.WindowsClient",d3d=L"D3DDrv.D3DRenderDevice",
    sound=L"ALAudio.ALAudioSubsystem",input=L"Engine.PlayerInput";
enum Page { Video, Controls, Audio, Gamepad, Technical, InputDefault };
struct Field {
    Page page;
    Text label,key,section;
    Text values[6];
    int levels[3];
    int index=0;
    int count() const { int n=0; while(n<6 && values[n]) ++n; return n; }
};
#define SWITCH(page,title,section,key,l,m,h) {page,L##title,L##key,section,{L"False",L"True"},{l,m,h}}
// Low, Mid and High columns from Master_64's 2024 profiles. The stock
// Texture Detail and Object Detail controls remain independent overrides.
Field fields[]={
    {Video,L"QUALITY PRESET",L"Preset",nullptr,{L"Low",L"Medium",L"High"},{0,1,2}},
    {Video,L"ANISOTROPIC FILTER",L"LevelOfAnisotropy",d3d,{L"1",L"2",L"4",L"8",L"16"},{0,2,4}},
    SWITCH(Video,"V-SYNC",d3d,"UseVSync",0,0,1),
    SWITCH(Video,"TRIPLE BUFFERING",d3d,"UseTripleBuffering",0,0,1),
    SWITCH(Technical,"",d3d,"UseTrilinear",0,1,1),
    SWITCH(Technical,"",d3d,"UsePrecaching",0,0,1),
    {Technical,nullptr,L"DefaultTexMipBias",d3d,{L"0.25",L"0",L"-1"},{0,1,2}},
    {Technical,nullptr,L"DetailTexMipBias",d3d,{L"0.5",L"0",L"-1"},{0,0,2}},
    SWITCH(Technical,"",d3d,"DetailTextures",0,1,1),
    SWITCH(Technical,"",d3d,"UseCompressedLightmaps",1,0,0),
    SWITCH(Technical,"",client,"Decals",0,1,1),
    SWITCH(Technical,"",client,"Projectors",0,1,1),
    SWITCH(Technical,"",client,"DecoLayers",0,1,1),
    SWITCH(Technical,"",client,"Coronas",0,1,1),
    SWITCH(Technical,"",client,"NoLighting",1,0,0),
    SWITCH(Technical,"",client,"NoDynamicLights",1,0,0),
    SWITCH(Technical,"",client,"NoShadows",1,0,0),
    SWITCH(Technical,"",client,"SimpleShadows",0,1,0),
    SWITCH(Technical,"",d3d,"ReduceMouseLag",0,0,0),
    SWITCH(Technical,"",d3d,"UseCubemaps",1,1,1),
    SWITCH(Technical,"",d3d,"HighDetailActors",0,0,1),
    SWITCH(Technical,"",d3d,"SuperHighDetailActors",0,0,1),
    {Controls,L"SMOOTHING",L"MouseSmoothingMode",input,{L"0",L"1",L"2"},{1,1,1}},
    {InputDefault,L"MOUSE SAMPLE",L"MouseSamplingTime",input,{L"0.008333",L"0.004",L"0.002",L"0.001"},{0,0,0}},
    {InputDefault,L"SMOOTH STRENGTH",L"MouseSmoothingStrength",input,{L"0.1",L"0.3",L"0.5",L"1"},{1,1,1}},
    SWITCH(InputDefault,"MOUSE LOOK",L"Engine.PlayerController","bAlwaysMouseLook",1,1,1),
    SWITCH(Audio,"EAX",sound,"UseEAX",1,1,1),
    SWITCH(Audio,"3D SOUND",sound,"Use3DSound",1,1,1),
    SWITCH(Technical,"",sound,"UsePrecache",0,0,1),
    SWITCH(Technical,"",sound,"ReverseStereo",0,0,0),
    {Technical,nullptr,L"Channels",sound,{L"8",L"16",L"32",L"64"},{2,2,2}},
    {Technical,nullptr,L"DopplerFactor",sound,{L"0",L"0.5",L"1",L"2"},{2,2,2}}
};
#undef SWITCH
constexpr int count=sizeof fields/sizeof *fields;
constexpr Text queue=L"Pending";
constexpr int custom=3;
// UE serializes floats to six places, even for integral values.
bool equal(Text a,Text b) {
    if(!_wcsicmp(a,b)) return true;
    wchar_t *endA,*endB;
    double x=wcstod(a,&endA),y=wcstod(b,&endB);
    return endA!=a && endB!=b && !*endA && !*endB && x==y;
}
int lookup(const Field& f,Text value) {
    for(int i=0;i<f.count();i++) if(equal(value,f.values[i])) return i;
    return f.count(); // display-only Custom, never a selectable row
}
bool quality(const Field& f) { return f.page==Video || f.page==Technical; }
bool commonMatches=true;
bool generated,ready;
void identify() {
    fields[0].index=custom;
    if(!commonMatches) return;
    for(int level=0;level<3;level++) {
        bool match=true;
        for(int i=1;i<count;i++)
            if(quality(fields[i]) && fields[i].index!=fields[i].levels[level]) match=false;
        if(match) { fields[0].index=level; break; }
    }
}
void select(int id,int item) {
    Field& f=fields[id];
    if(item<0 || item>=f.count()) return;
    if(!WritePrivateProfileStringW(queue,f.key,f.values[item],settings)) {
        log("Cannot save Advanced selection");
        return;
    }
    if(!id) {
        commonMatches=true;
        for(auto& setting:fields) if(quality(setting)) {
            setting.index=setting.levels[item];
            if(&setting!=fields) WritePrivateProfileStringW(queue,setting.key,nullptr,settings);
        }
    } else f.index=item;
    identify();
}
// UE can rewrite its INIs when quitting. Consume only explicit changes on
// the following launch, before UE opens its config cache. Never replay a
// previously applied preset over subsequent hand edits.
void profile(Text game,Text user) {
    bool first=!GetPrivateProfileIntW(L"Advanced",L"Initialized",0,settings);
    wchar_t value[256];
    GetPrivateProfileStringW(queue,L"Preset",L"",value,256,settings);
    int level=lookup(fields[0],value);
    bool defaults=first && level==custom && !generated;
    if(defaults || (generated && level==custom)) level=2;
    wchar_t gameTemplate[MAX_PATH]{}, userTemplate[MAX_PATH]{};
    if(first) {
        swprintf(gameTemplate,MAX_PATH,L"%lsDefault.ini",root);
        swprintf(userTemplate,MAX_PATH,L"%lsDefUser.ini",root);
    }
    bool ok=true;
    auto read=[&](Text file,Text section,Text key) {
        GetPrivateProfileStringW(section,key,L"",value,256,file);
    };
    bool protect=defaults;
    auto put=[&](Text file,Text section,Text key,Text val) {
        read(file,section,key);
        // Initial defaults only replace stock or missing entries. A value
        // edited before installing the ASI is also a user preference.
        if(protect && value[0]) {
            wchar_t stock[256];
            GetPrivateProfileStringW(section,key,L"",stock,256,file==game?gameTemplate:userTemplate);
            if(!equal(value,stock)) return;
        }
        if(!equal(value,val) && !WritePrivateProfileStringW(section,key,val,file)) ok=false;
    };
    // The remapper saves only changed keys. Persist the stock Attack pair
    // before UE caches it, or Enter can become a third binding after Reset.
    read(user,L"Engine.Input",L"Enter");
    if(equal(value,L"Use | Fire")) {
        read(user,L"Engine.Input",L"E");
        if(!*value || equal(value,L"Fire")) {
            protect=false;
            put(user,L"Engine.Input",L"E",L"Fire");
            if(ok) put(user,L"Engine.Input",L"Enter",L"Use");
        }
    }
    for(int i=1;i<count;i++) {
        Field& f=fields[i];
        GetPrivateProfileStringW(queue,f.key,L"",value,256,settings);
        int requested=lookup(f,value);
        protect=first && requested==f.count() && (defaults || !quality(f));
        if(requested==f.count()) {
            if(quality(f) && level!=custom) requested=f.levels[level];
            else if(first) requested=f.levels[2];
        }
        Text file=f.page==Controls || f.page==InputDefault ? user : game;
        if(requested<f.count()) put(file,f.section,f.key,f.values[requested]);
        read(file,f.section,f.key);
        f.index=lookup(f,value);
    }
    protect=defaults;
    commonMatches=true;
    auto common=[&](Text section,Text key,Text expected) {
        if(level!=custom) put(game,section,key,expected);
        read(game,section,key);
        if(!equal(value,expected)) commonMatches=false;
    };
    for(Text suffix:{L"Interface",L"Terrain",L"WeaponSkin",L"PlayerSkin",L"World",L"RenderMap",L"Lightmap"}) {
        wchar_t key[64]; swprintf(key,64,L"TextureDetail%ls",suffix);
        common(client,key,L"UltraHigh");
    }
    common(client,L"MinDesiredFrameRate",L"30");
    common(client,L"MinReinstateDetailFrameRate",L"30");
    common(L"Engine.GameEngine",L"CacheSizeMegs",L"128");
    common(sound,L"LowQualitySound",L"False");
    common(sound,L"UseDefaultDriver",L"True");
    common(sound,L"TimeBetweenHWUpdates",L"15");
    common(sound,L"Rolloff",L"0.5");
    common(sound,L"DisablePitch",L"False");
    common(d3d,L"UseHardwareTL",L"True");
    common(d3d,L"UseHardwareVS",L"True");
    common(d3d,L"Use16bitTextures",L"False");
    if(first) {
        protect=true;
        put(game,L"Engine.Console",L"ConsoleKey",L"9");
        put(user,input,L"MouseAccelThreshold",L"100");
    }
    identify();
    ready=true;
    if(ok) {
        if(first) ok=WritePrivateProfileStringW(L"Advanced",L"Initialized",L"1",settings)!=0;
        if(ok && GetPrivateProfileSectionW(queue,value,256,settings))
            ok=WritePrivateProfileStringW(queue,nullptr,nullptr,settings)!=0;
    }
    if(!ok) log("Advanced: profile write failed");
    else log(fields[0].index==custom ? "Advanced: Custom" : "Advanced: preset matched");
}
void load() {
    wchar_t docs[MAX_PATH],game[MAX_PATH]{},user[MAX_PATH];
    if(FAILED(SHGetFolderPathW(nullptr,CSIDL_PERSONAL,nullptr,0,docs)) ||
       swprintf(game,MAX_PATH,L"%ls\\Shrek 2\\game.ini",docs)<0 ||
       swprintf(user,MAX_PATH,L"%ls\\Shrek 2\\User.ini",docs)<0 ||
       GetFileAttributesW(game)==INVALID_FILE_ATTRIBUTES || GetFileAttributesW(user)==INVALID_FILE_ATTRIBUTES) {
        generated=game[0] && GetFileAttributesW(game)==INVALID_FILE_ATTRIBUTES;
        log("Advanced: waiting for the game to create its Documents profile");
        return;
    }
    profile(game,user);
    generated=false;
}
}

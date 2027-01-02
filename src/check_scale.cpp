// Real D3D9 device, no game or third-party wrapper required.
#include "plugin.cpp"
#include <cassert>
#define CHECK(expr) do { HRESULT hr_=(expr); if(FAILED(hr_)) { \
    printf("%s failed: %08lx\n",#expr,hr_); return 1; } } while(0)

static const wchar_t* page;
static wchar_t label[64];
static void* __thiscall ownerClass(void* o) { return o; }
static const wchar_t* __thiscall pageName(void*) { return page; }
static void* __thiscall buttonStyle(void* c,const FStringView&) { return c; }
static void __thiscall box(void*,void*,int,float,float,float,float) {}
static int advancedState,hudState,hudNameState;
static bool hudHint;
static void __thiscall caption(void*,void*,int state,float,float y,float,float,int,const wchar_t* s) {
    if(!wcscmp(s,L"ADVANCED")) advancedState=state;
    if(!wcscmp(s,L"Screen Edges")) hudState=state;
    if(!wcscmp(s,L"HUD POSITION")) hudNameState=state;
    if(y>990 && wcsstr(s,L"HUD")) hudHint=true;
    if(!wcsncmp(s,L"x",1) || !wcscmp(s,L"ADVANCED")) wcscpy(label,s);
}

static ue::Class heroClass,puppetClass,shrekClass,shrekHumanClass,donkeyClass,ratClass,elfClass,bossClass,groundClass;
static void* __cdecl findPuppet(void*,void*,const wchar_t* path,int) {
    if(!wcscmp(path,L"SHGame.ShHeroPawn")) return &heroClass;
    if(!wcscmp(path,L"SHGame.ShEnemyCreature")) return &ratClass;
    if(!wcscmp(path,L"SHGame.ShEnemy")) return &elfClass;
    if(!wcscmp(path,L"SHGame.EnemyBoss")) return &bossClass;
    return nullptr;
}
static const wchar_t* __thiscall puppetName(void* object) {
    return static_cast<ue::Object*>(object)->name ? L"stateStartAirAttack" : L"StateIdle";
}
static void checkDifficulty() {
    using namespace difficulty;
    for(int m=Vanilla;m<Count;++m)
        assert(noCheckpoints(m)==(m==ShrekMustDie || m==HappilyEverAfter));
    wchar_t map[]=L"8_Prison_PIB.unr", bad[]=L"../Save1.usa";
    assert(checkedMapName({map,int(std::size(map)),int(std::size(map))})==L"8_Prison_PIB");
    assert(checkedMapName({bad,int(std::size(bad)),int(std::size(bad))}).empty());
    int hits[]={20,12,6,4,2};
    for(int m=Vanilla;m<=ShrekMustDie;++m) {
        int damage=playerAmount(m,5,100);
        assert((100+damage-1)/damage==hits[m]);
        int previous=0;
        for(int d=1;d<100;++d) {
            int scaled=playerAmount(m,d,100);
            assert(scaled>=d && scaled<100 && scaled>=previous);
            if(m>Vanilla) assert(scaled>=playerAmount(m-1,d,100));
            assert(playerAmount(m,d,1)==scaled); // Current HP must not alter difficulty.
            previous=scaled;
        }
        assert(playerAmount(m,100,100)==100);
    }
    assert(playerAmount(Normal,20,100)==31);
    assert(playerAmount(Hard,20,100)==37);
    assert(playerAmount(HappilyEverAfter,1,100)==100);
    assert(playerAmount(HappilyEverAfter,5,3.5f)==5);
    assert(playerAmount(Hard,-1,100)==-1 && playerAmount(Hard,0,100)==0);
    assert(playerAmount(Hard,INT_MAX,100)==INT_MAX);
    assert(enemyAmount(ShrekMustDie,1,4,false)==.5f);
    assert(enemyAmount(ShrekMustDie,4,4,true)==4);
    assert(enemyAmount(HappilyEverAfter,1,4,false)==4);
    assert(enemyAmount(HappilyEverAfter,0,4,false)==0);
    assert(enemyAmount(Normal,1,4,false)==1);
    assert(parse(L"hard")==Hard && parse(L"unknown")==Vanilla);
}
static void checkAirAttackChain() {
    auto oldFind=findObject;
    auto oldName=materialName;
    findObject=reinterpret_cast<FindObject>(reinterpret_cast<void*>(findPuppet));
    materialName=puppetName;
    bossClass.state.base.field.super=&elfClass.state.base.field;
    for(auto cls:{&puppetClass,&shrekClass,&shrekHumanClass,&donkeyClass}) cls->state.base.field.super=&heroClass.state.base.field;
    ue::State state{};
    ue::StateFrame frame{};
    frame.state=&state;
    ue::Object hero{},rat{},elf{},boss{},ground{};
    hero.stateFrame=&frame;
    hero.objectClass=&puppetClass;
    auto oldViewport=display::viewportPtr;
    ue::Viewport viewport{};
    ue::PlayerController controller{};
    viewport.player=&controller;
    display::viewportPtr=reinterpret_cast<Byte*>(&viewport);
    controller.pawn=reinterpret_cast<ue::Pawn*>(&hero);
    for(auto cls:{&puppetClass,&shrekClass,&shrekHumanClass,&donkeyClass}) {
        hero.objectClass=cls;
        assert(airAttack::isPlayerHero(&hero));
    }
    ue::Object npc{};
    npc.objectClass=&shrekClass;
    assert(!airAttack::isPlayerHero(&npc));
    hero.objectClass=&groundClass;
    assert(!airAttack::isPlayerHero(&hero));
    hero.objectClass=&puppetClass;
    rat.objectClass=&ratClass;
    elf.objectClass=&elfClass;
    boss.objectClass=&bossClass;
    ground.objectClass=&groundClass;
    auto& isAttacking=state.base.field.object.name;

    assert(!airAttack::landOn(&hero,&elf) && !airAttack::chainingHero);
    isAttacking=1;
    assert(!airAttack::landOn(&hero,&boss) && !airAttack::chainingHero);
    assert(!airAttack::landOn(&hero,&elf) && airAttack::chainingHero==&hero);
    assert(airAttack::landOn(&hero,&elf));
    isAttacking=0;
    assert(airAttack::landOn(&hero,&elf) && airAttack::landOn(&hero,&rat));
    assert(!airAttack::landOn(&hero,&ground) && !airAttack::landOn(&hero,&elf));
    airAttack::pendingLandingRestore=&hero;
    assert(airAttack::endOnGround(&hero,&ground));
    assert(airAttack::endOnGround(&hero,nullptr));
    assert(!airAttack::endOnGround(&hero,&rat));
    assert(!airAttack::endOnGround(&hero,&elf));
    assert(!airAttack::endOnGround(&npc,&ground));
    isAttacking=1;
    assert(!airAttack::endOnGround(&hero,&ground));
    isAttacking=0;
    airAttack::pendingLandingRestore=nullptr;
    assert(!airAttack::endOnGround(&hero,&ground));
    isAttacking=1;
    airAttack::landOn(&hero,&rat);
    isAttacking=0;
    assert(!airAttack::landOn(&hero,&boss) && !airAttack::landOn(&hero,&rat));
    isAttacking=1;
    airAttack::landOn(&hero,&elf);
    controller.pawn=reinterpret_cast<ue::Pawn*>(&npc);
    airAttack::resetIfNotPlayer();
    assert(!airAttack::chainingHero);
    controller.pawn=nullptr;
    assert(!airAttack::isPlayerHero(&hero));
    display::viewportPtr=oldViewport;
    findObject=oldFind;
    materialName=oldName;
}

static const wchar_t* __thiscall attackName(void* n) {
    return *static_cast<Byte*>(n)==1?L"stateStartAirAttack":
        *static_cast<Byte*>(n)==2?L"stateContinueAirAttack":L"StateIdle";
}
static unsigned stateCalls;
static void __thiscall fakeState(void*,ScriptFrame* sf,int* result) {
    ++stateCalls;sf->code+=6;if(result)*result=0;
}
static void checkChainDamageSite() {
    auto oldName=sequenceName;
    sequenceName=attackName;
    ue::Object hero{},victim{},controller{},other{};
    ue::Function fn{};
    Byte script[1162]{};
    fn.base.script={script,1162,1162};
    for(int offset:{828,848}){script[offset]=0x21;script[offset+1]=offset==828?1:2;script[offset+5]=0x16;}
    ScriptFrame sf{};
    sf.node=reinterpret_cast<Byte*>(&fn);
    sf.object=reinterpret_cast<Byte*>(&controller);
    airAttack::impactHero=&hero;airAttack::impactVictim=&victim;airAttack::impactController=&controller;
    airAttack::damageEnemy=&fn; airAttack::originalIsInState=fakeState;
    auto run=[&](void* self,int offset,int expected) {
        sf.code=script+offset;int result=99;unsigned before=stateCalls;
        airAttack::stateQuery(self,nullptr,&sf,&result);
        assert(result==expected && stateCalls==before+1 && sf.code==script+offset+6);
    };
    run(&hero,828,1);run(&hero,848,1);run(&hero,827,0);
    run(&other,828,0);
    sf.object=reinterpret_cast<Byte*>(&other);run(&hero,828,0);
    sf.object=reinterpret_cast<Byte*>(&controller);
    fn.base.script.count=1161;run(&hero,828,0);fn.base.script.count=1162;
    script[829]=3;run(&hero,828,0);script[829]=1;
    airAttack::impactHero=nullptr;run(&hero,828,0);
    airAttack::resetLevel();airAttack::damageEnemy=nullptr;airAttack::originalIsInState=nullptr;
    sequenceName=oldName;
}

static void checkCameraInput() {
    using namespace cameraInput;
    for(int hz:{144,240,720,960,1000,4000}) for(float rate:{160.f,-160.f,500.f,-500.f,21600.f}) {
        Fraction f{};long long sum=0;
        for(int i=1;i<=hz;++i) sum+=step(f,rate/hz,1,2,i,538);
        assert(std::abs(double(sum)-rate)<=1.00001);
    }
    Fraction f{},g{};
    assert(step(f,.4f,1,2,1,538)==0);
    assert(step(f,.4f,1,2,2,538)==0);
    assert(step(f,.4f,1,2,3,538)==1);
    assert(step(g,.4f,1,2,3,386)==0);
    assert(step(f,0,1,2,4,538)==0 && f.rest>0);
    assert(step(f,.8f,1,2,5,538)==1);
    f=Fraction{};
    assert(step(f,.8f,1,2,5,538)==0);
    assert(step(f,.4f,1,2,6,572)==0); // mode switch
    assert(step(f,.8f,2,2,7,572)==0); // identity switch
    assert(step(f,.4f,2,2,9,572)==0); // inactive frame
    Fraction sparse{};int total=0;
    for(int i=1;i<=720;++i) total+=step(sparse,i%4==0?160.f/720:0.f,3,4,i,538);
    assert(total==40 || total==39);
    for(int i=721;i<=800;++i) assert(step(sparse,0,3,4,i,538)==0);
    for(int hz:{144,240,720,960,1000,4000}) {
        Fraction bottle[3]{};long long sum[3]{};
        for(int i=1;i<=hz;++i)for(int axis=0;axis<3;++axis)sum[axis]+=step(bottle[axis],65535.f/hz,5,6,i,43+40*axis);
        for(auto total:sum)assert(std::abs(total-65535)<=1);
    }
    printf("Camera and bottle fractional rotation, sparse impulses and reset tests passed\n");
}

static void checkPad() {
    using namespace pad;
    assert(actions(XINPUT_GAMEPAD_A)==(1u<<Jump) && actions(lt)==(1u<<Jump));
    for(auto button:{XINPUT_GAMEPAD_X,XINPUT_GAMEPAD_B,int(rt)}) assert(actions(button)==(1u<<Attack));
    assert(actions(XINPUT_GAMEPAD_Y)==(1u<<Potion));
    assert(actions(XINPUT_GAMEPAD_START)==(1u<<Pause) && !actions(XINPUT_GAMEPAD_BACK));
    assert(prompt(L"Jump")==L"A / LT" && prompt(L"Skip")==L"A / START");
    sony=DualSense;
    assert(prompt(L"Jump")==L"CROSS / L2" && prompt(bindings::potion)==L"TRIANGLE");
    sony=None;
    assert(stick(-32768,0,7849).x==-1 && stick(0,32767,7849).y==1 && !stick(-7849,0,7849).x);
    auto diagonal=stick(32767,32767,8689);
    assert(std::abs(diagonal.x-.7071f)<.0001f && diagonal.x==diagonal.y);
    assert(stick(20728,0,8689).x==.5f);
    XINPUT_GAMEPAD p{};
    p.sThumbLY=21000;
    assert(direction(p,100)==VK_UP && !direction(p,200) && direction(p,470)==VK_UP);
    p.wButtons=XINPUT_GAMEPAD_DPAD_RIGHT;
    assert(direction(p,480)==VK_RIGHT);
    assert(movement(p,true).x==1 && movement(p,true).y==0);
    p.wButtons=XINPUT_GAMEPAD_DPAD_DOWN|XINPUT_GAMEPAD_DPAD_LEFT;
    assert(std::abs(movement(p,false).x+.7071f)<.0001f && movement(p,false).x==movement(p,false).y);
    for(int sign:{-1,1}) {
        p={};
        p.sThumbLY=sign*20000;
        assert(movement(p,false).y*sign>0 && movement(p,true).y==0);
        p.sThumbLX=sign*21000;
        assert(movement(p,true).x*sign>0 && movement(p,true).y==0);
        p.sThumbLY=sign*32767;
        assert(movement(p,true).y==0);
        p.sThumbLX=1000;
        assert(movement(p,true).y*sign>.99f);
    }
    p={};
    observe(p);
    assert(!pad::active);
    p.sThumbRX=20000;
    observe(p);
    assert(pad::active);
    mouseKeyboard();
    observe(p);
    assert(!pad::active);
    p.wButtons=XINPUT_GAMEPAD_A;
    observe(p);
    assert(pad::active);
    mouseKeyboard();
    assert(!posterTarget(0,0));
    targets={{127,535,false},{436,255,false},{354,355,false}};
    assert(posterTarget(477,255)->x==436);
    assert(posterTarget(354,354)->x==354);
    targets.resize(1);
    assert(posterTarget(477,255)->x==127);
    targets={{10,10,false},{100,10,false},{10,80,false}};
    assert(neighbor(10,10,1,0)==1 && neighbor(10,10,0,1)==2);
    std::reverse(targets.begin(),targets.end());
    assert(navigate(0,0,0,1,0,200,100)==0 && targets.front().x==10 && targets.front().y==10);
    assert(navigate(10,10,0,0,-1,200,100)==2 && navigate(10,80,0,0,1,200,100)==0);
    targets.clear();
    assert(model(0x54c,0x9cc)==DualShock && model(0x54c,0xce6)==DualSense && !model(0x45e,0x2ea));
    for(auto kind:{DualShock,DualSense}) for(bool bluetooth:{false,true}) {
        Byte data[78]{};
        data[0]=!bluetooth?1:kind==DualShock?0x11:0x31;
        auto raw=data+(!bluetooth?1:kind==DualShock?3:2);
        raw[0]=255; raw[1]=0; raw[2]=raw[3]=128;
        raw[kind==DualShock?7:4]=180;
        auto b=raw+(kind==DualShock?4:7);
        b[0]=0x21; b[1]=0x11;
        assert(decode(kind,data,bluetooth?78:64,p));
        assert(mask(p)==(XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_BACK|XINPUT_GAMEPAD_LEFT_SHOULDER|lt|9));
        assert(p.sThumbLX==32767 && p.sThumbLY==32767);
        b[0]=0xd8; b[1]=0x22;
        assert(decode(kind,data,bluetooth?78:64,p));
        assert(p.wButtons==(XINPUT_GAMEPAD_B|XINPUT_GAMEPAD_X|XINPUT_GAMEPAD_Y|XINPUT_GAMEPAD_RIGHT_SHOULDER|XINPUT_GAMEPAD_START));
        assert(!decode(kind,data,7,p));
        sony=kind;
        assert(!wcscmp(buttonName(0),L"CROSS") && !wcscmp(buttonName(11),kind==DualSense?L"CREATE":L"SHARE"));
    }
    Byte basic[]={1,128,128,128,128,0x28,0,0,0,255};
    assert(decode(DualSense,basic,sizeof basic,p) && mask(p)==(rt|XINPUT_GAMEPAD_A));
    sony=None;
    showPage(Gamepad);
    padButtons[0].select(Attack);
    pad::load();
    assert(actions(XINPUT_GAMEPAD_A)==(1u<<Attack));
    assert(prompt(L"Jump")==L"LT" && prompt(L"Fire")==L"A / B / X / RT");
    padButtons[11].select(Quit);
    pad::load();
    assert(actions(XINPUT_GAMEPAD_BACK)==(1u<<Quit));
    padButtons[11].select(Unbound);
    padButtons[0].select(Jump);
    pad::load();
    assert(actions(XINPUT_GAMEPAD_A)==(1u<<Jump));
}
static void checkMenu() {
    wchar_t path[MAX_PATH];
    GetTempPathW(MAX_PATH,path);
    assert(GetTempFileNameW(path,L"s2r",0,settings));
    checkCameraInput();
    checkAirAttackChain();
    checkChainDamageSite();
    checkPad();
    objectClass=ownerClass; materialName=pageName; getStyle=buttonStyle;
    drawStyle=box; drawCaption=caption;
    OptionHover binding{396,538,228,false};
    nativeHover=&binding;
    drawOptionName(nullptr,nullptr,nullptr,0,252,215,134,27,0,L"HUD POSITION");
    drawOptionValue(nullptr,nullptr,nullptr,1,396,215,284,27,0,L"Screen Edges");
    assert(hudNameState==1 && hudState==0);
    nativeHover=nullptr;
    OptionHover arrow{676,689,269,false};
    assert(arrow.matches(490,229,212,27) && !arrow.matches(250,229,212,27));
    alignas(4) Byte canvas[200]{}, vp[160]{}, slider[64]{}, controller[200]{};
    *reinterpret_cast<Byte**>(slider+0x30)=slider;
    *reinterpret_cast<Byte**>(slider+0x2c)=controller;
    *reinterpret_cast<Byte**>(canvas+0x9c)=vp;
    *reinterpret_cast<int*>(canvas+0x64)=1440;
    *reinterpret_cast<int*>(canvas+0x68)=1080;
    *reinterpret_cast<int*>(vp+0x8c)=1920;
    Byte key=1,press=1,up=3;
    *reinterpret_cast<int*>(controller+0x54)=1;
    void* stack[]={slider};
    *reinterpret_cast<void***>(controller+0x50)=stack;
    alignas(4) Byte input[0x2b0+256*sizeof(FStringView)]{};
    for(Byte code:{213,215}) {
        assert(!hudInput(controller,&code,&press));
        pad::connected=true;
        Byte repeat=5;
        assert(hudInput(controller,&code,&press) && hudInput(controller,&code,&repeat) && hudInput(controller,&code,&up));
        Byte arrow=code==213 ? VK_RIGHT : VK_LEFT;
        assert(!hudInput(controller,&arrow,&press));
        pad::connected=false;
    }
    *reinterpret_cast<Byte**>(vp+0x70)=input;
    display::viewportPtr=vp;
    tutorial::original=[](const wchar_t*,const wchar_t* id,const wchar_t*,const wchar_t*,int) {
        if(!wcscmp(id,L"pc_dnk_SwampJShimmy_6")) return L"Use your left and right arrows to shimmy along the vine.";
        if(!wcscmp(id,L"Localized_kn_0065")) return L"A";
        return !wcscmp(id,L"Localized_kn_0032") ? L"Space" : L"Press your right mouse button to jump";
    };
    bindings::keys(input)[VK_SPACE]={L"Jump",5,5};
    auto jumpHint=[] { return tutorial::localize(L"All",L"pc_dnk_SwampMove_6",L"HpDialog",L"int",0); };
    std::wstring hint=jumpHint();
    assert(hint==L"Press (SPACE) to jump");
    XINPUT_GAMEPAD jump{};
    jump.wButtons=XINPUT_GAMEPAD_A;
    pad::observe(jump);
    assert(!wcscmp(tutorial::live(hint.c_str()),L"Press (A / LT) to jump"));
    pad::sony=pad::DualShock;
    assert(!wcscmp(tutorial::live(hint.c_str()),L"Press (CROSS / L2) to jump"));
    hint=jumpHint();
    assert(hint==L"Press (CROSS / L2) to jump");
    pad::mouseKeyboard();
    assert(!wcscmp(tutorial::live(hint.c_str()),L"Press (SPACE) to jump"));
    bindings::keys(input)['A']={L"StrafeLeft",11,11};
    hint=tutorial::localize(L"All",L"pc_dnk_SwampJShimmy_6",L"HpDialog",L"int",0);
    assert(hint==L"Use (A) to shimmy along the vine.");
    pad::observe(jump);
    assert(!wcscmp(tutorial::live(hint.c_str()),L"Use (LEFT STICK / D-PAD LEFT OR RIGHT) to shimmy along the vine."));
    pad::mouseKeyboard();
    bindings::keys(input)['A']={};
    pad::sony=pad::None;
    tutorial::original=nullptr;
    tutorial::legends.clear();
    for(Byte code:{VK_CONTROL,'P'+0}) {
        bindings::keys(input)[code]={bindings::potion,21,21};
        Byte k=code;
        page=L"Tab_OptionsGame";
        hudInput(controller,&k,&press);
        assert(k==code);
        page=L"SHPotionSelectMenu";
        hudInput(controller,&k,&up);
        assert(k==code);
        hudInput(controller,&k,&press);
        assert(k==VK_ESCAPE);
        bindings::keys(input)[code]={};
    }
    display::viewportPtr=nullptr;
    auto draw=[&](Byte* slider,Byte* canvas) {
        drawSliderCaption(nullptr,slider,canvas,0,0,0,0,0,0,L"Brightness");
        drawAdvanced(controller,canvas);
    };
    auto hardware=scale::limits;
    scale::limits={}; // exercise all labels even on smaller devices
    for(auto tab : {L"Tab_OptionsVideo",L"Tab_InGameOptionsVideo"}) {
        page=tab;
        scale::percent=100;
        int index=0;
        for(auto expected : {L"x1 (1920x1080)",L"x1.25 (2400x1350)",
                             L"x1.5 (2880x1620)",L"x1.75 (3360x1890)",L"x2 (3840x2160)",
                             L"x2.25 (4320x2430)",L"x2.5 (4800x2700)",L"x2.75 (5280x2970)",
                             L"x3 (5760x3240)",L"x3.25 (6240x3510)",L"x3.5 (6720x3780)",
                             L"x3.75 (7200x4050)",L"x4 (7680x4320)"}) {
            draw(slider,canvas);
            auto mouse=[&](float x,float y) {
                *reinterpret_cast<float*>(controller+0xac)=x;
                *reinterpret_cast<float*>(controller+0xb0)=y;
            };
            auto click=[&](float x,float y) {
                mouse(x,y);
                assert(hudInput(controller,&key,&press));
                assert(hudInput(controller,&key,&up));
            };
            if(index==0) {
                leaveAdvanced();
                draw(slider,canvas);
                assert(!wcscmp(label,L"ADVANCED"));
                mouse(530,785);
                draw(slider,canvas);
                assert(advancedState==1);
                hudListVisible=1;
                assert(!hudInput(controller,&key,&press));
                hudListVisible=0;
                click(530,785);
                assert(advanced);
                draw(slider,canvas);
                auto tap=[&](Byte code) {
                    assert(hudInput(controller,&code,&press));
                    assert(hudInput(controller,&code,&up));
                };
                assert(focus==Mode);
                mouse(675,505);
                hudHint=false;
                draw(slider,canvas);
                assert(hudHint && hudState==0);
                tap(VK_UP);
                assert(focus==Mode);
                tap(VK_RETURN);
                tap(VK_DOWN);
                assert(modeButton.open && modeButton.pending==1);
                tap(VK_ESCAPE);
                assert(!modeButton.open && advanced);
                display::mode=display::fullscreen;
                draw(slider,canvas);
                tap(VK_DOWN);
                tap(VK_RETURN);
                assert(focus==RefreshRate && rateButton.open);
                assert(rateButton.count==display::rateCount() && rateButton.selected()==display::rateIndex());
                for(auto mode:{display::windowed,display::borderless}) {
                    display::mode=mode;
                    draw(slider,canvas);
                    assert(!rateButton.open);
                    tap(VK_RETURN);
                    assert(!rateButton.open);
                    click(rateButton.x+10,rateButton.y+10);
                    assert(!rateButton.open);
                }
                tap(VK_UP);
                assert(focus==Mode);
                tap(VK_DOWN);
                tap(VK_RIGHT);
                assert(focus==Hud && !edges);
                click(675,505);
                assert(option.open);
                click(510,option.top()+option.inset+option.line/2);
                assert(!option.open && edges);
                tap(VK_DOWN);
                tap(VK_RIGHT);
                assert(focus==Scale && scale::percent==125);
                tap(VK_RETURN);
                for(int i=0;i<16;++i) tap(VK_DOWN);
                assert(renderOption.pending==12 && renderOption.first==5 && scale::percent==125);
                tap(VK_ESCAPE);
                assert(scale::percent==125);
                tap(VK_RETURN);
                tap(VK_UP);
                tap(VK_RETURN);
                assert(!renderOption.open && scale::percent==100);
            }
            auto& menu=renderOption;
            mouse(840,505);
            assert(hudInput(controller,&key,&press));
            assert(hudInput(controller,&key,&up));
            assert(renderOption.open);
            draw(slider,canvas);
            if(index==0) {
                for(int i=0;i<13;++i) click(1030,menu.top()+menu.span()-15);
                assert(renderOption.first==5 && scale::percent==100);
                click(1030,menu.top()+15);
                assert(renderOption.first==4);
                Byte wheelUp=236;
                for(int i=0;i<10;++i) assert(hudInput(controller,&wheelUp,&press));
                assert(renderOption.first==0 && scale::percent==100);
                mouse(1030,menu.gripTop()+2);
                assert(hudInput(controller,&key,&press));
                mouse(1030,menu.top()+menu.span()-35);
                draw(slider,canvas);
                assert(hudInput(controller,&key,&up));
                assert(renderOption.open && renderOption.first==5);
                click(1030,menu.top()+menu.bar()+3); // page up
                assert(renderOption.first==0 && scale::percent==100);
            }
            click(810,renderOption.top()+9+(index-renderOption.first+.5f)*renderOption.line);
            assert(!renderOption.open && scale::percent==100+25*index);
            draw(slider,canvas);
            assert(!wcscmp(label,expected));
            ++index;
            assert(GetPrivateProfileIntW(L"Video",L"RenderScale",0,settings)==UINT(scale::percent));
            int saved=scale::percent;
            scale::percent=100;
            scale::load();
            assert(scale::percent==saved);
            assert(edges);
            click(1030,505);
            click(510,505); // outside over HUD
            assert(edges && !renderOption.open && scale::percent==saved);
            click(1030,505);
            Byte escape=VK_ESCAPE;
            assert(hudInput(controller,&escape,&press));
            assert(hudInput(controller,&escape,&up));
            assert(!renderOption.open && scale::percent==saved);
        }
    }
    auto& r=renderOption;
    scale::limits={4096,4096};
    draw(slider,canvas);
    assert(r.count==5 && r.rows==5 && !r.scrollWidth());
    r.open=true;
    draw(slider,canvas);
    assert(!wcscmp(label,L"x2 (3840x2160)"));
    *reinterpret_cast<float*>(controller+0xac)=r.x+r.w-15;
    *reinterpret_cast<float*>(controller+0xb0)=r.top()+r.inset+4.5f*r.line;
    assert(hudInput(controller,&key,&press) && hudInput(controller,&key,&up));
    assert(scale::percent==200 && !r.open);
    scale::limits={5760,4096};
    draw(slider,canvas);
    r.open=true;
    r.scroll(10);
    assert(r.count==9 && r.first==1 && r.scrollWidth()>0);
    scale::limits.height=1349;
    draw(slider,canvas);
    assert(!r.open && r.first==0 && r.count==1 && r.rows==1);
    scale::limits={534,300};
    assert(scale::limits.maximumFor(427,240)==125);
    scale::limits.width=533;
    assert(scale::limits.maximumFor(427,240)==100);
    scale::limits=hardware;
    Byte esc=VK_ESCAPE;
    assert(hudInput(controller,&esc,&up) && !advanced);
    showPage(Video);
    scale::percent=100;
    assert(!sharpOption.enabled());
    scale::percent=200;
    advanced=true;
    draw(slider,canvas);
    assert(sharpOption.enabled() && sharpOption.x==r.x && sharpOption.y>r.y);
    assert(choices.back()->y+choices.back()->h<1080*.77f);
    pad::active=true;
    focus=0;
    padFocus(0,1);
    assert(choices[focus]==&option);
    padFocus(1,0);
    assert(choices[focus]==&renderOption && scale::percent==200);
    padFocus(0,1);
    assert(choices[focus]==&sharpOption);
    padFocus(0,-1);
    assert(choices[focus]==&renderOption);
    padFocus(-1,0);
    assert(choices[focus]==&option && edges);
    draw(slider,canvas);
    assert(cursorMask==2 && hudNameState==1 && hudState==0);
    option.toggle();
    hudState=hudNameState=-1;
    draw(slider,canvas);
    assert(option.open && hudNameState==1 && hudState==0);
    option.close();
    pad::mouseKeyboard();
    draw(slider,canvas);
    assert(cursorMask!=2);
    auto clickSharp=[&](float y) {
        *reinterpret_cast<float*>(controller+0xac)=sharpOption.x+12;
        *reinterpret_cast<float*>(controller+0xb0)=y;
        assert(hudInput(controller,&key,&press) && hudInput(controller,&key,&up));
    };
    clickSharp(sharpOption.y+10);
    assert(sharpOption.open);
    clickSharp(sharpOption.top()+sharpOption.inset+5.5f*sharpOption.line);
    assert(scale::sharpness==50 && !sharpOption.open);
    scale::sharpness=0;
    scale::load();
    assert(scale::sharpness==50);
    sharpOption.select(0);
    leaveAdvanced();
    wchar_t game[MAX_PATH],user[MAX_PATH];
    assert(GetTempFileNameW(path,L"s2g",0,game));
    assert(GetTempFileNameW(path,L"s2u",0,user));
    profile(game,user);
    assert(fields[0].index==2);
    WritePrivateProfileStringW(d3d,L"LevelOfAnisotropy",L"16.000000",game);
    profile(game,user);
    assert(fields[0].index==2);
    WritePrivateProfileStringW(d3d,L"DefaultTexMipBias",L"-0.75",game);
    profile(game,user);
    assert(fields[0].index==custom);
    advancedConfig::select(2,0);
    profile(game,user);
    assert(fields[0].index==custom && fields[2].index==0);
    wchar_t bias[32];
    GetPrivateProfileStringW(d3d,L"DefaultTexMipBias",L"",bias,32,game);
    assert(!wcscmp(bias,L"-0.75"));
    advancedConfig::select(0,0);
    profile(game,user);
    assert(fields[0].index==0);
    advancedConfig::select(0,1);
    profile(game,user);
    assert(fields[0].index==1 && fields[1].index==2 && fields[2].index==0);
    advancedConfig::select(0,2);
    assert(fields[1].index==4 && fields[2].index==1);
    profile(game,user);
    assert(fields[0].index==2);
    // A hand edit predating installation must survive initial setup too.
    WritePrivateProfileStringW(L"Advanced",L"Initialized",nullptr,settings);
    WritePrivateProfileStringW(d3d,L"LevelOfAnisotropy",L"7",game);
    WritePrivateProfileStringW(L"Engine.Input",L"Ctrl",L"Fire",user);
    profile(game,user);
    assert(fields[0].index==custom && fields[1].index==fields[1].count());
    assert(GetPrivateProfileIntW(d3d,L"LevelOfAnisotropy",0,game)==7);
    generated=true;
    profile(game,user);
    generated=false;
    assert(fields[0].index==2 && GetPrivateProfileIntW(d3d,L"LevelOfAnisotropy",0,game)==16);
    D3DPRESENT_PARAMETERS params{};
    params.Windowed=TRUE;
    params.SwapEffect=D3DSWAPEFFECT_DISCARD;
    scale::presentation(&params);
    assert(params.BackBufferCount==2 && params.PresentationInterval==D3DPRESENT_INTERVAL_ONE);
    GetPrivateProfileStringW(L"Engine.Input",L"Ctrl",L"",bias,32,user);
    assert(!wcscmp(bias,L"Fire"));
    WritePrivateProfileStringW(L"Engine.Input",L"Enter",L"Use | Fire",user);
    WritePrivateProfileStringW(L"Engine.Input",L"E",L"Jump",user);
    profile(game,user);
    GetPrivateProfileStringW(L"Engine.Input",L"E",L"",bias,32,user);
    assert(!wcscmp(bias,L"Jump"));
    WritePrivateProfileStringW(L"Engine.Input",L"E",L"",user);
    profile(game,user);
    GetPrivateProfileStringW(L"Engine.Input",L"E",L"",bias,32,user);
    assert(!wcscmp(bias,L"Fire"));
    GetPrivateProfileStringW(L"Engine.Input",L"Enter",L"",bias,32,user);
    assert(!wcscmp(bias,L"Use"));
    DeleteFileW(game); DeleteFileW(user);
    WritePrivateProfileStringW(L"Video",L"BorderlessWidth",L"640",settings);
    WritePrivateProfileStringW(L"Video",L"BorderlessHeight",L"480",settings);
    display::load();
    assert(display::width==640 && display::height==480);
    display::remember(640,480);
    {
        MONITORINFOEXW monitor{};
        monitor.rcMonitor={0,0,1280,720};
        auto modes=[](LPCWSTR,DWORD i,DEVMODEW* dm) {
            constexpr int sizes[][2]={{1920,1080},{1024,768},{1280,720}};
            if(i>=std::size(sizes)) return false;
            dm->dmPelsWidth=sizes[i][0]; dm->dmPelsHeight=sizes[i][1];
            return true;
        };
        int w=3840,h=2160;
        display::resolveSize(monitor,w,h,modes);
        assert(w==1920 && h==1080);
        display::remember(w,h);
        display::load();
        assert(display::width==1920 && display::height==1080);
        w=1024; h=768;
        display::resolveSize(monitor,w,h,modes);
        assert(w==1024 && h==768);
        w=1600; h=900;
        display::resolveSize(monitor,w,h,[](LPCWSTR,DWORD,DEVMODEW*){ return false; });
        assert(w==1600 && h==900);
        display::resolveSize(monitor,w,h,modes);
        assert(w==1920 && h==1080);
        display::remember(640,480);
    }
    for(auto name:display::names) {
        WritePrivateProfileStringW(L"Video",L"DisplayMode",name,settings);
        display::load();
        assert(display::width==640 && display::height==480);
    }
    {
        using namespace display;
        alignas(4) Byte renderer[0x4700]{};
        D3DDISPLAYMODE modes[]={{1920,1080,144,D3DFMT_X8R8G8B8},{1920,1080,60,D3DFMT_X8R8G8B8},
            {1920,1080,144,D3DFMT_X8R8G8B8},{1280,720,240,D3DFMT_X8R8G8B8},{1920,1080,75,D3DFMT_R5G6B5}};
        *reinterpret_cast<D3DDISPLAYMODE**>(renderer+0x466c)=modes;
        *reinterpret_cast<int*>(renderer+0x4670)=5;
        auto back=reinterpret_cast<UINT*>(renderer+0x46d0);
        back[0]=1920; back[1]=1080; back[2]=D3DFMT_X8R8G8B8;
        *reinterpret_cast<int*>(renderer+0x46fc)=144;
        mode=fullscreen;
        updateRates(renderer,nullptr);
        assert(!preferredRate && rateCount()==2 && rateAt(0)==60 && rateAt(rateIndex())==144);
        applyRate(144);
        display::load();
        assert(preferredRate==144);
        for(auto m:{windowed,borderless}) {
            mode=m;
            updateRates(renderer,nullptr);
            assert(rateCount()==1 && rateAt(rateIndex())==currentRate(nullptr));
            applyRate(60);
            assert(preferredRate==144);
        }
    }
    {
        // A complete file loads as the same settings, and later saves keep its comments.
        auto saved=std::wstring(settings);
        assert(GetTempFileNameW((saved.substr(0,saved.rfind(L'\\')+1)).c_str(),L"s2i",0,settings));
        assert(DeleteFileW(settings));
        scale::load(); display::load(); pad::load(); language::loadFont();
        auto state=[] {
            std::vector<int> v{scale::percent,scale::sharpness,scale::reverseDepth,display::mode,display::width,
                               display::height,display::preferredRate,pad::sensitivity,language::fontIndex};
            for(auto& b:pad::buttons) v.push_back(b.action);
            return v;
        };
        auto expected=state();
        options::addMissing();
        scale::load(); display::load(); pad::load(); language::loadFont();
        assert(state()==expected);
        assert(GetPrivateProfileIntW(L"Video",L"RenderScale",0,settings)==100);
        assert(GetPrivateProfileIntW(L"Game",L"ImprovedPuss",0,settings)==1);
        difficulty::load(); assert(difficulty::mode==difficulty::Vanilla);
        scale::setSharpness(20);
        WritePrivateProfileStringW(nullptr,nullptr,nullptr,settings);
        std::string text(8192,0);
        auto file=_wfopen(settings,L"rb");
        assert(file);
        text.resize(fread(&text[0],1,text.size(),file));
        fclose(file);
        assert(text.find("; Sharpening in percent")!=text.npos && text.find("Sharpness=20")!=text.npos);
        DeleteFileW(settings);
        wcscpy(settings,saved.c_str());
        scale::load(); display::load(); pad::load(); language::loadFont();
    }
    showPage(Controls);
    assert(indexOf(&skipMovies)>=0 && indexOf(&skipBook)>=0);
    sensitivity.select(5);
    pad::load();
    assert(pad::sensitivity==150 && sensitivity.selected()==5);
    sensitivity.select(3);
    language::packs.emplace_back(L"Russian");
    language::installed=true;
    showPage(Controls);
    skipBook.select(1);
    assert(GetPrivateProfileIntW(L"Game",L"SkipBookIntro",0,settings)==1 && !skipMovies.selected());
    skipMovies.select(1);
    skipBook.select(0);
    assert(GetPrivateProfileIntW(L"Game",L"SkipIntroMovies",0,settings)==1 && !skipBook.selected());
    assert(choices.size()==10 && indexOf(&improvedPuss)>=0 && indexOf(&difficultyChoice)>=0);
    difficulty::installed=true;
    for(int i=0;i<difficulty::Count;++i) {
        difficultyChoice.select(i);
        difficulty::mode=difficulty::Easy;
        difficulty::load();
        assert(difficultyChoice.selected()==i);
    }
    assert(difficultyChoice.count==difficulty::Count);
    difficultyChoice.toggle();
    assert(difficultyChoice.open);
    difficultyChoice.input(VK_UP,1);
    assert(difficultyChoice.pending==difficulty::ShrekMustDie);
    difficultyChoice.input(VK_RETURN,3);
    assert(!difficultyChoice.open && difficultyChoice.selected()==difficulty::ShrekMustDie);
    difficultyChoice.select(difficulty::Easy);
    assert(!puss::isStop(puss::idle,0x10c) && !puss::isStop(puss::idle,0x120) && puss::isStop(puss::idle,0xdf));
    improvedPuss.select(0);
    assert(GetPrivateProfileIntW(L"Game",L"ImprovedPuss",1,settings)==0 && !improvedPuss.selected());
    improvedPuss.select(1);
    assert(GetPrivateProfileIntW(L"Game",L"ImprovedPuss",0,settings)==1 && improvedPuss.selected());
    FStringView map{L"SH2_Preamble.unr",17,17};
    assert(!wcscmp(tutorial::startupMap(&map),L"Book_FrontEnd.unr"));
    map.data=L"1_Shreks_Swamp.unr";
    assert(tutorial::startupMap(&map)==map.data);
    assert(!wcscmp(tutorial::bookLine(L"Sequence_1",L"line_3",nullptr,nullptr,0),L"Sleep 1.0"));
    assert(tutorial::skippable(L"Cutscenes\\BeanStalkBonus_Intro"));
    assert(tutorial::skippable(L"Cutscenes\\PIBAmbushIntro"));
    assert(tutorial::skippable(L"Cutscenes\\FGM_Donkey_DeadlyGas"));
    assert(!tutorial::skippable(L"Cutscenes\\GameMenu") && !tutorial::skippable(L"Cutscenes\\Credits"));
    assert(!tutorial::skippable(L"Cutscenes\\Custom"));
    language::voice.selected=1;
    assert(missingVoice(L"pc_shk_ShrekEscPrison_2") && missingVoice(L"pc_pst_bumpline_264"));
    assert(!missingVoice(L"pc_dnk_MeetPIB_51"));
    language::voice.selected=0;
    assert(!missingVoice(L"pc_shk_ShrekEscPrison_2"));
    tutorial::skip[1]=false;
    assert(!wcscmp(tutorial::lookup(L"Sequence_1",L"line_15",L"Cutscenes\\GameMenu",nullptr,0),L"Sleep 1.0"));
    for(int font:{1,2,0}) {
        choices[2]->select(font);
        language::fontIndex=-1;
        language::loadFont();
        assert(language::fontIndex==font && language::native==(font==2));
    }
    for(int text:{1,0}) for(int voice:{0,1}) {
        choices[0]->select(text);
        choices[1]->select(voice);
        assert(language::text.selected==text && language::voice.selected==voice);
        language::text.load();
        language::voice.load();
        assert(language::text.selected==text && language::voice.selected==voice);
    }
    language::text.selected=1;
    for(auto& f:fields)
        if(f.label && *f.label && (f.page==Video || f.page==Controls || f.page==Audio) && wcscmp(f.label,L"EAX"))
            assert(wcscmp(language::caption(f.label),f.label));
    assert(!wcscmp(language::caption(display::names[0]),L"На весь экран без рамки"));
    assert(!wcscmp(language::caption(L"REFRESH RATE"),L"ЧАСТОТА ОБНОВЛЕНИЯ"));
    assert(!wcscmp(language::caption(L"Screen Edges"),L"По краям экрана"));
    language::text.selected=0;
    assert(!wcscmp(language::caption(L"Screen Edges"),L"Screen Edges"));
    showPage(Audio); assert(choices.size()==2);
    display::viewportPtr=vp;
    for(int h : {720,1080,1440,2160}) {
        *reinterpret_cast<int*>(vp+0x90)=*reinterpret_cast<int*>(canvas+0x68)=h;
        assert(std::abs(textScale(canvas)-h/1080.f)<.00001f);
        display::Pointer mouse;
        int w=h*16/9;
        *reinterpret_cast<int*>(vp+0x8c)=w;
        mouse.move({200,200},w,h);
        auto p=mouse.move({296,254},w,h);
        assert(p.x==200+w/20 && p.y==200+h/20);
        for(Byte axis:{228,229}) {
            float delta=axis==228 ? 96 : 54;
            assert(!hudInput(controller,&axis,&press,&delta));
            assert(std::abs(delta-(axis==228 ? w : h)/20.f)<.001f);
        }
    }
    display::viewportPtr=nullptr;
}

static int WINAPI moviePixels(DWORD* b,void* pixels,int pitch,DWORD height,DWORD,DWORD,DWORD) {
    for(unsigned y=0;y<height;y++) memset(static_cast<Byte*>(pixels)+y*pitch,255,b[0]*4);
    return 1;
}
static int ticks;
static float expectedDelta;
static void __thiscall countTick(Byte*,int mode,float delta) {
    assert(mode==2 && delta==expectedDelta);
    ++ticks;
}
static Position sample;
static void __thiscall sampleStair(Byte*,Byte*,Position before,float) {
    sample=before;
}

static void checkBlink() {
    alignas(4) Byte node[84]{},script[0x383]{};
    *reinterpret_cast<Byte**>(node+76)=script;
    *reinterpret_cast<int*>(node+80)=sizeof script;
    memcpy(script+58,"\x2c\xc8\x16\x25\x16\x18\x0b\x00\xb2\x01",10);
    float dt=1.f/4000;
    static int second;
    static bool first;
    randomInt=[]() { first=!first; return first ? 2 : second; };
    for(int value:{0,32767}) {
        second=value;
        ScriptFrame frame{nullptr,node,nullptr,script+58,&dt};
        int result=-1;
        blinkRand(nullptr,nullptr,&frame,&result);
        assert(frame.code==script+61 && result==(value!=0));
    }
}

static Byte* mongoNode;static Byte mongoOwner;static wchar_t const* mongoOwnerName;
static const wchar_t* __thiscall mongoName(void* o){return o==mongoNode?L"Tick":mongoOwnerName;}
static void* __thiscall mongoOuter(void*){return &mongoOwner;}
static const wchar_t* __thiscall mongoFunction(void*){return L"DropACrump";}
static int mongoStock;
static void __thiscall mongoStockRand(void*,ScriptFrame* frame,int* result){++mongoStock;frame->code+=6;*result=7;}
static void checkMongoRand(){
    alignas(4) Byte node[84]{},script[32]{};mongoNode=node;mongoOwnerName=L"Mongo";
    *reinterpret_cast<Byte**>(node+76)=script;*reinterpret_cast<int*>(node+80)=32;
    memcpy(script+16,"\x1d\x2c\x01\x00\x00\x16\x25\x16\x1b\x01\x00\x00\x00\x16\x04\x0b",16);
    auto oldName=materialName,oldSequence=sequenceName;auto oldOuter=getOuter;auto oldRand=originalRand;auto oldRandom=randomInt;
    materialName=mongoName;getOuter=mongoOuter;sequenceName=mongoFunction;originalRand=mongoStockRand;mongoStock=0;
    for(int hz:{60,144,240,720,960,4000}){
        float dt=1.f/hz;assert(std::abs(std::log1p(-mongoChance(dt))*hz-60*std::log1p(-110.0/32768))<1e-6);
        for(int roll:{0,32767}){static int choice;choice=roll;randomInt=[](){return choice;};ScriptFrame frame{nullptr,node,nullptr,script+16,&dt};int result=-1;blinkRand(nullptr,nullptr,&frame,&result);assert(frame.code==script+22 && result==(hz==60?7:(roll?1:0)));}
    }
    float dt=1.f/720;ScriptFrame unrelated{nullptr,node,nullptr,script+16,&dt};int result=-1;mongoOwnerName=L"Other";blinkRand(nullptr,nullptr,&unrelated,&result);assert(result==7 && mongoStock==3);
    materialName=oldName;sequenceName=oldSequence;getOuter=oldOuter;originalRand=oldRand;randomInt=oldRandom;
}

static Byte* geyTick,*geyReset,*geyProp;static Byte geyState,geyClass;
static const wchar_t* __thiscall geyName(void* o){if(o==geyTick)return L"Tick";if(o==geyReset)return L"TriggerFX";if(o==geyProp)return L"numTicks";if(o==&geyState)return L"TriggerGeyser";return L"SpawnedGenericGeyser";}
static void* __thiscall geyOuter(void* o){return o==geyTick||o==geyReset?&geyState:&geyClass;}
static void __thiscall geyNativeInc(void* self,ScriptFrame* frame,int* result){*result=(*reinterpret_cast<int*>(static_cast<Byte*>(self)+1012))++;frame->code+=6;}
static void __thiscall geyNativeLet(void* self,ScriptFrame* frame,int*){*reinterpret_cast<int*>(static_cast<Byte*>(self)+1012)=0;frame->code+=6;}
static void checkGeyser(){
    alignas(4) Byte tickNode[84]{},resetNode[84]{},prop[80]{},tickCode[118]{},resetCode[293]{},actor[1020]{},other[1020]{};
    geyTick=tickNode;geyReset=resetNode;geyProp=prop;*reinterpret_cast<int*>(prop+76)=1012;
    *reinterpret_cast<int*>(tickNode+80)=118;*reinterpret_cast<Byte**>(tickNode+76)=tickCode;tickCode[109]=0xa5;tickCode[110]=1;*reinterpret_cast<Byte**>(tickCode+111)=prop;memcpy(tickCode+115,"\x16\x04\x0b",3);
    *reinterpret_cast<int*>(resetNode+80)=293;*reinterpret_cast<Byte**>(resetNode+76)=resetCode;resetCode[230]=0x0f;resetCode[231]=1;*reinterpret_cast<Byte**>(resetCode+232)=prop;resetCode[236]=0x25;
    auto name=materialName;auto outer=getOuter;materialName=geyName;getOuter=geyOuter;geyser::originalIncrement=geyNativeInc;geyser::originalLet=geyNativeLet;
    auto step=[&](Byte* a,float dt){ScriptFrame sf{nullptr,tickNode,a,tickCode+110,&dt};int before=*reinterpret_cast<int*>(a+1012),result=-1;geyser::increment(a,nullptr,&sf,&result);assert(result==before && sf.code==tickCode+116);return *reinterpret_cast<int*>(a+1012);};
    auto clear=[&](Byte* a){ScriptFrame sf{nullptr,resetNode,a,resetCode+231,nullptr};int result;geyser::clear(a,nullptr,&sf,&result);assert(*reinterpret_cast<int*>(a+1012)==0);};
    for(int hz:{60,144,240,720,960,4000}){geyser::resetLevel();clear(actor);clear(other);int frames=0;float dt=1.f/hz;while(*reinterpret_cast<int*>(actor+1012)<6 && frames<1000){++frames;step(actor,dt);step(other,dt);assert(*reinterpret_cast<int*>(actor+1012)==*reinterpret_cast<int*>(other+1012));}printf("Geyser hz=%d frames=%d expected=%d\n",hz,frames,int(std::ceil(hz/10.0)));fflush(stdout);assert(frames==int(std::ceil(hz/10.0)));}
    // Reset while the native counter still reads zero: do not inherit an earlier cycle's fraction.
    clear(actor);for(int i=0;i<5;++i)assert(step(actor,1.f/720)==0);clear(actor);for(int i=0;i<11;++i)assert(step(actor,1.f/720)==0);assert(step(actor,1.f/720)==1);
    clear(actor);double elapsed=0;for(int f=0;f<120&&*reinterpret_cast<int*>(actor+1012)<6;++f){float dt=1.f/(f%2?60:720);elapsed+=dt;step(actor,dt);}assert(elapsed>=.1-1e-6 && elapsed<.117);
    geyser::resetLevel();materialName=name;getOuter=outer;
}

static Position* __thiscall ray(Byte*,Position* p,float x,float y,float z,float) {
    *p={x,y,z};
    return p;
}

static void checkLanding(void (*hook)(),float dt,float hit,bool accepted) {
    float time=hit*dt;
    unsigned status;
    asm volatile(
        "push %%ebp; sub $72,%%esp; lea 72(%%esp),%%ebp;"
        "mov %%ecx,-60(%%ebp); mov %%ecx,-72(%%ebp);"
        "call *%%edx; fnstsw %%ax; leave"
        : "=a"(status) : "t"(time), "c"(hit), "d"(hook) : "st","cc","memory");
    assert(((status&0x4100)==0)==accepted);
}

static void checkBrake(float dt,float belt,float speed,bool stopped) {
    alignas(4) Byte volume[1140]{},pawn[372]{};
    *reinterpret_cast<Byte**>(pawn+332)=volume;
    *reinterpret_cast<float*>(volume+1136)=belt;
    unsigned status;
    asm volatile(
        "push %%ebp; push %%ecx; lea -20(%%esp),%%ebp;"
        "call _brakeThreshold; fnstsw %%ax; add $4,%%esp; pop %%ebp"
        : "=a"(status) : "t"(speed*speed), "c"(dt), "S"(pawn+360) : "st","cc","memory");
    assert(bool(status&0x100)==stopped);
}

static void __thiscall pawnDispatch(Byte*,float dt,int iteration) {
    assert(iteration==0 && dt==expectedDelta);
    ++ticks;
}

static int* __thiscall stockSpin(const int* rate,int* out,float dt) {
    for(int k=0;k<3;++k) out[k]=int(double(rate[k])*dt);
    return out;
}
static void checkSpin() {
    alignas(4) Byte actor[800]{},other[800]{};
    auto rate=reinterpret_cast<int*>(actor+784),r2=reinterpret_cast<int*>(other+784);
    actor[65]=other[65]=5;
    *reinterpret_cast<unsigned*>(actor+744)=*reinterpret_cast<unsigned*>(other+744)=0x80000;
    rate[0]=27;rate[1]=15000;rate[2]=-15000;r2[1]=-15000;
    world::rotateScale=stockSpin;
    for(int hz:{60,61,65,66,144,240,720,960,4000}) {
        world::beginSpinFrame(true);int sums[3]{},sum2=0;
        for(int i=0;i<hz;++i) {
            world::beginSpinFrame(false);int x[3],y[3];
            world::spinStep(rate,nullptr,x,1.f/hz);world::spinStep(r2,nullptr,y,1.f/hz);
            for(int k=0;k<3;++k)sums[k]+=x[k];
            sum2+=y[1];
        }
        for(int k=0;k<3;++k) if(hz<=65) assert(sums[k]==hz*int(double(rate[k])*(1.f/hz))); else assert(std::abs(sums[k]-rate[k])<=1);
        assert(sum2==sums[2]);
    }
    // Mixed rates, independent actors, sign change, stock/desired turn path, level clear.
    world::beginSpinFrame(true);int sum=0;double elapsed=0;
    for(int i=0;i<1000;++i){float dt=1.f/(i%2?144:960);int x[3];world::beginSpinFrame(false);world::spinStep(rate,nullptr,x,dt);sum+=x[1];elapsed+=dt;}
    assert(std::abs(sum-15000*elapsed)<=1);
    world::beginSpinFrame(true);sum=0;elapsed=0;
    for(int i=0;i<600;++i){float dt=1.f/(i%2?60:720);int x[3];world::beginSpinFrame(false);world::spinStep(rate,nullptr,x,dt);sum+=x[1];elapsed+=dt;if(i%2)assert(x[1]==250);}
    assert(std::abs(sum-15000*elapsed)<=1);
    world::beginSpinFrame(true);int x[3];world::spinStep(rate,nullptr,x,1.f/720);assert(x[1]==20);
    rate[1]=-15000;world::spinStep(rate,nullptr,x,1.f/720);assert(x[1]==-20);
    *reinterpret_cast<unsigned*>(actor+744)=0x180000;world::spinStep(rate,nullptr,x,1.f/720);assert(x[0]==0 && x[1]==-20);
    assert(world::spins.find(rate)==world::spins.end());
    world::beginSpinFrame(true);assert(world::spins.empty());
}

static void checkWorld() {
    LevelTick table[30]{};
    table[29]=countTick;
    alignas(4) Byte world[56]{}, actors[3][360]{};
    Byte* list[]={actors[0],nullptr,actors[1]};
    *reinterpret_cast<Byte***>(world+48)=list;
    *reinterpret_cast<int*>(world+52)=3;
    auto pos=reinterpret_cast<float*>(actors[1]+336);
    pos[0]=-2640; pos[1]=-2776; pos[2]=306.500030517578125f;
    materialName=pageName;
    page=L"AutoLadder512";
    tickWorld(world,table,0);
    assert(pos[2]==306.500030517578125f && ticks==1);
    page=L"AutoLadder513";
    list[0]=actors[2];
    alignas(4) Byte pawn[1576]{};
    pawn[65]=1;
    *reinterpret_cast<float*>(pawn+1568)=16;
    *reinterpret_cast<float*>(pawn+1572)=32;
    originalStairs=sampleStair;
    auto base=actors[1];
    *reinterpret_cast<Byte**>(pawn+76)=base;
    *reinterpret_cast<Byte**>(base+68)=actors[2];
    *reinterpret_cast<float*>(pawn+1180)=.7f;
    auto contact=[&](int hz,float z,float distance,bool corrected) {
        Position normal{.61f,.41f,z};
        float time=distance/26;
        world::deckContact(pawn,base,normal,time,1.f/hz);
        assert(normal.z==(corrected?1:z) && std::abs(normal.x-(corrected?0.f:.61f))<1e-6f);
        assert(std::abs(time*26-(corrected?std::min(distance,2.4f):distance))<1e-6f);
    };
    contact(240,.68f,2,false);
    page=L"platform_water_sm";
    contact(60,.68f,2,false);
    contact(144,.68f,3,true);
    contact(240,.56f,1.5f,true);
    contact(240,.79f,2,false);
    contact(240,0,2,false);
    contact(240,.68f,8,false);
    // Real KWMover0 trace: the 0.495087 bevel evaded the 0.5 gate and
    // a geometric floor correction was magnified into reverse velocity.
    contact(60,.495087f,1.81f,false);
    contact(61,.495087f,1.81f,false); // ordinary 60 Hz jitter
    contact(65,.495087f,1.81f,false);
    contact(66,.495087f,1.81f,true);
    contact(144,.495087f,1.81f,true);
    contact(240,.490544f,1.65f,true);
    contact(720,.495087f,1.81f,true);
    contact(960,.495318f,1.65f,true);
    contact(720,.489f,1.81f,false); // genuine steep side remains native
    contact(720,.495087f,5.01f,false);
    *reinterpret_cast<Byte**>(pawn+76)=nullptr;
    contact(240,.68f,2,false);
    page=L"AutoLadder513";
    checkBlink();
    checkMongoRand();
    checkGeyser();
    world::dispatch=pawnDispatch;
    ticks=0;
    for(float dt:{-1.f,0.f,1e-9f}) world::beginPhysics(pawn,nullptr,dt,0);
    assert(!ticks);
    for(int fps : {30,60,144,150,240,334,600,2400,3333,3334,4000,4300,60}) {
        expectedDelta=1.f/fps;
        ticks=0;
        world::beginPhysics(pawn,nullptr,expectedDelta,0);
        assert(ticks==1);
        checkBrake(1.f/fps,0,7.8f,true);
        checkBrake(1.f/fps,-75,7.8f,fps<=60);
        checkBrake(1.f/fps,-75,1875.f/fps,false);
        for(auto hook:{fallingLanding,pushedLanding}) {
            checkLanding(hook,1.f/fps,.14f,fps==30);
            checkLanding(hook,1.f/fps,.20f,true);
        }
        ticks=0;
        float dt=1.0f/fps;
        expectedDelta=dt;
        for(int i=0;i<fps;++i) tickWorld(world,table,dt);
        assert(ticks==fps && pos[2]==258.500030517578125f);
        // D3D9 sets x87 to single precision; avoid rounding tiny probabilities out of 1-p.
        assert(std::abs(std::log1p(-blinkChance(dt))*fps-60*std::log(.995))<1e-5);
        for(float z:{16.f,-16.f,0.f}) {
            *reinterpret_cast<Position*>(pawn+336)={0,0,z};
            stairs(pawn,nullptr,pawn,{-240*dt,0,0},dt);
            float travel=z && fps>60 ? 4 : 240*dt;
            assert(std::abs(sample.x+travel)<1e-5 && sample.z==0);
        }
    }
    alignas(4) Byte scene[8]{},vp[148]{};
    *reinterpret_cast<Byte**>(scene+4)=vp;
    world::deproject=ray;
    *reinterpret_cast<int*>(vp+144)=1080;
    for(int w:{1440,1920,2560}) {
        *reinterpret_cast<int*>(vp+140)=w;
        for(float x:{-1.f,1.f}) {
            Position p;
            world::corner(scene,nullptr,&p,x,1,0,1);
            assert(p.y==1 && p.z==0 && (w==1440 ? p.x==x : p.x*x>1));
        }
    }
    assert(factory::alarm(7,10,1,0,-811) && !factory::alarm(7,30,1,0,-811));
    list[0]=actors[0];
    expectedDelta=0;
    tickWorld(world,table,0);
    assert(pos[2]==258.500030517578125f);
}

// Draw green, then red. Return whether red covers the center pixel.
static int redWins(scale::Device* d,float green,float red,float depthBias=0,DWORD compare=D3DCMP_LESSEQUAL,bool perspective=true) {
    auto v=d->lpVtbl;
    D3DMATRIX p{};
    for(int i=0;i<4;++i) p.m[i][i]=1;
    if(perspective) {
        p.m[2][2]=65536.f/65535; p.m[3][2]=-65536.f/65535; // UE2: near 1, far 65536
        p.m[2][3]=1; p.m[3][3]=0;
    }
    CHECK(v->BeginScene(d));
    CHECK(v->Clear(d,0,nullptr,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,0xff0000ff,1,0));
    CHECK(v->SetTransform(d,D3DTS_PROJECTION,&p));
    CHECK(v->SetRenderState(d,D3DRS_LIGHTING,FALSE));
    CHECK(v->SetRenderState(d,D3DRS_CULLMODE,D3DCULL_NONE));
    CHECK(v->SetFVF(d,D3DFVF_XYZ|D3DFVF_DIFFUSE));
    struct Vertex {float x,y,z; DWORD color;};
    auto quad=[&](float z,DWORD color) {
        float e=perspective ? z:1;
        Vertex q[]={{-e,-e,z,color},{-e,e,z,color},{e,-e,z,color},{e,e,z,color}};
        return v->DrawPrimitiveUP(d,D3DPT_TRIANGLESTRIP,2,q,sizeof *q);
    };
    CHECK(quad(green,0xff00ff00));
    CHECK(v->SetRenderState(d,D3DRS_ZFUNC,compare));
    DWORD bits;
    std::memcpy(&bits,&depthBias,sizeof bits);
    CHECK(v->SetRenderState(d,D3DRS_DEPTHBIAS,bits));
    CHECK(quad(red,0xffff0000));
    CHECK(v->SetRenderState(d,D3DRS_DEPTHBIAS,0));
    CHECK(v->SetRenderState(d,D3DRS_ZFUNC,D3DCMP_LESSEQUAL));
    CHECK(v->EndScene(d));
    scale::Target *bb=nullptr,*read=nullptr;
    CHECK(v->GetBackBuffer(d,0,0,D3DBACKBUFFER_TYPE_MONO,&bb));
    D3DSURFACE_DESC desc;
    CHECK(bb->lpVtbl->GetDesc(bb,&desc));
    CHECK(v->CreateOffscreenPlainSurface(d,desc.Width,desc.Height,desc.Format,D3DPOOL_SYSTEMMEM,&read,nullptr));
    CHECK(v->GetRenderTargetData(d,bb,read));
    D3DLOCKED_RECT data{};
    CHECK(read->lpVtbl->LockRect(read,&data,nullptr,D3DLOCK_READONLY));
    DWORD pixel=*reinterpret_cast<DWORD*>(static_cast<Byte*>(data.pBits)+desc.Height/2*data.Pitch+desc.Width/2*4)&0xffffff;
    CHECK(read->lpVtbl->UnlockRect(read));
    scale::drop(read); scale::drop(bb);
    assert(pixel==0xff0000 || pixel==0xff00); // neither quad may be clipped
    return pixel==0xff0000;
}
static void checkDepth(scale::Device* d) {
    assert(!redWins(d,1000,1010) && redWins(d,1010,1000));
    assert(redWins(d,1000,1010,0,D3DCMP_GREATER) && !redWins(d,1010,1000,0,D3DCMP_GREATEREQUAL));
    // One ZBIAS step moves a decal by about one unit at 1000.
    assert(redWins(d,1000,1000.5f,-1.f/((1<<20)-1)) && !redWins(d,1000,1002,-1.f/((1<<20)-1)));
    assert(redWins(d,1,0,0,D3DCMP_LESSEQUAL,false) && !redWins(d,0,1,0,D3DCMP_LESSEQUAL,false));
    assert(redWins(d,1,1,0,D3DCMP_EQUAL,false));
    int wrong=0;
    for(float z=2000;z<62000;z+=1500) wrong+=redWins(d,z,z+.25f);
    printf("Depth: %s format %d, %d of 40 surfaces 0.25 units apart sort wrongly\n",
           scale::reversed?"reversed":"original",scale::depthFormat,wrong);
    if(scale::reversed && scale::depthFormat==D3DFMT_D32F_LOCKABLE) {
        assert(!wrong);
        scale::Target* z=nullptr;
        D3DSURFACE_DESC desc{};
        assert(SUCCEEDED(d->lpVtbl->GetDepthStencilSurface(d,&z)) && SUCCEEDED(z->lpVtbl->GetDesc(z,&desc)));
        assert(desc.Format==D3DFMT_D24X8); // what the D3D8 wrapper sees
        scale::drop(z);
    }
}

static void checkTurns(const char* path) {
    auto engine=LoadLibraryExA(path,nullptr,DONT_RESOLVE_DLL_REFERENCES);
    auto b=reinterpret_cast<Byte*>(engine);
    assert(engine && world::install(b));
    using Turn=int (__thiscall *)(Byte*,int,int,int,float,int,float*);
    auto turn=reinterpret_cast<Turn>(b+0x17f640);
    alignas(4) Byte actor[764]{};
    *reinterpret_cast<DWORD*>(actor+744)=0x100000; // rotate to desired
    *reinterpret_cast<float*>(actor+760)=12;
    for(int hz:{60,240,960}) for(int sign:{-1,1}) {
        int angle=0,target=64*sign;
        float velocity=0;
        for(int i=0;i<2*hz && angle!=target;++i) {
            int next=short(turn(actor,angle,target,16384,1.f/hz,65536,&velocity));
            assert(sign*(next-angle)>=0 && sign*(target-next)>=0);
            angle=next;
        }
        assert(angle==target);
    }
    FreeLibrary(engine);
}

int main(int argc,char** argv) {
    checkDifficulty();
    if(argc==2) checkTurns(argv[1]);
    HWND window=CreateWindowA("STATIC","Scale test",WS_OVERLAPPEDWINDOW,0,0,640,480,
                              nullptr,nullptr,GetModuleHandleA(nullptr),nullptr);
    assert(window);
    hookScale(GetModuleHandleW(nullptr));
    auto api=Direct3DCreate9(D3D_SDK_VERSION);
    assert(api);
    D3DPRESENT_PARAMETERS p{};
    p.Windowed=TRUE;
    p.SwapEffect=D3DSWAPEFFECT_DISCARD;
    p.hDeviceWindow=window;
    p.BackBufferWidth=320;
    p.BackBufferHeight=240;
    p.BackBufferFormat=D3DFMT_X8R8G8B8;
    p.EnableAutoDepthStencil=TRUE;
    p.AutoDepthStencilFormat=D3DFMT_D16;
    scale::Device* d=nullptr;
    CHECK(api->lpVtbl->CreateDevice(api,0,D3DDEVTYPE_HAL,window,D3DCREATE_SOFTWARE_VERTEXPROCESSING,&p,&d));
    auto v=d->lpVtbl;
    assert(d==scale::device);
    D3DCAPS9 caps{};
    CHECK(api->lpVtbl->GetDeviceCaps(api,0,D3DDEVTYPE_HAL,&caps));
    assert(scale::limits.width==caps.MaxTextureWidth && scale::limits.height==caps.MaxTextureHeight);
    checkDepth(d);
    auto reset=[&](D3DFORMAT format) {
        p.AutoDepthStencilFormat=format;
        CHECK(v->Reset(d,&p));
        assert(scale::reversed==scale::reverseDepth && p.AutoDepthStencilFormat==format);
        checkDepth(d);
        return 0;
    };
    // Stencil must survive. Reset must switch cleanly between all choices.
    if(reset(D3DFMT_D24S8)) return 1;
    assert(scale::depthFormat!=D3DFMT_D32F_LOCKABLE);
    // Pretend the 32-bit, then both float formats are missing.
    auto formats=scale::floatFormats;
    formats[0]=D3DFMT_UNKNOWN;
    if(reset(D3DFMT_D24X8)) return 1;
    formats[1]=D3DFMT_UNKNOWN;
    if(reset(D3DFMT_D24X8)) return 1;
    assert(scale::depthFormat==D3DFMT_D24X8);
    formats[0]=D3DFMT_D32F_LOCKABLE; formats[1]=D3DFMT_D24FS8;
    scale::reverseDepth=false;
    if(reset(D3DFMT_D24X8)) return 1;
    scale::reverseDepth=true;
    if(reset(D3DFMT_D16)) return 1;
    scale::percent=200;
    checkDepth(d);
    scale::percent=100;
    checkDepth(d);
    checkSpin();
    checkWorld();
    checkMenu();
    FontRow rows[3]{};
    rows[0].width=256; rows[1].width=42;
    rows[0].total=rows[1].total=298;
    rows[2].hash=1;
    FontPage atlas{nullptr,rows,3,3};
    FontCache cache{&atlas,1};
    assert(cachedText(&cache,nullptr,0,nullptr));
    assert(rows[0].used && rows[1].used && !rows[2].used);
    atlas.count=1;
    assert(!cachedText(&cache,nullptr,0,nullptr));
    const wchar_t* commands[255]{};
    auto read=[&](int i){return commands[i] ? commands[i] : L"";};
    auto write=[&](int i,const wchar_t* s){commands[i]=s;};
    write(VK_CONTROL,L"Jump"); write(VK_SPACE,bindings::skip);
    write(VK_RETURN,L"Use | Fire");
    bindings::defaults(read,write);
    assert(!wcscmp(read(VK_CONTROL),bindings::potion) && !wcscmp(read(VK_SPACE),L"Jump"));
    assert(!wcscmp(read('E'),L"Fire") && !wcscmp(read(VK_RETURN),L"Use"));
    write('E',L"Jump"); write(VK_SPACE,L"Fire");
    bindings::defaults(read,write);
    assert(!wcscmp(read('E'),L"Jump") && !wcscmp(read(VK_SPACE),L"Fire"));
    assert(tutorial::bound(L"Use | Fire",L"Fire") && !tutorial::bound(L"AltFire",L"Fire"));
    assert(tutorial::matches(L"Axis aArrowUp SpeedBase=0.7 Invert=-1",L"MoveBackward"));
    assert(!tutorial::matches(L"Axis aArrowUp SpeedBase=0.7 Invert=-1",L"MoveForward"));
    assert(tutorial::matches(L"Axis aArrowRight SpeedBase=0.9 Invert=1",L"Turn"));
    language::text.selected=1;
    typeface.select(1);
    language::loadFont();
    assert(language::ink);
    auto dc=CreateCompatibleDC(nullptr);
    auto face=language::createFont(-24,0,0,0,0,0,0,0,DEFAULT_CHARSET,0,0,0,0,nullptr);
    auto prev=SelectObject(dc,face);
    wchar_t family[32];
    assert(GetTextFaceW(dc,32,family) && !wcscmp(family,L"Book Ink"));
    for(wchar_t c=0x400;c<0x460;c++) if(c==0x401 || c==0x451 || (c>=0x410 && c<=0x44f)) {
        WORD index;
        assert(GetGlyphIndicesW(dc,&c,1,&index,GGI_MARK_NONEXISTING_GLYPHS)==1 && index && index!=0xffff);
    }
    SelectObject(dc,prev);
    DeleteObject(face);
    DeleteDC(dc);
    language::packs[0].strings[0].emplace(L"menuitems_149",L"Shrek Rescues Donkey");
    language::packs[1].strings[0].emplace(L"menuitems_149",L"Шрек спасает Осла");
    auto en=L"15:16   12/27/2026   Shrek Rescues Donkey";
    auto ru=L"15:16   12/27/2026   Шрек спасает Осла";
    assert(!wcscmp(language::translated(en),ru));
    assert(!wcscmp(language::translated(ru),ru));
    auto other=L"15:16   12/27/2026   Bonus";
    assert(!wcscmp(language::translated(other),other));
    language::packs[1].strings[0].emplace(L"menuitems_87",L"УДАЛИТЬ СОХРАНЕННУЮ ИГРУ");
    for(int slot=1;slot<=6;++slot) {
        auto original=L"TO DELETE SAVED GAME "+std::to_wstring(slot)+L"?";
        auto expected=L"УДАЛИТЬ СОХРАНЕННУЮ ИГРУ "+std::to_wstring(slot)+L"?";
        assert(std::wstring(language::translated(original.c_str()))==expected);
    }
    assert(!wcscmp(language::translated(L"TO DELETE SAVED GAME  12?"),L"УДАЛИТЬ СОХРАНЕННУЮ ИГРУ  12?"));
    for(auto invalid:{L"TO DELETE SAVED GAME?",L"TO DELETE SAVED GAME X?",L"TO DELETE SAVED GAME 5",L"TO DELETE SAVED GAME 5? extra"})
        assert(!wcscmp(language::translated(invalid),invalid));
    printf("Numbered delete-save prompt Russian and safe suffix tests passed\n");
    language::text.pack().menu.emplace(L"Right Mouse",L"Правая кнопка мыши");
    language::text.pack().menu.emplace(L"Space",L"Пробел");
    assert(!wcscmp(language::translated(L"Right Mouse or Space"),L"Правая кнопка мыши или Пробел"));
    language::text.selected=0;
    assert(!wcscmp(language::translated(L"Right Mouse or Space"),L"Right Mouse or Space"));
    assert(!wcscmp(language::translated(L"TO DELETE SAVED GAME 5?"),L"TO DELETE SAVED GAME 5?"));
    assert(!wcscmp(language::translated(ru),en));
    float a=4,b=20,u=32,vEnd=64;
    clipGlyph(a,b,u,vEnd,6,18,true);
    assert(a==6 && b==18 && u==36 && vEnd==60);
    a=0; b=64; u=0; vEnd=16;
    clipGlyph(a,b,u,vEnd,0,64,true);
    assert(u==.5f && vEnd==15.5f);
    page=L"SHBigInkFont_PageA_New";
    Tile ink{10,0,40,54,204,85,219,112,0,nullptr,0};
    alignInk(ink);
    assert(ink.x==10 && ink.right==40 && ink.u==205 && ink.u2==220);
    page=L"Texture1";
    alignInk(ink);
    assert(ink.u==205 && ink.u2==220);
    copyFrame=moviePixels;
    DWORD movieSize[]={80,60};
    Surface movieTarget{};
    movieTarget.width=320; movieTarget.height=240;
    assert(blitMovie(movieSize,&movieTarget) && scale::video);
    auto cached=scale::video;
    assert(blitMovie(movieSize,&movieTarget) && scale::video==cached);
    CHECK(v->Reset(d,&p));
    assert(!scale::video);
    auto hardware=scale::limits;
    scale::limits={640,480};
    scale::percent=400;
    CHECK(v->BeginScene(d));
    assert(scale::percent==200 && scale::bound && scale::large.Width==640);
    CHECK(v->EndScene(d));
    scale::limits.height=299;
    CHECK(v->BeginScene(d));
    assert(scale::percent==100 && !scale::bound && !scale::color);
    CHECK(v->EndScene(d));
    scale::load();
    assert(scale::percent==100);
    DeleteFileW(settings);
    settings[0]=0;
    scale::limits=hardware;

    for(int factor:{100,200,400}) {
        scale::percent=factor;
        scale::sharpness=100;
        CHECK(v->BeginScene(d));
        CHECK(v->Clear(d,0,nullptr,D3DCLEAR_TARGET,0xff606060,1,0));
        D3DRECT right{160,0,320,240};
        CHECK(v->Clear(d,1,&right,D3DCLEAR_TARGET,0xffa0a0a0,1,0));
        CHECK(v->SetRenderState(d,D3DRS_COLORWRITEENABLE,1));
        CHECK(v->EndScene(d));
        DWORD mask;
        CHECK(v->GetRenderState(d,D3DRS_COLORWRITEENABLE,&mask));
        assert(mask==1 && scale::sharpness==100);
        CHECK(v->SetRenderState(d,D3DRS_COLORWRITEENABLE,15));
        scale::Target *bb=nullptr,*read=nullptr;
        CHECK(v->GetBackBuffer(d,0,0,D3DBACKBUFFER_TYPE_MONO,&bb));
        CHECK(v->CreateOffscreenPlainSurface(d,320,240,p.BackBufferFormat,D3DPOOL_SYSTEMMEM,&read,nullptr));
        CHECK(v->GetRenderTargetData(d,bb,read));
        D3DLOCKED_RECT data{};
        CHECK(read->lpVtbl->LockRect(read,&data,nullptr,D3DLOCK_READONLY));
        auto row=static_cast<Byte*>(data.pBits)+120*data.Pitch;
        assert(row[0]==96 && row[319*4]==160);
        int delta=factor==100 ? 0 : 9;
        assert(std::abs(row[159*4]-(96-delta))<=1 && std::abs(row[160*4]-(160+delta))<=1);
        CHECK(read->lpVtbl->UnlockRect(read));
        scale::drop(read); scale::drop(bb);
    }
    CHECK(v->Reset(d,&p));
    assert(!scale::resolved && !scale::sharpenShader);
    scale::sharpness=0;

    for(int factor : {100,125,150,175,200,225,250,275,300,325,350,375,350,100,400,
                      125,175,200,275,400,125,175,200,400}) {
        scale::percent=factor;
        CHECK(v->BeginScene(d));
        assert(scale::bound==(factor!=100));
        assert(bool(scale::intermediate)==(factor>200));
        D3DVIEWPORT9 vp{0,0,p.BackBufferWidth,p.BackBufferHeight,0,1}, actual{};
        CHECK(v->SetViewport(d,&vp));
        CHECK(scale::original.GetViewport(d,&actual));
        assert(actual.Width==scale::pixels(vp.Width) && actual.Height==scale::pixels(vp.Height));
        CHECK(v->GetViewport(d,&actual));
        assert(actual.Width==vp.Width && actual.Height==vp.Height);
        if(factor==200) {
            scale::Target *bb=nullptr,*z=nullptr,*small=nullptr;
            CHECK(v->GetRenderTarget(d,0,&bb));
            CHECK(v->GetDepthStencilSurface(d,&z));
            assert(bb==scale::back && z==scale::z);
            CHECK(v->CreateRenderTarget(d,64,64,p.BackBufferFormat,D3DMULTISAMPLE_NONE,0,FALSE,&small,nullptr));
            CHECK(v->SetDepthStencilSurface(d,nullptr));
            CHECK(v->SetRenderTarget(d,0,small));
            D3DVIEWPORT9 sub{0,0,64,64,0,1};
            CHECK(v->SetViewport(d,&sub));
            CHECK(scale::original.GetViewport(d,&actual));
            assert(actual.Width==64 && !scale::bound);
            CHECK(v->SetRenderTarget(d,0,bb));
            CHECK(v->SetDepthStencilSurface(d,z));
            CHECK(scale::original.GetViewport(d,&actual));
            assert(actual.Width==2*vp.Width && scale::bound);
            scale::drop(small); scale::drop(z); scale::drop(bb);
        }
        CHECK(v->Clear(d,0,nullptr,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,0xff000000,1,0));
        D3DRECT one{0,0,1,1};
        CHECK(scale::original.Clear(d,1,&one,D3DCLEAR_TARGET,0xffffffff,1,0));
        D3DRECT edge{LONG(vp.Width-1),LONG(vp.Height-1),LONG(vp.Width),LONG(vp.Height)};
        CHECK(v->Clear(d,1,&edge,D3DCLEAR_TARGET,0xffffffff,1,0));
        CHECK(v->EndScene(d));
        if(factor!=100) {
            assert(scale::color && scale::depth);
            v->AddRef(d);
            v->Release(d);
            assert(scale::color && scale::depth);
        }
        scale::Target *bb=nullptr,*read=nullptr;
        CHECK(v->GetBackBuffer(d,0,0,D3DBACKBUFFER_TYPE_MONO,&bb));
        CHECK(v->CreateOffscreenPlainSurface(d,vp.Width,vp.Height,p.BackBufferFormat,D3DPOOL_SYSTEMMEM,&read,nullptr));
        CHECK(v->GetRenderTargetData(d,bb,read));
        D3DLOCKED_RECT data{};
        CHECK(read->lpVtbl->LockRect(read,&data,nullptr,D3DLOCK_READONLY));
        auto bytes=static_cast<Byte*>(data.pBits);
        printf("%d%% %lux%lu: first pixel %u\n",factor,vp.Width,vp.Height,*bytes);
        if(factor>200) {
            double weight=1.5-factor/400.0;
            assert(std::abs(*bytes-255*weight*weight/4)<3);
        }
        if(factor==200) assert(*bytes>=62 && *bytes<=66);
        if(factor==125) assert(*bytes>=192 && *bytes<=198);
        if(factor==175) assert(*bytes>=97 && *bytes<=103);
        if(factor==150) assert(*bytes>=140 && *bytes<=146);
        if(factor==100) assert(*bytes==255);
        assert(bytes[(vp.Height-1)*data.Pitch+(vp.Width-1)*4]>0);
        CHECK(read->lpVtbl->UnlockRect(read));
        scale::drop(read); scale::drop(bb);
        if(factor==400 && vp.Width<1920) {
            p.BackBufferWidth=vp.Width==320 ? 427 : 1920;
            if(p.BackBufferWidth==1920) p.BackBufferHeight=1080;
            CHECK(v->Reset(d,&p));
            assert(!scale::color && !scale::depth && !scale::intermediate);
        }
    }
    scale::sharpness=50;
    CHECK(v->BeginScene(d));
    CHECK(v->EndScene(d));
    assert(scale::resolved && scale::sharpenShader);
    assert(!v->Release(d));
    api->lpVtbl->Release(api);
    DestroyWindow(window);
}

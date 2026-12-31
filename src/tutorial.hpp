#pragma once
namespace tutorial {
using Text=const wchar_t*;
using Localize=Text (__cdecl *)(Text,Text,Text,Text,int);
Localize original;
constexpr Text keysIntro[]={L"SkipIntroMovies",L"SkipBookIntro",L"SkipPussPauses"};
bool skip[3]; // only the last one defaults to On
// UGameEngine::Init only reads DefaultLocalMap here when no map was specified.
Text __fastcall startupMap(const FStringView* map) {
    auto name=map->size?map->data:L"";
    return !_wcsicmp(name,L"SH2_Preamble.unr")?L"Book_FrontEnd.unr":name;
}
constexpr Text quickFade=L"FadeIn Time=0.2";
Text bookLine(Text section,Text id,Text package,Text lang,int optional) {
    if(!_wcsicmp(section,L"Sequence_0") && !wcscmp(id,L"line_3")) return quickFade;
    // Reuse the stock page turn and missing-line sentinel. An empty string
    // is an invalid action, not the end of a KnowWonder sequence.
    if(!_wcsnicmp(id,L"line_",5)) {
        unsigned i=wcstoul(id+5,nullptr,10);
        if(!_wcsicmp(section,L"Sequence_1")) {
            if(i==1) return L"TargetFlyTo Menu_Target3";
            if(i==2) return L"FlyTo Menu_Cam3";
            if(i==3) return L"Sleep 1.0";
            if(i>=4) i+=6;
        } else if(!_wcsicmp(section,L"Sequence_2") && i>=1) {
            if(i==1) return L"PlayAnim OpenedStatic Loop Tween=0";
            i+=4;
        } else return original(section,id,package,lang,optional);
        wchar_t key[24];
        swprintf(key,24,L"line_%u",i);
        return original(section,key,package,lang,optional);
    }
    return original(section,id,package,lang,optional);
}

// GameMenu never sends CutEnd. Put the manual route after that wait so the
// normal camera path is untouched. Both routes cue the same stock page turn.
constexpr unsigned manualStart=12;
Text manualCamera(Text section,Text id,Text package,Text lang,int optional) {
    unsigned i=wcstoul(id+5,nullptr,10);
    if(i<manualStart) return original(section,id,package,lang,optional);
    if(i==manualStart) return quickFade;
    wchar_t key[24];
    swprintf(key,24,L"line_%u",i-manualStart);
    return bookLine(section,key,package,lang,optional);
}

// ShrekController ignores Escape on Book_FrontEnd, while KWCutScene.ForceFinish
// would bypass WaitForAnim and skip straight through the menu's page turn.
bool skipBook() {
    if(skip[1] || !findObject) return false;
    auto find=[](Text path){ return static_cast<Byte*>(findObject(nullptr,nullptr,path,0)); };
    auto scene=camera::activeScene();
    if(!scene) return false;
    auto offset=[](Byte* property){ return *reinterpret_cast<int*>(property+76); };
    auto file=find(L"KWGame.KWCutScene.ScriptFileName");
    if(!file) return false;
    auto& name=*reinterpret_cast<FStringView*>(scene+offset(file));
    if(!name.size || _wcsicmp(name.data,L"GameMenu")) return false;

    auto controllers=find(L"KWGame.KWCutScene.CutControllers");
    auto type=find(L"KWGame.KWCutControllerII");
    auto actions=find(L"KWGame.KWCutController.Actions");
    auto index=find(L"KWGame.KWCutController.ActionNum");
    auto current=find(L"KWGame.KWCutControllerII.CurrentAction");
    auto finished=find(L"KWGame.KWScriptedAction.bFinished");
    if(!controllers || !type || !actions || !index || !current || !finished) return false;
    struct Objects { Byte** data; int size,capacity; };
    auto& tracks=*reinterpret_cast<Objects*>(scene+offset(controllers));
    if(tracks.size!=4) return false;
    auto camera=tracks.data[1],book=tracks.data[2];
    auto ready=[&](Byte* track,int count) {
        return track && *reinterpret_cast<Byte**>(track+36)==type &&
               reinterpret_cast<Objects*>(track+offset(actions))->size==count &&
               *reinterpret_cast<Byte**>(track+offset(current));
    };
    if(!ready(camera,manualStart+6) || !ready(book,14)) return false;

    // KWCutControllerII.Scripting calls ActionFinished then increments ActionNum.
    // Finish just the two current waits, not the rest of either sequence.
    auto line=[&](Byte* track)->int& { return *reinterpret_cast<int*>(track+offset(index)); };
    if(line(camera)>=int(manualStart)-1 || line(book)>6) return false;
    auto resume=[&](Byte* track,int next) {
        auto action=*reinterpret_cast<Byte**>(track+offset(current));
        line(track)=next-1;
        *reinterpret_cast<DWORD*>(action+offset(finished))|=*reinterpret_cast<DWORD*>(finished+112);
    };
    resume(camera,manualStart);
    if(line(book)<5) resume(book,5); // OpenedStatic, then WaitForCue 1ndPageTurn
    return true;
}

// Only these stock scripts supply every cue they wait for. GameMenu and
// Credits hold their tracks open for the GUI, as may custom cutscenes.
bool skippable(Text package) {
    constexpr wchar_t prefix[]=L"Cutscenes\\";
    if(_wcsnicmp(package,prefix,std::size(prefix)-1)) return false;
    constexpr Text scenes[]={
        L"BeanStalkBonus_Intro",L"CastleS_Intro",L"FGM_Donkey_DeadlyGas",
        L"Hunt_ShowOldTreeFall",L"PIBAmbushIntro",
        L"PrisDonkey_FatKnightIntro",L"PrisDonkey_FatNightEndLevel",
        L"PrisPIB_FatKnightIntro",L"PrisPIB_FatKnightEndLevel",L"PrisPIB_WaterRise",
        L"PrisShrek_EscapePart3",L"PrisShrek_FatKnightIntro",L"PrisShrek_MongoIntro"
    };
    for(auto scene:scenes)
        if(!_wcsicmp(package+std::size(prefix)-1,scene)) return true;
    return false;
}

// Repair only the affected forced action; leave cues and OnExit to the game.
void repairSkippedAction() {
    auto scene=camera::activeScene();
    if(!scene) return;
    auto find=[](Text path){ return static_cast<Byte*>(findObject(nullptr,nullptr,path,0)); };
    auto offset=[](Byte* prop){return *reinterpret_cast<int*>(prop+76);};
    static auto file=find(L"KWGame.KWCutScene.ScriptFileName");
    if(!file) return;
    auto& name=*reinterpret_cast<FStringView*>(scene+offset(file));
    if(!name.size) return;
    bool ambush=!_wcsicmp(name.data,L"PIBAmbushIntro");
    bool mongo=!_wcsicmp(name.data,L"PrisShrek_MongoIntro");
    if(!ambush && !mongo && _wcsicmp(name.data,L"FGM_Donkey_DeadlyGas")) return;

    static auto controllers=find(L"KWGame.KWCutScene.CutControllers");
    static auto type=find(L"KWGame.KWCutControllerII");
    static auto force=find(L"KWGame.KWCutController.bDoForceFinish");
    static auto current=find(L"KWGame.KWCutControllerII.CurrentAction");
    static auto finished=find(L"KWGame.KWScriptedAction.bFinished");
    static auto tick=find(L"KWGame.KWScriptedAction.bRequiresTick");
    static auto index=find(L"KWGame.KWCutController.ActionNum");
    if(!controllers || !type || !force || !current || !finished || !tick || !index) return;
    struct Objects { Byte** data; int size,capacity; };
    auto& tracks=*reinterpret_cast<Objects*>(scene+offset(controllers));
    // BossPib: Face Shrek. Donkey: TurnTo DeadlyGas_DonkeyLoc4, not GasSpray.
    int slot=ambush?5:2;
    if(tracks.size<=slot) return;
    auto track=tracks.data[slot];
    if(!track || *reinterpret_cast<Byte**>(track+36)!=type ||
       !(*reinterpret_cast<DWORD*>(track+offset(force)) & *reinterpret_cast<DWORD*>(force+112))) return;
    int line=*reinterpret_cast<int*>(track+offset(index));
    if(mongo) {
        // ForceFinish skips the landing delay after Teleport. RunTo starts
        // with the prison's fall origin, over 1,000 units below the courtyard.
        if(line<7 || line>11) return;
        static auto pawn=find(L"Engine.Controller.Pawn");
        static auto origin=find(L"ShGame.ShHeroPawn.FallOrginLocation");
        auto shrek=find(L"ShGame.ShrekHuman");
        if(!pawn || !origin || !shrek) return;
        auto hero=*reinterpret_cast<Byte**>(track+offset(pawn));
        if(hero && *reinterpret_cast<Byte**>(hero+36)==shrek)
            reinterpret_cast<Position*>(hero+offset(origin))->z=reinterpret_cast<Position*>(hero+336)->z;
        return;
    }
    if(line!=(ambush?3:10)) return;
    auto action=*reinterpret_cast<Byte**>(track+offset(current));
    // Travel can unload and recreate these script classes at new addresses.
    auto expected=find(ambush?L"KWGame.KWACTION_Face":L"KWGame.KWAction_TurnTo");
    if(!action || !expected || *reinterpret_cast<Byte**>(action+36)!=expected) return;
    // TurnTo.OnTick would overwrite bFinished before Scripting reads it.
    *reinterpret_cast<DWORD*>(action+offset(tick))&=~*reinterpret_cast<DWORD*>(tick+112);
    *reinterpret_cast<DWORD*>(action+offset(finished))|=*reinterpret_cast<DWORD*>(finished+112);
}

Text lookup(Text section,Text id,Text package,Text lang,int optional) {
    if(!_wcsicmp(package,L"HpMenu") && !_wcsicmp(id,L"menuitems_S2W"))
        return L"POTION MENU";
    if(!_wcsicmp(package,L"HpMenu") && !_wcsicmp(id,L"menuitems_S2C"))
        return L"CONSOLE";
    if(!_wcsicmp(package,L"Cutscenes\\GameMenu")) {
        // KW blends channels separately from the skeletal tween. Do not
        // crossfade back through the title while handing off the final page.
        if(!_wcsicmp(section,L"Sequence_2")) {
            if(!wcscmp(id,skip[1]?L"line_4":L"line_8")) return L"PlayAnim Page1Turn Rate=0.5 HoldLastFrame=True";
            if(!wcscmp(id,skip[1]?L"line_6":L"line_10")) return L"PlayAnim Page1turnedStatic Loop Tween=0";
            if(!skip[1] && !wcscmp(id,L"line_5")) return L"PlayAnim OpenedStatic Loop Tween=0";
        }
        if(skip[1]) return bookLine(section,id,package,lang,optional);
        if(!_wcsicmp(section,L"Sequence_1") && !_wcsnicmp(id,L"line_",5))
            return manualCamera(section,id,package,lang,optional);
    }
    // Skipping removes the camera flight delay, but not Donkey's run.
    // Keep the original gas trigger behind both the flight and his last turn.
    if(!_wcsicmp(package,L"Cutscenes\\FGM_Donkey_DeadlyGas") && !_wcsnicmp(id,L"line_",5)) {
        bool camera=!_wcsicmp(section,L"Sequence_1");
        if(camera || !_wcsicmp(section,L"Sequence_2")) {
            int n=_wtoi(id+5),insert=camera?6:11;
            if(n==insert) return camera?L"WaitForCue DonkeyClear":L"Cue DonkeyClear";
            if(n>insert) {
                wchar_t key[24];
                swprintf(key,std::size(key),L"line_%d",n-1);
                return original(section,key,package,lang,optional);
            }
        }
    }
    auto line=original(section,id,package,lang,optional);
    // LoadProperties stops at "<?", not a blank directive. Keep subsequent
    // properties and let the stock ForceFinish run triggers and ONEXIT.
    if(!_wcsicmp(section,L"CutScene") && !_wcsicmp(id,L"line_0") &&
       line && !_wcsicmp(line,L"NoBypass") && skippable(package)) return L"";
    return !_wcsicmp(section,L"All") ? language::localized(package,id,line) : line;
}

// UE stores compound bindings such as "Use | Fire". Match a whole command.
bool bound(Text commands,Text action) {
    size_t n=wcslen(action);
    for(auto p=commands;p;) {
        p+=wcsspn(p,L" \t");
        if(!_wcsnicmp(p,action,n) && (!p[n] || p[n]==' ' || p[n]=='|' || p[n]=='\t')) return true;
        p=wcschr(p,L'|');
        if(p) ++p;
    }
    return false;
}
Text keyName(int key,Text lang) {
    wchar_t id[32];
    swprintf(id,32,L"Localized_kn_%04d",key);
    return language::translated(lookup(L"All",id,L"HpMenu",lang,1));
}
bool matches(Text command,Text action) {
    if(!wcscmp(action,L"Move"))
        return bound(command,L"MoveForward") || bound(command,L"StrafeLeft") ||
               bound(command,L"MoveBackward") || bound(command,L"StrafeRight") ||
               bound(command,L"Axis aArrowRight") || bound(command,L"Axis aArrowUp");
    if(!wcscmp(action,L"Shimmy"))
        return bound(command,L"StrafeLeft") || bound(command,L"StrafeRight") || matches(command,L"Turn");
    if(!wcscmp(action,L"Turn"))
        return bound(command,L"TurnLeft") || bound(command,L"TurnRight") || bound(command,L"Axis aArrowRight");
    if(bound(command,L"Axis aArrowUp"))
        return !wcscmp(action,wcsstr(command,L"Invert=-1")?L"MoveBackward":L"MoveForward");
    return bound(command,action);
}
std::wstring keyboardKeys(Byte* input,Text action,Text lang) {
    std::wstring result=L"(";
    bool skip=!wcscmp(action,L"Skip");
    for(int key=1;key<255;++key) {
        auto command=bindings::command(input,key);
        if(skip) {
            if(key!=VK_ESCAPE && key!=VK_SPACE) continue;
        } else if(!*command || !matches(command,action)) continue;
        if(result.size()>1) result+=L" / ";
        result+=keyName(key,lang);
    }
    if(result.size()==1) result+=language::translated(lookup(L"All",L"menuitems_168",L"HpMenu",lang,1));
    CharUpperBuffW(result.data(),DWORD(result.size()));
    result+=L')';
    return result;
}

// Scripted subtitles copy the localized text before splitting it into rows.
// Match only labels actually emitted, including before a Sony pad connects.
struct Legend {
    std::wstring emitted,keyboard,controller;
    pad::Sony model;
};
std::map<std::wstring,Legend> legends;
std::wstring keys(Byte* input,Text action,Text lang) {
    auto& l=legends[action];
    l.keyboard=keyboardKeys(input,action,lang);
    l.model=pad::sony;
    l.controller=L"("+pad::prompt(action)+L")";
    l.emitted=pad::active ? l.controller : l.keyboard;
    return l.emitted;
}
Text live(Text row) {
    if(!row || legends.empty() || !wcschr(row,L'(')) return row;
    static std::wstring updated;
    bool changed=false;
    for(auto& entry:legends) {
        auto& l=entry.second;
        if(pad::active && l.model!=pad::sony) {
            l.model=pad::sony;
            l.controller=L"("+pad::prompt(entry.first.c_str())+L")";
        }
        auto& old=l.emitted;
        auto& now=pad::active ? l.controller : l.keyboard;
        if(old==now || !wcsstr(row,old.c_str())) continue;
        if(!changed) updated=row;
        changed=true;
        for(auto pos=updated.find(old);pos!=std::wstring::npos;pos=updated.find(old,pos+now.size()))
            updated.replace(pos,old.size(),now);
    }
    return changed ? updated.c_str() : row;
}

// Keep the speaker's expression tag and sentence. Other translations use the
// same dialogue IDs, even when the key is inflected or embedded in prose.
Text __cdecl localize(Text section,Text id,Text package,Text lang,int optional) {
    auto line=lookup(section,id,package,lang,optional);
    if(!display::viewportPtr || !line || !*line || _wcsicmp(section,L"All")) return line;
    auto input=*reinterpret_cast<Byte**>(display::viewportPtr+0x70);
    if(!input) return line;
    bool menu=!_wcsicmp(package,L"HpMenu");
    if(!menu && _wcsicmp(package,L"HpDialog") && _wcsicmp(package,L"BumpDialog")) return line;
    auto is=[&](Text name){ return !_wcsicmp(id,name); };
    Text action=nullptr;
    if(menu) {
        if(is(L"Controls_0001") || is(L"Controls_0003")) action=L"Jump";
        else if(is(L"Controls_0007")) action=L"EscHandler";
        else if(is(L"SkipCS_0003")) action=L"Skip";
        else if(is(L"Options_0059")) action=L"Move";
        else if(is(L"Options_0062")) action=L"Turn";
        else if(is(L"Options_0060")) action=L"MoveForward";
        else if(is(L"Options_0061")) action=L"MoveBackward";
        else if(is(L"Options_0063")) action=L"StrafeLeft";
        else if(is(L"Options_0064")) action=L"StrafeRight";
    } else if(is(L"pc_dnk_SwampMove_6") || is(L"pc_dnk_SwampMove_10") || is(L"pc_dnk_SwampMove_14") ||
              is(L"pc_dnk_SwampBouncy_2a") || is(L"pc_dnk_SwampIntro3_67") || is(L"pc_dnk_SwampIntro3_69")) action=L"Jump";
    else if(is(L"pc_dnk_SwampMove_18") || is(L"pc_dnk_SwampMove_22") || is(L"pc_dnk_SwampPunch_2") ||
            is(L"pc_dnk_SwampPunch_6") || is(L"pc_dnk_SwampPoster2_10") || is(L"pc_dnk_bumpline_2181") ||
            is(L"pc_dnk_bumpline_95") || is(L"pc_dnk_bumpline_99") || is(L"pc_dnk_bumpline_327") ||
            is(L"pc_dnk_bumpline_642") || is(L"pc_dnk_bumpline_1403") || is(L"pc_dnk_bumpline_1404")) action=L"Fire";
    else if(is(L"pc_dnk_SwampPoster2_20")) action=L"EscHandler";
    else if(is(L"pc_dnk_SwampMove_3")) action=L"Move";
    else if(is(L"pc_dnk_SwampJShimmy_6")) action=L"Shimmy";
    else if(is(L"pc_dnk_SwampJShimmy_8") || is(L"pc_dnk_bumpline_2196")) action=L"MoveBackward";
    else if(is(L"pc_dnk_IntroJumpAtack_2") || is(L"pc_dnk_CarHijack_84") || is(L"pc_dnk_PickUpWheel_2") ||
            is(L"pc_dnk_pumpkinTut_4") || is(L"pc_dnk_bumpline_1548") || is(L"pc_fin_bumpline_1993") ||
            is(L"pc_fin_bumpline_2805") || is(L"pc_shk_bumpline_1909") || is(L"pc_shk_bumpline_2855") ||
            is(L"pc_pib_bumpline_1562") || is(L"pc_pib_bumpline_1563") || is(L"pc_pib_bumpline_1564") ||
            is(L"pc_pib_bumpline_2383") || is(L"pc_pib_bumpline_2384")) action=L"Fire";
    else if(is(L"pc_bgy_bumpline_3284") || is(L"pc_guy_bumpline_2841") || is(L"pc_guy_bumpline_3057") ||
            is(L"pc_sgy_bumpline_3218") || is(L"pc_sgy_bumpline_3317") || is(L"pc_tgy_bumpline_3174") ||
            is(L"pc_tgy_bumpline_3316")) action=bindings::potion;
    if(!action) return line;
    // execLocalize copies the return into its FString immediately.
    static std::wstring text;
    text=line;
    auto label=keys(input,action,lang);
    bool changed=false;
    auto replace=[&](Text phrase,const std::wstring& value) {
        size_t n=wcslen(phrase);
        if(!n) return;
        for(size_t i=0;i+n<=text.size();) {
            if(_wcsnicmp(text.data()+i,phrase,n)) { ++i; continue; }
            text.replace(i,n,value);
            i+=value.size(); changed=true;
        }
    };
    if(!wcscmp(action,L"Jump")) {
        for(Text phrase:{L"your right mouse button - or your control key -",L"the control key or your right mouse button",
                         L"Control key or Right Mouse Button",L"правой кнопкой мыши или нажать [Ctrl]",
                         L"клавишу [Ctrl] или щелкни правой кнопкой мыши",L"[Ctrl] или правую кнопку мыши",
                         L"your right mouse button",L"the right mouse button",L"правой кнопкой мыши"}) replace(phrase,label);
    } else if(!wcscmp(action,L"Fire")) {
        for(Text phrase:{L"your left mouse button",L"the left mouse button",L"левой кнопкой мыши",
                         L"левую кнопку мыши",L"левой кнопкой мышки"}) replace(phrase,label);
        if(is(L"pc_dnk_IntroJumpAtack_2")) replace(L"левую, чтобы я лягнул",label+L", чтобы я лягнул");
        if(is(L"pc_dnk_bumpline_1404")) replace(L"кнопкой мыши",label);
    } else if(!wcscmp(action,L"Skip")) {
        replace(L"[Enter]",label); replace(L"Enter",label);
    } else if(!wcscmp(action,L"Move")) {
        replace(L"the arrow keys",label); replace(L"клавиши со стрелками",label);
    } else if(!wcscmp(action,L"Turn") || !wcscmp(action,L"Shimmy")) {
        for(Text phrase:{L"your left and right arrows",L"the left and right arrows",L"стрелками влево и вправо",
                         L"клавиши стрелок влево и вправо"}) replace(phrase,label);
    } else if(!wcscmp(action,bindings::potion)) {
        replace(L"your space bar",label); replace(L"пробел",label);
    } else if(!wcscmp(action,L"EscHandler")) {
        replace(L"the escape button on your keyboard",label); replace(L"[Esc]",label); replace(L"Press Escape",L"Press "+label);
    } else {
        for(Text phrase:{L"the Up Arrow or W Key",L"the Down Arrow or S Key",L"the A Key",L"the D Key",
                         L"стрелку вверх или клавишу [W]",L"стрелку вниз или клавишу [S]",L"клавишу [A]",L"клавишу [D]",
                         L"the down arrow",L"стрелку вниз"}) replace(phrase,label);
    }
    // Unrecognized translations may already use their own key table tokens.
    if(!changed) {
        if(!wcscmp(action,L"Jump")) {
            replace(keyName(VK_RBUTTON,lang),label);
            if(!changed) replace(L"[Ctrl]",label);
        } else if(!wcscmp(action,L"Fire")) replace(keyName(VK_LBUTTON,lang),label);
        else if(!wcscmp(action,bindings::potion)) replace(keyName(VK_SPACE,lang),label);
    }
    if(!changed) text+=L" "+label;
    if(is(L"pc_dnk_SwampIntro3_67") || is(L"pc_dnk_SwampIntro3_69")) {
        auto forward=keys(input,L"MoveForward",lang);
        changed=false;
        replace(L"forward on your arrow key",forward); replace(L"стрелку вперед",forward);
        if(!changed) text+=L" "+forward;
    }
    if(is(L"pc_dnk_IntroJumpAtack_2")) {
        auto jump=keys(input,L"Jump",lang);
        changed=false;
        replace(L"your right mouse button",jump); replace(L"правую кнопку мыши",jump);
        if(!changed) text+=L" "+jump;
    }
    return text.c_str();
}
}

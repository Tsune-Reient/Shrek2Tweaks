#include "movie.hpp"
#include "hud.hpp"
#include <cassert>
#include "menu.hpp"
#include "shell.hpp"
#include "console_format.hpp"
#include "commands.hpp"
#include "ini.hpp"
#include <fstream>
#include <cstdio>
static void checkHud() {
    hud::Layout layout;
    auto side=[&](const wchar_t* name,float x,float y) {
        return layout.side(name,x,y,x+360,y+180,1440,1080);
    };
    assert(side(L"coinbag",1037,22)==1);
    assert(side(L"SHMedInkFont_PageA_New",1174,68)==1);
    assert(side(L"SHMedInkFont_PageA_New",1173,67)==1);
    assert(layout.side(L"Texture1",1174,68,1190,90,1440,1080,true)==1);
    assert(layout.side(L"Texture1",1173,67,1189,89,1440,1080,true)==1);
    assert(layout.side(L"Texture1",400,68,416,90,1440,1080,true)==0);
    assert(side(L"Potion1_Hud",727,26)==1);
    assert(layout.side(L"Texture2",977,148,990,170,1440,1080,true)==1);
    assert(side(L"Texture3",977,148)==0);
    assert(side(L"transbar",160,61)==-1);
    assert(side(L"Health",160,61)==-1);
    assert(side(L"Lifebar_container180",36,27)==-1);
    assert(side(L"boss_transbar",144,108)==-1);
    assert(side(L"bosshealth",252,113)==-1);
    assert(side(L"bosshealth_FGM",144,108)==-1);
    assert(side(L"bosshealth_PIB",144,108)==-1);
    assert(side(L"Boss_lifebar_container",144,108)==-1);
    assert(side(L"Timer",727,26)==1);
    assert(side(L"timerbar",756,63)==1);
    assert(side(L"potionbar",756,63)==1);
    assert(side(L"Potion1_Hud",727,26)==1);
    assert(side(L"SHMedInkFont_PageA_New",977,148)==1);
    assert(side(L"Potion9_gray",727,26)==1);
    assert(side(L"SHMedInkFont_PageA_New",400,110)==0);
    assert(side(L"SHMedInkFont_PageA_New",977,148)==0);
    assert(side(L"Potion1_Hud",727,500)==0);
    assert(side(L"Interior_1",0,0)==0);
}

static void checkMovies() {
    using namespace movie;
    Pixel input[]={0xff0000,0x0000ff,0xff0000,0x0000ff};
    Pixel pixels[7*3]{};
    fit(input,2,2,pixels,7*4,5,3);
    for(int y=0;y<3;++y) {
        auto row=pixels+y*7;
        assert(!row[0] && row[1]==input[0] && row[2]==0x7f007f && row[3]==input[1]);
        assert(!row[4] && !row[5] && !row[6]);
    }
    std::uint16_t out[4]{};
    fit(input,2,2,out,4,2,2);
    assert(out[0]==0xf800 && out[1]==0x1f);
    Pixel small{};
    fit(input,2,2,&small,4,1,1);
    assert(small==0x7f007f);
    std::vector<Pixel> source(800*600,0xffffff);
    for(int width:{1440,1920,2560}) {
        std::vector<Pixel> target(width*1080);
        fit(source.data(),800,600,target.data(),width*4,width,1080);
        for(int i=0;i<width*1080;++i)
            assert(target[i]==(std::abs(i%width*2+1-width)<1440 ? 0xffffffu : 0u));
    }
}

static void checkIni() {
    std::vector<ini::Option> options{{"Video","Width","0","Size"},{"Video","Height","0",""},{"Game","Skip","1","Skip it"}};
    auto fresh=ini::merge("",options);
    assert(fresh=="[Video]\r\n; Size\r\nWidth=0\r\nHeight=0\r\n\r\n[Game]\r\n; Skip it\r\nSkip=1\r\n");
    assert(ini::merge(fresh,options)==fresh);
    // Values, other keys and own comments survive, whatever the case or line endings.
    auto kept=ini::merge("[video]\nwidth = 2560\nOther=a=b\n\n[Advanced]\nInitialized=1\n[Game]\n; mine\nSkip=0",options);
    assert(kept=="[video]\r\n; Size\r\nwidth = 2560\r\nOther=a=b\r\nHeight=0\r\n\r\n"
                 "[Advanced]\r\nInitialized=1\r\n[Game]\r\n; mine\r\nSkip=0\r\n");
    assert(ini::merge(kept,options)==kept);
}

static void checkCommands() {
    // OPEN; then STAT whose block tests FPS; then GOD in a network handler, which is not a command.
    std::vector<uint8_t> image(1024);
    constexpr uint32_t base=0x10000000,slot=0x20;
    size_t at=0x100;
    auto bytes=[&](std::initializer_list<int> list) { for(int b:list) image[at++]=uint8_t(b); };
    auto address=[&](uint32_t offset) { offset+=base; std::memcpy(&image[at],&offset,4); at+=4; };
    auto name=[&](uint32_t offset,const char* s) { for(;*s;++s,offset+=2) image[offset]=*s; };
    name(0x40,"OPEN"); name(0x60,"STAT"); name(0x80,"FPS"); name(0xa0,"GOD");
    bytes({0x8b,0x3d}); address(slot);                                                       // mov edi,[ParseCommand]
    bytes({0x8d,0x45,8,0x68}); address(0x40); bytes({0x50,0xff,0xd7,0x83,0xc4,8,0x85,0xc0,0x74,6}); // call edi; je
    bytes({0x8b,0x3d}); address(0x24);                                                       // the block reuses edi
    bytes({0x8d,0x45,8,0x68}); address(0x60); bytes({0x50,0xff,0xd7,0x83,0xc4,8,0x3b,0xc3,0x0f,0x84,24,0,0,0});
    bytes({0x8d,0x4d,8,0x68}); address(0x80); bytes({0x51,0xff,0x15}); address(slot); bytes({0x83,0xc4,8,0x85,0xc0,0x74,0});
    bytes({0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90});
    bytes({0x8d,0x45,12,0x68}); address(0xa0); bytes({0x50,0xff,0xd7,0x83,0xc4,8,0x85,0xc0,0x74,0});
    auto found=commands::scan({image.data(),uint32_t(image.size()),base,slot,0},0x100,0x300);
    assert(found.size()==3);
    assert(found[0].name==L"open" && found[0].parent==-1);
    assert(found[1].name==L"stat" && found[1].parent==-1);
    assert(found[2].name==L"fps" && found[2].parent==1);
}

static void checkConsoleFormat() {
    using namespace console_format;
    auto scene=result(L"[Intro.CutScene]:SceneStarted");
    assert(scene.source==L"Intro.CutScene" && scene.cells==std::vector<String>{L"SceneStarted"} && scene.kind==Result);
    assert(result(L"[Intro.CutScene]:# # # #").cells.empty());
    assert(result(L"   ").cells.empty() && result(L"").cells.empty());
    assert((result(L"     TexScaler      1       0K").cells==std::vector<String>{L"TexScaler",L"1",L"0K"}));
    assert(result(L"Unrecognized command").kind==Problem);
    assert(result(L"[not a source] text").source.empty());
    assert(command(L"god ").cells[0]==L"> god");
}

static void checkShell() {
    using namespace shell;
    Editor e;
    e.commands={{L"AddCoins",L"<int amount>",L"CheatManager",{},None},{L"God",L"",L"CheatManager",{},None},
                {L"open",L"<map>",L"Engine",{},Maps},{L"SloMo",L"<float t>",L"CheatManager",{},None},
                {L"stat",L"<fps|none>",L"Engine",{L"fps",L"none"},None}};
    e.arguments=[](Values values) {
        std::vector<Item> maps;
        if(values==Maps) for(auto m:{L"3_The_Hunt_Part1",L"3_The_Hunt_Part2",L"Credits"}) maps.push_back({m,L""});
        return maps;
    };
    // Editing in the middle of the line.
    e.insert(L"god"); e.key(Left); e.insert(L"x");
    assert(e.line==L"goxd" && e.caret==3);
    e.key(Backspace); e.key(Delete);
    assert(e.line==L"go");
    e.set(L"addcoins 10  "); e.key(KillWord);
    assert(e.line==L"addcoins ");
    e.key(WordLeft); assert(!e.caret);
    e.key(KillEnd); assert(e.line.empty());
    // Killed text can be put back elsewhere.
    e.set(L"open one two"); e.key(KillWord); assert(e.line==L"open one ");
    e.key(Home); e.key(KillNext); assert(e.line==L" one ");
    e.key(End); e.key(Yank); assert(e.line==L" one open");
    // A unique match completes with a space for its argument, whose usage is shown.
    e.set(L"addco"); assert(e.suggestion()==L"ins");
    e.key(Tab); assert(e.line==L"AddCoins " && e.items.empty() && e.hint()==L"<int amount>");
    // Several matches extend to the common prefix, then cycle. Escape restores.
    e.set(L"open 3"); e.key(Tab);
    assert(e.line==L"open 3_The_Hunt_Part" && e.items.size()==2);
    e.key(Tab); assert(e.line==L"open 3_The_Hunt_Part1");
    e.key(BackTab); assert(e.line==L"open 3_The_Hunt_Part2");
    e.key(Escape); assert(e.line==L"open 3_The_Hunt_Part" && e.items.empty());
    e.key(Tab); e.key(Tab); assert(e.key(Enter) && e.items.empty()); // accepts, does not run
    assert(!e.key(Enter));                                           // runs
    e.set(L"open 1 cred"); assert(e.candidates().empty());           // first argument only
    e.set(L"god | open cred"); e.key(Tab); assert(e.line==L"god | open Credits");
    e.set(L"stat f"); e.key(Tab); assert(e.line==L"stat fps");
    e.set(L"zzz"); e.key(Tab); assert(e.line==L"zzz" && e.items.empty());
    // History moves repeats to the end, suggests the newest and searches by content.
    for(auto s:{L"open Credits",L"slomo 2",L"open Credits",L"  "}) { e.set(s); e.remember(); }
    assert(e.history.size()==2 && e.history.back()==L"open Credits");
    e.set(L"slo"); assert(e.suggestion()==L"mo 2");
    e.key(WordRight); assert(e.line==L"slomo");
    e.key(End); assert(e.line==L"slomo 2");
    e.set(L"cred"); e.key(Up); assert(e.line==L"open Credits");
    e.key(Up); assert(e.line==L"open Credits");
    e.key(Down); assert(e.line==L"cred");
    e.set(L""); e.key(Up); e.key(Up); assert(e.line==L"slomo 2");
    e.key(Down); e.key(Down); assert(e.line.empty());
}

int main(int argc,char** argv) {
    checkHud();
    checkConsoleFormat();
    checkShell();
    checkCommands();
    checkIni();
    checkMovies();
    if (argc != 2) return 2;
    std::ifstream in(argv[1],std::ios::binary);
    menu::Image data(menu::stockSize);
    if (!in.read(reinterpret_cast<char*>(data.data()), data.size()) ||
        in.peek()!=EOF || !menu::build(data)) return 1;
    // Both InitComponent scripts assign PosterBtn.WinLeft. Verify the
    // property reference and float token as well as the marker itself.
    for (size_t pos : {0x94112, 0x931b3}) {
        assert(!std::memcmp(data.data()+pos-4, "\x01\xda\x01\x1e", 4));
        uint32_t bits;
        std::memcpy(&bits, data.data()+pos, sizeof(bits));
        assert(bits==POSTER_LEFT_BITS);
    }
    // The two replacement functions must each contain six hover/pressed pairs.
    // Read compact export entries from the relocated export table by index.
    auto u32=[&](size_t pos) { uint32_t v; std::memcpy(&v,data.data()+pos,4); return v; };
    size_t at=u32(24);
    auto compact=[&]() {
        unsigned b=data.at(at++),v=b&63,shift=6; bool more=b&64,negative=b&128;
        while(more) { b=data.at(at++); v|=(b&127)<<shift;shift+=7;more=b&128; }
        return negative?-int(v):int(v);
    };
    for(int n=1;n<=12890;++n) {
        compact(); compact(); at+=4; compact(); at+=4;
        auto size=compact(); auto offset=size?compact():0;
        if(n==8208 || n==8209) {
            assert(size==(n==8208?1946:2051));
            const char suffix[]="_hili";
            int count=0;
            for(int j=0;j+int(sizeof(suffix))<=size;++j)
                count+=!std::memcmp(data.data()+offset+j,suffix,sizeof(suffix));
            assert(count==12 && u32(offset+19)==(n==8208?2660u:2781u));
        }
        if(n==12870 || n==12890) {
            unsigned header=n==12870?23:22;
            assert(size==(n==12870?63:62));
            assert(u32(offset+header-4)==45);
            const unsigned char restore[]={0x0f,0x1a,0x25,0x01,0xdd,0x02,0x1a,0x25,0x02,0xdd,0x02,
                                           0x0f,0x1a,0x26,0x01,0xdd,0x02,0x1a,0x26,0x02,0xdd,0x02};
            const unsigned char super[]={0x1c,0xd4,0x05,0x16};
            const unsigned char idle[]={0x71,0x21,0x59,0x01,0x16,0x04,0x0b};
            assert(!std::memcmp(data.data()+offset+header,super,sizeof(super)));
            assert(!std::memcmp(data.data()+offset+header+4,restore,sizeof(restore)));
            assert(!std::memcmp(data.data()+offset+header+4+sizeof(restore),idle,sizeof(idle)));
        }
    }
    return fwrite(data.data(),1,data.size(),stdout)!=data.size();
}

#include "movie.hpp"
#include "hud.hpp"
#include <cassert>
#include "menu.hpp"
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

int main(int argc,char** argv) {
    checkHud();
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
    for(int n=1;n<=8209;++n) {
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
    }
    return fwrite(data.data(),1,data.size(),stdout)!=data.size();
}

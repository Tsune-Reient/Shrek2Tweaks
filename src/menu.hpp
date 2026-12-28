#pragma once
#include "poster.h"
#include <cstdint>
#include <cstring>
#include <vector>
#include <utility>

// Rebuild expanded UE2 objects and their export entries.
// The loader reads this private image. The original package is never opened
// for writing. The offsets below are for the hash-checked KnowWonder release.
namespace menu {
using Image = std::vector<unsigned char>;
constexpr std::size_t stockSize = 3109886;
constexpr std::pair<int,int> modes[] = {
    {1152,864}, {1280,720}, {1280,800}, {1280,960}, {1280,1024},
    {1360,768}, {1366,768}, {1440,900}, {1536,864}, {1600,900},
    {1600,1000}, {1600,1200}, {1680,1050}, {1920,800}, {1920,1080},
    {1920,1200}, {1920,1440}, {2048,1152}, {2048,1536}, {2256,1504},
    {2304,1440}, {2560,1080}, {2560,1440}, {2560,1600}, {2560,1920},
    {2880,1620}, {2880,1800}, {3200,1800}, {3440,1440}, {3840,1080},
    {3840,1600}, {3840,2160}, {3840,2400}, {5120,1440}, {5120,2160},
    {5120,2880}, {5760,1080}, {7680,2160}, {7680,4320}
};

inline void index(Image& out, unsigned n) {
    out.push_back((n & 63) | (n >= 64 ? 64 : 0));
    for (n >>= 6; n; n >>= 7)
        out.push_back((n & 127) | (n >= 128 ? 128 : 0));
}

inline void put(Image& d, size_t pos, uint32_t v) {
    std::memcpy(&d[pos], &v, 4);
}

inline bool build(Image& d) {
    if (d.size() != stockSize) return false;
    constexpr unsigned imports = 0x2bba63, exports = 0x2c0623;
    // Mark the WinLeft literals in both PosterBtn InitComponent scripts.
    put(d,0x94112,POSTER_LEFT_BITS); // SHInGameWantedPoster
    put(d,0x931b3,POSTER_LEFT_BITS); // SHInGameMenuPosterPopUp
    // Fixed tab margin 0.26 instead of a function of physical screen width.
    put(d,0x5e40c,0x3e851eb8);
    put(d,0x5e413,0);
    // Tab_Options already plays sfxClick. Skip the redundant superclass
    // sound by returning true directly, keeping the UFunction footer.
    put(d,0x804e3+19,141);
    d[0x80569] = 0x27;
    std::memmove(&d[0x8056a],&d[0x80570],9);
    d[0x2d1fa8] = 0x50; // compact(144) = 50 02

    // Tab_InGameOptionsVideo: show both Object Detail controls on init.
    // On draw, jump from the renderer cases to default (visible), leaving
    // the native HighDetailActors settings and Level.DetailChange intact.
    d[0x91ba0]=d[0x91bad]=0x27;
    d[0xbcede]=0x74;

    // Game tab: move the mouse group and Reset above the book ornament.
    put(d,0xce4d2,0x3f051eb8); // .52
    put(d,0xce475,0x3f27ae14); // .655
    // Use the empty base ForceLoadPotionSelectMenu instead of opening the
    // selector whenever StopMoviePlayback runs outside a movie.
    d[0xde882]=0x1c; d[0xde883]=0xf8; d[0xde884]=0x18;

    // Expand the native remapper, including conflict removal and both keys.
    for(unsigned pos:{0x383fb,0x38415,0x3aeab,0x3b17e,0x4a2c9,0x4d5ec,
                      0xbde35,0xbde5d,0xc756c,0xc92eb,0xcd2da,0xcd31f,0xcd3b5,0xcead9})
        d[pos]=7;
    // Give key pairs more room and keep the focus border inside the page.
    put(d,0x482eb,0x3e0f5c29); // OptionsKeyboard_W = .14
    put(d,0xce535,0x3e0f5c29); // InitComponent, 512-wide
    put(d,0xce547,0x3e0f5c29);
    put(d,0x482f2,0x3ea147ae); // OptionsKeyboardEdit_W = .315
    d[0xcea18]=d[0xceac5]=6; // Fire alias and button

    // Extend DisplayModes and the D3D loop, leaving software mode alone.
    Image objects(d.begin()+0x36d7e,d.begin()+0x374cd);
    unsigned count = 4;
    for (auto [w,h] : modes) {
        size_t row = objects.size();
        objects.insert(objects.end(),d.begin()+0x374b7,d.begin()+0x374cd);
        objects[row+6] = count++;
        put(objects,row+10,w);
        put(objects,row+17,h);
    }
    d[0x4b400] = d[0xc9445] = count;
    objects.insert(objects.end(),d.begin()+0x374cd,d.begin()+0x36d7e + 1977);
    Image tab;
    index(tab,objects.size());
    index(tab,imports);

    // Esc press dispatches InternalOnClick(BackButton) on the current page.
    // VM jumps count expanded object and name references as four bytes.
    constexpr unsigned char script[] = {
        7,42,0,0x82,0x9a,0x39,0x3a,0,0x52,0xc2,1,0x2c,27,0x16,0x18,11,0,
        0x9a,0x39,0x3a,0,0x53,0xc2,1,0x26,0x16,0x16,
        0x1b,0x5e,1,1,0x65,0x14,0x16,4,0x27,4,0x28,4,11
    };
    constexpr unsigned key = 0x26d153;
    unsigned start = objects.size();
    objects.insert(objects.end(),d.begin()+key,d.begin()+key+24);
    put(objects,start+20,46);
    objects.insert(objects.end(),script,script+sizeof(script));
    objects.insert(objects.end(),d.begin()+key+28,d.begin()+key+35);
    Image handler;
    index(handler,objects.size()-start);
    index(handler,imports+start);

    // ShFEGUIPage.InternalOnKeyEvent: only consume Esc press in AmDeleteing.
    // Clear the flag, hide lblDeleteMsg and undo DisableOptionalButtons.
    // Keep the stock false return for all other input.
    constexpr unsigned frontKey=0x26a879;
    constexpr unsigned cancelEnd=9+29+8+17+8*17+2; // expanded VM offsets
    start=objects.size();
    objects.insert(objects.end(),d.begin()+frontKey,d.begin()+frontKey+24);
    put(objects,start+20,cancelEnd+4);
    objects.insert(objects.end(),{
        7,cancelEnd,0,0x2d,1,0x59,0x3f,
        7,cancelEnd,0,0x82,0x9a,0x39,0x3a,0,0x43,0xbe,1,0x2c,27,0x16,0x18,11,0,
        0x9a,0x39,0x3a,0,0x44,0xbe,1,0x26,0x16,0x16,
        0x14,0x2d,1,0x59,0x3f,0x28,
        0x14,0x19,1,0x4e,10,6,0,4,0x2d,1,0xc2,3,0x28
    });
    // MenuStateChange(MSAT_Blurry) for Delete and Options, then reuse
    // SetSaveButtonText's six slot state changes without rereading saves.
    for(unsigned button:{359,434}) {
        objects.insert(objects.end(),{0x19,1});
        index(objects,button);
        objects.insert(objects.end(),{8,0,0,0x1b,0x62,3,0x24,0,0x16});
    }
    objects.insert(objects.end(),d.begin()+0xbfed6,d.begin()+0xbff24);
    objects.insert(objects.end(),{4,0x27});
    objects.insert(objects.end(),d.begin()+frontKey+24,d.begin()+frontKey+35);
    Image frontHandler;
    index(frontHandler,objects.size()-start);
    index(frontHandler,imports+start);

    // Clone Attack's GUIButton and GUILabel (SHSolidBox and SHOptionLabel).
    // Automated controls need distinct exports and reflected fields.
    constexpr unsigned potion=13543, buttonField=potion+1, label=potion+2, labelField=potion+3;
    constexpr unsigned buttonName=6962, labelName=4435; // BtnPotions, LblPotionName
    put(d,20,labelField);
    put(d,56,labelField);
    auto field=[&](Image& entry,unsigned defaults,unsigned next) {
        const auto offset=objects.size();
        objects.insert(objects.end(),{0,0});
        index(objects,next);
        objects.insert(objects.end(),d.begin()+defaults,d.begin()+defaults+10);
        index(entry,objects.size()-offset);
        index(entry,imports+offset);
    };
    auto control=[&](unsigned entry,unsigned name,unsigned fieldName,unsigned defaults,unsigned next) {
        Image added(d.begin()+entry,d.begin()+entry+6);
        index(added,name);
        added.insert(added.end(),d.begin()+entry+9,d.begin()+entry+18);
        added.insert(added.end(),d.begin()+0x2d98cb,d.begin()+0x2d98d1);
        index(added,fieldName);
        added.insert(added.end(),d.begin()+0x2d98d3,d.begin()+0x2d98d7);
        field(added,defaults,next);
        d.insert(d.end(),added.begin(),added.end());
    };
    // Prepending a button gives it initial focus (red). Splice the pair
    // after Jump instead. Its new Next reference needs one extra byte.
    Image jump;
    field(jump,0x8e457,labelField);
    control(0x2f6c76,8349,buttonName,0x8e3cf,1048); // BtnPotions -> lblAutoLevel
    control(0x2f6c64,8281,labelName,0x4de62,buttonField); // LblPotionName -> BtnPotions
    Image panel;
    start=objects.size();
    objects.insert(objects.end(),d.begin()+0x47de6,d.begin()+0x483ac);
    index(objects,buttonName);
    objects.insert(objects.end(),{0x55,3});
    index(objects,potion);
    index(objects,labelName);
    objects.insert(objects.end(),{0x55,3});
    index(objects,label);
    objects.push_back(0);
    index(panel,objects.size()-start);
    index(panel,imports+start);

    // Reuse Attack's four layout assignments and localized caption on row 5.
    // The new field reference is three bytes on disk but still four in the VM.
    Image layout;
    unsigned from=0xce7d3;
    for(unsigned ref:{0xce7d6,0xce7e4,0xce7f2,0xce800,0xce81e}) {
        layout.insert(layout.end(),d.begin()+from,d.begin()+ref);
        index(layout,labelField);
        from=ref+2;
    }
    layout.insert(layout.end(),d.begin()+from,d.begin()+0xce838);
    layout.insert(layout.end(),{'S','2','W'}); // menuitems_S2W
    layout.insert(layout.end(),d.begin()+0xce83b,d.begin()+0xce845);
    d[0xce818]=6; // Attack below potions

    // InGame_KeyButtons[5] = BtnPotions; AliasNames1[5] = ...
    constexpr unsigned char bind[]={
        0x0f,0x1a,0x2c,5,1,0x6b,4,1,0x68,0xd3,1,
        0x0f,0x1a,0x2c,5,1,0x5b,3,0x1f
    };
    constexpr char action[]="LoadPotionSelectMenu";
    // Original layout has 16 two-byte object references and one one-byte name.
    constexpr unsigned layoutSize=0xce845-0xce7d3+16*2+3;
    constexpr unsigned expanded=layoutSize+sizeof(bind)+sizeof(action)+5;
    put(d,0xce410,0x9d6+expanded);
    for(unsigned pos:{0xcead2,0xceb6a,0xceb72,0xceba5}) {
        unsigned dest=d[pos]+256*d[pos+1]+expanded;
        d[pos]=dest&255; d[pos+1]=dest>>8;
    }
    Image init;
    start=objects.size();
    objects.insert(objects.end(),d.begin()+0xce3fd,d.begin()+0xceacc);
    objects.insert(objects.end(),layout.begin(),layout.end());
    objects.insert(objects.end(),bind,bind+sizeof(bind));
    objects.insert(objects.end(),action,action+sizeof(action));
    objects.insert(objects.end(),d.begin()+0xceacc,d.begin()+0xcebbe);
    index(init,objects.size()-start);
    index(init,imports+start);

    // SHMenuBook.PerformDraw: DrawActor(self,false,true,85). Without
    // DisplayFOV the pause book inherits the current cinematic camera.
    start=objects.size();
    objects.insert(objects.end(),d.begin()+0x91920,d.begin()+0x91942);
    objects[start+18]=22; // expanded script length
    objects[start+26]=11; // Canvas context skip
    objects.insert(objects.end(),{0x1e,0,0,0xaa,0x42});
    objects.insert(objects.end(),d.begin()+0x91942,d.begin()+0x9194c);
    Image book;
    index(book,objects.size()-start);
    index(book,imports+start);

    // Replace from the end so earlier package offsets stay valid.
    auto replace = [&](size_t pos,const Image& v,size_t bytes=5) {
        d.erase(d.begin()+pos,d.begin()+pos+bytes);
        d.insert(d.begin()+pos,v.begin(),v.end());
    };
    replace(0x2f271a,handler);
    replace(0x2f14ce,frontHandler);
    replace(0x2e113a,init);
    replace(0x2dadc3,book,4);
    replace(0x2d9908,jump,4);
    replace(0x2c4179,panel);
    replace(0x2c1223,tab);
    put(d,24,exports+objects.size());
    put(d,32,imports+objects.size());
    d.insert(d.begin()+imports,objects.begin(),objects.end());
    return true;
}
}

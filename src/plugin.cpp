#define CINTERFACE
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <xinput.h>
#include <shlobj.h>
#include <d3d9.h>
#include <d3dcompiler.h>
#include <bcrypt.h>
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <cwchar>
#include <string>
#include <map>
#include <optional>
#include <deque>
#include "movie.hpp"
#include "close.hpp"
#include "hud.hpp"
#include "menu.hpp"
#include "shell.hpp"
#include "console_format.hpp"
#include "commands.hpp"
#include "ini.hpp"

static_assert(sizeof(void*) == 4, "Build for Win32");
extern "C" {
    void projection(), overlay(), canvasWidth(), guiWidthA(), buttonLeft(), buttonWidth();
    void preMouse(), postMouse(), renderFrame();
    unsigned char cursorMask=1;
    void cursorTest(), tabDraw();
    void stripX();
    void fallingLanding(), pushedLanding(), brakeThreshold(), smoothStep();
    void *turnTruncate;
    extern unsigned char inkBegin[],inkEnd[];
    void finishGui(), optionKey(), sliderCaption(), beginGui(), listVisible();
    int hudOptionActive, hudListVisible;
    void *comboArrow, *comboCanvas;
    void *afterOptionKey;
    void *afterMovie,*movieDone,*movieLock;
    void tryMovie();
    void *afterProjection, *afterOverlay;
}

namespace {
using Byte = unsigned char;
wchar_t root[MAX_PATH], logPath[MAX_PATH];
bool edges=true;
wchar_t settings[MAX_PATH];
hud::Layout layout;
menu::Image package;
BY_HANDLE_FILE_INFORMATION packageId;
HANDLE readers[32]{};
SRWLOCK readerLock = SRWLOCK_INIT;

void log(const char* line) {
    HANDLE h = CreateFileW(logPath, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD written;
    WriteFile(h,line,strlen(line),&written,nullptr);
    WriteFile(h,"\r\n",2,&written,nullptr);
    CloseHandle(h);
}

bool verify(const wchar_t* name, const char* expected, bool keep = false) {
    wchar_t path[MAX_PATH];
    if (swprintf(path,MAX_PATH,L"%ls%ls",root,name)<0) return false;
    HANDLE h = CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD length = GetFileSize(h,nullptr), read = 0;
    bool ok = length > 0 && length < 16*1024*1024;
    menu::Image data(ok ? length : 0);
    ok = ok && ReadFile(h,data.data(),length,&read,nullptr) && read == length &&
         (!keep || GetFileInformationByHandle(h,&packageId));
    CloseHandle(h);
    if (!ok) return false;
    Byte hash[32];
    BCRYPT_ALG_HANDLE alg{};
    if (BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0) return false;
    BCRYPT_HASH_HANDLE ctx{};
    ok = BCryptCreateHash(alg,&ctx,nullptr,0,nullptr,0,0)>=0 &&
         BCryptHashData(ctx,data.data(),length,0)>=0 &&
         BCryptFinishHash(ctx,hash,sizeof(hash),0)>=0;
    if (ctx) BCryptDestroyHash(ctx);
    BCryptCloseAlgorithmProvider(alg,0);
    if (!ok) return false;
    char hex[65];
    for (size_t i=0;i<32;++i) std::sprintf(hex+2*i,"%02x",hash[i]);
    if (std::strcmp(hex,expected)!=0) return false;
    if (keep) package.swap(data);
    return true;
}

// The game's FArchiveFileReader uses synchronous GetFileSize/Seek/Read.
// Use the original read-only handle as the cursor. Only handles to the
// validated SHGame.u get a private image, including a virtual end-of-file.
bool reader(HANDLE h) {
    if (!h || h==INVALID_HANDLE_VALUE) return false;
    AcquireSRWLockShared(&readerLock);
    bool found = std::find(std::begin(readers),std::end(readers),h)!=std::end(readers);
    ReleaseSRWLockShared(&readerLock);
    return found;
}

DWORD WINAPI fileSize(HANDLE h, DWORD* high) {
    DWORD n = GetFileSize(h,high);
    if (n != menu::stockSize) return n;
    BY_HANDLE_FILE_INFORMATION id{};
    if (!GetFileInformationByHandle(h,&id) ||
        id.dwVolumeSerialNumber != packageId.dwVolumeSerialNumber ||
        id.nFileIndexLow != packageId.nFileIndexLow ||
        id.nFileIndexHigh != packageId.nFileIndexHigh) return n;
    AcquireSRWLockExclusive(&readerLock);
    bool added = false;
    for (auto& slot : readers) {
        if (!slot || slot==h) { slot=h; added=true; break; }
    }
    ReleaseSRWLockExclusive(&readerLock);
    if (!added) { log("Too many concurrent menu readers"); return n; }
    static LONG seen;
    if (!InterlockedExchange(&seen,1)) log("SHGame.u: serving in-memory menu");
    return package.size();
}

BOOL WINAPI readFile(HANDLE h, void* dest, DWORD requested, DWORD* count, OVERLAPPED* ov) {
    if (ov || !count || !reader(h)) return ReadFile(h,dest,requested,count,ov);
    *count = 0;
    DWORD pos = SetFilePointer(h,0,nullptr,FILE_CURRENT);
    if (pos == INVALID_SET_FILE_POINTER) return FALSE;
    if (pos >= package.size() || requested == 0) return TRUE;
    DWORD n = std::min<DWORD>(requested,package.size()-pos);
    if (SetFilePointer(h,n,nullptr,FILE_CURRENT)==INVALID_SET_FILE_POINTER) return FALSE;
    std::memcpy(dest,package.data()+pos,n);
    *count=n;
    return TRUE;
}

DWORD WINAPI seek(HANDLE h,LONG delta,LONG* high,DWORD origin) {
    if (origin==FILE_END && reader(h))
        delta+=static_cast<LONG>(package.size()-menu::stockSize);
    return SetFilePointer(h,delta,high,origin);
}

BOOL WINAPI closeFile(HANDLE h) {
    AcquireSRWLockExclusive(&readerLock);
    for (auto& slot : readers) if (slot==h) slot=nullptr;
    ReleaseSRWLockExclusive(&readerLock);
    return CloseHandle(h);
}

bool writeBytes(void* dest,const void* source,size_t size) {
    DWORD old;
    if (!VirtualProtect(dest,size,PAGE_EXECUTE_READWRITE,&old)) return false;
    std::memcpy(dest,source,size);
    VirtualProtect(dest,size,old,&old);
    FlushInstructionCache(GetCurrentProcess(),dest,size);
    return true;
}

#include "advanced.hpp"
#include "scale.hpp"
#include "language.hpp"
#include "display.hpp"

bool edit(Byte* base,size_t rva,std::initializer_list<Byte> bytes) {
    return writeBytes(base+rva,bytes.begin(),bytes.size());
}

template<class Target>
bool branch(Byte* site,Target target,unsigned size,bool jump=false) {
    Byte code[10];
    std::memset(code,0x90,sizeof(code));
    code[0] = jump ? 0xe9 : 0xe8;
    uintptr_t offset = reinterpret_cast<uintptr_t>(target)-reinterpret_cast<uintptr_t>(site+5);
    std::memcpy(code+1,&offset,4);
    return writeBytes(site,code,size);
}

using DrawTile = void (__thiscall *)(void*,float,float,float,float,float,float,float,float,float,void*,DWORD);
using GetName = const wchar_t* (__thiscall *)(void*);
using ObjectProperty = void* (__thiscall *)(void*);
ObjectProperty getOuter;
GetName sequenceName;
using StaticClass = void* (__cdecl *)();
using FindObject = void* (__cdecl *)(void*,void*,const wchar_t*,int);
using LoadObject = void* (__cdecl *)(void*,void*,const wchar_t*,const wchar_t*,DWORD,void*);
LoadObject loadObject;
StaticClass textureClass, materialClass;
FindObject findObject;
DrawTile drawTile;
GetName materialName;
#include "engine.hpp"
bool advanced, drawingHint;

struct Card {
    const wchar_t* name;
    const wchar_t* caption;
    void* material=nullptr;
};
Card cards[]={{L"loading",L"ЗАГРУЗКА"},{L"loading_solid",L"ЗАГРУЗКА"},
              {L"saving",L"СОХРАНЕНИЕ"},{L"timesup",L"ВРЕМЯ ВЫШЛО"}};

// Keep both packages in separate UE namespaces: the linker and audio device
// cache sounds by UObject. Never replace a playing sound's backing bytes.
// Older packs copied English recordings into the gaps in the Russian edition.
bool missingVoice(const wchar_t* id) {
    if(!language::voice.russian()) return false;
    static constexpr const wchar_t* ids[]={
#include "english_only.inc"
    };
    return std::binary_search(std::begin(ids),std::end(ids),id,
                              [](auto a,auto b){ return _wcsicmp(a,b)<0; });
}

void* voiceAsset(void* cls,const wchar_t* id,DWORD flags,void* map) {
    wchar_t alias[256];
    auto& pack=language::voice.pack();
    if(swprintf(alias,256,L"%ls.%ls",pack.alias.c_str(),id)<=0) return nullptr;
    return loadObject(cls,nullptr,alias,pack.speech.empty()?nullptr:pack.speech.c_str(),flags,map);
}

void* __cdecl dynamicAsset(void* cls,void* outer,const wchar_t* name,const wchar_t* path,DWORD flags,void* map) {
    if(language::voice.selected && !outer && name && !_wcsnicmp(name,L"AllDialog.",10)) {
        if(missingVoice(name+10)) return nullptr;
        if(auto sound=voiceAsset(cls,name+10,flags,map)) return sound;
        if(language::voice.russian()) return nullptr;
    }
    auto result=loadObject(cls,outer,name,path,flags,map);
    constexpr wchar_t prefix[]=L"SH_Hud.Loading_Elements.";
    if(result && name && !_wcsnicmp(name,prefix,std::size(prefix)-1))
        for(auto& card:cards) if(!_wcsicmp(name+std::size(prefix)-1,card.name)) card.material=result;
    return result;
}

// Engine.Console.Typing draws its prompt through UCanvas::execDrawText.
// Match WrappedPrint's thiscall stack, with the spare fastcall EDX slot.
// Match the 1440x1080 book at every resolution. Both measurement and
// rendering must use the same bitmap font and the same pixel scale.
float textScale(Byte* canvas) {
    int h=*reinterpret_cast<int*>(canvas+0x68);
    return h>0 ? h/1080.f : 1.f;
}
using Font=void* (__thiscall *)(void*,Byte*,int);
Font guiFont;
void* __fastcall fixedFont(void* self,void*,Byte* canvas,int) {
    return guiFont(self,canvas,1440);
}
using Measure=void (__thiscall *)(Byte*,void*,float,float,int*,int*,const wchar_t*);
using Print=void (__thiscall *)(Byte*,void*,float,float,int,const wchar_t*);
Measure measure;
Print print;
// ClippedStrLen truncates each character separately, but GDI draws the
// complete line. Measure the same run as DrawString, then round only once.
bool nativeExtent(Byte* c,void* font,const wchar_t* t,int* w,int* h) {
    auto vp=*reinterpret_cast<Byte**>(c+0x9c);
    if(!vp || !font || !static_cast<int*>(font)[29] || !t || !*t) return false;
    using Extent=void (__thiscall *)(Byte*,void*,const wchar_t*,int*,int*);
    auto table=*reinterpret_cast<Extent**>(vp);
    table[0xd0/4](vp,font,t,w,h);
    return true;
}
// Keep each caption on one baseline. Alternating between bitmap and GDI
// within a Cyrillic word changed both its weight and its letter spacing.
struct Line {
    Byte* c;
    void* face;
    const wchar_t* text;
    Line(Byte* canvas,void* font,const wchar_t* value,bool menu=true):c(canvas),
        face(font?font:*reinterpret_cast<void**>(c+0x2c)),text(value) {
        if(!face || !language::native || !text || !*text) return;
        int height=20;
        if(!static_cast<int*>(face)[29]) {
            if(language::ink && wcsstr(materialName(face),L"InkFont")) {
                auto p=text;
                while(*p>=32 && *p<127) ++p;
                if(!*p) return;
            }
            int w=0,h=0;
            measure(c,face,1,1,&w,&h,L"W");
            if(h>0) height=std::clamp(h-2,12,42);
        }
        if(auto f=language::face(c,height,menu)) face=f;
    }
    void extent(void* f,const wchar_t* s,int& w,int& h) const {
        if(!nativeExtent(c,f,s,&w,&h)) measure(c,f,1,1,&w,&h,s);
    }
    void size(int& w,int& h) const { extent(face,text,w,h); }
};
void __fastcall measureScaled(Byte* c,void*,void* font,float x,float y,int* w,int* h,const wchar_t* t) {
    float k=textScale(c);
    Line line(c,font,language::translated(t));
    if(!line.face || !t || !*t) return measure(c,font,x*k,y*k,w,h,t);
    line.size(*w,*h);
    *w=std::lround(*w*x*k);
    *h=std::lround(*h*y*k);
}
bool disabledText;
struct TextClip {
    float left,top,right,bottom;
    bool bitmap;
} *textClip;
void __fastcall printScaled(Byte* c,void*,void* font,float x,float y,int center,const wchar_t* t) {
    auto p=reinterpret_cast<float*>(c+0x38); // OrgX/Y, ClipX/Y
    float w=p[2],h=p[3];
    if(w<=0 || h<=0) return; // Hidden controls still submit native text.
    float k=textScale(c);
    Line line(c,font,language::translated(t));
    if(!line.face || !t || !*t || (advanced && !drawingHint && p[1]+p[5]>=.875f*1080*k)) return;
    TextClip clip{p[0],p[1],p[0]+w,p[1]+h,false};
    auto saved=textClip;
    textClip=&clip;
    float cx=p[4],cy=p[5];
    int tw,th;
    line.size(tw,th);
    float pad=std::min(w*.025f,4*k);
    if(tw*x*k>w-2*pad && tw>0) { p[4]=pad; x=(w-2*pad)/(tw*k); }
    else if(!center) p[4]=std::clamp(cx,0.f,std::max(0.f,w-tw*x*k));
    if(th*y*k>h) {
        float over=(th*y*k-h)*.5f;
        clip.top-=over+1;
        clip.bottom+=over+1;
        p[5]=-over;
    }
    // DrawString clips source cells before scaling. Clip the output instead.
    p[2]=w+tw; p[3]=h+th;
    clip.bitmap=!static_cast<int*>(line.face)[29];
    auto& color=*reinterpret_cast<DWORD*>(c+0x5c);
    auto savedColor=color;
    if(disabledText) color=0xff776e61;
    print(c,line.face,x*k,y*k,center,line.text);
    color=savedColor;
    p[4]=cx;
    p[5]=cy;
    p[2]=w;
    p[3]=h;
    textClip=saved;
}
// Loading and saving are lettering baked into textures, not GUI captions.
// Keep the original frame and extend its blank inner strip under live text.
struct Plane { float rgba[4]; };
using CanvasTile=void (__thiscall *)(Byte*,void*,float,float,float,float,float,float,float,float,float,Plane,Plane);
CanvasTile canvasTile;
void __fastcall __attribute__((force_align_arg_pointer))
drawCard(Byte* c,void*,void* mat,float x,float y,float w,float h,float u,float v,float us,float vs,
         float z,Plane tint,Plane fog) {
    if(mat && poster::resize(materialName,mat,*reinterpret_cast<int*>(c+0x68),x,y,w,h,u,v,us,vs))
        return canvasTile(c,mat,x,y,w,h,u,v,us,vs,z,tint,fog);
    if(language::text.selected && mat && w>0 && h>0 && !textClip) for(auto& card:cards) {
        if(mat!=card.material || _wcsicmp(materialName(mat),card.name)) continue;
        if(!language::ink) {
            // Use the localized retail card, including its typeface and shadow.
            auto& pack=language::text.pack();
            wchar_t name[96],path[MAX_PATH];
            swprintf(name,96,L"S2Hud%d.Loading_Elements.%ls",language::text.selected,card.name);
            auto cls=textureClass();
            auto local=findObject(cls,nullptr,name,0);
            if(!local && swprintf(path,MAX_PATH,L"%lsText\\SH_Hud.utx",pack.folder.c_str())>0)
                local=loadObject(cls,nullptr,name,path,0,nullptr);
            if(local) return canvasTile(c,local,x,y,w,h,u,v,us,vs,z,tint,fog);
            if(!language::text.russian()) break;
        }
        auto font=language::face(c,42);
        int tw=0,th=0;
        if(!nativeExtent(c,font,card.caption,&tw,&th) || !tw || !th) break;
        // The frame isn't straight across the full texture. Preserve the
        // top/bottom rails and replace only the 192x34 lettering area.
        auto tile=[&](int left,int top,int width,int height,int start,int span) {
            canvasTile(c,mat,x+left*w/256,y+top*h/64,width*w/256,height*h/64,
                       u+start*us/256,v+top*vs/64,span*us/256,height*vs/64,z,tint,fog);
        };
        tile(0,0,256,14,0,256);
        tile(0,14,32,34,0,32);
        tile(32,14,192,34,24,8);
        tile(224,14,32,34,224,32);
        tile(0,48,256,16,0,256);
        auto p=reinterpret_cast<float*>(c+0x38);
        auto& color=*reinterpret_cast<DWORD*>(c+0x5c);
        auto old=color;
        float cx=p[4],cy=p[5],cw=p[2],ch=p[3];
        float k=std::min(w*.76f/tw,h*.58f/th);
        p[2]+=tw; p[3]+=th;
        TextClip clip{x,y,x+w,y+h,false};
        textClip=&clip;
        for(int shadow:{1,0}) {
            color=(old&0xff000000)|(shadow?0:0xf5f3ed);
            p[4]=x-p[0]+(w-tw*k)*.5f+shadow*h*.027f;
            p[5]=y-p[1]+(h-th*k)*.5f+shadow*h*.027f;
            print(c,font,k,k,0,card.caption);
        }
        textClip=nullptr;
        p[4]=cx; p[5]=cy; p[2]=cw; p[3]=ch;
        color=old;
        return;
    }
    canvasTile(c,mat,x,y,w,h,u,v,us,vs,z,tint,fog);
}

namespace completion { extern ue::Level* level; }
namespace tutorial { const wchar_t* live(const wchar_t*); }
namespace console {
bool typing(const ue::Console*);
bool press(ue::Console*,int);
int run(ue::InteractionMaster*,ue::Console*);
void draw(Byte*,void*,float,float);
}
using WrappedPrint = void (__thiscall *)(Byte*,int,int*,int*,void*,float,float,int,const wchar_t*);
WrappedPrint wrappedPrint;
void __fastcall __attribute__((force_align_arg_pointer))
printText(Byte* canvas,void*,int style,int* width,int* height,void* font,
          float sx,float sy,int center,const wchar_t* text) {
    sx*=textScale(canvas); sy*=textScale(canvas);
    text=tutorial::live(language::translated(text));
    // Identify the script font before Line substitutes the localized face.
    bool prompt=text && text[0]==L'(' && text[1]==L'>' && font && materialName &&
                !wcscmp(materialName(font),L"ConsoleFont");
    if(prompt) { sx=std::max(sx,1.f); sy=std::max(sy,1.f); } // thin strokes vanish below native size
    Line line(canvas,font,text,false);
    font=line.face;
    auto p=reinterpret_cast<float*>(canvas+0x38);
    if(advanced && !drawingHint && style && p[1]+p[5]>=.875f*1080*textScale(canvas)) return;
    auto draw=[&]{
        TextClip clip{p[0],p[1],p[0]+p[2],p[1]+p[3],font && !static_cast<int*>(font)[29]};
        auto saved=textClip;
        textClip=&clip;
        wrappedPrint(canvas,style,width,height,font,sx,sy,center,text);
        textClip=saved;
    };
    // Dialogue is already split and positioned by the script using a
    // different font. Measure each submitted row in its final face.
    if(style==2 && text && *text && font && p[5]>=.875f*1080*textScale(canvas) && p[2]>0) {
        int tw=0,th=0;
        line.extent(font,text,tw,th);
        float origin=p[0],cx=p[4],cy=p[5],w=p[2],h=p[3];
        // Script ClipX spans the physical screen, but the canvas transform
        // still adds the book's horizontal margin.
        p[0]-=std::max(0.f,w-*reinterpret_cast<int*>(canvas+0x64))*.5f;
        float safe=w*.96f;
        TextClip clip{p[0],p[1],p[0]+w,p[1]+h,!static_cast<int*>(font)[29]};
        auto saved=textClip;
        textClip=&clip;
        auto row=[&](const wchar_t* s,int widthPx,float y){
            float scaleX=widthPx>0?std::min(sx,safe/widthPx):sx;
            // Bitmap DrawString truncates every scaled advance, whereas
            // native strips are scaled once for the complete run.
            int rendered=std::lround(widthPx*scaleX),rowHeight=0;
            if(clip.bitmap && scaleX!=1) measure(canvas,font,scaleX,sy,&rendered,&rowHeight,s);
            p[4]=std::round((w-rendered)*.5f);
            p[5]=y;
            p[2]=w+widthPx; p[3]=h+th;
            print(canvas,font,scaleX,sy,0,s);
        };
        auto len=wcslen(text);
        auto mid=len/2;
        if(tw*sx>safe*1.08f && std::abs(cy+th*sy*.5f-h*.9375f)<th*sy*.45f) {
            for(size_t i=0;i<mid;i++) {
                if(text[mid+i]==' ') { mid+=i; break; }
                if(text[mid-i]==' ') { mid-=i; break; }
            }
        } else mid=0;
        if(mid && text[mid]==' ') {
            std::wstring first(text,mid);
            int a,b,r;
            line.extent(font,first.c_str(),a,r);
            line.extent(font,text+mid+1,b,r);
            row(first.c_str(),a,cy-th*sy*.52f);
            row(text+mid+1,b,cy+th*sy*.52f);
        } else row(text,tw,cy);
        p[0]=origin; p[2]=w; p[3]=h; p[4]=cx; p[5]=cy;
        textClip=saved;
        *width=std::lround(std::min(tw*sx,safe)); *height=std::lround(th*sy);
        return;
    }
    if(!prompt) return draw();
    auto editor=[&]{
        if(!style) return draw();
        TextClip clip{p[0],p[1],p[0]+p[2],p[1]+p[3],font && !static_cast<int*>(font)[29]};
        auto saved=textClip;
        textClip=&clip;
        console::draw(canvas,font,sx,sy);
        textClip=saved;
        *width=*height=0;
    };
    auto viewport=*reinterpret_cast<Byte**>(canvas+0x9c);
    if(!viewport) return editor();
    auto& origin=*reinterpret_cast<float*>(canvas+0x38);
    auto& clip=*reinterpret_cast<float*>(canvas+0x40);
    int screen=*reinterpret_cast<int*>(viewport+0x8c);
    int book=*reinterpret_cast<int*>(canvas+0x64);
    if(screen<=book || (clip!=book && clip!=screen)) return editor();
    float savedOrigin=origin, savedClip=clip;
    origin-=(screen-book)/2;
    clip=float(screen);
    editor();
    origin=savedOrigin;
    clip=savedClip;
}

// Let DrawTileStretched choose both seams and UVs at reference size.
// Short slider tracks crop the texture instead of using all nine slices.
struct Frame {
    void* material;
    float x,y,k;
} frame;
using StretchTile=void (__thiscall *)(Byte*,void*,float,float,float,float);
StretchTile stretched;
void __fastcall __attribute__((force_align_arg_pointer))
stretchFrame(Byte* c,void*,void* mat,float x,float y,float w,float h) {
    auto saved=frame;
    float k=textScale(c);
    if(mat && k>1 && w>0 && h>0) {
        using Size=int (__thiscall *)(void*);
        auto v=*reinterpret_cast<void***>(mat);
        int mw=reinterpret_cast<Size>(v[0x7c/4])(mat);
        int mh=reinterpret_cast<Size>(v[0x80/4])(mat);
        if(mw>0 && mh>0 && mw<=128 && mh<=128) {
            frame={mat,x,y,k};
            w/=k;
            h/=k;
        }
    }
    stretched(c,mat,x,y,w,h);
    frame=saved;
}
bool hideVideoTiles;
// Engine's native font cache holds 16-byte entries, each starting with its atlas.
struct FontRow {
    int u,v,width,height,offset;
    DWORD hash;
    void* font;
    int total;
    DWORD timestamp[2];
    int used;
};
static_assert(sizeof(FontRow)==44);
struct FontPage { void* texture; FontRow* rows; int count,capacity; };
struct FontCache { FontPage* pages; int count; };
FontCache** nativeFonts;
// Reset clears +40 each frame. Stock lookup never pins cache hits, so a
// new hover hint can evict a row already queued for drawing in this frame.
int __fastcall cachedText(FontCache* cache,void*,DWORD hash,void* font) {
    int width=0,total=-1;
    for(int i=0;i<cache->count;++i) {
        auto& page=cache->pages[i];
        for(int j=0;j<page.count;++j) {
            auto& row=page.rows[j];
            if(row.hash!=hash || row.font!=font) continue;
            row.used=1;
            width+=row.width;
            total=row.total;
        }
    }
    return width==total;
}
bool nativeGlyph(void* material) {
    if(!nativeFonts || !*nativeFonts) return false;
    auto& cache=**nativeFonts;
    for(int i=0;i<cache.count;++i) if(cache.pages[i].texture==material) return true;
    return false;
}
struct Tile {
    float x,y,right,bottom,u,v,u2,v2,z;
    void* material;
    DWORD color;
};

// The retail big-ink atlas has its separator at StartU, not StartU-1.
// Move the source rectangle, keeping both the right stem and the advance.
void alignInk(Tile& t) {
    if(t.v2-t.v==27 && t.u2<256 && !wcscmp(materialName(t.material),L"SHBigInkFont_PageA_New")) {
        t.u+=1;
        t.u2+=1;
    }
}

void clipGlyph(float& a,float& b,float& u,float& v,float lo,float hi,bool insetAtlas) {
    if(a>=hi || b<=lo || b<=a) { b=a; return; }
    float rate=(v-u)/(b-a);
    if(insetAtlas && v-u>1) {
        // Keep the outermost supersamples inside this glyph's atlas cell.
        float samples=scale::bound ? scale::scenePercent*.01f : 1.f;
        float inset=rate<samples ? .5f : 0.f;
        u+=inset;
        v-=inset;
        rate=(v-u)/(b-a);
    }
    if(a<lo) { u+=(lo-a)*rate; a=lo; }
    if(b>hi) { v-=(b-hi)*rate; b=hi; }
}

extern "C" void __attribute__((force_align_arg_pointer))
backdrop(Tile* t,float* canvas) {
    if(!t->material || !materialName) return;
    float w=2*canvas[18]-1, h=-2*canvas[11];
    float left=float(int(canvas[18]))-canvas[6], right=left+2*canvas[6];
    // Texture Detail draws its arrow before the brightness caption hook.
    // Reuse its material and tile renderer only within this GUI frame.
    if(hideVideoTiles) comboCanvas=canvas;
    if(!comboArrow && t->u2==64 && t->v2==64 && t->u==0 && t->v==0 &&
       !wcscmp(materialName(t->material),L"drop_down")) {
        comboArrow=t->material;
        comboCanvas=canvas;
    }
    if(hideVideoTiles) {
        t->right=t->x;
        t->bottom=t->y;
        return;
    }
    if(frame.material==t->material) {
        t->x=frame.x+(t->x-frame.x)*frame.k;
        t->right=frame.x+(t->right-frame.x)*frame.k;
        t->y=frame.y+(t->y-frame.y)*frame.k;
        t->bottom=frame.y+(t->bottom-frame.y)*frame.k;
    }
    if(textClip) {
        auto& r=*textClip;
        if(r.bitmap) alignInk(*t);
        // Some dialogue cells include ink from the preceding atlas row.
        if(t->v2-t->v>3 && t->bottom>t->y) {
            t->y+=(t->bottom-t->y)/(t->v2-t->v);
            t->v+=1;
        }
        // Native 256-pixel strips wrap into the opposite edge under filtering.
        clipGlyph(t->x,t->right,t->u,t->u2,r.left,r.right,true);
        clipGlyph(t->y,t->bottom,t->v,t->v2,r.top,r.bottom,true);
    }
    // Letterbox strips are independently rounded by the book and HUD.
    if(t->x<=0 && t->right>=w-2 && t->y>h*.7f && std::abs(t->bottom-h)<=2) {
        t->bottom=h+1;
        t->right=w+1;
    }
    if(left>=0 || h<=0 || w<=64) return;
    if(edges && (t->y<h*.25f || layout.countW)) {
        int side=layout.side(materialName(t->material),t->x,t->y,t->right,t->bottom,w,h,
                             layout.countW && nativeGlyph(t->material));
        if(side) {
            float shift=side<0 ? left : right-w;
            t->x+=shift; t->right+=shift;
            return;
        }
    }
    if(t->x!=0 && t->x!=32 && t->u!=32) return;
    // Console.Typing draws a narrow rule and a background at the bottom.
    if(t->x==0 && t->right>=w && t->y>h/2) {
        auto name=materialName(t->material);
        if(!wcscmp(name,L"ConsoleBK") || !wcscmp(name,L"ConsoleBdr")) {
            t->x=left;
            t->right=right;
            return;
        }
    }
    if(t->x==0 && t->y==0 && t->right==w && t->bottom==h) {
        auto name=materialName(t->material);
        // The pause book renders over a separate wood backdrop.
        if(!wcscmp(name,L"black_screen") || !wcscmp(name,L"Interior_1")) {
            t->x=left;
            t->right=right;
        } else if(!wcscmp(name,L"FGM_Drvthru_Main3")) {
            // The shop can open before the potion selector loads its shade.
            // Look it up each frame so no pointer survives garbage collection.
            if(!textureClass || !findObject) return;
            constexpr auto path=L"FGM_Potion_Menu.potion_menu.black_screen";
            auto cls=textureClass();
            void* shade=findObject(cls,nullptr,path,0);
            static bool missingShade;
            if(!shade && !missingShade && loadObject) {
                shade=loadObject(cls,nullptr,path,nullptr,0,nullptr);
                if(!shade) {
                    log("Drive Thru: unable to load potion menu shading");
                    missingShade=true;
                }
            }
            if(!shade) return;
            // Keep the original inventory art and draw only outside it.
            drawTile(canvas,left,0,0,h,0,0,64,64,t->z,shade,t->color);
            drawTile(canvas,w,0,right,h,0,0,64,64,t->z,shade,t->color);
        }
        return;
    }
    auto slice=[](float a,float b,float size) {
        return (a==0 && b==32) || (a==32 && b==size-32) ||
               (a==size-32 && b==size);
    };
    if(!slice(t->x,t->right,w) || !slice(t->y,t->bottom,h) ||
       wcscmp(materialName(t->material),L"BorderBoxD")) return;
    t->x += t->x<=32 ? left : right-w;
    t->right += t->right==32 ? left : right-w;
}

// Master_64's Prison Steed correction. Match the stock navigation point, not
// the whole map, so an already corrected level or save isn't shifted twice.
void fixLadder(Byte** actors,int count) {
    for(int i=0;i<count;++i) {
        auto actor=actors[i];
        if(!actor) continue;
        auto xyz=reinterpret_cast<float*>(actor+336);
        if(xyz[0]==-2640 && xyz[1]==-2776 && xyz[2]==306.500030517578125f &&
           !wcscmp(materialName(actor),L"AutoLadder513")) {
            xyz[2]-=48;
            log("Prison Steed: corrected AutoLadder513");
            return;
        }
    }
}

using LevelTick = void (__thiscall *)(Byte*,int,float);

struct ScriptFrame {
    void* vtable;
    Byte* node;
    void* object;
    Byte* code;
    float* locals;
};
using Rand = void (__thiscall *)(void*,ScriptFrame*,int*);
Rand originalRand;
using RandomInt = int (__cdecl *)();
RandomInt randomInt;

double blinkChance(float dt) {
    // Preserve the probability of no blink over the same elapsed time.
    return -std::expm1(60*std::log(199.0/200)*dt);
}

// Core execRand uses appRand()%300: 110 of the 32768 native rolls yield zero.
// Match the exact sixty-Hz probability, without changing ordinary 60-Hz RNG.
double mongoChance(float dt) { return -std::expm1(60*std::log1p(-110.0/32768)*dt); }
bool mongoDropSite(ScriptFrame* frame) {
    auto node=frame->node;
    if(!node || !frame->locals || !getOuter || !sequenceName || !materialName ||
       *reinterpret_cast<int*>(node+80)!=32 || frame->code!=*reinterpret_cast<Byte**>(node+76)+16 ||
       memcmp(frame->code,"\x1d\x2c\x01\x00\x00\x16\x25\x16\x1b",9) ||
       memcmp(frame->code+13,"\x16\x04\x0b",3) || wcscmp(materialName(node),L"Tick")) return false;
    auto owner=getOuter(node);
    return owner && !wcscmp(materialName(owner),L"Mongo") && !wcscmp(sequenceName(frame->code+9),L"DropACrump");
}

// SpawnedGenericGeyser.TriggerGeyser.Tick waits six updates before
// PlayerInGeyser can call DamagePlayer. Preserve the native 0..6 property
// and subsequent TouchDelay timer; count elapsed 60-Hz steps only here.
namespace geyser {
Rand originalIncrement,originalLet;
struct Grace { unsigned index=0,name=0; int expected=0; double carry=0; };
std::map<void*,Grace> active;
void resetLevel(){active.clear();}
bool site(ScriptFrame* frame,bool reset) {
    auto node=frame->node;
    if(!node || !getOuter || !materialName || *reinterpret_cast<int*>(node+80)!=(reset?293:118) ||
       frame->code!=*reinterpret_cast<Byte**>(node+76)+(reset?231:110) ||
       frame->code[-1]!=(reset?0x0f:0xa5) || *frame->code!=1 ||
       (reset?frame->code[5]!=0x25:memcmp(frame->code+5,"\x16\x04\x0b",3)!=0) ||
       wcscmp(materialName(node),reset?L"TriggerFX":L"Tick")) return false;
    auto state=getOuter(node),cls=state?getOuter(state):nullptr;
    auto prop=*reinterpret_cast<Byte**>(frame->code+1);
    return state && cls && prop && !wcscmp(materialName(state),L"TriggerGeyser") &&
        !wcscmp(materialName(cls),L"SpawnedGenericGeyser") && getOuter(prop)==cls &&
        !wcscmp(materialName(prop),L"numTicks") && *reinterpret_cast<int*>(prop+76)==1012;
}
void __fastcall __attribute__((force_align_arg_pointer)) increment(void* self,void*,ScriptFrame* frame,int* result) {
    if(!site(frame,false) || !frame->locals || !self){originalIncrement(self,frame,result);return;}
    auto actor=static_cast<Byte*>(self);auto& ticks=*reinterpret_cast<int*>(actor+1012);int before=ticks;
    float dt=frame->locals[0];unsigned index=*reinterpret_cast<unsigned*>(actor+4),name=*reinterpret_cast<unsigned*>(actor+32);
    auto it=active.find(self);
    if(it!=active.end() && (it->second.index!=index || it->second.name!=name || it->second.expected!=before)){active.erase(it);it=active.end();}
    if(before<0 || before>=6 || !(dt>0 && dt<1.f/65)) {
        originalIncrement(self,frame,result);
        if(it!=active.end()){
            if(ticks>=6 || ticks!=before+1)active.erase(it);else it->second.expected=ticks;
        }
        return;
    }
    auto& g=active[self];g.index=index;g.name=name;g.carry+=60.0*dt;
    int advance=int(g.carry+1e-5);g.carry=std::max(0.0,g.carry-advance);
    originalIncrement(self,frame,result); // preserve native VM stack and postfix result
    if(ticks!=before+1){active.erase(self);return;}
    ticks=before+advance;g.expected=ticks;
    if(ticks>=6) active.erase(self);
    static bool seen;if(!seen){log("SpawnedGenericGeyser.Tick: elapsed-time damage grace active");seen=true;}
}
void __fastcall __attribute__((force_align_arg_pointer)) clear(void* self,void*,ScriptFrame* frame,int* result) {
    bool reset=site(frame,true);originalLet(self,frame,result);
    if(reset)active.erase(self);
}
bool install(Rand* natives) {
    originalIncrement=natives[0xa5];originalLet=natives[0x0f];
    DWORD inc=DWORD(increment),let=DWORD(clear);
    return originalIncrement && originalLet && writeBytes(natives+0xa5,&inc,4) && writeBytes(natives+0x0f,&let,4);
}
}

void __fastcall __attribute__((force_align_arg_pointer))
blinkRand(void* self,void*,ScriptFrame* frame,int* result) {
    // KWPawn.Tick: Rand(200)==0 && fBlinkingTime<=0. In memory the
    // package's compact references have expanded to four-byte pointers.
    auto node=frame->node;
    if(*frame->code==0x2c && frame->code[1]==200 &&
       *reinterpret_cast<int*>(node+80)==0x383 &&
       frame->code==*reinterpret_cast<Byte**>(node+76)+58 &&
       !std::memcmp(frame->code,"\x2c\xc8\x16\x25\x16\x18\x0b\x00\xb2\x01",10)) {
        static bool seen;
        if(!seen) { log("KWPawn.Tick: elapsed-time blink active"); seen=true; }
        frame->code+=3; // IntConstByte 200, EndFunctionParms
        // appRand has only 15 bits. At 4000 FPS the threshold is just
        // 2.46 rolls; resolve the fractional bin instead of rounding up to 3.
        double threshold=blinkChance(frame->locals[0])*32768;
        int roll=randomInt();
        *result=roll==int(threshold) ? randomInt()>=(threshold-roll)*32768 : roll>threshold;
    } else if(mongoDropSite(frame) && frame->locals[0]>0 && frame->locals[0]<1.f/65) {
        static bool seen;
        if(!seen) { log("Mongo.Tick: elapsed-time crumb drop active"); seen=true; }
        frame->code+=6; // IntConst 300, EndFunctionParms; only equality-to-zero use
        double threshold=mongoChance(frame->locals[0])*32768;
        int roll=randomInt();
        *result=roll==int(threshold) ? randomInt()>=(threshold-roll)*32768 : roll>threshold;
    } else originalRand(self,frame,result);
}

#include "dialogue.hpp"

struct Position { float x,y,z; };
StaticClass soundClass;
using Hear = void (__thiscall *)(void*,void*,int,void*,Position,Position,DWORD,DWORD);
Hear originalHear;

// Player emotes are hard references in SHGame.u, not DynamicLoadObject calls.
void __fastcall __attribute__((force_align_arg_pointer))
hear(void* self,void*,void* actor,int id,void* sound,Position location,Position params,DWORD a,DWORD b) {
    if(sound) {
        auto outer=getOuter(sound);
        auto packageName=outer?materialName(outer):L"";
        if(!_wcsicmp(packageName,L"AllDialog") || !_wcsnicmp(packageName,L"S2Dub",5)) {
            auto name=materialName(sound);
            if(missingVoice(name)) return;
            if(_wcsicmp(packageName,language::voice.pack().alias.c_str())) {
                if(auto selected=voiceAsset(soundClass(),name,0,nullptr)) sound=selected;
                else if(language::voice.russian()) return;
            }
        }
    }
    originalHear(self,actor,id,sound,location,params,a,b);
}

using Play = int (__thiscall *)(void*,int,int,float,float,int);
Play originalPlay;

int __fastcall __attribute__((force_align_arg_pointer))
play(void* mesh,void*,int channel,int sequence,float rate,float tween,int loop) {
    if(loop) {
        auto name=sequenceName(&sequence);
        if(!_wcsicmp(name,L"OpenedStatic") || !_wcsicmp(name,L"Page1TurnedStatic")) {
            auto owner=(*reinterpret_cast<ObjectProperty**>(mesh))[0x90/4](mesh);
            // A zero engine tween takes 100 ms. Keep the first update so
            // that AnimEnd activates the pose on the cutscene channel.
            if(owner && !_wcsnicmp(materialName(owner),L"SHMenuBook",10))
                tween=1e-8f;
        }
    }
    return originalPlay(mesh,channel,sequence,rate,tween,loop);
}
using StairUpdate = void (__thiscall *)(Byte*,Byte*,Position,float);
StairUpdate originalStairs;

// The visual pivot starts a stair transition one frame's travel into the
// tread. Normalize that first sample only. Collision and actual XYZ stay native.
void __fastcall __attribute__((force_align_arg_pointer))
stairs(Byte* self,void*,Byte* pawn,Position before,float dt) {
    if(pawn[65]==1 && dt>0 && dt<1.f/60) {
        auto& now=*reinterpret_cast<Position*>(pawn+336);
        float height=*reinterpret_cast<float*>(pawn+1568);
        float width=*reinterpret_cast<float*>(pawn+1572);
        if(height>0 && width>0 && std::abs(std::abs(now.z-before.z)-height)<1) {
            float factor=1/(60*dt);
            before.x=now.x+(before.x-now.x)*factor;
            before.y=now.y+(before.y-now.y)*factor;
        }
    }
    originalStairs(self,pawn,before,dt);
}

#include "camera.hpp"
#include "world.hpp"

namespace cameraInput {
Rand originalCast;
using Multiply=void (__thiscall *)(void*,ScriptFrame*,float*);
Multiply multiply;
struct Fraction {
    unsigned index=0,name=0,frame=0;
    int position=0;
    double rest=0;
};
struct Camera { Fraction axis[2]; };
struct Bottle { Fraction axis[3]; };
std::map<void*,Camera> cameras;
std::map<void*,Bottle> bottles;
void beginFrame(bool newLevel) {
    if(newLevel) { cameras.clear();bottles.clear(); }
    else if(world::spinFrame%120==0) {
        for(auto i=cameras.begin();i!=cameras.end();) {
            if(world::spinFrame-i->second.axis[0].frame>1 && world::spinFrame-i->second.axis[1].frame>1) i=cameras.erase(i);
            else ++i;
        }
        for(auto i=bottles.begin();i!=bottles.end();) {
            if(world::spinFrame-i->second.axis[0].frame>1 && world::spinFrame-i->second.axis[1].frame>1 && world::spinFrame-i->second.axis[2].frame>1) i=bottles.erase(i);
            else ++i;
        }
    }
}
int site(ScriptFrame* sf,int& position) {
    auto node=sf->node;
    if(!node || !sf->locals || !sf->object || !getOuter || !materialName || !sf->code) return -1;
    auto length=*reinterpret_cast<int*>(node+80);
    if(length!=672 && length!=694) return -1;
    auto code=*reinterpret_cast<Byte**>(node+76);
    if(!code) return -1;
    const bool x=length==672;
    const int normal=x?538:386,boss=x?572:594;
    if(sf->code!=code+normal && sf->code!=code+boss) return -1;
    position=int(sf->code-code);
    if(wcscmp(materialName(node),x?L"ApplyMouseXToDestYaw":L"ApplyMouseYToDestPitch") ||
       !getOuter(node) || wcscmp(materialName(getOuter(node)),L"BaseCam")) return -1;
    const Byte* operand=sf->code;
    if(operand[0]!=0x44 || operand[1]!=0xab || operand[2]!=1 || operand[7]!=0x36 ||
       operand[12]!=1 || operand[17]!=0x16 || operand[18]!=0x16) return -1;
    auto first=*reinterpret_cast<void* const*>(operand+3), second=*reinterpret_cast<void* const*>(operand+8), third=*reinterpret_cast<void* const*>(operand+13);
    const auto property=[&](void* p,const wchar_t* name,const wchar_t* cls) {
        return p && getOuter(p) && !wcscmp(materialName(p),name) && !wcscmp(materialName(getOuter(p)),cls);
    };
    return property(first,x?L"fMouseDeltaX":L"fMouseDeltaY",L"BaseCam") &&
           property(second,L"fRotSpeed",L"CamSettings") &&
           property(third,L"CurrentSet",L"BaseCam") ? (x?0:1) : -1;
}
int step(Fraction& f,float value,unsigned index,unsigned name,unsigned frame,int position) {
    if(f.index!=index || f.name!=name || f.position!=position || frame-f.frame>1) f=Fraction{};
    f.index=index;f.name=name;f.frame=frame;f.position=position;
    // Zero input emits no movement; keep the fractional part for sparse mouse events.
    if(value==0) return 0;
    double exact=double(value)+f.rest;
    int whole=static_cast<int>(exact);
    f.rest=exact-whole;
    return whole;
}
int bottleSite(ScriptFrame* sf,int& position,Byte*& pawn) {
    auto node=sf->node;
    if(!node || !sf->locals || !sf->object || !getOuter || !materialName || !sf->code ||
       *reinterpret_cast<int*>(node+80)!=170) return -1;
    auto code=*reinterpret_cast<Byte**>(node+76);
    if(!code || (sf->code!=code+43 && sf->code!=code+83 && sf->code!=code+123)) return -1;
    position=int(sf->code-code);
    auto state=getOuter(node),owner=state?getOuter(state):nullptr;
    if(!state || !owner || wcscmp(materialName(node),L"Tick") ||
       wcscmp(materialName(state),L"stateBeingThrown") || wcscmp(materialName(owner),L"PotionBottleController")) return -1;
    const Byte* op=sf->code;
    if(op[0]!=0x44 || op[1]!=0xab || op[2]!=0x19 || op[3]!=0x2e ||
       op[8]!=1 || op[13]!=5 || op[14]!=0 || op[15]!=4 || op[16]!=1 ||
       op[21]!=0 || op[26]!=0x16 || op[27]!=0x16) return -1;
    auto cls=*reinterpret_cast<void* const*>(op+4);
    auto field=*reinterpret_cast<Byte* const*>(op+9);
    auto speed=*reinterpret_cast<void* const*>(op+17),delta=*reinterpret_cast<void* const*>(op+22);
    if(!cls || !field || !speed || !delta ||
       wcscmp(materialName(cls),L"PotionBottles") ||
       wcscmp(materialName(field),L"Pawn") || !getOuter(field) || wcscmp(materialName(getOuter(field)),L"Controller") ||
       wcscmp(materialName(speed),L"RotSpeed") || getOuter(speed)!=cls ||
       wcscmp(materialName(delta),L"DeltaTime") || getOuter(delta)!=node ||
       *reinterpret_cast<int*>(static_cast<Byte*>(delta)+76)!=0) return -1;
    pawn=*reinterpret_cast<Byte**>(static_cast<Byte*>(sf->object)+*reinterpret_cast<int*>(field+76));
    return pawn?(position-43)/40:-1;
}
void __fastcall __attribute__((force_align_arg_pointer)) cast(void* self,void*,ScriptFrame* sf,int* result) {
    int position=0,axis=site(sf,position);
    Byte* pawn=nullptr;
    const bool bottle=axis<0;
    if(bottle) axis=bottleSite(sf,position,pawn);
    if(axis<0) { originalCast(self,sf,result); return; }
    float dt=sf->locals[0];
    auto actor=static_cast<Byte*>(sf->object);
    if(!(dt>0 && dt<1.f/65)) {
        if(bottle) bottles.erase(actor);
        else if(auto existing=cameras.find(actor);existing!=cameras.end()) existing->second.axis[axis]=Fraction{};
        originalCast(self,sf,result);
        return;
    }
    // Same native FloatToInt operand evaluation, preserving fractional rotation
    // across fast frames instead of discarding it before the rotator addition.
    auto start=sf->code;sf->code+=2;
    float exact=0;multiply(sf->object,sf,&exact);
    if(!std::isfinite(exact) || std::abs(exact)>1.e8f) {
        if(bottle) bottles.erase(actor);else cameras.erase(actor);
        sf->code=start;originalCast(self,sf,result);return;
    }
    auto& frac=bottle?bottles[actor].axis[axis]:cameras[actor].axis[axis];
    auto identity=bottle?pawn:actor;
    *result=step(frac,exact,*reinterpret_cast<unsigned*>(identity+4),
        *reinterpret_cast<unsigned*>(identity+32),world::spinFrame,position);
    static bool seen,bottleSeen;
    if(bottle && !bottleSeen) { log("PotionBottleController: fractional thrown rotation active");bottleSeen=true; }
    if(!bottle && !seen) { log("BaseCam: fractional mouse and stick rotation active");seen=true; }
}
bool install(Rand* natives) {
    originalCast=natives[0x39];multiply=reinterpret_cast<Multiply>(natives[0xab]);
    DWORD hook=DWORD(cast);
    return originalCast && multiply && writeBytes(natives+0x39,&hook,4);
}
}

#include "factory.hpp"
#include "cheats.hpp"
#include "air_attack.hpp"
#include "difficulty.hpp"
namespace pad { void tick(float); }
namespace tutorial { void repairSkippedAction(); }
namespace bindings { void consoleKey(Byte*); }

void __fastcall tickWorld(Byte* level,LevelTick* table,float elapsed) {
    static Byte* lastInfo;
    auto actors=*reinterpret_cast<Byte***>(level+48);
    completion::level=reinterpret_cast<ue::Level*>(level);
    cheats::restore();
    world::beginSpinFrame(actors[0]!=lastInfo);
    cameraInput::beginFrame(actors[0]!=lastInfo);
    if(actors[0]!=lastInfo) {
        geyser::resetLevel();
        airAttack::resetLevel();
        airAttack::install();
        difficulty::refreshFairyClass();
        lastInfo=actors[0];
        camera::pending=true;
        bindings::consoleKey(display::viewportPtr);
        fixLadder(actors,*reinterpret_cast<int*>(level+52));
    }
    // OnGameMinimize pauses even the front end. OnGameMaximize skips
    // ShowMaximized if any GUI page is open, leaving the book frozen on reset.
    if(display::restoreBook && display::window && GetForegroundWindow()==display::window) {
        display::restoreBook=false;
        if(display::viewportPtr && *reinterpret_cast<void**>(actors[0]+1272) &&
           !_wcsicmp(materialName(getOuter(actors[0])),L"Book_FrontEnd")) {
            using Exec=int (__thiscall *)(Byte*,const wchar_t*,void*);
            auto output=reinterpret_cast<void**>(GetProcAddress(GetModuleHandleW(L"Core.dll"),"?GLog@@3PAVFOutputDevice@@A"));
            auto viewport=display::viewportPtr+48; // UPlayer's FExec subobject
            if(output && *output) (*reinterpret_cast<Exec**>(viewport))[0](viewport,L"ShowMaximized",*output);
        }
    }
    pad::tick(elapsed);
    dialogue::elapsed=elapsed;
    airAttack::resetIfNotPlayer();
    table[0x74/4](level,2,elapsed);
    airAttack::finishTick();
    if(findObject) tutorial::repairSkippedAction();
    camera::afterTick(display::viewportPtr);
}

#include "art.hpp"

bool engine(Byte* b) {
    nativeFonts=reinterpret_cast<FontCache**>(b+0x4e3e18);
    auto table=reinterpret_cast<DWORD*>(b+0x354e78);
    canvasTile=reinterpret_cast<CanvasTile>(table[0x74/4]);
    DWORD cardHook=DWORD(drawCard);
    if(!writeBytes(table+0x74/4,&cardHook,4)) return false;
    measure=reinterpret_cast<Measure>(table[0x94/4]);
    print=reinterpret_cast<Print>(table[0x98/4]);
    stretched=reinterpret_cast<StretchTile>(table[0x9c/4]);
    DWORD hooks[]={DWORD(measureScaled),DWORD(printScaled),DWORD(stretchFrame)};
    if(!writeBytes(table+0x94/4,hooks,sizeof hooks)) return false;
    for(int site : {0xfafcd,0xfb0c3,0xfb1ab,0xfb2a1})
        if(!branch(b+site,printText,5)) return false;
    wrappedPrint=reinterpret_cast<WrappedPrint>(b+0x20f9);
    drawTile=reinterpret_cast<DrawTile>(b+0x1b6780);
    auto core=GetModuleHandleW(L"Core.dll");
    materialClass=(StaticClass)(void*)GetProcAddress(GetModuleHandleW(L"Engine.dll"),
        "?StaticClass@UMaterial@@SAPAVUClass@@XZ");
    textureClass=(StaticClass)(void*)GetProcAddress(GetModuleHandleW(L"Engine.dll"),
        "?StaticClass@UTexture@@SAPAVUClass@@XZ");
    findObject=(FindObject)(void*)GetProcAddress(core,
        "?StaticFindObject@UObject@@SAPAV1@PAVUClass@@PAV1@PBGH@Z");
    loadObject=(LoadObject)(void*)GetProcAddress(core,
        "?StaticLoadObject@UObject@@SAPAV1@PAVUClass@@PAV1@PBG2KPAVUPackageMap@@@Z");
    materialName=(GetName)(void*)GetProcAddress(core,"?GetName@UObject@@QBEPBGXZ");
    getOuter=reinterpret_cast<ObjectProperty>(DWORD(GetProcAddress(core,"?GetOuter@UObject@@QBEPAV1@XZ")));
    if(!materialName || !loadObject || !getOuter) return false;
    auto playSlot=reinterpret_cast<Play*>(b+0x364f18+0xac);
    originalPlay=*playSlot;
    sequenceName=reinterpret_cast<GetName>(DWORD(GetProcAddress(core,"??DFName@@QBEPBGXZ")));
    Play playHook=reinterpret_cast<Play>(DWORD(play));
    if(!sequenceName || !writeBytes(playSlot,&playHook,4)) log("Book hold hook failed");
    if(language::installed) {
        if(!art::install(b,core)) log("Live texture hook failed");
        soundClass=reinterpret_cast<StaticClass>(DWORD(GetProcAddress(GetModuleHandleW(L"Engine.dll"),
            "?StaticClass@USound@@SAPAVUClass@@XZ")));
        originalHear=reinterpret_cast<Hear>(b+0xb9fb);
        if(!soundClass || !branch(b+0x1daff4,hear,5)) log("Voice playback hook failed");
    }
    // Replace push 2; call [edx+74h]. ECX is ULevel, EDX its vtable.
    if(!factory::install(b)) log("Factory lighting hook failed");
    if(std::memcmp(b+0x122ff0,"\x6a\x02\xff\x52\x74",5) || !world::install(b) ||
       !branch(b+0x122ff0,tickWorld,5)) return false;
    // Only ULevel::Tick references this lower bound. Keep the engine's
    // original fallback for zero/negative time and its upper stall limit.
    if(!writeBytes(b+0x3708a0,&world::minimumDelta,sizeof world::minimumDelta)) return false;
    log("World simulation: native frame delta");
    auto natives=reinterpret_cast<Rand*>(GetProcAddress(core,"?GNatives@@3PAP8UObject@@AEXAAUFFrame@@QAX@ZA"));
    randomInt=reinterpret_cast<RandomInt>(DWORD(GetProcAddress(core,"?appRand@@YAHXZ")));
    if(natives && randomInt && natives[0xa7] &&
       verify(L"KWGame.u","76a76aabdd6eb192ba5b3b6b9a0a34436774bc2e79211873f7763f7a6094f12e")) {
        if(!dialogue::install(natives)) log("Dialogue slide hook failed");
        if(!camera::install(natives)) log("Camera hook failed");
        if(!geyser::install(natives)) log("Geyser damage grace hook failed");
        if(!cameraInput::install(natives)) log("Camera fractional input hook failed");
        if(!airAttack::installDamageHooks(natives,core)) log("Air attack damage hooks unavailable");
        if(!difficulty::install(natives,core)) log("Difficulty hooks unavailable");
        else {
            log("Difficulty: damage modifiers available");
            if(!difficulty::installCheckpoints(natives,core,b)) log("Difficulty: no-checkpoint hooks unavailable");
            else log("Difficulty: no checkpoints in the two hardest modes");
        }
        if(!airAttack::installLandingHook(b)) log("Air attack ground landing hook unavailable");
        originalRand=natives[0xa7];
        DWORD hook=DWORD(blinkRand);
        if(!writeBytes(natives+0xa7,&hook,4)) log("Blink hook failed");
    } else log("Unsupported blink script");
    afterProjection = b+0x197f88;
    afterOverlay = b+0x1b67d7;
    return branch(b+0xfa31a,cachedText,5) &&
           branch(b+0xfa4ed,stripX,8) &&
           edit(b,0xfa25e,{0xb8,0,0x40,0,0,0x90}) && // scratch width, not viewport width
           branch(b+0x197f7e,projection,10,true) &&
           branch(b+0x1b67d1,overlay,6,true) &&
           branch(b+0xfb510,printText,5) &&
           branch(b+0xf9648,canvasWidth,6) &&
           edit(b,0xf9762,{0x8b,0x53,0x64,0x90,0x90,0x90}) &&
           edit(b,0xf9874,{0x8b,0x53,0x64,0x90,0x90,0x90});
}

using GetClass = void* (__thiscall *)(void*);
struct FStringView {const wchar_t* data; int size,capacity;};
namespace tutorial { bool skipBook(); }
#include "bindings.hpp"
using GetStyle = void* (__thiscall *)(void*,const FStringView&);
using DrawStyle = void (__thiscall *)(void*,void*,int,float,float,float,float);
using DrawCaption = void (__thiscall *)(void*,void*,int,float,float,float,float,int,const wchar_t*);
GetClass objectClass;
GetStyle getStyle;
DrawStyle drawStyle;
DrawCaption drawCaption;
DWORD* importSlot(HMODULE module,const char* name,const char* library="kernel32.dll");

struct HudOption {
    Byte* controller=nullptr;
    float x,y,w,h;
    bool pressed=false;
    bool hover() const {
        auto mx=*reinterpret_cast<float*>(controller+0xac);
        auto my=*reinterpret_cast<float*>(controller+0xb0);
        return mx>=x && mx<x+w && my>=y && my<y+h;
    }
};

#include "gamepad.hpp"
#include "tutorial.hpp"
#include "options.hpp"
#include "console.hpp"
#include "puss.hpp"
enum Setting { Mode, RefreshRate, Hud, Scale, Sharpness, TextLanguage, VoiceLanguage, Typeface, SkipMovies, SkipBook, ImprovedPuss, Difficulty,
               Sensitivity, PadLink, Extra, PadButton=Extra+advancedConfig::count };
struct Choice : HudOption {
    int setting;
    explicit Choice(int id=Extra):setting(id) {}
    bool enabled() const {
        if(setting==Difficulty) return difficulty::installed;
        if(setting==RefreshRate) return display::mode==display::fullscreen;
        if(setting==Sharpness) return scale::device && scale::percent>100;
        return setting!=Scale || scale::device;
    }
    int selected() const {
        if(setting==Sensitivity) return pad::sensitivity/25-1;
        if(setting>=PadButton) return pad::buttons[setting-PadButton].action;
        if(setting>=Extra) return advancedConfig::fields[setting-Extra].index;
        if(setting==TextLanguage) return language::text.selected;
        if(setting==VoiceLanguage) return language::voice.selected;
        if(setting==Typeface) return language::fontIndex;
        if(setting==SkipMovies || setting==SkipBook) return tutorial::skip[setting-SkipMovies];
        if(setting==ImprovedPuss) return puss::improved;
        if(setting==Difficulty) return difficulty::mode;
        if(setting==Mode) return display::mode;
        if(setting==RefreshRate) return display::rateIndex();
        if(setting==Hud) return edges ? 0 : 1;
        if(setting==Sharpness) return scale::sharpness/10;
        return (scale::percent-100)/scale::step;
    }
    void select(int item) {
        if(!enabled() || item<0 || item>=count || (item==selected() && setting!=Extra)) return;
        if(setting==Sensitivity) {
            wchar_t value[8];
            swprintf(value,8,L"%d",(item+1)*25);
            if(WritePrivateProfileStringW(L"Gamepad",L"Sensitivity",value,settings)) pad::sensitivity=(item+1)*25;
            else log("Cannot save gamepad sensitivity");
        }
        else if(setting>=PadButton) pad::bind(setting-PadButton,item);
        else if(setting>=Extra) {
            advancedConfig::select(setting-Extra,item);
            if(display::window) PostMessageW(display::window,display::updateSettings,setting-Extra,0);
        }
        else if(setting==TextLanguage) { language::text.select(item); language::loadFont(); }
        else if(setting==VoiceLanguage) language::voice.select(item);
        else if(setting==SkipMovies || setting==SkipBook) {
            int i=setting-SkipMovies;
            if(WritePrivateProfileStringW(L"Game",tutorial::keysIntro[i],item?L"1":L"0",settings))
                tutorial::skip[i]=item;
            else log("Unable to save skip setting");
        }
        else if(setting==ImprovedPuss) puss::select(item);
        else if(setting==Difficulty) difficulty::select(item);
        else if(setting==Typeface) {
            if(WritePrivateProfileStringW(L"Language",L"Font",language::fonts[item],settings))
                language::loadFont();
            else log("Unable to save font choice");
        }
        else if(setting==Mode) {
            if(display::window) PostMessageW(display::window,display::change,item,0);
        } else if(setting==RefreshRate) display::chooseRate(item);
        else if(setting==Hud) {
            edges=item==0;
            if(!WritePrivateProfileStringW(L"HUD",L"Position",edges?L"Screen Edges":L"Centered",settings))
                log("Unable to save HUD position");
        } else if(setting==Sharpness) scale::setSharpness(item*10);
        else scale::select(100+item*scale::step);
    }
    int pending=-1;
    void toggle() {
        if(open || !enabled()) { close(); return; }
        open=true;
        pending=-1;
        first=std::clamp(selected()-1,0,count-rows);
    }

    int count=1, rows=1;
    void setCount(int n) {
        if(n==count) return;
        close();
        first=0;
        count=n;
        rows=std::min(count,8);
    }
    float scrollWidth() const { return count>rows ? bar() : 0; }
    enum Hit { outside=-7, field, previous, next, pageUp, pageDown, thumb };
    bool open=false;
    int first=0, down=outside;
    // SHOptionsBtnSolid has a nine-pixel client inset on all sides.
    float inset=9;
    float line=27, dragOffset=0;
    float arrowWidth() const { return h; }
    float bar() const { return h*(.05f/.037f); }
    float span() const { return rows*line+2*inset; }
    float top() const { return float(int(y+h+span()>inset*98 ? y-span()-1 : y+h+1)); }
    float track() const { return span()-2*bar(); }
    float grip() const { return track()*rows/count; }
    float gripTop() const { return top()+bar()+track()*first/count; }
    float mouseY() const { return *reinterpret_cast<float*>(controller+0xb0); }
    void close() { open=pressed=false; down=outside; pending=-1; }
    void scroll(int delta) { first=std::clamp(first+delta,0,count-rows); }
    void drag() {
        if(pressed && down==thumb && track()>0) {
            float pos=(mouseY()-dragOffset-top()-bar())*count/track();
            first=std::clamp(int(pos+.5f),0,count-rows);
        }
    }
    int hit() const {
        if(hover()) return field;
        if(!open) return outside;
        float dx=*reinterpret_cast<float*>(controller+0xac)-x;
        float dy=mouseY()-top();
        if(dx<0 || dx>=w || dy<0 || dy>=span()) return outside;
        if(dx>=w-scrollWidth()) {
            if(dy<bar()) return previous;
            if(dy>=span()-bar()) return next;
            if(mouseY()<gripTop()) return pageUp;
            if(mouseY()>=gripTop()+grip()) return pageDown;
            return thumb;
        }
        if(dy<inset || dy>=span()-inset) return outside;
        return first+int((dy-inset)/line);
    }
    bool input(Byte key,Byte action) {
        if(open && key==VK_ESCAPE) {
            if(action==3) close();
            return true;
        }
        if(open && (key==236 || key==237)) {
            if(action==1) { pending=-1; scroll(key==236 ? -1 : 1); }
            return true;
        }
        if(open && (key==VK_UP || key==VK_DOWN || key==VK_LEFT || key==VK_RIGHT)) {
            if(action==1) {
                int step=key==VK_UP || key==VK_LEFT ? -1 : 1;
                pending=std::clamp((pending<0 ? selected() : pending)+step,0,count-1);
                first=std::clamp(first,std::max(0,pending-rows+1),std::min(pending,count-rows));
            }
            return true;
        }
        if(open && key==VK_RETURN) {
            if(action==3) { if(pending>=0) select(pending); close(); }
            return true;
        }
        if(key!=1) return false;
        int target=hit();
        if(action==1) {
            if(!open && target!=field) return false;
            pending=-1;
            if(target==thumb) dragOffset=mouseY()-gripTop();
            down=target;
            pressed=true;
        }
        if(!pressed) return false;
        if(action==3) {
            drag();
            pressed=false;
            if(down==thumb) return true;
            if(target!=down || target==outside) close();
            else if(target==field) {
                toggle();
            } else if(target==previous || target==next) scroll(target==previous ? -1 : 1);
            else if(target==pageUp || target==pageDown) scroll(target==pageUp ? -rows : rows);
            else {
                select(target);
                close();
            }
        }
        return true;
    }
};
Choice modeButton{Mode},rateButton{RefreshRate},option{Hud},renderOption{Scale},sharpOption{Sharpness};
Choice textLanguage{TextLanguage},voiceLanguage{VoiceLanguage},typeface{Typeface};
Choice skipMovies{SkipMovies},skipBook{SkipBook},improvedPuss{ImprovedPuss},difficultyChoice{Difficulty};
Choice extra[advancedConfig::count];
Choice sensitivity{Sensitivity},padLink{PadLink},padButtons[std::size(pad::buttons)];
std::vector<Choice*> choices;
using namespace advancedConfig;
Page activePage=Video;

void showPage(Page page) {
    for(auto c:choices) c->close();
    activePage=page;
    choices.clear();
    if(page==Video) choices={&modeButton,&rateButton,&option,&renderOption};
    if(page==Controls && language::installed) {
        textLanguage.setCount(language::packs.size());
        voiceLanguage.setCount(language::packs.size());
        choices={&textLanguage,&voiceLanguage};
    }
    if(page==Controls) {
        typeface.setCount(3);
        choices.push_back(&typeface);
    }
    for(int i=0;i<advancedConfig::count;i++) if(fields[i].page==page) {
        extra[i].setting=Extra+i;
        extra[i].setCount(fields[i].count());
        choices.push_back(&extra[i]);
        if(page==Video && i==0) {
            sharpOption.setCount(11);
            choices.push_back(&sharpOption);
        }
    }
    if(page==Controls) {
        skipMovies.setCount(2);
        skipBook.setCount(2);
        choices.push_back(&skipMovies);
        choices.push_back(&skipBook);
        improvedPuss.setCount(2);
        choices.push_back(&improvedPuss);
        difficultyChoice.setCount(difficulty::Count);
        choices.push_back(&difficultyChoice);
        sensitivity.setCount(10);
        choices.push_back(&sensitivity);
        choices.push_back(&padLink);
    }
    if(page==Gamepad) for(int i=0;i<int(std::size(padButtons));i++) {
        padButtons[i].setting=PadButton+i;
        padButtons[i].setCount(std::size(pad::labels));
        choices.push_back(&padButtons[i]);
    }
}
int pageFor(const wchar_t* name) {
    if(!wcscmp(name,L"Tab_OptionsVideo") || !wcscmp(name,L"Tab_InGameOptionsVideo")) return Video;
    if(!wcscmp(name,L"Tab_OptionsGame")) return Controls;
    if(!wcscmp(name,L"Tab_OptionsSound")) return Audio;
    return -1;
}
int tabId=-1;
int indexOf(Choice* c) { return int(std::find(choices.begin(),choices.end(),c)-choices.begin()); }
HudOption advancedButton,doneButton,tabs;
int focus=0;
bool keyboardFocus;
void *videoStyle,*videoButton;
void leaveAdvanced() {
    advanced=false;
    for(auto c:choices) c->close();
    doneButton.pressed=advancedButton.pressed=false;
    focus=0;
    keyboardFocus=false;
}

// Native tabs draw their labels before the corresponding values. The Game
// bindings have the label on the left; other fields have it directly above.
struct OptionHover {
    float left,x,y;
    bool matched;
    bool matches(float l,float t,float w,float h) const {
        if(w<=0 || h<=0) return false;
        if(y>=t && y<t+h) return left>=l+w && left<l+w+h;
        return x>=l && x<l+w && y>=t+h && y<t+2*h;
    }
};
OptionHover* nativeHover;
void __fastcall drawOptionName(void* style,void*,Byte* canvas,int state,float x,float y,float w,float h,
                               int align,const wchar_t* caption) {
    if(nativeHover && state!=4 && nativeHover->matches(x,y,w,h)) {
        nativeHover->matched=true;
        state=1;
    }
    drawCaption(style,canvas,state,x,y,w,h,align,caption);
}
void __fastcall drawOptionValue(void* style,void*,Byte* canvas,int state,float x,float y,float w,float h,
                                int align,const wchar_t* caption) {
    if(nativeHover && nativeHover->matched && state==1) state=0;
    drawCaption(style,canvas,state,x,y,w,h,align,caption);
}

// Keep the real book, tabs and Back button. Run the Video tab's normal draw
// for its current font, style and arrow, suppressing just that tab's tiles.
extern "C" void __attribute__((force_align_arg_pointer))
drawTab(Byte* panel,Byte* canvas) {
    auto table=*reinterpret_cast<void***>(panel);
    using Draw=void (__thiscall *)(Byte*,Byte*);
    OptionHover hover{};
    if(objectClass && materialName && pageFor(materialName(objectClass(panel)))>=0) {
        hideVideoTiles=advanced;
        auto controller=*reinterpret_cast<Byte**>(panel+0x2c);
        if(!advanced && controller) {
            // LookUnderCursor's current component, not the mouse's position
            // within it. Hovering the far edge must select the same caption.
            if(auto widget=*reinterpret_cast<Byte**>(controller+0x10c)) {
                auto b=reinterpret_cast<float*>(widget+0xa8);
                hover={b[0],(b[0]+b[2])/2,(b[1]+b[3])/2,false};
                nativeHover=&hover;
            }
        }
    }
    reinterpret_cast<Draw>(table[0x70/4])(panel,canvas);
    nativeHover=nullptr;
    hideVideoTiles=false;
}
extern "C" int __attribute__((force_align_arg_pointer))
hudInput(Byte* controller,Byte* key,Byte* action,float* delta=nullptr) {
    // WinDrv also sends Joy1..16 (POV 212..215). NativeKeyEvent treats
    // POV right as Cancel, popping even the root page behind padMenu.
    if(pad::connected && *key>=200 && *key<=215) return 1;
    // The absolute cursor is handled in WinDrv. Scale relative axes by the same ratios.
    if(*key==228 || *key==229) {
        if(delta && display::menuVisible && display::viewportPtr)
            *delta*=*key==228 ? *reinterpret_cast<int*>(display::viewportPtr+0x8c)/1920.f
                              : *reinterpret_cast<int*>(display::viewportPtr+0x90)/1080.f;
        return 0;
    }
    // Let SHPotionSelectMenu handle its normal Escape press (unpause and close).
    if(*action==1 && display::viewportPtr && objectClass && materialName) {
        auto input=*reinterpret_cast<Byte**>(display::viewportPtr+0x70);
        if(input && tutorial::bound(bindings::command(input,*key),bindings::potion)) {
            int count=*reinterpret_cast<int*>(controller+0x54);
            auto stack=*reinterpret_cast<void***>(controller+0x50);
            if(count>0 && stack[count-1] && !wcscmp(materialName(objectClass(stack[count-1])),L"SHPotionSelectMenu"))
                *key=VK_ESCAPE;
        }
    }
    if(!hudOptionActive || hudListVisible || option.controller!=controller) {
        leaveAdvanced();
        return 0;
    }
    auto click=[&](HudOption& btn) {
        if(*action==1) btn.pressed=btn.hover();
        if(*action!=3 || !btn.pressed) return false;
        btn.pressed=false;
        return btn.hover();
    };
    if(!advanced) {
        if(*key!=1 || (!advancedButton.pressed && (*action!=1 || !advancedButton.hover()))) return 0;
        if(click(advancedButton) && tabId>=0) { showPage(Page(tabId)); advanced=true; }
        return 1;
    }
    for(auto c:choices) if(c->open) {
        c->input(*key,*action);
        return 1;
    }
    auto back=[] {
        if(activePage==Gamepad) { showPage(Controls); focus=indexOf(&padLink); }
        else leaveAdvanced();
    };
    if(*key==VK_ESCAPE && *action==3) { back(); return 1; }
    if(*key==1) {
        keyboardFocus=false;
        if(*action==1 && tabs.hover()) { leaveAdvanced(); return 0; }
        if(click(doneButton)) { back(); return 1; }
        if(activePage==Controls && click(padLink)) { showPage(Gamepad); focus=0; return 1; }
        for(auto c:choices) if(c!=&padLink && c->enabled() && c->input(*key,*action)) {
            focus=indexOf(c);
            return 1;
        }
    }
    int n=int(choices.size());
    if(!n) return 1;
    if(focus>=n) focus=0;
    if(*action==1) {
        if(*key==VK_UP || *key==VK_DOWN || *key==VK_TAB || *key==VK_LEFT || *key==VK_RIGHT)
            keyboardFocus=true;
        if(*key==VK_UP || *key==VK_DOWN || *key==VK_TAB)
            do { focus=(focus+(*key==VK_UP ? n-1 : 1))%n; } while(!choices[focus]->enabled());
        if((*key==VK_LEFT || *key==VK_RIGHT) && choices[focus]!=&padLink) {
            auto c=choices[focus];
            int item=c->selected();
            bool left=*key==VK_LEFT;
            if(item==c->count) item=left?0:c->count-1; // Custom has no row
            c->select((item+(left?c->count-1:1))%c->count);
        }
    }
    if(*key==VK_RETURN && *action==3) {
        if(choices[focus]==&padLink) { showPage(Gamepad); focus=0; }
        else choices[focus]->toggle();
    }
    return 1;
}

void padFocus(int dx,int dy) {
    int n=int(choices.size());
    if(!n) return;
    keyboardFocus=true;
    if(dx) {
        int next=focus^1;
        if(next<n && choices[next]->enabled()) focus=next;
    } else {
        int rows=(n+1)/2;
        for(int i=1;i<=rows;++i) {
            int next=2*((focus/2+rows+dy*i)%rows)+(focus%2);
            if(next<n && choices[next]->enabled()) { focus=next; break; }
        }
    }
}

bool posterGallery;
void posterFrame(Byte* controller,Byte* canvas) {
    auto hot=*reinterpret_cast<Byte**>(controller+0x10c);
    if(!hot || hot[0x34]!=1 || !canvasTile || !textureClass || !findObject) return;
    auto b=reinterpret_cast<float*>(hot+0xa8);
    if(b[3]-b[1]<=b[2]-b[0]) return; // Back has its own hover style.
    auto white=findObject(textureClass(),nullptr,L"Engine.WhiteSquareTexture",0);
    if(!white) return;
    float line=std::max(2.f,textScale(canvas)*3);
    auto edge=[&](float x,float y,float w,float h) {
        canvasTile(canvas,white,x,y,w,h,0,0,1,1,0,{{1,.8f,.12f,1}},{});
    };
    float w=b[2]-b[0],h=b[3]-b[1];
    edge(b[0]-line,b[1]-line,w+2*line,line);
    edge(b[0]-line,b[3],w+2*line,line);
    edge(b[0]-line,b[1],line,h);
    edge(b[2],b[1],line,h);
}

// Before GUI PreDraw: use last frame's button centers, never retain page objects.
extern "C" void __attribute__((force_align_arg_pointer))
padMenu(Byte* controller,Byte* canvas,Byte* vp) {
    using namespace pad;
    int count=*reinterpret_cast<int*>(controller+0x54);
    struct Clear { ~Clear(){ targets.clear(); } } clear;
    posterGallery=false;
    if(count<=0 || !nativeKey || !objectClass || !materialName) return;
    auto page=(*reinterpret_cast<Byte***>(controller+0x50))[count-1];
    if(!page) return;
    auto p=sample();
    WORD bits=mask(p),press=bits&~previous;
    previous=bits;
    Byte dir=direction(p,GetTickCount());
    if(!active) return;
    auto type=materialName(objectClass(page));
    posterGallery=!_wcsicmp(type,L"ShWantedPosterMenuGUIPage");
    bool fullPoster=!_wcsicmp(type,L"SHInGameMenuPosterPopUp") || !_wcsicmp(type,L"SHInGameWantedPoster");
    if(!posterGallery && !fullPoster && !press && !dir) return;
    auto tap=[&](Byte code){
        Byte action=1;
        nativeKey(controller,&code,&action,0);
        action=3;
        nativeKey(controller,&code,&action,0);
    };
    int width=*reinterpret_cast<int*>(canvas+0x64),height=*reinterpret_cast<int*>(canvas+0x68);
    float x=*reinterpret_cast<float*>(controller+0xac),y=*reinterpret_cast<float*>(vp+0x44);
    int dx=(dir==VK_RIGHT)-(dir==VK_LEFT),dy=(dir==VK_DOWN)-(dir==VK_UP);
    int shoulder=bool(press&XINPUT_GAMEPAD_RIGHT_SHOULDER)-bool(press&XINPUT_GAMEPAD_LEFT_SHOULDER);
    auto hot=*reinterpret_cast<Byte**>(controller+0x10c);
    // A poster click can replace the page. MouseReleased continues using
    // the old component after OnClick, so dispatch the delegate directly.
    if(fullPoster) {
        if(!findObject || !click) return;
        auto button=field(page,type,L"PosterBtn");
        if(!button || button[0x34]==4) return;
        if(hot!=button) move(controller,vp,width,x,y);
        if(press&(XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_B|XINPUT_GAMEPAD_START)) click(button,button);
        return;
    }
    if(posterGallery && (!hot || hot==page || hot[0x34]!=1)) {
        if(auto target=posterTarget(x,y)) move(controller,vp,width,target->x,target->y);
        if(press&XINPUT_GAMEPAD_A) return;
    }
    if(!press && !dir) return;
    if(press&XINPUT_GAMEPAD_A) {
        if(posterGallery) {
            if(click && hot && hot[0x34]==1 && *reinterpret_cast<Byte**>(hot+0x30)==page) click(hot,hot);
            return;
        }
        if(!_wcsicmp(type,L"ShInGameMenuGUIPage")) return; // page turn
        if(!_wcsicmp(type,L"ShInGameMenuControls") && hot && findObject && click &&
           hot==field(page,type,L"btnWanterPoster")) {
            click(hot,hot);
            return;
        }
    }
    bool potion=!_wcsicmp(type,L"SHPotionSelectMenu"),shop=!_wcsicmp(type,L"DriveThroughMenu");
    if((press&XINPUT_GAMEPAD_B) && click && findObject && isA) {
        static auto dialog=findObject(nullptr,nullptr,L"SHGame.SHPageYesNo",0);
        if(dialog && isA(page,dialog)) if(auto no=field(page,L"SHPageYesNo",L"btnNo")) {
            click(no,no);
            return;
        }
    }
    if((shop || potion) && click && findObject) {
        auto activate=[&](Text name) {
            if(auto widget=field(page,type,name)) click(widget,widget);
        };
        if(press&XINPUT_GAMEPAD_B || (potion && (actions(press)&(1u<<Potion)))) return activate(L"btnCancel");
        if(shop && press&XINPUT_GAMEPAD_Y) return activate(L"btnHelp");
        if(shop && press&XINPUT_GAMEPAD_X) return activate(L"btnAccept");
        if(potion && press&XINPUT_GAMEPAD_A) return activate(L"btnAccept");
        if((shop && shoulder) || (potion && (shoulder || dir))) {
            int index=0;
            if(potion) {
                auto selected=static_cast<Byte*>(findObject(nullptr,nullptr,L"SHGame.ShHeroController.PotionSelected",0));
                auto player=*reinterpret_cast<Byte**>(vp+0x34);
                if(!player || !selected) return;
                index=*reinterpret_cast<int*>(player+*reinterpret_cast<int*>(selected+76));
            } else {
                float best=INFINITY;
                for(int i=0;i<9;i++) {
                    wchar_t id[]=L"btnBuy1"; id[6]+=i;
                    if(auto widget=field(page,type,id)) {
                        auto b=reinterpret_cast<float*>(widget+0xa8);
                        float distance=std::abs((b[0]+b[2])/2-x)+std::abs((b[1]+b[3])/2-y);
                        if(distance<best) { best=distance; index=i; }
                    }
                }
            }
            index=(index+9+(shoulder?shoulder:dx+dy))%9;
            wchar_t name[24];
            swprintf(name,24,potion?L"BtnPotion%d":L"btnBuy%d",index+1);
            if(auto widget=field(page,type,name)) {
                auto b=reinterpret_cast<float*>(widget+0xa8);
                move(controller,vp,width,(b[0]+b[2])/2,(b[1]+b[3])/2);
                if(potion) click(widget,widget);
            }
            return;
        }
    }
    bool slider=!advanced && !hudListVisible && std::any_of(targets.begin(),targets.end(),
        [&](const Point& t){ return t.slider && t.centered(x,y); });
    if(!slider) editingSlider=false;
    if(editingSlider) {
        if(press&(XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_B|XINPUT_GAMEPAD_START)) editingSlider=false;
        else if(dx) tap(dir);
        return;
    }
    if(slider && (press&XINPUT_GAMEPAD_A)) {
        editingSlider=requestFocus=true;
        return;
    }
    if(press&(XINPUT_GAMEPAD_B|XINPUT_GAMEPAD_START)) return tap(VK_ESCAPE);
    if(shoulder && hudOptionActive && !hudListVisible && tabId>=0) {
        // Book order is Game, Video, Sound, unlike the Page enum.
        int tab=(tabId==Controls?0:tabId==Video?1:2);
        tab=(tab+3+shoulder)%3;
        leaveAdvanced();
        move(controller,vp,width,width*(.29f+.058f*tab),height*.24f);
        return tap(1);
    }
    if(advanced || hudListVisible) {
        if(advanced) {
            keyboardFocus=true;
            if(dir && std::none_of(choices.begin(),choices.end(),[](Choice* c){return c->open;}))
                return padFocus(dx,dy);
        }
        if(press&XINPUT_GAMEPAD_A) return tap(VK_RETURN);
        if(dir) tap(dir);
        return;
    }
    if(press&XINPUT_GAMEPAD_A) return tap(1);
    if((!shoulder && !dir) || targets.empty()) return;
    int next=navigate(x,y,dx,dy,shoulder,width,height);
    auto target=targets[next];
    move(controller,vp,width,target.x,target.y);
}

extern "C" void __fastcall __attribute__((force_align_arg_pointer))
drawSliderCaption(void* style,Byte* slider,Byte* canvas,int state,float x,float y,float w,float h,
                  int align,const wchar_t* caption) {
    auto controller=*reinterpret_cast<Byte**>(slider+0x2c);
    if(pad::connected && !advanced && slider[0x34]!=4) {
        auto b=reinterpret_cast<float*>(slider+0xa8);
        pad::Point target{(b[0]+b[2])/2,(b[1]+b[3])/2,true};
        pad::targets.push_back(target);
        if(pad::active && controller && target.centered(*reinterpret_cast<float*>(controller+0xac),
                                                   *reinterpret_cast<float*>(controller+0xb0))) {
            // Clicking the track would change its value before the first arrow.
            if(pad::editingSlider && pad::requestFocus && pad::focusSlider) {
                pad::requestFocus=false;
                pad::focusSlider(slider,slider);
            }
        }
    }
    drawCaption(style,canvas,state,x,y,w,h,align,caption);
    auto owner=*reinterpret_cast<void**>(slider+0x30);
    if(!controller || !owner || !objectClass || !materialName || !getStyle) return;
    auto page=materialName(objectClass(owner));
    int id=pageFor(page);
    if(id<0) return;
    if(tabId!=id) leaveAdvanced();
    tabId=id;
    if(hudOptionActive && id!=Video) return;
    static constexpr wchar_t name[]=L"SHOptions12BoxStyle";
    constexpr int size=sizeof(name)/sizeof(*name);
    void* button=getStyle(controller,{name,size,size});
    if(!button) return;
    float width=float(*reinterpret_cast<int*>(canvas+0x64));
    float height=float(*reinterpret_cast<int*>(canvas+0x68));
    if(option.controller!=controller) leaveAdvanced();
    hudOptionActive=1;
    option.controller=controller;
    videoStyle=style; videoButton=button;
    advancedButton.controller=controller;
    advancedButton.x=width*(id==Video?.2609f:.511f); advancedButton.w=width*.22073f;
    advancedButton.y=height*(id==Video?.708f:.216f); advancedButton.h=height*.045f;
    if(!advanced) {
        auto& a=advancedButton;
        if(pad::connected) pad::targets.push_back({a.x+a.w/2,a.y+a.h/2,false});
        int mode=a.hover() ? (a.pressed?3:1) : 0;
        drawStyle(button,canvas,mode,a.x,a.y,a.w,a.h);
        drawCaption(style,canvas,mode,a.x,a.y,a.w,a.h,1,language::caption(L"ADVANCED"));
    }
}

// After the menu stack and before the cursor, cover the Video controls.
extern "C" void __attribute__((force_align_arg_pointer))
drawAdvanced(Byte* controller,Byte* canvas) {
    display::menuVisible=*reinterpret_cast<int*>(controller+0x54)>0;
    cursorMask=pad::active ? 2 : display::mode==display::borderless ? 0 : 1;
    if(pad::active && display::menuVisible && GetForegroundWindow()==display::window) SetCursor(nullptr);
    if(posterGallery && pad::active && display::menuVisible) posterFrame(controller,canvas);
    if(!display::menuVisible) display::pointer.valid=false;
    if(!hudOptionActive || hudListVisible || option.controller!=controller) {
        leaveAdvanced();
        return;
    }
    if(!advanced) return;
    auto style=videoStyle,button=videoButton;
    float width=float(*reinterpret_cast<int*>(canvas+0x64));
    float height=float(*reinterpret_cast<int*>(canvas+0x68));
    doneButton.controller=controller;
    doneButton.x=width*.080f; doneButton.w=width*.106f;
    doneButton.y=height*.692f; doneButton.h=height*.103f;
    tabs={controller,width*.26f,height*.21f,width*.176f,height*.06f};
    constexpr Text headings[]={L"ADVANCED VIDEO",L"ADVANCED GAME",L"ADVANCED SOUND",L"GAMEPAD"};
    drawCaption(style,canvas,0,width*.47f,height*.218f,width*.27f,height*.045f,1,language::caption(headings[activePage]));
    auto vp=*reinterpret_cast<Byte**>(canvas+0x9c);
    UINT screen=vp ? *reinterpret_cast<UINT*>(vp+0x8c) : UINT(width);
    modeButton.setCount(3);
    option.setCount(2);
    renderOption.setCount(1+(scale::limits.maximumFor(screen,UINT(height))-100)/scale::step);
    if(activePage==Video) rateButton.setCount(display::rateCount());
    if(!comboArrow && comboCanvas && findObject && materialClass)
        comboArrow=findObject(materialClass(),reinterpret_cast<void*>(-1),L"drop_down",0);
    Choice* popup=nullptr;
    for(int slot=0;slot<int(choices.size());++slot) {
        auto c=choices[slot];
        if(!c->enabled()) c->close();
        c->controller=controller;
        c->w=width*.22073f;
        c->h=height*.037f;
        c->x=width*(slot%2 ? .511f : .2609f);
        int row=slot/2;
        // Keep a fifth row above the book's restart notice.
        if(row>1 && (activePage==Video || (activePage==Controls && choices.size()>8))) c->y=height*(.451f+.093f*(row-1));
        else c->y=height*(activePage==Gamepad ? .312f+.083f*row : .338f+.113f*row);
        c->inset=height/120.f;
        c->line=height*.025f;
        if(c->open) popup=c;
    }
    static float lastX,lastY;
    float mx=*reinterpret_cast<float*>(controller+0xac),my=*reinterpret_cast<float*>(controller+0xb0);
    if(pad::active) keyboardFocus=true;
    else if(mx!=lastX || my!=lastY) {
        lastX=mx; lastY=my;
        keyboardFocus=false;
        if(popup) popup->pending=-1;
        else for(auto c:choices) if(c->enabled() && c->hover()) focus=indexOf(c);
    }
    auto label=[&](Choice& r,int item,float top,float line,bool list=false) {
        wchar_t value[48]=L"Needs d3d8to9";
        const wchar_t* name=value;
        if(r.setting==Mode) name=display::names[item];
        else if(r.setting==RefreshRate)
            swprintf(value,48,language::text.russian()?L"%d Гц":L"%d Hz",display::rateAt(item));
        else if(r.setting==Hud) name=item ? L"Centered" : L"Screen Edges";
        else if(r.setting==Typeface) name=language::fonts[item];
        else if(r.setting==TextLanguage || r.setting==VoiceLanguage)
            name=language::packs[item].name.c_str();
        else if(r.setting>=SkipMovies && r.setting<=ImprovedPuss) name=item?L"On":L"Off";
        else if(r.setting==Difficulty) name=language::text.russian()?difficulty::russian[item]:difficulty::names[item];
        else if(r.setting==Sensitivity) swprintf(value,48,L"%d%%",(item+1)*25);
        else if(r.setting==Sharpness) swprintf(value,48,L"%d%%",item*10);
        else if(r.setting>=PadButton) name=pad::labels[item];
        else if(r.setting>=Extra) {
            auto& field=fields[r.setting-Extra];
            name=item==field.count()?L"Custom":field.values[item];
            if(item<field.count()) {
                if(!wcscmp(field.values[0],L"False")) name=item?L"On":L"Off";
                if(!wcscmp(field.key,L"LevelOfAnisotropy")) {
                    constexpr Text levels[]={L"Off",L"2x",L"4x",L"8x",L"16x"};
                    name=levels[item];
                }
                if(!wcscmp(field.key,L"MouseSmoothingMode")) {
                    constexpr Text modes[]={L"Off",L"Normal",L"Strong"};
                    name=modes[item];
                }
            }
        }
        else if(scale::device) {
            int factor=100+item*scale::step;
            swprintf(value,48,L"x%ls (%ux%u)",scale::multiplier(factor),
                     scale::pixels(screen,factor),scale::pixels(UINT(height),factor));
        }
        if(r.setting==Scale && scale::device) {
            if(language::text.russian()) if(auto dot=wcschr(value,L'.')) *dot=L',';
        } else name=language::caption(name);
        float body=r.w-r.arrowWidth();
        if(list) drawCaption(style,canvas,0,r.x+r.inset,top,r.w-r.scrollWidth()-2*r.inset,line,1,name);
        else drawCaption(style,canvas,0,r.x+body*.035f,top,body*.965f,line,0,name);
    };
    constexpr Text titles[]={L"DISPLAY MODE",L"REFRESH RATE",L"HUD POSITION",L"RENDER SCALE",L"SHARPNESS",
                             L"TEXT LANGUAGE",L"VOICE LANGUAGE",L"FONT",L"SKIP INTRO MOVIES",L"SKIP BOOK INTRO",L"IMPROVED PUSS BOOTS",L"DIFFICULTY",L"GAMEPAD SENSITIVITY"};
    Text hint=nullptr;
    for(auto c:choices) {
        auto& r=*c;
        float arrow=r.arrowWidth(),body=r.w-arrow;
        constexpr int disabled=4; // UE2 MSAT_Disabled
        int normal=r.enabled()?0:disabled;
        bool focused=keyboardFocus && c==choices[focus] && r.enabled();
        if(c==&padLink) {
            int state=focused || (!keyboardFocus && r.hover()) ? 1 : 0;
            if(!popup && (keyboardFocus?focused:r.hover())) hint=language::optionHint(L"GAMEPAD");
            drawStyle(button,canvas,state,r.x,r.y,r.w,r.h);
            drawCaption(style,canvas,state,r.x,r.y,r.w,r.h,1,language::caption(L"GAMEPAD"));
            continue;
        }
        Text title=r.setting>=PadButton ? pad::buttonName(r.setting-PadButton) :
                   r.setting<Extra ? titles[r.setting] : fields[r.setting-Extra].label;
        bool highlighted=popup ? popup==c : keyboardFocus ? focused : r.hover();
        if(highlighted && r.setting==Difficulty) {
            constexpr Text en[]={L"Original damage (20 standard hits)",L"12 standard hits to defeat you",L"6 standard hits to defeat you",L"4 standard hits to defeat you",L"2 hits; enemies take half damage; no checkpoints",L"One hit kills you or regular enemies; no checkpoints"};
            constexpr Text ru[]={L"Оригинальный урон (20 обычных ударов)",L"12 обычных ударов до гибели",L"6 обычных ударов до гибели",L"4 обычных удара до гибели",L"2 удара; урон врагам вдвое ниже; без точек сохранения",L"Один удар по герою или врагу; без точек сохранения"};
            int item=r.pending>=0?r.pending:r.selected();
            hint=language::text.russian()?ru[item]:en[item];
        } else if(highlighted)
            hint=r.setting>=PadButton ? language::caption(L"Choose the gameplay action for this button") : language::optionHint(title);
        // The disabled skin selects a different font and transparent ink.
        // Keep normal glyphs and tint their tiles, not the dropdown borders.
        disabledText=!r.enabled();
        drawCaption(style,canvas,highlighted && r.enabled()?1:0,r.x,r.y-r.h*1.1f,r.w,r.h,1,language::caption(title));
        drawStyle(button,canvas,normal,r.x,r.y,body,r.h);
        drawStyle(button,canvas,normal,r.x+body,r.y,arrow,r.h);
        if(comboArrow && drawTile)
            drawTile(comboCanvas,r.x+body,r.y,r.x+r.w,r.y+r.h,0,0,64,64,0,comboArrow,
                     normal==disabled ? 0xff808080 : 0xffffffff);
        else drawCaption(style,canvas,0,r.x+body,r.y,arrow,r.h,1,L"v");
        label(r,r.selected(),r.y,r.h);
        disabledText=false;
    }
    if(hint) {
        static constexpr wchar_t name[]=L"SHHint";
        if(auto skin=getStyle(controller,{name,7,7})) {
            drawingHint=true;
            drawCaption(skin,canvas,0,0,height*.925f,width,height*.045f,1,hint);
            drawingHint=false;
        }
    }
    if(!popup) return;
    auto& r=*popup;
    // UGUIVertList::PreDraw measures the active GUI font in canvas pixels.
    auto table=*reinterpret_cast<void***>(canvas);
    auto font=*reinterpret_cast<void**>(canvas+0x2c);
    if(table && font) {
        using Measure=void (__thiscall *)(void*,void*,float,float,int*,int*,const wchar_t*);
        int tw=0,th=0;
        reinterpret_cast<Measure>(table[0x94/4])(canvas,font,1,1,&tw,&th,L"WQ");
        if(th>0) r.line=std::max(float(th),r.line);
    }
    r.drag();
    int target=r.hit();
    const float top=r.top(), span=r.span(), bar=r.scrollWidth(), textWidth=r.w-bar;
    auto skin=[&](const wchar_t* name) {
        int n=int(wcslen(name))+1;
        auto found=getStyle(controller,{name,n,n});
        return found?found:button;
    };
    void* solid=skin(L"SHOptionsBtnSolid");
    drawStyle(solid,canvas,0,r.x,top,r.w,span);
    if(bar) drawStyle(solid,canvas,0,r.x,top,textWidth,span);
    auto material=[&](const wchar_t* name) -> void* {
        return materialClass && findObject ? findObject(materialClass(),nullptr,name,0) : nullptr;
    };
    auto pulse=material(L"GUIContent.Menu.PulseFill");
    int highlight=r.pending>=0 ? r.pending : !keyboardFocus && target>=0 ? target : r.selected();
    for(int i=0;i<r.rows;++i) {
        int item=r.first+i;
        float row=top+r.inset+i*r.line;
        if(item==highlight && pulse && table) {
            // Same stretched selection material and tint as GUIListBase.
            using Stretch=void (__thiscall *)(void*,void*,float,float,float,float);
            auto& color=*reinterpret_cast<DWORD*>(canvas+0x5c);
            DWORD saved=color;
            color=0xffffffff;
            reinterpret_cast<Stretch>(table[0x9c/4])(canvas,pulse,r.x+r.inset,row,textWidth-2*r.inset,r.line);
            color=saved;
        }
        label(r,item,row,r.line,true);
    }
    if(!bar) return;
    const float bx=r.x+textWidth;
    drawStyle(skin(L"ScrollZone"),canvas,0,bx,top+bar,bar,r.track());
    drawStyle(skin(L"RoundButton"),canvas,target==Choice::thumb?1:0,bx,r.gripTop(),bar,r.grip());
    auto cap=skin(L"RoundScaledButton");
    for(int i=0;i<2;++i) {
        int state=target==(i?Choice::next:Choice::previous)?1:0;
        float row=i?top+span-bar:top;
        drawStyle(cap,canvas,state,bx,row,bar,bar);
        auto icon=material(i?L"GUIContent.Menu.ArrowBlueDown":L"GUIContent.Menu.ArrowBlueUp");
        if(icon && comboArrow)
            drawTile(comboCanvas,bx,row,bx+bar,row+bar,0,0,64,64,0,icon,0xffffffff);
    }

}

bool gui(Byte* b) {
    guiFont=reinterpret_cast<Font>(b+0x15a0);
    for(int site : {0x1a535,0x1d88d,0x20f0c,0x21d9b,0x22a56,0x2660a,0x268c5,0x26ef8,0x27877})
        if(!branch(b+site,fixedFont,5)) return false;
    if(!branch(b+0x1ec40,tabDraw,6) || !branch(b+0x21b12,cursorTest,9) ||
       !branch(b+0x21aff,finishGui,7)) return false;
    objectClass=(GetClass)(void*)GetProcAddress(GetModuleHandleW(L"Core.dll"),"?GetClass@UObject@@QBEPAVUClass@@XZ");
    getStyle=(GetStyle)(void*)GetProcAddress(GetModuleHandleW(L"GUI.dll"),"?eventGetStyle@UGUIController@@QAEPAVUGUIStyles@@ABVFString@@@Z");
    drawStyle=reinterpret_cast<DrawStyle>(b+0x1a64);
    drawCaption=reinterpret_cast<DrawCaption>(b+0x1dc5);
    afterOptionKey=b+0x18a88;
    pad::nativeKey=reinterpret_cast<pad::NativeKey>(b+0x18a80);
    pad::focusSlider=reinterpret_cast<pad::SetFocus>(b+0x1e06);
    pad::click=reinterpret_cast<pad::Click>(DWORD(GetProcAddress(GetModuleHandleW(L"GUI.dll"),
        "?delegateOnClick@UGUIComponent@@QAEKPAV1@@Z")));
    if(!branch(b+0x23689,pad::button,5) || !branch(b+0x2683a,drawOptionName,5) ||
       !branch(b+0x236ed,drawOptionValue,5) || !branch(b+0x2403f,drawOptionValue,5)) return false;
    return branch(b+0x21acd,beginGui,7) && branch(b+0x1d9a4,listVisible,6) &&
           branch(b+0x24a00,sliderCaption,5) && branch(b+0x18a80,optionKey,8,true) &&
           branch(b+0x181c5,preMouse,9) && branch(b+0x21b95,postMouse,9) &&
           branch(b+0x18af8,guiWidthA,6) && branch(b+0x20da2,guiWidthA,6) &&
           branch(b+0x1a7fc,buttonWidth,9) && branch(b+0x1aabe,buttonLeft,9) &&
           // Keep signed mouse X through the physical screen margins.
           edit(b,0x21c0c,{0x89,0x45,0xe4,0xeb,0x12}) &&
           // Only a pressed widget may capture a release outside its bounds.
           edit(b,0x22b8e,{0x67});
}

using CopyFrame = int (WINAPI *)(DWORD*,void*,int,DWORD,DWORD,DWORD,DWORD);
CopyFrame copyFrame;

// D3D8 surface description and locked rectangle in RenderToNative.
struct Surface {
    DWORD format,type,usage,pool,size,samples,width,height;
};
// FBinkMovie::PreRender has decoded the frame. Upload it at movie size,
// before RenderToNative locks and clears the entire display surface.
extern "C" int __attribute__((force_align_arg_pointer))
blitMovie(DWORD* bink,const Surface* surface) {
    using namespace scale;
    if(!device || active || !bink) return 0;
    UINT sw=bink[0],sh=bink[1],w=surface->width,h=surface->height;
    if(!sw || !sh || sw>4096 || sh>4096 || !w || !h) return 0;
    Target* dst=nullptr;
    if(FAILED(original.GetBackBuffer(device,0,0,D3DBACKBUFFER_TYPE_MONO,&dst))) return 0;
    D3DSURFACE_DESC info{};
    auto upload=[&]() {
        if(FAILED(dst->lpVtbl->GetDesc(dst,&info)) || info.Width!=w || info.Height!=h ||
           (info.Format!=D3DFMT_X8R8G8B8 && info.Format!=D3DFMT_A8R8G8B8)) return false;
        if(!video || videoWidth!=sw || videoHeight!=sh) {
            drop(video);
            if(FAILED(original.CreateOffscreenPlainSurface(device,sw,sh,info.Format,
                      D3DPOOL_DEFAULT,&video,nullptr))) return false;
            videoWidth=sw; videoHeight=sh;
        }
        D3DLOCKED_RECT lock{};
        if(FAILED(video->lpVtbl->LockRect(video,&lock,nullptr,0))) return false;
        copyFrame(bink,lock.pBits,lock.Pitch,sh,0,0,0x80000005u);
        if(FAILED(video->lpVtbl->UnlockRect(video))) return false;
        LONG width=std::min(w,(h*sw+sh/2)/sh);
        LONG srcWidth=std::min(sw,(w*sh+h/2)/h);
        LONG x=(w-width)/2,u=(sw-srcWidth)/2;
        RECT src{u,0,u+srcWidth,LONG(sh)},out{x,0,x+width,LONG(h)};
        if(width<LONG(w) && FAILED(original.ColorFill(device,dst,nullptr,0xff000000))) return false;
        return SUCCEEDED(original.StretchRect(device,video,&src,dst,&out,D3DTEXF_LINEAR));
    };
    bool ok=upload();
    drop(dst);
    static int last=-1;
    if(last!=int(ok)) {
        char msg[128];
        snprintf(msg,sizeof msg,"Movie %ux%u -> %ux%u: %s",sw,sh,w,h,ok?"D3D9 StretchRect":"CPU fallback");
        log(msg);
        last=ok;
    }
    return ok;
}

extern "C" void __attribute__((force_align_arg_pointer))
scaleFrame(DWORD* bink,int pitch,void* dest,const Surface* surface) {
    int sw=bink[0], sh=bink[1], w=surface->width, h=surface->height;
    if(sw<=0 || sh<=0 || sw>4096 || sh>4096 || w<=0 || h<=0 ||
       w>16384 || h>16384 || !dest) return;
    bool rgb32=surface->format==22; // D3DFMT_X8R8G8B8 or R5G6B5
    if(pitch<w*(rgb32?4:2)) return;
    static std::vector<movie::Pixel> frame;
    frame.resize(sw*sh);
    // Keep the game's BINKCOPYALL and 32-bit surface flags.
    copyFrame(bink,frame.data(),sw*4,sh,0,0,0x80000005u);
    if(rgb32) movie::fit(frame.data(),sw,sh,static_cast<DWORD*>(dest),pitch,w,h);
    else movie::fit(frame.data(),sw,sh,static_cast<WORD*>(dest),pitch,w,h);
}

void hookScale(HMODULE wrapper) {
    auto slot=wrapper ? importSlot(wrapper,"Direct3DCreate9","d3d9.dll") : nullptr;
    if(slot && *slot!=DWORD(scale::init)) {
        scale::factory=reinterpret_cast<decltype(scale::factory)>(*slot);
        DWORD fn=DWORD(scale::init);
        if(!writeBytes(slot,&fn,sizeof fn)) log("Render scale: wrapper hook failed");
    } else if(!slot) log("d3d8to9 is required: z-fighting fix and render scale are off. See README");
}

bool renderer(Byte* d) {
    auto slot=reinterpret_cast<DWORD*>(d+0x78020+0x74);
    if(*slot!=DWORD(d+0x1672)) return false;
    display::original=reinterpret_cast<display::SetRes>(*slot);
    DWORD hook=DWORD(display::setRes);
    if(!writeBytes(slot,&hook,4)) return false;
    hookScale(GetModuleHandleW(L"d3d8.dll"));
    afterMovie=d+0x244e7;
    movieDone=d+0x244f1;
    movieLock=d+0x24433;
    std::memcpy(&copyFrame,d+0x12ef28,sizeof(copyFrame));
    return branch(d+0x2442d,tryMovie,6,true) && branch(d+0x244a8,renderFrame,6,true) && edit(d,0x16317,{0xeb});
}

// Core loads renderer and GUI packages on demand. Apply changes before
// returning each newly loaded module to UE2, including after a reload.
void modules() {
    HMODULE win=GetModuleHandleW(L"WinDrv.dll");
    if (win) {
        auto table=reinterpret_cast<DWORD*>(GetProcAddress(win,"??_7WWindowsViewportWindow@@6B@"));
        auto proc=GetProcAddress(win,"?WndProc@WWindowsViewportWindow@@UAEJIIJ@Z");
        // Only replace the verified viewport slot. Leave other windows alone.
        if (table && proc && table[7]==DWORD(proc)) {
            viewport::original=reinterpret_cast<viewport::Proc>(table[7]);
            viewport::requestExit=reinterpret_cast<viewport::Exit>(
                DWORD(GetProcAddress(GetModuleHandleW(L"Core.dll"),"?appRequestExit@@YAXH@Z")));
            {
                auto slot=importSlot(win,"CreateFontW","gdi32.dll");
                DWORD fn=DWORD(language::createFont);
                if(!slot || !writeBytes(slot,&fn,sizeof fn)) log("Font hook failed");
            }
            auto cursor=importSlot(win,"SetCursor","user32.dll");
            DWORD hide=DWORD(display::setCursor);
            if(!cursor || !writeBytes(cursor,&hide,sizeof hide)) log("Viewport cursor hook failed");
            DWORD hook=DWORD(display::dispatch);
            bool installed=viewport::requestExit && writeBytes(table+7,&hook,sizeof hook);
            log(installed ? "WinDrv: viewport close active" : "Viewport close hook failed");
            // WinDrv's WM_ACTIVATE FExec call at 0x11108940; SIZE_MINIMIZED uses a separate call.
            auto b=reinterpret_cast<Byte*>(win);
            if(installed && verify(L"WinDrv.dll","adc511b1ad39fbe94054be7b5f5f0838a3caf81f157c4a5b1b53bde5c7039cd3") &&
               !std::memcmp(b+0x8940,"\x8b\x51\x30\x83\xc1\x30\xff\x12",8) &&
               branch(b+0x8940,backgroundFocus::activation,8)) log("WinDrv: background gameplay active");
            else log("WinDrv: background gameplay hook unavailable");
        }
    }
    auto kw=reinterpret_cast<Byte*>(GetModuleHandleW(L"KWGame.dll"));
    if(kw && GetProcAddress(HMODULE(kw),"?StepUpDownStairs@AKWPawnNative@@QAEXQAVAPawn@@VFVector@@M@Z") &&
       !std::memcmp(kw+0xb703,"\xe8\x02\x59\xff\xff",5) &&
       verify(L"KWGame.dll","35ff1595597e5955b67423552224789636094c08b50bb785a2e81c24331c7cf7")) {
        originalStairs=reinterpret_cast<StairUpdate>(kw+0x100a);
        log(branch(kw+0xb703,stairs,5) ? "KWGame: stair smoothing active" : "Stair hook failed");
    }
    auto g = reinterpret_cast<Byte*>(GetModuleHandleW(L"GUI.dll"));
    if (g && g[0x181c5]==0x8b)
        log(gui(g) ? "GUI: input and layout active" : "GUI patch failed");
    auto d = reinterpret_cast<Byte*>(GetModuleHandleW(L"D3DDrv.dll"));
    if (d && d[0x16317]==0x7e)
        log(renderer(d) ? "D3D: native modes and height-fit movies active" : "D3D patch failed");
}

HMODULE WINAPI loadA(LPCSTR path) {
    HMODULE h=LoadLibraryA(path);
    if (h) modules();
    return h;
}
HMODULE WINAPI loadW(LPCWSTR path) {
    HMODULE h=LoadLibraryW(path);
    if (h) modules();
    return h;
}
HMODULE WINAPI loadExW(LPCWSTR path,HANDLE file,DWORD flags) {
    HMODULE h=LoadLibraryExW(path,file,flags);
    if (h) modules();
    return h;
}

DWORD* importSlot(HMODULE module,const char* name,const char* library) {
    auto base = reinterpret_cast<Byte*>(module);
    auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base+dos->e_lfanew);
    auto rva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    if(!rva) return nullptr;
    auto desc = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base+rva);
    for (;desc->Name;++desc) {
        if (!desc->OriginalFirstThunk || _stricmp(reinterpret_cast<char*>(base+desc->Name),library)) continue;
        auto t = reinterpret_cast<IMAGE_THUNK_DATA*>(base+desc->OriginalFirstThunk);
        auto slot = reinterpret_cast<DWORD*>(base+desc->FirstThunk);
        for (;t->u1.AddressOfData;++t,++slot) {
            if (IMAGE_SNAP_BY_ORDINAL(t->u1.Ordinal)) continue;
            auto imp = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base+t->u1.AddressOfData);
            if (!std::strcmp(imp->Name,name)) return slot;
        }
    }
    return nullptr;
}

#include "branding.hpp"

void start() {
    HMODULE game = GetModuleHandleW(nullptr), core = GetModuleHandleW(L"Core.dll");
    auto eng = reinterpret_cast<Byte*>(GetModuleHandleW(L"Engine.dll"));
    if (!core || !eng || !GetModuleFileNameW(game,root,MAX_PATH)) return;
    auto leaf = wcsrchr(root,L'\\');
    if (!leaf || _wcsicmp(leaf+1,L"game.exe")) return;
    leaf[1]=0;
    if (!branding::path(logPath,root,L"Shrek2Tweaks.log")) return;
    if (branding::legacyPresent(root)) {
        log("Shrek2Tweaks: disable or remove Shrek2Widescreen.asi before loading the new ASI.");
        return;
    }
    branding::migrate(root,L"Shrek2Widescreen.log",L"Shrek2Tweaks.log");
    log("Shrek2Tweaks ASI 4.0.2");
    if (!branding::migrate(root,L"Shrek2Widescreen.ini",L"Shrek2Tweaks.ini") ||
        !branding::migrate(root,L"Shrek2Widescreen.history",L"Shrek2Tweaks.history")) {
        log("Shrek2Tweaks: could not migrate legacy settings/history; startup aborted to avoid losing preferences.");
        return;
    }
    if(!branding::path(settings,root,L"Shrek2Tweaks.ini")) return;
    options::addMissing();
    scale::load();
    display::load();
    wchar_t position[32];
    GetPrivateProfileStringW(L"HUD",L"Position",L"Screen Edges",position,32,settings);
    edges=_wcsicmp(position,L"Centered")!=0;
    for(int i=0;i<2;++i) tutorial::skip[i]=GetPrivateProfileIntW(L"Game",tutorial::keysIntro[i],0,settings)!=0;
    puss::load();
    airAttack::load();
    difficulty::load();
    if (!verify(L"Core.dll","88900e10c884dde432e0c7216a81f928a608eabdae4194d7eeaaa2cfaf58884e") ||
        !verify(L"Engine.dll","977a1595276bc87836c03f489391b98b3a4b612ba50d5e243b560365ad397b85") ||
        !verify(L"GUI.dll","8a964d576f315ddc6a3bbcf4b86d44c36a7d86ae70a350f7bf78a75f38fe7e08") ||
        !verify(L"D3DDrv.dll","5ff643295ef507e399ccd4c886f9f36928f7ea43d815c58004176aa557706c61") ||
        !verify(L"SHGame.u","ddc28e6c44acb65b362633cc6fd554438f89703d92a95cfcd2956fe948fcbf3f",true) ||
        !menu::build(package)) {
        log("Unsupported files. Restore original KnowWonder game files.");
        return;
    }
    if(!puss::install(eng)) log("Puss boss: hooks failed");
    log(puss::improved ? "Puss boss: improved" : "Puss boss: original");
    advancedConfig::load();
    if(tutorial::skip[0] && !branch(eng+0x11bbf4,tutorial::startupMap,6)) log("Intro movie hook failed");
    if(!bindings::install(eng,reinterpret_cast<Byte*>(core))) log("Input hook failed");
    else pad::install();
    log(console::install(eng) ? "Console: editing, history and completion active" : "Console hook failed");
    tutorial::original=reinterpret_cast<tutorial::Localize>(reinterpret_cast<Byte*>(core)+0x4566);
    if(!branch(reinterpret_cast<Byte*>(core)+0x3f990,tutorial::localize,5)) log("Tutorial hook failed");
    if(language::load()) {
        auto slot=importSlot(game,"CreateFileW");
        DWORD hook=DWORD(language::openFile);
        if(!slot || !writeBytes(slot,&hook,4)) { log("Language hook failed"); return; }
        if(auto bitmap=importSlot(game,"?LoadFile@FWindowsBitmap@@QAEHPBG@Z","Window.dll")) {
            language::loadBitmap=reinterpret_cast<language::LoadBitmapFile>(*bitmap);
            DWORD load=DWORD(language::bitmap);
            if(!writeBytes(bitmap,&load,4)) log("Help bitmap hook failed");
        }
        std::memcpy(&language::original,eng+0x665220,sizeof(language::original));
        if(!branch(eng+0x159c98,language::movie,6) ||
           !branch(reinterpret_cast<Byte*>(core)+0x3ffcd,dynamicAsset,5)) log("Voice language hook failed");
    }
    language::loadFont();
    struct Import { DWORD* slot; DWORD fn; };
    Import hooks[] = {
        {importSlot(game,"GetFileSize"),DWORD(fileSize)},
        {importSlot(game,"ReadFile"),DWORD(readFile)},
        {importSlot(game,"SetFilePointer"),DWORD(seek)},
        {importSlot(game,"CloseHandle"),DWORD(closeFile)},
        {importSlot(core,"LoadLibraryA"),DWORD(loadA)},
        {importSlot(core,"LoadLibraryW"),DWORD(loadW)},
        {importSlot(core,"LoadLibraryExW"),DWORD(loadExW)}
    };
    for (auto& h: hooks) if (!h.slot) { log("Missing game import"); return; }
    for (auto& h: hooks) if (!writeBytes(h.slot,&h.fn,4)) { log("Import update failed"); return; }
    log(engine(eng) ? "Engine: perspective and canvas active" : "Engine patch failed");
    modules();
}
}

extern "C" __declspec(dllexport) void InitializeASI() {
    static LONG initialized;
    if (!InterlockedExchange(&initialized,1)) start();
}

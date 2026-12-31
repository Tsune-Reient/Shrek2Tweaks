#pragma once

namespace world {
constexpr float minimumDelta=1e-8f;
using Dispatch=void (__thiscall *)(Byte*,float,int);
Dispatch dispatch;

// Only performPhysics starts a fresh tick. Collision remainders still enter
// startNewPhysics at its original 0.3 ms cutoff, even with zero iterations.
void __fastcall beginPhysics(Byte* pawn,void*,float dt,int iteration) {
    if(dt>=minimumDelta) dispatch(pawn,dt,iteration);
}

// AActor::physicsRotation truncates each rate*dt to integer rotator units.
// Preserve all stock target turns and 60 Hz updates; carry sub-unit rotation
// only for continuously spinning PHYS_Rotating actors (e.g. collectibles).
using RotateScale=int* (__thiscall *)(const int*,int*,float);
RotateScale rotateScale;
struct Spin { unsigned frame=0,index=0,name=0; int rate[3]{}; double remainder[3]{}; };
std::map<const int*,Spin> spins;
unsigned spinFrame;
void beginSpinFrame(bool newLevel) {
    ++spinFrame;
    if(newLevel) spins.clear();
    else if(spinFrame%120==0) {
        for(auto i=spins.begin();i!=spins.end();) {
            if(spinFrame-i->second.frame>1) i=spins.erase(i); else ++i;
        }
    }
}
int* __fastcall __attribute__((force_align_arg_pointer)) spinStep(const int* rate,void*,int* out,float dt) {
    auto actor=reinterpret_cast<const Byte*>(rate)-784;
    unsigned flags=*reinterpret_cast<const unsigned*>(actor+744);
    if(actor[65]!=5 || (flags&0x180000)!=0x80000 || !(dt>0)) {
        spins.erase(rate);
        return rotateScale(rate,out,dt);
    }
    if(dt>=1.f/65 && spins.find(rate)==spins.end()) return rotateScale(rate,out,dt);
    auto& s=spins[rate];
    unsigned index=*reinterpret_cast<const unsigned*>(actor+4),name=*reinterpret_cast<const unsigned*>(actor+32);
    if(spinFrame-s.frame>1 || s.index!=index || s.name!=name) s=Spin{};
    s.frame=spinFrame;s.index=index;s.name=name;
    for(int i=0;i<3;++i) if(s.rate[i]!=rate[i]) {s.rate[i]=rate[i];s.remainder[i]=0;}
    if(dt>=1.f/65) return rotateScale(rate,out,dt);
    for(int i=0;i<3;++i) {
        double exact=double(rate[i])*dt+s.remainder[i];
        out[i]=static_cast<int>(exact);
        s.remainder[i]=exact-out[i];
    }
    return out;
}

// The raft's deck seams briefly return steep normals. Walking projects a
// 24-unit slide against them, then divides the displacement by the frame dt.
void deckContact(Byte* pawn,Byte* base,Position& normal,float& time,float dt) {
    // KWMover0's adjacent barrel bevel is 0.495. Keep the extra band
    // away from ordinary 60 Hz frame-time jitter; do not flatten steep sides.
    const float minimumDeckNormal=dt<1.f/65 ? .49f : .5f;
    if(dt>=1.f/60 || !base || base!=*reinterpret_cast<Byte**>(pawn+76) ||
       normal.z<minimumDeckNormal || normal.z>=*reinterpret_cast<float*>(pawn+1180) || time>5.f/26) return;
    auto mesh=*reinterpret_cast<Byte**>(base+68);
    if(!mesh || _wcsicmp(materialName(mesh),L"platform_water_sm")) return;
    // Keep the native 1.9–2.4 floor gap check from retracing the same bevel.
    normal={0,0,1};
    time=std::min(time,2.4f/26);
}

using Sweep=int (__thiscall *)(Byte*,Byte*,Byte*,const Position&,const Position&,DWORD,Position);
int __fastcall __attribute__((force_align_arg_pointer))
floorSweep(Byte* level,Sweep* table,Byte* hit,Byte* pawn,const Position& end,const Position& start,DWORD flags,Position size) {
    int result=table[0xd4/4](level,hit,pawn,end,start,flags,size);
    // physWalking's floor check only: hit at EBP-98h, frame delta at EBP+8.
    if(!result) deckContact(pawn,*reinterpret_cast<Byte**>(hit+4),*reinterpret_cast<Position*>(hit+20),
                            *reinterpret_cast<float*>(hit+36),*reinterpret_cast<float*>(hit+0xa0));
    return result;
}

// Only the perspective frustum's four corner rays, never picking, HUD or fog.
using Deproject=Position* (__thiscall *)(Byte*,Position*,float,float,float,float);
Deproject deproject;
Position* __fastcall __attribute__((force_align_arg_pointer)) corner(Byte* scene,void*,Position* out,float x,float y,float z,float w) {
    auto vp=*reinterpret_cast<Byte**>(scene+4);
    int width=*reinterpret_cast<int*>(vp+140),height=*reinterpret_cast<int*>(vp+144);
    if(width*3>height*4) x*=1+std::min(.33333334f,1-4.f*height/(3.f*width));
    return deproject(scene,out,x,y,z,w);
}

bool install(Byte* b) {
    if(memcmp(b+0x17b2fc,"\xff\x15",2) || *reinterpret_cast<Byte**>(b+0x17b2fe)!=b+0x664adc ||
       memcmp(b+0x186e37,"\xff\x92\xd4\x00\x00\x00",6) ||
       memcmp(b+0x17f705,"\xd9\x44\x24\x28\xd9\x16\xd8\x4c\x24\x20\xe8\x24\x8c\x17\x00",15)) return false;
    rotateScale=*reinterpret_cast<RotateScale*>(b+0x664adc);
    if(!branch(b+0x17b2fc,spinStep,6)) return false;
    turnTruncate=b+0x2f8338;
    if(!branch(b+0x17f70f,smoothStep,5) || !branch(b+0x186e37,floorSweep,6)) return false;
    // Enter at the iteration check, before the stock physics-mode switch.
    if(memcmp(b+0x188fc4,"\xe8\x56\x29\xe8\xff",5) ||
       memcmp(b+0x187eb5,"\x8b\x44\x24\x08\x83\xf8\x07",7)) return false;
    dispatch=reinterpret_cast<Dispatch>(b+0x187eb5);
    if(!branch(b+0x188fc4,beginPhysics,5)) return false;
    // AActor/APawn::physFalling and AActor::physPushPulled share the same
    // comparison, but not the same stack slot. Never change the mesh constant.
    for(int site:{0x183976,0x18aaed,0x185bc3}) {
        if(memcmp(b+site,"\xd8\x1d",2) || *reinterpret_cast<Byte**>(b+site+2)!=b+0x375348 ||
           !branch(b+site,site==0x185bc3 ? pushedLanding : fallingLanding,6)) return false;
    }
    if(memcmp(b+0x1806ad,"\xd8\x1d",2) || *reinterpret_cast<Byte**>(b+0x1806af)!=b+0x368c60 ||
       !branch(b+0x1806ad,brakeThreshold,6)) return false;
    deproject=reinterpret_cast<Deproject>(b+0x6fff);
    return !memcmp(b+0x199add,"\xe8\x1d\xd5\xe6\xff",5) && branch(b+0x199add,corner,5);
}
}

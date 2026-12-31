#pragma once
#include <cstring>
#include <initializer_list>
#include <vector>

namespace puss_script {
using Code=std::vector<unsigned char>;

struct Switch {
    const wchar_t* state;
    unsigned short jump;
    unsigned short improved;
    unsigned short stock;
};
constexpr Switch idleSwitch{L"SHGame.BossPib.StateIdle",0xdc,0xdf,0x11d};
constexpr Switch tauntSwitch{L"SHGame.BossPib.StateTaunt",0x120,0x123,0x17b};
constexpr unsigned char jumpToken=6;

inline Code join(std::initializer_list<Code> parts) {
    Code joined;
    for(auto& part:parts) joined.insert(joined.end(),part.begin(),part.end());
    return joined;
}
inline Code address(unsigned target) {
    return {(unsigned char)(target&255),(unsigned char)(target>>8)};
}
inline Code number(float value) {
    Code code(5);
    code[0]=0x1e;
    std::memcpy(&code[1],&value,4);
    return code;
}
inline Code jump(unsigned target) { return join({{jumpToken},address(target)}); }
inline Code jumpUnless(unsigned target,const Code& condition) { return join({{7},address(target),condition}); }
inline Code greater(const Code& a,const Code& b) { return join({{0xb1},a,b,{0x16}}); }
inline Code lessOrEqual(const Code& a,const Code& b) { return join({{0xb2},a,b,{0x16}}); }
inline Code subtract(const Code& a,const Code& b) { return join({{0xaf},a,b,{0x16}}); }
inline Code assign(const Code& variable,const Code& value) { return join({{0x0f},variable,value}); }
inline Code sleep(float seconds) { return join({{0x61,0},number(seconds),{0x16}}); }
inline Code finishAnimation() { return {0x61,5,0x16}; }
inline Code fadeLandingPose(float seconds) { return join({{0x1c,0xc6,2,0x26},number(0),number(seconds),{0x16}}); }
inline Code padding(size_t count) { return Code(count,0x0b); }
inline Code dialogueLength() { return {1,0x6c,0x13}; }

inline void write16(Code& code,size_t position,unsigned value) {
    auto bytes=address(value);
    code[position]=bytes[0];
    code[position+1]=bytes[1];
}
inline unsigned startOf(const Switch& s,bool improved) { return improved ? s.improved : s.stock; }

inline Code idle(const Code& package,bool improved) {
    auto stock=[&](size_t from,size_t to) { return Code(package.begin()+from,package.begin()+to); };
    constexpr unsigned added=68;
    constexpr unsigned stockWait=0x11d;
    constexpr unsigned nextMove=0x120;
    auto untilNextMove=stock(0xbb477,0xbb53a);
    auto fightingBoss=stock(0xbb4b3,0xbb4c7);
    auto nextMoveAndLabels=stock(0xbb53d,0xbb564);
    auto code=join({
        untilNextMove,
        jump(startOf(idleSwitch,improved)),
        jumpUnless(stockWait,fightingBoss),
        fadeLandingPose(.3f),
        sleep(.01f),
        jump(nextMove),
        finishAnimation(),
        padding(3),
        nextMoveAndLabels
    });
    write16(code,19,0xf8+added);
    write16(code,code.size()-6,0xe8+added);
    return code;
}

inline Code taunt(const Code& package,bool improved) {
    auto stock=[&](size_t from,size_t to) { return Code(package.begin()+from,package.begin()+to); };
    constexpr unsigned added=92;
    constexpr unsigned playTaunt=0x132;
    constexpr unsigned reply=0x1af;
    constexpr unsigned nextMove=0x25a+added;
    constexpr float tauntSeconds=1.7f;
    auto sayTaunt=stock(0xbb1ee,0xbb2d1);
    auto playAnimation=stock(0xbb2d1,0xbb2ee);
    auto stockTaunt=stock(0xbb2d1,0xbb2fe);
    auto replyAndLabels=stock(0xbb2fe,0xbb3e4);
    for(size_t position:{0xbb2ff,0xbb33c,0xbb33f,0xbb37c,0xbb37f}) {
        unsigned target=package[position]|package[position+1]<<8;
        write16(replyAndLabels,position-0xbb2fe,target+added);
    }
    auto code=join({
        sayTaunt,
        jump(startOf(tauntSwitch,improved)),
        jumpUnless(nextMove,greater(dialogueLength(),number(0))),
        playAnimation,
        finishAnimation(),
        assign(dialogueLength(),subtract(dialogueLength(),number(tauntSeconds))),
        jumpUnless(playTaunt,lessOrEqual(dialogueLength(),number(.5f))),
        jump(reply),
        stockTaunt,
        padding(1),
        replyAndLabels
    });
    write16(code,18,0x274+added);
    write16(code,code.size()-6,0x264+added);
    return code;
}
}

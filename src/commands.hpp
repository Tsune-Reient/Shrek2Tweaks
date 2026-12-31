#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace commands {
struct Native {
    std::wstring name;
    uint32_t callEnd;
    uint32_t blockEnd;
    int parent;
};
using HoldsParser=std::array<bool,8>;

struct Image {
    const uint8_t* bytes;
    uint32_t size;
    uint32_t base;
    uint32_t parserImport;
    uint32_t parserAddress;

    uint32_t word(uint32_t at) const {
        uint32_t value;
        std::memcpy(&value,bytes+at,4);
        return value;
    }
    uint32_t target(uint32_t at) const { return word(at)-base; }
    bool pointsInside(uint32_t at) const { return target(at)<size; }
    bool pointsToParser(uint32_t at) const { return parserImport && target(at)==parserImport; }
};

inline bool isPush(const Image& image,uint32_t at) {
    return image.bytes[at]==0x68 && image.pointsInside(at+1);
}
inline bool isLoad(const Image& image,uint32_t at) {
    return image.bytes[at]==0x8b && (image.bytes[at+1]&0xc7)==5 && image.pointsInside(at+2);
}
inline std::wstring readName(const Image& image,uint32_t start) {
    constexpr size_t longestName=40;
    std::wstring name;
    for(uint32_t at=start;at<image.size-1;at+=2) {
        unsigned character=image.bytes[at]|image.bytes[at+1]<<8;
        if(!character) return name.size()>1 ? name : L"";
        if(character>'z') return {};
        if(!std::isalnum(character) && character!='_') return {};
        if(name.size()>longestName) return {};
        name+=wchar_t(std::tolower(character));
    }
    return {};
}
inline uint32_t findParserCall(const Image& image,uint32_t push,const HoldsParser& registers) {
    for(uint32_t at=push+6;at<push+20;++at) {
        auto code=image.bytes+at;
        bool callsImport=code[0]==0xff && code[1]==0x15 && image.pointsToParser(at+2);
        bool callsRegister=code[0]==0xff && (code[1]&0xf8)==0xd0 && registers[code[1]&7];
        bool callsDirectly=image.parserAddress && code[0]==0xe8 && at+5+image.word(at+1)==image.parserAddress;
        if(callsImport) return at+6;
        if(callsRegister) return at+2;
        if(callsDirectly) return at+5;
        if(isPush(image,at)) return 0;
    }
    return 0;
}
inline bool readsNetworkMessage(const Image& image,uint32_t codeStart,uint32_t push,uint32_t callEnd) {
    for(uint32_t at=std::max(push,codeStart+12)-12;at<callEnd;++at) {
        auto code=image.bytes+at;
        if(code[0]==0x8d && (code[1]&0xc7)==0x45 && code[2]==0x0c) return true;
    }
    return false;
}
inline uint32_t findSkipTarget(const Image& image,uint32_t from,uint32_t to) {
    for(uint32_t at=from;at<to;++at) {
        auto code=image.bytes+at;
        if(code[0]==0x0f && code[1]==0x84) return at+6+image.word(at+2);
        if(code[0]==0x74) return at+2+int8_t(code[1]);
        if(code[0]==0x75) return 0;
        if(code[0]==0x0f && code[1]==0x85) return 0;
    }
    return 0;
}
inline uint32_t findBlockEnd(const Image& image,uint32_t callEnd,uint32_t codeEnd) {
    for(uint32_t at=callEnd;at<callEnd+12;++at) {
        auto code=image.bytes+at;
        bool testsResult=(code[0]==0x85 || code[0]==0x3b) && (code[1]&0xc0)==0xc0;
        if(!testsResult) continue;
        uint32_t end=findSkipTarget(image,at+2,callEnd+20);
        return end<callEnd || end>codeEnd ? callEnd : end;
    }
    return callEnd;
}
inline int findParent(const std::vector<Native>& commands,uint32_t callEnd) {
    for(int i=int(commands.size())-1;i>=0;--i)
        if(commands[i].blockEnd>callEnd) return i;
    return -1;
}

inline std::vector<Native> scan(const Image& image,uint32_t codeStart,uint32_t codeEnd) {
    struct Block {
        uint32_t end;
        HoldsParser registers;
    };
    std::vector<Native> found;
    std::vector<Block> blocks;
    HoldsParser registers{};
    codeEnd=std::min(codeEnd,image.size);
    for(uint32_t at=codeStart;at+48<codeEnd;++at) {
        while(!blocks.empty() && at>=blocks.back().end) {
            registers=blocks.back().registers;
            blocks.pop_back();
        }
        if(isLoad(image,at)) registers[image.bytes[at+1]>>3&7]=image.pointsToParser(at+2);
        if(!isPush(image,at)) continue;
        uint32_t callEnd=findParserCall(image,at,registers);
        if(!callEnd || readsNetworkMessage(image,codeStart,at,callEnd)) continue;
        auto name=readName(image,image.target(at+1));
        if(name.empty()) continue;
        uint32_t blockEnd=findBlockEnd(image,callEnd,codeEnd);
        bool fitsOuterBlock=blocks.empty() || blockEnd<=blocks.back().end;
        if(blockEnd>callEnd && fitsOuterBlock) blocks.push_back({blockEnd,registers});
        found.push_back({name,callEnd,blockEnd,findParent(found,callEnd)});
    }
    return found;
}
}

#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

// Native commands have no registry: every Exec tests its input with
// ParseCommand(&Str,L"NAME"). Read those names from a loaded module's code.
namespace commands {
struct Native { std::wstring name; uint32_t at,end; int parent; }; // parent: index, or -1

// Offsets are relative to the image, and base is what its pointers were relocated to.
// slot: import address of ParseCommand, or 0. target: its address in this image, or 0.
inline std::vector<Native> scan(const uint8_t* image,uint32_t size,uint32_t base,
                                uint32_t from,uint32_t to,uint32_t slot,uint32_t target) {
    std::vector<Native> out;
    auto u32=[&](uint32_t at) { uint32_t v; std::memcpy(&v,image+at,4); return v; };
    auto text=[&](uint32_t pointer) {
        std::wstring s;
        for(uint32_t at=pointer-base;at<size-1;at+=2) {
            unsigned c=image[at]|image[at+1]<<8;
            if(!c) return s.size()>1 ? s : L"";
            if(c>'z' || (!std::isalnum(c) && c!='_') || s.size()>40) break;
            s+=wchar_t(std::tolower(c));
        }
        return std::wstring();
    };
    std::array<bool,8> holds{}; // registers holding the import
    std::vector<std::pair<uint32_t,std::array<bool,8>>> blocks; // code after a block still has the registers from before it
    if(to>size) to=size;
    for(uint32_t i=from;i+48<to;++i) {
        while(!blocks.empty() && i>=blocks.back().first) { holds=blocks.back().second; blocks.pop_back(); }
        // mov reg,[address]
        if(image[i]==0x8b && (image[i+1]&0xc7)==5 && u32(i+2)-base<size) holds[image[i+1]>>3&7]=slot && u32(i+2)-base==slot;
        // push name; push reg; call ParseCommand
        if(image[i]!=0x68 || u32(i+1)-base>=size) continue;
        uint32_t at=0;
        for(uint32_t j=i+6;j<i+20 && !at;++j) {
            auto p=image+j;
            if(slot && p[0]==0xff && p[1]==0x15 && u32(j+2)-base==slot) at=j+6;
            else if(p[0]==0xff && (p[1]&0xf8)==0xd0 && holds[p[1]&7]) at=j+2;
            else if(target && p[0]==0xe8 && j+5+u32(j+1)==target) at=j+5;
            else if(p[0]==0x68 && u32(j+1)-base<size) break;
        }
        if(!at) continue;
        // Exec takes the command as its first argument, network handlers their message as the second.
        bool message=false;
        for(uint32_t j=std::max(i,from+12)-12;j<at;++j)
            message|=image[j]==0x8d && (image[j+1]&0xc7)==0x45 && image[j+2]==0x0c; // lea reg,[ebp+12]
        if(message) continue;
        auto name=text(u32(i+1));
        if(name.empty()) continue;
        // "je" skips the command's own block. Names tested inside it are its arguments.
        uint32_t end=at;
        for(uint32_t j=at;j<at+12;++j) {
            auto p=image+j;
            if((p[0]!=0x85 && p[0]!=0x3b) || (p[1]&0xc0)!=0xc0) continue; // test/cmp eax
            for(j+=2,p+=2;j<at+20;++j,++p) {
                if(p[0]==0x0f && p[1]==0x84) { end=j+6+u32(j+2); break; }
                if(p[0]==0x74) { end=j+2+int8_t(p[1]); break; }
                if(p[0]==0x75 || (p[0]==0x0f && p[1]==0x85)) break;
            }
            break;
        }
        if(end<at || end>to) end=at;
        if(end>at && (blocks.empty() || end<=blocks.back().first)) blocks.push_back({end,holds});
        int parent=-1;
        for(int n=int(out.size())-1;n>=0 && parent<0;--n) if(out[n].end>at) parent=n;
        out.push_back({name,at,end,parent});
    }
    return out;
}
}

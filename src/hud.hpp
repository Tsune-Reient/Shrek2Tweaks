#pragma once
#include <cwchar>

namespace hud {
// The health assembly uses separate fill, flash and container materials.
// Each right-hand counter is followed by its font tiles, including shadows.
struct Layout {
    float countX=0, countY=0, countW=0, countH=0;

    int side(const wchar_t* name,float x,float y,float right,float bottom,float w,float h,
             bool nativeGlyph=false) {
        if(countW && x>=countX && x<countX+countW && y>=countY && y<countY+countH &&
           (nativeGlyph || wcsstr(name,L"Font"))) return 1;
        countW=0;
        if(y>h*.25f) return 0;
        if(x<w*.5f && (!wcsncmp(name,L"Lifebar_container",17) ||
           !wcscmp(name,L"Health") || !wcscmp(name,L"healthlow") ||
           !wcscmp(name,L"transbar") || !wcsncmp(name,L"A_Health_",9))) return -1;
        // The boss frame starts at 10% and its fill at 17.5% of the book.
        // Shift both by the same margin as player health.
        if(!wcscmp(name,L"boss_transbar") || !wcscmp(name,L"Boss_lifebar_container") ||
           !wcsncmp(name,L"bosshealth",10)) return -1;
        if(x<w*.45f) return 0;
        if(!wcscmp(name,L"timerbar") || !wcscmp(name,L"potionbar")) return 1;
        if(!wcscmp(name,L"coinbag") || !wcscmp(name,L"Timer") ||
           (!wcsncmp(name,L"Potion",6) && name[6]>=L'0' && name[6]<=L'9' &&
            (!wcscmp(name+7,L"_Hud") || !wcscmp(name+7,L"_gray")))) {
            countX=x; countY=y; countW=right-x; countH=bottom-y;
            return 1;
        }
        return 0;
    }
};
}

// Exercise the x86 virtual call and the hung-shutdown fallback in Wine.
#include "close.hpp"
#include "focus.hpp"
#include <cassert>
#include <cstdio>

int requests;
int forwarded;
alignas(void*) unsigned char fakeViewport[0x34];
int __thiscall fakeExec(unsigned char* self,const wchar_t* command,void* result) {
    assert(self==fakeViewport+0x30 && command && result==&forwarded);
    return ++forwarded+8;
}
void checkFocus() {
    backgroundFocus::Policy p;
    assert(p.suppress(false,false,false)); // visible window loses focus
    assert(p.suppress(false,true,false));  // visible window regains focus, no script unpause
    assert(!p.suppress(true,false,false));
    assert(!p.suppress(true,true,false));
    assert(!p.suppress(false,false,true));  // actual minimize
    assert(!p.suppress(false,true,false));  // restore once
    assert(p.suppress(false,true,false));
    p.minimized=true; // WM_SIZE arrived before activation
    assert(!p.suppress(false,false,false));
    assert(!p.suppress(false,true,false));
    assert(p.suppress(false,false,false));
    backgroundFocus::Exec table[]={fakeExec};
    *reinterpret_cast<backgroundFocus::Exec**>(fakeViewport+0x30)=table;
    backgroundFocus::skipViewport=nullptr;
    assert(backgroundFocus::activation(fakeViewport,nullptr,L"OnGameMinimize",&forwarded)==9 && forwarded==1);
    backgroundFocus::skipViewport=fakeViewport;
    assert(backgroundFocus::activation(fakeViewport,nullptr,L"OnGameMinimize",&forwarded)==1 && forwarded==1);
    backgroundFocus::skipViewport=nullptr;
    assert(backgroundFocus::activation(fakeViewport,nullptr,L"OnGameMaximize",&forwarded)==10 && forwarded==2);
}

int window;
LRESULT __thiscall forwardMessage(void* self,UINT msg,WPARAM key,LPARAM flags) {
    assert(self==&window);
    return msg+key+flags;
}
void quit(int force) {
    assert(!force);
    ++requests;
}
int main(int argc,char**) {
    checkFocus();
    viewport::original=forwardMessage;
    viewport::requestExit=quit;
    auto call=reinterpret_cast<viewport::Proc>(DWORD(viewport::dispatch));
    auto pass=[&](UINT msg,WPARAM key=0,LPARAM flags=0) {
        assert(call(&window,msg,key,flags)==LRESULT(msg+key+flags));
        assert(!requests);
    };
    pass(WM_DESTROY);
    pass(WM_KILLFOCUS);
    pass(WM_SYSCOMMAND,SC_MINIMIZE);
    pass(WM_KEYDOWN,VK_F4);
    pass(WM_SYSKEYDOWN,VK_RETURN,1L<<29);
    if (argc>1) {
        assert(call(&window,WM_CLOSE,0,0)==0 && requests==1);
        Sleep(8000);
        return 1;
    }
    auto close=[&](UINT msg,WPARAM key=0,LPARAM flags=0) {
        viewport::closing=0;
        requests=0;
        assert(call(&window,msg,key,flags)==0 && requests==1);
        assert(call(&window,WM_CLOSE,0,0)==0 && requests==1);
    };
    close(WM_SYSKEYDOWN,VK_F4,1L<<29);
    close(WM_KEYDOWN,VK_F4,1L<<29);
    close(WM_SYSCOMMAND,SC_CLOSE|3);
    close(WM_CLOSE);
    puts("Viewport close and forwarding passed");
}

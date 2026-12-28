// Exercise the x86 virtual call and the hung-shutdown fallback in Wine.
#include "close.hpp"
#include <cassert>
#include <cstdio>

int requests;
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

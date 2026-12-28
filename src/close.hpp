#pragma once
#include <windows.h>

namespace viewport {
using Proc = LRESULT (__thiscall *)(void*,UINT,WPARAM,LPARAM);
using Exit = void (__cdecl *)(int);
inline Proc original;
inline Exit requestExit;
inline LONG closing;

// Allow UE2 to flush settings and tear down the renderer. A blocked main
// thread cannot service a window timer, so enforce the deadline separately.
inline DWORD WINAPI deadline(void*) {
    Sleep(5000);
    TerminateProcess(GetCurrentProcess(),ERROR_TIMEOUT);
    return 0;
}

// MSVC thiscall passes the window in ECX and all three arguments on the stack.
inline LRESULT __fastcall dispatch(void* window,void*,UINT msg,WPARAM key,LPARAM flags) {
    if (msg!=WM_CLOSE &&
        !(msg==WM_SYSCOMMAND && (key&0xfff0)==SC_CLOSE) &&
        !((msg==WM_SYSKEYDOWN || msg==WM_KEYDOWN) && key==VK_F4 &&
          ((flags&(1L<<29)) || GetKeyState(VK_MENU)<0)))
        return original(window,msg,key,flags);

    if (!InterlockedExchange(&closing,1)) {
        HANDLE timer=CreateThread(nullptr,0,deadline,nullptr,0,nullptr);
        if (timer) CloseHandle(timer);
        requestExit(0);
    }
    return 0;
}
}

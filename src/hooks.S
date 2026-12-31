.intel_syntax noprefix
.text

.section .rdata,"dr"
.globl _inkBegin, _inkEnd
_inkBegin:
    .incbin "build/ink.ttf"
_inkEnd:
.text

# DrawString's native text strips are 256 source pixels apart. Apply the
# horizontal scale used for their width before adding the screen origin.
.globl _stripX
_stripX:
    fild DWORD PTR [esp+0x74]
    fmul DWORD PTR [esp+0xbc]
    fadd DWORD PTR [esp+0x7c]
    ret

# ST(0) is hit.Time * substep, already stored for the velocity division.
# Retain the stock test on slow frames. On shorter steps accept a contact
# that would pass at 60 Hz. The caller reads the x87 status into AX.
.globl _fallingLanding, _pushedLanding
_fallingLanding:
    fld DWORD PTR [ebp-0x3c]
    jmp landing
_pushedLanding:
    fld DWORD PTR [ebp-0x48]
landing:
    fxch st(1)
    fcomp DWORD PTR [seconds]
    fnstsw ax
    test ah, 0x41
    jnz shortStep
    fstp st(0)
    ret
shortStep:
    fcomp DWORD PTR [fraction]
    ret
.section .rdata,"dr"
seconds: .float 0.003
fraction: .float 0.18
.text

# APawn::calcVelocity compares speed squared against 100 after braking.
# In moving volumes the next impulse is proportional to dt. Keep the
# cutoff below that impulse at the same ratio as 60 Hz. ESI = &Velocity.
.globl _brakeThreshold
_brakeThreshold:
    mov eax, [esi-28]
    test eax, eax
    jz stockBrake
    test DWORD PTR [eax+1132], 0x7fffffff
    jnz movingVolume
    test DWORD PTR [eax+1136], 0x7fffffff
    jz stockBrake
movingVolume:
    cmp DWORD PTR [ebp+20], 0x3c888889
    jae stockBrake
    fld DWORD PTR [ebp+20]
    fmul DWORD PTR [speedRate]
    fmul st(0), st(0)
    fxch st(1)
    fcompp
    ret
stockBrake:
    fcomp DWORD PTR [speedSquared]
    ret
.section .rdata,"dr"
speedRate: .float 600
speedSquared: .float 100
.text

# Only smoothTurn's gain-limited branch. Preserve its velocity and conversion,
# but advance one signed unit if a nonzero final step would truncate to zero.
.globl _smoothStep
_smoothStep:
    call DWORD PTR [_turnTruncate]
    test eax, eax
    jnz turnDone
    cmp DWORD PTR [esp+0x24], 0
    jle turnDone
    mov edx, [esi]
    cmp edx, [esp+0x2c]  # signed error * smoothing gain, not ramp-up velocity
    jne turnDone
    test edx, 0x7fffffff
    jz turnDone
    sar edx, 31
    lea eax, [edx+edx+1]
turnDone:
    ret

# At the perspective constructor call ST(0) = viewport aspect.
# Horizontal multiplier = (4/3)/aspect, vertical multiplier = 4/3.
.globl _projection
_projection:
    push 0x3faaaaab
    fdivr DWORD PTR [esp]
    fstp DWORD PTR [esp]
    mov DWORD PTR [esp+4], 0x3faaaaab
    push eax
    push eax
    jmp DWORD PTR [_afterProjection]

.globl _overlay
_overlay:
    pushad
    push ebx
    lea eax,[ebp+8]
    push eax
    call _backdrop
    add esp,8
    popad
#include "bars.inc"
    jmp DWORD PTR [_afterOverlay]

# Called in place of fild viewport.Width. Original X coordinates are
# relative to the book. Keep the physical render target at full width.
#include "poster.h"
.macro width name, viewport, field
.globl _\name
_\name:
    pushad
    mov ebx, \viewport
    mov eax, [ebx+0x90]
    shl eax, 2
    xor edx, edx
    push 3
    pop ecx
    div ecx
    cmp eax, [ebx+0x8c]
    jbe 1f
    mov eax, [ebx+0x8c]
1:
.ifnb \field
    # ActualLeft and ActualWidth feed both GUIButton.Draw and UpdateBounds.
    # ESI is the component, EDX the viewport. Only the marked poster button
    # spans the side margins. Use the same integer inset as pre/postMouse.
    cmp DWORD PTR [esi+0x74], POSTER_LEFT_BITS
    jne 2f
.ifc \name,buttonLeft
    mov ecx, [ebx+0x8c]
    sub ecx, eax
    shr ecx, 1
    neg ecx
    mov eax, ecx
.else
    mov eax, [ebx+0x8c]
.endif
    push eax
    fild DWORD PTR [esp]
    pop eax
    popad
    ret
2:
.endif
    push eax
    fild DWORD PTR [esp]
    pop eax
.ifnb \field
    fmul DWORD PTR [esi+\field]
.endif
    popad
    ret
.endm
width canvasWidth, esi
width guiWidthA, eax
width buttonLeft, edx, 0x74
width buttonWidth, edx, 0x78

.macro mouse name, canvas, controller
.globl _\name
_\name:
    fld DWORD PTR [edx+0x40]
    mov ecx, [edx+0x8c]
    sub ecx, [\canvas+0x64]
    sar ecx, 1
    push ecx
    fisub DWORD PTR [esp]
    pop ecx
    fstp DWORD PTR [\controller+0xac]
.ifc \name,preMouse
    pushad
    push edx
    push ebx
    push esi
    call _padMenu
    add esp,12
    popad
.endif
    ret
.endm
mouse preMouse, ebx, esi
mouse postMouse, esi, edi

# D3DDrv has cleared the back buffer. Replace the native-size copy
# and return to the original UnlockRect for this same surface.
.globl _renderFrame
_renderFrame:
    lea eax,[esp+0x24]
    push eax
    push DWORD PTR [esp+0x18]
    push DWORD PTR [esp+0x18]
    push esi
    call _scaleFrame
    add esp,16
    jmp DWORD PTR [_afterMovie]

# Supply the slider instance in the unused fastcall EDX slot.
.globl _sliderCaption
_sliderCaption:
    mov edx,esi
    jmp "@drawSliderCaption@40"

# UGUIController::NativeKeyEvent receives references to key and action.
.globl _optionKey
_optionKey:
    pushad
    lea eax,[esp+44]
    push eax
    push DWORD PTR [esp+44]
    push DWORD PTR [esp+44]
    push ecx
    call _hudInput
    add esp,16
    test eax,eax
    popad
    jz 1f
    mov eax,1
    ret 12
1:  push -1
    mov eax,fs:[0]
    jmp DWORD PTR [_afterOptionKey]

# Scope the extra hit target to the most recently rendered GUI frame.
.globl _beginGui
_beginGui:
    mov DWORD PTR [_comboArrow],0
    mov DWORD PTR [_hudOptionActive],0
    mov DWORD PTR [_hudListVisible],0
    mov [esi+0x48],ebx
    mov BYTE PTR [esi+0x54],1
    ret

# Visible GUIVertList controls own the click while a combo is expanded.
.globl _listVisible
_listVisible:
    mov DWORD PTR [_hudListVisible],1
    mov eax,[esi+0xa4]
    ret

.globl _finishGui
_finishGui:
    pushad
    push esi
    push edi
    call _drawAdvanced
    add esp,8
    popad
    cmp BYTE PTR [_cursorMask],2
    je 1f
    test BYTE PTR [edi+0x154],4
    ret
1:  test BYTE PTR [_cursorMask],2
    ret

# UGUITabControl::Draw passes the active panel in ECX and canvas in EBX.
.globl _tabDraw
_tabDraw:
    push ebx
    push ecx
    call _drawTab
    add esp,8
    ret

# Only the post-render cursor test changes. Keep WinDrv's input mode intact.
.globl _cursorTest
_cursorTest:
    mov edx,[ecx+0x30]
    mov ecx,[edx]
    mov dl,BYTE PTR [_cursorMask]
    test BYTE PTR [ecx+0x3c],dl
    ret

.globl _tryMovie
_tryMovie:
    lea eax,[esp+0x24]
    push eax
    push DWORD PTR [esi+0x10]
    call _blitMovie
    add esp,8
    test eax,eax
    jnz 1f
    mov ecx,[edi]
    push 0
    push 0
    jmp DWORD PTR [_movieLock]
1:  jmp DWORD PTR [_movieDone]

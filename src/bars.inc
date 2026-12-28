.intel_syntax noprefix
# ebx = FCanvasUtil. Inverse transform yields the physical half width
# and the centered canvas midpoint (including the D3D half pixel).
test edi, 0xffffff
jz check_width
# The pause book uses textured strips with a white vertex tint.
# Only include strips one eighth the height of the screen.
movss xmm0,[ebx+0x2c]
push 0x7fffffff
movd xmm1,[esp]
pop eax
andps xmm0,xmm1
push 0x3e800000
mulss xmm0,[esp]
pop eax
movss xmm1,[ebp+0x14]
subss xmm1,[ebp+0xc]
subss xmm1,xmm0
cvtss2si eax,xmm1
cmp eax,1
jg done
cmp eax,-1
jl done
check_width:
cmp DWORD PTR [ebp+8],0
jg done
movss xmm0,[ebx+0x48]
movss xmm1,[ebx+0x18]
comiss xmm0,xmm1
jae done
movss xmm2,[ebp+0x10]
push 0x40800000
addss xmm2,[esp]
pop eax
subss xmm2,xmm0
comiss xmm2,xmm0
jb done
cvttss2si eax,xmm0
cvtsi2ss xmm0,eax
movaps xmm2,xmm0
subss xmm2,xmm1
addss xmm0,xmm1
# Cover the final column even when supersampling the half-pixel inset.
push 0x3f800000
addss xmm0,[esp]
pop eax
movss [ebp+8],xmm2
movss [ebp+0x10],xmm0
done:
mov esi,[ebp+0x2c]
push esi
push 0

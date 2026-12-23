; The frames the in-process tests of host_crt_eh.cpp build
; (host_crt_eh_tests.cpp; left out of the direct build with it). Assembled
; with /safeseh (src/s3re/CMakeLists.txt): s3re.dll has a SafeSEH table and
; Windows calls only the exception handlers it lists, so every handler that
; goes into an SEH registration is listed with .SAFESEH.

.386
.model flat
ASSUME FS:NOTHING

; host_crt_eh_tests.cpp
EXTERN _g_hostEhTestRuntime:DWORD
EXTERN _g_hostEhCatchResult:DWORD
EXTERN _HostEhTest_OnCatch:PROC
EXTERN _HostEhTest_OnUnwind:PROC
EXTERN _HostEhTest_OnTermination:PROC
EXTERN _HostEhTest_UnwindHandlerA:PROC
EXTERN _HostEhTest_UnwindHandlerB:PROC
EXTERN _HostEhTest_UnwindHandlerC:PROC

.SAFESEH _HostEhTestFrameHandler
.SAFESEH _HostEhTest_UnwindHandlerA
.SAFESEH _HostEhTest_UnwindHandlerB
.SAFESEH _HostEhTest_UnwindHandlerC

.code

; HostEhTestFrame(desc), cdecl: a frame laid out like the compiler's for
; MSVC 6.0 C++ exception handling: [ebp-4] the EH state, [ebp-8] the
; handler, [ebp-0Ch] the previous registration, [ebp-10h] ESP for the
; continuation, [ebp-14h] the funcinfo (read by the handler below),
; [ebp-24h] and [ebp-34h] two 16-byte catch-object slots. desc: +0 the
; funcinfo, +4 the state while the body runs, +8 body(desc, frame), cdecl.
; Returns 0 when the body returned, otherwise what the continuation sets.
_HostEhTestFrame PROC
    push ebp
    mov ebp, esp
    push -1
    push offset _HostEhTestFrameHandler
    push dword ptr fs:[0]
    mov dword ptr fs:[0], esp
    sub esp, 28h
    push ebx
    push esi
    push edi
    mov dword ptr [ebp-10h], esp
    lea edi, [ebp-34h]
    xor eax, eax
    mov ecx, 8
    rep stosd
    mov eax, dword ptr [ebp+8]
    mov ecx, dword ptr [eax]
    mov dword ptr [ebp-14h], ecx
    mov ecx, dword ptr [eax+4]
    mov dword ptr [ebp-4], ecx
    push ebp
    push eax
    call dword ptr [eax+8]
    add esp, 8
    mov dword ptr [ebp-4], -1
    xor eax, eax
frame_exit::
    mov ecx, dword ptr [ebp-0Ch]
    mov dword ptr fs:[0], ecx
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret
_HostEhTestFrame ENDP
PUBLIC _HostEhTestFrame

; The continuation after a catch block (ESP restored by the runtime).
_HostEhTestContinuation PROC
    mov eax, dword ptr [_g_hostEhCatchResult]
    jmp frame_exit
_HostEhTestContinuation ENDP

; The frame's handler, as the compiler's stub (mov eax, funcinfo; jmp
; __CxxFrameHandler) but with the funcinfo from the frame and the runtime
; under test.
_HostEhTestFrameHandler PROC
    mov eax, dword ptr [esp+8]
    mov eax, dword ptr [eax-8]
    jmp dword ptr [_g_hostEhTestRuntime]
_HostEhTestFrameHandler ENDP

; Catch blocks (EBP = the frame): report, return the continuation.
CATCH_BLOCK MACRO id
_HostEhTestCatch&id PROC
    push ebp
    push id
    call _HostEhTest_OnCatch
    add esp, 8
    mov eax, offset _HostEhTestContinuation
    ret
_HostEhTestCatch&id ENDP
PUBLIC _HostEhTestCatch&id
ENDM

CATCH_BLOCK 0
CATCH_BLOCK 1
CATCH_BLOCK 2
CATCH_BLOCK 3

; Unwind actions (EBP = the frame).
UNWIND_ACTION MACRO id
_HostEhTestUnwind&id PROC
    push ebp
    push id
    call _HostEhTest_OnUnwind
    add esp, 8
    ret
_HostEhTestUnwind&id ENDP
PUBLIC _HostEhTestUnwind&id
ENDM

UNWIND_ACTION 0
UNWIND_ACTION 1
UNWIND_ACTION 2
UNWIND_ACTION 3

; __finally blocks for the __local_unwind2 test.
TERMINATION MACRO id
_HostEhTestTermination&id PROC
    push id
    call _HostEhTest_OnTermination
    add esp, 4
    ret
_HostEhTestTermination&id ENDP
PUBLIC _HostEhTestTermination&id
ENDM

TERMINATION 0
TERMINATION 1
TERMINATION 2
TERMINATION 3

; HostEhTestGlobalUnwind(unwind, registers), cdecl: pushes three SEH
; registrations (handlers C, B, A from the outside in), calls
; unwind(registration C) with EBX, ESI, EDI = registers[0..2], stores
; afterwards EBX, ESI, EDI, EBP - our EBP, fs:[0] - &C into registers[3..7],
; then removes C.
_HostEhTestGlobalUnwind PROC
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    push offset _HostEhTest_UnwindHandlerC
    push dword ptr fs:[0]
    mov dword ptr fs:[0], esp
    push offset _HostEhTest_UnwindHandlerB
    push dword ptr fs:[0]
    mov dword ptr fs:[0], esp
    push offset _HostEhTest_UnwindHandlerA
    push dword ptr fs:[0]
    mov dword ptr fs:[0], esp
    mov eax, dword ptr [ebp+0Ch]
    mov ebx, dword ptr [eax]
    mov esi, dword ptr [eax+4]
    mov edi, dword ptr [eax+8]
    lea eax, [esp+10h]
    push eax
    call dword ptr [ebp+8]
    add esp, 4
    mov eax, dword ptr [ebp+0Ch]
    mov dword ptr [eax+0Ch], ebx
    mov dword ptr [eax+10h], esi
    mov dword ptr [eax+14h], edi
    mov ecx, ebp
    mov dword ptr [eax+18h], ecx
    mov ecx, dword ptr fs:[0]
    lea edx, [esp+10h]
    sub ecx, edx
    mov dword ptr [eax+1Ch], ecx
    mov ecx, dword ptr [esp+10h]
    mov dword ptr fs:[0], ecx
    lea esp, [ebp-0Ch]
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
_HostEhTestGlobalUnwind ENDP
PUBLIC _HostEhTestGlobalUnwind

; HostEhTestNlgNotify(notify, target, frame), cdecl: calls notify with
; EAX = target, EBP = frame and a pushed 0, as _longjmp does.
_HostEhTestNlgNotify PROC
    push ebp
    push ebx
    mov ecx, dword ptr [esp+0Ch]
    mov eax, dword ptr [esp+10h]
    mov ebp, dword ptr [esp+14h]
    push 0
    call ecx
    pop ebx
    pop ebp
    ret
_HostEhTestNlgNotify ENDP
PUBLIC _HostEhTestNlgNotify

END

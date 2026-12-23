; Host versions of the MSVC 6.0 C runtime's SEH helpers (host_crt_eh.cpp has
; the overview), as copies of the original instructions. Assembled with /safeseh (src/s3re/CMakeLists.txt):
; s3re.dll has a SafeSEH table and Windows calls only the exception handlers
; it lists, so every handler below that goes into an SEH registration is
; listed with .SAFESEH.

.386
.model flat
ASSUME FS:NOTHING

EXTERN __imp__RtlUnwind@16:DWORD

PUBLIC _HostNlgDestination
PUBLIC _HostGlobalUnwind2
PUBLIC _HostUnwindHandler
PUBLIC _HostLocalUnwind2
PUBLIC _HostNlgNotify

.SAFESEH _HostUnwindHandler

.data

; _NLG_Destination (the original's at 0x7a5760): what _NLG_Notify tells a
; debugger about a non-local goto: the signature 0x19930520, the target,
; the code and the frame pointer.
_HostNlgDestination dd 19930520h, 0, 0, 0

.code

; __global_unwind2(registration) 0x61ee7c: RtlUnwind(registration, the
; return address, null, 0), which calls the handlers of every SEH frame
; above the registration with the unwinding flag and makes the registration
; the current one. RtlUnwind keeps no register, so all are saved.
_HostGlobalUnwind2 PROC
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    push ebp
    push 0
    push 0
    push offset unwound
    push dword ptr [ebp+8]
    call dword ptr [__imp__RtlUnwind@16]
unwound:
    pop ebp
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret
_HostGlobalUnwind2 ENDP

; _unwind_handler 0x61ee9c: the handler of __local_unwind2's own frame.
; During an unwind (flags & 6) it reports a collided unwind: the
; dispatcher context gets this frame, the result is 3
; (ExceptionCollidedUnwind); otherwise 1 (ExceptionContinueSearch).
_HostUnwindHandler PROC
    mov ecx, dword ptr [esp+4]
    test dword ptr [ecx+4], 6
    mov eax, 1
    jz done
    mov eax, dword ptr [esp+8]
    mov edx, dword ptr [esp+10h]
    mov dword ptr [edx], eax
    mov eax, 3
done:
    ret
_HostUnwindHandler ENDP

; __local_unwind2(registration, stopLevel) 0x61eebe, cdecl: walks the
; _except_handler3 frame's try levels from its current one down to
; stopLevel (or -1); each level's enclosing level is stored first, then a
; __finally block (filter 0) is called after telling the debugger
; (_NLG_Notify with code 0x101). Runs under its own SEH frame
; (_unwind_handler), whose fourth dword the loop uses as scratch.
_HostLocalUnwind2 PROC
    push ebx
    push esi
    push edi
    mov eax, dword ptr [esp+10h]
    push eax
    push -2
    push offset _HostUnwindHandler
    push dword ptr fs:[0]
    mov dword ptr fs:[0], esp
next_level:
    mov eax, dword ptr [esp+20h]
    mov ebx, dword ptr [eax+8]
    mov esi, dword ptr [eax+0Ch]
    cmp esi, -1
    je finished
    cmp esi, dword ptr [esp+24h]
    je finished
    lea esi, [esi+esi*2]
    mov ecx, dword ptr [ebx+esi*4]
    mov dword ptr [esp+8], ecx
    mov dword ptr [eax+0Ch], ecx
    cmp dword ptr [ebx+esi*4+4], 0
    jne next_level
    push 101h
    mov eax, dword ptr [ebx+esi*4+8]
    call _HostNlgNotify
    call dword ptr [ebx+esi*4+8]
    jmp next_level
finished:
    pop dword ptr fs:[0]
    add esp, 0Ch
    pop edi
    pop esi
    pop ebx
    ret
_HostLocalUnwind2 ENDP

; _NLG_Notify 0x61ef52 (EAX = the target; one stack argument, ignored):
; fills _NLG_Destination with the target, the dword at [EBP+8] of the
; caller's frame and EBP itself. Keeps every register but EAX's use.
_HostNlgNotify PROC
    push ebx
    push ecx
    mov ebx, offset _HostNlgDestination
    mov ecx, dword ptr [ebp+8]
    mov dword ptr [ebx+8], ecx
    mov dword ptr [ebx+4], eax
    mov dword ptr [ebx+0Ch], ebp
    pop ecx
    pop ebx
    ret 4
_HostNlgNotify ENDP

END

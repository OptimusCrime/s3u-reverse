// Register-level calls for tests of tiny functions (see raw_call.h).

#include "test/raw_call.h"

namespace s3re::test {

__declspec(naked) void __fastcall RawInvoke(RawCall* /*call*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov esi, ecx                   // the RawCall
        mov ecx, [esi + 0x10]          // args
        mov edx, [esi + 0x14]          // count
    push_next:
        test edx, edx
        jz pushed
        dec edx
        push dword ptr [ecx + edx * 4]
        jmp push_next
    pushed:
        mov edi, esp                   // ESP before the call
        mov ecx, [esi + 0x04]
        mov edx, [esi + 0x08]
        mov eax, [esi + 0x0c]
        call dword ptr [esi]
        mov [esi + 0x18], eax          // resultEax
        mov eax, esp
        sub eax, edi
        mov [esi + 0x1c], eax          // popped
        lea esp, [ebp - 12]
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}

bool CompareTinyFunction(Context& ctx, const TinyFunction& function, int rounds) {
    for (int round = 0; round < rounds; ++round) {
        std::uint32_t args[kMaxRawArgs];
        ctx.rng().Fill(args, sizeof(args));
        RawCall a{*function.original, ctx.rng().Next32(), ctx.rng().Next32(), ctx.rng().Next32(),
                  args, function.stackArgs, 0, 0};
        RawCall b = a;
        b.function = function.ours;
        RawInvoke(&a);
        RawInvoke(&b);
        if (!ctx.Expect((a.resultEax & function.eaxMask) == (b.resultEax & function.eaxMask) &&
                            a.popped == b.popped && a.popped == 4 * function.stackArgs,
                        function.name, __FILE__, __LINE__)) {
            return false;
        }
    }
    return true;
}

}  // namespace s3re::test

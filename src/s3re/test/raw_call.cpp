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
        sub esp, 64                    // room for a callee that pops too much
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
        push dword ptr [esi + 0x20]    // the flags (mov leaves them)
        popfd
        call dword ptr [esi]
        mov [esi + 0x18], eax          // resultEax
        pushfd
        pop dword ptr [esi + 0x2c]     // resultFlags
        mov [esi + 0x24], ecx          // resultEcx
        mov [esi + 0x28], edx          // resultEdx
        cld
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

std::uint32_t RandomFlags(Rng& rng) {
    constexpr std::uint32_t kAlwaysOne = 0x2;
    constexpr std::uint32_t kInterruptEnable = 0x200;
    return (rng.Next32() & kArithmeticFlags) | kAlwaysOne | kInterruptEnable;
}

bool SameOutcome(const RawCall& a, const RawCall& b) {
    return a.resultEax == b.resultEax && a.resultEcx == b.resultEcx && a.resultEdx == b.resultEdx &&
           (a.resultFlags & kArithmeticFlags) == (b.resultFlags & kArithmeticFlags) && a.popped == b.popped;
}

bool CompareTinyFunction(Context& ctx, const TinyFunction& function, int rounds) {
    for (int round = 0; round < rounds; ++round) {
        std::uint32_t args[kMaxRawArgs];
        ctx.rng().Fill(args, sizeof(args));
        RawCall a{*function.original, ctx.rng().Next32(), ctx.rng().Next32(), ctx.rng().Next32(),
                  args, function.stackArgs, 0, 0, RandomFlags(ctx.rng())};
        RawCall b = a;
        b.function = function.ours;
        RawInvoke(&a);
        RawInvoke(&b);
        if (!ctx.Expect(SameOutcome(a, b) && a.popped == 4 * function.stackArgs, function.name, __FILE__,
                        __LINE__)) {
            ctx.Fail(__FILE__, __LINE__, "  eax %08x / %08x, ecx %08x / %08x, edx %08x / %08x, flags %x / %x, popped %u / %u",
                     a.resultEax, b.resultEax, a.resultEcx, b.resultEcx, a.resultEdx, b.resultEdx,
                     a.resultFlags & kArithmeticFlags, b.resultFlags & kArithmeticFlags, a.popped, b.popped);
            return false;
        }
    }
    return true;
}

}  // namespace s3re::test

// The MSVC 6.0 C runtime's _setjmp3 (libs-r12), cdecl; called only by
// libpng's png_create_read_struct 0x5a5030 (setjmp(png_ptr->jmpbuf), count
// 0).
//
//   0x00621d18 _setjmp3(jmp_buf, count, ...) -> 0. Saves EBP, EBX, EDI,
//              ESI, ESP and the return address (+0x00..+0x14), the SEH
//              registration fs:[0] (+0x18), the cookie 'VC20' (+0x20) and
//              the unwind function (+0x24, 0 unless given). The try level
//              (+0x1c): -1 without a registration; with count 0 the
//              registration's own (+0x0c); otherwise the unwind function is
//              the first extra argument, the try level the second, and up
//              to six more extra arguments are copied to +0x28. With count
//              1 the original reads the try level from the unwind
//              function's +0x0c (EAX was reused): kept.
// It works on the caller's registers and stack, so ours is assembly as
// well (S3RE_HOOK_NAKED).

#include "common/word_size.h"
#include "hooks.h"
#include "msvc6/not_in_64bit.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

using SetjmpFn = std::int32_t(__cdecl*)(std::uint32_t* buffer, std::uint32_t count, ...);

void Crt_setjmp3();

S3RE_HOOK_NAKED(0x00621d18, Crt_setjmp3, SetjmpFn, Original_Crt_setjmp3, Crt_setjmp3);

// Purpose: setjmp (libpng's error recovery point): saves the caller's
// registers, stack and exception registration into a jump buffer.
#if S3RE_64BIT()
// (libpng uses the compiler's own setjmp in 64 bits.)
void Crt_setjmp3() {
    NotIn64Bit("Crt_setjmp3");
}
#else
__declspec(naked) void Crt_setjmp3() {
    __asm {
        mov edx, dword ptr [esp + 4]        // the jump buffer
        mov dword ptr [edx], ebp            // +0x00 EBP
        mov dword ptr [edx + 4], ebx        // +0x04 EBX
        mov dword ptr [edx + 8], edi        // +0x08 EDI
        mov dword ptr [edx + 12], esi       // +0x0c ESI
        mov dword ptr [edx + 16], esp       // +0x10 ESP
        mov eax, dword ptr [esp]
        mov dword ptr [edx + 20], eax       // +0x14 the return address
        mov dword ptr [edx + 32], 0x56433230  // +0x20 'VC20'
        mov dword ptr [edx + 36], 0         // +0x24 no unwind function
        mov eax, dword ptr fs:[0]
        mov dword ptr [edx + 24], eax       // +0x18 the SEH registration
        cmp eax, -1
        jne has_registration
        mov dword ptr [edx + 28], -1        // +0x1c no try level
        jmp done
    has_registration:
        mov ecx, dword ptr [esp + 8]        // count
        or ecx, ecx
        je own_level
        mov eax, dword ptr [esp + 12]
        mov dword ptr [edx + 36], eax       // +0x24 the unwind function
        dec ecx
        jne given_level
    own_level:
        mov eax, dword ptr [eax + 12]       // the registration's try level (count 1: the unwind function's +0xc)
        mov dword ptr [edx + 28], eax
        jmp done
    given_level:
        mov eax, dword ptr [esp + 16]
        mov dword ptr [edx + 28], eax       // +0x1c the given try level
        dec ecx
        je done
        push esi                            // up to six more words to +0x28
        push edi
        lea esi, [esp + 28]
        lea edi, [edx + 40]
        cmp ecx, 6
        jbe copy
        mov ecx, 6
    copy:
        rep movsd
        pop edi
        pop esi
    done:
        sub eax, eax
        ret
    }
}
#endif

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: both called from one call instruction with the same registers and
// stack (so the saved registers, stack pointer and return address agree),
// counts 0..9 with random extra arguments, under the test runner's SEH
// registration. Compared: the result and the whole buffer with guard words.

namespace {

std::int32_t CallSetjmp(SetjmpFn fn, std::uint32_t* buffer, std::uint32_t count, const std::uint32_t* extra) {
    std::int32_t result;
    __asm {
        push ebx
        push esi
        push edi
        mov eax, extra
        push dword ptr [eax + 28]
        push dword ptr [eax + 24]
        push dword ptr [eax + 20]
        push dword ptr [eax + 16]
        push dword ptr [eax + 12]
        push dword ptr [eax + 8]
        push dword ptr [eax + 4]
        push dword ptr [eax]
        push count
        push buffer
        mov eax, fn
        mov ebx, 0x11223344
        mov esi, 0x55667788
        mov edi, 0x99aabbcc
        call eax
        add esp, 40
        mov result, eax
        pop edi
        pop esi
        pop ebx
    }
    return result;
}

void CompareSetjmp(test::Context& ctx, SetjmpFn ours) {
    test::Rng& rng = ctx.rng();
    for (int i = 0; i < 400; ++i) {
        std::uint32_t extra[8];
        rng.Fill(extra, sizeof(extra));
        const std::uint32_t count = rng.Below(10);
        // Count 1 reads the "try level" through the unwind function (+0xc),
        // as the original does: point it at readable words.
        static std::uint32_t words[4] = {1, 2, 3, 4};
        if (count == 1 || rng.Chance(1, 4)) {
            extra[0] = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(words));
        }
        std::uint32_t a[24];
        std::uint32_t b[24];
        rng.Fill(a, sizeof(a));
        std::memcpy(b, a, sizeof(a));
        std::int32_t resultA = 0;
        std::int32_t resultB = 0;
        for (int k = 0; k < 2; ++k) {  // the same call site for both
            const std::int32_t r = CallSetjmp(k == 0 ? Original_Crt_setjmp3 : ours, k == 0 ? a : b, count, extra);
            (k == 0 ? resultA : resultB) = r;
        }
        if (!S3RE_EXPECT_EQ(resultA, resultB) || !S3RE_EXPECT_EQ(std::memcmp(a, b, sizeof(a)), 0)) {
            ctx.Fail(__FILE__, __LINE__, "count %u", count);
            return;
        }
    }
}

// Deliberately wrong: copies at most five extra words.
__declspec(naked) void WrongCrtSetjmp3() {
    __asm {
        mov ecx, dword ptr [esp + 8]
        cmp ecx, 7
        jbe fine
        mov dword ptr [esp + 8], 7
    fine:
        jmp Crt_setjmp3
    }
}

}  // namespace

S3RE_TEST(CrtSetjmp_MatchOriginal) {
    CompareSetjmp(ctx, reinterpret_cast<SetjmpFn>(&Crt_setjmp3));
}

S3RE_TEST(CrtSetjmp_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x5E240007, true);
    CompareSetjmp(probe, reinterpret_cast<SetjmpFn>(&WrongCrtSetjmp3));
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6

// Two virtual functions of the lobby message handler base class that only
// answer true (final round s3, 2026-12-09). Each body is 5 bytes followed
// by nop padding, which Detours uses (CLAUDE.md "Detours and tiny
// functions"). The originals set only AL and leave the rest of EAX, ECX,
// EDX and the flags as they were; the bodies are their instructions,
// written naked (fix wip/l3, 2026-12-09: callers may compute with the
// leftover bits, which the C++ bodies of round s3 cleared), and the tests
// compare all of EAX, ECX, EDX and the flags.
//
// Lobby::CLMMessageHandler::vf01 (0x005eec30): mov al, 1; ret 4.
// Lobby::CLMMessageHandler::vf02 (0x005eec40): mov al, 1; ret 8.

#include "common/word_size.h"
#include "hooks.h"
#include "msvc6/not_in_64bit.h"
#include "test/difftest.h"
#include "test/raw_call.h"

#include <cstdint>

namespace s3re::game {

// Purpose: A lobby message handler slot with one argument that the base
// class answers with true (probably "message handled / accepted").
#if S3RE_64BIT()
void CLMMessageHandler_vf01() {
    msvc6::NotIn64Bit("CLMMessageHandler_vf01");
}
#else
__declspec(naked) void CLMMessageHandler_vf01() {
    __asm {
        mov al, 1
        ret 4
    }
}
#endif

// Purpose: A lobby message handler slot with two arguments that the base
// class answers with true (probably "message handled / accepted").
#if S3RE_64BIT()
void CLMMessageHandler_vf02() {
    msvc6::NotIn64Bit("CLMMessageHandler_vf02");
}
#else
__declspec(naked) void CLMMessageHandler_vf02() {
    __asm {
        mov al, 1
        ret 8
    }
}
#endif

using NakedFn = void (*)();

S3RE_HOOK_NAKED(0x005eec30, CLMMessageHandler_vf01, NakedFn, Original_CLMMessageHandler_vf01,
                CLMMessageHandler_vf01);
S3RE_HOOK_NAKED(0x005eec40, CLMMessageHandler_vf02, NakedFn, Original_CLMMessageHandler_vf02,
                CLMMessageHandler_vf02);

#if S3RE_WITH_TESTS
// Tests (test/raw_call.h): random ECX, EDX, EAX, flags and stack
// arguments; EAX, ECX, EDX, the flags and the bytes popped compared.

S3RE_TEST(LobbyHandlerConstantSlots_MatchOriginal) {
    const test::TinyFunction functions[] = {
        {"CLMMessageHandler_vf01", reinterpret_cast<const void* const*>(&Original_CLMMessageHandler_vf01),
         reinterpret_cast<const void*>(&CLMMessageHandler_vf01), 1},
        {"CLMMessageHandler_vf02", reinterpret_cast<const void* const*>(&Original_CLMMessageHandler_vf02),
         reinterpret_cast<const void*>(&CLMMessageHandler_vf02), 2},
    };
    test::CompareTinyFunctions(ctx, functions);
}

S3RE_TEST(LobbyHandlerConstantSlots_ComparisonDetectsWrongImplementation) {
    // The two swapped: same answer, wrong `ret N`.
    const test::TinyFunction wrong[] = {
        {"swapped", reinterpret_cast<const void* const*>(&Original_CLMMessageHandler_vf01),
         reinterpret_cast<const void*>(&CLMMessageHandler_vf02), 1},
    };
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    test::CompareTinyFunctions(probe, wrong);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

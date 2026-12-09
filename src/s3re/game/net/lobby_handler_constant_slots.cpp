// Two virtual functions of the lobby message handler base class that only
// answer true (final round s3, 2026-12-09). Each body is 5 bytes followed
// by nop padding, which Detours uses (CLAUDE.md "Detours and tiny
// functions"). The originals set only AL; their callers use only AL (bool
// results by the MSVC 6 convention), so EAX is compared in AL.
//
// Lobby::CLMMessageHandler::vf01 (0x005eec30): mov al, 1; ret 4.
// Lobby::CLMMessageHandler::vf02 (0x005eec40): mov al, 1; ret 8.

#include "hooks.h"
#include "test/difftest.h"
#include "test/raw_call.h"

#include <cstdint>

namespace s3re::game {

// Purpose: A lobby message handler slot with one argument that the base
// class answers with true (probably "message handled / accepted").
bool __fastcall CLMMessageHandler_vf01(void* /*self*/, void* /*edx*/, std::uint32_t) {
    return true;
}

// Purpose: A lobby message handler slot with two arguments that the base
// class answers with true (probably "message handled / accepted").
bool __fastcall CLMMessageHandler_vf02(void* /*self*/, void* /*edx*/, std::uint32_t, std::uint32_t) {
    return true;
}

using HandlerSlot1Fn = bool(__fastcall*)(void* self, void* edx, std::uint32_t);
using HandlerSlot2Fn = bool(__fastcall*)(void* self, void* edx, std::uint32_t, std::uint32_t);

S3RE_HOOK(0x005eec30, CLMMessageHandler_vf01, HandlerSlot1Fn, Original_CLMMessageHandler_vf01, CLMMessageHandler_vf01);
S3RE_HOOK(0x005eec40, CLMMessageHandler_vf02, HandlerSlot2Fn, Original_CLMMessageHandler_vf02, CLMMessageHandler_vf02);

// Tests (test/raw_call.h): random ECX, EDX, EAX and stack arguments; AL and
// the bytes popped compared.

S3RE_TEST(LobbyHandlerConstantSlots_MatchOriginal) {
    const test::TinyFunction functions[] = {
        {"CLMMessageHandler_vf01", reinterpret_cast<const void* const*>(&Original_CLMMessageHandler_vf01),
         reinterpret_cast<const void*>(&CLMMessageHandler_vf01), 1, 0xFF},
        {"CLMMessageHandler_vf02", reinterpret_cast<const void* const*>(&Original_CLMMessageHandler_vf02),
         reinterpret_cast<const void*>(&CLMMessageHandler_vf02), 2, 0xFF},
    };
    test::CompareTinyFunctions(ctx, functions);
}

S3RE_TEST(LobbyHandlerConstantSlots_ComparisonDetectsWrongImplementation) {
    // The two swapped: same answer, wrong `ret N`.
    const test::TinyFunction wrong[] = {
        {"swapped", reinterpret_cast<const void* const*>(&Original_CLMMessageHandler_vf01),
         reinterpret_cast<const void*>(&CLMMessageHandler_vf02), 1, 0xFF},
    };
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    test::CompareTinyFunctions(probe, wrong);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game

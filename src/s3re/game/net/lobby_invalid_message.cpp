// Lobby::CLMMessageHandler::OnInvalidMessage (0x00603c20, Dirk\protocol.cpp;
// was Lobby::CLMGeneric::CLMGeneric_603c20; r18-part7; our name):
// (const CLMMessageBlock* block, const CLMGeneric* message) ret 8, the
// default case of CLMMessageHandler::Dispatch 0x5eec50.
//
// DebugLog("Invalid message %u", message's id (GetId 0x6021a0, AL)), then a
// failed check "false" (line 821): the file and expression strings built
// through temporaries (file: _Tidy, assign(text), a copy by assign 0x401d60
// (0, -1), assign 0x401d60 (0, npos); expression: _Tidy, assign(text), a
// substring copy 0x4078a0 (0, -1), assign (0, npos); each temporary
// _Tidy(true); all allocator bytes are the low byte of the message
// argument, whose slot the original reuses) and Lobby::ThrowDataError
// 0x5ffcc0 throws; the original's unwinding destroys the expression and the
// file (~string 0x401b60). The code after the throw (copies of the two
// arguments handed to 0x60abf0 / 0x60ac70) is never reached.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_CLMGeneric_GetId(void* self, void*);  // game/net/protocol_messages.cpp
void __fastcall Lobby_ThrowDataError(const ::s3re::msvc6::String* text, const ::s3re::msvc6::String* file,
                                     std::int32_t line);  // game/framework/win32_exceptions.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uintptr_t kGetId = 0x006021a0;           // CLMGeneric::GetId (AL)
constexpr std::uintptr_t kFromSubstr = 0x004078a0;      // string(x, pos, n, allocator)
constexpr std::uintptr_t kThrowDataError = 0x005ffcc0;  // Lobby::ThrowDataError(text, file; line)
constexpr std::int32_t kLineInvalid = 821;


void FromText(String* s, const char* text, std::uint8_t allocator) {
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
    msvc6::String_AssignChars(s, nullptr, text, msvc6::detail::Length(text));
}

}  // namespace

using InvalidMessageFn = void(__fastcall*)(void* self, void* edx, const void* block, const void* message);

// Purpose: The lobby message handler's answer to a message of an unknown
// kind: logs its id and throws the lobby's data error.
void __fastcall Lobby_CLMMessageHandler_OnInvalidMessage(void* /*self*/, void* /*edx*/, const void* /*block*/,
                                                         const void* message) {
    const std::uint32_t id = S3RE_CALL(kGetId, Lobby_CLMGeneric_GetId)(const_cast<void*>(message), nullptr) & 0xFF;
    GameDebugLog(texts::kInvalidMessage, id);
    // The original reuses the argument's stack slot for the allocators.
    std::uint8_t allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(message));
    String file{};
    file.allocator = allocator;
    msvc6::String_Tidy(&file, nullptr, 0);
    {
        String fromText{};
        FromText(&fromText, texts::kProtocolFile.c_str(), allocator);
        String copy{};
        copy.allocator = allocator;
        msvc6::String_Tidy(&copy, nullptr, 0);
        msvc6::String_AssignSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu);
        msvc6::String_AssignSubstr(&file, nullptr, &copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&copy, nullptr, 1);
        msvc6::String_Tidy(&fromText, nullptr, 1);
    }
    String expression{};
    expression.allocator = allocator;
    msvc6::String_Tidy(&expression, nullptr, 0);
    {
        String fromText{};
        FromText(&fromText, texts::kFalse.c_str(), allocator);
        String copy{};
        const String* made = S3RE_CALL(kFromSubstr, msvc6::String_FromSubstr)(&copy, nullptr, &fromText, 0,
                                                                              0xFFFFFFFFu, &allocator);
        msvc6::String_AssignSubstr(&expression, nullptr, made, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&copy, nullptr, 1);
        msvc6::String_Tidy(&fromText, nullptr, 1);
    }
    __try {
        S3RE_CALL(kThrowDataError, Lobby_ThrowDataError)(&expression, &file, kLineInvalid);
    } __finally {
        msvc6::String_Destroy(&expression, nullptr);
        msvc6::String_Destroy(&file, nullptr);
    }
}

S3RE_HOOK(0x00603c20, Lobby_CLMMessageHandler_OnInvalidMessage, InvalidMessageFn,
          Original_Lobby_CLMMessageHandler_OnInvalidMessage, Lobby_CLMMessageHandler_OnInvalidMessage);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the message at a random scene offset (its low byte
// is the strings' allocator byte), GetId a stub with a random EAX; the real
// ThrowDataError. Compared: the scene, the heap, the DebugLog and call logs
// and the exception.
// ---------------------------------------------------------------------------

namespace {

std::uint32_t g_id = 0;

void Compare(test::Context& ctx, InvalidMessageFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        rng.Fill(initial.data(), 0x400);
        g_id = rng.Next32();
        const std::size_t message = 0x100 + rng.Below(0x100);
        auto run = [&](InvalidMessageFn f) {
            test::CalleeStubs stubs;
            stubs.Install<0, kGetId>([](CGameData*, std::uint32_t, const std::uint32_t*) { return g_id; });
            return test::scene::Run(
                initial.data(), test::scene::RunOptions{},
                [&] {
                    f(test::scene::ScenePtr(0x10), nullptr, test::scene::ScenePtr(0x20),
                      test::scene::ScenePtr(message));
                    return 0u;
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_Lobby_CLMMessageHandler_OnInvalidMessage);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0, "OnInvalidMessage", n)) {
            return;
        }
    }
}

// Wrong: the id is not masked to its low byte.
void __fastcall WrongInvalid(void* self, void* edx, const void* block, const void* message) {
    GameDebugLog(texts::kInvalidMessage, S3RE_CALL(kGetId, Lobby_CLMGeneric_GetId)(const_cast<void*>(message), nullptr));
    Lobby_CLMMessageHandler_OnInvalidMessage(self, edx, block, message);
}

}  // namespace

S3RE_TEST(LobbyInvalidMessage_MatchOriginal) {
    Compare(ctx, &Lobby_CLMMessageHandler_OnInvalidMessage, 1000);
}

S3RE_TEST(LobbyInvalidMessage_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongInvalid, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

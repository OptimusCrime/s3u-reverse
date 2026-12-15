// The CLobbySession handlers that create the session's own player record
// (Dirk\lobbyclient.cpp; r20-part5): vf32_sub48 (0x005d7300, CLMMessage14)
// and vf33_sub48 (0x005d7830, CLMMessage36, "CLAN-logon"), each
// (sender, message) ret 8 on the CLMMessageHandler base (+0x48). Shared
// parts: lobby_session_handlers.h.
//
// - ASSERT(lpFrom == lpServer) (lines 2017 / 2027; both strings by
//   _Tidy(false) + temporaries), then ASSERT(lpPlayer == NULL) on the
//   session's own player (+0x5c) (lines 2019 / 2029; the condition string
//   default-constructed), both ThrowDataError.
// - vf33 only: DebugLog "CLAN-logon: %i %s" with ReadMessageDword4 and the
//   message's text (CLMMessage36::GetText 0x5e8250 into a local, "" 0x6553a0
//   without a buffer; the local erased and _Tidy(true) inline).
// - new 0x54 bytes (freed if the construction throws); if the block is
//   there, a CPlayer built in it by CPlayer_full (0x5d9f40):
//     vf32: (CLMMessage14::GetDword4 0x5e8000, 0, "" (string(text, -1)),
//       "" (default constructor + temporaries; made first), the session's
//       socket address (+4) copied by value (0x5ecd50), 0);
//     vf33: (ReadMessageDword 0x5e9b60, ReadMessageDword4 0x5eb160,
//       "" (string(text, -1)), the message's text (GetText, read after the
//       address copy), the address, 0).
//   The two strings are destroyed by flag bits (1: the first, 2: the
//   second), as the original's; the second of vf33 by erase + _Tidy(true).
// - The result (0 without a block) stored as the own player; if it is 0,
//   Win32::ThrowOutOfMemory ("lpPlayer", lines 2022 / 2033). EAX: the own
//   player.
// Unwinding (EH maps 0x6864c8, 0x6865d0) by stage: in vf32 the address
// copy is never unwound by the caller (no state for it is ever entered);
// in vf33 it is while GetText runs.
//
// Known difference (uninitialized stack data): the assertion strings' and
// the default-constructed "" string's allocator bytes are uninitialized
// frame bytes in the original, 0 in ours; the latter can be copied into
// the new CPlayer's string by CPlayer_full (no behavioural effect: the
// allocator is empty).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_session_handlers.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"

#include <cstddef>
#include <cstdint>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_ReadMessageDword4(void* self, void*);  // game/net/lobby_socket_address.cpp
void* __fastcall Lobby_CSocketAddress_Copy(void* self, void*,
                                           const void* other);       // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_ReadMessageDword(void* self, void*);  // game/net/lobby_socket_address.cpp
}  // namespace s3re::game
namespace s3re::game {
std::uint32_t __fastcall LobbyClient_CPlayer_ConstructFull(
    void* self, void* edx, std::uint32_t id, std::uint32_t unk08, const msvc6::String* name,
    const msvc6::String* text, lobby::SocketAddressRecord address,
    std::uint32_t unk50);  // game/net/lobby_player_records.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using namespace lobby_handlers;

constexpr std::uint32_t kPlayerBytes = 0x54;
constexpr std::uintptr_t kAddressCopy = 0x005ecd50;      // Lobby::CSocketAddress::CSocketAddress_copy
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (fastcall, line)
constexpr std::uintptr_t kDebugLog = 0x00428720;
S3RE_CODE_CONSTANT std::uintptr_t kMessage14Id = S3RE_CODE(0x005e8000, Lobby_CLMMessage14_GetDword4);       // Lobby::CLMMessage14::GetDword4
S3RE_CODE_CONSTANT std::uintptr_t kMessage36Text = S3RE_CODE(0x005e8250, Lobby_CLMMessage36_GetText);     // Lobby::CLMMessage36::GetText (hidden result)
constexpr std::uintptr_t kReadDword4 = 0x005eb160;        // Lobby::ReadMessageDword4
constexpr std::uintptr_t kReadDword = 0x005e9b60;         // Lobby::ReadMessageDword

constexpr std::uint32_t kFirstString = 1;   // flag bits of the two strings
constexpr std::uint32_t kSecondString = 2;

// The session's socket address (the Lobby::CUDPSession part at +4).
constexpr std::uint32_t kSessionAddress = 0x04;

// operator delete as an unwind entry (the EH map's funclet).
std::uint32_t __fastcall FreeBlock(std::uint32_t block, void*) {
    return msvc6::GameOperatorDelete(Pointer(block));
}

enum class Kind { Message14, ClanLogon };

struct OwnPlayerHandler {
    Kind kind;
    std::int32_t fromServerLine;
    std::int32_t noPlayerLine;
    std::int32_t outOfMemoryLine;
};

constexpr OwnPlayerHandler kMessage14{Kind::Message14, 2017, 2019, 2022};
constexpr OwnPlayerHandler kClanLogon{Kind::ClanLogon, 2027, 2029, 2033};

void AssertNoPlayer(std::int32_t line) {
    AssertFailed({texts::kLobbyClientSourceFile.c_str(), kTidyTemps, texts::kLpPlayerIsNull.c_str(), kDefaultTemps,
                  kThrowDataError, line});
}

// A string erased and freed the way the inlined destructor of a hidden
// result does it (the entry first retargeted to _Tidy(true)).
void EraseAndFree(Cleanups& c, String* s) {
    c.Retarget(kStringTidyFree);
    Call(S3RE_CALL(kStringErase, msvc6::String_Erase), s, 0, Npos());
    c.Pop();
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), s, 1);
}

void LogClanLogon(Cleanups& c, std::uint32_t message) {
    String text{};
    const auto* const read = static_cast<const String*>(Pointer(Call(kMessage36Text, message, Address(&text))));
    c.Push(kStringDestroy, &text);
    const char* const chars = read->ptr != nullptr ? read->ptr : g_stringNullBuffer.get();
    const std::uint32_t id = Call(S3RE_CALL(kReadDword4, Lobby_ReadMessageDword4), message);
    using DebugLogFn = void(__cdecl*)(const char* format, ...);
    S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, DebugLogFn)(texts::kLogClanLogon.c_str(), id, chars);
    EraseAndFree(c, &text);
}

std::uint32_t HandleOwnPlayer(void* self, std::uint32_t sender, std::uint32_t message, const OwnPlayerHandler& h) {
    LobbySession* const session = SessionOf(self);
    Cleanups c;
    volatile std::uint32_t flags = 0;
    String first{};
    String second{};
    AddressByValue address{};
    std::uint32_t result = 0;
    Guarded(c, [&] {
        if (sender != session->connectionArg) {
            AssertFromServer(kTidyTemps, h.fromServerLine);
        }
        if (session->ownPlayer != 0) {
            AssertNoPlayer(h.noPlayerLine);
        }
        if (h.kind == Kind::ClanLogon) {
            LogClanLogon(c, message);
        }
        void* const block = msvc6::GameOperatorNew(kPlayerBytes);
        const int base = c.Depth();
        c.Push(Address(&FreeBlock), block);
        std::uint32_t made = 0;
        if (block != nullptr) {
            const std::uint32_t sessionAddress = Address(session) + kSessionAddress;
            if (h.kind == Kind::Message14) {
                BuildString(c, &second, texts::kEmpty.c_str(), kDefaultTemps);
                c.Pop();
                flags = kFirstString;
                c.PushIf(kStringDestroy, Address(&second), &flags, kFirstString);
                Call(S3RE_CALL(kStringFromChars, msvc6::String_FromChars), &first, Address(texts::kEmpty.c_str()),
                     0xFFFFFFFFu);
                flags = kFirstString | kSecondString;
                c.PushIf(kStringDestroy, Address(&first), &flags, kSecondString);
                Call(S3RE_CALL(kAddressCopy, Lobby_CSocketAddress_Copy), &address, sessionAddress);
                const std::uint32_t id = Call(kMessage14Id, message);
                made = S3RE_CALL_AS(kPlayerFull, LobbyClient_CPlayer_ConstructFull, PlayerFullFn)(
                    block, nullptr, id, 0, Address(&first), Address(&second), address, 0);
            } else {
                Call(S3RE_CALL(kStringFromChars, msvc6::String_FromChars), &first, Address(texts::kEmpty.c_str()),
                     0xFFFFFFFFu);
                flags = kFirstString;
                c.PushIf(kStringDestroy, Address(&first), &flags, kFirstString);
                Call(S3RE_CALL(kAddressCopy, Lobby_CSocketAddress_Copy), &address, sessionAddress);
                c.Push(kAddressDestroy, &address);
                const std::uint32_t text = Call(kMessage36Text, message, Address(&second));
                c.Pop();
                flags = kFirstString | kSecondString;
                c.PushIf(kStringDestroy, Address(&second), &flags, kSecondString);
                const std::uint32_t count = Call(S3RE_CALL(kReadDword4, Lobby_ReadMessageDword4), message);
                const std::uint32_t id = Call(S3RE_CALL(kReadDword, Lobby_ReadMessageDword), message);
                made = S3RE_CALL_AS(kPlayerFull, LobbyClient_CPlayer_ConstructFull, PlayerFullFn)(
                    block, nullptr, id, count, Address(&first), text, address, 0);
            }
        }
        c.PopTo(base);
        session->ownPlayer = made;
        if (h.kind == Kind::Message14) {
            if ((flags & kSecondString) != 0) {
                flags = flags & ~kSecondString;
                Call(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &first);
            }
            if ((flags & kFirstString) != 0) {
                Call(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &second);
            }
        } else {
            if ((flags & kSecondString) != 0) {
                flags = flags & ~kSecondString;
                c.Push(kStringDestroy, &second);
                EraseAndFree(c, &second);
            }
            if ((flags & kFirstString) != 0) {
                Call(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &first);
            }
        }
        if (session->ownPlayer == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
                texts::kLpPlayer.c_str(), texts::kLobbyClientSourceFile.c_str(), h.outOfMemoryLine);
        }
        result = session->ownPlayer;
    });
    return result;
}

}  // namespace

using HandlerFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t sender, std::uint32_t message);

std::uint32_t __fastcall LobbyClient_CLobbySession_OnMessage14(void* self, void* edx, std::uint32_t sender,
                                                               std::uint32_t message);
std::uint32_t __fastcall LobbyClient_CLobbySession_OnClanLogon(void* self, void* edx, std::uint32_t sender,
                                                               std::uint32_t message);

S3RE_HOOK(0x005d7300, LobbyClient_CLobbySession_OnMessage14, HandlerFn, Original_LobbyClient_CLobbySession_OnMessage14,
          LobbyClient_CLobbySession_OnMessage14);
S3RE_HOOK(0x005d7830, LobbyClient_CLobbySession_OnClanLogon, HandlerFn, Original_LobbyClient_CLobbySession_OnClanLogon,
          LobbyClient_CLobbySession_OnClanLogon);

// Purpose: probably the lobby server's logon answer with the own player's
// id: the session creates its own player record.
std::uint32_t __fastcall LobbyClient_CLobbySession_OnMessage14(void* self, void* /*edx*/, std::uint32_t sender,
                                                               std::uint32_t message) {
    return HandleOwnPlayer(self, sender, message, kMessage14);
}

// Purpose: the clan server's logon answer: logged, and the session creates
// its own player record with the id and name from the message.
std::uint32_t __fastcall LobbyClient_CLobbySession_OnClanLogon(void* self, void* /*edx*/, std::uint32_t sender,
                                                               std::uint32_t message) {
    return HandleOwnPlayer(self, sender, message, kClanLogon);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the handler on a random session in the scene kit's scene (self =
// scene +0x48; the own player 0 seven times in eight); stubs for the
// message readers (the text as a random string over a scene buffer), the
// address copy (random words), the three throwers (always throw);
// CPlayer_full through a jump to a recording fake (returns its block, or
// 0 one time in eight, which reaches ThrowOutOfMemory). Operator new and
// delete are the scene heap's; the string members and DebugLog run for
// real. Any stub may throw (one throw per run). Compared: EAX, the
// exception, the stub calls, the heap log and arena, the scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

bool g_returnNull = false;

std::uint32_t __fastcall FakePlayerFullOrNull(void* self, void* edx, std::uint32_t dword8, std::uint32_t count,
                                              std::uint32_t textA, std::uint32_t textB, AddressByValue address,
                                              std::uint32_t last) {
    const std::uint32_t made = FakePlayerFull(self, edx, dword8, count, textA, textB, address, last);
    return g_returnNull ? 0 : made;
}

void InstallStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    auto thrower = [](CGameData*, std::uint32_t, A) -> std::uint32_t {
        ++g_calls;
        ThrowGameException();
        return 0;
    };
    stubs.Install<1, kThrowDataErrorAddress>(thrower);
    stubs.Install<1, kThrowOutOfMemory>(thrower);
    stubs.Install<0, kMessage14Id>(plain);
    stubs.Install<0, kReadDword4>(plain);
    stubs.Install<0, kReadDword>(plain);
    stubs.Install<1, kMessage36Text>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        PutRandomString(static_cast<msvc6::String*>(Pointer(a[0])), 0x3200);
        return a[0];
    });
    stubs.Install<1, kAddressCopy>([](CGameData* w, std::uint32_t s, A a) {
        MaybeThrow();
        auto* const words = static_cast<std::uint32_t*>(Pointer(Address(w) + s));
        const auto* const from = static_cast<const std::uint32_t*>(Pointer(a[0]));
        for (int k = 0; k < 9; ++k) {
            words[k] = from[k] ^ test::scene::Current().rng.Next32();
        }
        return Address(words);
    });
    stubs.Install<0, kAddressDestroy>(plain);
}

void Compare(test::Context& ctx, HandlerFn original, HandlerFn ours, int cases) {
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        if (rng.Chance(7, 8)) {
            session->ownPlayer = 0;
        }
        const std::uint32_t sender = rng.Chance(7, 8) ? session->connectionArg : rng.Next32();
        const bool returnNull = rng.Chance(1, 8);
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(12) : 0;
        auto run = [&](HandlerFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            g_returnNull = returnNull;
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            test::ScopedJump fake(kPlayerFull, reinterpret_cast<const void*>(&FakePlayerFullOrNull));
            return test::scene::Run(initial.data(), options, [&] {
                test::ZeroStackBelow();
                return f(test::scene::ScenePtr(offsetof(LobbySession, vtable48)), nullptr, sender,
                         test::scene::SceneAt(kMessageAt));
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "own player handler", i)) {
            return;
        }
    }
}

}  // namespace

S3RE_TEST(LobbyOwnPlayer_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_OnMessage14, &LobbyClient_CLobbySession_OnMessage14, 3000);
    Compare(ctx, Original_LobbyClient_CLobbySession_OnClanLogon, &LobbyClient_CLobbySession_OnClanLogon, 3000);
}

S3RE_TEST(LobbyOwnPlayer_ComparisonDetectsWrongImplementation) {
    // The two handlers read different messages: each must be caught as the other.
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_OnMessage14, &LobbyClient_CLobbySession_OnClanLogon, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

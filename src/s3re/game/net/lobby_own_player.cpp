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

#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/socket_address.h"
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
// The functions called here.
// The destructors pushed on the unwind stack here.
namespace s3re::game {
void __fastcall DestroyStringMember14_411980(s3re::game::lobby::SocketAddress* self, void*);  // 0x411980
}  // namespace s3re::game
namespace s3re::game::lobby {
struct SocketAddress;
}  // namespace s3re::game::lobby

namespace s3re::game {
std::uint32_t __fastcall Lobby_CLMMessage14_GetDword4(s3re::game::framework::CLMGeneric* self, void*);  // 0x5e8000
s3re::msvc6::String* __fastcall Lobby_CLMMessage36_GetText(s3re::game::framework::CLMGeneric* self, void*, s3re::msvc6::String* result);  // 0x5e8250
}  // namespace s3re::game
namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6

namespace s3re::game {
std::uint32_t __fastcall Lobby_ReadMessageDword4(s3re::game::framework::CLMGeneric* self, void*);  // game/net/lobby_socket_address.cpp
s3re::game::lobby::SocketAddress* __fastcall Lobby_CSocketAddress_Copy(lobby::SocketAddress* self, void*,
                                           const s3re::game::lobby::SocketAddress* other);       // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_ReadMessageDword(s3re::game::framework::CLMGeneric* self, void*);  // game/net/lobby_socket_address.cpp
}  // namespace s3re::game
namespace s3re::game {
std::uint32_t __fastcall LobbyClient_CPlayer_ConstructFull(
    s3re::game::lobby::Player* self, void* edx, std::uint32_t id, std::uint32_t unk08, const msvc6::String* name,
    const msvc6::String* text, lobby::SocketAddress address,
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
S3RE_CODE_CONSTANT std::uintptr_t kMessage14Id = S3RE_CODE(0x005e8000, Lobby_CLMMessage14_GetDword4);       // Lobby::CLMMessage14::GetDword4
S3RE_CODE_CONSTANT std::uintptr_t kMessage36Text = S3RE_CODE(0x005e8250, Lobby_CLMMessage36_GetText);     // Lobby::CLMMessage36::GetText (hidden result)
constexpr std::uintptr_t kReadDword4 = 0x005eb160;        // Lobby::ReadMessageDword4
constexpr std::uintptr_t kReadDword = 0x005e9b60;         // Lobby::ReadMessageDword

constexpr std::uint32_t kFirstString = 1;   // flag bits of the two strings
constexpr std::uint32_t kSecondString = 2;

// The session's socket address (the Lobby::CUDPSession part at +4).
constexpr std::uint32_t kSessionAddress = 0x04;

// operator delete as an unwind entry (the EH map's funclet).
std::uint32_t __fastcall FreeBlock(void* block, void*) {
    return msvc6::GameOperatorDelete(block);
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
                  S3RE_CALL(kThrowDataError, Lobby_ThrowDataError), line});
}

// A string erased and freed the way the inlined destructor of a hidden
// result does it (the entry first retargeted to _Tidy(true)).
void EraseAndFree(Cleanups& c, String* s) {
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    s->Erase(0, Npos());
    c.Pop();
    s->Tidy(1);
}

void LogClanLogon(Cleanups& c, s3re::game::framework::CLMGeneric* message) {
    String text{};
    const auto* const read = S3RE_CALL(kMessage36Text, Lobby_CLMMessage36_GetText)(message, nullptr, &text);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &text);
    const char* const chars = read->ptr != nullptr ? read->ptr : g_stringNullBuffer.get();
    const std::uint32_t id = message->DwordAt4();
    GameDebugLog(texts::kLogClanLogon, id, chars);
    EraseAndFree(c, &text);
}

void HandleOwnPlayer(s3re::game::lobby::MessageHandler* self, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message, const OwnPlayerHandler& h) {
    LobbySession* const session = self->Session();
    Cleanups c;
    volatile std::uint32_t flags = 0;
    String first{};
    String second{};
    AddressByValue address{};
    Guarded(c, [&] {
        if (sender != session->server) {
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
        c.Push(&FreeBlock, block);
        std::uint32_t made = 0;
        if (block != nullptr) {
            const lobby::SocketAddress* const sessionAddress = reinterpret_cast<const lobby::SocketAddress*>(Address(session) + kSessionAddress);
            if (h.kind == Kind::Message14) {
                BuildString(c, &second, texts::kEmpty.c_str(), kDefaultTemps);
                c.Pop();
                flags = kFirstString;
                c.PushIf(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &second, &flags, kFirstString);
                first.FromChars(texts::kEmpty.c_str(), 0xFFFFFFFFu);
                flags = kFirstString | kSecondString;
                c.PushIf(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &first, &flags, kSecondString);
                reinterpret_cast<lobby::SocketAddress*>(&address)->Copy(
                    sessionAddress);
                const std::uint32_t id = S3RE_CALL(kMessage14Id, Lobby_CLMMessage14_GetDword4)(message, nullptr);
                made = S3RE_CALL_AS(kPlayerFull, LobbyClient_CPlayer_ConstructFull, PlayerFullFn)(
                    block, nullptr, id, 0, Address(&first), Address(&second), address, 0);
            } else {
                first.FromChars(texts::kEmpty.c_str(), 0xFFFFFFFFu);
                flags = kFirstString;
                c.PushIf(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &first, &flags, kFirstString);
                reinterpret_cast<lobby::SocketAddress*>(&address)->Copy(
                    sessionAddress);
                c.Push(S3RE_CALL(kAddressDestroy, DestroyStringMember14_411980), &address);
                const msvc6::String* const text = S3RE_CALL(kMessage36Text, Lobby_CLMMessage36_GetText)(message, nullptr, &second);
                c.Pop();
                flags = kFirstString | kSecondString;
                c.PushIf(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &second, &flags, kSecondString);
                const std::uint32_t count = message->DwordAt4();
                const std::uint32_t id = message->FirstDword();
                made = S3RE_CALL_AS(kPlayerFull, LobbyClient_CPlayer_ConstructFull, PlayerFullFn)(
                    block, nullptr, id, count, Address(&first), reinterpret_cast<std::uintptr_t>(text), address, 0);
            }
        }
        c.PopTo(base);
        session->ownPlayer = reinterpret_cast<lobby::Player*>(made);
        if (h.kind == Kind::Message14) {
            if ((flags & kSecondString) != 0) {
                flags = flags & ~kSecondString;
                first.Destroy();
            }
            if ((flags & kFirstString) != 0) {
                second.Destroy();
            }
        } else {
            if ((flags & kSecondString) != 0) {
                flags = flags & ~kSecondString;
                c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &second);
                EraseAndFree(c, &second);
            }
            if ((flags & kFirstString) != 0) {
                first.Destroy();
            }
        }
        if (session->ownPlayer == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
                texts::kLpPlayer.c_str(), texts::kLobbyClientSourceFile.c_str(), h.outOfMemoryLine);
        }
    });
}

}  // namespace

using HandlerFn = std::uint32_t(__fastcall*)(s3re::game::lobby::MessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message);

void __fastcall LobbyClient_CLobbySession_OnMessage14(s3re::game::lobby::MessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnClanLogon(s3re::game::lobby::MessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message);

S3RE_HOOK(0x005d7300, LobbyClient_CLobbySession_OnMessage14, decltype(&LobbyClient_CLobbySession_OnMessage14), Original_LobbyClient_CLobbySession_OnMessage14,
          LobbyClient_CLobbySession_OnMessage14);
S3RE_HOOK(0x005d7830, LobbyClient_CLobbySession_OnClanLogon, decltype(&LobbyClient_CLobbySession_OnClanLogon), Original_LobbyClient_CLobbySession_OnClanLogon,
          LobbyClient_CLobbySession_OnClanLogon);

// Purpose: probably the lobby server's logon answer with the own player's
// id: the session creates its own player record.
void __fastcall LobbyClient_CLobbySession_OnMessage14(s3re::game::lobby::MessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message) {
    HandleOwnPlayer(self, sender, message, kMessage14);
}

// Purpose: the clan server's logon answer: logged, and the session creates
// its own player record with the id and name from the message.
void __fastcall LobbyClient_CLobbySession_OnClanLogon(s3re::game::lobby::MessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message) {
    HandleOwnPlayer(self, sender, message, kClanLogon);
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
        s3re::game::lobby::SocketAddress* const sender =
            rng.Chance(7, 8) ? session->server : test::AnyPointer(rng.Next32());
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
                return f(reinterpret_cast<lobby::MessageHandler*>(test::scene::ScenePtr(offsetof(LobbySession, handler))), nullptr, sender,
                         reinterpret_cast<s3re::game::framework::CLMGeneric*>(test::scene::SceneAt(kMessageAt)));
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
    Compare(ctx, test::AnyFunction(Original_LobbyClient_CLobbySession_OnMessage14), test::AnyFunction(&LobbyClient_CLobbySession_OnMessage14), 3000);
    Compare(ctx, test::AnyFunction(Original_LobbyClient_CLobbySession_OnClanLogon), test::AnyFunction(&LobbyClient_CLobbySession_OnClanLogon), 3000);
}

S3RE_TEST(LobbyOwnPlayer_ComparisonDetectsWrongImplementation) {
    // The two handlers read different messages: each must be caught as the other.
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, test::AnyFunction(Original_LobbyClient_CLobbySession_OnMessage14), test::AnyFunction(&LobbyClient_CLobbySession_OnClanLogon), 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

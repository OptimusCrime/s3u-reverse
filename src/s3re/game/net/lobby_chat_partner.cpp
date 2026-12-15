// LobbyClient::priv::CLobbySession::GetPrivateChatPartner (0x005cb7e0, was
// Lobby_sub_5cb7e0) (Dirk\lobbyclient.cpp; r19-part6): thiscall (result,
// id) ret 8, EAX = result. Called by the private-chat handler vf05_sub48
// (0x5cc840): the partner (a LobbyClient::CPlayer) of the private chat
// whose id (CPrivateChat +0x178, GetUnk178Address 0x5dc770) is `id`.
//
// - A local CPlayer (0x54 bytes; CPlayer() 0x5d9e20).
// - For i = 0 while i < the private chats' length (+0x138, re-read each
//   round): the element i (the inlined WCValOrderedVector operator[]: an
//   index outside 0..length-1, signed, is clamped and the error hook
//   0x59f200 called; its length-0 branch (resize to 1) can't be reached
//   because i < length), the block read after the check; its id compared.
// - Found (i < length again): the local assigned the chat's partner
//   (CPlayer::operator= 0x5da500 with GetPartner 0x5dc760, +0x120), through
//   a second inlined operator[] (its length-0 branch, an inlined bare
//   resize, can't be reached either).
// - The result copy-constructed from the local (0x5da0a0), the local
//   destroyed (~CPlayer 0x5da200).
// Unwinding (EH map 0x684670): state 1 (after the local's constructor up to
// the result's copy) destroys the local; state 0 destroys the result once
// it was built (the flag at [esp+14]).

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
void NoOp();                                                                // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Construct(void* self, void*);  // game/net/lobby_client_objects.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_GetUnk178Address(void* self,
                                                                   void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Assign(void* self, void*,
                                                    std::uint32_t other);  // game/net/lobby_player_records.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_GetPartner(void* self,
                                                             void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Copy(void* self, void*,
                                                  std::uint32_t other);   // game/net/lobby_player_records.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Destroy(void* self, void*);  // game/net/lobby_player_records.cpp
}  // namespace s3re::game

namespace s3re::game {

using lobby::LobbySession;

using ChatPartnerFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t result, std::uint32_t id);

std::uint32_t __fastcall LobbyClient_CLobbySession_GetPrivateChatPartner(void* self, void* edx, std::uint32_t result,
                                                                         std::uint32_t id);

namespace {

constexpr std::uintptr_t kPlayerConstruct = 0x005d9e20;  // LobbyClient::CPlayer::CPlayer()
constexpr std::uintptr_t kPlayerCopy = 0x005da0a0;       // CPlayer(const CPlayer&)
constexpr std::uintptr_t kPlayerDestroy = 0x005da200;    // ~CPlayer
constexpr std::uintptr_t kPlayerAssign = 0x005da500;     // CPlayer::operator=
constexpr std::uintptr_t kChatPartner = 0x005dc760;      // CPrivateChat::GetPartner (+0x120)
constexpr std::uintptr_t kChatId = 0x005dc770;           // CPrivateChat::GetUnk178Address (+0x178)
constexpr std::uintptr_t kErrorHook = 0x0059f200;        // the Watcom containers' (empty) error hook
constexpr std::uint32_t kPrivateChatBytes = 0x17c;
constexpr std::uint32_t kPlayerBytes = 0x54;

using Fn0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* AsPointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self) { return reinterpret_cast<Fn0>(fn)(self, nullptr); }
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Fn1>(fn)(self, nullptr, a);
}

// The inlined operator[] for an index below the length (the only case the
// function reaches): an index outside 0..length-1 (signed; only for a
// length above 0x80000001) is clamped and reported to the error hook.
std::uint32_t PrivateChatAt(watcom::VectorBase* chats, std::uint32_t i) {
    const std::int32_t last = static_cast<std::int32_t>(chats->length - 1);
    std::int32_t index = static_cast<std::int32_t>(i);
    if (index < 0 || index > last) {
        index = index < 0 ? 0 : last;
        S3RE_CALL_AS(kErrorHook, NoOp, Fn0)(Address(chats), nullptr);
    }
    return chats->data + static_cast<std::uint32_t>(index) * kPrivateChatBytes;
}

}  // namespace

S3RE_HOOK(0x005cb7e0, LobbyClient_CLobbySession_GetPrivateChatPartner, ChatPartnerFn,
          Original_LobbyClient_CLobbySession_GetPrivateChatPartner, LobbyClient_CLobbySession_GetPrivateChatPartner);

// Purpose: the lobby's private-chat handling: who the other side of the
// private chat with a given id is (an empty player when there is none).
std::uint32_t __fastcall LobbyClient_CLobbySession_GetPrivateChatPartner(void* self, void* /*edx*/,
                                                                         std::uint32_t result, std::uint32_t id) {
    auto* const session = static_cast<LobbySession*>(self);
    auto* const chats = reinterpret_cast<watcom::VectorBase*>(session->privateChats);
    std::uint8_t local[kPlayerBytes];
    volatile int stage = -1;
    volatile bool resultBuilt = false;
    S3RE_CALL(kPlayerConstruct, LobbyClient_CPlayer_Construct)(local, nullptr);
    __try {
        stage = 1;
        std::uint32_t i = 0;
        while (i < chats->length) {
            const std::uint32_t chatId = S3RE_CALL(kChatId, LobbyClient_CPrivateChat_GetUnk178Address)(
                AsPointer(PrivateChatAt(chats, i)), nullptr);
            if (*static_cast<const std::uint32_t*>(AsPointer(chatId)) == id) {
                break;
            }
            ++i;
        }
        if (i < chats->length) {
            S3RE_CALL(kPlayerAssign, LobbyClient_CPlayer_Assign)(
                local, nullptr,
                S3RE_CALL(kChatPartner, LobbyClient_CPrivateChat_GetPartner)(AsPointer(PrivateChatAt(chats, i)),
                                                                             nullptr));
        }
        S3RE_CALL(kPlayerCopy, LobbyClient_CPlayer_Copy)(AsPointer(result), nullptr, Address(local));
        resultBuilt = true;
        stage = 0;
        S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy)(local, nullptr);
        stage = -1;
    } __finally {
        if (AbnormalTermination()) {
            if (stage == 1) {
                S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy)(local, nullptr);
            }
            if (resultBuilt) {
                S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy)(AsPointer(result), nullptr);
            }
        }
    }
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyChatPartner: the member on a random session in the scene kit's scene
// (the private chats' block at kElementsAt with up to 4 chats, each id equal
// to the asked one 1 time in 3; the result at kResultAt). The CPlayer
// members are recording stubs (any call may throw a game C++ exception);
// GetPartner / GetUnk178Address run for real. Compared (scene::Same): EAX,
// the exception, the stub calls (ECX and arguments normalized), the heap
// log, the scene.

namespace {

constexpr std::uint32_t kResultAt = 0x3000;
constexpr std::uint32_t kElementsAt = 0x1000;
constexpr std::uint32_t kElements = 4;

struct TestState {
    std::uint32_t calls = 0;
    std::uint32_t throwAt = 0;
};
TestState g_test;

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

// The n-th stub call throws.
void MaybeThrow() {
    if (++g_test.calls != g_test.throwAt) {
        return;
    }
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(&thrown,
        reinterpret_cast<const void*>(throw_info::kCHResultPointer));
}

void InstallStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    stubs.Install<0, kPlayerConstruct>(plain);
    stubs.Install<1, kPlayerCopy>(plain);
    stubs.Install<0, kPlayerDestroy>(plain);
    stubs.Install<1, kPlayerAssign>(plain);
    stubs.Install<0, kErrorHook>(plain);
}

void Compare(test::Context& ctx, ChatPartnerFn ours, int cases) {
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        const std::uint32_t id = rng.Chance(1, 8) ? 0 : rng.Next32();
        for (std::uint32_t e = 0; e < kElements; ++e) {
            if (rng.Chance(1, 3)) {
                std::memcpy(initial.data() + kElementsAt + e * kPrivateChatBytes + 0x178, &id, 4);
            }
        }
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        auto* const chats = reinterpret_cast<watcom::VectorBase*>(session->privateChats);
        chats->length = rng.Below(kElements + 1);
        chats->data = test::scene::SceneAt(kElementsAt);
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(5) : 0;
        auto run = [&](ChatPartnerFn fn) {
            g_test = TestState{0, throwAt};
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            return test::scene::Run(
                initial.data(), options,
                [&] { return fn(test::scene::ScenePtr(0), nullptr, test::scene::SceneAt(kResultAt), id); }, &stubs);
        };
        const test::scene::Result a = run(Original_LobbyClient_CLobbySession_GetPrivateChatPartner);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "private chat partner", i)) {
            return;
        }
    }
}

// Wrong: the last matching chat's partner instead of the first.
std::uint32_t __fastcall WrongPartner(void* self, void* /*edx*/, std::uint32_t result, std::uint32_t id) {
    auto* const chats = reinterpret_cast<watcom::VectorBase*>(static_cast<LobbySession*>(self)->privateChats);
    std::uint8_t local[kPlayerBytes];
    Call(kPlayerConstruct, Address(local));
    std::uint32_t found = chats->length;
    for (std::uint32_t i = 0; i < chats->length; ++i) {
        if (*static_cast<const std::uint32_t*>(AsPointer(Call(kChatId, PrivateChatAt(chats, i)))) == id) {
            found = i;
        }
    }
    if (found < chats->length) {
        Call(kPlayerAssign, Address(local), Call(kChatPartner, PrivateChatAt(chats, found)));
    }
    Call(kPlayerCopy, result, Address(local));
    Call(kPlayerDestroy, Address(local));
    return result;
}

}  // namespace

S3RE_TEST(LobbyChatPartner_MatchOriginal) {
    Compare(ctx, &LobbyClient_CLobbySession_GetPrivateChatPartner, 3000);
}

S3RE_TEST(LobbyChatPartner_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongPartner, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

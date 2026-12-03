// LobbyClient::priv::CLobbySession's private chat members (Dirk\
// lobbyclient.cpp; layout lobby::LobbySession in lobby_client_layout.h).
// thiscall; names are ours.
//
// ClosePrivateChat (0x005ca100) (key) ret 4: a local CPrivateChat
// (constructor 0x5dc4e0); the session's critical section entered (Win32::
// CCriticalSection::Enter 0x60d670 on +0x4c, not a CLock: a throw leaves
// it entered); the chat looked up in the private chats (+0x138; inlined
// WCValSortedVector::find as 0x5dfbe0: the vtable's slot 3 (key, 1,
// &index) on a non-empty vector -> the local assigned the element
// (operator= 0x5dc7a0); else a second local default chat assigned and
// destroyed (0x5dc6f0)); the protocol's 0x608ea0 on the connection (+0x54)
// with the dword at the chat's 0x5dc770 (its id); the section left
// (0x60d680); the local destroyed. EAX: the destructor's. Unwinding: the
// locals' destructors.

#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using lobby::LobbySession;

using Session1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

std::uint32_t __fastcall LobbyClient_CLobbySession_ClosePrivateChat(void* self, void* edx, std::uint32_t key);

namespace {

constexpr std::uintptr_t kChatConstruct = 0x005dc4e0;  // LobbyClient::CPrivateChat::CPrivateChat()
constexpr std::uintptr_t kChatAssign = 0x005dc7a0;     // LobbyClient::CPrivateChat::operator=
constexpr std::uintptr_t kChatDestroy = 0x005dc6f0;    // LobbyClient::CPrivateChat::~CPrivateChat
constexpr std::uintptr_t kChatIdAddress = 0x005dc770;  // CPrivateChat::GetUnk178Address (its id)
constexpr std::uintptr_t kProtocolClose = 0x00608ea0;  // Lobby::CLobbyProtocol::Update_608ea0 (id)
constexpr std::uintptr_t kSectionEnter = 0x0060d670;   // Win32::CCriticalSection::Enter
constexpr std::uintptr_t kSectionLeave = 0x0060d680;   // Win32::CCriticalSection::Leave
constexpr std::uint32_t kChatBytes = 0x17c;
constexpr int kSlotFindWithIndex = 3;  // the vector's base_find_with_index(key, mode, int* index)
constexpr std::uint32_t kFindModeIndex = 1;

using This0Fn = std::uint32_t(__fastcall*)(void* self, void* edx);
using This1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* AsPointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

std::uint32_t Call0(std::uintptr_t fn, void* self) { return reinterpret_cast<This0Fn>(fn)(self, nullptr); }
std::uint32_t Call1(std::uintptr_t fn, void* self, std::uint32_t a) {
    return reinterpret_cast<This1Fn>(fn)(self, nullptr, a);
}

// A Watcom vector's fields (watcom/vector_base.h).
struct ChatVector {
    std::uint32_t vtable;
    std::uint32_t unk04;
    std::uint32_t data;
    std::uint32_t capacity;
    std::int32_t filled;
    std::uint32_t length;
    std::uint32_t grow;
};
static_assert(sizeof(ChatVector) == sizeof(LobbySession::privateChats));

void AssignDefaultChat(void* chat) {
    std::uint8_t local[kChatBytes];
    Call0(kChatConstruct, local);
    __try {
        Call1(kChatAssign, chat, Word(local));
    } __finally {
        Call0(kChatDestroy, local);
    }
}

// The inlined find: the chat with the key, or a default one.
void FindChat(ChatVector* chats, std::uint32_t key, void* chat) {
    std::int32_t index = 0;
    if (chats->length != 0) {
        using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t key, std::uint32_t mode,
                                                  std::int32_t* index);
        const auto* const vtable = static_cast<const std::uintptr_t*>(AsPointer(chats->vtable));
        if (reinterpret_cast<FindFn>(vtable[kSlotFindWithIndex])(chats, nullptr, key, kFindModeIndex, &index) != 0) {
            Call1(kChatAssign, chat, chats->data + static_cast<std::uint32_t>(index) * kChatBytes);
            return;
        }
    }
    AssignDefaultChat(chat);
}

void CloseUnderSection(LobbySession* session, std::uint32_t key, void* chat) {
    Call0(kSectionEnter, AsPointer(session->lock));
    FindChat(reinterpret_cast<ChatVector*>(session->privateChats), key, chat);
    const auto* const id = static_cast<const std::uint32_t*>(AsPointer(Call0(kChatIdAddress, chat)));
    Call1(kProtocolClose, AsPointer(session->connection), *id);
    Call0(kSectionLeave, AsPointer(session->lock));
}

}  // namespace

S3RE_HOOK(0x005ca100, LobbyClient_CLobbySession_ClosePrivateChat, Session1Fn,
          Original_LobbyClient_CLobbySession_ClosePrivateChat, LobbyClient_CLobbySession_ClosePrivateChat);

// Purpose: closes a private chat with another lobby player (tells the
// server through the protocol).
std::uint32_t __fastcall LobbyClient_CLobbySession_ClosePrivateChat(void* self, void* /*edx*/, std::uint32_t key) {
    std::uint8_t chat[kChatBytes];
    Call0(kChatConstruct, chat);
    __try {
        CloseUnderSection(static_cast<LobbySession*>(self), key, chat);
    } __finally {
        if (AbnormalTermination()) {
            Call0(kChatDestroy, chat);
        }
    }
    return Call0(kChatDestroy, chat);
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbySessionChats: ClosePrivateChat on a session in a 0x2000-byte world
// (random bytes; the chats' vector at +0x138 with the fake vtable whose
// slot 3 logs, writes a random index and returns a random result; its
// block at +0x400). The chat constructor / operator= / destructor /
// id-address, the protocol call and the critical section are logged stubs
// (the id address points at a random dword in the world); one call may
// throw. Addresses in the log: relative in the world, "local" (1)
// otherwise. Compared: EAX, whether it threw, the log, the world.

namespace {

constexpr std::uint32_t kWorldBytes = 0x2000;
constexpr std::uint32_t kBlockAt = 0x400;
std::uint8_t* g_world = nullptr;
std::vector<test::StubCall>* g_log = nullptr;
std::uint32_t g_index = 0;
std::uint32_t g_found = 0;
std::uint32_t g_idAt = 0;
std::uint32_t g_throwAt = 0;
std::uint32_t g_callIndex = 0;
std::uint32_t g_result = 0;

std::uint32_t Place(std::uint32_t address) {
    return address - Word(g_world) < kWorldBytes ? address - Word(g_world) : 1;
}

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

void Tick() {
    if (++g_callIndex != g_throwAt) {
        return;
    }
    using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    reinterpret_cast<ThrowFn>(kCxxThrowException)(&thrown, reinterpret_cast<const void*>(throw_info::kCHResultPointer));
}

std::uint32_t Log(std::uintptr_t callee, std::uint32_t self, std::uint32_t a, std::uint32_t result) {
    g_log->push_back({callee, Place(self), {Place(a)}});
    Tick();
    return result;
}

std::uint32_t __fastcall FakeFind(void* self, void*, std::uint32_t key, std::uint32_t mode, std::int32_t* index) {
    g_log->push_back({0xF3, Place(Word(self)), {Place(key), mode, Place(Word(index)), static_cast<std::uint32_t>(*index)}});
    Tick();
    *index = static_cast<std::int32_t>(g_index);
    return g_found;
}

std::uintptr_t g_vtable[4] = {};

bool CallGuarded(Session1Fn fn, void* self, std::uint32_t key, std::uint32_t* eax) {
    __try {
        *eax = fn(self, nullptr, key);
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}

struct Run {
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<test::StubCall> log;
    std::vector<std::uint8_t> world;
};

Run RunOne(Session1Fn fn, const std::vector<std::uint8_t>& start, std::uint32_t key) {
    Run run;
    static std::vector<std::uint8_t> world;
    world = start;
    g_world = world.data();
    g_log = &run.log;
    g_callIndex = 0;
    g_vtable[3] = reinterpret_cast<std::uintptr_t>(&FakeFind);
    auto* const session = reinterpret_cast<LobbySession*>(world.data());
    auto* const chats = reinterpret_cast<ChatVector*>(session->privateChats);
    chats->vtable = Word(g_vtable);
    chats->data = Word(world.data() + kBlockAt);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(world.data()));
        using A = const std::uint32_t*;
#define S3RE_LOGGED(address, count, result)                                                         \
    stubs.Install<count, address>([](CGameData* w, std::uint32_t self, A a) {                       \
        return Log(address, self + Word(w), (count) > 0 ? a[0] : 0, result);                       \
    })
        S3RE_LOGGED(kChatConstruct, 0, 0u);
        S3RE_LOGGED(kChatAssign, 1, 0u);
        S3RE_LOGGED(kChatDestroy, 0, g_result);
        S3RE_LOGGED(kChatIdAddress, 0, Word(g_world) + g_idAt);
        S3RE_LOGGED(kProtocolClose, 1, 0u);
        S3RE_LOGGED(kSectionEnter, 0, 0u);
        S3RE_LOGGED(kSectionLeave, 0, 0u);
#undef S3RE_LOGGED
        run.threw = CallGuarded(fn, session, key, &run.eax);
    }
    run.world = world;
    return run;
}

void Compare(test::Context& ctx, Session1Fn ours, int cases) {
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        auto* const chats = reinterpret_cast<ChatVector*>(reinterpret_cast<LobbySession*>(start.data())->privateChats);
        chats->length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(4);
        g_index = rng.Below(4);
        g_found = rng.Chance(1, 3) ? 0 : rng.Next32() | 1;
        g_idAt = 4 * rng.Below(kWorldBytes / 4);
        g_result = rng.Next32();
        g_throwAt = rng.Chance(1, 3) ? 1 + rng.Below(8) : 0;
        const std::uint32_t key = rng.Next32();
        const Run a = RunOne(Original_LobbyClient_CLobbySession_ClosePrivateChat, start, key);
        const Run b = RunOne(ours, start, key);
        bool same = S3RE_EXPECT_EQ(a.threw, b.threw);
        if (!a.threw) {
            same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        }
        same &= S3RE_EXPECT(a.log == b.log);
        same &= S3RE_EXPECT(a.world == b.world);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: length %u, found %u, throw at %u, %zu / %zu calls", n,
                     chats->length, g_found, g_throwAt, a.log.size(), b.log.size());
            return;
        }
    }
}

// Wrong: the section left before the protocol call.
std::uint32_t __fastcall WrongClose(void* self, void* /*edx*/, std::uint32_t key) {
    auto* const session = static_cast<LobbySession*>(self);
    std::uint8_t chat[kChatBytes];
    Call0(kChatConstruct, chat);
    Call0(kSectionEnter, AsPointer(session->lock));
    FindChat(reinterpret_cast<ChatVector*>(session->privateChats), key, chat);
    const auto* const id = static_cast<const std::uint32_t*>(AsPointer(Call0(kChatIdAddress, chat)));
    Call0(kSectionLeave, AsPointer(session->lock));
    Call1(kProtocolClose, AsPointer(session->connection), *id);
    return Call0(kChatDestroy, chat);
}

}  // namespace

S3RE_TEST(LobbySessionChats_MatchOriginal) { Compare(ctx, &LobbyClient_CLobbySession_ClosePrivateChat, 3000); }

S3RE_TEST(LobbySessionChats_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongClose, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game

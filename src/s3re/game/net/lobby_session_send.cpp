// CLobbySession members that send one lobby message under the session's
// lock (Dirk\lobbyclient.cpp; layout lobby::LobbySession in
// lobby_client_layout.h). All thiscall; names are ours. Each one:
// Win32::CLock (0x60da00) on the critical section +0x4c (a local); unless
// IsConnectionLost (0x5cb7d0, AL), a message built in a 0x14-byte local
// (its constructor's EAX, the message, is what is sent) is handed to the
// connection (+0x54: 0x606ff0 (+0x58, message, 0)) and destroyed (Lobby::
// CLMGeneric::~CLMGeneric 0x602190 on the local); then ~CLock (0x60da20).
// EAX: ~CLock's. Unwinding: a throw while sending destroys the message, any
// throw the lock (as the original's two unwind states do). Ids are read
// with Folded_GetMember4 (0x618250: the object's +4).
//
// UpdateGroup (0x005caa90) (group, a2..a10) ret 0x28: Lobby::CLMUpdateGroup
//   (0x5ea320) (id of group, a2..a10).
// RemoveGroup (0x005caf60) (group, parent) ret 8: Lobby::
//   CLMRemoveGroupFromGroup (0x5e4900) (id of group, id of parent); the
//   parent's id is read first.
// SendGameStatus (0x005cb000) (group, a2..a6) ret 0x18: Lobby::CLMGameStatus
//   (0x5ec280) (id of group, a2..a6).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/protocol_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_class.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {
// game/net/lobby_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMUpdateGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b, const msvc6::String* text1, const msvc6::String* text2, const msvc6::String* text3, std::uint32_t c, std::uint32_t d, const lobby::GroupRecord* group, const void* data, std::uint32_t size);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMRemoveGroupFromGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGameStatus_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, const msvc6::String* text, watcom::VectorBase* players, std::uint32_t b, std::uint32_t c, std::uint32_t d);
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);  // game/framework/folded_getters.cpp
}  // namespace s3re::game

namespace s3re::game {
// game/net/lobby_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMUpdateGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b, const msvc6::String* text1, const msvc6::String* text2, const msvc6::String* text3, std::uint32_t c, std::uint32_t d, const lobby::GroupRecord* group, const void* data, std::uint32_t size);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMRemoveGroupFromGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGameStatus_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, const msvc6::String* text, watcom::VectorBase* players, std::uint32_t b, std::uint32_t c, std::uint32_t d);

using lobby::LobbySession;

using Send2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using Send6Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                           std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6);
using Send10Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                            std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                            std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10);

void __fastcall LobbyClient_CLobbySession_UpdateGroup(lobby::LobbySession* self, void* edx, const s3re::game::lobby::Group* group,
                                                              std::uint32_t a2, const s3re::msvc6::String* a3, const s3re::msvc6::String* a4,
                                                              const s3re::msvc6::String* a5, std::uint32_t a6, std::uint32_t a7,
                                                              const s3re::game::lobby::GroupRecord* a8, const void* a9, std::uint32_t a10);
void __fastcall LobbyClient_CLobbySession_RemoveGroup(lobby::LobbySession* self, void* edx, const s3re::game::lobby::Group* group,
                                                              const s3re::game::lobby::Group* parent);
void __fastcall LobbyClient_CLobbySession_SendGameStatus(lobby::LobbySession* self, void* edx, const s3re::game::lobby::Group* group,
                                                                 const msvc6::String* a2, s3re::watcom::VectorBase* a3,
                                                                 std::uint32_t a4, std::uint32_t a5,
                                                                 std::uint32_t a6);

namespace {

constexpr std::uintptr_t kLockConstruct = 0x0060da00;     // Win32::CLock::CLock(section)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;       // Win32::CLock::~CLock
constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;  // CLobbySession::IsConnectionLost (AL)
constexpr std::uintptr_t kGetId = 0x00618250;             // Folded_GetMember4 (the object's +4)
constexpr std::uintptr_t kConnectionSend = 0x00606ff0;    // the connection's send (arg, message, 0)
constexpr std::uintptr_t kMessageDestroy = 0x00602190;    // Lobby::CLMGeneric::~CLMGeneric
S3RE_CODE_CONSTANT std::uintptr_t kUpdateGroupConstruct = S3RE_CODE(0x005ea320, Lobby_CLMUpdateGroup_Construct);  // Lobby::CLMUpdateGroup (10 arguments)
S3RE_CODE_CONSTANT std::uintptr_t kRemoveGroupConstruct = S3RE_CODE(0x005e4900, Lobby_CLMRemoveGroupFromGroup_Construct);  // Lobby::CLMRemoveGroupFromGroup (2)
S3RE_CODE_CONSTANT std::uintptr_t kGameStatusConstruct = S3RE_CODE(0x005ec280, Lobby_CLMGameStatus_Construct);   // Lobby::CLMGameStatus (6)

// The message handed to the connection; destroyed when that throws.
void SendBuilt(LobbySession* session, framework::CLMGeneric* message, framework::CLMGeneric* built) {
    __try {
        session->connection
            ->SendMessage(session->server, built, 0);
    } __finally {
        if (AbnormalTermination()) {
            message->Destroy();
        }
    }
    message->Destroy();
}

// `build` constructs the message (the groups' ids are read there, after the
// connection test, as in the original).
template <typename Build>
void SendIfConnected(LobbySession* session, framework::CLock* lock, Build build) {
    __try {
        if (static_cast<std::uint8_t>(
                session->IsConnectionLost()) == 0) {
            msvc6::ObjectBytes<framework::CLMGeneric> message;
            SendBuilt(session, message.get(), build(message.get()));
        }
    } __finally {
        if (AbnormalTermination()) {
            lock->Unlock();
        }
    }
}

template <typename Build>
void SendLocked(LobbySession* session, Build build) {
    framework::CLock lock{};  // Win32::CLock (one dword)
    lock.Lock(session->lock);
    SendIfConnected(session, &lock, build);
    lock.Unlock();
}

}  // namespace

S3RE_HOOK(0x005caa90, LobbyClient_CLobbySession_UpdateGroup,decltype(&LobbyClient_CLobbySession_UpdateGroup), Original_LobbyClient_CLobbySession_UpdateGroup,
          LobbyClient_CLobbySession_UpdateGroup);

// Purpose: sends the lobby server a group's changed settings.
void __fastcall LobbyClient_CLobbySession_UpdateGroup(lobby::LobbySession* self, void* /*edx*/, const s3re::game::lobby::Group* group,
                                                              std::uint32_t a2, const s3re::msvc6::String* a3, const s3re::msvc6::String* a4,
                                                              const s3re::msvc6::String* a5, std::uint32_t a6, std::uint32_t a7,
                                                              const s3re::game::lobby::GroupRecord* a8, const void* a9, std::uint32_t a10) {
    SendLocked(self, [&](framework::CLMGeneric* message) {
        return S3RE_CALL(0x005ea320, Lobby_CLMUpdateGroup_Construct)(message, nullptr, group->GetId(), a2, a3, a4, a5,
                                                                     a6, a7, a8, a9, a10);
    });
}

S3RE_HOOK(0x005caf60, LobbyClient_CLobbySession_RemoveGroup,decltype(&LobbyClient_CLobbySession_RemoveGroup), Original_LobbyClient_CLobbySession_RemoveGroup,
          LobbyClient_CLobbySession_RemoveGroup);

// Purpose: asks the lobby server to remove a group from its parent group.
void __fastcall LobbyClient_CLobbySession_RemoveGroup(lobby::LobbySession* self, void* /*edx*/, const s3re::game::lobby::Group* group,
                                                              const s3re::game::lobby::Group* parent) {
    SendLocked(self, [&](framework::CLMGeneric* message) {
        const std::uint32_t parentId = parent->GetId();
        return S3RE_CALL(0x005e4900, Lobby_CLMRemoveGroupFromGroup_Construct)(message, nullptr, group->GetId(),
                                                                              parentId);
    });
}

S3RE_HOOK(0x005cb000, LobbyClient_CLobbySession_SendGameStatus,decltype(&LobbyClient_CLobbySession_SendGameStatus),
          Original_LobbyClient_CLobbySession_SendGameStatus, LobbyClient_CLobbySession_SendGameStatus);

// Purpose: sends the lobby server the status of a game group.
void __fastcall LobbyClient_CLobbySession_SendGameStatus(lobby::LobbySession* self, void* /*edx*/, const s3re::game::lobby::Group* group,
                                                                 const msvc6::String* a2, s3re::watcom::VectorBase* a3,
                                                                 std::uint32_t a4, std::uint32_t a5,
                                                                 std::uint32_t a6) {
    SendLocked(self, [&](framework::CLMGeneric* message) {
        return S3RE_CALL(0x005ec280, Lobby_CLMGameStatus_Construct)(message, nullptr, group->GetId(), a2, a3, a4, a5,
                                                                    a6);
    });
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbySessionSend: each function on a session at world + 0x40 (random
// bytes) with recording stubs for every callee (the message constructors
// return their ECX or a random value; the send's message argument and
// ECX of the lock / message calls are stack locals, compared as "is the
// local" / left out); the ids' objects are world pointers. One call per case
// may throw (the test catches it). Compared: EAX, whether it threw, the
// calls in order, the world.

namespace {

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

constexpr std::uint32_t kWorldBytes = 0x200;
constexpr std::uint32_t kObjectAt = 0x40;

enum : int { kUpdateGroup, kRemoveGroup, kGameStatus, kOps };

struct Case {
    std::uint32_t results[3];
    std::uint32_t throwAt;
};

Case g_case;
std::uint32_t g_callIndex = 0;
std::uint32_t g_messageLocal = 0;  // ECX of the last message constructor

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

void Tick() {
    if (++g_callIndex == g_case.throwAt) {
        static std::uintptr_t vtable[1] = {};
        static std::uintptr_t object[2] = {};
        vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
        object[0] = reinterpret_cast<std::uintptr_t>(vtable);
        void* thrown = object;
        msvc6::ThrowObject(&thrown, throw_info::kCHResultPointer);
    }
}

struct Run {
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<test::StubCall> calls;
    std::vector<std::uint8_t> world;
};

bool RunGuarded(void* fn, int op, void* self, const std::uint32_t* a, std::uint32_t* eax) {
    __try {
        switch (op) {
        case kUpdateGroup:
            *eax = reinterpret_cast<Send10Fn>(fn)(self, nullptr, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8],
                                                  a[9]);
            break;
        case kRemoveGroup:
            *eax = reinterpret_cast<Send2Fn>(fn)(self, nullptr, a[0], a[1]);
            break;
        default:
            *eax = reinterpret_cast<Send6Fn>(fn)(self, nullptr, a[0], a[1], a[2], a[3], a[4], a[5]);
            break;
        }
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}

std::vector<std::uint8_t> g_scratch;  // the world of the current run

Run RunOne(void* fn, int op, const std::vector<std::uint8_t>& start, const std::uint32_t* args) {
    Run run;
    g_scratch = start;
    std::uint8_t* const base = g_scratch.data();
    g_callIndex = 0;
    std::uint32_t a[10];
    std::memcpy(a, args, sizeof(a));
    a[0] = Word(base + 0x100 + (args[0] & 0x3c));  // the objects whose ids are read
    if (op == kRemoveGroup) {
        a[1] = Word(base + 0x140 + (args[1] & 0x3c));
    }
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(base));
        using A = const std::uint32_t*;
        const auto plain = [](CGameData*, std::uint32_t, A) {
            Tick();
            return g_case.results[0] ^ g_callIndex;
        };
        const auto construct = [](CGameData* world, std::uint32_t self, A) {
            Tick();
            g_messageLocal = self;
            return g_case.results[1] % 3 == 0 ? g_case.results[2] : self + Word(world);
        };
        stubs.Install<1, kLockConstruct>(plain);
        stubs.Install<0, kLockDestroy>(plain);
        stubs.Install<0, kIsConnectionLost>([](CGameData*, std::uint32_t, A) {
            Tick();
            return g_case.results[1] % 4 == 0 ? (g_case.results[2] | 1) : (g_case.results[2] & 0xFFFFFF00u);
        });
        stubs.Install<0, kGetId>([](CGameData*, std::uint32_t self, A) {
            Tick();
            std::uint32_t id = 0;
            std::memcpy(&id, g_scratch.data() + self + 4, sizeof(id));  // the object's +4 (self: relative)
            return id;
        });
        stubs.Install<3, kConnectionSend>(plain);
        stubs.Install<0, kMessageDestroy>(plain);
        stubs.Install<10, kUpdateGroupConstruct>(construct);
        stubs.Install<2, kRemoveGroupConstruct>(construct);
        stubs.Install<6, kGameStatusConstruct>(construct);
        run.threw = RunGuarded(fn, op, base + kObjectAt, a, &run.eax);
        run.calls = stubs.Take();
    }
    for (auto& call : run.calls) {
        if (call.callee == kLockConstruct || call.callee == kLockDestroy || call.callee == kMessageDestroy ||
            call.callee == kUpdateGroupConstruct || call.callee == kRemoveGroupConstruct ||
            call.callee == kGameStatusConstruct) {
            call.self = call.callee == kMessageDestroy && call.self != g_messageLocal ? 1 : 0;  // stack locals
        }
        if (call.callee == kConnectionSend) {
            const std::uint32_t local = g_messageLocal + Word(base);
            call.args[1] = call.args[1] == local ? 0x10ca1 : call.args[1];
        }
        for (auto& arg : call.args) {
            arg = arg - Word(base) < kWorldBytes ? arg - Word(base) : arg;
        }
    }
    run.world = g_scratch;
    return run;
}

struct Op {
    const char* name;
    void* original;
    void* ours;
};

void Compare(test::Context& ctx, const Op* ops, int cases, int onlyOp = -1) {
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        const int drawn = static_cast<int>(rng.Below(kOps));
        const int op = onlyOp >= 0 ? onlyOp : drawn;
        for (auto& r : g_case.results) {
            r = rng.Next32();
        }
        g_case.throwAt = rng.Chance(1, 2) ? 1 + rng.Below(8) : 0;
        std::uint32_t args[10];
        for (auto& arg : args) {
            arg = rng.Next32();
        }
        const Run a = RunOne(ops[op].original, op, start, args);
        const Run b = RunOne(ops[op].ours, op, start, args);
        bool same = S3RE_EXPECT_EQ(a.threw, b.threw);
        if (!a.threw) {
            same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        }
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT(a.world == b.world);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  %s case %d (throw at %u, %zu / %zu calls)", ops[op].name, n,
                     static_cast<unsigned>(g_case.throwAt), a.calls.size(), b.calls.size());
            return;
        }
    }
}

#define S3RE_OP(fn) {#fn, reinterpret_cast<void*>(Original_##fn), reinterpret_cast<void*>(&fn)}

// Wrong: the ids read in the other order.
std::uint32_t __fastcall WrongRemoveGroup(lobby::LobbySession* self, void* /*edx*/, const lobby::Group* group,
                                          const lobby::Group* parent) {
    SendLocked(self, [&](framework::CLMGeneric* message) {
        const std::uint32_t groupId = group->GetId();
        return S3RE_CALL(0x005e4900, Lobby_CLMRemoveGroupFromGroup_Construct)(message, nullptr, groupId,
                                                                              parent->GetId());
    });
    return 0;
}

}  // namespace

S3RE_TEST(LobbySessionSend_MatchOriginal) {
    const Op ops[kOps] = {S3RE_OP(LobbyClient_CLobbySession_UpdateGroup), S3RE_OP(LobbyClient_CLobbySession_RemoveGroup),
                          S3RE_OP(LobbyClient_CLobbySession_SendGameStatus)};
    Compare(ctx, ops, 3000);
}

S3RE_TEST(LobbySessionSend_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Op ops[kOps] = {};
    ops[kRemoveGroup] = {"WrongRemoveGroup", reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_RemoveGroup),
                         reinterpret_cast<void*>(&WrongRemoveGroup)};
    Compare(probe, ops, 400, kRemoveGroup);
    S3RE_EXPECT(probe.failures() > 0);
}

#undef S3RE_OP
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

// LobbyClient::CPrivateChat's constructors, destructor and assignment
// (Dirk\lobbyclient.cpp; layout lobby::PrivateChat in
// lobby_client_layout.h): a CGroup at +4, the partner CPlayer at +0x120,
// bytes +0x174 / +0x175 and the dword +0x178. All thiscall; the members'
// own functions are S3.EXE's (called through their addresses).
//
// CPrivateChat() (0x005dc4e0): CGroup() (0x5da750) on +4, CPlayer()
//   (0x5d9e20) on +0x120, +0x174 = +0x175 = 0, +0x178 = 0, vtable 0x65d27c.
//   EAX = this.
// CPrivateChat(group, partner, value178, flag175) (0x005dc570) ret 0x10:
//   CGroup(const CGroup&) (0x5daa50) on +4, CPlayer(const CPlayer&)
//   (0x5da0a0) on +0x120, +0x178 = value178, +0x174 = 0, +0x175 = the low
//   byte of flag175, vtable. EAX = this.
// CPrivateChat(id) (0x005dc5f0) ret 4: CGroup() on +4, CPlayer(id)
//   (0x5d9ec0) on +0x120, the three fields 0, vtable. EAX = this.
// CPrivateChat(const CPrivateChat&) (0x005dc660) ret 4: the members' copy
//   constructors, the three fields copied, vtable. EAX = this.
// ~CPrivateChat (0x005dc6f0): vtable, ~CPlayer (0x5da200) on +0x120, ~CGroup
//   (0x5dac50) on +4. EAX: ~CGroup's.
// operator= (0x005dc7a0) (other) ret 4: unless other is this: CGroup::
//   operator= (0x5db590), CPlayer::operator= (0x5da500), the three fields
//   copied. EAX = this.
// Unwinding: when the partner's constructor (or ~CPlayer) throws, the
// original's unwind action destroys the group (~CGroup on +4); ours does
// the same in a __finally.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall LobbyClient_CGroup_Destroy(void* self, void*);     // game/net/lobby_group.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Construct(void* self, void*);   // game/net/lobby_group.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Construct(void* self, void*);  // game/net/lobby_client_objects.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Copy(void* self, void*,
                                                 std::uint32_t other);  // game/net/lobby_group.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Copy(void* self, void*,
                                                  std::uint32_t other);  // game/net/lobby_player_records.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_ConstructWithId(
    void* self, void*, std::uint32_t id);                                 // game/net/lobby_client_objects.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Destroy(void* self, void*);  // game/net/lobby_player_records.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Assign(void* self, void*,
                                                   std::uint32_t other);  // game/net/lobby_group.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Assign(void* self, void*,
                                                    std::uint32_t other);  // game/net/lobby_player_records.cpp
}  // namespace s3re::game

namespace s3re::game {

using lobby::PrivateChat;

using PrivateChat0Fn = std::uint32_t(__fastcall*)(void* self, void* edx);
using PrivateChat1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using PrivateChat4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                  std::uint32_t c, std::uint32_t d);

std::uint32_t __fastcall LobbyClient_CPrivateChat_Construct(void* self, void* edx);
std::uint32_t __fastcall LobbyClient_CPrivateChat_ConstructFrom(void* self, void* edx, std::uint32_t group,
                                                               std::uint32_t partner, std::uint32_t value178,
                                                               std::uint32_t flag175);
std::uint32_t __fastcall LobbyClient_CPrivateChat_ConstructWithId(void* self, void* edx, std::uint32_t id);
std::uint32_t __fastcall LobbyClient_CPrivateChat_Copy(void* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall LobbyClient_CPrivateChat_Destroy(void* self, void* edx);
std::uint32_t __fastcall LobbyClient_CPrivateChat_Assign(void* self, void* edx, std::uint32_t other);

namespace {

constexpr std::uintptr_t kGroupConstruct = 0x005da750;  // CGroup::CGroup()
constexpr std::uintptr_t kGroupCopy = 0x005daa50;       // CGroup::CGroup(const CGroup&)
constexpr std::uintptr_t kGroupDestroy = 0x005dac50;    // CGroup::~CGroup
constexpr std::uintptr_t kGroupAssign = 0x005db590;     // CGroup::operator=
constexpr std::uintptr_t kPlayerConstruct = 0x005d9e20;   // CPlayer::CPlayer()
constexpr std::uintptr_t kPlayerWithId = 0x005d9ec0;      // CPlayer::CPlayer(id)
constexpr std::uintptr_t kPlayerCopy = 0x005da0a0;        // CPlayer::CPlayer(const CPlayer&)
constexpr std::uintptr_t kPlayerDestroy = 0x005da200;     // CPlayer::~CPlayer
constexpr std::uintptr_t kPlayerAssign = 0x005da500;      // CPlayer::operator=

PrivateChat* AsChat(void* self) { return static_cast<PrivateChat*>(self); }
PrivateChat* AsChat(std::uint32_t value) { return reinterpret_cast<PrivateChat*>(static_cast<std::uintptr_t>(value)); }
std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

std::uint32_t Call1(std::uintptr_t fn, void* self, std::uint32_t a) {
    return reinterpret_cast<PrivateChat1Fn>(fn)(self, nullptr, a);
}

// Builds the partner (`build` runs the partner's constructor); a throw
// destroys the group first, as the original's unwind action does.
template <typename Build>
void BuildPartner(PrivateChat* chat, Build build) {
    __try {
        build();
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy)(&chat->group, nullptr);
        }
    }
}

std::uint32_t Finish(PrivateChat* chat, std::uint8_t flag174, std::uint8_t flag175, std::uint32_t value178) {
    chat->flag174 = flag174;
    chat->flag175 = flag175;
    chat->unk178 = value178;
    chat->vtable = vtables::kCPrivateChat;
    return Word(chat);
}

}  // namespace

S3RE_HOOK(0x005dc4e0, LobbyClient_CPrivateChat_Construct, PrivateChat0Fn, Original_LobbyClient_CPrivateChat_Construct,
          LobbyClient_CPrivateChat_Construct);

// Purpose: constructor of an empty private chat.
std::uint32_t __fastcall LobbyClient_CPrivateChat_Construct(void* self, void* /*edx*/) {
    PrivateChat* const chat = AsChat(self);
    S3RE_CALL(kGroupConstruct, LobbyClient_CGroup_Construct)(&chat->group, nullptr);
    BuildPartner(chat,
                 [chat] { S3RE_CALL(kPlayerConstruct, LobbyClient_CPlayer_Construct)(&chat->partner, nullptr); });
    return Finish(chat, 0, 0, 0);
}

S3RE_HOOK(0x005dc570, LobbyClient_CPrivateChat_ConstructFrom, PrivateChat4Fn,
          Original_LobbyClient_CPrivateChat_ConstructFrom, LobbyClient_CPrivateChat_ConstructFrom);

// Purpose: constructor of a private chat from its group, the partner and
// two values.
std::uint32_t __fastcall LobbyClient_CPrivateChat_ConstructFrom(void* self, void* /*edx*/, std::uint32_t group,
                                                               std::uint32_t partner, std::uint32_t value178,
                                                               std::uint32_t flag175) {
    PrivateChat* const chat = AsChat(self);
    S3RE_CALL(kGroupCopy, LobbyClient_CGroup_Copy)(&chat->group, nullptr, group);
    BuildPartner(chat, [chat, partner] {
        S3RE_CALL(kPlayerCopy, LobbyClient_CPlayer_Copy)(&chat->partner, nullptr, partner);
    });
    return Finish(chat, 0, static_cast<std::uint8_t>(flag175), value178);
}

S3RE_HOOK(0x005dc5f0, LobbyClient_CPrivateChat_ConstructWithId, PrivateChat1Fn,
          Original_LobbyClient_CPrivateChat_ConstructWithId, LobbyClient_CPrivateChat_ConstructWithId);

// Purpose: constructor of a private chat with the partner's id only.
std::uint32_t __fastcall LobbyClient_CPrivateChat_ConstructWithId(void* self, void* /*edx*/, std::uint32_t id) {
    PrivateChat* const chat = AsChat(self);
    S3RE_CALL(kGroupConstruct, LobbyClient_CGroup_Construct)(&chat->group, nullptr);
    BuildPartner(chat, [chat, id] {
        S3RE_CALL(kPlayerWithId, LobbyClient_CPlayer_ConstructWithId)(&chat->partner, nullptr, id);
    });
    return Finish(chat, 0, 0, 0);
}

S3RE_HOOK(0x005dc660, LobbyClient_CPrivateChat_Copy, PrivateChat1Fn, Original_LobbyClient_CPrivateChat_Copy,
          LobbyClient_CPrivateChat_Copy);

// Purpose: copy constructor.
std::uint32_t __fastcall LobbyClient_CPrivateChat_Copy(void* self, void* /*edx*/, std::uint32_t other) {
    PrivateChat* const chat = AsChat(self);
    const PrivateChat* const source = AsChat(other);
    S3RE_CALL(kGroupCopy, LobbyClient_CGroup_Copy)(&chat->group, nullptr, Word(&source->group));
    BuildPartner(chat, [chat, source] {
        S3RE_CALL(kPlayerCopy, LobbyClient_CPlayer_Copy)(&chat->partner, nullptr, Word(&source->partner));
    });
    return Finish(chat, source->flag174, source->flag175, source->unk178);
}

S3RE_HOOK(0x005dc6f0, LobbyClient_CPrivateChat_Destroy, PrivateChat0Fn, Original_LobbyClient_CPrivateChat_Destroy,
          LobbyClient_CPrivateChat_Destroy);

// Purpose: destructor.
std::uint32_t __fastcall LobbyClient_CPrivateChat_Destroy(void* self, void* /*edx*/) {
    PrivateChat* const chat = AsChat(self);
    chat->vtable = vtables::kCPrivateChat;
    BuildPartner(chat,
                 [chat] { S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy)(&chat->partner, nullptr); });
    return S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy)(&chat->group, nullptr);
}

S3RE_HOOK(0x005dc7a0, LobbyClient_CPrivateChat_Assign, PrivateChat1Fn, Original_LobbyClient_CPrivateChat_Assign,
          LobbyClient_CPrivateChat_Assign);

// Purpose: assignment operator.
std::uint32_t __fastcall LobbyClient_CPrivateChat_Assign(void* self, void* /*edx*/, std::uint32_t other) {
    PrivateChat* const chat = AsChat(self);
    const PrivateChat* const source = AsChat(other);
    if (chat != source) {
        S3RE_CALL(kGroupAssign, LobbyClient_CGroup_Assign)(&chat->group, nullptr, Word(&source->group));
        S3RE_CALL(kPlayerAssign, LobbyClient_CPlayer_Assign)(&chat->partner, nullptr, Word(&source->partner));
        chat->flag174 = source->flag174;
        chat->flag175 = source->flag175;
        chat->unk178 = source->unk178;
    }
    return Word(self);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyPrivateChat: each function on a private chat (world + 0x10) with
// random bytes and a second one (world + 0x200; for the assignment
// sometimes the object itself); the group and player members' functions
// are recording stubs returning random values. Compared: EAX (`this`
// relative to the world), the calls (ECX relative to the world, pointer arguments
// relative too), the world bytes. The unwinding paths are not exercised
// (the member stubs don't throw).

namespace {

constexpr std::uint32_t kWorldBytes = 0x400;
constexpr std::uint32_t kChat = 0x10;
constexpr std::uint32_t kOther = 0x200;

std::uint32_t g_result;

enum class Op { Construct, ConstructFrom, ConstructWithId, Copy, Destroy, Assign };

struct Functions {
    PrivateChat0Fn construct;
    PrivateChat4Fn constructFrom;
    PrivateChat1Fn constructWithId;
    PrivateChat1Fn copy;
    PrivateChat0Fn destroy;
    PrivateChat1Fn assign;
};

struct Run {
    std::uint32_t eax = 0;
    std::vector<test::StubCall> calls;
    std::vector<std::uint8_t> world;
};

Run RunOne(const Functions& f, Op op, const std::vector<std::uint8_t>& start, const std::uint32_t* args,
           bool self) {
    Run run;
    run.world = start;
    std::uint8_t* const base = run.world.data();
    const std::uint32_t other = Word(base + (self ? kChat : kOther));
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(base));
        const auto effect = [](CGameData*, std::uint32_t, const std::uint32_t*) { return g_result; };
        stubs.Install<0, kGroupConstruct>(effect);
        stubs.Install<1, kGroupCopy>(effect);
        stubs.Install<0, kGroupDestroy>(effect);
        stubs.Install<1, kGroupAssign>(effect);
        stubs.Install<0, kPlayerConstruct>(effect);
        stubs.Install<1, kPlayerWithId>(effect);
        stubs.Install<1, kPlayerCopy>(effect);
        stubs.Install<0, kPlayerDestroy>(effect);
        stubs.Install<1, kPlayerAssign>(effect);
        void* const chat = base + kChat;
        switch (op) {
            case Op::Construct:
                run.eax = f.construct(chat, nullptr);
                break;
            case Op::ConstructFrom:
                run.eax = f.constructFrom(chat, nullptr, Word(base + kOther), Word(base + kOther + 0x100), args[0],
                                          args[1]);
                break;
            case Op::ConstructWithId:
                run.eax = f.constructWithId(chat, nullptr, args[0]);
                break;
            case Op::Copy:
                run.eax = f.copy(chat, nullptr, other);
                break;
            case Op::Destroy:
                run.eax = f.destroy(chat, nullptr);
                break;
            case Op::Assign:
                run.eax = f.assign(chat, nullptr, other);
                break;
        }
        run.calls = stubs.Take();
    }
    if (op != Op::Destroy) {
        run.eax -= Word(base);  // `this`; ~CPrivateChat returns ~CGroup's EAX
    }
    for (auto& call : run.calls) {
        if (call.callee == kGroupCopy || call.callee == kGroupAssign || call.callee == kPlayerCopy ||
            call.callee == kPlayerAssign) {  // pointer arguments
            call.args[0] -= Word(base);
        }
    }
    return run;
}

void Compare(test::Context& ctx, const Functions& ours, int cases) {
    const Functions originals{Original_LobbyClient_CPrivateChat_Construct,
                              Original_LobbyClient_CPrivateChat_ConstructFrom,
                              Original_LobbyClient_CPrivateChat_ConstructWithId,
                              Original_LobbyClient_CPrivateChat_Copy,
                              Original_LobbyClient_CPrivateChat_Destroy,
                              Original_LobbyClient_CPrivateChat_Assign};
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        const auto op = static_cast<Op>(rng.Below(6));
        const std::uint32_t args[2] = {rng.Next32(), rng.Next32()};
        const bool self = rng.Chance(1, 4);
        g_result = rng.Next32();
        const Run a = RunOne(originals, op, start, args, self);
        const Run b = RunOne(ours, op, start, args, self);
        bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT(a.world == b.world);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d", n, static_cast<int>(op));
            return;
        }
    }
}

// Wrong: the copy constructor leaves +0x175 out.
std::uint32_t __fastcall WrongCopy(void* self, void* /*edx*/, std::uint32_t other) {
    PrivateChat* const chat = AsChat(self);
    const PrivateChat* const source = AsChat(other);
    Call1(kGroupCopy, &chat->group, Word(&source->group));
    Call1(kPlayerCopy, &chat->partner, Word(&source->partner));
    return Finish(chat, source->flag174, 0, source->unk178);
}

}  // namespace

S3RE_TEST(LobbyPrivateChat_MatchOriginal) {
    Compare(ctx,
            {&LobbyClient_CPrivateChat_Construct, &LobbyClient_CPrivateChat_ConstructFrom,
             &LobbyClient_CPrivateChat_ConstructWithId, &LobbyClient_CPrivateChat_Copy,
             &LobbyClient_CPrivateChat_Destroy, &LobbyClient_CPrivateChat_Assign},
            3000);
}

S3RE_TEST(LobbyPrivateChat_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe,
            {&LobbyClient_CPrivateChat_Construct, &LobbyClient_CPrivateChat_ConstructFrom,
             &LobbyClient_CPrivateChat_ConstructWithId, &WrongCopy, &LobbyClient_CPrivateChat_Destroy,
             &LobbyClient_CPrivateChat_Assign},
            1000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

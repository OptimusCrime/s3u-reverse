// Small members of LobbyClient::priv::CLobbySession (Dirk\lobbyclient.cpp
// and the code before it; layout lobby::LobbySession in
// lobby_client_layout.h). All thiscall; names are ours.
//
// ReportConnectionError (0x005c4fe0, was Unknown_sub_5c4fe0) (error) ret 4:
//   byte +0x7c = 1 (IsConnectionLost); a status message (6, 5, the error's
//   code: GetMemberDword18 0x613900 on `error`, a Win32 exception) built on
//   the stack (CStatusMessage(a, b, c) 0x5dc820) and appended to the status
//   list at +0x18c (WCValSList<CStatusMessage>::append inlined: its
//   base_new_link 0x5e0c80, then WCIsvList::insert 0x60b430 and last (+8) =
//   the link; without a link the library's error hook 0x59f200). EAX:
//   insert's, or 0 without a link (the
//   hook is a bare `ret` and leaves the null link in EAX).
// GetOwnPlayer (0x005c6110) (result) ret 4: the own player (+0x5c) copied
//   into result (CPlayer(const CPlayer&) 0x5da0a0), or an empty CPlayer
//   (0x5d9e20) when there is none. EAX = result.
// TakeStatusMessage (0x005cbc70) (message) ret 4: when the status list
//   (+0x18c) has entries (count +0x198): its first link taken off
//   (WCIsvSListBase::get(0) 0x60b500), its value copied to `message` and
//   the link destroyed (the list's virtual slot 1); a null link gives an
//   empty message (CStatusMessage() 0x5dc810 on a temporary). AL = 1, the
//   upper EAX bytes those of `message`. With no entries: an empty message,
//   EAX = 0.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall GetMemberDword18(void* self, void*);  // game/framework/win32_exception_copies.cpp
s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_Construct(
    s3re::game::lobby::StatusMessage* self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c);  // game/net/lobby_client_records.cpp
void NoOp();                                                                // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall WCIsvList_Insert(void* self, void*,
                                          std::uint32_t node);  // game/framework/framework_small.cpp
std::uint32_t __fastcall Lobby_ZeroThreeDwords_5dc810(void* self, void*);   // game/framework/framework_helpers.cpp
}  // namespace s3re::game
namespace s3re::watcom {
struct IsvSList;
struct SLink;
std::uint32_t __fastcall StatusList_NewLink(void* self, void*,
                                            std::uint32_t value);                 // watcom/lobby_containers.cpp
SLink* __fastcall WCIsvSListBase_Get(IsvSList* self, void*, std::int32_t index);  // watcom/isv_slist.cpp
}  // namespace s3re::watcom

namespace s3re::game {

using lobby::LobbySession;
using lobby::StatusMessage;

using Session1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

std::uint32_t __fastcall LobbyClient_CLobbySession_ReportConnectionError(lobby::LobbySession* self, void* edx, std::uint32_t error);
s3re::game::lobby::Player* __fastcall LobbyClient_CLobbySession_GetOwnPlayer(lobby::LobbySession* self, void* edx, s3re::game::lobby::Player* result);
std::uint32_t __fastcall LobbyClient_CLobbySession_TakeStatusMessage(lobby::LobbySession* self, void* edx, s3re::game::lobby::StatusMessage* message);

namespace {

constexpr std::uintptr_t kGetErrorCode = 0x00613900;       // GetMemberDword18 (the exception's +0x18)
constexpr std::uintptr_t kStatusMessageConstruct = 0x005dc820;  // CStatusMessage(a, b, c)
constexpr std::uintptr_t kStatusMessageEmpty = 0x005dc810;      // CStatusMessage() (three zeros)
constexpr std::uintptr_t kStatusListNewLink = 0x005e0c80;  // WCValSList<CStatusMessage>::base_new_link
constexpr std::uintptr_t kIsvListInsert = 0x0060b430;      // WCIsvList::insert(link)
constexpr std::uintptr_t kListErrorHook = 0x0059f200;      // the Watcom library's error hook (empty)
constexpr std::uintptr_t kIsvListGet = 0x0060b500;         // WCIsvSListBase::get(index)
constexpr std::uintptr_t kPlayerConstruct = 0x005d9e20;    // CPlayer::CPlayer()
constexpr std::uintptr_t kPlayerCopy = 0x005da0a0;         // CPlayer::CPlayer(const CPlayer&)

constexpr std::uint32_t kStatusConnectionError = 6;  // the status message's first value ...
constexpr std::uint32_t kStatusDetailError = 5;      // ... and second, for a lost connection
constexpr std::uint32_t kStatusListLast = 0x08;      // the list's last link
constexpr std::uint32_t kStatusListCount = 0x0c;     // its entry count
constexpr std::uint32_t kSlotDestroyLink = 1;        // the list's virtual slot that destroys a link

using This0Fn = std::uint32_t(__fastcall*)(void* self, void* edx);

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* Pointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

std::uint32_t& ListWord(LobbySession* session, std::uint32_t offset) {
    return *reinterpret_cast<std::uint32_t*>(reinterpret_cast<std::uint8_t*>(&session->statusList) + offset);
}

}  // namespace

S3RE_HOOK(0x005c4fe0, LobbyClient_CLobbySession_ReportConnectionError, decltype(&LobbyClient_CLobbySession_ReportConnectionError),
          Original_LobbyClient_CLobbySession_ReportConnectionError, LobbyClient_CLobbySession_ReportConnectionError);

// Purpose: marks the session's connection as lost and queues a status
// message with the error's code for the lobby screens.
std::uint32_t __fastcall LobbyClient_CLobbySession_ReportConnectionError(lobby::LobbySession* self, void* /*edx*/,
                                                                        std::uint32_t error) {
    LobbySession* const session = reinterpret_cast<LobbySession*>(self);
    session->connectionLost = 1;
    const std::uint32_t code = S3RE_CALL(kGetErrorCode, GetMemberDword18)(Pointer(error), nullptr);
    StatusMessage message;
    S3RE_CALL(kStatusMessageConstruct, LobbyClient_CStatusMessage_Construct)(
        &message, nullptr, kStatusConnectionError, kStatusDetailError, code);
    void* const list = &session->statusList;
    const std::uint32_t link =
        S3RE_CALL(kStatusListNewLink, watcom::StatusList_NewLink)(list, nullptr, Word(&message));
    if (link == 0) {
        S3RE_CALL_AS(kListErrorHook, NoOp, This0Fn)(list, nullptr);
        return 0;  // the null link (the hook is a bare `ret`)
    }
    const std::uint32_t result = S3RE_CALL(kIsvListInsert, WCIsvList_Insert)(list, nullptr, link);
    ListWord(session, kStatusListLast) = link;
    return result;
}

S3RE_HOOK(0x005c6110, LobbyClient_CLobbySession_GetOwnPlayer, decltype(&LobbyClient_CLobbySession_GetOwnPlayer),
          Original_LobbyClient_CLobbySession_GetOwnPlayer, LobbyClient_CLobbySession_GetOwnPlayer);

// Purpose: a copy of the own player's record (an empty one before the
// login has made it).
s3re::game::lobby::Player* __fastcall LobbyClient_CLobbySession_GetOwnPlayer(lobby::LobbySession* self, void* /*edx*/, s3re::game::lobby::Player* result) {
    const std::uint32_t own = reinterpret_cast<LobbySession*>(self)->ownPlayer;
    if (own != 0) {
        result->Copy(reinterpret_cast<const s3re::game::lobby::Player*>(own));
    } else {
        result->Construct();
    }
    return result;
}

S3RE_HOOK(0x005cbc70, LobbyClient_CLobbySession_TakeStatusMessage, decltype(&LobbyClient_CLobbySession_TakeStatusMessage),
          Original_LobbyClient_CLobbySession_TakeStatusMessage, LobbyClient_CLobbySession_TakeStatusMessage);

// Purpose: takes the oldest queued status message (connection errors,
// server notices) for the lobby screens; false when there is none.
std::uint32_t __fastcall LobbyClient_CLobbySession_TakeStatusMessage(lobby::LobbySession* self, void* /*edx*/,
                                                                    s3re::game::lobby::StatusMessage* message) {
    LobbySession* const session = reinterpret_cast<LobbySession*>(self);
    StatusMessage* const out = static_cast<StatusMessage*>(Pointer(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(message))));
    StatusMessage value;
    if (ListWord(session, kStatusListCount) == 0) {
        S3RE_CALL(kStatusMessageEmpty, Lobby_ZeroThreeDwords_5dc810)(&value, nullptr);
        *out = value;
        return 0;
    }
    void* const list = &session->statusList;
    const std::uint32_t link = Word(
        S3RE_CALL(kIsvListGet, watcom::WCIsvSListBase_Get)(reinterpret_cast<watcom::IsvSList*>(list), nullptr, 0));
    if (link == 0) {
        S3RE_CALL(kStatusMessageEmpty, Lobby_ZeroThreeDwords_5dc810)(&value, nullptr);
    } else {
        value = static_cast<const lobby::StatusMessageNode*>(Pointer(link))->value;
        const auto* const vtable = *static_cast<const std::uintptr_t* const*>(list);
        reinterpret_cast<Session1Fn>(vtable[kSlotDestroyLink])(list, nullptr, link);
    }
    *out = value;
    return (Word(message) & 0xFFFFFF00u) | 1;  // AL = 1; the upper bytes: the original's EAX held `message`
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbySession: the three functions on a session (world + 0) with random
// bytes; the callees are recording stubs (base_new_link's argument, a stack
// temporary, recorded by the status message it points to; get returns 0 or
// a link inside the world); the list's vtable points at a table whose slot
// 1 records its calls. Compared: EAX (pointers into the world relative),
// the calls, the world bytes, the result buffer.

namespace {

constexpr std::uint32_t kWorldBytes = 0x800;
constexpr std::uint32_t kResultAt = 0x400;
constexpr std::uint32_t kLinkAt = 0x500;
constexpr std::uint32_t kVtableAt = 0x600;

std::uint32_t g_results[4];
std::uint8_t* g_world = nullptr;
std::vector<std::uint32_t> g_slotCalls;

std::uint32_t __fastcall FakeDestroyLink(void* self, void*, std::uint32_t link) {
    g_slotCalls.push_back(Word(self) - Word(g_world));
    g_slotCalls.push_back(link - Word(g_world));
    return g_results[3];
}

struct Run {
    std::uint32_t eax = 0;
    std::vector<test::StubCall> calls;
    std::vector<std::uint32_t> slotCalls;
    std::vector<std::uint32_t> messages;  // what base_new_link's argument held
    std::vector<std::uint8_t> world;
};

std::vector<std::uint32_t>* g_messages = nullptr;

Run RunOne(Session1Fn fn, int op, const std::vector<std::uint8_t>& start, std::uint32_t error, bool ownPlayer) {
    Run run;
    run.world = start;
    std::uint8_t* const base = run.world.data();
    g_world = base;
    g_slotCalls.clear();
    g_messages = &run.messages;
    LobbySession* const session = reinterpret_cast<LobbySession*>(base);
    session->ownPlayer = ownPlayer ? Word(base + 0x300) : 0;
    // The list's vtable: slot 1 records.
    const std::uint32_t vtable = Word(base + kVtableAt);
    session->statusList.vtable = vtable;
    const std::uint32_t slot = Word(reinterpret_cast<void*>(&FakeDestroyLink));
    std::memcpy(base + kVtableAt + 4, &slot, 4);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(base));
        const auto result = [](int k) {
            return [k](CGameData*, std::uint32_t, const std::uint32_t*) { return g_results[k]; };
        };
        stubs.Install<0, kGetErrorCode>(result(0));
        stubs.Install<1, kStatusListNewLink>([](CGameData*, std::uint32_t, const std::uint32_t* args) {
            const auto* const m = static_cast<const std::uint32_t*>(Pointer(args[0]));
            g_messages->insert(g_messages->end(), m, m + 3);
            return g_results[1];
        });
        stubs.Install<1, kIsvListInsert>(result(2));
        // The real hook is `ret`: EAX stays the null link.
        stubs.Install<0, kListErrorHook>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0u; });
        stubs.Install<1, kIsvListGet>([](CGameData*, std::uint32_t, const std::uint32_t*) {
            return g_results[1] == 0 ? 0 : Word(g_world + kLinkAt);
        });
        stubs.Install<0, kPlayerConstruct>(result(0));
        stubs.Install<1, kPlayerCopy>(result(0));
        const std::uint32_t arg = op == 0 ? Word(base + 0x700) : Word(base + kResultAt);  // the error object: in the world
        (void)error;
        run.eax = fn(base, nullptr, arg);
        run.calls = stubs.Take();
    }
    run.slotCalls = g_slotCalls;
    g_messages = nullptr;
    session->ownPlayer = 0;  // an absolute pointer
    if (op == 1) {
        run.eax -= Word(base);  // `result`
    } else if (op == 2 && run.eax != 0) {
        // AL, and whether the upper bytes are `message`'s.
        const bool upper = (run.eax & 0xFFFFFF00u) == (Word(base + kResultAt) & 0xFFFFFF00u);
        run.eax = (upper ? 0x10000000u : 0u) | (run.eax & 0xFF);
    }
    for (auto& call : run.calls) {
        if (call.callee == kStatusListNewLink) {
            call.args[0] = 0;  // a stack temporary (its contents are in `messages`)
        }
        if (call.callee == kPlayerCopy) {
            call.args[0] -= Word(base);
        }
    }
    return run;
}

void Compare(test::Context& ctx, const Session1Fn ours[3], int cases) {
    const Session1Fn originals[3] = {reinterpret_cast<Session1Fn>(Original_LobbyClient_CLobbySession_ReportConnectionError),
                                     reinterpret_cast<Session1Fn>(Original_LobbyClient_CLobbySession_GetOwnPlayer),
                                     test::AnyFunction(Original_LobbyClient_CLobbySession_TakeStatusMessage)};
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        const int op = static_cast<int>(rng.Below(3));
        if (rng.Chance(1, 3)) {
            std::memset(start.data() + 0x18c + kStatusListCount, 0, 4);  // an empty status list
        }
        const std::uint32_t error = rng.Next32();
        const bool own = rng.Chance(1, 2);
        g_results[0] = rng.Next32();
        g_results[1] = rng.Chance(1, 4) ? 0 : Word(start.data()) ^ rng.Next32();  // a link value (or none)
        g_results[2] = rng.Next32();
        g_results[3] = rng.Next32();
        const Run a = RunOne(originals[op], op, start, error, own);
        const Run b = RunOne(ours[op], op, start, error, own);
        bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT(a.slotCalls == b.slotCalls);
        same &= S3RE_EXPECT(a.messages == b.messages);
        same &= S3RE_EXPECT_MEM_EQ(a.world.data() + 4, b.world.data() + 4, 0x18c - 4);
        same &= S3RE_EXPECT_MEM_EQ(a.world.data() + 0x190, b.world.data() + 0x190, kVtableAt - 0x190);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d", n, op);
            return;
        }
    }
}

// Wrong: the status message's first two values swapped.
std::uint32_t __fastcall WrongReport(LobbySession* session, void* /*edx*/, std::uint32_t error) {
    session->connectionLost = 1;
    const std::uint32_t code = S3RE_CALL(kGetErrorCode, GetMemberDword18)(Pointer(error), nullptr);
    StatusMessage message;
    S3RE_CALL(kStatusMessageConstruct, LobbyClient_CStatusMessage_Construct)(
        &message, nullptr, kStatusDetailError, kStatusConnectionError, code);
    void* const list = &session->statusList;
    const std::uint32_t link =
        S3RE_CALL(kStatusListNewLink, watcom::StatusList_NewLink)(list, nullptr, Word(&message));
    if (link == 0) {
        S3RE_CALL_AS(kListErrorHook, NoOp, This0Fn)(list, nullptr);
        return 0;  // the null link (the hook is a bare `ret`)
    }
    const std::uint32_t result = S3RE_CALL(kIsvListInsert, WCIsvList_Insert)(list, nullptr, link);
    ListWord(session, kStatusListLast) = link;
    return result;
}

}  // namespace

S3RE_TEST(LobbySession_MatchOriginal) {
    const Session1Fn ours[3] = {reinterpret_cast<Session1Fn>(&LobbyClient_CLobbySession_ReportConnectionError),
                                reinterpret_cast<Session1Fn>(&LobbyClient_CLobbySession_GetOwnPlayer),
                                test::AnyFunction(&LobbyClient_CLobbySession_TakeStatusMessage)};
    Compare(ctx, ours, 3000);
}

S3RE_TEST(LobbySession_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    const Session1Fn ours[3] = {test::AnyFunction(&WrongReport), test::AnyFunction(&WrongReport), test::AnyFunction(&WrongReport)};
    Compare(probe, ours, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

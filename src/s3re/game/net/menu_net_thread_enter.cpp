// Menus::CNetThread::EnterSession (0x00460e80, Dirk\MenuNetThread.cpp; was
// Menu_sub_460e80; r18-part3). thiscall (), no stack arguments; called by
// Menus::CNetThread::Step 0x45f478. Name provisional.
//
//   BeginNetOperation(0) 0x468270 on the shared data (+0x44);
//   RefreshConnectionShortcuts 0x460120; Net_CallSession5bb910 0x470160 on
//   the session (+0x48). Two strings, each string("") made the inlined way
//   (_Tidy(false) 0x402170; a temporary _Tidy(false) + assign(ptr, n)
//   0x4021c0 of texts::kEmpty; a second temporary string(first, 0, -1,
//   allocator&) 0x4078a0; assign(second, 0, npos) 0x401d60; both
//   temporaries _Tidy(true)). +0x4c = CNetSession::CreateLocalPlayer
//   0x470250(&second, 0, &first) ret 0xc. Both strings destroyed (erase(0,
//   npos) 0x407b10, _Tidy(true)), the second first. The list +0x54:
//   base_new_link 0x463b50(&(+0x4c ? +0x4c + 0x2c : 0)); a link -> insert
//   0x60b430 and the list's +8 = the link; else the empty hook 0x59f200.
//   +0xf4 = 5. Under the shared data's lock (GetLock 0x4672d0, CLock
//   0x60da00 / 0x60da20): net state = GameSettings::IsHost 0x4318a0 ? 5
//   (create) : 4 (join); the request = the state; the session list
//   resize(0) 0x463510 and its length 0; the pointer vector +0x50 emptied
//   (each non-null pointer deleted through its slot 0 with 1; the block
//   freed; filled 0 unless negative); +0x74 = +0x4c; last error 0; status
//   text 0x90012. EndNetOperation(0) 0x4682a0. EAX: its.
//
// Known difference (uninitialized stack data): the strings' allocator
// bytes come from two never-written frame bytes in the original (ours 0);
// the empty allocator carries no behaviour. CreateLocalPlayer's string
// arguments are compared without that byte.

#include "game/call.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall CNetSession_CreateLocalPlayer(std::uintptr_t self, void* edx, const void* name,
                                                       std::uint32_t clan,
                                                       std::uint32_t text);  // game/net/net_session_local_player.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kBeginNetOperation = S3RE_CODE(0x00468270, CMenuSharedData_BeginNetOperation);  // CMenuSharedData::BeginNetOperation
S3RE_CODE_CONSTANT std::uintptr_t kEndNetOperation = S3RE_CODE(0x004682a0, CMenuSharedData_EndNetOperation);    // CMenuSharedData::EndNetOperation
S3RE_CODE_CONSTANT std::uintptr_t kRefreshShortcuts = S3RE_CODE(0x00460120, MenuCNetThread_RefreshConnectionShortcuts);   // Menus::CNetThread::RefreshConnectionShortcuts
S3RE_CODE_CONSTANT std::uintptr_t kSessionCall = S3RE_CODE(0x00470160, Net_CallSession5bb910);        // Net_CallSession5bb910
constexpr std::uintptr_t kCreateLocalPlayer = 0x00470250;  // CNetSession::CreateLocalPlayer
S3RE_CODE_CONSTANT std::uintptr_t kNewLink = S3RE_CODE(0x00463b50, WCPtrListBase_NewLink);            // WCPtrListBase::base_new_link
S3RE_CODE_CONSTANT std::uintptr_t kListInsert = S3RE_CODE(0x0060b430, WCIsvList_Insert);         // WCIsvList::insert
S3RE_CODE_CONSTANT std::uintptr_t kEmptyHook = S3RE_CODE(0x0059f200, NoOp);          // NoOp
S3RE_CODE_CONSTANT std::uintptr_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);            // CMenuSharedData::GetLock
S3RE_CODE_CONSTANT std::uintptr_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);      // Win32::CLock::CLock
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);        // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uintptr_t kIsHost = S3RE_CODE(0x004318a0, GameSettings_IsHost);             // GameSettings::IsHost
S3RE_CODE_CONSTANT std::uintptr_t kSessionsResize = S3RE_CODE(0x00463510, RunningSessionVector_BareResize);     // WCBareVectorBase<CRunningSession>::resize
S3RE_CODE_CONSTANT std::uintptr_t kStringTidy = S3RE_CODE(0x00402170, String_Tidy);         // std::string::_Tidy(built)
constexpr std::uintptr_t kStringAssignChars = 0x004021c0;  // std::string::assign(ptr, n)
constexpr std::uintptr_t kStringSubstr = 0x004078a0;       // string(x, pos, n, allocator&)
constexpr std::uintptr_t kStringAssign = 0x00401d60;       // std::string::assign(x, pos, n)
constexpr std::uintptr_t kStringErase = 0x00407b10;        // std::string::erase(pos, n)

constexpr std::uint32_t kStatusEntering = 0x90012;  // status text id  // raw-ok: text id
constexpr std::uint32_t kPlayerLinkOffset = 0x2c;   // the local player's list link
constexpr std::uint32_t kEnterCountdown = 5;

struct MenuNetThreadEnterView {
    std::uint8_t unk000[0x44];
    std::uint32_t shared;        // +0x44 the CMenuSharedData
    std::uint32_t session;       // +0x48 the CNetSession
    std::uint32_t local_player;  // +0x4c
    std::uint8_t unk050[4];
    std::uint8_t players[0x10];  // +0x54 an intrusive list (+8 its last link)
    std::uint8_t unk064[0xf4 - 0x64];
    std::uint32_t countdown;     // +0xf4
};
static_assert(offsetof(MenuNetThreadEnterView, players) == 0x54);
static_assert(offsetof(MenuNetThreadEnterView, countdown) == 0xf4);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Call0(std::uintptr_t fn, std::uint32_t self) {
    return reinterpret_cast<Member0>(fn)(self, nullptr);
}
std::uint32_t Call1(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(fn)(self, nullptr, a);
}

// string("") as the compiler inlined it (0x460eb8..0x460f66).
void MakeEmptyString(msvc6::String& result) {
    std::uint8_t allocator = 0;  // the original's is a never-written frame byte
    result = msvc6::String{};
    Call1(kStringTidy, Word(&result), 0);
    const char* const empty = texts::kEmpty.c_str();
    msvc6::String chars{};
    Call1(kStringTidy, Word(&chars), 0);
    S3RE_CALL(kStringAssignChars, msvc6::String_AssignChars)(&chars, nullptr, empty,
                                                             static_cast<std::uint32_t>(std::strlen(empty)));
    msvc6::String copy;
    const msvc6::String* const made =
        S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr)(&copy, nullptr, &chars, 0, 0xffffffffu, &allocator);
    S3RE_CALL(kStringAssign, msvc6::String_AssignSubstr)(&result, nullptr, made, 0, g_stringNpos.get());
    Call1(kStringTidy, Word(&copy), 1);
    Call1(kStringTidy, Word(&chars), 1);
}

void DestroyString(msvc6::String& s) {
    S3RE_CALL(kStringErase, msvc6::String_Erase)(&s, nullptr, 0, g_stringNpos.get());
    Call1(kStringTidy, Word(&s), 1);
}

}  // namespace

using EnterSessionFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);

std::uint32_t __fastcall MenuCNetThread_EnterSession(std::uint32_t self, void* edx);

S3RE_HOOK(0x00460e80, MenuCNetThread_EnterSession, EnterSessionFn, Original_MenuCNetThread_EnterSession,
          MenuCNetThread_EnterSession);

// Purpose: Probably enters the chosen or new multiplayer session from the
// menus: creates the local player, lists it and switches the shared state
// to "create" (host) or "join".
std::uint32_t __fastcall MenuCNetThread_EnterSession(std::uint32_t self, void*) {
    auto* const thread = reinterpret_cast<MenuNetThreadEnterView*>(static_cast<std::uintptr_t>(self));
    Call1(kBeginNetOperation, thread->shared, 0);
    Call0(kRefreshShortcuts, self);
    Call0(kSessionCall, thread->session);
    msvc6::String first;
    MakeEmptyString(first);
    msvc6::String second;
    MakeEmptyString(second);
    thread->local_player =
        S3RE_CALL(kCreateLocalPlayer, CNetSession_CreateLocalPlayer)(thread->session, nullptr, &second, 0, Word(&first));
    DestroyString(second);
    DestroyString(first);

    // 0x4610a6: the local player into the list.
    std::uint32_t link = thread->local_player != 0 ? thread->local_player + kPlayerLinkOffset : 0;
    const std::uint32_t node = Call1(kNewLink, Word(thread->players), Word(&link));
    if (node != 0) {
        Call1(kListInsert, Word(thread->players), node);
        reinterpret_cast<std::uint32_t*>(thread->players)[2] = node;  // raw-ok: the list's last link (+8)
    } else {
        Call0(kEmptyHook, Word(thread->players));
    }
    thread->countdown = kEnterCountdown;

    // 0x4610e3: the shared state.
    std::uint32_t lock = 0;  // Win32::CLock (one dword)
    Call1(kLockConstruct, Word(&lock), Call0(kGetLock, thread->shared));
    __try {
        auto* const shared = reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared));
        shared->net_state = static_cast<std::int32_t>((Call0(kIsHost, g_gameSettings.address()) & 0xff) != 0
                                                          ? MenuNetState::kCreate
                                                          : MenuNetState::kJoin);
        shared->requested_state = shared->net_state;
        Call1(kSessionsResize, Word(&shared->sessions), 0);
        shared->sessions.length = 0;
        watcom::VectorBase& pointers = shared->players;
        for (std::uint32_t i = 0; i < pointers.length; ++i) {
            const std::uint32_t object = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(pointers.data))[i];
            if (object != 0) {
                const std::uint32_t vtable = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(object));
                Call1(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(vtable)), object, 1);
            }
        }
        const std::int32_t filled = pointers.filled >= 0 ? 0 : pointers.filled;
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(pointers.data)));
        pointers.filled = filled;
        pointers.data = 0;
        pointers.capacity = 0;
        pointers.length = 0;
        shared->unk074 = thread->local_player;
        shared->last_error = 0;
        shared->status_text = kStatusEntering;
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 10
            Call0(kLockDestroy, Word(&lock));
        }
    }
    Call0(kLockDestroy, Word(&lock));
    return Call1(kEndNetOperation, thread->shared, 0);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kShared = 0x2000;      // the CMenuSharedData (0x2dc bytes)
constexpr std::size_t kPointerBlock = 0x2700;
constexpr std::size_t kObjects = 0x2800;     // objects with the fake vtable (8 bytes each)

// CreateLocalPlayer: the two strings without their allocator bytes.
std::uint32_t __fastcall CreateStub(std::uint32_t self, void*, std::uint32_t a, std::uint32_t zero, std::uint32_t c) {
    const auto* const x = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(a));
    const auto* const y = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(c));
    const std::uint32_t args[8] = {x[1], x[2], x[3], zero, y[1], y[2], y[3], 0};
    return kit::Record(static_cast<std::uint32_t>(kCreateLocalPlayer), self, args, 7, false);
}
// base_new_link(&value): the value; null one time in three.
std::uint32_t __fastcall NewLinkStub(std::uint32_t self, void*, std::uint32_t valueAddress) {
    const std::uint32_t args[2] = {*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(valueAddress)), 0};
    const std::uint32_t h = kit::Record(static_cast<std::uint32_t>(kNewLink), self, args, 1, false);
    return h % 3 == 0 ? 0 : h;
}

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kThis + 0x44, kShared);
    kit::Put(b, kThis + 0x48, r.Next32());
    const std::size_t pointers = kShared + 0x50;
    kit::Link(b, pointers + 8, kPointerBlock);
    kit::Put(b, pointers + 0x10, static_cast<std::uint32_t>(r.Chance(1, 8) ? r.Range(-3, -1) : r.Range(0, 8)));
    kit::Put(b, pointers + 0x14, r.Below(9));
    for (std::uint32_t i = 0; i < 8; ++i) {
        if (r.Chance(1, 4)) {
            kit::Put(b, kPointerBlock + 4 * i, 0);
        } else {
            kit::FakeObject(b, kObjects + 8 * i);
            kit::Link(b, kPointerBlock + 4 * i, kObjects + 8 * i);
        }
    }
}

int CompareAll(test::Context& ctx, EnterSessionFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kBeginNetOperation, 1>()
        .This<kEndNetOperation, 1>()
        .This<kRefreshShortcuts, 0>()
        .This<kSessionCall, 0>()
        .This<kListInsert, 1>()
        .This<kGetLock, 0>()
        .ThisOut<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kIsHost, 0>()
        .This<kSessionsResize, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    test::ScopedJump create(kCreateLocalPlayer, reinterpret_cast<const void*>(&CreateStub));
    test::ScopedJump link(kNewLink, reinterpret_cast<const void*>(&NewLinkStub));
    kit::Compare(
        ctx, "EnterSession", cases, Setup,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_MenuCNetThread_EnterSession(static_cast<std::uint32_t>(base + kThis), nullptr);
        },
        [&](std::uintptr_t base, test::Rng&) { return ours(static_cast<std::uint32_t>(base + kThis), nullptr); });
    return ctx.failures() - before;
}

// Wrong: the request is not set to the new state.
std::uint32_t __fastcall WrongRequest(std::uint32_t self, void* edx) {
    auto* const thread = reinterpret_cast<MenuNetThreadEnterView*>(static_cast<std::uintptr_t>(self));
    auto* const shared = reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared));
    const std::int32_t request = shared->requested_state;
    const std::uint32_t result = MenuCNetThread_EnterSession(self, edx);
    shared->requested_state = request;
    return result;
}

}  // namespace

S3RE_TEST(MenuNetThreadEnter_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &MenuCNetThread_EnterSession, 2000), 0);
}

S3RE_TEST(MenuNetThreadEnter_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongRequest, 2000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

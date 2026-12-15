// Menus::CNetThread::LeaveSession (0x00461c00, Dirk\MenuNetThread.cpp; was
// Menu_sub_461c00; r18-part3). thiscall (state, bool setRequest) ret 8;
// called by Menus::CNetThread::Step (with (1, 1) three times and (1, 0)).
// Name provisional.
//
//   BeginNetOperation(setRequest) 0x468270. The local player's link (+0x4c
//   ? +0x4c + 0x2c : 0) searched in the list +0x54 (base_next 0x60b400
//   from (0, 1), then (link, 0); the list's slot 2 (link + 4, &value)
//   compares); when found, the search repeated for its index and the link
//   taken out (get 0x60b500(index)) and deleted through the list's slot 1.
//   Under the shared data's lock (GetLock 0x4672d0, CLock 0x60da00 /
//   0x60da20): net state = state, with setRequest the request too; +0x74 =
//   0; +0x4c = 0; the pointer vector +0x50 resize(0) 0x429a00 and its length
//   0; last error 0; status text 0x90013. Under the lock again: when online
//   (+0x15c) and the lobby manager's (+0x164) state (0x601270, +0xc) is 5:
//   CLobbyManager::ChangeState 0x4520e0(-1, a local CGroup (0x5da750 /
//   ~CGroup 0x5dac50), &string("")) (string("") inlined as in
//   RequestCreateSessionTCP; the string's inlined destructor: _Split
//   0x4020a0, erase via memmove 0x61e860 and _Grow(n, 0) 0x401f80 with the
//   terminator written inline, _Tidy(true) 0x402170).
//   CNetSession::CloseSession 0x470170 on +0x48; EndNetOperation(setRequest)
//   0x4682a0. EAX: its.
//
// Known difference (uninitialized stack data): the strings' allocator byte
// comes from a never-written frame byte in the original (ours 0); never
// read (the empty allocator).

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct IsvSList;
struct SLink;
SLink* __fastcall WCIsvSListBase_Next(IsvSList* self, void*, SLink* link,
                                      std::uint32_t reset);                       // watcom/isv_slist.cpp
SLink* __fastcall WCIsvSListBase_Get(IsvSList* self, void*, std::int32_t index);  // watcom/isv_slist.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall CMenuSharedData_BeginNetOperation(::s3re::game::MenuSharedData* self, void*,
                                                           std::uint32_t keep);  // game/net/menu_shared_data.cpp
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);        // game/framework/win32_locks.cpp
void* __fastcall CMenuSharedData_GetLock(::s3re::game::MenuSharedData*, void*);  // game/net/menu_shared_data.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);                 // game/framework/win32_locks.cpp
std::uint32_t __fastcall Lobby_MemoryBlock_Size(void* self, void*);              // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Construct(void* self, void*);        // game/net/lobby_group.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Destroy(void* self, void*);          // game/net/lobby_group.cpp
std::uint32_t __fastcall CNetSession_CloseSession(std::uintptr_t self,
                                                  void*);  // game/net/net_session_lifetime.cpp
std::uint32_t __fastcall CMenuSharedData_EndNetOperation(::s3re::game::MenuSharedData* self, void*,
                                                         std::uint32_t keep);  // game/net/menu_shared_data.cpp
}  // namespace s3re::game
namespace s3re::game::ui {
std::uint32_t __fastcall CLobbyManager_ChangeState(std::uintptr_t self, void*, std::uint32_t state,
                                                   std::uint32_t a,
                                                   std::uint32_t b);  // game/ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui
namespace s3re::msvc6 {
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);  // msvc6/crt_strings.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

constexpr std::uintptr_t kBeginNetOperation = 0x00468270;  // CMenuSharedData::BeginNetOperation
constexpr std::uintptr_t kEndNetOperation = 0x004682a0;    // CMenuSharedData::EndNetOperation
constexpr std::uintptr_t kListNext = 0x0060b400;           // WCIsvSListBase::base_next(link, first)
constexpr std::uintptr_t kListGet = 0x0060b500;            // WCIsvSListBase::get(index)
constexpr std::uintptr_t kGetLock = 0x004672d0;            // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;      // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;        // Win32::CLock::~CLock
constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;    // watcom::PtrVector::resize
constexpr std::uintptr_t kManagerState = 0x00601270;       // (folded getter of +0xc: the lobby manager's state)
constexpr std::uintptr_t kGroupConstruct = 0x005da750;     // LobbyClient::CGroup::CGroup
constexpr std::uintptr_t kGroupDestroy = 0x005dac50;       // LobbyClient::CGroup::~CGroup
constexpr std::uintptr_t kChangeState = 0x004520e0;        // Menus::priv::CLobbyManager::ChangeState
constexpr std::uintptr_t kCloseSession = 0x00470170;       // CNetSession::CloseSession
constexpr std::uintptr_t kStringTidy = 0x00402170;         // std::string::_Tidy(built)
constexpr std::uintptr_t kStringAssignChars = 0x004021c0;  // std::string::assign(ptr, n)
constexpr std::uintptr_t kStringAssign = 0x00401d60;       // std::string::assign(x, pos, n)
constexpr std::uintptr_t kStringSplit = 0x004020a0;        // std::string::_Split
constexpr std::uintptr_t kStringGrow = 0x00401f80;         // std::string::_Grow(n, trim) (AL)
constexpr std::uintptr_t kMemmove = 0x0061e860;            // memmove (cdecl)

constexpr std::uint32_t kStatusLeft = 0x90013;   // status text id  // raw-ok: text id
constexpr std::uint32_t kPlayerLinkOffset = 0x2c;
constexpr std::uint32_t kCompareSlot = 2;        // the list's slots
constexpr std::uint32_t kDeleteSlot = 1;
constexpr std::uint32_t kManagerInGame = 5;      // the lobby manager's state that is told
constexpr std::uint32_t kNoState = 0xffffffffu;  // ChangeState's first argument
constexpr std::uint32_t kGroupBytes = 0x118;

struct MenuNetThreadLeaveView {
    std::uint8_t unk000[0x44];
    std::uint32_t shared;        // +0x44 the CMenuSharedData
    std::uint32_t session;       // +0x48 the CNetSession
    std::uint32_t local_player;  // +0x4c
    std::uint8_t unk050[4];
    std::uint32_t players;       // +0x54 an intrusive list (its vtable first)
};
static_assert(offsetof(MenuNetThreadLeaveView, players) == 0x54);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Call1(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(fn)(self, nullptr, a);
}
std::uint32_t Slot(std::uint32_t object, std::uint32_t slot) {
    const std::uint32_t vtable = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(object));
    return *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(vtable + 4 * slot));
}

// The index of the link holding `value` in the list, or -1 (0x461c41..).
std::uint32_t FindPlayer(std::uint32_t list, std::uint32_t& value) {
    std::uint32_t index = 0;
    for (std::uint32_t link = Word(S3RE_CALL(kListNext, watcom::WCIsvSListBase_Next)(
             reinterpret_cast<watcom::IsvSList*>(static_cast<std::uintptr_t>(list)), nullptr, 0, 1));
         link != 0; link = Word(S3RE_CALL(kListNext, watcom::WCIsvSListBase_Next)(
                        reinterpret_cast<watcom::IsvSList*>(static_cast<std::uintptr_t>(list)), nullptr,
                        reinterpret_cast<watcom::SLink*>(static_cast<std::uintptr_t>(link)), 0)),
                       ++index) {
        if (reinterpret_cast<Member2>(Slot(list, kCompareSlot))(list, nullptr, link + 4, Word(&value)) != 0) {
            return index;
        }
    }
    return 0xffffffffu;
}

std::uint32_t PlayerLink(const MenuNetThreadLeaveView* thread) {
    return thread->local_player != 0 ? thread->local_player + kPlayerLinkOffset : 0;
}

}  // namespace

using LeaveSessionFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t state,
                                                  std::uint32_t setRequest);

std::uint32_t __fastcall MenuCNetThread_LeaveSession(std::uint32_t self, void* edx, std::uint32_t state,
                                                     std::uint32_t setRequest);

S3RE_HOOK(0x00461c00, MenuCNetThread_LeaveSession, LeaveSessionFn, Original_MenuCNetThread_LeaveSession,
          MenuCNetThread_LeaveSession);

// Purpose: Probably leaves the multiplayer session from the menus: takes
// the local player out of the list, resets the shared state to `state`,
// tells the lobby when a lobby game was running and closes the session.
std::uint32_t __fastcall MenuCNetThread_LeaveSession(std::uint32_t self, void*, std::uint32_t state,
                                                     std::uint32_t setRequest) {
    auto* const thread = reinterpret_cast<MenuNetThreadLeaveView*>(static_cast<std::uintptr_t>(self));
    S3RE_CALL(kBeginNetOperation, CMenuSharedData_BeginNetOperation)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr, setRequest);
    const std::uint32_t list = Word(&thread->players);
    std::uint32_t value = PlayerLink(thread);
    if (FindPlayer(list, value) != 0xffffffffu) {
        value = PlayerLink(thread);
        const std::uint32_t index = FindPlayer(list, value);
        const std::uint32_t link = Word(S3RE_CALL(kListGet, watcom::WCIsvSListBase_Get)(
            reinterpret_cast<watcom::IsvSList*>(static_cast<std::uintptr_t>(list)), nullptr, index));
        if (link != 0) {
            Call1(Slot(list, kDeleteSlot), list, link);
        }
    }

    // 0x461ce3: the shared state.
    {
        std::uint32_t lock = 0;  // Win32::CLock (one dword)
        S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
            &lock, nullptr,
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetLock, CMenuSharedData_GetLock)(
                reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr)))));
        __try {
            auto* const shared = reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared));
            shared->net_state = static_cast<std::int32_t>(state);
            if ((setRequest & 0xff) != 0) {
                shared->requested_state = static_cast<std::int32_t>(state);
            }
            shared->unk074 = 0;
            thread->local_player = 0;
            S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(
                reinterpret_cast<watcom::PtrVector*>(&shared->players), nullptr, 0);
            shared->players.length = 0;
            shared->last_error = 0;
            shared->status_text = kStatusLeft;
        } __finally {
            if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 0
                S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
            }
        }
        S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
    }

    // 0x461d5a: tell the lobby.
    std::uint32_t lock = 0;
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
        &lock, nullptr,
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetLock, CMenuSharedData_GetLock)(
            reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr)))));
    __try {
        auto* const shared = reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared));
        if (shared->online != 0 && S3RE_CALL(kManagerState, Lobby_MemoryBlock_Size)(
                                       reinterpret_cast<void*>(static_cast<std::uintptr_t>(shared->lobby_manager)),
                                       nullptr) == kManagerInGame) {
            msvc6::String text{};
            S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&text), nullptr, 0);
            const char* const empty = texts::kEmpty.c_str();
            msvc6::String chars{};
            S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&chars), nullptr, 0);
            S3RE_CALL(kStringAssignChars, msvc6::String_AssignChars)(
                reinterpret_cast<msvc6::String*>(&chars), nullptr, reinterpret_cast<const char*>(empty),
                static_cast<std::uint32_t>(std::strlen(empty)));
            msvc6::String copy{};
            S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&copy), nullptr, 0);
            S3RE_CALL(kStringAssign, msvc6::String_AssignSubstr)(reinterpret_cast<msvc6::String*>(&copy), nullptr,
                                                                 reinterpret_cast<const msvc6::String*>(&chars), 0,
                                                                 0xffffffffu);
            S3RE_CALL(kStringAssign, msvc6::String_AssignSubstr)(reinterpret_cast<msvc6::String*>(&text), nullptr,
                                                                 reinterpret_cast<const msvc6::String*>(&copy), 0,
                                                                 g_stringNpos.get());
            S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&copy), nullptr, 1);
            S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&chars), nullptr, 1);

            alignas(4) std::uint8_t group[kGroupBytes];
            const std::uint32_t made = S3RE_CALL(kGroupConstruct, LobbyClient_CGroup_Construct)(group, nullptr);
            S3RE_CALL(kChangeState, game::ui::CLobbyManager_ChangeState)(shared->lobby_manager, nullptr, kNoState,
                                                                         made, Word(&text));
            S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy)(group, nullptr);

            // 0x461ea2: the string's inlined destructor.
            S3RE_CALL(kStringSplit, msvc6::String_Split)(reinterpret_cast<msvc6::String*>(&text), nullptr);
            const std::uint32_t npos = g_stringNpos.get();
            const std::uint32_t n = text.len < npos ? text.len : npos;
            if (n > 0) {
                S3RE_CALL(kMemmove, msvc6::Crt_memmove)(text.ptr, text.ptr + n, text.len - n);
                const std::uint32_t rest = text.len - n;
                if ((static_cast<std::uint32_t>(S3RE_CALL(kStringGrow, msvc6::String_Grow)(
                         reinterpret_cast<msvc6::String*>(&text), nullptr, rest, 0)) &
                     0xff) != 0) {
                    text.len = rest;
                    text.ptr[rest] = 0;
                }
            }
            S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&text), nullptr, 1);
        }
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 1
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
        }
    }
    S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
    S3RE_CALL(kCloseSession, CNetSession_CloseSession)(thread->session, nullptr);
    return S3RE_CALL(kEndNetOperation, CMenuSharedData_EndNetOperation)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr, setRequest);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kShared = 0x2000;   // the CMenuSharedData (0x2dc bytes)
constexpr std::size_t kLinks = 0x3000;    // up to 6 links (0x10 each: next, value)
constexpr std::size_t kListVt = 0x3100;   // the list's vtable (4 slots)
constexpr std::size_t kLinkCount = 0x3120;  // byte: the number of links

std::uint32_t LinkAt(std::uint32_t k) { return static_cast<std::uint32_t>(kit::Current().base + kLinks + 0x10 * k); }
std::uint32_t LinkCount() {
    return *reinterpret_cast<const std::uint8_t*>(kit::Current().base + kLinkCount) % 7;
}

std::uint32_t __fastcall NextStub(std::uint32_t self, void*, std::uint32_t link, std::uint32_t first) {
    const std::uint32_t args[3] = {kit::Normalize(link), first, 0};
    kit::Record(static_cast<std::uint32_t>(kListNext), self, args, 2, false);
    const std::uint32_t n = LinkCount();
    if (link == 0) {
        return n == 0 ? 0 : LinkAt(0);
    }
    const std::uint32_t k = (link - LinkAt(0)) / 0x10 + 1;
    return k < n ? LinkAt(k) : 0;
}
std::uint32_t __fastcall GetStub(std::uint32_t self, void*, std::uint32_t index) {
    const std::uint32_t args[2] = {index, 0};
    kit::Record(static_cast<std::uint32_t>(kListGet), self, args, 1, false);
    return index < LinkCount() ? LinkAt(index) : 0;
}
std::uint32_t __fastcall CompareStub(std::uint32_t self, void*, std::uint32_t valueAddress, std::uint32_t keyAddress) {
    const std::uint32_t a = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(valueAddress));
    const std::uint32_t b = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(keyAddress));
    const std::uint32_t args[3] = {kit::Normalize(valueAddress), kit::Normalize(b), 0};
    kit::Record(0xf0000000u + 4 * kCompareSlot, self, args, 2, false);
    return a == b ? 1 : 0;
}
std::uint32_t __fastcall DeleteStub(std::uint32_t self, void*, std::uint32_t link) {
    const std::uint32_t args[2] = {kit::Normalize(link), 0};
    return kit::Record(0xf0000000u + 4 * kDeleteSlot, self, args, 1, false);
}
std::uint32_t __fastcall ManagerStateStub(std::uint32_t self, void*) {
    const std::uint32_t none[1] = {0};
    kit::Record(static_cast<std::uint32_t>(kManagerState), self, none, 0, false);
    return *reinterpret_cast<const std::uint8_t*>(kit::Current().base + kLinkCount + 1) % 2 == 0 ? kManagerInGame : 4;
}

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kThis + 0x44, kShared);
    const std::uint32_t player = r.Chance(1, 5) ? 0 : static_cast<std::uint32_t>(r.Next32() & ~3u);
    kit::Put(b, kThis + 0x4c, player);
    const std::uint32_t wanted = player != 0 ? player + 0x2c : 0;
    for (std::uint32_t k = 0; k < 6; ++k) {
        kit::Put(b, kLinks + 0x10 * k + 4, r.Chance(1, 4) ? wanted : r.Next32());
    }
    kit::Put(b, kListVt + 4 * kCompareSlot, Word(reinterpret_cast<const void*>(&CompareStub)));
    kit::Put(b, kListVt + 4 * kDeleteSlot, Word(reinterpret_cast<const void*>(&DeleteStub)));
    kit::Link(b, kThis + 0x54, kListVt);
    if (r.Chance(1, 3)) {
        b[kShared + 0x15c] = 0;
    }
}

int CompareAll(test::Context& ctx, LeaveSessionFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kBeginNetOperation, 1>()
        .This<kEndNetOperation, 1>()
        .This<kGetLock, 0>()
        .ThisOut<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kPtrVectorResize, 1>()
        .ThisOut<kGroupConstruct, 0>()
        .This<kGroupDestroy, 0>()
        .ThisOut<kChangeState, 3>()
        .This<kCloseSession, 0>();
    test::ScopedJump next(kListNext, reinterpret_cast<const void*>(&NextStub));
    test::ScopedJump get(kListGet, reinterpret_cast<const void*>(&GetStub));
    test::ScopedJump state(kManagerState, reinterpret_cast<const void*>(&ManagerStateStub));
    const auto call = [](LeaveSessionFn fn, std::uintptr_t base, test::Rng& r) {
        const std::uint32_t netState = r.Below(7);
        const std::uint32_t setRequest = r.Chance(1, 2) ? r.Next32() & 0xffffff00u : r.Next32() | 1;
        return fn(static_cast<std::uint32_t>(base + kThis), nullptr, netState, setRequest);
    };
    kit::Compare(
        ctx, "LeaveSession", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) { return call(Original_MenuCNetThread_LeaveSession, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); });
    return ctx.failures() - before;
}

// Wrong: the request is always set.
std::uint32_t __fastcall WrongRequest(std::uint32_t self, void* edx, std::uint32_t state, std::uint32_t) {
    return MenuCNetThread_LeaveSession(self, edx, state, 1);
}

}  // namespace

S3RE_TEST(MenuNetThreadLeave_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &MenuCNetThread_LeaveSession, 3000), 0);
}

S3RE_TEST(MenuNetThreadLeave_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongRequest, 3000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

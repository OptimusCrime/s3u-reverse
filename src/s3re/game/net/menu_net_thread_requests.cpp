// Menus::CNetThread's handlers of two menu requests (Dirk\MenuNetThread.cpp,
// wip/net-r16; called by its step, slot 9 0x45f4c0). thiscall; the thread's
// fields in menu_net_thread.cpp (+0x44 the CMenuSharedData, layout in
// net/menu_shared_layout.h; +0x48 the CNetSession; +0x70 the chosen
// DirectX::CRunningSession, its string at +0xc0). Both take their argument
// by value and destroy it at the end.
//
// Menus::CNetThread::OpenConnection (0x004602d0; was Menu_sub_4602d0):
//   (CConnectionShortcut shortcut, 0x40 bytes by value) ret 0x40:
//   BeginNetOperation(0) 0x468270, CGameNetSession::Connect(&shortcut)
//   0x5bb810; then under the shared data's lock (GetLock 0x4672d0, CLock
//   0x60da00 / 0x60da20): net state = kConnectionOpen, the session list
//   (+0x34, 0x60-byte entries) emptied (each entry's string at +0x50
//   destroyed, ~string 0x401b60; the block freed; data, capacity and
//   length 0, filled 0 unless it was negative), the pointer vector +0x50
//   emptied (each non-null pointer deleted through its slot 0 with 1, then
//   the same), last error 0, status text 0x90011; after the lock
//   EndNetOperation(0) 0x4682a0 and ~CConnectionShortcut(&shortcut)
//   0x5ba7b0. EAX: its.
// Menus::CNetThread::SelectSession (0x00460420; was Menu_sub_460420):
//   (CRunningSession session, 0x60 bytes by value) ret 0x60: under the
//   lock: the first 0x50 bytes copied to +0x70, its string (+0xc0) assigned
//   from the argument's (+0x50; assign(x, 0, npos) 0x401d60), net state =
//   kSessionSelected, the session list emptied (each entry destroyed by
//   0x4639c0(0)), the pointer vector emptied, last error 0, status text
//   0x90013; then the argument's string destroyed (the inlined ~string:
//   _Split 0x4020a0, erase(0, npos) with memmove 0x61e860, _Grow(len - n,
//   0) 0x401f80 and on success _Eos 0x401f60, then _Tidy(true) 0x402170).
//   EAX: _Tidy's.
//
// Known difference (as in menu_net_thread.cpp): when Connect throws, the
// original's EH frame destroys the argument; ours doesn't (its string's
// block stays allocated).

#include "game/call.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall CMenuSharedData_BeginNetOperation(::s3re::game::MenuSharedData* self, void*,
                                                           std::uint32_t keep);  // game/net/menu_shared_data.cpp
std::uint32_t __fastcall DirectX_CGameNetSession_Connect(
    void* self, void*,
    const ::s3re::game::framework::CConnectionShortcut* shortcut);  // game/framework/directx_netsession_game.cpp
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);        // game/framework/win32_locks.cpp
void* __fastcall CMenuSharedData_GetLock(::s3re::game::MenuSharedData*, void*);  // game/net/menu_shared_data.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);                 // game/framework/win32_locks.cpp
std::uint32_t __fastcall CMenuSharedData_EndNetOperation(::s3re::game::MenuSharedData* self, void*,
                                                         std::uint32_t keep);  // game/net/menu_shared_data.cpp
std::uint32_t __fastcall DirectX_CConnectionShortcut_Destroy(void* self,
                                                             void*);  // game/framework/directx_netsession.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
std::uintptr_t __fastcall ScalarDeletingDestructor_4639c0(std::uintptr_t self, void*,
                                                          std::uint32_t flags);  // msvc6/deleting_destructors.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);            // msvc6/crt_strings.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

constexpr std::uintptr_t kBeginNetOperation = 0x00468270;  // CMenuSharedData::BeginNetOperation
constexpr std::uintptr_t kEndNetOperation = 0x004682a0;    // CMenuSharedData::EndNetOperation
constexpr std::uintptr_t kGetLock = 0x004672d0;            // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;      // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;        // Win32::CLock::~CLock
constexpr std::uintptr_t kConnect = 0x005bb810;            // DirectX::CGameNetSession::Connect
constexpr std::uintptr_t kShortcutDestroy = 0x005ba7b0;    // DirectX::CConnectionShortcut::~CConnectionShortcut
constexpr std::uintptr_t kRunningSessionDestroy = 0x004639c0;  // DirectX::CRunningSession destructor (flag)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;      // std::string::~string
constexpr std::uintptr_t kStringAssign = 0x00401d60;       // std::string::assign(x, pos, n)
constexpr std::uintptr_t kStringSplit = 0x004020a0;        // std::string::_Split
constexpr std::uintptr_t kStringGrow = 0x00401f80;         // std::string::_Grow(n, trim) (AL)
constexpr std::uintptr_t kStringEos = 0x00401f60;          // std::string::_Eos(n)
constexpr std::uintptr_t kStringTidy = 0x00402170;         // std::string::_Tidy(built)
constexpr std::uintptr_t kMemmove = 0x0061e860;            // memmove (cdecl)

constexpr std::uint32_t kStatusConnectionOpen = 0x90011;   // status text ids (+0x78)  // raw-ok: text id
constexpr std::uint32_t kStatusSessionSelected = 0x90013;  // raw-ok: text id
constexpr std::uint32_t kSessionEntryBytes = 0x60;
constexpr std::uint32_t kSessionStringOffset = 0x50;
constexpr std::uint32_t kSessionCopyBytes = 0x50;

struct MenuNetThreadView {
    std::uint8_t unk000[0x44];
    std::uint32_t shared;   // +0x44 the CMenuSharedData
    std::uint32_t session;  // +0x48 the CNetSession
    std::uint8_t unk04c[0x70 - 0x4c];
    std::uint8_t chosen[0x60];  // +0x70 the chosen CRunningSession (its string at +0xc0)
};
static_assert(offsetof(MenuNetThreadView, chosen) == 0x70);

}  // namespace

struct ConnectionShortcutArg {  // DirectX::CConnectionShortcut, by value
    std::uint32_t words[0x40 / 4];
};
struct RunningSessionArg {  // DirectX::CRunningSession, by value
    std::uint8_t bytes[0x50];
    msvc6::String name;  // +0x50
};
static_assert(sizeof(RunningSessionArg) == 0x60);

namespace {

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

MenuSharedData* Shared(const MenuNetThreadView* thread) {
    return reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared));
}

// The inlined clear of a vector: the block freed, data, capacity and length
// 0, filled 0 unless it was negative.
void FreeVectorBlock(watcom::VectorBase& v) {
    const std::int32_t filled = v.filled >= 0 ? 0 : v.filled;
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(v.data)));
    v.data = 0;
    v.filled = filled;
    v.capacity = 0;
    v.length = 0;
}

// The session list: each entry destroyed by `destroy`, then the block.
template <typename Destroy>
void ClearSessions(MenuSharedData* shared, Destroy destroy) {
    watcom::VectorBase& sessions = shared->sessions;
    const std::int32_t filled = sessions.filled >= 0 ? 0 : sessions.filled;
    for (std::int32_t i = 0; i < sessions.filled; ++i) {
        destroy(sessions.data + static_cast<std::uint32_t>(i) * kSessionEntryBytes);
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(sessions.data)));
    sessions.data = 0;
    sessions.filled = filled;
    sessions.capacity = 0;
    sessions.length = 0;
}

// The pointer vector +0x50: each non-null pointer deleted (slot 0 with 1).
void ClearPointers(MenuSharedData* shared) {
    watcom::VectorBase& pointers = shared->players;
    for (std::uint32_t i = 0; i < pointers.length; ++i) {
        const std::uint32_t object = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(pointers.data))[i];
        if (object != 0) {
            const std::uint32_t vtable = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(object));
            reinterpret_cast<Member1>(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(vtable)))(
                object, nullptr, 1);
        }
    }
    FreeVectorBlock(pointers);
}

}  // namespace

using OpenConnectionFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, ConnectionShortcutArg shortcut);
using SelectSessionFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, RunningSessionArg session);

std::uint32_t __fastcall MenuCNetThread_OpenConnection(std::uint32_t self, void* edx, ConnectionShortcutArg shortcut);
std::uint32_t __fastcall MenuCNetThread_SelectSession(std::uint32_t self, void* edx, RunningSessionArg session);

S3RE_HOOK(0x004602d0, MenuCNetThread_OpenConnection, OpenConnectionFn, Original_MenuCNetThread_OpenConnection,
          MenuCNetThread_OpenConnection);
S3RE_HOOK(0x00460420, MenuCNetThread_SelectSession, SelectSessionFn, Original_MenuCNetThread_SelectSession,
          MenuCNetThread_SelectSession);

// Purpose: Opens the chosen connection (service provider) for the
// multiplayer menus and forgets the sessions listed so far.
std::uint32_t __fastcall MenuCNetThread_OpenConnection(std::uint32_t self, void*, ConnectionShortcutArg shortcut) {
    const auto* const thread = reinterpret_cast<const MenuNetThreadView*>(static_cast<std::uintptr_t>(self));
    S3RE_CALL(kBeginNetOperation, CMenuSharedData_BeginNetOperation)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr, 0);
    S3RE_CALL(kConnect, DirectX_CGameNetSession_Connect)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(thread->session)), nullptr,
        reinterpret_cast<const framework::CConnectionShortcut*>(&shortcut));
    std::uint32_t lock = 0;  // Win32::CLock (one dword)
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
        &lock, nullptr,
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetLock, CMenuSharedData_GetLock)(
            reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr)))));
    __try {
        MenuSharedData* const shared = Shared(thread);
        shared->net_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
        ClearSessions(shared, [](std::uint32_t entry) {
            S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(
                reinterpret_cast<msvc6::String*>(static_cast<std::uintptr_t>(entry + kSessionStringOffset)),
                nullptr);
        });
        ClearPointers(shared);
        Shared(thread)->last_error = 0;
        Shared(thread)->status_text = kStatusConnectionOpen;
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 1
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
        }
    }
    S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
    S3RE_CALL(kEndNetOperation, CMenuSharedData_EndNetOperation)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr, 0);
    return S3RE_CALL(kShortcutDestroy, DirectX_CConnectionShortcut_Destroy)(&shortcut, nullptr);
}

// Purpose: Remembers the session the player chose in the multiplayer menu's
// list and forgets the list.
std::uint32_t __fastcall MenuCNetThread_SelectSession(std::uint32_t self, void*, RunningSessionArg session) {
    auto* const thread = reinterpret_cast<MenuNetThreadView*>(static_cast<std::uintptr_t>(self));
    std::uint32_t lock = 0;
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
        &lock, nullptr,
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetLock, CMenuSharedData_GetLock)(
            reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr)))));
    __try {
        std::memcpy(thread->chosen, session.bytes, kSessionCopyBytes);
        S3RE_CALL(kStringAssign, msvc6::String_AssignSubstr)(
            reinterpret_cast<msvc6::String*>(thread->chosen + kSessionStringOffset), nullptr,
            reinterpret_cast<const msvc6::String*>(&session.name), 0, g_stringNpos.get());
        MenuSharedData* const shared = Shared(thread);
        shared->net_state = static_cast<std::int32_t>(MenuNetState::kSessionSelected);
        ClearSessions(shared, [](std::uint32_t entry) {
            S3RE_CALL(kRunningSessionDestroy, msvc6::ScalarDeletingDestructor_4639c0)(entry, nullptr, 0);
        });
        ClearPointers(shared);
        Shared(thread)->last_error = 0;
        Shared(thread)->status_text = kStatusSessionSelected;
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 1
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
        }
    }
    S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
    // 0x460547..0x4605cb: the argument's string destroyed (inlined ~string).
    msvc6::String& name = session.name;
    S3RE_CALL(kStringSplit, msvc6::String_Split)(reinterpret_cast<msvc6::String*>(&name), nullptr);
    const std::uint32_t npos = g_stringNpos.get();
    const std::uint32_t n = name.len < npos ? name.len : npos;
    if (n > 0) {
        S3RE_CALL(kMemmove, msvc6::Crt_memmove)(name.ptr, name.ptr + n, name.len - n);
        const std::uint32_t rest = name.len - n;
        if (static_cast<std::uint32_t>(S3RE_CALL(kStringGrow, msvc6::String_Grow)(
                reinterpret_cast<msvc6::String*>(&name), nullptr, rest, 0)) &
            0xff) {
            S3RE_CALL(kStringEos, msvc6::String_Eos)(reinterpret_cast<msvc6::String*>(&name), nullptr, rest);
        }
    }
    return S3RE_CALL_AS(kStringTidy, msvc6::String_Tidy, Member1)(Word(&name), nullptr, 1);
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kShared = 0x2000;      // the CMenuSharedData (0x2dc bytes)
constexpr std::size_t kSessionBlock = 0x2400;  // the session list's block (up to 6 entries)
constexpr std::size_t kPointerBlock = 0x2700;  // the pointer vector's block
constexpr std::size_t kObjects = 0x2800;     // objects with the fake vtable (8 bytes each)

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kThis + 0x44, kShared);
    kit::Put(b, kThis + 0x48, r.Next32());
    const std::size_t sessions = kShared + 0x34;
    kit::Link(b, sessions + 8, kSessionBlock);
    kit::Put(b, sessions + 0x10, static_cast<std::uint32_t>(r.Chance(1, 8) ? r.Range(-3, -1) : r.Range(0, 6)));
    const std::size_t pointers = kShared + 0x50;
    kit::Link(b, pointers + 8, kPointerBlock);
    kit::Put(b, pointers + 0x10, static_cast<std::uint32_t>(r.Chance(1, 8) ? r.Range(-3, -1) : r.Range(0, 8)));
    const std::uint32_t length = r.Below(9);
    kit::Put(b, pointers + 0x14, length);
    for (std::uint32_t i = 0; i < 8; ++i) {
        if (r.Chance(1, 4)) {
            kit::Put(b, kPointerBlock + 4 * i, 0);
        } else {
            kit::FakeObject(b, kObjects + 8 * i);
            kit::Link(b, kPointerBlock + 4 * i, kObjects + 8 * i);
        }
    }
}

struct Functions {
    OpenConnectionFn open = &MenuCNetThread_OpenConnection;
    SelectSessionFn select = &MenuCNetThread_SelectSession;
};

int CompareAll(test::Context& ctx, const Functions& f, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kBeginNetOperation, 1>()
        .This<kEndNetOperation, 1>()
        .This<kGetLock, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kConnect, 1>()
        .This<kShortcutDestroy, 0>()
        .This<kRunningSessionDestroy, 1>()
        .This<kStringDestroy, 0>()
        .This<kStringAssign, 3>()
        .This<kStringSplit, 0>()
        .This<kStringGrow, 2>()
        .This<kStringEos, 1>()
        .This<kStringTidy, 1>()
        .Cdecl<kMemmove, 3>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    const auto shortcut = [](test::Rng& r) {
        ConnectionShortcutArg arg;
        for (auto& w : arg.words) {
            w = r.Next32();
        }
        return arg;
    };
    const auto session = [](test::Rng& r) {
        RunningSessionArg arg;
        r.Fill(reinterpret_cast<std::uint8_t*>(&arg), sizeof(arg));
        return arg;
    };
    kit::Compare(
        ctx, "OpenConnection", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) {
            return Original_MenuCNetThread_OpenConnection(static_cast<std::uint32_t>(base + kThis), nullptr, shortcut(r));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return f.open(static_cast<std::uint32_t>(base + kThis), nullptr, shortcut(r));
        });
    kit::Compare(
        ctx, "SelectSession", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) {
            return Original_MenuCNetThread_SelectSession(static_cast<std::uint32_t>(base + kThis), nullptr, session(r));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return f.select(static_cast<std::uint32_t>(base + kThis), nullptr, session(r));
        });
    return ctx.failures() - before;
}

// Wrong: a negative filled count of the session list is cleared too.
std::uint32_t __fastcall WrongSelect(std::uint32_t self, void* edx, RunningSessionArg session) {
    auto* const thread = reinterpret_cast<MenuNetThreadView*>(static_cast<std::uintptr_t>(self));
    const bool negative = Shared(thread)->sessions.filled < 0;
    const std::uint32_t result = MenuCNetThread_SelectSession(self, edx, session);
    if (negative) {
        Shared(thread)->sessions.filled = 0;
    }
    return result;
}
// Wrong: the shortcut is destroyed before the operation ends.
std::uint32_t __fastcall WrongOpen(std::uint32_t self, void*, ConnectionShortcutArg shortcut) {
    const auto* const thread = reinterpret_cast<const MenuNetThreadView*>(static_cast<std::uintptr_t>(self));
    Call1(kBeginNetOperation, thread->shared, 0);
    Call1(kConnect, thread->session, Word(&shortcut));
    std::uint32_t lock = 0;
    Call1(kLockConstruct, Word(&lock), Call0(kGetLock, thread->shared));
    MenuSharedData* const shared = Shared(thread);
    shared->net_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
    ClearSessions(shared, [](std::uint32_t entry) { Call0(kStringDestroy, entry + kSessionStringOffset); });
    ClearPointers(shared);
    shared->last_error = 0;
    shared->status_text = kStatusConnectionOpen;
    Call0(kLockDestroy, Word(&lock));
    const std::uint32_t result = Call0(kShortcutDestroy, Word(&shortcut));
    Call1(kEndNetOperation, thread->shared, 0);
    return result;
}

}  // namespace

S3RE_TEST(MenuNetThreadRequests_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, Functions{}, 3000), 0);
}

S3RE_TEST(MenuNetThreadRequests_ComparisonDetectsWrongImplementation) {
    Functions a;
    a.select = &WrongSelect;
    Functions b;
    b.open = &WrongOpen;
    for (const Functions& wrong : {a, b}) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        S3RE_EXPECT(CompareAll(probe, wrong, 3000) > 0);
    }
}

}  // namespace s3re::game

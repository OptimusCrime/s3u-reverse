// Menus::CNetThread::RefreshSessionLists (0x00461f60; was Menu_sub_461f60;
// Dirk\MenuNetThread.cpp, r20-part3): thiscall () ret 0, called by
// Menus::CNetThread::Step 0x45f4c0 (EAX not used). The rows 0x462127 and
// 0x46241f are continuations inside it (after the catch blocks).
//
//   A local session list L (WCValSortedVector<CRunningSession>, 0x462cf0(10,
//   5), vtable 0x657384). Under the shared data's lock: enumerate when the
//   net state (+8) is 2 or 3 (connection open / session selected):
//   - try: EnumSessions 0x5bbd60 on the session (+0x48) with a session
//     description (0x50 bytes: size 0x50, the application GUID 0x6970f8,
//     the password +0xe0's text or "") and flags 0x11; L = the result when
//     it differs (resize(0) 0x463bc0, assign 0x463b80); the result destroyed
//     (vtable 0x6573ec, 0x463730). catch (CDirectPlayException* e): the
//     message "NET: Caught DPlay-Exception " + e->Describe() built and
//     dropped (no log), hr = e's HRESULT (+0x18), e deleted.
//   - Under the lock: last error (+0x6c) = hr, status text (+0x78) =
//     0x90013; hr < 0: LeaveSession 0x461c00(1, 1) and SetNetError 0x468200
//     (hr); the shared session list (+0x34) = L when it differs.
//   Under the lock again, with net state >= 3 and no error flag (+0x70):
//   - state 3: the selected session (+0xcc) looked up in the shared list
//     (its slot 3 (key, 0, &index)); found: `selected` (and with hr < 0 the
//     reset below); not found (or the list empty): hr = 0x88770136
//     (DPERR_NOSESSIONS) and the reset: the selected session = a fresh
//     description (Init_5bb040 0x5bb040; its words 1.. are stack leftovers,
//     see below), its name (+0x11c) = "" , net state 2, last error
//     0x88770136, status text 0x90012.
//   - states 4..: the player vector (+0x50) = GetPlayers 0x5bbfe0(0) when
//     it differs (resize(0) 0x437fe0, assign 0x463ab0); the result
//     destroyed (vtable 0x6573d4, 0x462f10).
//   - otherwise (state < 3 or the error flag): the player vector emptied
//     (each non-null entry deleted through its slot 0 with 1, resize(0)
//     0x429a00, length 0).
//   With `selected`: a local vector V (0x462c70(10, 5), vtable 0x6573bc);
//   a copy D of the selected session (under the lock); try: V = GetPlayers
//   (&D) when it differs; catch (CDirectPlayException* e): hr = its
//   HRESULT, e deleted. Under the lock: the player vector emptied and = V;
//   with hr < 0 the reset (a second fresh description). D's name destroyed,
//   V destroyed (vtable 0x6573a8, 0x462eb0).
//   L destroyed (vtable 0x65739c; the empty hook 0x59f200, each of its
//   `filled` elements (0x60 bytes) 0x4639c0(0), its block deleted).
//
// Uninitialized stack data: the fresh descriptions' words 1..19 are left
// by Init_5bb040 as they were. The first one lies over the enumeration's
// description (words 4.. of it); ours keeps the same overlap in a zeroed
// frame area, the second one is zeros (known difference: the original
// copies its caller's leftovers into the selected session +0xd0..+0x11b).
// The allocator bytes of the descriptions' names are a register's top
// byte (Init_5bb040). Other exceptions than CDirectPlayException don't
// destroy L, V and D (no unwinding; known difference).

#include "game/call.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/ui/member_test_kit.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
struct SessionDescValue;  // the by-value DPSESSIONDESC2, game/framework/directx_netsession_game.cpp
::s3re::watcom::VectorBase* __fastcall DirectX_CDirectPlay_EnumSessions(
    void* self, void*, ::s3re::watcom::VectorBase* result, SessionDescValue desc,
    std::uint32_t flags);  // game/framework/directx_netsession_game.cpp
std::uint32_t __stdcall DirectX_ThrowIfDPFailed(std::int32_t hr,
                                                const char* where);  // game/graphics/directx_surface.cpp
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);        // game/framework/win32_locks.cpp
void* __fastcall CMenuSharedData_GetLock(::s3re::game::MenuSharedData*, void*);  // game/net/menu_shared_data.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);                 // game/framework/win32_locks.cpp
std::uint32_t __fastcall GetMemberDword18(void* self, void*);  // game/framework/win32_exception_copies.cpp
std::uint32_t __fastcall RunningSessionVector_Resize(std::uintptr_t self, void*,
                                                     std::uint32_t n);  // game/net/net_small.cpp
std::uint32_t __fastcall RunningSessionVector_Assign(std::uintptr_t self, void*,
                                                     std::uint32_t other);  // game/net/net_small.cpp
std::uint32_t __fastcall NetSession_Init_5bb040(void* self, void*);         // game/framework/framework_helpers.cpp
::s3re::watcom::VectorBase* __fastcall DirectX_CDirectPlay_GetPlayers(
    void* self, void*, ::s3re::watcom::VectorBase* result,
    const void* runningSession);  // game/framework/directx_netsession_game.cpp
std::uint32_t __fastcall MenuCNetThread_LeaveSession(
    std::uint32_t self, void*, std::uint32_t state,
    std::uint32_t setRequest);  // game/net/menu_net_thread_leave.cpp
std::uint32_t __fastcall CMenuSharedData_SetNetError(::s3re::game::MenuSharedData* self, void*,
                                                     std::int32_t code);  // game/net/menu_shared_data.cpp
void NoOp();                                                              // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall ElementVectorDestructor_463730(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall DwordVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                            const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t __fastcall VectorDestructor_462f10(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_462c70(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_462eb0(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_462cf0(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
}  // namespace s3re::watcom
namespace s3re::msvc6 {
std::uintptr_t __fastcall ScalarDeletingDestructor_4639c0(std::uintptr_t self, void*,
                                                          std::uint32_t flags);  // msvc6/deleting_destructors.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kSessionListCtor = 0x00462cf0;   // WCVectorBase<CRunningSession>(n, grow)
constexpr std::uintptr_t kGetLock = 0x004672d0;           // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;     // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;       // Win32::CLock::~CLock
constexpr std::uintptr_t kEnumSessions = 0x005bbd60;      // DirectX::CDirectPlay::EnumSessions(result*, desc, flags)
constexpr std::uintptr_t kSessionsResize = 0x00463bc0;    // RunningSessionVector_Resize(n)
constexpr std::uintptr_t kSessionsAssign = 0x00463b80;    // RunningSessionVector_Assign(other)
constexpr std::uintptr_t kSessionsDestroy = 0x00463730;   // ~WCBareVectorBase<CRunningSession>
constexpr std::uintptr_t kConcatLeft = 0x00408e50;        // string(const char* left, const string& right) (fastcall)
constexpr std::uintptr_t kHResultOf = 0x00613900;         // GetMemberDword18 (the exception's HRESULT)
constexpr std::uintptr_t kLeaveSession = 0x00461c00;      // Menus::CNetThread::LeaveSession(a, b)
constexpr std::uintptr_t kSetNetError = 0x00468200;       // CMenuSharedData::SetNetError(hr)
constexpr std::uintptr_t kFreshSessionDesc = 0x005bb040;  // NetSession::Init_5bb040
constexpr std::uintptr_t kGetPlayers = 0x005bbfe0;        // DirectX::CDirectPlay::GetPlayers(result*, session*)
constexpr std::uintptr_t kPtrResize437fe0 = 0x00437fe0;   // watcom::PtrVector::resize_437fe0(n)
constexpr std::uintptr_t kDwordVectorAssign = 0x00463ab0;  // DwordVector_Assign(other)
constexpr std::uintptr_t kVoidVectorDestroy = 0x00462f10;  // ~WCBareVectorBase<void*> 0x462f10
constexpr std::uintptr_t kPtrResize = 0x00429a00;         // watcom::PtrVector::resize(n)
constexpr std::uintptr_t kSortedVectorCtor = 0x00462c70;  // WCSortedVectorBase<void*>(n, grow)
constexpr std::uintptr_t kSortedVectorDestroy = 0x00462eb0;  // ~WCBareVectorBase<void*> 0x462eb0
constexpr std::uintptr_t kRunningSessionDelete = 0x004639c0;  // Menu_ScalarDeletingDestructor_4639c0(flags)
constexpr std::uintptr_t kEmptyHook = 0x0059f200;         // NoOp

constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrow = 5;
constexpr std::uint32_t kEnumFlags = 0x11;               // DPENUMSESSIONS_AVAILABLE | DPENUMSESSIONS_PASSWORDREQUIRED
constexpr std::uint32_t kSessionDescBytes = 0x50;        // DPSESSIONDESC2
constexpr std::uint32_t kRunningSessionBytes = 0x60;
constexpr std::int32_t kNoSessions = static_cast<std::int32_t>(0x88770136u);  // DPERR_NOSESSIONS
constexpr std::uint32_t kStatusSessionsListed = 0x90013;  // raw-ok: text id
constexpr std::uint32_t kStatusSessionLost = 0x90012;     // raw-ok: text id
constexpr std::uint32_t kSlotFind = 3;                    // the sorted list's find(key, start, &index)
constexpr std::uint32_t kSlotDescribe = 1;                // the exception's Describe(String* out)
constexpr const char* kDirectPlayExceptionName = ".PAVCDirectPlayException@DirectX@@";

#pragma pack(push, 1)
struct MenuNetThreadView {
    std::uint8_t unk000[0x44];
    std::uint32_t shared;     // +0x44 CMenuSharedData
    std::uint32_t session;    // +0x48 the CNetSession (its CDirectPlay part)
    std::uint8_t unk04c[0xe0 - 0x4c];
    String password;          // +0xe0
};
// DPSESSIONDESC2 as the original fills it.
struct SessionDesc {
    std::uint32_t size;          // +0x00
    std::uint32_t flags;
    std::uint32_t instance[4];   // +0x08 GUID
    std::uint32_t application[4];  // +0x18 GUID
    std::uint32_t max_players;
    std::uint32_t current_players;
    std::uint32_t name;
    std::uint32_t password;      // +0x34
    std::uint32_t reserved[2];
    std::uint32_t user[4];
};
// The description and its name (Init_5bb040 makes it).
struct RunningSessionDesc {
    std::uint8_t desc[kSessionDescBytes];
    String name;  // +0x50
};
struct VectorView {  // a Watcom vector object with its vtable
    VectorBase base;
};
#pragma pack(pop)
static_assert(offsetof(MenuNetThreadView, password) == 0xe0);
static_assert(offsetof(SessionDesc, application) == 0x18);
static_assert(offsetof(SessionDesc, password) == 0x34);
static_assert(sizeof(SessionDesc) == kSessionDescBytes);
static_assert(sizeof(RunningSessionDesc) == 0x60);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
struct DescValue {
    std::uint32_t words[20];
};
using EnumSessionsFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t result, DescValue desc,
                                                  std::uint32_t flags);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Call1(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(fn)(self, nullptr, a);
}
std::uint32_t Virtual(std::uint32_t object, std::uint32_t slot) {
    return reinterpret_cast<const std::uint32_t*>(
        static_cast<std::uintptr_t>(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(object))))[slot];
}
MenuSharedData* Shared(const MenuNetThreadView* thread) {
    return reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared));
}

// The shared data's lock for a scope (CLock on GetLock's object).
class SharedLock {
public:
    explicit SharedLock(const MenuNetThreadView* thread) {
        S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
            &lock_, nullptr,
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetLock, CMenuSharedData_GetLock)(
                reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr)))));
    }
    ~SharedLock() { S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock_, nullptr); }
    SharedLock(const SharedLock&) = delete;
    SharedLock& operator=(const SharedLock&) = delete;

private:
    std::uint32_t lock_ = 0;
};

int CatchDirectPlay(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCDirectPlayExceptionPointer, kDirectPlayExceptionName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

std::uint32_t HResultOf(void* caught) {
    return S3RE_CALL(kHResultOf, GetMemberDword18)(caught, nullptr);
}

// 0x4620a2: the first catch block's message (built, never logged).
void DropDescription(void* caught) {
    String described{};
    String message{};
    const auto* const text = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(
        reinterpret_cast<Member1>(Virtual(Word(caught), kSlotDescribe))(Word(caught), nullptr, Word(&described))));
    S3RE_CALL(kConcatLeft, msvc6::String_ConcatCharsLeft)(&message, texts::kNetCaughtDPlayException.c_str(), text);
    msvc6::String_Erase(&message, nullptr, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&message, nullptr, 1);
    msvc6::String_Erase(&described, nullptr, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&described, nullptr, 1);
}

// 0x461fe4..0x46209d: the enumeration (the try block); hr from the catch.
std::int32_t EnumerateSessions(const MenuNetThreadView* thread, SessionDesc* desc, VectorBase* list) {
    std::memset(desc, 0, sizeof(*desc));
    desc->size = kSessionDescBytes;
    std::memcpy(desc->application, &g_applicationGuid, sizeof(desc->application));
    desc->password = thread->password.ptr != nullptr ? Word(thread->password.ptr) : Word(g_stringNullBuffer.get());
    void* caught = nullptr;
    __try {
        VectorBase result{};
        DescValue value;
        std::memcpy(&value, desc, sizeof(value));
        const auto* const found = reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(
            S3RE_CALL_AS(kEnumSessions, DirectX_CDirectPlay_EnumSessions, EnumSessionsFn)(
                thread->session, nullptr, Word(&result), value, kEnumFlags)));
        if (found != list) {
            S3RE_CALL(kSessionsResize, RunningSessionVector_Resize)(Word(list), nullptr, 0);
            S3RE_CALL(kSessionsAssign, RunningSessionVector_Assign)(Word(list), nullptr, Word(found));
        }
        result.vtable = vtables::kWCSortedVectorBase_CRunningSession;
        S3RE_CALL(kSessionsDestroy, watcom::ElementVectorDestructor_463730)(
            reinterpret_cast<watcom::VectorBase*>(&result), nullptr);
        return 0;
    } __except (CatchDirectPlay(GetExceptionInformation()->ExceptionRecord, &caught)) {
        DropDescription(caught);
        const auto hr = static_cast<std::int32_t>(HResultOf(caught));
        msvc6::DeleteCaughtException(caught);
        return hr;
    }
}

// The reset to "no session selected" (0x462213 / 0x4624a5).
void ResetSelectedSession(MenuSharedData* shared, RunningSessionDesc* fresh) {
    S3RE_CALL(kFreshSessionDesc, NetSession_Init_5bb040)(fresh, nullptr);
    std::memcpy(shared->session, fresh->desc, sizeof(shared->session));
    msvc6::String_AssignSubstr(&shared->session_name, nullptr, &fresh->name, 0, msvc6::detail::Npos());
    msvc6::String_Erase(&fresh->name, nullptr, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&fresh->name, nullptr, 1);
    shared->net_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
    shared->last_error = kNoSessions;
    shared->status_text = kStatusSessionLost;
}

// The player vector (+0x50) emptied: entries deleted, block freed.
void ClearPlayers(MenuSharedData* shared) {
    VectorBase* const players = &shared->players;
    for (std::uint32_t i = 0; i < players->length; ++i) {
        const std::uint32_t entry = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(players->data))[i];
        if (entry != 0) {
            Call1(Virtual(entry, 0), entry, 1);
        }
    }
    S3RE_CALL(kPtrResize, watcom::PtrVector_Resize)(reinterpret_cast<watcom::PtrVector*>(players), nullptr, 0);
    players->length = 0;
}

// 0x46239a..0x4623fb: the selected session's players (the second try);
// hr from the catch.
void FetchSelectedPlayers(const MenuNetThreadView* thread, VectorBase* players, RunningSessionDesc* copy,
                          std::int32_t* hr) {
    void* caught = nullptr;
    __try {
        VectorBase result{};
        const auto* const found = reinterpret_cast<const VectorBase*>(
            static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetPlayers, DirectX_CDirectPlay_GetPlayers)(
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(thread->session)), nullptr,
                reinterpret_cast<watcom::VectorBase*>(&result), copy))));
        if (found != players) {
            S3RE_CALL(kPtrResize437fe0, watcom::PtrVector_ResizeClampLength)(
                reinterpret_cast<watcom::PtrVector*>(players), nullptr, 0);
            S3RE_CALL(kDwordVectorAssign, watcom::DwordVector_Assign)(
                reinterpret_cast<watcom::VectorBase*>(players), nullptr,
                reinterpret_cast<const watcom::VectorBase*>(found));
        }
        result.vtable = vtables::kWCSortedVectorBase_voidp;
        S3RE_CALL(kVoidVectorDestroy, watcom::VectorDestructor_462f10)(
            reinterpret_cast<watcom::VectorBase*>(&result), nullptr);
    } __except (CatchDirectPlay(GetExceptionInformation()->ExceptionRecord, &caught)) {
        *hr = static_cast<std::int32_t>(HResultOf(caught));
        msvc6::DeleteCaughtException(caught);
    }
}

// 0x46233b..0x46257d: the selected session's players.
void RefreshSelectedPlayers(const MenuNetThreadView* thread, std::int32_t hr, RunningSessionDesc* second) {
    VectorBase players{};
    S3RE_CALL(kSortedVectorCtor, watcom::VectorConstructor_462c70)(reinterpret_cast<watcom::VectorBase*>(&players),
                                                                   nullptr, kVectorCapacity, kVectorGrow);
    players.vtable = vtables::kWCPtrSortedVector_CPlayer;
    RunningSessionDesc copy;
    std::memset(&copy, 0, sizeof(copy));
    S3RE_CALL(kFreshSessionDesc, NetSession_Init_5bb040)(&copy, nullptr);
    {
        SharedLock lock(thread);
        std::memcpy(copy.desc, Shared(thread)->session, sizeof(copy.desc));
        msvc6::String_AssignSubstr(&copy.name, nullptr, &Shared(thread)->session_name, 0, msvc6::detail::Npos());
    }
    FetchSelectedPlayers(thread, &players, &copy, &hr);
    {
        SharedLock lock(thread);
        MenuSharedData* const shared = Shared(thread);
        ClearPlayers(shared);
        VectorBase* const target = &shared->players;
        if (target != &players) {
            if (S3RE_CALL(kPtrResize, watcom::PtrVector_Resize)(reinterpret_cast<watcom::PtrVector*>(target),
                                                                nullptr, 0) != 0 &&
                target->length > 0) {
                target->length = 0;
            }
            S3RE_CALL(kDwordVectorAssign, watcom::DwordVector_Assign)(
                reinterpret_cast<watcom::VectorBase*>(target), nullptr,
                reinterpret_cast<const watcom::VectorBase*>(&players));
        }
        if (hr < 0) {
            ResetSelectedSession(shared, second);
        }
    }
    msvc6::String_Erase(&copy.name, nullptr, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy.name, nullptr, 1);
    players.vtable = vtables::kWCVectorBase_voidp;
    S3RE_CALL(kSortedVectorDestroy, watcom::VectorDestructor_462eb0)(
        reinterpret_cast<watcom::VectorBase*>(&players), nullptr);
}

}  // namespace

using RefreshSessionListsFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
std::uint32_t __fastcall MenuCNetThread_RefreshSessionLists(std::uint32_t self, void* edx);

S3RE_HOOK(0x00461f60, MenuCNetThread_RefreshSessionLists, RefreshSessionListsFn,
          Original_MenuCNetThread_RefreshSessionLists, MenuCNetThread_RefreshSessionLists);

// Purpose: In the network game menu, refreshes the list of open sessions
// (games) and the players of the selected one for the dialogs, and falls
// back to "no session" when the selected game disappeared.
std::uint32_t __fastcall MenuCNetThread_RefreshSessionLists(std::uint32_t self, void*) {
    const auto* const thread = reinterpret_cast<const MenuNetThreadView*>(static_cast<std::uintptr_t>(self));
    // The frame area the original's first fresh description shares with
    // the enumeration's description (at +0x10); the second one apart.
    alignas(4) std::uint8_t frame[0x10 + kSessionDescBytes] = {};
    auto* const desc = reinterpret_cast<SessionDesc*>(frame + 0x10);
    auto* const first = reinterpret_cast<RunningSessionDesc*>(frame);
    RunningSessionDesc second;
    std::memset(&second, 0, sizeof(second));

    VectorBase list{};
    S3RE_CALL(kSessionListCtor, watcom::VectorConstructor_462cf0)(reinterpret_cast<watcom::VectorBase*>(&list),
                                                                  nullptr, kVectorCapacity, kVectorGrow);
    list.vtable = vtables::kWCValSortedVector_CRunningSession;
    std::int32_t hr = 0;
    bool enumerate = false;
    bool selected = false;
    {
        SharedLock lock(thread);
        const std::int32_t state = Shared(thread)->net_state;
        enumerate = state == static_cast<std::int32_t>(MenuNetState::kConnectionOpen) ||
                    state == static_cast<std::int32_t>(MenuNetState::kSessionSelected);
    }
    if (enumerate) {
        hr = EnumerateSessions(thread, desc, &list);
        SharedLock lock(thread);
        MenuSharedData* const shared = Shared(thread);
        shared->last_error = hr;
        shared->status_text = kStatusSessionsListed;
        if (hr < 0) {
            S3RE_CALL(kLeaveSession, MenuCNetThread_LeaveSession)(self, nullptr, 1, 1);
            S3RE_CALL(kSetNetError, CMenuSharedData_SetNetError)(
                reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr,
                static_cast<std::uint32_t>(hr));
        }
        VectorBase* const sessions = &Shared(thread)->sessions;
        if (sessions != &list) {
            S3RE_CALL(kSessionsResize, RunningSessionVector_Resize)(Word(sessions), nullptr, 0);
            S3RE_CALL(kSessionsAssign, RunningSessionVector_Assign)(Word(sessions), nullptr, Word(&list));
        }
    }
    {
        SharedLock lock(thread);
        MenuSharedData* const shared = Shared(thread);
        const std::int32_t state = shared->net_state;
        if (state >= static_cast<std::int32_t>(MenuNetState::kSessionSelected) && shared->error_flag == 0) {
            if (state == static_cast<std::int32_t>(MenuNetState::kSessionSelected)) {
                std::uint32_t index = 0;
                bool found = false;
                if (shared->sessions.length != 0) {
                    found = reinterpret_cast<Member3>(Virtual(Word(&shared->sessions), kSlotFind))(
                                Word(&shared->sessions), nullptr, Word(shared->session), 0, Word(&index)) != 0;
                }
                if (found) {
                    selected = true;
                    if (hr < 0) {
                        ResetSelectedSession(shared, first);
                    }
                } else {
                    hr = kNoSessions;
                    ResetSelectedSession(shared, first);
                }
            } else {
                VectorBase result{};
                const auto* const players = reinterpret_cast<const VectorBase*>(
                    static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetPlayers, DirectX_CDirectPlay_GetPlayers)(
                        reinterpret_cast<void*>(static_cast<std::uintptr_t>(thread->session)), nullptr,
                        reinterpret_cast<watcom::VectorBase*>(&result), 0))));
                VectorBase* const target = &shared->players;
                if (target != players) {
                    S3RE_CALL(kPtrResize437fe0, watcom::PtrVector_ResizeClampLength)(
                        reinterpret_cast<watcom::PtrVector*>(target), nullptr, 0);
                    S3RE_CALL(kDwordVectorAssign, watcom::DwordVector_Assign)(
                        reinterpret_cast<watcom::VectorBase*>(target), nullptr,
                        reinterpret_cast<const watcom::VectorBase*>(players));
                }
                result.vtable = vtables::kWCSortedVectorBase_voidp;
                S3RE_CALL(kVoidVectorDestroy, watcom::VectorDestructor_462f10)(
                    reinterpret_cast<watcom::VectorBase*>(&result), nullptr);
            }
        } else {
            ClearPlayers(shared);
        }
    }
    if (selected) {
        RefreshSelectedPlayers(thread, hr, &second);
    }
    // L destroyed (0x46257d).
    list.vtable = vtables::kWCBareVectorBase_CRunningSession;
    if (list.data != 0) {
        S3RE_CALL_AS(kEmptyHook, NoOp, Member0)(Word(&list), nullptr);
        for (std::int32_t i = 0; i < list.filled; ++i) {
            S3RE_CALL(kRunningSessionDelete, msvc6::ScalarDeletingDestructor_4639c0)(
                list.data + static_cast<std::uint32_t>(i) * kRunningSessionBytes, nullptr, 0);
        }
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(list.data)));
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kShared = 0x2000;       // the CMenuSharedData (0x2dc bytes)
constexpr std::size_t kPasswordText = 0x2400;
constexpr std::size_t kPointerBlock = 0x2700;
constexpr std::size_t kObjects = 0x2800;      // objects with the fake vtable (8 bytes each)
constexpr std::size_t kListBlock = 0x2900;    // the local session list's elements (0x60 each)
constexpr std::uintptr_t kThrowIfDPFailed = 0x005bb890;  // DirectX::ThrowIfDPFailed(hr, where) stdcall
constexpr std::uint32_t kFindId = kit::kVirtual3Id + 4 * kSlotFind;

using ThrowFn = std::uint32_t(__stdcall*)(std::uint32_t hr, const char* where);

// What the callees do in this case (chosen by Setup, the same for both runs).
struct CaseChoices {
    std::uint32_t list_filled = 0;  // the local session list's elements (0: no block)
    bool enum_throws = false;
    bool players_throws = false;
    std::uint32_t hr = 0;
    std::uint32_t find_salt = 0;
};
CaseChoices g_case;

std::uint32_t Mix(std::uint32_t h, std::uint32_t v) { return (h ^ v) * 0x9e3779b1u + (h >> 13); }

// The vector constructors (10, 5): the stack vector's fields made
// deterministic (the local session list gets a block of `list_filled`).
void FillVector(std::uint32_t self, std::uint32_t capacity, std::uint32_t grow, bool withBlock) {
    auto* const v = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(self));
    std::memset(v, 0, sizeof(*v));
    v->capacity = capacity;
    v->grow = grow;
    if (withBlock && g_case.list_filled != 0) {
        v->data = static_cast<std::uint32_t>(kit::Current().base + kListBlock);
        v->filled = static_cast<std::int32_t>(g_case.list_filled);
        v->length = g_case.list_filled;
    }
}
std::uint32_t __fastcall ListCtorStub(std::uint32_t self, void*, std::uint32_t capacity, std::uint32_t grow) {
    const std::uint32_t args[2] = {capacity, grow};
    kit::Record(static_cast<std::uint32_t>(kSessionListCtor), self, args, 2, false);
    FillVector(self, capacity, grow, true);
    return self;
}
std::uint32_t __fastcall PlayerVectorCtorStub(std::uint32_t self, void*, std::uint32_t capacity, std::uint32_t grow) {
    const std::uint32_t args[2] = {capacity, grow};
    kit::Record(static_cast<std::uint32_t>(kSortedVectorCtor), self, args, 2, false);
    FillVector(self, capacity, grow, false);
    return self;
}
[[noreturn]] void Throw() {
    S3RE_CALL_AS(kThrowIfDPFailed, DirectX_ThrowIfDPFailed, ThrowFn)(g_case.hr,
                                                                     texts::kNetCaughtDPlayException.c_str());
    std::abort();
}
// EnumSessions(result, desc by value, flags): the description hashed (its
// password pointer normalized), the result made; throws when chosen.
std::uint32_t __fastcall EnumStub(std::uint32_t self, void*, std::uint32_t result, DescValue desc, std::uint32_t flags) {
    std::uint32_t h = 0;
    for (int i = 0; i < 20; ++i) {
        h = Mix(h, i == 13 ? kit::Normalize(desc.words[i]) : desc.words[i]);
    }
    const std::uint32_t args[4] = {result, flags, h, desc.words[13] == Word(g_stringNullBuffer.get()) ? 1u : 0u};
    kit::Record(static_cast<std::uint32_t>(kEnumSessions), self, args, 4, false);
    if (g_case.enum_throws) {
        Throw();
    }
    FillVector(result, 3, 4, false);
    return result;
}
// GetPlayers(result, session): some of the session's words, its name length.
std::uint32_t __fastcall GetPlayersStub(std::uint32_t self, void*, std::uint32_t result, std::uint32_t session) {
    std::uint32_t args[6] = {result, session, 0, 0, 0, 0};
    if (session != 0) {
        const auto* const d = reinterpret_cast<const RunningSessionDesc*>(static_cast<std::uintptr_t>(session));
        // Words 0, 4, 5 (after a reset in the same call, words 1..3 are the
        // original's stack leftovers).
        std::memcpy(&args[2], d->desc, 4);
        std::memcpy(&args[3], d->desc + 16, 8);
        args[5] = d->name.len;
    }
    kit::Record(static_cast<std::uint32_t>(kGetPlayers), self, args, 6, false);
    if (session != 0 && g_case.players_throws) {
        Throw();
    }
    FillVector(result, 5, 6, false);
    return result;
}
// operator delete: blocks in the buffer recorded; the heap blocks of the
// caught exceptions (and their messages) are left alone (a few bytes leak
// per case in the test).
std::uint32_t __cdecl DeleteStub(std::uint32_t block) {
    if (block - kit::Current().base < kit::kBytes) {
        const std::uint32_t args[1] = {block};
        kit::Record(static_cast<std::uint32_t>(msvc6::kOperatorDelete), 0, args, 1, false);
    }
    return 0;
}
// The sorted list's find: not found one time in three.
std::uint32_t FindEffect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t h = Mix(call.callee, g_case.find_salt);
    for (std::uint32_t i = 0; i < call.count; ++i) {
        h = Mix(h, call.args[i]);
    }
    if (call.callee == kFindId) {
        return h % 3 == 0 ? 0 : h;
    }
    return h;
}

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kThis + 0x44, kShared);
    kit::Put(b, kThis + 0x48, r.Next32());
    // The password (+0xe0): text or none.
    kit::Put(b, kThis + 0xe4, 0);
    if (r.Chance(1, 2)) {
        kit::Link(b, kThis + 0xe4, kPasswordText + 1);
        b[kPasswordText + 1 + r.Below(12)] = 0;
    }
    static constexpr std::int32_t kStates[] = {0, 1, 2, 2, 3, 3, 3, 3, 4, 5, 6};
    kit::Put(b, kShared + 0x08, static_cast<std::uint32_t>(kStates[r.Below(11)]));
    b[kShared + 0x70] = r.Chance(1, 5) ? static_cast<std::uint8_t>(1 + r.Below(255)) : 0;
    kit::FakeObject3(b, kShared + 0x34);
    kit::Put(b, kShared + 0x34 + 0x14, r.Chance(1, 4) ? 0 : 1 + r.Below(5));
    kit::Put(b, kShared + 0x78, 0x90000);
    // The session name (+0x11c): empty, no text.
    kit::Put(b, kShared + 0x120, 0);
    kit::Put(b, kShared + 0x124, 0);
    kit::Put(b, kShared + 0x128, 0);
    const std::size_t pointers = kShared + 0x50;
    kit::Link(b, pointers + 8, kPointerBlock);
    kit::Put(b, pointers + 0x14, r.Below(9));
    for (std::uint32_t i = 0; i < 8; ++i) {
        if (r.Chance(1, 4)) {
            kit::Put(b, kPointerBlock + 4 * i, 0);
        } else {
            kit::FakeObject(b, kObjects + 8 * i);
            kit::Link(b, kPointerBlock + 4 * i, kObjects + 8 * i);
        }
    }
    g_case.list_filled = r.Chance(1, 3) ? 0 : 1 + r.Below(4);
    g_case.enum_throws = r.Chance(1, 4);
    g_case.players_throws = r.Chance(1, 3);
    g_case.hr = 0x88770000u | r.Below(0x10000);
    g_case.find_salt = r.Next32();
}

// The reset copies a fresh description whose words 1.. are stack leftovers
// in the original (ours: as documented); not compared.
void MaskLeftovers(std::uintptr_t base) {
    auto* const shared = reinterpret_cast<MenuSharedData*>(base + kShared);
    if (shared->status_text == kStatusSessionLost) {
        std::memset(shared->session + 4, 0, sizeof(shared->session) - 4);
    }
}

int CompareAll(test::Context& ctx, RefreshSessionListsFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kGetLock, 0>()
        .ThisOut<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .ThisOut<kSessionsResize, 1>()
        .ThisOut<kSessionsAssign, 1>()
        .This<kSessionsDestroy, 0>()
        .This<kLeaveSession, 2>()
        .This<kSetNetError, 1>()
        .ThisOut<kPtrResize437fe0, 1>()
        .ThisOut<kDwordVectorAssign, 1>()
        .This<kVoidVectorDestroy, 0>()
        .This<kPtrResize, 1>()
        .This<kSortedVectorDestroy, 0>()
        .This<kRunningSessionDelete, 1>();
    test::ScopedJump deleteBlock(msvc6::kOperatorDelete, reinterpret_cast<const void*>(&DeleteStub));
    test::ScopedJump listCtor(kSessionListCtor, reinterpret_cast<const void*>(&ListCtorStub));
    test::ScopedJump playersCtor(kSortedVectorCtor, reinterpret_cast<const void*>(&PlayerVectorCtorStub));
    test::ScopedJump enumSessions(kEnumSessions, reinterpret_cast<const void*>(&EnumStub));
    test::ScopedJump getPlayers(kGetPlayers, reinterpret_cast<const void*>(&GetPlayersStub));
    kit::Compare(
        ctx, "RefreshSessionLists", cases, Setup,
        [&](std::uintptr_t base, test::Rng&) {
            const std::uint32_t eax =
                Original_MenuCNetThread_RefreshSessionLists(static_cast<std::uint32_t>(base + kThis), nullptr);
            MaskLeftovers(base);
            return eax;
        },
        [&](std::uintptr_t base, test::Rng&) {
            const std::uint32_t eax = ours(static_cast<std::uint32_t>(base + kThis), nullptr);
            MaskLeftovers(base);
            return eax;
        },
        /*eaxMask=*/0, &FindEffect);
    return ctx.failures() - before;
}

// Wrong: the status text after the enumeration is not set.
std::uint32_t __fastcall WrongStatus(std::uint32_t self, void* edx) {
    const auto* const thread = reinterpret_cast<const MenuNetThreadView*>(static_cast<std::uintptr_t>(self));
    const std::uint32_t result = MenuCNetThread_RefreshSessionLists(self, edx);
    if (Shared(thread)->status_text == kStatusSessionsListed) {
        Shared(thread)->status_text = 0x90000;
    }
    return result;
}

}  // namespace

S3RE_TEST(MenuNetThreadSessions_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &MenuCNetThread_RefreshSessionLists, 2000), 0);
}

S3RE_TEST(MenuNetThreadSessions_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongStatus, 2000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

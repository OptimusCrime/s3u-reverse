// Menus::CNetThread members that refresh or send lists, and a text getter of
// the FTP transfer object (Dirk\MenuNetThread.cpp, wip/neta-r17). thiscall;
// the thread's fields in menu_net_thread.cpp (+0x44 the CMenuSharedData,
// layout in net/menu_shared_layout.h; +0x48 the CNetSession).
//
// Menus::CNetThread::RefreshConnectionShortcuts (0x00460120) () ret 0:
//   under the shared data's lock (GetLock 0x4672d0, CLock 0x60da00 /
//   0x60da20): net state = kIdle; the session's connection list fetched
//   into a local WCValOrderedVector<CConnectionShortcut> (0x46fca0, hidden
//   result; EAX = the vector to copy from); unless that is the shared
//   list (+0x18) itself, the inlined operator=: bare resize 0x463c10(0)
//   (on success a non-zero length set to 0), +4, filled and capacity
//   copied, a block of capacity * 0x40 bytes when the capacity is
//   positive (signed; operator new failing: filled = capacity = 0, then
//   the library's empty error hook 0x59f200, left out), the filled
//   elements copy-constructed (0x5ba5f0; each destination null-checked,
//   filled and the source block re-read), grow copied, length copied when
//   there is a block, else 0. Then the local destroyed (vtable 0x657364;
//   with a block: the empty hook (left out), each filled element's slot 0
//   with 0, the block freed; the root vtable 0x655438), last error 0,
//   status text 0x90010, ~CLock. EAX: ~CLock's.
// Menus::CNetThread::SendTypedKeys (0x00462650; was Menu_sub_462650) ()
//   ret 0: a local WCValOrderedVector<unsigned short> (bare constructor
//   0x462df0(10), grow 5, length 0, vtable 0x657410); under
//   CMenuSharedData::Lock / Unlock (0x467290 / 0x4672b0) the net state and
//   the local player id (GameSettings::LocalPlayerId 0x434cb0); when the
//   state is kJoin or kCreate and the id is not -1: under the lock again,
//   the player's setup (PlayerSetupById 0x435390) gives up its typed keys
//   (TakeTypedKeys 0x49f9d0 into a second local), the local assigned from
//   them unless it is the same vector (bare resize 0x463d30(0), on success
//   a non-zero length set to 0; assign 0x463a10), the second local
//   destroyed (vtable 0x657404, the empty hook left out, its block freed);
//   after the unlock, a non-empty local is sent through the session
//   (CNetSession::SendTypedKeys 0x471ed0). The local destroyed the same way. EAX: operator
//   delete's, or 0 without a block.
// Menu_FtpResponseText (0x004653f0; was Menu_sub_4653f0) (string* result)
//   ret 4: the FTP transfer object's string at +0x94 copied into result
//   (allocator byte: the low byte of `result`; the inlined
//   string(const string&): emptied, then assign(x, 0, npos)). Its caller
//   (Lobby_sub_43d1e0) reads it after the status 0x80072ee3
//   (ERROR_INTERNET_EXTENDED_ERROR), so probably the server's response
//   text. EAX = result.
// Menus::CNetThread::ResetSessions (0x00461a20; was Menu_sub_461a20)
//   (state) ret 4: under the shared data's lock: net state = state, the
//   session list (+0x34) resized to 0 (0x463510) and its length 0, the
//   pointer vector +0x50 emptied (each non-null pointer deleted through its
//   slot 0 with 1; the block freed; data, capacity and length 0, filled 0
//   unless it was negative), +0x74 = 0, last error 0, status text 0x90010;
//   the chosen session (+0xcc) reset from a local CRunningSession made by
//   NetSession::Init_5bb040 (its first 0x50 bytes copied, the string at
//   +0x11c assigned from the local's (0x401d60, assign(x, 0, npos))); the
//   local's string, empty after Init, destroyed inline (nothing to do: no
//   buffer). EAX: ~CLock's.
//   Known difference (uninitialized stack data, docs/reimplementation_notes.md):
//   Init sets only the local's dword +0 and its string, so the original
//   copies 0x4c bytes of its own stack (+4..+0x4f) into the chosen
//   session; ours copies zeros. The menus read the chosen session only
//   after SelectSession 0x460420 overwrites it, so the bytes are never used.
//
// Known difference (as in menu_net_thread_requests.cpp): when a callee
// throws, the original's EH frames destroy the local vectors; ours don't
// (their blocks stay allocated). Only on fatal-error paths.

#include "game/call.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct UShortVectorBase;
std::uint32_t __fastcall ConnectionShortcutVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                             std::uint32_t n);  // watcom/vector_copies.cpp
UShortVectorBase* __fastcall WCBareVectorBase_UShort_Construct(UShortVectorBase* self, void*,
                                                               std::uint32_t n);  // watcom/ushort_vector.cpp
std::uint32_t __fastcall UShortVectorBareResize(::s3re::watcom::VectorBase* self, void*,
                                                std::uint32_t n);  // watcom/vector_insert.cpp
std::uint32_t __fastcall UShortVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                             const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t __fastcall RunningSessionVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                         std::uint32_t n);  // watcom/running_session_vector.cpp
}  // namespace s3re::watcom
namespace s3re::game {
void* __fastcall DirectX_CConnectionShortcut_CopyConstruct(
    void* self, void*,
    const ::s3re::game::framework::CConnectionShortcut* other);            // game/framework/directx_netsession.cpp
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);  // game/framework/win32_locks.cpp
void* __fastcall CMenuSharedData_GetLock(::s3re::game::MenuSharedData*, void*);  // game/net/menu_shared_data.cpp
::s3re::watcom::VectorBase* __fastcall CNetSession_GetUsableConnections(
    std::uint32_t self, void*, ::s3re::watcom::VectorBase* result);  // game/net/net_session_connections.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);     // game/framework/win32_locks.cpp
std::uint32_t __fastcall CMenuSharedData_Lock(::s3re::game::MenuSharedData*,
                                              void*);  // game/net/menu_shared_data.cpp
std::uint32_t __fastcall GameSettings_LocalPlayerId(::s3re::game::GameSettings* self,
                                                    void*);  // game/ui/game_settings_access.cpp
std::uint32_t __fastcall CMenuSharedData_Unlock(::s3re::game::MenuSharedData*,
                                                void*);  // game/net/menu_shared_data.cpp
::s3re::game::DirkPlayer* __fastcall GameSettings_PlayerSetupById(
    ::s3re::game::GameSettings* self, void*, std::uint32_t id);  // game/ui/game_settings_players.cpp
::s3re::watcom::VectorBase* __fastcall DirkPlayer_TakeTypedKeys(
    std::uintptr_t self, void*, ::s3re::watcom::VectorBase* result);  // game/net/net_player_setup_chat.cpp
std::uint32_t __fastcall CNetSession_SendTypedKeys(
    std::uintptr_t self, void*, const ::s3re::watcom::VectorBase* keys);  // game/net/net_session_send_keys.cpp
std::uint32_t __fastcall NetSession_Init_5bb040(void* self, void*);       // game/framework/framework_helpers.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kGetLock = 0x004672d0;          // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;    // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;      // Win32::CLock::~CLock
constexpr std::uintptr_t kSharedLock = 0x00467290;       // CMenuSharedData::Lock
constexpr std::uintptr_t kSharedUnlock = 0x004672b0;     // CMenuSharedData::Unlock
constexpr std::uintptr_t kGetConnections = 0x0046fca0;   // Net_sub_46fca0 (result vector*)
constexpr std::uintptr_t kShortcutResize = 0x00463c10;   // WCBareVectorBase<CConnectionShortcut>::resize
constexpr std::uintptr_t kShortcutCopy = 0x005ba5f0;     // CConnectionShortcut(const CConnectionShortcut&)
constexpr std::uintptr_t kKeysConstruct = 0x00462df0;    // WCBareVectorBase<unsigned short>(capacity)
constexpr std::uintptr_t kKeysResize = 0x00463d30;       // WCBareVectorBase<unsigned short>::resize
constexpr std::uintptr_t kKeysAssign = 0x00463a10;       // WCValOrderedVector<unsigned short>::Assign
constexpr std::uintptr_t kLocalPlayerId = 0x00434cb0;    // GameSettings::LocalPlayerId
constexpr std::uintptr_t kPlayerSetupById = 0x00435390;  // GameSettings::PlayerSetupById
constexpr std::uintptr_t kTakeTypedKeys = 0x0049f9d0;    // Dirk::CPlayer::TakeTypedKeys
constexpr std::uintptr_t kSendKeys = 0x00471ed0;         // CNetSession::SendTypedKeys (ours)
constexpr std::uintptr_t kSessionsResize = 0x00463510;   // WCBareVectorBase<CRunningSession>::resize
constexpr std::uintptr_t kSessionInit = 0x005bb040;      // NetSession::Init_5bb040 (CRunningSession)
constexpr std::uintptr_t kStringAssign = 0x00401d60;     // std::string::assign(x, pos, n)

const std::uint32_t kShortcutListVtable = vtables::kWCBareVectorBase_CConnectionShortcut;  // its destructor's
const std::uint32_t kKeysVtable = vtables::kWCValOrderedVector_ushort;
const std::uint32_t kKeysDestroyVtable = vtables::kWCBareVectorBase_ushort;  // its destructor's vtable
const std::uint32_t kWCExceptVtable = vtables::kWCExcept;                     // the root class
constexpr std::uint32_t kShortcutBytes = 0x40;
constexpr std::uint32_t kKeysCapacity = 10;
constexpr std::uint32_t kKeysGrow = 5;
constexpr std::int32_t kNoPlayer = -1;
constexpr std::uint32_t kStatusConnectionsRefreshed = 0x90010;  // raw-ok: text id
constexpr std::uint32_t kFtpTextOffset = 0x94;                  // the FTP transfer object's string
constexpr std::uint32_t kSessionCopyBytes = 0x50;               // a CRunningSession before its string
constexpr std::uint32_t kStatusSessionsReset = 0x90010;         // raw-ok: text id

// DirectX::CRunningSession (0x60 bytes; its string at +0x50).
struct RunningSession {
    std::uint8_t bytes[kSessionCopyBytes];
    String name;
};
static_assert(sizeof(RunningSession) == 0x60);

struct MenuNetThreadView {
    std::uint8_t unk000[0x44];
    std::uint32_t shared;   // +0x44 the CMenuSharedData
    std::uint32_t session;  // +0x48 the CNetSession
};
static_assert(offsetof(MenuNetThreadView, session) == 0x48);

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

// The inlined WCValOrderedVector<CConnectionShortcut>::operator= into the
// shared list (0x460180..0x46023d).
void AssignShortcuts(VectorBase* to, const VectorBase* from) {
    if (S3RE_CALL(kShortcutResize, watcom::ConnectionShortcutVector_BareResize)(
            reinterpret_cast<watcom::VectorBase*>(to), nullptr, 0) != 0 &&
        to->length != 0) {
        to->length = 0;
    }
    to->unk04 = from->unk04;
    to->filled = from->filled;
    to->capacity = from->capacity;
    if (static_cast<std::int32_t>(to->capacity) > 0) {
        to->data = Word(msvc6::GameOperatorNew(to->capacity * kShortcutBytes));
        if (to->data != 0) {
            for (std::int32_t i = 0; i < to->filled; ++i) {
                const std::uint32_t offset = static_cast<std::uint32_t>(i) * kShortcutBytes;
                if (to->data + offset != 0) {
                    S3RE_CALL(kShortcutCopy, DirectX_CConnectionShortcut_CopyConstruct)(
                        reinterpret_cast<void*>(static_cast<std::uintptr_t>(to->data + offset)), nullptr,
                        reinterpret_cast<const framework::CConnectionShortcut*>(
                            static_cast<std::uintptr_t>(from->data + offset)));
                }
            }
        } else {
            to->filled = 0;
            to->capacity = 0;  // (then the library's empty error hook 0x59f200)
        }
    } else {
        to->data = 0;
    }
    to->grow = from->grow;
    to->length = to->data != 0 ? from->length : 0;
}

// The local list's destructor (0x46023d..0x46029b): each filled element's
// slot 0 with 0, then the block.
void DestroyShortcutList(VectorBase* list) {
    list->vtable = kShortcutListVtable;
    if (list->data != 0) {
        for (std::int32_t i = 0; i < list->filled; ++i) {
            const std::uint32_t element = list->data + static_cast<std::uint32_t>(i) * kShortcutBytes;
            const std::uint32_t vtable = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(element));
            Call1(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(vtable)), element, 0);
        }
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(list->data)));
    }
    list->vtable = kWCExceptVtable;
}

// The pointer vector +0x50 emptied (0x461a77..0x461abd): each non-null
// pointer deleted (slot 0 with 1), then the block.
void ClearPointers(VectorBase* pointers) {
    for (std::uint32_t i = 0; i < pointers->length; ++i) {
        const std::uint32_t object =
            reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(pointers->data))[i];
        if (object != 0) {
            const std::uint32_t vtable = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(object));
            Call1(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(vtable)), object, 1);
        }
    }
    const std::int32_t filled = pointers->filled >= 0 ? 0 : pointers->filled;
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(pointers->data)));
    pointers->filled = filled;
    pointers->data = 0;
    pointers->capacity = 0;
    pointers->length = 0;
}

// ~WCValOrderedVector<unsigned short> as inlined: the block freed. EAX:
// operator delete's, or 0 without a block.
std::uint32_t DestroyKeys(VectorBase* keys) {
    keys->vtable = kKeysDestroyVtable;
    if (keys->data == 0) {
        return 0;
    }
    return msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(keys->data)));
}

}  // namespace

std::uint32_t __fastcall MenuCNetThread_RefreshConnectionShortcuts(std::uint32_t self, void* edx);
std::uint32_t __fastcall MenuCNetThread_SendTypedKeys(std::uint32_t self, void* edx);
std::uint32_t __fastcall MenuCNetThread_ResetSessions(std::uint32_t self, void* edx, std::uint32_t state);
String* __fastcall Menu_FtpResponseText(std::uintptr_t self, void* edx, String* result);

using RefreshFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using ResetFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t state);
using TextFn = String*(__fastcall*)(std::uintptr_t self, void* edx, String* result);

S3RE_HOOK(0x00460120, MenuCNetThread_RefreshConnectionShortcuts, RefreshFn,
          Original_MenuCNetThread_RefreshConnectionShortcuts, MenuCNetThread_RefreshConnectionShortcuts);
S3RE_HOOK(0x00462650, MenuCNetThread_SendTypedKeys, RefreshFn, Original_MenuCNetThread_SendTypedKeys,
          MenuCNetThread_SendTypedKeys);
S3RE_HOOK(0x00461a20, MenuCNetThread_ResetSessions, ResetFn, Original_MenuCNetThread_ResetSessions,
          MenuCNetThread_ResetSessions);
S3RE_HOOK(0x004653f0, Menu_FtpResponseText, TextFn, Original_Menu_FtpResponseText, Menu_FtpResponseText);

// Purpose: Fetches the list of available connections (DirectPlay service
// providers) for the multiplayer menu and stores it in the shared menu data.
std::uint32_t __fastcall MenuCNetThread_RefreshConnectionShortcuts(std::uint32_t self, void*) {
    const auto* const thread = reinterpret_cast<const MenuNetThreadView*>(static_cast<std::uintptr_t>(self));
    std::uint32_t lock = 0;  // Win32::CLock (one dword)
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
        &lock, nullptr,
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetLock, CMenuSharedData_GetLock)(
            reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr)))));
    __try {
        Shared(thread)->net_state = static_cast<std::int32_t>(MenuNetState::kIdle);
        VectorBase list;  // filled by the callee
        const auto* const from = reinterpret_cast<const VectorBase*>(
            static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetConnections, CNetSession_GetUsableConnections)(
                thread->session, nullptr, reinterpret_cast<watcom::VectorBase*>(&list)))));
        VectorBase* const to = &Shared(thread)->shortcuts;
        if (to != from) {
            AssignShortcuts(to, from);
        }
        DestroyShortcutList(&list);
        Shared(thread)->last_error = 0;
        Shared(thread)->status_text = kStatusConnectionsRefreshed;
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 0
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
        }
    }
    return S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
}

// Purpose: While joining or hosting a network game, sends the keys the
// local player typed (in the game setup's chat) through the net session.
std::uint32_t __fastcall MenuCNetThread_SendTypedKeys(std::uint32_t self, void*) {
    const auto* const thread = reinterpret_cast<const MenuNetThreadView*>(static_cast<std::uintptr_t>(self));
    VectorBase keys;
    S3RE_CALL(kKeysConstruct, watcom::WCBareVectorBase_UShort_Construct)(
        reinterpret_cast<watcom::UShortVectorBase*>(&keys), nullptr, kKeysCapacity);
    keys.grow = kKeysGrow;
    keys.length = 0;
    keys.vtable = kKeysVtable;
    S3RE_CALL(kSharedLock, CMenuSharedData_Lock)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr);
    const auto state = static_cast<MenuNetState>(Shared(thread)->net_state);
    const auto player = static_cast<std::int32_t>(S3RE_CALL(kLocalPlayerId, GameSettings_LocalPlayerId)(
        reinterpret_cast<GameSettings*>(
            static_cast<std::uintptr_t>(static_cast<std::uint32_t>(g_gameSettings.address()))),
        nullptr));
    S3RE_CALL(kSharedUnlock, CMenuSharedData_Unlock)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr);
    if ((state == MenuNetState::kJoin || state == MenuNetState::kCreate) && player != kNoPlayer) {
        S3RE_CALL(kSharedLock, CMenuSharedData_Lock)(
            reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr);
        VectorBase typed;  // filled by TakeTypedKeys
        const std::uint32_t setup = Word(S3RE_CALL(kPlayerSetupById, GameSettings_PlayerSetupById)(
            reinterpret_cast<GameSettings*>(
                static_cast<std::uintptr_t>(static_cast<std::uint32_t>(g_gameSettings.address()))),
            nullptr, static_cast<std::uint32_t>(player)));
        const std::uint32_t from = Word(S3RE_CALL(kTakeTypedKeys, DirkPlayer_TakeTypedKeys)(
            setup, nullptr, reinterpret_cast<watcom::VectorBase*>(&typed)));
        if (Word(&keys) != from) {
            if (S3RE_CALL(kKeysResize, watcom::UShortVectorBareResize)(
                    reinterpret_cast<watcom::VectorBase*>(&keys), nullptr, 0) != 0 &&
                keys.length != 0) {
                keys.length = 0;
            }
            S3RE_CALL(kKeysAssign, watcom::UShortVector_Assign)(
                reinterpret_cast<watcom::VectorBase*>(&keys), nullptr,
                reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(from)));
        }
        DestroyKeys(&typed);
        S3RE_CALL(kSharedUnlock, CMenuSharedData_Unlock)(
            reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr);
        if (keys.length != 0) {
            S3RE_CALL(kSendKeys, CNetSession_SendTypedKeys)(thread->session, nullptr,
                                                            reinterpret_cast<const watcom::VectorBase*>(&keys));
        }
    }
    return DestroyKeys(&keys);
}

// Purpose: Moves the multiplayer menu's net state to `state` and forgets
// the listed sessions and the chosen one (used by the menu net thread's step
// when a connection or session is closed or fails).
std::uint32_t __fastcall MenuCNetThread_ResetSessions(std::uint32_t self, void*, std::uint32_t state) {
    const auto* const thread = reinterpret_cast<const MenuNetThreadView*>(static_cast<std::uintptr_t>(self));
    std::uint32_t lock = 0;
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
        &lock, nullptr,
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetLock, CMenuSharedData_GetLock)(
            reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr)))));
    __try {
        Shared(thread)->net_state = static_cast<std::int32_t>(state);
        S3RE_CALL(kSessionsResize, watcom::RunningSessionVector_BareResize)(
            reinterpret_cast<watcom::VectorBase*>(&Shared(thread)->sessions), nullptr, 0);
        Shared(thread)->sessions.length = 0;
        ClearPointers(&Shared(thread)->players);
        Shared(thread)->unk074 = 0;
        Shared(thread)->last_error = 0;
        Shared(thread)->status_text = kStatusSessionsReset;
        RunningSession empty{};  // the bytes Init leaves alone: 0 (see the header)
        S3RE_CALL(kSessionInit, NetSession_Init_5bb040)(&empty, nullptr);
        MenuSharedData* const shared = Shared(thread);
        std::memcpy(shared->session, empty.bytes, kSessionCopyBytes);
        S3RE_CALL(kStringAssign, msvc6::String_AssignSubstr)(
            reinterpret_cast<msvc6::String*>(&shared->session_name), nullptr,
            reinterpret_cast<const msvc6::String*>(&empty.name), 0, msvc6::detail::Npos());
        // 0x461b12..0x461bd3: the local's string destroyed inline; Init left it
        // without a buffer, so only its fields are zeroed (a local).
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 0
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
        }
    }
    return S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
}

// Purpose: A copy of the FTP transfer's text, probably the server's last
// response (read when the transfer failed with an extended error).
String* __fastcall Menu_FtpResponseText(std::uintptr_t self, void*, String* result) {
    const auto* const text = reinterpret_cast<const String*>(self + kFtpTextOffset);
    result->allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(result));
    result->ptr = nullptr;
    result->len = 0;
    result->res = 0;
    msvc6::String_AssignSubstr(result, nullptr, text, 0, msvc6::detail::Npos());
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kShared = 0x2000;       // the CMenuSharedData (0x2dc bytes)
constexpr std::size_t kListBlock = 0x2400;    // the fetched list's block (up to 8 shortcuts)
constexpr std::size_t kNewBlock = 0x2800;     // operator new's block (up to 8 shortcuts)
constexpr std::size_t kSetup = 0x3100;        // the player setup PlayerSetupById returns

// Per-case choices of the callees' results (set by Setup, read by Effect).
struct Choices {
    bool newFails;
    std::uint32_t resizeResult;
    std::int32_t player;
    VectorBase list;  // what the connection fetch or TakeTypedKeys writes
};
Choices g_choices;

VectorBase RandomList(test::Rng& r, std::uintptr_t block) {
    VectorBase v;
    r.Fill(&v, sizeof(v));
    const std::int32_t capacity = r.Chance(1, 8) ? r.Range(-3, 0) : r.Range(1, 8);
    v.capacity = static_cast<std::uint32_t>(capacity);
    v.filled = r.Chance(1, 8) ? r.Range(-2, -1) : r.Range(0, capacity > 0 ? capacity : 3);
    v.data = r.Chance(1, 8) ? 0 : static_cast<std::uint32_t>(block);
    v.length = r.Chance(1, 4) ? 0 : r.Below(9);
    return v;
}

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kThis + 0x44, kShared);
    kit::Put(b, kThis + 0x48, r.Next32());
    static const std::int32_t kStates[] = {0, 1, 2, 3, 4, 5, 6, 4, 5};
    kit::Put(b, kShared + 8, static_cast<std::uint32_t>(kStates[r.Below(9)]));
    for (std::uint32_t i = 0; i < 8; ++i) {
        kit::FakeObject(b, kListBlock + kShortcutBytes * i);
    }
    g_choices.newFails = r.Chance(1, 8);
    g_choices.resizeResult = r.Chance(1, 4) ? 0 : r.Next32() | 1;
    g_choices.player = r.Chance(1, 5) ? kNoPlayer : r.Range(0, 19);
    g_choices.list = RandomList(r, reinterpret_cast<std::uintptr_t>(b) + kListBlock);
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    const std::uintptr_t base = kit::Current().base;
    switch (call.callee) {
        case msvc6::kOperatorNew:
            return g_choices.newFails ? 0 : static_cast<std::uint32_t>(base + kNewBlock);
        case kShortcutResize:
        case kKeysResize:
            return g_choices.resizeResult;
        case kGetConnections:
        case kTakeTypedKeys:
            std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(raw[0])), &g_choices.list, sizeof(VectorBase));
            return raw[0];
        case kLocalPlayerId:
            return static_cast<std::uint32_t>(g_choices.player);
        case kPlayerSetupById:
            return static_cast<std::uint32_t>(base + kSetup);
        default:
            return 0x5a5a0000u ^ call.callee;
    }
}

struct Functions {
    RefreshFn refresh = &MenuCNetThread_RefreshConnectionShortcuts;
    RefreshFn send = &MenuCNetThread_SendTypedKeys;
    ResetFn reset = &MenuCNetThread_ResetSessions;
};

// The pointer vector (+0x50) for ResetSessions: a block of 8 pointers,
// some null, the others objects with the fake vtable.
constexpr std::size_t kPointerBlock = 0x3000;
constexpr std::size_t kObjects = 0x3200;
void SetupPointers(test::Rng& r, std::uint8_t* b) {
    Setup(r, b);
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

// The 0x4c bytes of the chosen session the original fills from its own
// uninitialized stack (see the header): cleared after each run.
std::uint32_t MaskSession(std::uintptr_t base, std::uint32_t eax) {
    std::memset(reinterpret_cast<void*>(base + kShared + offsetof(MenuSharedData, session) + 4), 0,
                kSessionCopyBytes - 4);
    return eax;
}

int CompareAll(test::Context& ctx, const Functions& f, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kGetLock, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kSharedLock, 0>()
        .This<kSharedUnlock, 0>()
        .ThisOut<kGetConnections, 1>()
        .This<kShortcutResize, 1>()
        .This<kShortcutCopy, 1>()
        .This<kKeysResize, 1>()
        .This<kKeysAssign, 1>()
        .This<kLocalPlayerId, 0>()
        .This<kPlayerSetupById, 1>()
        .ThisOut<kTakeTypedKeys, 1>()
        .This<kSendKeys, 1>()
        .This<kSessionsResize, 1>()
        .ThisOut<kStringAssign, 3>()  // its source: the local, padding bytes 0x51..0x53 uninitialized
        .Cdecl<msvc6::kOperatorNew, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    kit::Compare(
        ctx, "RefreshConnectionShortcuts", cases, Setup,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_MenuCNetThread_RefreshConnectionShortcuts(static_cast<std::uint32_t>(base + kThis), nullptr);
        },
        [&](std::uintptr_t base, test::Rng&) { return f.refresh(static_cast<std::uint32_t>(base + kThis), nullptr); },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "SendTypedKeys", cases, Setup,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_MenuCNetThread_SendTypedKeys(static_cast<std::uint32_t>(base + kThis), nullptr);
        },
        [&](std::uintptr_t base, test::Rng&) { return f.send(static_cast<std::uint32_t>(base + kThis), nullptr); },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "ResetSessions", cases, SetupPointers,
        [&](std::uintptr_t base, test::Rng& r) {
            return MaskSession(base, Original_MenuCNetThread_ResetSessions(static_cast<std::uint32_t>(base + kThis),
                                                                          nullptr, r.Below(7)));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return MaskSession(base, f.reset(static_cast<std::uint32_t>(base + kThis), nullptr, r.Below(7)));
        });
    return ctx.failures() - before;
}

// The FTP text: the object's string at +0x94 (no buffer, an unshared,
// shared, nearly saturated (0xfd), 0xfe or frozen buffer), the result a
// random-filled string or the member itself; compared: EAX, the result's
// fields (pointer relative to the object's storage, or the text of a new
// buffer), the count byte and text of the member's buffer.
struct FtpObject {
    std::uint8_t bytes[kFtpTextOffset];
    String text;
};

int CompareText(test::Context& ctx, TextFn ours, int cases) {
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& r = ctx.rng();
        FtpObject objects[2];
        char storage[2][80];
        String results[2];
        r.Fill(&objects[0], sizeof(FtpObject));
        r.Fill(&results[0], sizeof(String));
        std::memset(storage[0], 0, sizeof(storage[0]));
        const bool hasBuffer = !r.Chance(1, 6);
        const std::uint32_t length = r.Below(60);
        static const std::uint8_t kCounts[] = {0, 1, 5, 0xfd, 0xfe, 0xff};
        storage[0][0] = static_cast<char>(kCounts[r.Below(6)]);
        for (std::uint32_t k = 0; k < length; ++k) {
            storage[0][1 + k] = static_cast<char>(1 + r.Below(255));
        }
        objects[0].text.len = hasBuffer ? length : 0;
        objects[0].text.res = hasBuffer ? length + r.Below(10) : 0;
        const bool self = r.Chance(1, 8);
        objects[1] = objects[0];
        results[1] = results[0];
        std::memcpy(storage[1], storage[0], sizeof(storage[0]));
        String* returned[2];
        for (int side = 0; side < 2; ++side) {
            objects[side].text.ptr = hasBuffer ? storage[side] + 1 : nullptr;
            String* result = self ? &objects[side].text : &results[side];
            const std::uintptr_t object = reinterpret_cast<std::uintptr_t>(&objects[side]);
            returned[side] = side == 0 ? Original_Menu_FtpResponseText(object, nullptr, result)
                                       : ours(object, nullptr, result);
        }
        bool same = S3RE_EXPECT(returned[0] == (self ? &objects[0].text : &results[0]));
        same &= S3RE_EXPECT(returned[1] == (self ? &objects[1].text : &results[1]));
        same &= S3RE_EXPECT_MEM_EQ(storage[0], storage[1], sizeof(storage[0]));
        same &= S3RE_EXPECT_MEM_EQ(objects[0].bytes, objects[1].bytes, sizeof(objects[0].bytes));
        for (int which = 0; which < 2 && same; ++which) {
            String& a = which == 0 ? objects[0].text : results[0];
            String& b = which == 0 ? objects[1].text : results[1];
            const bool wasResult = (which == 0) == self;
            if (which == 1 && self) {  // the result argument untouched
                same &= S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(String));
                break;
            }
            if (wasResult) {  // the allocator byte: the low byte of the result's address
                same &= S3RE_EXPECT_EQ(static_cast<std::uint8_t>(a.allocator - static_cast<std::uint8_t>(Word(&a))),
                                       static_cast<std::uint8_t>(b.allocator - static_cast<std::uint8_t>(Word(&b))));
            } else {
                same &= S3RE_EXPECT_EQ(a.allocator, b.allocator);
            }
            same &= S3RE_EXPECT_EQ(a.len, b.len);
            same &= S3RE_EXPECT_EQ(a.res, b.res);
            const bool inStorageA = a.ptr != nullptr && a.ptr >= storage[0] && a.ptr < storage[0] + 80;
            const bool inStorageB = b.ptr != nullptr && b.ptr >= storage[1] && b.ptr < storage[1] + 80;
            same &= S3RE_EXPECT_EQ(inStorageA, inStorageB);
            same &= S3RE_EXPECT_EQ(a.ptr == nullptr, b.ptr == nullptr);
            if (same && inStorageA) {
                same &= S3RE_EXPECT_EQ(a.ptr - storage[0], b.ptr - storage[1]);
            } else if (same && a.ptr != nullptr) {
                same &= S3RE_EXPECT_MEM_EQ(a.ptr - 1, b.ptr - 1, a.len + 2);
            }
        }
        // Free the new buffers (never the storage).
        for (int side = 0; side < 2; ++side) {
            for (String* s : {&objects[side].text, &results[side]}) {
                if (s->ptr != nullptr && !(s->ptr >= storage[side] && s->ptr < storage[side] + 80) &&
                    !(self && s == &results[side])) {
                    msvc6::GameOperatorDelete(s->ptr - 1);
                    s->ptr = nullptr;
                }
            }
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  FTP text case %d", i);
            ++failures;
        }
    }
    return failures;
}

// Wrong: a negative capacity of the fetched list gets a block.
std::uint32_t __fastcall WrongRefresh(std::uint32_t self, void*) {
    const auto* const thread = reinterpret_cast<const MenuNetThreadView*>(static_cast<std::uintptr_t>(self));
    std::uint32_t lock = 0;
    Call1(kLockConstruct, Word(&lock), Call0(kGetLock, thread->shared));
    Shared(thread)->net_state = static_cast<std::int32_t>(MenuNetState::kIdle);
    VectorBase list;
    const auto* const from =
        reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(Call1(kGetConnections, thread->session, Word(&list))));
    VectorBase* const to = &Shared(thread)->shortcuts;
    VectorBase copy = *from;
    if (static_cast<std::int32_t>(copy.capacity) < 0) {
        copy.capacity = 1;
    }
    AssignShortcuts(to, &copy);
    DestroyShortcutList(&list);
    Shared(thread)->last_error = 0;
    Shared(thread)->status_text = kStatusConnectionsRefreshed;
    return Call0(kLockDestroy, Word(&lock));
}

// Wrong: the keys are sent in the create state only.
std::uint32_t __fastcall WrongSend(std::uint32_t self, void* edx) {
    const auto* const thread = reinterpret_cast<const MenuNetThreadView*>(static_cast<std::uintptr_t>(self));
    if (Shared(thread)->net_state == static_cast<std::int32_t>(MenuNetState::kJoin)) {
        Shared(thread)->net_state = 0;
        const std::uint32_t result = MenuCNetThread_SendTypedKeys(self, edx);
        Shared(thread)->net_state = static_cast<std::int32_t>(MenuNetState::kJoin);
        return result;
    }
    return MenuCNetThread_SendTypedKeys(self, edx);
}

// Wrong: +0x74 left alone.
std::uint32_t __fastcall WrongReset(std::uint32_t self, void* edx, std::uint32_t state) {
    const auto* const thread = reinterpret_cast<const MenuNetThreadView*>(static_cast<std::uintptr_t>(self));
    const std::uint32_t old = Shared(thread)->unk074;
    const std::uint32_t result = MenuCNetThread_ResetSessions(self, edx, state);
    Shared(thread)->unk074 = old;
    return result;
}

// Wrong: the allocator byte 0.
String* __fastcall WrongText(std::uintptr_t self, void* edx, String* result) {
    Menu_FtpResponseText(self, edx, result);
    result->allocator = 0;
    return result;
}

}  // namespace

S3RE_TEST(MenuNetThreadLists_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, Functions{}, 3000), 0);
    S3RE_EXPECT_EQ(CompareText(ctx, &Menu_FtpResponseText, 3000), 0);
}

S3RE_TEST(MenuNetThreadLists_ComparisonDetectsWrongImplementation) {
    Functions a;
    a.refresh = &WrongRefresh;
    Functions b;
    b.send = &WrongSend;
    Functions c;
    c.reset = &WrongReset;
    for (const Functions& wrong : {a, b, c}) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        S3RE_EXPECT(CompareAll(probe, wrong, 3000) > 0);
    }
    test::Context probe(ctx.name(), 2, /*quiet=*/true);
    S3RE_EXPECT(CompareText(probe, &WrongText, 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

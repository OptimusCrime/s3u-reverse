// The small members of CMenuSharedData (Dirk\MenuShared.cpp, wip/console-r13;
// layout in game/net/menu_shared_layout.h). All thiscall on the shared data
// unless said otherwise. "The settings lock" is the critical section at the
// start of g_gameSettings (0x7a7a18), which ReturnThis 0x5b6c20 hands back.
//
// CMenuSharedData::GetLock (0x004672d0): -> the settings lock (ECX unused).
// CMenuSharedData::Lock (0x00467290) / Unlock (0x004672b0): enter / leave the
//   settings lock (Win32::CCriticalSection::Enter 0x60d670 / Leave 0x60d680;
//   EAX: theirs). ECX unused.
// CMenuSharedData::IsRequestSuperseded (0x004682d0): -> 1 when the net
//   thread works on a request (+0x10 != -1) other than the current one
//   (+0x10 != +0xc), else 0.
// CMenuSharedData::BeginNetOperation (0x00468270) / EndNetOperation
//   (0x004682a0): (bool keep) ret 4: under Lock / Unlock, busy (+0x14) = 1
//   / 0 and, unless keep (its low byte), the request being processed
//   (+0x10) = the requested one (+0xc) / -1.
// CMenuSharedData::SetNetError (0x00468200): (code) ret 4: under Lock /
//   Unlock: superseded = IsRequestSuperseded (through its address);
//   DebugLog "NET: Error buffered %i selected %i" (+0x10, +0xc); status
//   text (+0x78) = 0x90010, net state (+8) = 1; unless superseded the
//   requested state = 1, error flag (+0x70) = 1 and last error (+0x6c) =
//   code (the original tests the online flag +0x15c, but both of its
//   branches do the same); then +0x10 = +0xc. EAX: Unlock's.
// CMenuSharedData::RequestLeaveSession (0x004672e0): holding the settings
//   lock (Win32::CLock): the requested state = 0 when online (+0x15c), else
//   2 when the session description's GUID (Net_sub_5bb200 on +0xcc: its +8
//   part, or GUID_NULL when its +0 is 0) is GUID_NULL, else 3; DebugLog
//   "NET: Buffered %i New %i" (+0x10, +0xc).
// CMenuSharedData::DisconnectFromLobby (0x00467890): holding the lock (from
//   GetLock): the lobby client (+0x160) disconnected (Lobby_sub_5dd380),
//   online = 0, the lobby group (+0x168) reset (Lobby_sub_5dadf0).
// CMenuSharedData::UnlinkFromLobbyGame (0x004681d0): +0x15d = 1, then the
//   lobby manager (+0x164) gets Lobby_sub_454c20(GameSettings::
//   TeamLayoutKind 0x436b90 on g_gameSettings). EAX: that call's.
// WCValOrderedVector<DirectX::CConnectionShortcut>::IndexCheck (0x004684c0):
//   the shared IndexCheck (watcom::CheckedIndex) with the bare vector's
//   resize Menu_sub_463c10 (0x40-byte elements).
// WCValOrderedVector<DirectX::CConnectionShortcut>::resize (0x004685b0): (n)
//   ret 4: the bare resize 0x463c10(n); when it succeeds, a length above n
//   (unsigned) is clamped to n. EAX: the bare resize's.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/critical_section.h"
#include "game/framework/directx_drawer.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Win32_CCriticalSection_Enter(void* self, void*);  // game/framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CCriticalSection_Leave(void* self, void*);  // game/framework/win32_locks.cpp
const void* __fastcall DirectX_CRunningSession_GetInstance(void* self,
                                                           void*);  // game/framework/directx_netsession.cpp
std::uint32_t __fastcall LobbyClient_CLobbyClient_Logout(void* self, void*);  // game/net/lobby_client.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Clear(void* self, void*);         // game/net/lobby_group.cpp
std::uint32_t __fastcall GameSettings_TeamLayoutKind(::s3re::game::GameSettings* self,
                                                     void*);  // game/ui/game_settings_counts.cpp
}  // namespace s3re::game
namespace s3re::game::ui {
std::uint32_t __fastcall CLobbyManager_UnlinkGameGroups(std::uintptr_t self, void*,
                                                        std::uint32_t);  // game/ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui
namespace s3re::watcom {
std::uint32_t __fastcall ConnectionShortcutVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                             std::uint32_t n);  // watcom/vector_copies.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uintptr_t kReturnThis = 0x005b6c20;             // ReturnThis (ours): the settings lock
constexpr std::uintptr_t kSectionEnter = 0x0060d670;           // Win32::CCriticalSection::Enter (ours)
constexpr std::uintptr_t kSectionLeave = 0x0060d680;           // Win32::CCriticalSection::Leave (ours)
constexpr std::uintptr_t kGetLock = 0x004672d0;                // CMenuSharedData::GetLock (ours)
constexpr std::uintptr_t kLock = 0x00467290;                   // CMenuSharedData::Lock (ours)
constexpr std::uintptr_t kUnlock = 0x004672b0;                 // CMenuSharedData::Unlock (ours)
constexpr std::uintptr_t kIsRequestSuperseded = 0x004682d0;    // CMenuSharedData::IsRequestSuperseded (ours)
constexpr std::uintptr_t kSessionGuid = 0x005bb200;            // Net_sub_5bb200 (network code)
constexpr std::uintptr_t kLobbyClientDisconnect = 0x005dd380;  // Lobby_sub_5dd380 (network code)
constexpr std::uintptr_t kLobbyGroupReset = 0x005dadf0;        // Lobby_sub_5dadf0 (network code)
constexpr std::uintptr_t kTeamLayoutKind = 0x00436b90;         // GameSettings::TeamLayoutKind (ours)
constexpr std::uintptr_t kLobbyUnlink = 0x00454c20;            // Lobby_sub_454c20 (network code)
constexpr std::uintptr_t kShortcutBareResize = 0x00463c10;     // WCBareVectorBase<CConnectionShortcut>::resize

constexpr std::int32_t kNoRequest = -1;
constexpr std::uint32_t kStatusTextNetError = 0x90010;  // a text id, not an offset (raw-ok)

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);

std::uintptr_t Address(const void* p) {
    return reinterpret_cast<std::uintptr_t>(p);
}



// The settings lock, as the original asks for it (ReturnThis on g_gameSettings).
void* SettingsLock() {
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(S3RE_CALL(kReturnThis, ReturnThis)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(&g_gameSettings))), nullptr)))));
}

}  // namespace

// Purpose: The critical section that guards the menus' shared data.
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*) {
    return SettingsLock();
}

// Purpose: Locks the menus' shared data.
std::uint32_t __fastcall CMenuSharedData_Lock(MenuSharedData*, void*) {
    return S3RE_CALL(kSectionEnter, Win32_CCriticalSection_Enter)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(SettingsLock()))), nullptr);
}

// Purpose: Unlocks the menus' shared data.
std::uint32_t __fastcall CMenuSharedData_Unlock(MenuSharedData*, void*) {
    return S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(SettingsLock()))), nullptr);
}

// Purpose: Tells whether the net thread is still busy with an older request
// than the one the menus asked for last.
std::uint32_t __fastcall CMenuSharedData_IsRequestSuperseded(const MenuSharedData* self, void*) {
    const std::int32_t processing = self->processing_request;
    return processing != kNoRequest && processing != self->requested_state ? 1 : 0;
}

// Purpose: The net thread marks itself busy before a blocking network call
// (and takes over the current request).
std::uint32_t __fastcall CMenuSharedData_BeginNetOperation(MenuSharedData* self, void*, std::uint32_t keep) {
    S3RE_CALL(kLock, CMenuSharedData_Lock)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(Address(self))), nullptr);
    self->busy = 1;
    if (static_cast<std::uint8_t>(keep) == 0) {
        self->processing_request = self->requested_state;
    }
    return S3RE_CALL(kUnlock, CMenuSharedData_Unlock)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(Address(self))), nullptr);
}

// Purpose: The net thread marks itself idle after a blocking network call.
std::uint32_t __fastcall CMenuSharedData_EndNetOperation(MenuSharedData* self, void*, std::uint32_t keep) {
    S3RE_CALL(kLock, CMenuSharedData_Lock)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(Address(self))), nullptr);
    self->busy = 0;
    if (static_cast<std::uint8_t>(keep) == 0) {
        self->processing_request = kNoRequest;
    }
    return S3RE_CALL(kUnlock, CMenuSharedData_Unlock)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(Address(self))), nullptr);
}

// Purpose: The net thread reports a failed network operation to the menus
// (unless the menus have already asked for something newer).
std::uint32_t __fastcall CMenuSharedData_SetNetError(MenuSharedData* self, void*, std::int32_t code) {
    S3RE_CALL(kLock, CMenuSharedData_Lock)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(Address(self))), nullptr);
    const bool superseded =
        static_cast<std::uint8_t>(S3RE_CALL(kIsRequestSuperseded, CMenuSharedData_IsRequestSuperseded)(
            reinterpret_cast<const MenuSharedData*>(static_cast<std::uintptr_t>(Address(self))), nullptr)) != 0;
    GameDebugLog(texts::kNetErrorBufferedSelected, self->processing_request, self->requested_state);
    self->status_text = kStatusTextNetError;
    self->net_state = static_cast<std::int32_t>(MenuNetState::kIdle);
    if (!superseded) {
        self->requested_state = static_cast<std::int32_t>(MenuNetState::kIdle);
        self->error_flag = 1;
        self->last_error = code;
    }
    self->processing_request = self->requested_state;
    return S3RE_CALL(kUnlock, CMenuSharedData_Unlock)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(Address(self))), nullptr);
}

// Purpose: The menus ask the net thread to leave the current session: go
// offline in the lobby, else back to the open connection or the session list.
void __fastcall CMenuSharedData_RequestLeaveSession(MenuSharedData* self, void*) {
    GameLock lock(SettingsLock());
    if (self->online != 0) {
        self->requested_state = static_cast<std::int32_t>(MenuNetState::kNone);
    } else {
        const auto* guid =
            reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(static_cast<std::uint32_t>(
                reinterpret_cast<std::uintptr_t>(S3RE_CALL(kSessionGuid, DirectX_CRunningSession_GetInstance)(
                    reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(self->session))), nullptr)))));
        const bool noSession = std::memcmp(guid, &g_guidNull, sizeof(std::uint32_t[4])) == 0;
        self->requested_state = static_cast<std::int32_t>(noSession ? MenuNetState::kConnectionOpen
                                                                    : MenuNetState::kSessionSelected);
    }
    GameDebugLog(texts::kNetBufferedNew, self->processing_request, self->requested_state);
}

// Purpose: Logs off from the online lobby.
void __fastcall CMenuSharedData_DisconnectFromLobby(MenuSharedData* self, void*) {
    GameLock lock(reinterpret_cast<void*>(static_cast<std::uintptr_t>(
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(S3RE_CALL(kGetLock, CMenuSharedData_GetLock)(
            reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(Address(self))), nullptr))))));
    S3RE_CALL(kLobbyClientDisconnect, LobbyClient_CLobbyClient_Logout)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self->lobby_client)), nullptr);
    self->online = 0;
    S3RE_CALL(kLobbyGroupReset, LobbyClient_CGroup_Clear)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(self->lobby_group))), nullptr);
}

// Purpose: Tells the lobby that this game has left its lobby entry (so the
// shared data's destructor doesn't log off).
std::uint32_t __fastcall CMenuSharedData_UnlinkFromLobbyGame(MenuSharedData* self, void*) {
    self->unlinked = 1;
    const std::uint32_t kind = S3RE_CALL(kTeamLayoutKind, GameSettings_TeamLayoutKind)(
        reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Address(&g_gameSettings))), nullptr);
    return S3RE_CALL(kLobbyUnlink, game::ui::CLobbyManager_UnlinkGameGroups)(self->lobby_manager, nullptr, kind);
}

// Purpose: The checked index of the connection-shortcut vector's operator[].
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_IndexCheck(watcom::VectorBase* self, void*,
                                                                          std::int32_t index) {
    return watcom::CheckedIndex(self, index, [self] {
        return S3RE_CALL(kShortcutBareResize, watcom::ConnectionShortcutVector_BareResize)(
            reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(Address(self))), nullptr, 1);
    });
}

// Purpose: Reallocates the connection-shortcut vector to n entries.
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_resize(watcom::VectorBase* self, void*,
                                                                      std::uint32_t n) {
    const std::uint32_t result = S3RE_CALL(kShortcutBareResize, watcom::ConnectionShortcutVector_BareResize)(
        reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(Address(self))), nullptr, n);
    if (result != 0 && self->length > n) {
        self->length = n;
    }
    return result;
}

using GetLockFn = void*(__fastcall*)(MenuSharedData* self, void* edx);
using LockFn = std::uint32_t(__fastcall*)(MenuSharedData* self, void* edx);
using SupersededFn = std::uint32_t(__fastcall*)(const MenuSharedData* self, void* edx);
using KeepFn = std::uint32_t(__fastcall*)(MenuSharedData* self, void* edx, std::uint32_t keep);
using SetErrorFn = std::uint32_t(__fastcall*)(MenuSharedData* self, void* edx, std::int32_t code);
using VoidFn = void(__fastcall*)(MenuSharedData* self, void* edx);
using UnlinkFn = std::uint32_t(__fastcall*)(MenuSharedData* self, void* edx);
using IndexCheckFn = std::uint32_t(__fastcall*)(watcom::VectorBase* self, void* edx, std::int32_t index);
using ResizeFn = std::uint32_t(__fastcall*)(watcom::VectorBase* self, void* edx, std::uint32_t n);
S3RE_HOOK(0x004672d0, CMenuSharedData_GetLock, GetLockFn, Original_CMenuSharedData_GetLock, CMenuSharedData_GetLock);
S3RE_HOOK(0x00467290, CMenuSharedData_Lock, LockFn, Original_CMenuSharedData_Lock, CMenuSharedData_Lock);
S3RE_HOOK(0x004672b0, CMenuSharedData_Unlock, LockFn, Original_CMenuSharedData_Unlock, CMenuSharedData_Unlock);
S3RE_HOOK(0x004682d0, CMenuSharedData_IsRequestSuperseded, SupersededFn, Original_CMenuSharedData_IsRequestSuperseded,
          CMenuSharedData_IsRequestSuperseded);
S3RE_HOOK(0x00468270, CMenuSharedData_BeginNetOperation, KeepFn, Original_CMenuSharedData_BeginNetOperation,
          CMenuSharedData_BeginNetOperation);
S3RE_HOOK(0x004682a0, CMenuSharedData_EndNetOperation, KeepFn, Original_CMenuSharedData_EndNetOperation,
          CMenuSharedData_EndNetOperation);
S3RE_HOOK(0x00468200, CMenuSharedData_SetNetError, SetErrorFn, Original_CMenuSharedData_SetNetError,
          CMenuSharedData_SetNetError);
S3RE_HOOK(0x004672e0, CMenuSharedData_RequestLeaveSession, VoidFn, Original_CMenuSharedData_RequestLeaveSession,
          CMenuSharedData_RequestLeaveSession);
S3RE_HOOK(0x00467890, CMenuSharedData_DisconnectFromLobby, VoidFn, Original_CMenuSharedData_DisconnectFromLobby,
          CMenuSharedData_DisconnectFromLobby);
S3RE_HOOK(0x004681d0, CMenuSharedData_UnlinkFromLobbyGame, UnlinkFn, Original_CMenuSharedData_UnlinkFromLobbyGame,
          CMenuSharedData_UnlinkFromLobbyGame);
S3RE_HOOK(0x004684c0, WCValOrderedVector_CConnectionShortcut_IndexCheck, IndexCheckFn,
          Original_WCValOrderedVector_CConnectionShortcut_IndexCheck, WCValOrderedVector_CConnectionShortcut_IndexCheck);
S3RE_HOOK(0x004685b0, WCValOrderedVector_CConnectionShortcut_resize, ResizeFn,
          Original_WCValOrderedVector_CConnectionShortcut_resize, WCValOrderedVector_CConnectionShortcut_resize);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the shared data at kThis in a random
// buffer (the state fields small, the vector's vtable the kit's fake one);
// the critical-section members, CLock, IsRequestSuperseded (in SetNetError),
// GetLock (in DisconnectFromLobby), Lock / Unlock (in the members that call
// them), the network callees and DebugLog are recording stubs. Compared:
// EAX, the calls in order, the whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uint32_t kDebugLog = 0x00428720;
constexpr std::uint32_t kLockConstruct = 0x0060da00;  // Win32::CLock::CLock
constexpr std::uint32_t kLockDestroy = 0x0060da20;    // Win32::CLock::~CLock
constexpr std::size_t kGuid = 0x3000;                 // what the stubbed Net_sub_5bb200 returns

MenuSharedData* Shared(std::uintptr_t base) {
    return reinterpret_cast<MenuSharedData*>(base + kThis);
}

void SharedSetup(test::Rng& r, std::uint8_t* b) {
    auto* shared = reinterpret_cast<MenuSharedData*>(b + kThis);
    shared->requested_state = r.Range(0, 6);
    shared->processing_request = r.Chance(1, 3) ? kNoRequest : r.Chance(1, 3) ? shared->requested_state : r.Range(0, 6);
    shared->online = static_cast<std::uint8_t>(r.Chance(1, 2) ? 0 : r.Range(1, 255));
    // The GUID the session stub returns: GUID_NULL in about half of the cases.
    if (r.Chance(1, 2)) {
        std::memset(b + kGuid, 0, 16);
    } else {
        std::memset(b + kGuid, 0, 16);
        b[kGuid + r.Below(16)] = static_cast<std::uint8_t>(r.Range(1, 255));
    }
    // The connection-shortcut vector with the fake vtable (slot 1 records).
    kit::Link(b, kThis + 0x18, kit::kVtable);
    kit::Put(b, kThis + 0x18 + 0x0c, r.Chance(1, 3) ? 0 : r.Below(8));
    kit::Put(b, kThis + 0x18 + 0x14, r.Chance(1, 3) ? 0 : r.Chance(1, 8) ? r.Next32() : r.Below(8));
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    hash ^= call.self;
    if (call.callee == kSessionGuid) {
        return static_cast<std::uint32_t>(kit::Current().base + kGuid);
    }
    if (call.callee == kIsRequestSuperseded || call.callee == kShortcutBareResize) {
        return hash % 3 == 0 ? 0 : (hash % 3 == 1 ? 1 : (hash & 0xff00) | 1);
    }
    if (call.callee == kReturnThis) {
        return call.self;
    }
    return hash ^ (hash >> 9);
}

struct Members {
    GetLockFn getLock = &CMenuSharedData_GetLock;
    LockFn lock = &CMenuSharedData_Lock;
    LockFn unlock = &CMenuSharedData_Unlock;
    SupersededFn superseded = &CMenuSharedData_IsRequestSuperseded;
    KeepFn begin = &CMenuSharedData_BeginNetOperation;
    KeepFn end = &CMenuSharedData_EndNetOperation;
    SetErrorFn setError = &CMenuSharedData_SetNetError;
    VoidFn leave = &CMenuSharedData_RequestLeaveSession;
    VoidFn disconnect = &CMenuSharedData_DisconnectFromLobby;
    UnlinkFn unlink = &CMenuSharedData_UnlinkFromLobbyGame;
    IndexCheckFn indexCheck = &WCValOrderedVector_CConnectionShortcut_IndexCheck;
    ResizeFn resize = &WCValOrderedVector_CConnectionShortcut_resize;
};

std::uint32_t AnyKeep(test::Rng& r) {
    return r.Chance(1, 2) ? 0 : (r.Chance(1, 2) ? 1 : r.Next32());
}

std::int32_t SmallSigned(test::Rng& r) {
    return r.Chance(1, 8) ? static_cast<std::int32_t>(r.Next32()) : r.Range(-2, 9);
}

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    const Members original{reinterpret_cast<GetLockFn>(Original_CMenuSharedData_GetLock),
                           Original_CMenuSharedData_Lock,
                           Original_CMenuSharedData_Unlock,
                           Original_CMenuSharedData_IsRequestSuperseded,
                           Original_CMenuSharedData_BeginNetOperation,
                           Original_CMenuSharedData_EndNetOperation,
                           Original_CMenuSharedData_SetNetError,
                           Original_CMenuSharedData_RequestLeaveSession,
                           Original_CMenuSharedData_DisconnectFromLobby,
                           Original_CMenuSharedData_UnlinkFromLobbyGame,
                           Original_WCValOrderedVector_CConnectionShortcut_IndexCheck,
                           Original_WCValOrderedVector_CConnectionShortcut_resize};
    // The leaves: the lock members with the critical section and ReturnThis stubbed.
    {
        kit::Stubs stubs;
        stubs.This<kReturnThis, 0>().This<kSectionEnter, 0>().This<kSectionLeave, 0>();
        kit::Compare(
            ctx, "GetLock", cases, SharedSetup,
            [&](std::uintptr_t base, test::Rng&) {
                return static_cast<std::uint32_t>(Address(original.getLock(Shared(base), nullptr)));
            },
            [&](std::uintptr_t base, test::Rng&) {
                return static_cast<std::uint32_t>(Address(ours.getLock(Shared(base), nullptr)));
            },
            0xffffffffu, &Effect);
        kit::Compare(
            ctx, "Lock", cases, SharedSetup,
            [&](std::uintptr_t base, test::Rng&) { return original.lock(Shared(base), nullptr); },
            [&](std::uintptr_t base, test::Rng&) { return ours.lock(Shared(base), nullptr); }, 0xffffffffu, &Effect);
        kit::Compare(
            ctx, "Unlock", cases, SharedSetup,
            [&](std::uintptr_t base, test::Rng&) { return original.unlock(Shared(base), nullptr); },
            [&](std::uintptr_t base, test::Rng&) { return ours.unlock(Shared(base), nullptr); }, 0xffffffffu,
            &Effect);
        kit::Compare(
            ctx, "IsRequestSuperseded", cases, SharedSetup,
            [&](std::uintptr_t base, test::Rng&) { return original.superseded(Shared(base), nullptr); },
            [&](std::uintptr_t base, test::Rng&) { return ours.superseded(Shared(base), nullptr); }, 0xffffffffu,
            &Effect);
    }
    // The members built on them: their callees stubbed.
    kit::Stubs stubs;
    stubs.This<kLock, 0>()
        .This<kUnlock, 0>()
        .This<kGetLock, 0>()
        .This<kIsRequestSuperseded, 0>()
        .This<kReturnThis, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kSessionGuid, 0>()
        .This<kLobbyClientDisconnect, 0>()
        .This<kLobbyGroupReset, 0>()
        .This<kTeamLayoutKind, 0>()
        .This<kLobbyUnlink, 1>()
        .This<kShortcutBareResize, 1>()
        .Cdecl<kDebugLog, 3>();
    kit::Compare(
        ctx, "BeginNetOperation", cases, SharedSetup,
        [&](std::uintptr_t base, test::Rng& r) { return original.begin(Shared(base), nullptr, AnyKeep(r)); },
        [&](std::uintptr_t base, test::Rng& r) { return ours.begin(Shared(base), nullptr, AnyKeep(r)); }, 0xffffffffu,
        &Effect);
    kit::Compare(
        ctx, "EndNetOperation", cases, SharedSetup,
        [&](std::uintptr_t base, test::Rng& r) { return original.end(Shared(base), nullptr, AnyKeep(r)); },
        [&](std::uintptr_t base, test::Rng& r) { return ours.end(Shared(base), nullptr, AnyKeep(r)); }, 0xffffffffu,
        &Effect);
    kit::Compare(
        ctx, "SetNetError", cases, SharedSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            return original.setError(Shared(base), nullptr, static_cast<std::int32_t>(r.Next32()));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return ours.setError(Shared(base), nullptr, static_cast<std::int32_t>(r.Next32()));
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "RequestLeaveSession", cases, SharedSetup,
        [&](std::uintptr_t base, test::Rng&) {
            original.leave(Shared(base), nullptr);
            return 0u;
        },
        [&](std::uintptr_t base, test::Rng&) {
            ours.leave(Shared(base), nullptr);
            return 0u;
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "DisconnectFromLobby", cases, SharedSetup,
        [&](std::uintptr_t base, test::Rng&) {
            original.disconnect(Shared(base), nullptr);
            return 0u;
        },
        [&](std::uintptr_t base, test::Rng&) {
            ours.disconnect(Shared(base), nullptr);
            return 0u;
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "UnlinkFromLobbyGame", cases, SharedSetup,
        [&](std::uintptr_t base, test::Rng&) { return original.unlink(Shared(base), nullptr); },
        [&](std::uintptr_t base, test::Rng&) { return ours.unlink(Shared(base), nullptr); }, 0xffffffffu, &Effect);
    kit::Compare(
        ctx, "IndexCheck", cases, SharedSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            return original.indexCheck(&Shared(base)->shortcuts, nullptr, SmallSigned(r));
        },
        [&](std::uintptr_t base, test::Rng& r) { return ours.indexCheck(&Shared(base)->shortcuts, nullptr, SmallSigned(r)); },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "resize", cases, SharedSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            return original.resize(&Shared(base)->shortcuts, nullptr, r.Chance(1, 8) ? r.Next32() : r.Below(10));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return ours.resize(&Shared(base)->shortcuts, nullptr, r.Chance(1, 8) ? r.Next32() : r.Below(10));
        },
        0xffffffffu, &Effect);
}

// Wrong: keeps the newer request but forgets the error code.
std::uint32_t __fastcall WrongSetNetError(MenuSharedData* self, void* edx, std::int32_t code) {
    return CMenuSharedData_SetNetError(self, edx, code == 0 ? 0 : code + 1);
}
// Wrong: a superseded check that ignores "no request".
std::uint32_t __fastcall WrongIsRequestSuperseded(const MenuSharedData* self, void*) {
    return self->processing_request != self->requested_state ? 1 : 0;
}
// Wrong: leaves an offline session in state 3 always.
void __fastcall WrongRequestLeaveSession(MenuSharedData* self, void* edx) {
    CMenuSharedData_RequestLeaveSession(self, edx);
    if (self->requested_state == static_cast<std::int32_t>(MenuNetState::kConnectionOpen)) {
        self->requested_state = static_cast<std::int32_t>(MenuNetState::kSessionSelected);
    }
}

}  // namespace

S3RE_TEST(MenuSharedData_MatchOriginal) {
    CompareAll(ctx, Members{}, 1000);
}

S3RE_TEST(MenuSharedData_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 3; ++k) {
        Members wrong;
        if (k == 0) {
            wrong.setError = &WrongSetNetError;
        } else if (k == 1) {
            wrong.superseded = &WrongIsRequestSuperseded;
        } else {
            wrong.leave = &WrongRequestLeaveSession;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 300);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

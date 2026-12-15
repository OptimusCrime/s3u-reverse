// The network player classes of DirectX\Dplay.cpp (RTTI names; round 14):
// DirectX::CLocalPlayer, the player this computer creates in a DirectPlay
// session, with an event that DirectPlay signals when a message for it
// arrives, and DirectX::CRemotePlayer, the record of another computer's
// player. Both derive from DirectX::CPlayer (directx_play.cpp; layouts in
// framework_layout.h). COM slots are byte offsets into IDirectPlay4A's
// vtable; every failed call goes to ThrowIfDPFailed (0x5bb890, stdcall
// (hr, where), which throws a CDirectPlayException); the original passes
// &directPlay->play in ECX, which it ignores.
//
// CLocalPlayer (0x44 bytes; vtables 0x65ce70 (slots: 0 scalar deleting
// destructor, 1 Clear, 3 Receive, 4 Send, 5 GetMessageCount, 6 Create),
// 0x65ce60 at +0x2c (the Win32::CWaitable base: slot 0 Wait), 0x65ce54 at
// +0x30 (its CWin32Handle)):
//   CLocalPlayer() 0x5c1140: CPlayer() (0x5c0b50), CWaitable(0, 0) on +0x2c
//     (0x60bf50), messageEvent = 0, the three vtables; messageEvent = new
//     (0x14) Win32::CEvent (0x60c510; null when operator new returns null:
//     ThrowOutOfMemory("lpMessageEvent", Dplay.cpp, 495)); CEvent::Create(0,
//     0, 0, 0) (0x60c530: an auto-reset event). EAX = this.
//   scalar deleting destructor 0x5c1200 (flags) ret 4: ~CLocalPlayer, then
//     operator delete on bit 0. EAX = this.
//   ~CLocalPlayer 0x5c1220: the vtables; Clear (0x5c1350) when the player
//     exists (id); the event deleted through slot 0 of its CWin32Handle part
//     (+4) with 1; ~CWin32Waitable (0x60bfe0) on +0x30; ~CPlayer (0x5c0d20).
//     EAX: ~CPlayer's.
//   CreateWithDefaultFlags 0x5c12b0 (name, data, size) ret 0xc: slot 6
//     (Create) with flags 0. EAX: its.
//   Create (slot 6) 0x5c12d0 (const DPNAME* name, data, size, flags) ret
//     0x10: IDirectPlay4::CreatePlayer(&id, name, the event's handle, data,
//     size, flags) (slot 0x18), checked "CDirectPlay::DPCreatePlayer"; the
//     names (short name +8 into name0c, long name +0xc into name1c;
//     assign_cstr_or_empty 0x413d70); the waitable's handle = the event's
//     handle, not owned (CWin32Handle::Set 0x60bf00). EAX: Set's.
//   Clear (slot 1) 0x5c1350: DPDestroyPlayer(id) (0x5c0960) when the player
//     exists; CPlayer::Clear (0x5c0ef0); CWin32Handle::Close on +0x30
//     (0x60bf20). EAX: Close's.
//   Receive (slot 3) 0x5c1380 (data, size*, from*) ret 0xc:
//     IDirectPlay4::Receive(from, &to = id, DPRECEIVE_TOPLAYER, data, size)
//     (slot 0x64); DPERR_NOMESSAGES: false; another result is checked
//     ("CDirectPlay::DPReceive"), then true. EAX: 0 / 1.
//   Send (slot 4) 0x5c13f0 (const CPlayer* to, flags, data, size) ret 0x10:
//     IDirectPlay4::Send(id, to ? to->id : 0 (all players), flags, data,
//     size) (slot 0x68), checked "CDirectPlay::DPSend". EAX: the check's.
//   HasMessages 0x5c1440: slot 5 (GetMessageCount) != 0. EAX: 0 / 1.
//   GetMessageCount (slot 5) 0x5c1450: IDirectPlay4::GetMessageCount(id,
//     &count) (slot 0x44), checked "CDirectPlay::DPGetMessageCount". EAX:
//     the count (its local starts as `this`, the slot of the saved ECX).
//   Wait (CWaitable slot 0; this = +0x2c) 0x5c1480 (timeout, throw) ret 8:
//     true (EAX = 1) when messages are waiting (HasMessages on this - 0x2c);
//     otherwise CWin32Waitable::Wait (0x60c060). EAX: its.
//
// CRemotePlayer (0x2c bytes, vtable 0x65ce90: 0 scalar deleting destructor,
// 1 Clear (CPlayer's), 3 DestroyPlayer):
//   scalar deleting destructor 0x5c14b0: ~CPlayer (through the thunk
//     0x5bd9e0), operator delete on bit 0. EAX = this.
//   CRemotePlayer(id, const DPNAME* name) 0x5c14d0 ret 8: CPlayer(), vtable,
//     Set (0x5c1530). EAX = this.
//   Set 0x5c1530 (id, name) ret 8: id; name0c = the short name, name1c =
//     the long name. EAX: the second assign's.
//   DestroyPlayer (slot 3) 0x5c1560: DPDestroyPlayer(id) when the player exists,
//     then slot 1 (Clear). EAX: Clear's.

#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"

#include <windows.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __cdecl JmpThunk_5bd9e0();  // ../msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __stdcall DirectX_ThrowIfDPFailed(std::int32_t hr, const char* where);  // graphics/directx_surface.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);                        // framework/folded_getters.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPDestroyPlayer(framework::CDirectPlay* self, void* /*edx*/,
                                                             std::uint32_t id);  // framework/directx_play.cpp
std::uint32_t __fastcall Win32_CWin32Waitable_Destroy(void* self, void*);     // framework/win32_thread_destructors.cpp
std::uint32_t __fastcall DirectX_CPlayer_Destroy(void* self, void* /*edx*/);  // framework/directx_play.cpp
std::uint32_t __fastcall Win32_CEvent_Construct(void* self, void* /*edx*/);   // framework/framework_small.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // framework/win32_errors.cpp
std::uint32_t __fastcall Win32_CEvent_Create(void* self, void* /*edx*/, std::uint32_t security,
                                             std::uint32_t manualReset, std::uint32_t initialState,
                                             std::uint32_t name);              // framework/win32_synchronize.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_Clear(void* self, void*);        // framework/directx_play_players.cpp
void* __fastcall DirectX_CPlayer_ConstructDefault(void* self, void* /*edx*/);  // framework/directx_play.cpp
void* __fastcall Win32_CWaitable_Construct(void* self, void* /*edx*/, std::uint32_t handle,
                                           std::uint32_t b);               // framework/win32_classes.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_Destroy(void* self, void*);  // framework/directx_play_players.cpp
std::uint32_t __fastcall Win32_CWin32Handle_Set(void* self, void* /*edx*/, std::uint32_t handle,
                                                std::uint32_t owned);          // framework/framework_small.cpp
std::uint32_t __fastcall DirectX_CPlayer_Clear(framework::CPlayer* self, void* /*edx*/);     // framework/framework_helpers.cpp
std::uint32_t __fastcall Win32_CWin32Handle_Close(void* self, void* /*edx*/);  // framework/framework_helpers.cpp
std::uint32_t __fastcall Win32_CWin32Waitable_Wait(void* self, void* /*edx*/, std::uint32_t timeout,
                                                   std::uint32_t throwOnTimeout);  // framework/win32_synchronize.cpp

namespace framework {

// DirectX::CLocalPlayer (0x44 bytes).
struct CLocalPlayer {
    CPlayer player;      // +0x00 (vtable 0x65ce70)
    CWaitable waitable;  // +0x2c (vtables 0x65ce60, +0x30 0x65ce54): signalled with the event's handle
    void* messageEvent;  // +0x40 Win32::CEvent* (lpMessageEvent; 0x14 bytes, handle at +8)
};
static_assert(offsetof(CLocalPlayer, waitable) == 0x2c);
static_assert(offsetof(CLocalPlayer, messageEvent) == 0x40);
static_assert(sizeof(CLocalPlayer) == 0x44);

// DirectPlay's DPNAME.
struct DirectPlayName {
    std::uint32_t size;      // +0x00
    std::uint32_t flags;     // +0x04
    const char* shortName;   // +0x08 lpszShortNameA
    const char* longName;    // +0x0c lpszLongNameA
};

}  // namespace framework

namespace {

using framework::CDirectPlay;
using framework::CLocalPlayer;
using framework::CPlayer;
using framework::DirectPlayName;

constexpr std::uintptr_t kThrowIfDPFailed = 0x005bb890;   // DirectX::ThrowIfDPFailed (hr, where) stdcall
constexpr std::uintptr_t kPlayerConstruct = 0x005c0b50;   // DirectX::CPlayer::CPlayer()
constexpr std::uintptr_t kPlayerDestroy = 0x005c0d20;     // DirectX::CPlayer::~CPlayer
constexpr std::uintptr_t kPlayerDestroyThunk = 0x005bd9e0;  // jmp ~CPlayer
constexpr std::uintptr_t kPlayerClear = 0x005c0ef0;       // DirectX::CPlayer::Clear
constexpr std::uintptr_t kDestroyPlayer = 0x005c0960;     // DirectX::CDirectPlay::DPDestroyPlayer
constexpr std::uintptr_t kLocalClear = 0x005c1350;        // CLocalPlayer::Clear
constexpr std::uintptr_t kLocalDestroy = 0x005c1220;      // ~CLocalPlayer
constexpr std::uintptr_t kLocalHasMessages = 0x005c1440;  // CLocalPlayer::HasMessages
constexpr std::uintptr_t kRemoteSet = 0x005c1530;         // CRemotePlayer::Set
constexpr std::uintptr_t kWaitableConstruct = 0x0060bf50;  // Win32::CWaitable::CWaitable(handle, owned)
constexpr std::uintptr_t kWaitableDestroy = 0x0060bfe0;   // Win32::CWin32Waitable::~CWin32Waitable (this = +4)
constexpr std::uintptr_t kWaitableWait = 0x0060c060;      // Win32::CWin32Waitable::Wait
constexpr std::uintptr_t kHandleSet = 0x0060bf00;         // Win32::CWin32Handle::Set
constexpr std::uintptr_t kHandleClose = 0x0060bf20;       // Win32::CWin32Handle::Close
constexpr std::uintptr_t kEventConstruct = 0x0060c510;    // Win32::CEvent::CEvent
constexpr std::uintptr_t kEventCreate = 0x0060c530;       // Win32::CEvent::Create
constexpr std::uintptr_t kGetMember4 = 0x00618250;        // Folded_GetMember4: [ECX + 4]
constexpr std::uintptr_t kAssignOrEmpty = 0x00413d70;     // std::string::assign_cstr_or_empty
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;

constexpr std::uint32_t kEventBytes = 0x14;
constexpr std::uint32_t kLineMessageEvent = 495;
constexpr std::int32_t kNoMessages = static_cast<std::int32_t>(0x887700BEu);  // DPERR_NOMESSAGES
constexpr std::uint32_t kReceiveToPlayer = 1;                                  // DPRECEIVE_TOPLAYER

// IDirectPlay4A methods (byte offsets into its vtable).
constexpr std::uint32_t kPlayCreatePlayer = 0x18;
constexpr std::uint32_t kPlayGetMessageCount = 0x44;
constexpr std::uint32_t kPlayReceive = 0x64;
constexpr std::uint32_t kPlaySend = 0x68;

// CLocalPlayer's virtual slots (byte offsets).
constexpr std::uint32_t kSlotClear = 0x04;
constexpr std::uint32_t kSlotGetMessageCount = 0x14;
constexpr std::uint32_t kSlotCreate = 0x18;

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Arg1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Arg2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using Arg4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                          std::uint32_t d);
using AssignFn = std::uint32_t(__fastcall*)(void* self, void* edx, const char* text);
using ThrowOutOfMemoryFn = void(__fastcall*)(const char* name, const char* file, std::uint32_t line);

template <typename Fn>
Fn Code(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

CLocalPlayer* AsLocal(void* self) { return static_cast<CLocalPlayer*>(self); }
CPlayer* AsPlayer(void* self) { return static_cast<CPlayer*>(self); }

std::uint32_t Ptr(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

// A virtual call through the object's first vtable.
template <typename Fn>
Fn Virtual(void* object, std::uint32_t slot) {
    return *reinterpret_cast<Fn*>(*static_cast<std::uint8_t**>(object) + slot);
}

// The session's IDirectPlay4A and a method call on it (EAX = the HRESULT).
void* Play(const CPlayer* player) { return player->directPlay->play; }

template <typename... Args>
std::int32_t PlayCall(const CPlayer* player, std::uint32_t slot, Args... args) {
    void* const play = Play(player);
    using Fn = std::int32_t(__stdcall*)(void* object, Args...);
    return Virtual<Fn>(play, slot)(play, args...);
}

std::uint32_t ThrowIfFailed(std::int32_t hr, const GameText& where) {
    using Fn = std::uint32_t(__stdcall*)(std::int32_t hr, const char* where);
    return S3RE_CALL_AS(kThrowIfDPFailed, DirectX_ThrowIfDPFailed, Fn)(hr, where.c_str());
}

// The message event's handle (Folded_GetMember4 on its CWin32Handle part).
std::uint32_t EventHandle(const CLocalPlayer* local) {
    return S3RE_CALL_AS(kGetMember4, Folded_GetMember4, ThisFn)(static_cast<std::uint8_t*>(local->messageEvent) + 4,
                                                                nullptr);
}

// The player's two names from a DPNAME (assign_cstr_or_empty: null -> "").
std::uint32_t AssignNames(CPlayer* player, const DirectPlayName* name) {
    S3RE_CALL_AS(kAssignOrEmpty, msvc6::String_AssignTextOrEmpty, AssignFn)(&player->name0c, nullptr, name->shortName);
    return S3RE_CALL_AS(kAssignOrEmpty, msvc6::String_AssignTextOrEmpty, AssignFn)(&player->name1c, nullptr,
                                                                                   name->longName);
}

void DestroyIfExists(CPlayer* player) {
    if (player->id != 0) {
        S3RE_CALL_AS(kDestroyPlayer, DirectX_CDirectPlay_DPDestroyPlayer, Arg1Fn)(player->directPlay, nullptr,
                                                                                  player->id);
    }
}

void SetLocalVtables(CLocalPlayer* local) {
    local->player.vtable = vtables::kCLocalPlayer;
    local->waitable.vtable = vtables::kCLocalPlayer_waitable;
    local->waitable.handle.vtable = vtables::kCLocalPlayer_handle;
}

// The unwinding of the original's exception frame (constructor 0x646e9e,
// destructor 0x646ee2): an exception after the CWaitable part exists
// destroys it (~CWin32Waitable on +0x30), then the CPlayer part. Done in a
// __finally while the exception unwinds (after the inner frames, as the
// original's unwind actions).
int UnwindPlayer(void* self, bool waitable) {
    if (waitable) {
        S3RE_CALL_AS(kWaitableDestroy, Win32_CWin32Waitable_Destroy, ThisFn)(&AsLocal(self)->waitable.handle, nullptr);
    }
    S3RE_CALL_AS(kPlayerDestroy, DirectX_CPlayer_Destroy, ThisFn)(self, nullptr);
    return EXCEPTION_CONTINUE_SEARCH;
}

// The constructor's event: new Win32::CEvent (null from operator new:
// ThrowOutOfMemory), then CEvent::Create (an auto-reset event).
void CreateMessageEvent(CLocalPlayer* local) {
    local->messageEvent = nullptr;
    SetLocalVtables(local);
    void* event = S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kEventBytes);
    if (event != nullptr) {
        // (the original's frame would free the block if the constructor threw; it doesn't throw)
        event = reinterpret_cast<void*>(
            static_cast<std::uintptr_t>(S3RE_CALL_AS(kEventConstruct, Win32_CEvent_Construct, ThisFn)(event, nullptr)));
    }
    local->messageEvent = event;
    if (event == nullptr) {
        S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, ThrowOutOfMemoryFn)(
            texts::kLpMessageEvent.c_str(), texts::kDplayFile.c_str(), kLineMessageEvent);
    }
    S3RE_CALL_AS(kEventCreate, Win32_CEvent_Create, Arg4Fn)(local->messageEvent, nullptr, 0, 0, 0, 0);
}

// The destructor's first part: Clear when the player exists, then the
// event deleted through slot 0 of its CWin32Handle part (+4) with 1.
void ClearAndDeleteEvent(CLocalPlayer* local) {
    if (local->player.id != 0) {
        S3RE_CALL_AS(kLocalClear, DirectX_CLocalPlayer_Clear, ThisFn)(local, nullptr);
    }
    if (local->messageEvent != nullptr) {
        void* const handlePart = static_cast<std::uint8_t*>(local->messageEvent) + 4;
        Virtual<Arg1Fn>(handlePart, 0)(handlePart, nullptr, 1);  // its scalar deleting destructor
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// DirectX::CLocalPlayer
// ---------------------------------------------------------------------------

// Purpose: makes the local player's record with its message event (an
// auto-reset event DirectPlay signals when a message arrives).
void* __fastcall DirectX_CLocalPlayer_Construct(void* self, void*) {
    CLocalPlayer* const local = AsLocal(self);
    S3RE_CALL_AS(kPlayerConstruct, DirectX_CPlayer_ConstructDefault, ThisFn)(self, nullptr);
    __try {
        S3RE_CALL_AS(kWaitableConstruct, Win32_CWaitable_Construct, Arg2Fn)(&local->waitable, nullptr, 0, 0);
    } __finally {
        if (AbnormalTermination()) {
            UnwindPlayer(self, false);
        }
    }
    __try {
        CreateMessageEvent(local);
    } __finally {
        if (AbnormalTermination()) {
            UnwindPlayer(self, true);
        }
    }
    return self;
}

// Purpose: destroys the local player's record and frees it when asked.
void* __fastcall DirectX_CLocalPlayer_ScalarDeletingDestructor(void* self, void*, std::uint32_t flags) {
    S3RE_CALL_AS(kLocalDestroy, DirectX_CLocalPlayer_Destroy, ThisFn)(self, nullptr);
    if ((flags & 1) != 0) {
        S3RE_CALL_AS(kOperatorDelete, msvc6::Crt_OperatorDelete, void(__cdecl*)(void*))(self);
    }
    return self;
}

// Purpose: removes the local player from the session and frees its event.
std::uint32_t __fastcall DirectX_CLocalPlayer_Destroy(void* self, void*) {
    CLocalPlayer* const local = AsLocal(self);
    SetLocalVtables(local);
    __try {
        ClearAndDeleteEvent(local);
    } __finally {
        if (AbnormalTermination()) {
            UnwindPlayer(self, true);
        }
    }
    __try {
        S3RE_CALL_AS(kWaitableDestroy, Win32_CWin32Waitable_Destroy, ThisFn)(&local->waitable.handle, nullptr);
    } __finally {
        if (AbnormalTermination()) {
            UnwindPlayer(self, false);
        }
    }
    return S3RE_CALL_AS(kPlayerDestroy, DirectX_CPlayer_Destroy, ThisFn)(self, nullptr);
}

// Purpose: creates the local player in the session with no flags.
std::uint32_t __fastcall DirectX_CLocalPlayer_CreateWithDefaultFlags(void* self, void*, std::uint32_t name,
                                                                    std::uint32_t data, std::uint32_t size) {
    return Virtual<Arg4Fn>(self, kSlotCreate)(self, nullptr, name, data, size, 0);
}

// Purpose: creates the local player in the DirectPlay session; DirectPlay
// then signals the message event when a message for it arrives.
std::uint32_t __fastcall DirectX_CLocalPlayer_Create(void* self, void*, const DirectPlayName* name, std::uint32_t data,
                                                     std::uint32_t size, std::uint32_t flags) {
    CLocalPlayer* const local = AsLocal(self);
    const std::uint32_t event = EventHandle(local);
    const std::int32_t hr = PlayCall(&local->player, kPlayCreatePlayer, &local->player.id, name, event, data, size,
                                     flags);
    ThrowIfFailed(hr, texts::kDPCreatePlayer);
    AssignNames(&local->player, name);
    return S3RE_CALL_AS(kHandleSet, Win32_CWin32Handle_Set, Arg2Fn)(&local->waitable.handle, nullptr,
                                                                    EventHandle(local), 0);
}

// Purpose: removes the local player from the session and clears the record.
std::uint32_t __fastcall DirectX_CLocalPlayer_Clear(void* self, void*) {
    CLocalPlayer* const local = AsLocal(self);
    DestroyIfExists(&local->player);
    S3RE_CALL_AS(kPlayerClear, DirectX_CPlayer_Clear, ThisFn)(self, nullptr);
    return S3RE_CALL_AS(kHandleClose, Win32_CWin32Handle_Close, ThisFn)(&local->waitable.handle, nullptr);
}

// Purpose: takes the next message for the local player out of DirectPlay's
// queue; false when there is none.
std::uint32_t __fastcall DirectX_CLocalPlayer_Receive(void* self, void*, std::uint32_t data, std::uint32_t size,
                                                      std::uint32_t from) {
    const CPlayer* const player = AsPlayer(self);
    std::uint32_t to = player->id;
    const std::int32_t hr = PlayCall(player, kPlayReceive, from, &to, kReceiveToPlayer, data, size);
    if (hr == kNoMessages) {
        return 0;
    }
    ThrowIfFailed(hr, texts::kDPReceive);
    return 1;
}

// Purpose: sends a message from the local player to one player or (null)
// to all.
std::uint32_t __fastcall DirectX_CLocalPlayer_Send(void* self, void*, const CPlayer* to, std::uint32_t flags,
                                                   std::uint32_t data, std::uint32_t size) {
    const CPlayer* const player = AsPlayer(self);
    const std::uint32_t toId = to != nullptr ? to->id : 0;
    const std::int32_t hr = PlayCall(player, kPlaySend, player->id, toId, flags, data, size);
    return ThrowIfFailed(hr, texts::kDPSend);
}

// Purpose: tells whether messages for the local player are waiting.
std::uint32_t __fastcall DirectX_CLocalPlayer_HasMessages(void* self, void*) {
    return Virtual<ThisFn>(self, kSlotGetMessageCount)(self, nullptr) != 0 ? 1 : 0;
}

// Purpose: the number of messages waiting for the local player.
std::uint32_t __fastcall DirectX_CLocalPlayer_GetMessageCount(void* self, void*) {
    const CPlayer* const player = AsPlayer(self);
    std::uint32_t count = Ptr(self);  // the original's local is the slot of the saved ECX
    const std::int32_t hr = PlayCall(player, kPlayGetMessageCount, player->id, &count);
    ThrowIfFailed(hr, texts::kDPGetMessageCount);
    return count;
}

// Purpose: waits for a message for the local player (the waitable's
// handle is the message event); returns at once when one is waiting.
std::uint32_t __fastcall DirectX_CLocalPlayer_Wait(void* waitable, void*, std::uint32_t timeout,
                                                   std::uint32_t throwOnTimeout) {
    void* const self = static_cast<std::uint8_t*>(waitable) - offsetof(CLocalPlayer, waitable);
    if ((S3RE_CALL_AS(kLocalHasMessages, DirectX_CLocalPlayer_HasMessages, ThisFn)(self, nullptr) & 0xFF) != 0) {
        return 1;
    }
    return S3RE_CALL_AS(kWaitableWait, Win32_CWin32Waitable_Wait, Arg2Fn)(waitable, nullptr, timeout, throwOnTimeout);
}

using CtorFn = void*(__fastcall*)(void* self, void* edx);
using ScalarDtorFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t flags);
using Arg3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);
using CreateFn = std::uint32_t(__fastcall*)(void* self, void* edx, const DirectPlayName* name, std::uint32_t data,
                                            std::uint32_t size, std::uint32_t flags);
using SendFn = std::uint32_t(__fastcall*)(void* self, void* edx, const CPlayer* to, std::uint32_t flags,
                                          std::uint32_t data, std::uint32_t size);

S3RE_HOOK(0x005c1140, DirectX_CLocalPlayer_Construct, CtorFn, Original_DirectX_CLocalPlayer_Construct,
          DirectX_CLocalPlayer_Construct);
S3RE_HOOK(0x005c1200, DirectX_CLocalPlayer_ScalarDeletingDestructor, ScalarDtorFn,
          Original_DirectX_CLocalPlayer_ScalarDeletingDestructor, DirectX_CLocalPlayer_ScalarDeletingDestructor);
S3RE_HOOK(0x005c1220, DirectX_CLocalPlayer_Destroy, ThisFn, Original_DirectX_CLocalPlayer_Destroy,
          DirectX_CLocalPlayer_Destroy);
S3RE_HOOK(0x005c12b0, DirectX_CLocalPlayer_CreateWithDefaultFlags, Arg3Fn,
          Original_DirectX_CLocalPlayer_CreateWithDefaultFlags, DirectX_CLocalPlayer_CreateWithDefaultFlags);
S3RE_HOOK(0x005c12d0, DirectX_CLocalPlayer_Create, CreateFn, Original_DirectX_CLocalPlayer_Create,
          DirectX_CLocalPlayer_Create);
S3RE_HOOK(0x005c1350, DirectX_CLocalPlayer_Clear, ThisFn, Original_DirectX_CLocalPlayer_Clear,
          DirectX_CLocalPlayer_Clear);
S3RE_HOOK(0x005c1380, DirectX_CLocalPlayer_Receive, Arg3Fn, Original_DirectX_CLocalPlayer_Receive,
          DirectX_CLocalPlayer_Receive);
S3RE_HOOK(0x005c13f0, DirectX_CLocalPlayer_Send, SendFn, Original_DirectX_CLocalPlayer_Send,
          DirectX_CLocalPlayer_Send);
S3RE_HOOK(0x005c1440, DirectX_CLocalPlayer_HasMessages, ThisFn, Original_DirectX_CLocalPlayer_HasMessages,
          DirectX_CLocalPlayer_HasMessages);
S3RE_HOOK(0x005c1450, DirectX_CLocalPlayer_GetMessageCount, ThisFn, Original_DirectX_CLocalPlayer_GetMessageCount,
          DirectX_CLocalPlayer_GetMessageCount);
S3RE_HOOK(0x005c1480, DirectX_CLocalPlayer_Wait, Arg2Fn, Original_DirectX_CLocalPlayer_Wait,
          DirectX_CLocalPlayer_Wait);

// ---------------------------------------------------------------------------
// DirectX::CRemotePlayer
// ---------------------------------------------------------------------------

// Purpose: destroys a remote player's record and frees it when asked.
void* __fastcall DirectX_CRemotePlayer_ScalarDeletingDestructor(void* self, void*, std::uint32_t flags) {
    S3RE_CALL_AS(kPlayerDestroyThunk, msvc6::JmpThunk_5bd9e0, ThisFn)(self, nullptr);
    if ((flags & 1) != 0) {
        S3RE_CALL_AS(kOperatorDelete, msvc6::Crt_OperatorDelete, void(__cdecl*)(void*))(self);
    }
    return self;
}

// Purpose: sets a remote player's id and names (from DirectPlay's DPNAME).
std::uint32_t __fastcall DirectX_CRemotePlayer_Set(void* self, void*, std::uint32_t id, const DirectPlayName* name) {
    CPlayer* const player = AsPlayer(self);
    player->id = id;
    return AssignNames(player, name);
}

// Purpose: makes the record of another computer's player in the session.
void* __fastcall DirectX_CRemotePlayer_Construct(void* self, void*, std::uint32_t id, const DirectPlayName* name) {
    S3RE_CALL_AS(kPlayerConstruct, DirectX_CPlayer_ConstructDefault, ThisFn)(self, nullptr);
    AsPlayer(self)->vtable = vtables::kCRemotePlayer;
    using SetFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t id, const DirectPlayName* name);
    __try {
        S3RE_CALL_AS(kRemoteSet, DirectX_CRemotePlayer_Set, SetFn)(self, nullptr, id, name);
    } __finally {  // the original's frame (0x646ef8): ~CPlayer
        if (AbnormalTermination()) {
            UnwindPlayer(self, false);
        }
    }
    return self;
}

// Purpose: removes a remote player from the session and clears the record.
std::uint32_t __fastcall DirectX_CRemotePlayer_DestroyPlayer(void* self, void*) {
    DestroyIfExists(AsPlayer(self));
    return Virtual<ThisFn>(self, kSlotClear)(self, nullptr);
}

using RemoteSetFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t id, const DirectPlayName* name);
using RemoteCtorFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t id, const DirectPlayName* name);

S3RE_HOOK(0x005c14b0, DirectX_CRemotePlayer_ScalarDeletingDestructor, ScalarDtorFn,
          Original_DirectX_CRemotePlayer_ScalarDeletingDestructor, DirectX_CRemotePlayer_ScalarDeletingDestructor);
S3RE_HOOK(0x005c14d0, DirectX_CRemotePlayer_Construct, RemoteCtorFn, Original_DirectX_CRemotePlayer_Construct,
          DirectX_CRemotePlayer_Construct);
S3RE_HOOK(0x005c1530, DirectX_CRemotePlayer_Set, RemoteSetFn, Original_DirectX_CRemotePlayer_Set,
          DirectX_CRemotePlayer_Set);
S3RE_HOOK(0x005c1560, DirectX_CRemotePlayer_DestroyPlayer, ThisFn, Original_DirectX_CRemotePlayer_DestroyPlayer,
          DirectX_CRemotePlayer_DestroyPlayer);


#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests. Each case runs the original (Original_* trampoline) and ours on the
// same random memory: a static buffer holds the CDirectPlay (its play
// pointer at a fake IDirectPlay4A), the player object, a second CPlayer
// (Send's target), a DPNAME with two texts and the out parameters. The
// fake COM methods log their calls and return scripted HRESULTs (failures,
// DPERR_NOMESSAGES) from an Rng seeded the same for both runs, and write
// their out parameters; CloseHandle, CreateEventA, WaitForSingleObject and
// GetLastError are replaced in S3.EXE's import table by recording fakes;
// DebugLog is recorded. A CLocalPlayer's message event is a CEvent on the
// game heap, made for each run. A thrown game exception
// (CDirectPlayException, CWin32Error, ...) is caught with SEH. Compared:
// EAX, the throw, the calls, the buffer with the player's strings by text
// (their heap buffers differ) and the message event by contents.
// ---------------------------------------------------------------------------

namespace {

using AnyFn0 = std::uint32_t(__fastcall*)(std::uint32_t self, std::uint32_t edx);
using AnyFn1 = std::uint32_t(__fastcall*)(std::uint32_t self, std::uint32_t edx, std::uint32_t a);
using AnyFn2 = std::uint32_t(__fastcall*)(std::uint32_t self, std::uint32_t edx, std::uint32_t a, std::uint32_t b);
using AnyFn3 = std::uint32_t(__fastcall*)(std::uint32_t self, std::uint32_t edx, std::uint32_t a, std::uint32_t b,
                                          std::uint32_t c);
using AnyFn4 = std::uint32_t(__fastcall*)(std::uint32_t self, std::uint32_t edx, std::uint32_t a, std::uint32_t b,
                                          std::uint32_t c, std::uint32_t d);

template <typename Fn>
std::uintptr_t Address(Fn fn) {
    return reinterpret_cast<std::uintptr_t>(fn);
}

enum Op : std::uint32_t {
    kOpLocalConstruct, kOpLocalScalarDtor, kOpLocalDestroy, kOpLocalCreateDefault, kOpLocalCreate, kOpLocalClear, kOpLocalReceive,
    kOpLocalSend, kOpLocalHasMessages, kOpLocalGetMessageCount, kOpLocalWait, kOpRemoteScalarDtor, kOpRemoteConstruct,
    kOpRemoteSet, kOpRemoteDestroyPlayer, kOpCount
};

bool IsRemote(std::uint32_t op) { return op >= kOpRemoteScalarDtor; }

std::array<std::uintptr_t, kOpCount> Originals() {
    return {Address(Original_DirectX_CLocalPlayer_Construct),
            Address(Original_DirectX_CLocalPlayer_ScalarDeletingDestructor),
            Address(Original_DirectX_CLocalPlayer_Destroy),
            Address(Original_DirectX_CLocalPlayer_CreateWithDefaultFlags),
            Address(Original_DirectX_CLocalPlayer_Create),
            Address(Original_DirectX_CLocalPlayer_Clear),
            Address(Original_DirectX_CLocalPlayer_Receive),
            Address(Original_DirectX_CLocalPlayer_Send),
            Address(Original_DirectX_CLocalPlayer_HasMessages),
            Address(Original_DirectX_CLocalPlayer_GetMessageCount),
            Address(Original_DirectX_CLocalPlayer_Wait),
            Address(Original_DirectX_CRemotePlayer_ScalarDeletingDestructor),
            Address(Original_DirectX_CRemotePlayer_Construct),
            Address(Original_DirectX_CRemotePlayer_Set),
            Address(Original_DirectX_CRemotePlayer_DestroyPlayer)};
}

const std::uintptr_t kOurs[kOpCount] = {Address(&DirectX_CLocalPlayer_Construct),
                                        Address(&DirectX_CLocalPlayer_ScalarDeletingDestructor),
                                        Address(&DirectX_CLocalPlayer_Destroy),
                                        Address(&DirectX_CLocalPlayer_CreateWithDefaultFlags),
                                        Address(&DirectX_CLocalPlayer_Create),
                                        Address(&DirectX_CLocalPlayer_Clear),
                                        Address(&DirectX_CLocalPlayer_Receive),
                                        Address(&DirectX_CLocalPlayer_Send),
                                        Address(&DirectX_CLocalPlayer_HasMessages),
                                        Address(&DirectX_CLocalPlayer_GetMessageCount),
                                        Address(&DirectX_CLocalPlayer_Wait),
                                        Address(&DirectX_CRemotePlayer_ScalarDeletingDestructor),
                                        Address(&DirectX_CRemotePlayer_Construct),
                                        Address(&DirectX_CRemotePlayer_Set),
                                        Address(&DirectX_CRemotePlayer_DestroyPlayer)};

// The buffer.
constexpr std::size_t kPlayAt = 0x00;     // CDirectPlay
constexpr std::size_t kObjectAt = 0x20;   // the player (0x44 bytes)
constexpr std::size_t kToAt = 0x70;       // Send's target CPlayer
constexpr std::size_t kNameAt = 0xa0;     // DPNAME
constexpr std::size_t kTextAt = 0xc0;     // two texts of 0x20 bytes
constexpr std::size_t kOutAt = 0x100;     // out parameters
constexpr std::size_t kBytes = 0x140;
alignas(16) std::uint8_t g_buffer[kBytes];

std::uint32_t Ptr(std::size_t offset) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_buffer + offset));
}

struct Fake {
    test::Rng rng{1};
    std::vector<std::uint32_t> log;
    std::uintptr_t heapObject = 0;
    std::uintptr_t event = 0;
};
Fake* g_fake = nullptr;

struct FakeCom {
    void* const* vtable;
};
void* g_fakePlayVtable[0x20] = {};
FakeCom g_fakePlay{g_fakePlayVtable};

bool OnStack(std::uintptr_t p) {
    const auto* const tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    return p >= reinterpret_cast<std::uintptr_t>(tib->StackLimit) && p < reinterpret_cast<std::uintptr_t>(tib->StackBase);
}

// A value as logged: buffer pointers relative, the heap object and the
// event by name, stack pointers as a marker.
std::uint32_t Arg(std::uint32_t value) {
    const std::uintptr_t p = value;
    const auto base = reinterpret_cast<std::uintptr_t>(g_buffer);
    if (p >= base && p < base + kBytes) {
        return 0xb0000000u | static_cast<std::uint32_t>(p - base);
    }
    if (g_fake->heapObject != 0 && p >= g_fake->heapObject && p < g_fake->heapObject + 0x44) {
        return 0xb1000000u | static_cast<std::uint32_t>(p - g_fake->heapObject);
    }
    if (g_fake->event != 0 && p >= g_fake->event && p < g_fake->event + 0x14) {
        return 0xb2000000u | static_cast<std::uint32_t>(p - g_fake->event);
    }
    if (p == reinterpret_cast<std::uintptr_t>(&g_fakePlay)) {
        return 0xfa01;
    }
    return OnStack(p) ? 0x57ac0000u : value;
}

void Log(std::initializer_list<std::uint32_t> words) {
    g_fake->log.insert(g_fake->log.end(), words);
}

std::int32_t Result() {
    if (g_fake->rng.Chance(1, 6)) {
        return static_cast<std::int32_t>(0x88770000u | g_fake->rng.Below(0x200));
    }
    return 0;
}

void WriteOut(std::uint32_t out, std::uint32_t value) {
    if (out != 0 && g_fake->rng.Chance(3, 4)) {
        *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(out)) = value;
    }
}

std::int32_t __stdcall FakeCreatePlayer(FakeCom*, std::uint32_t id, std::uint32_t name, std::uint32_t event,
                                        std::uint32_t data, std::uint32_t size, std::uint32_t flags) {
    Log({0x18, Arg(id), Arg(name), event, Arg(data), size, flags});
    WriteOut(id, g_fake->rng.Next32());
    return Result();
}
std::int32_t __stdcall FakeDestroyPlayer(FakeCom*, std::uint32_t id) {
    Log({0x24, id});
    return Result();
}
std::int32_t __stdcall FakeGetMessageCount(FakeCom*, std::uint32_t id, std::uint32_t count) {
    Log({0x44, id, Arg(count)});
    WriteOut(count, g_fake->rng.Chance(1, 2) ? 0 : g_fake->rng.Below(5));
    return Result();
}
std::int32_t __stdcall FakeReceive(FakeCom*, std::uint32_t from, std::uint32_t to, std::uint32_t flags,
                                   std::uint32_t data, std::uint32_t size) {
    const std::uint32_t toValue = to != 0 ? *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(to)) : 0;
    Log({0x64, Arg(from), Arg(to), toValue, flags, Arg(data), Arg(size)});
    if (g_fake->rng.Chance(1, 4)) {
        return static_cast<std::int32_t>(0x887700BEu);  // DPERR_NOMESSAGES
    }
    return Result();
}
std::int32_t __stdcall FakeSend(FakeCom*, std::uint32_t from, std::uint32_t to, std::uint32_t flags,
                                std::uint32_t data, std::uint32_t size) {
    Log({0x68, from, to, flags, Arg(data), size});
    return Result();
}

int __stdcall FakeCloseHandle(void* handle) {
    Log({0xc105e, Arg(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(handle)))});
    return g_fake->rng.Chance(1, 8) ? 0 : 1;
}
void* __stdcall FakeCreateEvent(void* security, std::uint32_t manual, std::uint32_t initial, const char* name) {
    Log({0xe7e7, Arg(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(security))), manual, initial,
         Arg(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(name)))});
    return g_fake->rng.Chance(1, 8) ? nullptr : reinterpret_cast<void*>(0x4e00u + g_fake->rng.Below(0x100) * 4);
}
std::uint32_t __stdcall FakeWait(void* handle, std::uint32_t timeout) {
    Log({0xa1a1, Arg(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(handle))), timeout});
    const std::uint32_t pick = g_fake->rng.Below(4);
    return pick == 0 ? 258u : pick == 1 ? 0xFFFFFFFFu : 0u;  // WAIT_TIMEOUT, WAIT_FAILED, WAIT_OBJECT_0
}
std::uint32_t __stdcall FakeGetLastError() {
    const std::uint32_t error = g_fake->rng.Chance(1, 2) ? 0 : g_fake->rng.Below(10);
    Log({0x6e7, error});
    return error;
}

struct Caught {
    bool threw = false;
    std::uint32_t vtable = 0;
    std::uint32_t info = 0;
    std::uint32_t code = 0;
    std::string message;
    bool operator==(const Caught& o) const {
        return threw == o.threw && vtable == o.vtable && info == o.info && code == o.code && message == o.message;
    }
};

int CatchFilter(const EXCEPTION_POINTERS* info, Caught* out) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    out->threw = true;
    out->info = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
    void* const object = *reinterpret_cast<void* const*>(record->ExceptionInformation[1]);
    if (object != nullptr) {
        const auto* bytes = static_cast<const std::uint8_t*>(object);
        std::memcpy(&out->vtable, bytes, 4);
        std::memcpy(&out->code, bytes + 0x18, 4);
        const auto* message = reinterpret_cast<const msvc6::String*>(bytes + 8);
        if (message->ptr != nullptr) {
            out->message.assign(message->ptr, message->len);
        }
    }
    msvc6::DeleteCaughtException(object);
    return EXCEPTION_EXECUTE_HANDLER;
}

struct Args {
    std::uint32_t op;
    std::uint32_t a[4];
    bool heap;       // the object is a heap block (deleting destructors with bit 0)
    bool event;      // a message event exists
    std::uint32_t eventHandle;
    std::uint8_t eventOwned;
};

std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, const Args& c) {
    const std::uint32_t* a = c.a;
    const std::uint32_t name = Ptr(kNameAt);
    switch (c.op) {
        case kOpLocalConstruct:
        case kOpLocalDestroy:
        case kOpLocalClear:
        case kOpLocalHasMessages:
        case kOpLocalGetMessageCount:
        case kOpRemoteDestroyPlayer: return reinterpret_cast<AnyFn0>(fn)(self, 0);
        case kOpLocalScalarDtor:
        case kOpRemoteScalarDtor: return reinterpret_cast<AnyFn1>(fn)(self, 0, a[0]);
        case kOpLocalCreateDefault: return reinterpret_cast<AnyFn3>(fn)(self, 0, name, a[1], a[2]);
        case kOpLocalCreate: return reinterpret_cast<AnyFn4>(fn)(self, 0, name, a[1], a[2], a[3]);
        case kOpLocalReceive: return reinterpret_cast<AnyFn3>(fn)(self, 0, a[0], Ptr(kOutAt), Ptr(kOutAt + 4));
        case kOpLocalSend: return reinterpret_cast<AnyFn4>(fn)(self, 0, a[0] & 1 ? Ptr(kToAt) : 0, a[1], a[2], a[3]);
        case kOpLocalWait: return reinterpret_cast<AnyFn2>(fn)(self + 0x2c, 0, a[0], a[1]);
        case kOpRemoteConstruct:
        case kOpRemoteSet: return reinterpret_cast<AnyFn2>(fn)(self, 0, a[0], name);
        default: return 0;
    }
}

std::uint32_t Guarded(std::uintptr_t fn, std::uint32_t self, const Args& args, Caught* caught) {
    std::uint32_t eax = 0;
    __try {
        eax = Call(fn, self, args);
    } __except (CatchFilter(GetExceptionInformation(), caught)) {
    }
    return eax;
}

struct Outcome {
    std::uint32_t eax = 0;
    bool eaxIsSelf = false;
    Caught caught;
    std::vector<std::uint32_t> log;
    std::vector<DebugLogCall> debugLog;
    std::uint8_t bytes[kBytes];
    std::string names[2];
    std::uint8_t counts[2] = {};
    bool eventLive = false;
    std::uint8_t event[0x14] = {};
};

constexpr std::size_t kStringOffsets[2] = {0x0c, 0x1c};

// The strings by text (their heap buffers differ between the runs), then
// freed and cleared in the copy.
void TakeStrings(std::uint8_t* object, Outcome& out) {
    for (int i = 0; i < 2; ++i) {
        auto* s = reinterpret_cast<msvc6::String*>(object + kStringOffsets[i]);
        if (s->ptr != nullptr) {
            out.names[i].assign(s->ptr, s->len);
            out.counts[i] = static_cast<std::uint8_t>(s->ptr[-1]);
            msvc6::String_Tidy(s, nullptr, 1);
        }
        s->ptr = nullptr;
    }
}

Outcome RunOne(std::uintptr_t fn, const std::uint8_t* initial, std::uint64_t seed, const Args& args) {
    Outcome out;
    std::memcpy(g_buffer, initial, kBytes);
    Fake fake;
    fake.rng = test::Rng(seed);
    g_fake = &fake;
    std::uint8_t* object = g_buffer + kObjectAt;
    if (args.heap) {
        object = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(0x44));
        std::memcpy(object, g_buffer + kObjectAt, 0x44);
        fake.heapObject = reinterpret_cast<std::uintptr_t>(object);
    }
    void* event = nullptr;
    if (!IsRemote(args.op) && args.op != kOpLocalConstruct) {
        if (args.event) {
            event = msvc6::GameOperatorNew(0x14);
            S3RE_CALL(0x0060c510, Win32_CEvent_Construct)(event, nullptr);  // CEvent::CEvent
            auto* handle = reinterpret_cast<framework::CWin32Handle*>(static_cast<std::uint8_t*>(event) + 4);
            handle->handle = args.eventHandle;
            handle->owned = args.eventOwned;
            fake.event = reinterpret_cast<std::uintptr_t>(event);
        }
        std::memcpy(object + 0x40, &event, 4);
    }
    const std::uint32_t self = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(object));
    {
        DebugLogRecorder recorder;
        out.eax = Guarded(fn, self, args, &out.caught);
        out.debugLog = recorder.Take();
    }
    out.eaxIsSelf = out.eax == self || out.eax == self + 0x2c;
    const bool deleted = (args.op == kOpLocalScalarDtor || args.op == kOpRemoteScalarDtor) && (args.a[0] & 1) != 0 &&
                         !out.caught.threw;
    if (args.heap) {
        if (!deleted) {
            TakeStrings(object, out);
            msvc6::GameOperatorDelete(object);
        }
    } else {
        TakeStrings(object, out);
        // The message event: its contents (an event the run made or kept).
        if (!IsRemote(args.op)) {
            void* now = nullptr;
            std::memcpy(&now, object + 0x40, 4);
            const bool destroyed = args.op == kOpLocalDestroy || (args.op == kOpLocalScalarDtor && !out.caught.threw);
            if (now != nullptr && !destroyed) {
                out.eventLive = true;
                std::memcpy(out.event, now, 0x14);
                if (now != event || args.op == kOpLocalConstruct) {
                    msvc6::GameOperatorDelete(now);
                }
            }
            std::memset(object + 0x40, 0, 4);
        }
    }
    if (event != nullptr && !(args.op == kOpLocalDestroy || args.op == kOpLocalScalarDtor)) {
        msvc6::GameOperatorDelete(event);
    }
    std::memcpy(out.bytes, g_buffer, kBytes);
    out.log = std::move(fake.log);
    g_fake = nullptr;
    return out;
}

// EAX: the deleting destructors' and constructors' on the heap or the
// buffer are compared as "this".
bool EaxAsSelf(const Args& args) {
    return args.heap || args.op == kOpLocalConstruct || args.op == kOpRemoteConstruct ||
           args.op == kOpLocalScalarDtor || args.op == kOpRemoteScalarDtor;
}

void InstallFakeVtable() {
    g_fakePlayVtable[0x18 / 4] = reinterpret_cast<void*>(&FakeCreatePlayer);
    g_fakePlayVtable[0x24 / 4] = reinterpret_cast<void*>(&FakeDestroyPlayer);
    g_fakePlayVtable[0x44 / 4] = reinterpret_cast<void*>(&FakeGetMessageCount);
    g_fakePlayVtable[0x64 / 4] = reinterpret_cast<void*>(&FakeReceive);
    g_fakePlayVtable[0x68 / 4] = reinterpret_cast<void*>(&FakeSend);
}

int Compare(test::Context& ctx, const std::uintptr_t (&candidates)[kOpCount], int cases) {
    const auto originals = Originals();
    InstallFakeVtable();
    CloseHandleImport fakeClose = &FakeCloseHandle;
    CreateEventAImport fakeCreate = &FakeCreateEvent;
    WaitForSingleObjectImport fakeWait = &FakeWait;
    GetLastErrorImport fakeError = &FakeGetLastError;
    test::PatchBytes(g_importCloseHandle.address(), &fakeClose, 4);
    test::PatchBytes(g_importCreateEventA.address(), &fakeCreate, 4);
    test::PatchBytes(g_importWaitForSingleObject.address(), &fakeWait, 4);
    test::PatchBytes(g_importGetLastError.address(), &fakeError, 4);
    int failures = 0;
    std::uint8_t initial[kBytes];
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        Args args{};
        args.op = rng.Below(kOpCount);
        for (std::uint32_t& v : args.a) {
            v = rng.Chance(1, 3) ? rng.Below(4) : rng.Next32();
        }
        const bool deleting = args.op == kOpLocalScalarDtor || args.op == kOpRemoteScalarDtor;
        args.heap = deleting && rng.Chance(1, 2);
        if (deleting && !args.heap) {
            args.a[0] &= ~1u;
        }
        args.event = args.op == kOpLocalCreate || args.op == kOpLocalCreateDefault || rng.Chance(4, 5);
        args.eventHandle = rng.Chance(1, 4) ? 0 : 0x4e00u + rng.Below(0x100) * 4;
        args.eventOwned = static_cast<std::uint8_t>(rng.Below(2));
        rng.Fill(initial, kBytes);
        // The CDirectPlay: play is the fake.
        const std::uint32_t play = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&g_fakePlay));
        std::memcpy(initial + kPlayAt + 4, &play, 4);
        // The player: the session, the id (sometimes none), empty strings,
        // the vtables, the waitable's handle (no bag).
        std::uint8_t* object = initial + kObjectAt;
        const std::uint32_t vtable = IsRemote(args.op) ? 0x65ce90u : 0x65ce70u;
        std::memcpy(object, &vtable, 4);
        const std::uint32_t session = Ptr(kPlayAt);
        std::memcpy(object + 4, &session, 4);
        if (rng.Chance(1, 4)) {
            std::memset(object + 8, 0, 4);
        }
        for (std::size_t at : kStringOffsets) {
            std::memset(object + at + 1, 0, 15);
        }
        const std::uint32_t waitableVtables[2] = {0x65ce60u, 0x65ce54u};
        std::memcpy(object + 0x2c, &waitableVtables[0], 4);
        std::memcpy(object + 0x30, &waitableVtables[1], 4);
        object[0x38] = static_cast<std::uint8_t>(rng.Below(2));
        std::memset(object + 0x39, 0, 3);
        std::memset(object + 0x3c, 0, 4);
        // DPNAME: texts or null.
        const std::uint32_t texts[2] = {rng.Chance(1, 4) ? 0u : Ptr(kTextAt), rng.Chance(1, 4) ? 0u : Ptr(kTextAt + 0x20)};
        std::memcpy(initial + kNameAt + 8, texts, 8);
        initial[kTextAt + rng.Below(0x20)] = 0;
        initial[kTextAt + 0x1f] = 0;
        initial[kTextAt + 0x20 + rng.Below(0x20)] = 0;
        initial[kTextAt + 0x3f] = 0;
        const std::uint64_t seed = rng.Next64();
        const std::uintptr_t original = originals[args.op];
        const std::uintptr_t candidate = candidates[args.op] != 0 ? candidates[args.op] : original;
        const Outcome expected = RunOne(original, initial, seed, args);
        const Outcome actual = RunOne(candidate, initial, seed, args);
        const bool eaxOk = EaxAsSelf(args) ? expected.eaxIsSelf == actual.eaxIsSelf : expected.eax == actual.eax;
        if (!S3RE_EXPECT(eaxOk) || !S3RE_EXPECT(expected.caught == actual.caught) ||
            !S3RE_EXPECT(expected.log == actual.log) || !S3RE_EXPECT(expected.debugLog == actual.debugLog) ||
            !S3RE_EXPECT(std::memcmp(expected.bytes, actual.bytes, kBytes) == 0) ||
            !S3RE_EXPECT(expected.names[0] == actual.names[0] && expected.names[1] == actual.names[1]) ||
            !S3RE_EXPECT(std::memcmp(expected.counts, actual.counts, 2) == 0) ||
            !S3RE_EXPECT(expected.eventLive == actual.eventLive) ||
            !S3RE_EXPECT(std::memcmp(expected.event, actual.event, 0x14) == 0)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d op %u (eax %08x / %08x) event %d owned %d", i, args.op,
                     expected.eax, actual.eax, args.event, initial[kObjectAt + 0x38]);
            for (const auto* log : {&expected.log, &actual.log}) {
                std::string line;
                for (std::uint32_t word : *log) {
                    char text[16];
                    std::snprintf(text, sizeof(text), " %x", word);
                    line += text;
                }
                ctx.Fail(__FILE__, __LINE__, "    log:%s", line.c_str());
            }
            ++failures;
        }
    }
    test::UnpatchBytes(g_importGetLastError.address());
    test::UnpatchBytes(g_importWaitForSingleObject.address());
    test::UnpatchBytes(g_importCreateEventA.address());
    test::UnpatchBytes(g_importCloseHandle.address());
    return failures;
}

// Wrong: Receive reports a message on DPERR_NOMESSAGES too; Send drops
// the flags; Set leaves the long name.
std::uint32_t __fastcall WrongReceive(void* self, void* edx, std::uint32_t data, std::uint32_t size,
                                      std::uint32_t from) {
    DirectX_CLocalPlayer_Receive(self, edx, data, size, from);
    return 1;
}

std::uint32_t __fastcall WrongSend(void* self, void* edx, const CPlayer* to, std::uint32_t, std::uint32_t data,
                                   std::uint32_t size) {
    return DirectX_CLocalPlayer_Send(self, edx, to, 0, data, size);
}

std::uint32_t __fastcall WrongSet(void* self, void*, std::uint32_t id, const DirectPlayName* name) {
    CPlayer* const player = AsPlayer(self);
    player->id = id;
    return Code<AssignFn>(kAssignOrEmpty)(&player->name0c, nullptr, name->shortName);
}

}  // namespace

S3RE_TEST(DirectPlayPlayers_MatchOriginal) {
    Compare(ctx, kOurs, 6000);
}

S3RE_TEST(DirectPlayPlayers_ComparisonDetectsWrongImplementation) {
    std::uintptr_t wrong[kOpCount] = {};
    wrong[kOpLocalReceive] = Address(&WrongReceive);
    wrong[kOpLocalSend] = Address(&WrongSend);
    wrong[kOpRemoteSet] = Address(&WrongSet);
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, wrong, 3000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

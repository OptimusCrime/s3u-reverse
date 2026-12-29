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
//   CLocalPlayer() 0x5c1140: CPlayer() (0x5c0b50), CWin32Waitable(0, 0) on +0x2c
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
//   Wait (CWin32Waitable slot 0; this = +0x2c) 0x5c1480 (timeout, throw) ret 8:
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

#include "game/framework/running_session.h"
#include "game/debug_log.h"
#include "game/framework/direct_play.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/exceptions.h"
#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/framework/thread_layout.h"
#include "msvc6/virtual_class.h"
#include "msvc6/leftover_register.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <new>
#include <string>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __cdecl JmpThunk_5bd9e0();  // ../msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __stdcall DirectX_ThrowIfDPFailed(std::int32_t hr, const char* where);  // graphics/directx_surface.cpp
std::uint32_t __fastcall Win32_CWin32Handle_Close(framework::CWin32Handle* self, void* edx);  // framework/framework_helpers.cpp
std::uint32_t __fastcall Win32_CWin32Waitable_Wait(framework::CWin32Waitable* self, void* edx, std::uint32_t timeout,
                                                   std::uint32_t throwOnTimeout);  // framework/win32_synchronize.cpp
void __fastcall Win32_CWin32Waitable_Destroy(s3re::game::framework::CWin32Handle* self, void*);     // framework/win32_thread_destructors.cpp
s3re::game::framework::CEvent* __fastcall Win32_CEvent_Construct(s3re::game::framework::CEvent* self, void* /*edx*/);   // framework/framework_small.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // framework/win32_errors.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_Clear(s3re::game::framework::CPlayer* self, void*);        // framework/directx_play_players.cpp
std::uint32_t __fastcall DirectX_CPlayer_Clear(framework::CPlayer* self, void* edx);                     // framework/framework_helpers.cpp
s3re::game::framework::CWin32Waitable* __fastcall Win32_CWin32Waitable_Construct(s3re::game::framework::CWin32Waitable* self, void* /*edx*/, void* handle,
                                           std::uint32_t b);               // framework/win32_classes.cpp
void __fastcall DirectX_CLocalPlayer_Destroy(s3re::game::framework::CPlayer* self, void*);  // framework/directx_play_players.cpp

namespace framework {

static_assert(sizeof(void*) != 4 || sizeof(CLocalPlayer) == 0x44);

}  // namespace framework

namespace {

using framework::CDirectPlay;
using framework::CLocalPlayer;
using framework::CPlayer;
using framework::DirectPlayName;

constexpr std::uintptr_t kThrowIfDPFailed = 0x005bb890;   // DirectX::ThrowIfDPFailed (hr, where) stdcall
constexpr std::uintptr_t kPlayerDestroyThunk = 0x005bd9e0;  // jmp ~CPlayer
constexpr std::uintptr_t kPlayerClear = 0x005c0ef0;       // CPlayer::Clear
constexpr std::uintptr_t kHandleClose = 0x0060bf20;       // Win32::CWin32Handle::Close
constexpr std::uintptr_t kWaitableWait = 0x0060c060;      // Win32::CWin32Waitable::Wait
constexpr std::uintptr_t kLocalClear = 0x005c1350;        // CLocalPlayer::Clear
constexpr std::uintptr_t kLocalDestroy = 0x005c1220;      // ~CLocalPlayer
constexpr std::uintptr_t kLocalHasMessages = 0x005c1440;  // CLocalPlayer::HasMessages
constexpr std::uintptr_t kRemoteSet = 0x005c1530;         // CRemotePlayer::Set
constexpr std::uintptr_t kAssignOrEmpty = 0x00413d70;     // std::string::assign_cstr_or_empty
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;

constexpr std::uint32_t kEventBytes = sizeof(framework::CEvent);  // 0x14
constexpr std::uint32_t kLineMessageEvent = 495;
constexpr std::int32_t kNoMessages = static_cast<std::int32_t>(0x887700BEu);  // DPERR_NOMESSAGES
constexpr std::uint32_t kReceiveToPlayer = 1;                                  // DPRECEIVE_TOPLAYER

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Arg1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Arg4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                          std::uint32_t d);
using AssignFn = std::uint32_t(__fastcall*)(void* self, void* edx, const char* text);

framework::DirectPlay4* Play(const CPlayer* player) { return player->directPlay->play; }

std::uint32_t ThrowIfFailed(std::int32_t hr, const GameText& where) {
    using Fn = std::uint32_t(__stdcall*)(std::int32_t hr, const char* where);
    return S3RE_CALL(kThrowIfDPFailed, DirectX_ThrowIfDPFailed)(hr, where.c_str());
}

// The message event's handle (Folded_GetMember4 on its CWin32Handle part).
// (Folded_GetMember4 0x618250, shared by many classes, returns a number.)
void* EventHandle(const CLocalPlayer* local) {
    return local->messageEvent->GetHandle();
}

// The player's two names from a DPNAME (assign_cstr_or_empty: null -> "").
msvc6::String* AssignNames(CPlayer* player, const DirectPlayName* name) {
    player->name0c.AssignTextOrEmpty(name->shortName);
    return player->name1c.AssignTextOrEmpty(name->longName);
}

void DestroyIfExists(CPlayer* player) {
    if (player->id != 0) {
        player->directPlay->DPDestroyPlayer(player->id);
    }
}

// The base parts destroyed when something but a C++ exception leaves the
// constructor's or destructor's body (the original's exception frames
// 0x646e9e and 0x646ee2; for a C++ exception the compiler's do it).
void DestroyBases(CLocalPlayer* local) {
    local->CWin32Waitable::~CWin32Waitable();
    local->CPlayer::~CPlayer();
}

// The constructor's event: new Win32::CEvent (null from operator new:
// ThrowOutOfMemory), then CEvent::Create (an auto-reset event).
void CreateMessageEvent(CLocalPlayer* local) {
    auto* event = static_cast<framework::CEvent*>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kEventBytes));
    if (event != nullptr) {
        // (the original's frame would free the block if the constructor threw; it doesn't throw)
        event = static_cast<framework::CEvent*>(event->Construct());
    }
    local->messageEvent = event;
    if (event == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
            texts::kLpMessageEvent.c_str(), texts::kDplayFile.c_str(), kLineMessageEvent);
    }
    local->messageEvent->Create(0, 0, 0, 0);
}

// The destructor's first part: Clear when the player exists, then the
// event deleted through slot 0 of its CWin32Handle part (+4) with 1.
void ClearAndDeleteEvent(CLocalPlayer* local) {
    if (local->id != 0) {
        S3RE_CALL(kLocalClear, DirectX_CLocalPlayer_Clear)(local, nullptr);
    }
    delete local->messageEvent;
}

}  // namespace

// ---------------------------------------------------------------------------
// DirectX::CLocalPlayer
// ---------------------------------------------------------------------------

// Purpose: makes the local player's record with its message event (an
// auto-reset event DirectPlay signals when a message arrives).
s3re::game::framework::CPlayer* __fastcall DirectX_CLocalPlayer_Construct(framework::CPlayer* self, void*) {
    return ::new (self) CLocalPlayer();
}

framework::CLocalPlayer::CLocalPlayer() : CWin32Waitable(nullptr, 0), messageEvent(nullptr) {
    CWin32Waitable* const waitablePart = this;
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCLocalPlayer);
    S3RE_ORIGINAL_VTABLE(waitablePart, kCLocalPlayer_waitable);
    S3RE_ORIGINAL_VTABLE(handlePart, kCLocalPlayer_handle);
    msvc6::DestroyingBaseOnFault([this] { CreateMessageEvent(this); }, [this] { DestroyBases(this); });
}

// Purpose: destroys the local player's record and frees it when asked.
framework::CPlayer* __fastcall DirectX_CLocalPlayer_ScalarDeletingDestructor(framework::CPlayer* self, void*, std::uint32_t flags) {
    S3RE_CALL(kLocalDestroy, DirectX_CLocalPlayer_Destroy)(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: removes the local player from the session and frees its event.
void __fastcall DirectX_CLocalPlayer_Destroy(framework::CPlayer* self, void*) {
    static_cast<CLocalPlayer*>(self)->CLocalPlayer::~CLocalPlayer();
}

framework::CLocalPlayer::~CLocalPlayer() noexcept(false) {
    CWin32Waitable* const waitablePart = this;
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCLocalPlayer);
    S3RE_ORIGINAL_VTABLE(waitablePart, kCLocalPlayer_waitable);
    S3RE_ORIGINAL_VTABLE(handlePart, kCLocalPlayer_handle);
    msvc6::DestroyingBaseOnFault([this] { ClearAndDeleteEvent(this); }, [this] { DestroyBases(this); });
}

// Purpose: creates the local player in the session with no flags.
void __fastcall DirectX_CLocalPlayer_CreateWithDefaultFlags(framework::CLocalPlayer* self, void*, const s3re::game::framework::DirectPlayName* name,
                                                                    const void* data, std::uint32_t size) {
    self->Create(name, data, size, 0);
}

// Purpose: creates the local player in the DirectPlay session; DirectPlay
// then signals the message event when a message for it arrives.
void __fastcall DirectX_CLocalPlayer_Create(s3re::game::framework::CLocalPlayer* self, void*, const DirectPlayName* name, const void* data,
                                                     std::uint32_t size, std::uint32_t flags) {
    self->CLocalPlayer::Create(name, data, size, flags);
}

void framework::CLocalPlayer::Create(const DirectPlayName* name, const void* data, std::uint32_t size, std::uint32_t flags) {
    const std::int32_t hr = Play(this)->CreatePlayer(&id, name, EventHandle(this), data, size, flags);
    ThrowIfFailed(hr, texts::kDPCreatePlayer);
    AssignNames(this, name);
    Set(EventHandle(this), 0);
}

// Purpose: removes the local player from the session and clears the record.
std::uint32_t __fastcall DirectX_CLocalPlayer_Clear(framework::CPlayer* self, void*) {
    return static_cast<CLocalPlayer*>(self)->CLocalPlayer::Clear();
}

std::uint32_t framework::CLocalPlayer::Clear() {
    DestroyIfExists(this);
    S3RE_CALL(kPlayerClear, DirectX_CPlayer_Clear)(this, nullptr);
    return S3RE_CALL(kHandleClose, Win32_CWin32Handle_Close)(this, nullptr);
}

// Purpose: takes the next message for the local player out of DirectPlay's
// queue; false when there is none.
std::uint32_t __fastcall DirectX_CLocalPlayer_Receive(s3re::game::framework::CPlayer* self, void*, void* data, std::uint32_t* size,
                                                      std::uint32_t* from) {
    return static_cast<CLocalPlayer*>(self)->CLocalPlayer::Receive(data, size, from);
}

std::uint32_t framework::CLocalPlayer::Receive(void* data, std::uint32_t* size, std::uint32_t* from) {
    std::uint32_t to = id;
    const std::int32_t hr = Play(this)->Receive(from, &to, kReceiveToPlayer, data, size);
    if (hr == kNoMessages) {
        return 0;
    }
    ThrowIfFailed(hr, texts::kDPReceive);
    return 1;
}

// Purpose: sends a message from the local player to one player or (null)
// to all.
std::uint32_t __fastcall DirectX_CLocalPlayer_Send(s3re::game::framework::CPlayer* self, void*, const CPlayer* to, std::uint32_t flags,
                                                   const void* data, std::uint32_t size) {
    return static_cast<CLocalPlayer*>(self)->CLocalPlayer::Send(to, flags, data, size);
}

std::uint32_t framework::CLocalPlayer::Send(const CPlayer* to, std::uint32_t flags, const void* data, std::uint32_t size) {
    const std::uint32_t toId = to != nullptr ? to->id : 0;
    const std::int32_t hr = Play(this)->Send(id, toId, flags, data, size);
    return ThrowIfFailed(hr, texts::kDPSend);
}

// Purpose: tells whether messages for the local player are waiting.
std::uint32_t __fastcall DirectX_CLocalPlayer_HasMessages(s3re::game::framework::CLocalPlayer* self, void*) {
    return self->GetMessageCount() != 0 ? 1 : 0;
}

// Purpose: the number of messages waiting for the local player.
std::uint32_t __fastcall DirectX_CLocalPlayer_GetMessageCount(s3re::game::framework::CPlayer* self, void*) {
    return static_cast<CLocalPlayer*>(self)->CLocalPlayer::GetMessageCount();
}

std::uint32_t framework::CLocalPlayer::GetMessageCount() {
    std::uint32_t count = msvc6::PointerLeftover(this);  // the original's local is the slot of the saved ECX
    const std::int32_t hr = Play(this)->GetMessageCount(id, &count);
    ThrowIfFailed(hr, texts::kDPGetMessageCount);
    return count;
}

// Purpose: waits for a message for the local player (the waitable's
// handle is the message event); returns at once when one is waiting.
std::uint32_t __fastcall DirectX_CLocalPlayer_Wait(framework::CWin32Waitable* waitable, void*, std::uint32_t timeout,
                                                   std::uint32_t throwOnTimeout) {
    return static_cast<CLocalPlayer*>(waitable)->CLocalPlayer::Wait(timeout, throwOnTimeout);
}

std::uint32_t framework::CLocalPlayer::Wait(std::uint32_t timeout, std::uint32_t throwOnTimeout) {
    if ((S3RE_CALL(kLocalHasMessages, DirectX_CLocalPlayer_HasMessages)(this, nullptr) & 0xFF) != 0) {
        return 1;
    }
    return S3RE_CALL(kWaitableWait, Win32_CWin32Waitable_Wait)(this, nullptr, timeout, throwOnTimeout);
}

S3RE_HOOK(0x005c1140, DirectX_CLocalPlayer_Construct, decltype(&DirectX_CLocalPlayer_Construct), Original_DirectX_CLocalPlayer_Construct,
          DirectX_CLocalPlayer_Construct);
using ScalarDtorFn = decltype(&DirectX_CLocalPlayer_ScalarDeletingDestructor);
S3RE_HOOK(0x005c1200, DirectX_CLocalPlayer_ScalarDeletingDestructor, ScalarDtorFn,
          Original_DirectX_CLocalPlayer_ScalarDeletingDestructor, DirectX_CLocalPlayer_ScalarDeletingDestructor);
S3RE_HOOK(0x005c1220, DirectX_CLocalPlayer_Destroy,decltype(&DirectX_CLocalPlayer_Destroy), Original_DirectX_CLocalPlayer_Destroy,
          DirectX_CLocalPlayer_Destroy);
S3RE_HOOK(0x005c12b0, DirectX_CLocalPlayer_CreateWithDefaultFlags, decltype(&DirectX_CLocalPlayer_CreateWithDefaultFlags),
          Original_DirectX_CLocalPlayer_CreateWithDefaultFlags, DirectX_CLocalPlayer_CreateWithDefaultFlags);
S3RE_HOOK(0x005c12d0, DirectX_CLocalPlayer_Create, decltype(&DirectX_CLocalPlayer_Create), Original_DirectX_CLocalPlayer_Create,
          DirectX_CLocalPlayer_Create);
S3RE_HOOK(0x005c1350, DirectX_CLocalPlayer_Clear, decltype(&DirectX_CLocalPlayer_Clear), Original_DirectX_CLocalPlayer_Clear,
          DirectX_CLocalPlayer_Clear);
S3RE_HOOK(0x005c1380, DirectX_CLocalPlayer_Receive, decltype(&DirectX_CLocalPlayer_Receive), Original_DirectX_CLocalPlayer_Receive,
          DirectX_CLocalPlayer_Receive);
S3RE_HOOK(0x005c13f0, DirectX_CLocalPlayer_Send, decltype(&DirectX_CLocalPlayer_Send), Original_DirectX_CLocalPlayer_Send,
          DirectX_CLocalPlayer_Send);
S3RE_HOOK(0x005c1440, DirectX_CLocalPlayer_HasMessages, decltype(&DirectX_CLocalPlayer_HasMessages), Original_DirectX_CLocalPlayer_HasMessages,
          DirectX_CLocalPlayer_HasMessages);
S3RE_HOOK(0x005c1450, DirectX_CLocalPlayer_GetMessageCount, decltype(&DirectX_CLocalPlayer_GetMessageCount), Original_DirectX_CLocalPlayer_GetMessageCount,
          DirectX_CLocalPlayer_GetMessageCount);
using Arg2Fn = decltype(&DirectX_CLocalPlayer_Wait);
S3RE_HOOK(0x005c1480, DirectX_CLocalPlayer_Wait, Arg2Fn, Original_DirectX_CLocalPlayer_Wait,
          DirectX_CLocalPlayer_Wait);

// ---------------------------------------------------------------------------
// DirectX::CRemotePlayer
// ---------------------------------------------------------------------------

// Purpose: destroys a remote player's record and frees it when asked.
framework::CPlayer* __fastcall DirectX_CRemotePlayer_ScalarDeletingDestructor(s3re::game::framework::CPlayer* self, void*, std::uint32_t flags) {
    S3RE_CALL(kPlayerDestroyThunk, DirectX_CPlayer_Destroy)(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: sets a remote player's id and names (from DirectPlay's DPNAME).
msvc6::String* __fastcall DirectX_CRemotePlayer_Set(s3re::game::framework::CPlayer* self, void*, std::uint32_t id, const DirectPlayName* name) {
    CPlayer* const player = self;
    player->id = id;
    return AssignNames(player, name);
}

// (A throw in Set destroys the CPlayer part, as the original's frame 0x646ef8.)
framework::CRemotePlayer::CRemotePlayer(std::uint32_t playerId, const DirectPlayName* name) {
    S3RE_ORIGINAL_VTABLE(this, kCRemotePlayer);
    S3RE_CALL(kRemoteSet, DirectX_CRemotePlayer_Set)(this, nullptr, playerId, name);
}

// Purpose: makes the record of another computer's player in the session.
s3re::game::framework::CPlayer* __fastcall DirectX_CRemotePlayer_Construct(framework::CPlayer* self, void*, std::uint32_t id, const DirectPlayName* name) {
    return ::new (self) framework::CRemotePlayer(id, name);
}

std::uint32_t framework::CRemotePlayer::DestroyPlayer() {
    DestroyIfExists(this);
    return Clear();
}

// Purpose: removes a remote player from the session and clears the record.
std::uint32_t __fastcall DirectX_CRemotePlayer_DestroyPlayer(s3re::game::framework::CPlayer* self, void*) {
    return static_cast<framework::CRemotePlayer*>(self)->CRemotePlayer::DestroyPlayer();
}

S3RE_HOOK(0x005c14b0, DirectX_CRemotePlayer_ScalarDeletingDestructor, decltype(&DirectX_CRemotePlayer_ScalarDeletingDestructor),
          Original_DirectX_CRemotePlayer_ScalarDeletingDestructor, DirectX_CRemotePlayer_ScalarDeletingDestructor);
S3RE_HOOK(0x005c14d0, DirectX_CRemotePlayer_Construct, decltype(&DirectX_CRemotePlayer_Construct), Original_DirectX_CRemotePlayer_Construct,
          DirectX_CRemotePlayer_Construct);
S3RE_HOOK(0x005c1530, DirectX_CRemotePlayer_Set, decltype(&DirectX_CRemotePlayer_Set), Original_DirectX_CRemotePlayer_Set,
          DirectX_CRemotePlayer_Set);
S3RE_HOOK(0x005c1560, DirectX_CRemotePlayer_DestroyPlayer, decltype(&DirectX_CRemotePlayer_DestroyPlayer), Original_DirectX_CRemotePlayer_DestroyPlayer,
          DirectX_CRemotePlayer_DestroyPlayer);

}  // namespace s3re::game

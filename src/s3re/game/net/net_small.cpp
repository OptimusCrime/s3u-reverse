// Small members of the in-game network classes (Dirk\Net.cpp: CNetThread,
// CNetBounceThread, CNetSession) and of the menu's network thread
// (Dirk\MenuNetThread.cpp: Menus::CNetThread, Menus::priv::CFTPThread and
// their helpers); wip/net-r14. thiscall (ECX = the object) unless noted.
//
// CNetThread (the in-game lockstep thread; base CNetThreadBase, its handle
// part at +4, fields in NetThread below):
// CNetThread scalar deleting destructor (0x0046a390), CNetBounceThread's
//   (0x0046f610) and Menus::CNetThread's (0x0045f030): ECX = the handle part
//   (object + 4); (flags) ret 4: the destructor (0x46a3c0 / 0x46f640 /
//   0x45f170) on the part, operator delete of the object with bit 0 of
//   flags. EAX = the object.
// CNetThread::OnExit (0x0046ab00, slot 6): CGameThread::OnExit, then with
//   `-record` (+0x89) the event file (+0x94) gets the last ExecuteStep
//   (+0x224) as its header value (0x49ded0) and is closed (0x49dda0); with
//   `-play` (+0x8a) it is only closed. EAX: Execute ignores it.
// CNetBounceThread::OnExit (0x0046f6b0, slot 6): the same with the flags at
//   +0x59 / +0x5a, the file at +0x54 and the header value step (+0x6c) + 5.
// CNetThread_MarkPlayerAndUpdate (0x0046c6c0; was Net_sub_46c6c0): (packet)
//   ret 4: the byte +0x251[packet[1]] = 1, then CNetThread::UpdatePlayerPresence 0x46e290 (this). EAX:
//   its.
// CNetThread_PassToLogic (0x0046c8b0; was Net_sub_46c8b0): (packet, unused)
//   ret 8: MessageQueue::Push(+0x4c the net -> logic queue, packet, packet
//   size (byte +2) / 4, 1). EAX: Push's.
// CNetThread_InitCrcTable (0x0046dc20; was Net_sub_46dc20): fills the
//   CRC-32 table (polynomial 0xedb88320) at +0xe78. EAX = its last entry.
// CNetThread_Crc32 (0x0046dbd0; was Net_sub_46dbd0): (data, dwords) ret 8:
//   the CRC-32 of dwords * 4 bytes (none when that is not positive). EAX =
//   the CRC.
//
// CNetSession (fields in NetSession below):
// CNetSession scalar deleting destructor (0x0046fab0): (flags) ret 4: the
//   destructor 0x46fad0, operator delete with bit 0. EAX = this.
// CNetSession_RemotePlayer (0x00470df0; was Net_sub_470df0): -> +0xfc.
// CNetSession::vf11 (0x00470b10): (unused) ret 4: +0xfc = 0; when the byte
//   +0x100 is 0, the byte +0x101 = 1, else SetMemberByte7CToOne(
//   g_gameSettings, 1) (which keeps EAX). EAX: AL = the byte +0x100, the
//   rest the caller's.
// CNetSession_RememberRemotePlayer (0x004714d0; was Net_sub_4714d0):
//   (player) ret 4: when +0xfc is 0, +0xfc = dynamic_cast<
//   DirectX::CGameRemotePlayer*>(player as DirectX::CPlayer*). EAX = +0xfc.
// CNetSession_SendKillPlayer (0x00471800; was Net_sub_471800): (to, target,
//   reason) ret 0xc: DebugLog "NET: Sende KillPlayer reason %i to %i"
//   (reason, target), then the DirectPlay object (+0xf8) slot 4 (to, 1,
//   message, 8): the 8-byte message {5, reason, 8, ?, target, ?, ?, ?}
//   (its bytes 3 and 5..7 are uninitialized stack in the original; ours
//   sends zeros there). EAX: the slot's.
// CNetSession_KillPlayer (0x004717e0; was Net_sub_4717e0): (target, reason)
//   ret 8: SendKillPlayer(NetPlayerOfId(target), target, reason). EAX: its.
// NetPlayerOfId (0x00471590; was Net_sub_471590): (id) ret 4, ECX unused:
//   the network player object (+0, 0x49fbb0) of GameSettings::
//   PlayerSetupById(id).
// Net_IsLocalPlayerId (0x00470440; was Net_sub_470440): (id) ret 4, ECX
//   unused: the low byte of id is a player of g_gameSettings
//   (HasPlayerId) whose setup's type (GetMemberDword5C) is 1 (the local
//   player). AL only (the one caller stores AL).
// Net_CallSession5bb910 (0x00470160; was Net_sub_470160): Net_sub_5bb910
//   (this, 0). EAX: its.
// Net_IsvListFirst20 (0x00473100; was Net_sub_473100) / Net_IsvListFirst0c
//   (0x00473110; was Net_sub_473110): the list's +0xc (a link) minus 0x20 /
//   0xc (the record holding it), or 0 for none.
// Net_LinkInit (0x00473270; was Net_sub_473270): (source*) ret 4: +0 = 0,
//   +4 = *source. EAX = this.
// Net_EqualsKey20 (0x00472020; was Net_sub_472020) / Net_LessKey20
//   (0x00472040; was Net_sub_472040): stdcall (link, key*) ret 8: the dword
//   0x20 before the link == / < (unsigned) *key. Net_LessKey (0x00472420;
//   was Net_sub_472420): stdcall (a*, b*) ret 8: *a < *b (unsigned).
// Net_InsertRecord20 (0x00472100; was Net_sub_472100): (link) ret 4 with
//   ECX passed on: WCSkipNonTempBase::base_insert(link - 0x20) != 0.
// ConnectionShortcutVector_Assign (0x00472ad0; was Net_sub_472ad0) and
//   RunningSessionVector_Assign (0x00463b80; was Menu_sub_463b80): (other) ret 4:
//   the base assignment (0x473120 / 0x463dd0), +0x18 = other +0x18, +0x14
//   = other +0x14 when the data pointer (+8) is set, else 0. EAX = +8.
// Net_PtrVectorRemoveAt (0x004730c0; was Net_sub_4730c0): (index) ret 4:
//   the entry is removed from the data (+8), the later ones moved down
//   (signed loop to the length +0x14 - 1), length and +0x10 decremented.
//   EAX = the removed entry.
//
// Menus::CNetThread (the menu's network thread; fields in MenuNetThread):
// Menus::CNetThread::vf06 (0x0045f4a0, slot 6 OnExit): the list at +0x54
//   cleared (WCIsvSListBase::clearAndDestroy), the timer (+0x6c) stopped,
//   CGameThread::OnExit. EAX: its.
// Menu_LeaveSessionState (0x004619d0; was Menu_sub_4619d0): BeginNet
//   Operation(0) on the shared data (+0x44), CNetSession::CloseJoining on +0x48,
//   holding the settings lock: shared data +8 = 6; EndNetOperation(0).
//   EAX: its.
// Menu_RemoveWaitable (0x00462ff0; was Menu_sub_462ff0): (key) ret 4:
//   WCIsvSListBase::get(key); none: EAX = 0; else EAX = its +4 after the
//   list's slot 1 (the node). Menu_SameWaitable (0x004628d0; was
//   Menu_sub_4628d0): stdcall (a*, b*) ret 8: CWin32Waitable::IsSame(*a,
//   *b). EAX: its.
// Menu_VectorGrowZeroed (0x00463960; was Menu_sub_463960): (n) ret 4: when
//   n >= +0x10 (signed), the entries +0x10..n of the data (+8) = 0 and
//   +0x10 = n + 1. EAX: 0 then, else the caller's (no caller reads it).
// RunningSessionVector_Resize (0x00463bc0; was Menu_sub_463bc0): (n) ret 4: the bare
//   resize 0x463510(n); when it succeeds a length (+0x14) above n
//   (unsigned) is clamped to n. EAX: the resize's.
// Menu_FtpPosition (0x004653a0; was Menu_sub_4653a0): GetMemberDword10(
//   +0x18) + +0x88. Menu_FtpByte8C (0x004653c0; was Menu_sub_4653c0): the
//   byte +0x8c (AL; all four callers test AL). Menu_FtpCloseHandle
//   (0x004653d0; was Menu_sub_4653d0): when the internet handle at +8 is
//   set (Folded_GetMember4), CInternetHandle::Close on it. EAX: Close's, or
//   0.
// CNetThread_OnNetCurrentStep (0x0046d610; was Net_sub_46d610): (message,
//   player) ret 8. +0x30c set: only the log "NET: CurrentStep due to TTP
//   not accepted" (when +0x88, the debug flag). Else: the log "NET:
//   OnNetCurrentStep: %u %u" (message +4, the player's step +0x1d4[player])
//   when +0x88; the combined step 0x46dc60 before and after the player's
//   step is raised to message +4 (unsigned max); +0x23c = 1 when it changed.
//   EAX: no caller reads it.
// CNetThread_PostStatus (0x0046db40; was Net_sub_46db40): (message) ret 4:
//   at most every 2500 ms (+0x378 the time, +0xe74 the last post; the
//   difference signed): a copy of the 0x58-byte message with words +4 / +6
//   = 0 / 0 (+0xa4 set) or the step of player +0xa8 (+0x380[i]) and the
//   time since +0x268[i]; pushed to the logic queue (+0x4c, 22 dwords,
//   flag 0); +0xe74 = +0x378. EAX: no caller reads it.
// CFTPThread deleting destructor (0x00466240; was Menu_sub_466240): ECX =
//   the thread part (object + 0xac); (flags) ret 4: ~CFTPThread (0x466280)
//   on the part, JmpThunk_5befd0 on object + 0xd0, Win32::CThread::
//   ~CThread on the part, operator delete of the object with bit 0. EAX =
//   the object.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/directx_drawer.h"
#include "game/logic/message_queue.h"
#include "game/net/net_thread_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
namespace rtti {
struct TypeDescriptor;
}  // namespace rtti
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const rtti::TypeDescriptor* srcType,
                               const rtti::TypeDescriptor* targetType,
                               std::int32_t isReference);  // msvc6/crt_rtti.cpp
}  // namespace s3re::msvc6
namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti
namespace s3re::game {
std::uint32_t __fastcall CEventFile_SetHeaderValue(std::uintptr_t self, void*,
                                                   std::uint32_t value);  // game/net/net_player_setup.cpp
std::uint32_t __fastcall CEventFile_Close(std::uintptr_t self, void*);    // game/net/net_player_setup.cpp
std::uint32_t __fastcall DirectX_CGameThread_OnExit(void* self, void*);   // game/framework/win32_synchronize.cpp
std::uint32_t __fastcall CNetThread_UpdatePlayerPresence(std::uint32_t self,
                                                         void*);           // game/net/net_thread_left_players.cpp
std::uint32_t __fastcall CNetSession_Destroy(std::uintptr_t self, void*);  // game/net/net_session_lifetime.cpp
std::uint32_t __stdcall NetPlayerOfId(std::uint32_t id);                   // game/net/net_small.cpp
::s3re::game::DirkPlayer* __fastcall GameSettings_PlayerSetupById(
    ::s3re::game::GameSettings* self, void*, std::uint32_t id);             // game/ui/game_settings_players.cpp
std::uint32_t __fastcall DirkPlayer_NetPlayer(std::uintptr_t self, void*);  // game/net/net_player_setup.cpp
std::uint32_t __fastcall GameSettings_HasPlayerId(::s3re::game::GameSettings* self, void*,
                                                  std::uint32_t id);  // game/ui/game_settings_players.cpp
std::uint32_t __fastcall GetMemberDword5C(void* self, void*);         // game/framework/folded_getters.cpp
std::uint32_t __fastcall DirectX_CGameNetSession_OpenFromLobby(
    void* self, void*, std::uint32_t value);  // game/framework/directx_netsession_game.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void*,
                                                      std::uint32_t key);  // watcom/skiplist_ops.cpp
}  // namespace s3re::watcom
namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::game {

namespace {

using net::NetThread;

S3RE_CODE_CONSTANT std::uintptr_t kNetThreadDestroy = S3RE_CODE(0x0046a3c0, CNetThread_Destroy);        // CNetThread::~CNetThread
S3RE_CODE_CONSTANT std::uintptr_t kBounceThreadDestroy = S3RE_CODE(0x0046f640, CNetBounceThread_Destroy);     // CNetBounceThread::~CNetBounceThread
S3RE_CODE_CONSTANT std::uintptr_t kMenuNetThreadDestroy = S3RE_CODE(0x0045f170, MenuCNetThread_Destroy);    // Menus::CNetThread::~CNetThread
constexpr std::uintptr_t kNetSessionDestroy = 0x0046fad0;       // CNetSession::~CNetSession
S3RE_CODE_CONSTANT std::uintptr_t kGameThreadOnExit = S3RE_CODE(0x005b6470, DirectX_CGameThread_OnExit);        // DirectX::CGameThread::OnExit (ours)
constexpr std::uintptr_t kEventFileSetHeader = 0x0049ded0;      // CEventFile::SetHeaderValue (ours)
constexpr std::uintptr_t kEventFileClose = 0x0049dda0;          // CEventFile::Close (ours)
constexpr std::uintptr_t kNetUpdate46e290 = 0x0046e290;         // CNetThread::UpdatePlayerPresence 0x46e290
S3RE_CODE_CONSTANT std::uintptr_t kMessageQueuePush = S3RE_CODE(0x004309c0, Hooked_MessageQueue_Push);        // MessageQueue::Push (ours)
constexpr std::uintptr_t kSetMemberByte7CToOne = 0x005b7160;    // (ours)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;             // __RTDynamicCast (CRT, cdecl)
constexpr std::uintptr_t kPlayerSetupById = 0x00435390;         // GameSettings::PlayerSetupById (ours)
constexpr std::uintptr_t kHasPlayerId = 0x00435590;             // GameSettings::HasPlayerId (ours)
constexpr std::uintptr_t kSetupType = 0x0049f350;               // GetMemberDword5C (ours)
constexpr std::uintptr_t kSetupNetPlayer = 0x0049fbb0;          // Dirk::CPlayer::NetPlayer (ours)
constexpr std::uintptr_t kNetPlayerOfId = 0x00471590;           // NetPlayerOfId (ours, below)
constexpr std::uintptr_t kSendKillPlayer = 0x00471800;          // CNetSession_SendKillPlayer (ours, below)
constexpr std::uintptr_t kSession5bb910 = 0x005bb910;           // Net_sub_5bb910 (network code)
constexpr std::uintptr_t kSkipBaseInsert = 0x0060bbe0;          // WCSkipNonTempBase::base_insert
S3RE_CODE_CONSTANT std::uintptr_t kNetVectorAssignBase = S3RE_CODE(0x00473120, ConnectionShortcutVector_CopyPart);     // Net_sub_473120
S3RE_CODE_CONSTANT std::uintptr_t kMenuVectorAssignBase = S3RE_CODE(0x00463dd0, RunningSessionVector_CopyPart);    // Menu_sub_463dd0
S3RE_CODE_CONSTANT std::uintptr_t kListClearAndDestroy = S3RE_CODE(0x0060b560, WCIsvSListBase_ClearAndDestroy);     // WCIsvSListBase::clearAndDestroy (ours)
S3RE_CODE_CONSTANT std::uintptr_t kTimerStop = S3RE_CODE(0x0060d3e0, Win32_CTimer_Stop);               // Win32::CTimer::Stop (ours)
S3RE_CODE_CONSTANT std::uintptr_t kBeginNetOperation = S3RE_CODE(0x00468270, CMenuSharedData_BeginNetOperation);       // CMenuSharedData::BeginNetOperation (ours)
S3RE_CODE_CONSTANT std::uintptr_t kEndNetOperation = S3RE_CODE(0x004682a0, CMenuSharedData_EndNetOperation);         // CMenuSharedData::EndNetOperation (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);                 // CMenuSharedData::GetLock (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);           // Win32::CLock::CLock (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);             // Win32::CLock::~CLock (ours)
S3RE_CODE_CONSTANT std::uintptr_t kNetSession471510 = S3RE_CODE(0x00471510, CNetSession_CloseJoining);        // CNetSession::CloseJoining
S3RE_CODE_CONSTANT std::uintptr_t kListGet = S3RE_CODE(0x0060b500, WCIsvSListBase_Get);                 // WCIsvSListBase::get (ours)
S3RE_CODE_CONSTANT std::uintptr_t kWaitableIsSame = S3RE_CODE(0x0060c500, Win32_CWin32Waitable_IsSame);          // Win32::CWin32Waitable::IsSame (ours)
S3RE_CODE_CONSTANT std::uintptr_t kBareResize463510 = S3RE_CODE(0x00463510, RunningSessionVector_BareResize);        // Menu_sub_463510
S3RE_CODE_CONSTANT std::uintptr_t kGetMemberDword10 = S3RE_CODE(0x0049f4d0, GetMemberDword10);        // (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGetMember4 = S3RE_CODE(0x00618250, Folded_GetMember4);              // Folded_GetMember4 (ours)
S3RE_CODE_CONSTANT std::uintptr_t kInternetHandleClose = S3RE_CODE(0x00618580, Win32_CInternetHandle_Close);     // Win32::CInternetHandle::Close
S3RE_CODE_CONSTANT std::uintptr_t kFtpThreadDestroy = S3RE_CODE(0x00466280, CFTPThread_Destroy);        // Menus::priv::CFTPThread::~CFTPThread
S3RE_CODE_CONSTANT std::uintptr_t kJmpThunk5befd0 = S3RE_CODE(0x005befd0, JmpThunk_5befd0);          // JmpThunk_5befd0
S3RE_CODE_CONSTANT std::uintptr_t kThreadDestroy = S3RE_CODE(0x0060dff0, Win32_CThread_Destroy);           // Win32::CThread::~CThread (ours)
S3RE_CODE_CONSTANT std::uintptr_t kCombinedStep = S3RE_CODE(0x0046dc60, CNetThread_MinActivePlayerStep);            // CNetThread::MinActivePlayerStep (ours)

constexpr std::int32_t kStatusIntervalMs = 2500;   // CNetThread_PostStatus's minimum interval
constexpr std::uint32_t kStatusDwords = 22;        // its message (0x58 bytes)

constexpr std::uint32_t kHandlePart = 4;           // the CWin32Handle part of the threads
constexpr std::uint32_t kFtpThreadPart = 0xac;     // CFTPThread's Win32::CThread part
constexpr std::uint32_t kFtpThreadPartD0 = 0xd0;   // the part JmpThunk_5befd0 gets
constexpr std::uint32_t kBounceHeaderExtra = 5;    // CNetBounceThread writes step + 5
constexpr std::uint32_t kCrcPolynomial = 0xedb88320u;
constexpr std::uint32_t kLocalPlayerType = 1;      // DirkPlayer +0x5c
constexpr std::uint32_t kSharedStateLeaving = 6;   // CMenuSharedData +8 (net state)

constexpr std::uint8_t kMessageKillPlayer = 5;     // the KillPlayer message's first byte
constexpr std::uint8_t kKillPlayerSize = 8;        // its third byte and its size
constexpr std::uint32_t kSendGuaranteed = 1;       // the send slot's second argument (probably a flag)
constexpr std::uint32_t kSlotSend = 4;             // the DirectPlay object's send slot

#pragma pack(push, 1)
// CNetBounceThread (the single-player echo thread): the fields used here.
struct BounceThread {
    std::uint8_t unk000[0x54];
    std::uint32_t event_file;  // +0x54 the CEventFile
    std::uint8_t unk058;
    std::uint8_t recording;    // +0x59
    std::uint8_t playing;      // +0x5a
    std::uint8_t unk05b[0x6c - 0x5b];
    std::uint32_t step;        // +0x6c
};
static_assert(offsetof(BounceThread, recording) == 0x59);
static_assert(offsetof(BounceThread, step) == 0x6c);

// CNetSession: the fields used here.
struct NetSession {
    std::uint8_t unk000[0xf8];
    std::uint32_t direct_play;    // +0xf8 the DirectPlay wrapper (slot 4: send)
    std::uint32_t remote_player;  // +0xfc a DirectX::CGameRemotePlayer, or 0
    std::uint8_t byte100;         // +0x100
    std::uint8_t byte101;         // +0x101
};
static_assert(offsetof(NetSession, remote_player) == 0xfc);
static_assert(offsetof(NetSession, byte101) == 0x101);

// A Watcom pointer vector as these helpers use it.
struct PtrVector {
    std::uint32_t vtable;    // +0x00
    std::uint32_t unk04;
    std::uint32_t data;      // +0x08 the entries (dwords)
    std::uint32_t capacity;  // +0x0c
    std::int32_t filled;     // +0x10
    std::int32_t length;     // +0x14
    std::uint32_t unk18;     // +0x18
};
static_assert(offsetof(PtrVector, unk18) == 0x18);

// Menus::CNetThread: the fields used here.
struct MenuNetThread {
    std::uint8_t unk000[0x44];
    std::uint32_t shared;    // +0x44 the CMenuSharedData
    std::uint32_t session;   // +0x48 the CNetSession
    std::uint8_t unk04c[0x54 - 0x4c];
    std::uint8_t list[0x6c - 0x54];  // +0x54 a WCIsvSList
    std::uint32_t timer;     // +0x6c a Win32::CTimer
};
static_assert(offsetof(MenuNetThread, list) == 0x54);
static_assert(offsetof(MenuNetThread, timer) == 0x6c);

// The FTP transfer object of 0x4653a0..0x4653d0 (unit of CFTPThread).
struct FtpTransfer {
    std::uint8_t unk000[8];
    std::uint8_t handle[0x18 - 8];  // +0x08 a Win32::CInternetHandle
    std::uint8_t part18[0x88 - 0x18];  // +0x18 an object whose +0x10 is read
    std::uint32_t offset88;         // +0x88
    std::uint8_t byte8c;            // +0x8c
};
static_assert(offsetof(FtpTransfer, offset88) == 0x88);
static_assert(offsetof(FtpTransfer, byte8c) == 0x8c);
#pragma pack(pop)

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using Member4 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);
using Std1 = std::uint32_t(__stdcall*)(std::uint32_t a);
using Std2 = std::uint32_t(__stdcall*)(std::uint32_t a, std::uint32_t b);
using DynamicCastFn = std::uint32_t(__cdecl*)(std::uint32_t object, std::uint32_t vfDelta, std::uintptr_t source,
                                              std::uintptr_t target, std::uint32_t isReference);

template <typename T>
T* As(std::uintptr_t self) {
    return reinterpret_cast<T*>(self);
}

std::uint32_t Call0(std::uintptr_t function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}
std::uint32_t Call1(std::uintptr_t function, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(function)(self, nullptr, a);
}
std::uint32_t Call3(std::uintptr_t function, std::uintptr_t self, std::uint32_t a, std::uint32_t b,
                    std::uint32_t c) {
    return reinterpret_cast<Member3>(function)(self, nullptr, a, b, c);
}

std::uintptr_t Settings() {
    return g_gameSettings.address();
}

// The thread deleting destructors: ECX is the handle part.
std::uintptr_t DeleteThreadAtPart(std::uintptr_t part, std::uint32_t flags, std::uintptr_t destructor,
                                  std::uint32_t partOffset) {
    Call0(destructor, part);
    const std::uintptr_t object = part - partOffset;
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(object));
    }
    return object;
}

// The shared OnExit of the two in-game network threads.
void FinishEventFile(std::uint8_t recording, std::uint8_t playing, std::uint32_t file, std::uint32_t headerValue) {
    if (recording != 0) {
        S3RE_CALL(kEventFileSetHeader, CEventFile_SetHeaderValue)(file, nullptr, headerValue);
        S3RE_CALL(kEventFileClose, CEventFile_Close)(file, nullptr);
    } else if (playing != 0) {
        S3RE_CALL(kEventFileClose, CEventFile_Close)(file, nullptr);
    }
}

// The Watcom vector assignments 0x472ad0 / 0x463b80.
std::uint32_t AssignPtrVector(std::uintptr_t self, std::uint32_t other, std::uintptr_t assignBase) {
    Call1(assignBase, self, other);
    PtrVector* const vector = As<PtrVector>(self);
    const PtrVector* const source = As<PtrVector>(other);
    vector->unk18 = source->unk18;
    if (vector->data != 0) {
        vector->length = source->length;
    } else {
        vector->length = 0;
    }
    return vector->data;
}

std::uint32_t LinkRecord(std::uintptr_t self, std::uint32_t linkOffset) {
    const std::uint32_t link = *As<std::uint32_t>(self + 0x0c);  // raw-ok: the list's link
    return link != 0 ? link - linkOffset : 0;
}

}  // namespace

// ---------------------------------------------------------------------------
// CNetThread / CNetBounceThread
// ---------------------------------------------------------------------------

// Purpose: Deletes the in-game network thread.
std::uint32_t __fastcall CNetThread_ScalarDeletingDestructor(std::uintptr_t part, void*, std::uint32_t flags) {
    return static_cast<std::uint32_t>(DeleteThreadAtPart(part, flags, kNetThreadDestroy, kHandlePart));
}

// Purpose: Deletes the single-player echo thread.
std::uint32_t __fastcall CNetBounceThread_ScalarDeletingDestructor(std::uintptr_t part, void*, std::uint32_t flags) {
    return static_cast<std::uint32_t>(DeleteThreadAtPart(part, flags, kBounceThreadDestroy, kHandlePart));
}

// Purpose: Deletes the menu's network thread.
std::uint32_t __fastcall MenuCNetThread_ScalarDeletingDestructor(std::uintptr_t part, void*, std::uint32_t flags) {
    return static_cast<std::uint32_t>(DeleteThreadAtPart(part, flags, kMenuNetThreadDestroy, kHandlePart));
}

// Purpose: The in-game network thread's shutdown: finishes the `-record`
// event file (its header gets the last step) or closes the `-play` one.
std::uint32_t __fastcall CNetThread_OnExit(std::uintptr_t self, void*) {
    const std::uint32_t result = S3RE_CALL(kGameThreadOnExit, DirectX_CGameThread_OnExit)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr);
    const NetThread* const thread = As<NetThread>(self);
    FinishEventFile(thread->recording, thread->playing, thread->event_file, thread->last_step);
    return result;
}

// Purpose: The echo thread's shutdown: finishes or closes the event file
// like CNetThread::OnExit.
std::uint32_t __fastcall CNetBounceThread_OnExit(std::uintptr_t self, void*) {
    const std::uint32_t result = S3RE_CALL(kGameThreadOnExit, DirectX_CGameThread_OnExit)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr);
    const BounceThread* const thread = As<BounceThread>(self);
    FinishEventFile(thread->recording, thread->playing, thread->event_file, thread->step + kBounceHeaderExtra);
    return result;
}

// Purpose: Marks the packet's player (probably as having answered) and
// re-evaluates the thread's state.
std::uint32_t __fastcall CNetThread_MarkPlayerAndUpdate(std::uintptr_t self, void*, std::uint32_t packet) {
    const std::uint8_t player = As<std::uint8_t>(packet)[1];
    As<NetThread>(self)->player_marks[player] = 1;
    return S3RE_CALL(kNetUpdate46e290, CNetThread_UpdatePlayerPresence)(self, nullptr);
}

// Purpose: Hands a packet to the logic thread's message queue.
std::uint32_t __fastcall CNetThread_PassToLogic(std::uintptr_t self, void*, std::uint32_t packet, std::uint32_t) {
    const std::uint32_t dwords = As<std::uint8_t>(packet)[2] >> 2;
    return S3RE_CALL_AS(kMessageQueuePush, MessageQueue_Push, Member3)(As<NetThread>(self)->from_net_queue,
                                                                       nullptr, packet, dwords, 1);
}

// Purpose: Builds the CRC-32 lookup table the thread checks packets with.
std::uint32_t __fastcall CNetThread_InitCrcTable(std::uintptr_t self, void*) {
    std::uint32_t value = 0;
    for (std::uint32_t index = 0; index < 256; ++index) {
        value = index;
        for (int bit = 0; bit < 8; ++bit) {
            value = (value & 1) != 0 ? (value >> 1) ^ kCrcPolynomial : value >> 1;
        }
        As<NetThread>(self)->crc_table[index] = value;
    }
    return value;
}

// Purpose: The CRC-32 of a packet (given in dwords).
std::uint32_t __fastcall CNetThread_Crc32(std::uintptr_t self, void*, std::uint32_t data, std::int32_t dwords) {
    const NetThread* const thread = As<NetThread>(self);
    const std::uint8_t* const bytes = As<std::uint8_t>(data);
    const std::int32_t size = static_cast<std::int32_t>(static_cast<std::uint32_t>(dwords) * 4);
    std::uint32_t crc = 0xffffffffu;
    for (std::int32_t i = 0; i < size; ++i) {
        crc = (crc >> 8) ^ thread->crc_table[(bytes[i] ^ crc) & 0xff];
    }
    return ~crc;
}

// ---------------------------------------------------------------------------
// CNetSession
// ---------------------------------------------------------------------------

// Purpose: Deletes a network session.
std::uint32_t __fastcall CNetSession_ScalarDeletingDestructor(std::uintptr_t self, void*, std::uint32_t flags) {
    S3RE_CALL(kNetSessionDestroy, CNetSession_Destroy)(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(self));
    }
    return static_cast<std::uint32_t>(self);
}

// Purpose: The session's remote player (the game's other side), if known.
std::uint32_t __fastcall CNetSession_RemotePlayer(std::uintptr_t self, void*) {
    return As<NetSession>(self)->remote_player;
}

// Purpose: Forgets the remote player; probably the session's reaction to a
// lost connection (the host side tells the game settings).
std::uint32_t __fastcall CNetSession_vf11(std::uintptr_t self, void*, std::uint32_t) {
    NetSession* const session = As<NetSession>(self);
    const std::uint8_t flag = session->byte100;
    session->remote_player = 0;
    if (flag == 0) {
        session->byte101 = 1;
    } else {
        S3RE_CALL(kSetMemberByte7CToOne, SetMemberByte7CToOne)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(Settings())), nullptr, 1);  // keeps EAX
    }
    return flag;  // AL; the rest of EAX is the caller's in the original
}

// Purpose: Remembers the first remote game player the session hears from.
std::uint32_t __fastcall CNetSession_RememberRemotePlayer(std::uintptr_t self, void*, std::uint32_t player) {
    NetSession* const session = As<NetSession>(self);
    if (session->remote_player == 0) {
        session->remote_player = S3RE_CALL_AS(kDynamicCast, msvc6::Rtti_DynamicCast, DynamicCastFn)(
            player, 0, type_descriptor::kDirectXCPlayer, type_descriptor::kDirectXCGameRemotePlayer, 0);
    }
    return session->remote_player;
}

// Purpose: Sends a KillPlayer message (a player is thrown out of the game)
// to one network player.
std::uint32_t __fastcall CNetSession_SendKillPlayer(std::uintptr_t self, void*, std::uint32_t to,
                                                    std::uint32_t target, std::uint32_t reason) {
    // Bytes 3 and 5..7 are uninitialized stack in the original; ours sends 0.
    std::uint8_t message[kKillPlayerSize] = {};
    message[0] = kMessageKillPlayer;
    message[1] = static_cast<std::uint8_t>(reason);
    message[2] = kKillPlayerSize;
    message[4] = static_cast<std::uint8_t>(target);
    GameDebugLog(texts::kNetSendKillPlayer, reason, target);
    const std::uint32_t directPlay = As<NetSession>(self)->direct_play;
    const std::uint32_t* const vtable = *As<std::uint32_t*>(directPlay);
    return reinterpret_cast<Member4>(vtable[kSlotSend])(directPlay, nullptr, to, kSendGuaranteed,
                                                        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(message)),
                                                        kKillPlayerSize);
}

// Purpose: Throws a player out of the network game.
std::uint32_t __fastcall CNetSession_KillPlayer(std::uintptr_t self, void*, std::uint32_t target,
                                                std::uint32_t reason) {
    const std::uint32_t to = S3RE_CALL(kNetPlayerOfId, NetPlayerOfId)(target);
    return S3RE_CALL(kSendKillPlayer, CNetSession_SendKillPlayer)(self, nullptr, to, target, reason);
}

// Purpose: The network player object of the game setup with this id.
std::uint32_t __stdcall NetPlayerOfId(std::uint32_t id) {
    const std::uint32_t setup = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(S3RE_CALL(kPlayerSetupById, GameSettings_PlayerSetupById)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr, id)));
    return S3RE_CALL(kSetupNetPlayer, DirkPlayer_NetPlayer)(setup, nullptr);
}

// Purpose: Tells whether a network player id belongs to the local player.
std::uint32_t __stdcall Net_IsLocalPlayerId(std::uint32_t id) {
    const std::uint32_t player = id & 0xff;
    if ((S3RE_CALL(kHasPlayerId, GameSettings_HasPlayerId)(
             reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr, player) &
         0xff) == 0) {
        return 0;
    }
    const std::uint32_t setup = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(S3RE_CALL(kPlayerSetupById, GameSettings_PlayerSetupById)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr, player)));
    return S3RE_CALL(kSetupType, GetMemberDword5C)(reinterpret_cast<void*>(static_cast<std::uintptr_t>(setup)),
                                                   nullptr) == kLocalPlayerType
               ? 1
               : 0;
}

// Purpose: Net_sub_5bb910 with 0 (probably a session query or close).
std::uint32_t __fastcall Net_CallSession5bb910(std::uintptr_t self, void*) {
    return S3RE_CALL(kSession5bb910, DirectX_CGameNetSession_OpenFromLobby)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, 0);
}

// Purpose: The record of a list's link (its link at +0x20), or none.
std::uint32_t __fastcall Net_IsvListFirst20(std::uintptr_t self, void*) {
    return LinkRecord(self, 0x20);
}

// Purpose: The record of a list's link (its link at +0xc), or none.
std::uint32_t __fastcall Net_IsvListFirst0c(std::uintptr_t self, void*) {
    return LinkRecord(self, 0x0c);
}

// Purpose: Initializes a two-dword link from a value (probably a list
// node's constructor).
std::uint32_t __fastcall Net_LinkInit(std::uintptr_t self, void*, std::uint32_t source) {
    std::uint32_t* const link = As<std::uint32_t>(self);
    link[0] = 0;
    link[1] = *As<std::uint32_t>(source);
    return static_cast<std::uint32_t>(self);
}

// Purpose: Skip-list key comparison (key 0x20 before the link) for ==.
std::uint32_t __stdcall Net_EqualsKey20(std::uint32_t link, std::uint32_t key) {
    return *As<std::uint32_t>(link - 0x20) == *As<std::uint32_t>(key) ? 1 : 0;
}

// Purpose: Skip-list key comparison (key 0x20 before the link) for <.
std::uint32_t __stdcall Net_LessKey20(std::uint32_t link, std::uint32_t key) {
    return *As<std::uint32_t>(link - 0x20) < *As<std::uint32_t>(key) ? 1 : 0;
}

// Purpose: Key comparison of two unsigned keys for <.
std::uint32_t __stdcall Net_LessKey(std::uint32_t a, std::uint32_t b) {
    return *As<std::uint32_t>(a) < *As<std::uint32_t>(b) ? 1 : 0;
}

// Purpose: Inserts the record of a link (0x20 before it); 1 on success.
std::uint32_t __fastcall Net_InsertRecord20(std::uintptr_t self, void*, std::uint32_t link) {
    return S3RE_CALL(kSkipBaseInsert, watcom::WCSkipNonTempBase_BaseInsert)(
               reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, link - 0x20) != 0
               ? 1
               : 0;
}

// Purpose: Assignment of a WCValOrderedVector<DirectX::CConnectionShortcut> (0x40-byte elements).
std::uint32_t __fastcall ConnectionShortcutVector_Assign(std::uintptr_t self, void*, std::uint32_t other) {
    return AssignPtrVector(self, other, kNetVectorAssignBase);
}

// Purpose: Assignment of a WCValOrderedVector<DirectX::CRunningSession> (0x60-byte elements; the session list).
std::uint32_t __fastcall RunningSessionVector_Assign(std::uintptr_t self, void*, std::uint32_t other) {
    return AssignPtrVector(self, other, kMenuVectorAssignBase);
}

// Purpose: Removes one entry of a Watcom pointer vector and returns it.
std::uint32_t __fastcall Net_PtrVectorRemoveAt(std::uintptr_t self, void*, std::int32_t index) {
    PtrVector* const vector = As<PtrVector>(self);
    std::uint32_t* const data = As<std::uint32_t>(vector->data);
    const std::uint32_t removed = data[index];
    for (std::int32_t i = index; i < vector->length - 1; ++i) {
        std::uint32_t* const entries = As<std::uint32_t>(vector->data);  // re-read each step, as the original
        entries[i] = entries[i + 1];
    }
    --vector->length;
    --vector->filled;
    return removed;
}

// ---------------------------------------------------------------------------
// Menus::CNetThread and the FTP thread
// ---------------------------------------------------------------------------

// Purpose: The menu network thread's shutdown: drops its pending entries
// and stops its timer.
std::uint32_t __fastcall MenuCNetThread_OnExit(std::uintptr_t self, void*) {
    MenuNetThread* const thread = As<MenuNetThread>(self);
    Call0(kListClearAndDestroy, reinterpret_cast<std::uintptr_t>(thread->list));
    Call0(kTimerStop, thread->timer);
    return Call0(kGameThreadOnExit, self);
}

// Purpose: Leaves the network session for the menus (net state 6).
std::uint32_t __fastcall Menu_LeaveSessionState(std::uintptr_t self, void*) {
    const MenuNetThread* const thread = As<MenuNetThread>(self);
    Call1(kBeginNetOperation, thread->shared, 0);
    Call0(kNetSession471510, thread->session);
    {
        std::uint32_t lock = 0;
        const std::uintptr_t lockAddress = reinterpret_cast<std::uintptr_t>(&lock);
        Call1(kLockConstruct, lockAddress, Call0(kGetLock, thread->shared));
        *As<std::uint32_t>(thread->shared + 8) = kSharedStateLeaving;  // raw-ok: CMenuSharedData +8 net state
        Call0(kLockDestroy, lockAddress);
    }
    return Call1(kEndNetOperation, thread->shared, 0);
}

// Purpose: Takes the entry with a key out of a waitable list; returns its
// value (+4), or 0.
std::uint32_t __fastcall Menu_RemoveWaitable(std::uintptr_t self, void*, std::uint32_t key) {
    const std::uint32_t node = Call1(kListGet, self, key);
    if (node == 0) {
        return 0;
    }
    const std::uint32_t value = As<std::uint32_t>(node)[1];
    const std::uint32_t* const vtable = *As<std::uint32_t*>(self);
    reinterpret_cast<Member1>(vtable[1])(self, nullptr, node);
    return value;
}

// Purpose: Compares two waitables by handle (a list predicate).
std::uint32_t __stdcall Menu_SameWaitable(std::uint32_t a, std::uint32_t b) {
    return Call1(kWaitableIsSame, *As<std::uint32_t>(a), *As<std::uint32_t>(b));
}

// Purpose: Extends a Watcom vector's filled part with zeroed entries up to
// n.
std::uint32_t __fastcall Menu_VectorGrowZeroed(std::uintptr_t self, void*, std::int32_t n) {
    PtrVector* const vector = As<PtrVector>(self);
    if (n < vector->filled) {
        return 0;  // the caller's EAX in the original; no caller reads it
    }
    std::uint32_t* const entries = As<std::uint32_t>(vector->data);
    for (std::int32_t i = vector->filled; i <= n; ++i) {
        entries[i] = 0;
    }
    vector->filled = n + 1;
    return 0;
}

// Purpose: Resizes the vector of running sessions, clamping its length.
std::uint32_t __fastcall RunningSessionVector_Resize(std::uintptr_t self, void*, std::uint32_t n) {
    const std::uint32_t result = Call1(kBareResize463510, self, n);
    PtrVector* const vector = As<PtrVector>(self);
    if (result != 0 && static_cast<std::uint32_t>(vector->length) > n) {
        vector->length = static_cast<std::int32_t>(n);
    }
    return result;
}

// Purpose: The FTP transfer's position (its stream's +0x10 plus the start
// offset; probably).
std::uint32_t __fastcall Menu_FtpPosition(std::uintptr_t self, void*) {
    FtpTransfer* const transfer = As<FtpTransfer>(self);
    return Call0(kGetMemberDword10, reinterpret_cast<std::uintptr_t>(transfer->part18)) + transfer->offset88;
}

// Purpose: A flag of the FTP transfer (AL only).
std::uint32_t __fastcall Menu_FtpByte8C(std::uintptr_t self, void*) {
    return As<FtpTransfer>(self)->byte8c;
}

// Purpose: Closes the FTP transfer's internet handle if it is open.
std::uint32_t __fastcall Menu_FtpCloseHandle(std::uintptr_t self, void*) {
    const std::uintptr_t handle = reinterpret_cast<std::uintptr_t>(As<FtpTransfer>(self)->handle);
    const std::uint32_t open = Call0(kGetMember4, handle);
    if (open == 0) {
        return open;
    }
    return Call0(kInternetHandleClose, handle);
}

// Purpose: Deletes the FTP thread (called through its thread part).
std::uint32_t __fastcall CFTPThread_ScalarDeletingDestructor(std::uintptr_t part, void*, std::uint32_t flags) {
    const std::uintptr_t object = part - kFtpThreadPart;
    Call0(kFtpThreadDestroy, part);
    Call0(kJmpThunk5befd0, object + kFtpThreadPartD0);
    Call0(kThreadDestroy, part);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(object));
    }
    return static_cast<std::uint32_t>(object);
}

// Purpose: Handles a player's "current step" network message: raises that
// player's step and notes when the step all players reached moved on.
std::uint32_t __fastcall CNetThread_OnNetCurrentStep(std::uintptr_t self, void*, std::uint32_t message,
                                                     std::uint32_t player) {
    NetThread* const thread = As<NetThread>(self);
    if (thread->ttp_refused != 0) {
        if (thread->debug_log != 0) {
            GameDebugLog(texts::kNetCurrentStepRefused);
        }
        return 0;
    }
    const std::uint32_t step = *reinterpret_cast<const std::uint32_t*>(message + 4);  // raw-ok: message +4, the step
    if (thread->debug_log != 0) {
        GameDebugLog(texts::kNetOnNetCurrentStep, step, thread->player_steps[player]);
    }
    const std::uint32_t before = Call0(kCombinedStep, self);
    if (thread->player_steps[player] <= step) {
        thread->player_steps[player] = step;
    }
    if (Call0(kCombinedStep, self) != before) {
        thread->step_changed = 1;
    }
    return 0;
}

// Purpose: Passes a network status message on to the logic thread, at most
// every 2.5 seconds, with the reported player's step and delay filled in.
std::uint32_t __fastcall CNetThread_PostStatus(std::uintptr_t self, void*, std::uint32_t message) {
    NetThread* const thread = As<NetThread>(self);
    std::uint32_t copy[kStatusDwords];
    std::memcpy(copy, reinterpret_cast<const void*>(message), sizeof(copy));
    if (static_cast<std::int32_t>(thread->now - thread->last_status - kStatusIntervalMs) < 0) {
        return 0;
    }
    auto* const words = reinterpret_cast<std::uint16_t*>(copy);
    if (thread->status_zero != 0) {
        words[2] = 0;
        words[3] = 0;
    } else {
        const std::uint32_t player = thread->status_player;
        words[2] = static_cast<std::uint16_t>(thread->average_ping[player]);
        words[3] = static_cast<std::uint16_t>(thread->now - thread->player_times[player]);
    }
    Call3(kMessageQueuePush, thread->from_net_queue, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(copy)),
          kStatusDwords, 0);
    thread->last_status = thread->now;
    return 0;
}

S3RE_HOOK(0x0046d610, CNetThread_OnNetCurrentStep, Member2, Original_CNetThread_OnNetCurrentStep,
          CNetThread_OnNetCurrentStep);
S3RE_HOOK(0x0046db40, CNetThread_PostStatus, Member1, Original_CNetThread_PostStatus, CNetThread_PostStatus);
S3RE_HOOK(0x0046a390, CNetThread_ScalarDeletingDestructor, Member1, Original_CNetThread_ScalarDeletingDestructor,
          CNetThread_ScalarDeletingDestructor);
S3RE_HOOK(0x0046f610, CNetBounceThread_ScalarDeletingDestructor, Member1,
          Original_CNetBounceThread_ScalarDeletingDestructor, CNetBounceThread_ScalarDeletingDestructor);
S3RE_HOOK(0x0045f030, MenuCNetThread_ScalarDeletingDestructor, Member1,
          Original_MenuCNetThread_ScalarDeletingDestructor, MenuCNetThread_ScalarDeletingDestructor);
S3RE_HOOK(0x0046ab00, CNetThread_OnExit, Member0, Original_CNetThread_OnExit, CNetThread_OnExit);
S3RE_HOOK(0x0046f6b0, CNetBounceThread_OnExit, Member0, Original_CNetBounceThread_OnExit, CNetBounceThread_OnExit);
S3RE_HOOK(0x0046c6c0, CNetThread_MarkPlayerAndUpdate, Member1, Original_CNetThread_MarkPlayerAndUpdate,
          CNetThread_MarkPlayerAndUpdate);
S3RE_HOOK(0x0046c8b0, CNetThread_PassToLogic, Member2, Original_CNetThread_PassToLogic, CNetThread_PassToLogic);
S3RE_HOOK(0x0046dc20, CNetThread_InitCrcTable, Member0, Original_CNetThread_InitCrcTable, CNetThread_InitCrcTable);
using CrcFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t data, std::int32_t dwords);
S3RE_HOOK(0x0046dbd0, CNetThread_Crc32, CrcFn, Original_CNetThread_Crc32, CNetThread_Crc32);
S3RE_HOOK(0x0046fab0, CNetSession_ScalarDeletingDestructor, Member1, Original_CNetSession_ScalarDeletingDestructor,
          CNetSession_ScalarDeletingDestructor);
S3RE_HOOK(0x00470df0, CNetSession_RemotePlayer, Member0, Original_CNetSession_RemotePlayer, CNetSession_RemotePlayer);
S3RE_HOOK(0x00470b10, CNetSession_vf11, Member1, Original_CNetSession_vf11, CNetSession_vf11);
S3RE_HOOK(0x004714d0, CNetSession_RememberRemotePlayer, Member1, Original_CNetSession_RememberRemotePlayer,
          CNetSession_RememberRemotePlayer);
S3RE_HOOK(0x00471800, CNetSession_SendKillPlayer, Member3, Original_CNetSession_SendKillPlayer,
          CNetSession_SendKillPlayer);
S3RE_HOOK(0x004717e0, CNetSession_KillPlayer, Member2, Original_CNetSession_KillPlayer, CNetSession_KillPlayer);
S3RE_HOOK(0x00471590, NetPlayerOfId, Std1, Original_NetPlayerOfId, NetPlayerOfId);
S3RE_HOOK(0x00470440, Net_IsLocalPlayerId, Std1, Original_Net_IsLocalPlayerId, Net_IsLocalPlayerId);
S3RE_HOOK(0x00470160, Net_CallSession5bb910, Member0, Original_Net_CallSession5bb910, Net_CallSession5bb910);
S3RE_HOOK(0x00473100, Net_IsvListFirst20, Member0, Original_Net_IsvListFirst20, Net_IsvListFirst20);
S3RE_HOOK(0x00473110, Net_IsvListFirst0c, Member0, Original_Net_IsvListFirst0c, Net_IsvListFirst0c);
S3RE_HOOK(0x00473270, Net_LinkInit, Member1, Original_Net_LinkInit, Net_LinkInit);
S3RE_HOOK(0x00472020, Net_EqualsKey20, Std2, Original_Net_EqualsKey20, Net_EqualsKey20);
S3RE_HOOK(0x00472040, Net_LessKey20, Std2, Original_Net_LessKey20, Net_LessKey20);
S3RE_HOOK(0x00472420, Net_LessKey, Std2, Original_Net_LessKey, Net_LessKey);
S3RE_HOOK(0x00472100, Net_InsertRecord20, Member1, Original_Net_InsertRecord20, Net_InsertRecord20);
S3RE_HOOK(0x00472ad0, ConnectionShortcutVector_Assign, Member1, Original_ConnectionShortcutVector_Assign, ConnectionShortcutVector_Assign);
S3RE_HOOK(0x00463b80, RunningSessionVector_Assign, Member1, Original_RunningSessionVector_Assign, RunningSessionVector_Assign);
using IndexFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::int32_t index);
S3RE_HOOK(0x004730c0, Net_PtrVectorRemoveAt, IndexFn, Original_Net_PtrVectorRemoveAt, Net_PtrVectorRemoveAt);
S3RE_HOOK(0x0045f4a0, MenuCNetThread_OnExit, Member0, Original_MenuCNetThread_OnExit, MenuCNetThread_OnExit);
S3RE_HOOK(0x004619d0, Menu_LeaveSessionState, Member0, Original_Menu_LeaveSessionState, Menu_LeaveSessionState);
S3RE_HOOK(0x00462ff0, Menu_RemoveWaitable, Member1, Original_Menu_RemoveWaitable, Menu_RemoveWaitable);
S3RE_HOOK(0x004628d0, Menu_SameWaitable, Std2, Original_Menu_SameWaitable, Menu_SameWaitable);
S3RE_HOOK(0x00463960, Menu_VectorGrowZeroed, IndexFn, Original_Menu_VectorGrowZeroed, Menu_VectorGrowZeroed);
S3RE_HOOK(0x00463bc0, RunningSessionVector_Resize, Member1, Original_RunningSessionVector_Resize, RunningSessionVector_Resize);
S3RE_HOOK(0x004653a0, Menu_FtpPosition, Member0, Original_Menu_FtpPosition, Menu_FtpPosition);
S3RE_HOOK(0x004653c0, Menu_FtpByte8C, Member0, Original_Menu_FtpByte8C, Menu_FtpByte8C);
S3RE_HOOK(0x004653d0, Menu_FtpCloseHandle, Member0, Original_Menu_FtpCloseHandle, Menu_FtpCloseHandle);
S3RE_HOOK(0x00466240, CFTPThread_ScalarDeletingDestructor, Member1, Original_CFTPThread_ScalarDeletingDestructor,
          CFTPThread_ScalarDeletingDestructor);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the object at kThis in a random buffer,
// callees recording stubs, pointer arguments into the buffer. Compared: EAX
// (masked where the original leaves the caller's bits), the calls, the
// whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uint32_t kDebugLog = 0x00428720;
constexpr std::size_t kOther = 0x2800;      // a second object / argument area
constexpr std::size_t kDataArea = 0x3000;   // vector data (0x200 bytes)

std::uint32_t Ptr(std::uintptr_t base, std::size_t offset) {
    return static_cast<std::uint32_t>(base + offset);
}

void NoSetup(test::Rng&, std::uint8_t*) {}

// A Watcom vector at kThis (and one at kOther) with data at kDataArea:
// small counts, data pointer sometimes 0.
void VectorSetup(test::Rng& r, std::uint8_t* b) {
    for (const std::size_t at : {kThis, kOther}) {
        kit::FakeObject(b, at);
        if (r.Chance(1, 5)) {
            kit::Put(b, at + 8, 0);
        } else {
            kit::Link(b, at + 8, kDataArea);
        }
        kit::Put(b, at + 0x10, static_cast<std::uint32_t>(r.Range(-2, 30)));
        kit::Put(b, at + 0x14, static_cast<std::uint32_t>(r.Range(-2, 30)));
    }
}

// The session's DirectPlay object at kOther with the fake vtable (slot 4: 4
// arguments, see FakeSendVtable).
std::uint32_t g_sendVtable[8];

std::uint32_t SendEffect(const kit::Call& call, const std::uint32_t* raw) {
    if (call.callee != kit::kVirtualId + 4 * kSlotSend) {
        return call.callee ^ call.args[0];
    }
    // The message's defined bytes go into EAX (its others are undefined).
    const auto* message = reinterpret_cast<const std::uint8_t*>(raw[2]);
    return call.args[0] * 31 + call.args[1] + (message[0] | message[1] << 8 | message[2] << 16) +
           (static_cast<std::uint32_t>(message[4]) << 24) + raw[3] * 7;
}

template <typename Fn, typename Call>
void Pair(test::Context& ctx, const char* name, int cases, void (*setup)(test::Rng&, std::uint8_t*), Fn original,
          Fn ours, Call call, std::uint32_t mask = 0xffffffffu, kit::Effect effect = nullptr) {
    kit::Compare(
        ctx, name, cases, setup, [&](std::uintptr_t base, test::Rng& r) { return call(original, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, mask, effect);
}

struct Functions {
    Member1 netDeleting = &CNetThread_ScalarDeletingDestructor;
    Member0 netOnExit = &CNetThread_OnExit;
    Member0 bounceOnExit = &CNetBounceThread_OnExit;
    Member0 initCrc = &CNetThread_InitCrcTable;
    CrcFn crc = &CNetThread_Crc32;
    Member3 sendKill = &CNetSession_SendKillPlayer;
    IndexFn removeAt = &Net_PtrVectorRemoveAt;
    IndexFn growZeroed = &Menu_VectorGrowZeroed;
    Member1 vectorAssign = &ConnectionShortcutVector_Assign;
    Member2 currentStep = &CNetThread_OnNetCurrentStep;
    Member1 postStatus = &CNetThread_PostStatus;
};

// OnNetCurrentStep: player 0..7, the flags random; the combined step stub
// returns the sum of the player steps (so a raised step can change it).
void CurrentStepSetup(test::Rng& r, std::uint8_t* b) {
    b[kThis + 0x30c] = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(r.Next32());  // raw-ok: test setup
    b[kThis + 0x88] = r.Chance(1, 2) ? 0 : 1;                                        // raw-ok: test setup
    for (int i = 0; i < 8; ++i) {
        kit::Put(b, kThis + 0x1d4 + 4 * i, r.Chance(1, 4) ? r.Next32() : r.Below(40));  // raw-ok: test setup
    }
    kit::Put(b, kOther + 4, r.Chance(1, 4) ? r.Next32() : r.Below(40));
}
std::uint32_t CombinedStepEffect(const kit::Call& call, const std::uint32_t*) {
    if (call.callee != kCombinedStep) {
        return call.callee;
    }
    std::uint32_t sum = 0;
    for (int i = 0; i < 8; ++i) {
        sum += *reinterpret_cast<const std::uint32_t*>(kit::Current().base + kThis + 0x1d4 + 4 * i);  // raw-ok: test
    }
    return sum;
}
// PostStatus: the time difference around 2500, player 0..15.
void StatusSetup(test::Rng& r, std::uint8_t* b) {
    const std::uint32_t now = r.Next32();
    kit::Put(b, kThis + 0x378, now);                                                // raw-ok: test setup
    kit::Put(b, kThis + 0xe74, now - 2500 + static_cast<std::uint32_t>(r.Range(-300, 300)) *  // raw-ok: test setup
                                             (r.Chance(1, 8) ? 0x100000u : 1u));
    b[kThis + 0xa4] = r.Chance(1, 3) ? 1 : 0;                                       // raw-ok: test setup
    kit::Put(b, kThis + 0xa8, r.Below(16));                                         // raw-ok: test setup
}
// The pushed message by contents (all 22 dwords).
std::uint32_t PushEffect(const kit::Call& call, const std::uint32_t* raw) {
    if (call.callee != kMessageQueuePush) {
        return call.callee;
    }
    std::uint32_t hash = raw[1] * 7 + raw[2];
    for (std::uint32_t i = 0; i < kStatusDwords; ++i) {
        hash = hash * 31 + reinterpret_cast<const std::uint32_t*>(raw[0])[i];
    }
    return hash;
}

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    const auto m0 = [](Member0 fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis, nullptr); };
    const auto part4 = [](Member1 fn, std::uintptr_t base, test::Rng& r) {
        return fn(base + kThis + kHandlePart, nullptr, r.Next32());
    };
    {
        kit::Stubs stubs;
        stubs.This<kNetThreadDestroy, 0>()
            .This<kBounceThreadDestroy, 0>()
            .This<kMenuNetThreadDestroy, 0>()
            .This<kNetSessionDestroy, 0>()
            .This<kFtpThreadDestroy, 0>()
            .This<kJmpThunk5befd0, 0>()
            .This<kThreadDestroy, 0>()
            .Cdecl<msvc6::kOperatorDelete, 1>();
        Pair(ctx, "CNetThread deleting", cases, NoSetup, Original_CNetThread_ScalarDeletingDestructor,
             f.netDeleting, part4);
        Pair(ctx, "CNetBounceThread deleting", cases, NoSetup, Original_CNetBounceThread_ScalarDeletingDestructor,
             Member1{&CNetBounceThread_ScalarDeletingDestructor}, part4);
        Pair(ctx, "Menus::CNetThread deleting", cases, NoSetup, Original_MenuCNetThread_ScalarDeletingDestructor,
             Member1{&MenuCNetThread_ScalarDeletingDestructor}, part4);
        Pair(ctx, "CNetSession deleting", cases, NoSetup, Original_CNetSession_ScalarDeletingDestructor,
             Member1{&CNetSession_ScalarDeletingDestructor},
             [](Member1 fn, std::uintptr_t base, test::Rng& r) { return fn(base + kThis, nullptr, r.Next32()); });
        Pair(ctx, "CFTPThread deleting", cases, NoSetup, Original_CFTPThread_ScalarDeletingDestructor,
             Member1{&CFTPThread_ScalarDeletingDestructor}, [](Member1 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis + kFtpThreadPart, nullptr, r.Next32());
             });
    }
    {
        kit::Stubs stubs;
        stubs.This<kGameThreadOnExit, 0>().This<kEventFileSetHeader, 1>().This<kEventFileClose, 0>();
        const auto netFlags = [](test::Rng& r, std::uint8_t* b) {
            b[kThis + 0x89] = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(r.Range(1, 255));
            b[kThis + 0x8a] = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(r.Range(1, 255));
        };
        const auto bounceFlags = [](test::Rng& r, std::uint8_t* b) {
            b[kThis + 0x59] = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(r.Range(1, 255));
            b[kThis + 0x5a] = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(r.Range(1, 255));
        };
        Pair(ctx, "CNetThread::OnExit", cases, netFlags,
             Original_CNetThread_OnExit, f.netOnExit, m0, 0);
        Pair(ctx, "CNetBounceThread::OnExit", cases, bounceFlags,
             Original_CNetBounceThread_OnExit, f.bounceOnExit, m0, 0);
        stubs.This<kListClearAndDestroy, 0>().This<kTimerStop, 0>();
        Pair(ctx, "Menus::CNetThread::OnExit", cases, NoSetup, Original_MenuCNetThread_OnExit,
             Member0{&MenuCNetThread_OnExit}, m0);
    }
    {
        kit::Stubs stubs;
        stubs.This<kNetUpdate46e290, 0>().This<kMessageQueuePush, 3>();
        Pair(ctx, "MarkPlayerAndUpdate", cases, NoSetup, Original_CNetThread_MarkPlayerAndUpdate,
             Member1{&CNetThread_MarkPlayerAndUpdate}, [](Member1 fn, std::uintptr_t base, test::Rng&) {
                 return fn(base + kThis - 0x200, nullptr, Ptr(base, kOther));  // marks inside the buffer
             });
        Pair(ctx, "PassToLogic", cases, NoSetup, Original_CNetThread_PassToLogic, Member2{&CNetThread_PassToLogic},
             [](Member2 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, Ptr(base, kOther), r.Next32());
             });
        Pair(ctx, "PostStatus", cases * 3, StatusSetup, Original_CNetThread_PostStatus, f.postStatus,
             [](Member1 fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis, nullptr, Ptr(base, kOther)); },
             0, PushEffect);
    }
    // OnNetCurrentStep logs with 1 or 3 arguments: one stub scope per path.
    for (const bool refused : {true, false}) {
        kit::Stubs stubs;
        stubs.This<kCombinedStep, 0>();
        if (refused) {
            stubs.Cdecl<kDebugLog, 1>();
        } else {
            stubs.Cdecl<kDebugLog, 3>();
        }
        Pair(ctx, refused ? "OnNetCurrentStep (refused)" : "OnNetCurrentStep", cases * 3,
             refused ? +[](test::Rng& r, std::uint8_t* b) {
                 CurrentStepSetup(r, b);
                 b[kThis + 0x30c] = 1;  // raw-ok: test setup
             }
                     : +[](test::Rng& r, std::uint8_t* b) {
                           CurrentStepSetup(r, b);
                           b[kThis + 0x30c] = 0;  // raw-ok: test setup
                       },
             Original_CNetThread_OnNetCurrentStep, f.currentStep,
             [](Member2 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, Ptr(base, kOther), r.Below(8));
             },
             0, CombinedStepEffect);
    }
    // The CRC table is at +0xe78 (0x400 bytes): `this` lies at the buffer's start.
    Pair(ctx, "InitCrcTable", cases, NoSetup, Original_CNetThread_InitCrcTable, f.initCrc,
         [](Member0 fn, std::uintptr_t base, test::Rng&) { return fn(base, nullptr); });
    Pair(ctx, "Crc32", cases, NoSetup, Original_CNetThread_Crc32, f.crc, [](CrcFn fn, std::uintptr_t base,
                                                                             test::Rng& r) {
        const std::int32_t dwords = r.Chance(1, 8) ? -r.Range(1, 5) : r.Range(0, 0x100);
        return fn(base, nullptr, Ptr(base, kOther), dwords);
    });
    {
        kit::Stubs stubs;
        stubs.This<kSetMemberByte7CToOne, 1>().Cdecl<kDynamicCast, 5>();
        Pair(ctx, "CNetSession::RemotePlayer", cases, NoSetup, Original_CNetSession_RemotePlayer,
             Member0{&CNetSession_RemotePlayer}, m0);
        Pair(ctx, "CNetSession::vf11", cases,
             [](test::Rng& r, std::uint8_t* b) { b[kThis + 0x100] = r.Chance(1, 2) ? 0 : 1; },
             Original_CNetSession_vf11, Member1{&CNetSession_vf11},
             [](Member1 fn, std::uintptr_t base, test::Rng& r) { return fn(base + kThis, nullptr, r.Next32()); },
             0);  // EAX: SetMemberByte7CToOne keeps EAX (its stub doesn't); the emulator spec compares AL
        Pair(ctx, "RememberRemotePlayer", cases,
             [](test::Rng& r, std::uint8_t* b) {
                 if (r.Chance(1, 2)) {
                     kit::Put(b, kThis + 0xfc, 0);
                 }
             },
             Original_CNetSession_RememberRemotePlayer, Member1{&CNetSession_RememberRemotePlayer},
             [](Member1 fn, std::uintptr_t base, test::Rng& r) { return fn(base + kThis, nullptr, r.Next32()); });
    }
    {
        kit::Stubs stubs;
        stubs.Cdecl<kDebugLog, 3>().Std<kNetPlayerOfId, 1>();
        const auto sessionSetup = [](test::Rng&, std::uint8_t* b) {
            kit::Link(b, kThis + 0xf8, kOther);
            kit::Link(b, kOther, 0x3800);
            std::memcpy(b + 0x3800, g_sendVtable, sizeof(g_sendVtable));
        };
        g_sendVtable[kSlotSend] = reinterpret_cast<std::uint32_t>(&kit::ThisStub<kit::kVirtualId + 4 * kSlotSend, 0, 1, 2, 3>);
        Pair(ctx, "SendKillPlayer", cases, sessionSetup, Original_CNetSession_SendKillPlayer, f.sendKill,
             [](Member3 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, r.Next32(), r.Next32(), r.Next32());
             },
             0xffffffffu, &SendEffect);
        stubs.This<kSendKillPlayer, 3>();
        Pair(ctx, "KillPlayer", cases, NoSetup, Original_CNetSession_KillPlayer, Member2{&CNetSession_KillPlayer},
             [](Member2 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, r.Next32(), r.Next32());
             });
    }
    {
        kit::Stubs stubs;
        stubs.This<kPlayerSetupById, 1>().This<kSetupNetPlayer, 0>().This<kSetupType, 0>().This<kHasPlayerId, 1>();
        Pair(ctx, "NetPlayerOfId", cases, NoSetup, Original_NetPlayerOfId, Std1{&NetPlayerOfId},
             [](Std1 fn, std::uintptr_t, test::Rng& r) { return fn(r.Next32()); });
        // The stubs' results: HasPlayerId's AL and the type random, so both branches run.
        const kit::Effect choose = [](const kit::Call& call, const std::uint32_t* raw) -> std::uint32_t {
            const std::uint32_t h = call.args[0] * 2654435761u + call.callee;
            if (call.callee == kSetupType) {
                return (h >> 7) % 3;
            }
            return call.callee == kHasPlayerId ? (h >> 9) & 0x101 : raw[0] ^ h;
        };
        Pair(ctx, "IsLocalPlayerId", cases, NoSetup, Original_Net_IsLocalPlayerId, Std1{&Net_IsLocalPlayerId},
             [](Std1 fn, std::uintptr_t, test::Rng& r) { return fn(r.Next32()); }, 0xff, choose);
    }
    {
        kit::Stubs stubs;
        stubs.This<kSession5bb910, 1>().This<kSkipBaseInsert, 1>();
        Pair(ctx, "CallSession5bb910", cases, NoSetup, Original_Net_CallSession5bb910,
             Member0{&Net_CallSession5bb910}, m0);
        const kit::Effect sometimesZero = [](const kit::Call& call, const std::uint32_t*) -> std::uint32_t {
            return (call.args[0] & 3) == 0 ? 0 : call.args[0];
        };
        Pair(ctx, "InsertRecord20", cases, NoSetup, Original_Net_InsertRecord20, Member1{&Net_InsertRecord20},
             [](Member1 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, Ptr(base, kOther) + r.Below(64));
             },
             0xffffffffu, sometimesZero);
    }
    const auto linkSetup = [](test::Rng& r, std::uint8_t* b) {
        if (r.Chance(1, 3)) {
            kit::Put(b, kThis + 0x0c, 0);
        }
    };
    Pair(ctx, "IsvListFirst20", cases, linkSetup, Original_Net_IsvListFirst20, Member0{&Net_IsvListFirst20}, m0);
    Pair(ctx, "IsvListFirst0c", cases, linkSetup, Original_Net_IsvListFirst0c, Member0{&Net_IsvListFirst0c}, m0);
    Pair(ctx, "LinkInit", cases, NoSetup, Original_Net_LinkInit, Member1{&Net_LinkInit},
         [](Member1 fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis, nullptr, Ptr(base, kOther)); });
    const auto keys = [](std::uintptr_t base, test::Rng& r, std::uint32_t& a, std::uint32_t& b) {
        a = Ptr(base, kOther + 4 * r.Below(32));
        b = r.Chance(1, 4) ? a - 0x20 : Ptr(base, kOther + 4 * r.Below(32));
    };
    const auto keyCall = [keys](Std2 fn, std::uintptr_t base, test::Rng& r) {
        std::uint32_t a = 0;
        std::uint32_t b = 0;
        keys(base, r, a, b);
        return fn(a, b);
    };
    {
        // Small values in the key area so that equal keys occur.
        const auto smallKeys = [](test::Rng& r, std::uint8_t* b) {
            for (std::size_t i = 0; i < 0x100; i += 4) {  // noqa-style: offsets
                kit::Put(b, kOther - 0x20 + i, r.Below(3));
            }
        };
        Pair(ctx, "EqualsKey20", cases, smallKeys, Original_Net_EqualsKey20, Std2{&Net_EqualsKey20}, keyCall);
        Pair(ctx, "LessKey20", cases, smallKeys, Original_Net_LessKey20, Std2{&Net_LessKey20}, keyCall);
        Pair(ctx, "LessKey", cases, smallKeys, Original_Net_LessKey, Std2{&Net_LessKey}, keyCall);
    }
    {
        kit::Stubs stubs;
        stubs.This<kNetVectorAssignBase, 1>().This<kMenuVectorAssignBase, 1>().This<kBareResize463510, 1>();
        const auto other = [](Member1 fn, std::uintptr_t base, test::Rng&) {
            return fn(base + kThis, nullptr, Ptr(base, kOther));
        };
        Pair(ctx, "Net vector assign", cases, VectorSetup, Original_ConnectionShortcutVector_Assign, f.vectorAssign, other);
        Pair(ctx, "Menu vector assign", cases, VectorSetup, Original_RunningSessionVector_Assign,
             Member1{&RunningSessionVector_Assign}, other);
        const kit::Effect sometimesZero = [](const kit::Call& call, const std::uint32_t*) -> std::uint32_t {
            return (call.args[0] % 3) == 0 ? 0 : call.args[0] + 1;
        };
        Pair(ctx, "VectorResize", cases, VectorSetup, Original_RunningSessionVector_Resize, Member1{&RunningSessionVector_Resize},
             [](Member1 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, r.Chance(1, 8) ? r.Next32() : r.Below(32));
             },
             0xffffffffu, sometimesZero);
    }
    const auto dataVector = [](test::Rng& r, std::uint8_t* b) {
        kit::Link(b, kThis + 8, kDataArea);
        kit::Put(b, kThis + 0x10, static_cast<std::uint32_t>(r.Range(-3, 40)));
        kit::Put(b, kThis + 0x14, static_cast<std::uint32_t>(r.Range(-3, 40)));
    };
    Pair(ctx, "PtrVectorRemoveAt", cases, dataVector, Original_Net_PtrVectorRemoveAt, f.removeAt,
         [](IndexFn fn, std::uintptr_t base, test::Rng& r) { return fn(base + kThis, nullptr, r.Range(0, 40)); });
    // EAX: the caller's in the original when nothing grows (no caller reads it).
    Pair(ctx, "VectorGrowZeroed", cases, dataVector, Original_Menu_VectorGrowZeroed, f.growZeroed,
         [](IndexFn fn, std::uintptr_t base, test::Rng& r) { return fn(base + kThis, nullptr, r.Range(-3, 60)); }, 0);
    {
        kit::Stubs stubs;
        stubs.This<kBeginNetOperation, 1>()
            .This<kEndNetOperation, 1>()
            .This<kGetLock, 0>()
            .This<kLockConstruct, 1>()
            .This<kLockDestroy, 0>()
            .This<kNetSession471510, 0>()
            .This<kListGet, 1>()
            .This<kWaitableIsSame, 1>()
            .This<kGetMemberDword10, 0>()
            .This<kGetMember4, 0>()
            .This<kInternetHandleClose, 0>();
        Pair(ctx, "LeaveSessionState", cases, [](test::Rng&, std::uint8_t* b) { kit::Link(b, kThis + 0x44, kOther); },
             Original_Menu_LeaveSessionState, Member0{&Menu_LeaveSessionState}, m0);
        // WCIsvSListBase::get: 0 or a node in the buffer.
        const kit::Effect node = [](const kit::Call& call, const std::uint32_t*) -> std::uint32_t {
            if (call.callee == kListGet) {
                return (call.args[0] & 3) == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kOther);
            }
            return (call.callee == kGetMember4 && (call.self & 4) == 0) ? 0 : call.callee ^ call.self;
        };
        Pair(ctx, "RemoveWaitable", cases, [](test::Rng&, std::uint8_t* b) { kit::FakeObject(b, kThis); },
             Original_Menu_RemoveWaitable, Member1{&Menu_RemoveWaitable},
             [](Member1 fn, std::uintptr_t base, test::Rng& r) { return fn(base + kThis, nullptr, r.Next32()); },
             0xffffffffu, node);
        Pair(ctx, "SameWaitable", cases, NoSetup, Original_Menu_SameWaitable, Std2{&Menu_SameWaitable},
             [](Std2 fn, std::uintptr_t base, test::Rng&) { return fn(Ptr(base, kThis), Ptr(base, kOther)); });
        Pair(ctx, "FtpPosition", cases, NoSetup, Original_Menu_FtpPosition, Member0{&Menu_FtpPosition}, m0);
        Pair(ctx, "FtpByte8C", cases, NoSetup, Original_Menu_FtpByte8C, Member0{&Menu_FtpByte8C}, m0, 0xff);
        // `this` varies by 4 so that GetMember4's effect returns 0 sometimes.
        Pair(ctx, "FtpCloseHandle", cases, NoSetup, Original_Menu_FtpCloseHandle, Member0{&Menu_FtpCloseHandle},
             [](Member0 fn, std::uintptr_t base, test::Rng& r) { return fn(base + kThis + 4 * r.Below(2), nullptr); },
             0xffffffffu, node);
    }
}

// Wrong: the bounce thread's header value without the + 5.
std::uint32_t __fastcall WrongBounceOnExit(std::uintptr_t self, void*) {
    const std::uint32_t result = Call0(kGameThreadOnExit, self);
    const BounceThread* const thread = As<BounceThread>(self);
    FinishEventFile(thread->recording, thread->playing, thread->event_file, thread->step);
    return result;
}
// Wrong: the CRC without the final inversion.
std::uint32_t __fastcall WrongCrc(std::uintptr_t self, void* edx, std::uint32_t data, std::int32_t dwords) {
    return ~CNetThread_Crc32(self, edx, data, dwords);
}
// Wrong: the kill message without the reason byte.
std::uint32_t __fastcall WrongSendKill(std::uintptr_t self, void* edx, std::uint32_t to, std::uint32_t target,
                                       std::uint32_t) {
    return CNetSession_SendKillPlayer(self, edx, to, target, 0);
}
// Wrong: the vector's length not decremented.
std::uint32_t __fastcall WrongRemoveAt(std::uintptr_t self, void* edx, std::int32_t index) {
    const std::int32_t length = As<PtrVector>(self)->length;
    const std::uint32_t removed = Net_PtrVectorRemoveAt(self, edx, index);
    As<PtrVector>(self)->length = length;
    return removed;
}
// Wrong: the step lowered too (no max).
std::uint32_t __fastcall WrongCurrentStep(std::uintptr_t self, void*, std::uint32_t message, std::uint32_t player) {
    NetThread* const thread = As<NetThread>(self);
    if (thread->ttp_refused != 0) {
        return CNetThread_OnNetCurrentStep(self, nullptr, message, player);
    }
    const std::uint32_t before = Call0(kCombinedStep, self);
    thread->player_steps[player] = *reinterpret_cast<const std::uint32_t*>(message + 4);  // raw-ok: test
    if (thread->debug_log != 0) {
        GameDebugLog(texts::kNetOnNetCurrentStep, thread->player_steps[player], thread->player_steps[player]);
    }
    if (Call0(kCombinedStep, self) != before) {
        thread->step_changed = 1;
    }
    return 0;
}
// Wrong: the interval compared unsigned.
std::uint32_t __fastcall WrongPostStatus(std::uintptr_t self, void* edx, std::uint32_t message) {
    NetThread* const thread = As<NetThread>(self);
    if (thread->now - thread->last_status < static_cast<std::uint32_t>(kStatusIntervalMs)) {
        return 0;
    }
    const std::uint32_t last = thread->last_status;
    thread->last_status = thread->now - kStatusIntervalMs;
    CNetThread_PostStatus(self, edx, message);
    if (thread->last_status != thread->now) {
        thread->last_status = last;
    }
    return 0;
}
// Wrong: one entry too few zeroed.
std::uint32_t __fastcall WrongGrowZeroed(std::uintptr_t self, void* edx, std::int32_t n) {
    return Menu_VectorGrowZeroed(self, edx, n - 1);
}

}  // namespace

S3RE_TEST(NetSmall_MatchOriginal) {
    CompareAll(ctx, Functions{}, 200);
}

S3RE_TEST(NetSmall_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 7; ++k) {
        Functions wrong;
        switch (k) {
        case 5: wrong.currentStep = &WrongCurrentStep; break;
        case 6: wrong.postStatus = &WrongPostStatus; break;
        case 0: wrong.bounceOnExit = &WrongBounceOnExit; break;
        case 1: wrong.crc = &WrongCrc; break;
        case 2: wrong.sendKill = &WrongSendKill; break;
        case 3: wrong.removeAt = &WrongRemoveAt; break;
        default: wrong.growZeroed = &WrongGrowZeroed; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 100);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

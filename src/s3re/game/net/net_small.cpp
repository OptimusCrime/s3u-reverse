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
// CNetSession (fields in net::NetSession below):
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
// Menus::CNetThread (the menu's network thread; fields in menus::CNetThread):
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

#include "game/net/ftp_thread_layout.h"
#include "game/framework/win32_internet_layout.h"
#include "game/net/event_file_layout.h"
#include "watcom/isv_slist.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/call.h"
#include "game/net/net_bounce_thread_layout.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/framework/directx_drawer.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/framework/thread_layout.h"
#include "game/logic/message_queue.h"
#include "game/net/net_thread_layout.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/dynamic_cast.h"
#include "msvc6/game_heap.h"
#include "msvc6/leftover_register.h"
#include "test/difftest.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
namespace s3re::game::ui {
struct CListView;
}  // namespace s3re::game::ui
namespace s3re::game {
struct MessageQueue;
std::uint32_t __fastcall CListView_GetLineCount(ui::CListView* self, void*);  // 0x424580 game/ui (folded)
void __fastcall CFTPThread_Destroy(s3re::game::framework::ThreadThis<s3re::game::menus::CFTPThread>* part, void*);  // 0x466280
void __fastcall CNetThread_Destroy(s3re::game::framework::CWin32Handle* self, void*);  // 0x46a3c0 game/net/net_thread_destroy.cpp
void __fastcall CNetBounceThread_Destroy(s3re::game::framework::CWin32Handle* self, void*);  // 0x46f640 game/net/net_session_small.cpp
void __fastcall MenuCNetThread_Destroy(s3re::game::framework::CWin32Handle* self, void*);  // 0x45f170 game/net/menu_net_thread.cpp
std::uint32_t __fastcall Win32_CTimer_Stop(s3re::game::framework::CTimer* self, void*);  // 0x60d3e0
void __fastcall Win32_CThread_Destroy(s3re::game::framework::CWin32Handle* self, void*);  // 0x60dff0
void __fastcall Win32_CObject_Destroy(s3re::game::framework::CObject* self, void*);  // 0x610330 (0x5befd0 jumps there)
}  // namespace s3re::game
namespace s3re::game::framework {
struct CTimer;
}  // namespace s3re::game::framework
namespace s3re::msvc6 {
void __cdecl JmpThunk_5befd0();  // 0x5befd0
std::uint32_t __cdecl StaticInit_7a7a18_470e00();  // 0x470e00 msvc6/static_stub_others.cpp
}  // namespace s3re::msvc6
namespace s3re::replay {
void __fastcall Hooked_MessageQueue_Push(s3re::game::MessageQueue* self, void* edx, const void* dwords, int count, int signal);  // 0x4309c0
}  // namespace s3re::replay
namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall RunningSessionVector_BareResize(s3re::watcom::VectorBase* self, void*, std::uint32_t n);  // 0x463510
std::uint32_t __fastcall RunningSessionVector_CopyPart(VectorBase* self, void*, const VectorBase* from);       // 0x463dd0 watcom/running_session_vector.cpp
std::uint32_t __fastcall ConnectionShortcutVector_CopyPart(VectorBase* self, void*, const VectorBase* from);  // 0x473120 watcom/vector_copies.cpp
}  // namespace s3re::watcom

namespace s3re::msvc6 {
namespace rtti {
struct TypeDescriptor;
}  // namespace rtti
}  // namespace s3re::msvc6
namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti
namespace s3re::game {
std::uint32_t __fastcall CFTPSession_BytesReceived(const framework::CFTPSession* self, void*);  // game/framework/folded_getters.cpp
void __fastcall DirectX_CGameThread_OnExit(framework::CGameThread* self, void*);   // game/framework/win32_synchronize.cpp
s3re::game::framework::CPlayer* __stdcall NetPlayerOfId(std::uint32_t id);                   // game/net/net_small.cpp
}  // namespace s3re::game
namespace s3re::watcom {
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
constexpr std::uintptr_t kEventFileSetHeader = 0x0049ded0;      // CEventFile::SetHeaderValue (ours)
constexpr std::uintptr_t kEventFileClose = 0x0049dda0;          // CEventFile::Close (ours)
S3RE_CODE_CONSTANT std::uintptr_t kMessageQueuePush = S3RE_CODE(0x004309c0, Hooked_MessageQueue_Push);        // MessageQueue::Push (ours)
constexpr std::uintptr_t kSetMemberByte7CToOne = 0x005b7160;    // (ours)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;             // __RTDynamicCast (CRT, cdecl)
constexpr std::uintptr_t kSetupType = 0x0049f350;               // GetMemberDword5C (ours)
constexpr std::uintptr_t kNetPlayerOfId = 0x00471590;           // NetPlayerOfId (ours, below)
constexpr std::uintptr_t kSkipBaseInsert = 0x0060bbe0;          // WCSkipNonTempBase::base_insert
S3RE_CODE_CONSTANT std::uintptr_t kNetVectorAssignBase = S3RE_CODE(0x00473120, ConnectionShortcutVector_CopyPart);     // Net_sub_473120
S3RE_CODE_CONSTANT std::uintptr_t kMenuVectorAssignBase = S3RE_CODE(0x00463dd0, RunningSessionVector_CopyPart);    // Menu_sub_463dd0
S3RE_CODE_CONSTANT std::uintptr_t kListClearAndDestroy = S3RE_CODE(0x0060b560, WCIsvSListBase_ClearAndDestroy);     // WCIsvSListBase::clearAndDestroy (ours)
S3RE_CODE_CONSTANT std::uintptr_t kTimerStop = S3RE_CODE(0x0060d3e0, Win32_CTimer_Stop);               // Win32::CTimer::Stop (ours)
S3RE_CODE_CONSTANT std::uintptr_t kListGet = S3RE_CODE(0x0060b500, WCIsvSListBase_Get);                 // WCIsvSListBase::get (ours)
S3RE_CODE_CONSTANT std::uintptr_t kWaitableIsSame = S3RE_CODE(0x0060c500, Win32_CWin32Waitable_IsSame);          // Win32::CWin32Waitable::IsSame (ours)
S3RE_CODE_CONSTANT std::uintptr_t kBareResize463510 = S3RE_CODE(0x00463510, RunningSessionVector_BareResize);        // Menu_sub_463510
S3RE_CODE_CONSTANT std::uintptr_t kGetMemberDword10 = S3RE_CODE(0x0049f4d0, GetMemberDword10);        // (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGetMember4 = S3RE_CODE(0x00618250, Folded_GetMember4);              // Folded_GetMember4 (ours)
S3RE_CODE_CONSTANT std::uintptr_t kInternetHandleClose = S3RE_CODE(0x00618580, Win32_CInternetHandle_Close);     // Win32::CInternetHandle::Close
S3RE_CODE_CONSTANT std::uintptr_t kFtpThreadDestroy = S3RE_CODE(0x00466280, CFTPThread_Destroy);        // Menus::priv::CFTPThread::~CFTPThread
S3RE_CODE_CONSTANT std::uintptr_t kJmpThunk5befd0 = S3RE_CODE(0x005befd0, JmpThunk_5befd0);          // JmpThunk_5befd0
S3RE_CODE_CONSTANT std::uintptr_t kThreadDestroy = S3RE_CODE(0x0060dff0, Win32_CThread_Destroy);           // Win32::CThread::~CThread (ours)

constexpr std::int32_t kStatusIntervalMs = 2500;   // CNetThread_PostStatus's minimum interval
constexpr std::uint32_t kStatusDwords = 22;        // its message (0x58 bytes)

constexpr std::uint32_t kHandlePart = 4;           // the CWin32Handle part of the threads
constexpr std::uint32_t kFtpThreadPart = 0xac;     // CFTPThread's Win32::CThread part
constexpr std::uint32_t kBounceHeaderExtra = 5;    // CNetBounceThread writes step + 5
constexpr std::uint32_t kCrcPolynomial = 0xedb88320u;
constexpr std::uint32_t kLocalPlayerType = 1;      // DirkPlayer +0x5c
constexpr std::uint32_t kSharedStateLeaving = 6;   // CMenuSharedData +8 (net state)

constexpr std::uint8_t kMessageKillPlayer = 5;     // the KillPlayer message's first byte
constexpr std::uint8_t kKillPlayerSize = 8;        // its third byte and its size
constexpr std::uint32_t kSendGuaranteed = 1;       // the send slot's second argument (probably a flag)

using net::BounceThread;

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using Std1 = std::uint32_t(__stdcall*)(std::uint32_t a);
using Std2 = std::uint32_t(__stdcall*)(std::uint32_t a, std::uint32_t b);

#if S3RE_WITH_TESTS
template <typename T>
T* As(std::uintptr_t self) {
    return reinterpret_cast<T*>(self);
}

std::uint32_t Call0(std::uintptr_t function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}
#endif  // S3RE_WITH_TESTS

// The thread deleting destructors: ECX is the handle part.
template <typename Thread>
Thread* DeleteThreadAtPart(framework::CWin32Handle* part, std::uint32_t flags,
                           void(__fastcall* destructor)(framework::CWin32Handle*, void*)) {
    destructor(part, nullptr);
    Thread* const object = framework::ObjectOfHandle<Thread>(part);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(object);
    }
    return object;
}

// The shared OnExit of the two in-game network threads.
void FinishEventFile(std::uint8_t recording, std::uint8_t playing, net::CEventFile* file, std::uint32_t headerValue) {
    if (recording != 0) {
        file->SetHeaderValue(headerValue);
        file->Close();
    } else if (playing != 0) {
        file->Close();
    }
}

// The Watcom vector assignments 0x472ad0 / 0x463b80.
// (after the base class's copy)
void* FinishAssign(watcom::VectorBase* self, const watcom::VectorBase* source) {
    self->grow = source->grow;
    if (self->data != nullptr) {
        self->length = source->length;
    } else {
        self->length = 0;
    }
    return self->data;
}

}  // namespace

// ---------------------------------------------------------------------------
// CNetThread / CNetBounceThread
// ---------------------------------------------------------------------------

// Purpose: Deletes the in-game network thread.
s3re::game::net::NetThread* __fastcall CNetThread_ScalarDeletingDestructor(s3re::game::framework::CWin32Handle* part, void*, std::uint32_t flags) {
    return DeleteThreadAtPart<net::NetThread>(part, flags, S3RE_CALL(kNetThreadDestroy, CNetThread_Destroy));
}

// Purpose: Deletes the single-player echo thread.
s3re::game::net::BounceThread* __fastcall CNetBounceThread_ScalarDeletingDestructor(s3re::game::framework::CWin32Handle* part, void*, std::uint32_t flags) {
    return DeleteThreadAtPart<net::BounceThread>(part, flags, S3RE_CALL(kBounceThreadDestroy, CNetBounceThread_Destroy));
}

// Purpose: Deletes the menu's network thread.
s3re::game::menus::CNetThread* __fastcall MenuCNetThread_ScalarDeletingDestructor(s3re::game::framework::CWin32Handle* part, void*, std::uint32_t flags) {
    return DeleteThreadAtPart<menus::CNetThread>(part, flags, S3RE_CALL(kMenuNetThreadDestroy, MenuCNetThread_Destroy));
}

// Purpose: The in-game network thread's shutdown: finishes the `-record`
// event file (its header gets the last step) or closes the `-play` one.
void __fastcall CNetThread_OnExit(net::NetThread* self, void*) {
    self->NetThread::OnExit();
}

void net::NetThread::OnExit() {
    S3RE_CALL(0x005b6470, DirectX_CGameThread_OnExit)(this, nullptr);
    FinishEventFile(recording, playing, event_file, last_step);
}

// Purpose: The echo thread's shutdown: finishes or closes the event file
// like CNetThread::OnExit.
void __fastcall CNetBounceThread_OnExit(s3re::game::net::BounceThread* self, void*) {
    self->BounceThread::OnExit();
}

void net::BounceThread::OnExit() {
    S3RE_CALL(0x005b6470, DirectX_CGameThread_OnExit)(this, nullptr);
    FinishEventFile(recording, playing, event_file, execute_step + kBounceHeaderExtra);
}

// Purpose: Marks the packet's player (probably as having answered) and
// re-evaluates the thread's state.
void __fastcall CNetThread_MarkPlayerAndUpdate(net::NetThread* self, void*, const std::uint8_t* packet) {
    const std::uint8_t player = packet[1];
    self->player_marks[player] = 1;
    self->UpdatePlayerPresence();
}

// Purpose: Hands a packet to the logic thread's message queue.
void __fastcall CNetThread_PassToLogic(net::NetThread* self, void*, const std::uint8_t* packet, std::uint32_t) {
    const std::uint32_t dwords = packet[2] >> 2;
    // The queue takes the message as dwords (a received message is dword aligned).
    S3RE_CALL(kMessageQueuePush, replay::Hooked_MessageQueue_Push)(
        self->from_net_queue, nullptr, packet, static_cast<int>(dwords), 1);
}

// Purpose: Builds the CRC-32 lookup table the thread checks packets with.
void __fastcall CNetThread_InitCrcTable(net::NetThread* self, void*) {
    std::uint32_t value = 0;
    for (std::uint32_t index = 0; index < 256; ++index) {
        value = index;
        for (int bit = 0; bit < 8; ++bit) {
            value = (value & 1) != 0 ? (value >> 1) ^ kCrcPolynomial : value >> 1;
        }
        self->crc_table[index] = value;
    }
}

// Purpose: The CRC-32 of a packet (given in dwords).
std::uint32_t __fastcall CNetThread_Crc32(net::NetThread* self, void*, const void* data, std::int32_t dwords) {
    const NetThread* const thread = self;
    const auto* const bytes = static_cast<const std::uint8_t*>(data);  // the CRC runs over the bytes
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
net::NetSession* __fastcall CNetSession_ScalarDeletingDestructor(net::NetSession* self, void*, std::uint32_t flags) {
    self->Destroy();
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: The session's remote player (the game's other side), if known.
framework::CPlayer* __fastcall CNetSession_RemotePlayer(net::NetSession* self, void*) {
    return self->remote_player;
}

std::uint32_t __fastcall CNetSession_vf11(net::NetSession* self, void* edx, const std::uint32_t* message);

void net::NetSession::OnHost(const std::uint32_t* message) { CNetSession_vf11(this, nullptr, message); }

// Purpose: Forgets the remote player; probably the session's reaction to a
// lost connection (the host side tells the game settings).
std::uint32_t __fastcall CNetSession_vf11(net::NetSession* self, void*, const std::uint32_t* /*message*/) {
    const std::uint8_t flag = self->closed;
    self->remote_player = nullptr;
    if (flag == 0) {
        self->became_host = 1;
    } else {
        S3RE_CALL(0x005b7160, GameSettings_SetIsHost)(&g_gameSettings.get(), nullptr, 1);  // keeps EAX
    }
    return flag;  // AL; the rest of EAX is the caller's in the original
}

// Purpose: Remembers the first remote game player the session hears from.
void __fastcall CNetSession_RememberRemotePlayer(net::NetSession* self, void*, s3re::game::framework::CPlayer* player) {
    if (self->remote_player == nullptr) {
        self->remote_player = msvc6::DynamicCast<framework::CPlayer>(player, type_descriptor::kDirectXCPlayer,
                                                                     type_descriptor::kDirectXCGameRemotePlayer);
    }
}

// Purpose: Sends a KillPlayer message (a player is thrown out of the game)
// to one network player.
void __fastcall CNetSession_SendKillPlayer(net::NetSession* self, void*, s3re::game::framework::CPlayer* to,
                                                    std::uint32_t target, std::uint32_t reason) {
    // Bytes 3 and 5..7 are uninitialized stack in the original; ours sends 0.
    std::uint8_t message[kKillPlayerSize] = {};
    message[0] = kMessageKillPlayer;
    message[1] = static_cast<std::uint8_t>(reason);
    message[2] = kKillPlayerSize;
    message[4] = static_cast<std::uint8_t>(target);
    GameDebugLog(texts::kNetSendKillPlayer, reason, target);
    self->local_player->Send(to, kSendGuaranteed, message, kKillPlayerSize);
}

// Purpose: Throws a player out of the network game.
void __fastcall CNetSession_KillPlayer(net::NetSession* self, void*, std::uint32_t target,
                                                std::uint32_t reason) {
    framework::CPlayer* const to = S3RE_CALL(kNetPlayerOfId, NetPlayerOfId)(target);
    self->SendKillPlayer(to, target, reason);
}

// Purpose: The network player object of the game setup with this id.
s3re::game::framework::CPlayer* __stdcall NetPlayerOfId(std::uint32_t id) {
    auto* setup = g_gameSettings->PlayerSetupById(id);
    return (setup)->NetPlayer();
}

// Purpose: Tells whether a network player id belongs to the local player.
std::uint32_t __stdcall Net_IsLocalPlayerId(std::uint32_t id) {
    const std::uint32_t player = id & 0xff;
    if ((g_gameSettings->HasPlayerId(player) & 0xff) == 0) {
        return 0;
    }
    DirkPlayer* const setup = g_gameSettings->PlayerSetupById(player);
    return setup->Type() == kLocalPlayerType
               ? 1
               : 0;
}

// Purpose: Net_IsLocalPlayerId (0x470440) as the net thread calls it, with
// the session in ECX.
std::uint32_t __fastcall CNetSession_IsNetPlayer(net::NetSession*, void*, std::uint32_t id) {
    return Net_IsLocalPlayerId(id);
}
S3RE_FOLDED(0x00470440, Net_IsLocalPlayerId, CNetSession_IsNetPlayer);

// Purpose: The jump to GameSettings::IsHost (0x470e00) as the net thread
// calls it, with the session in ECX.
std::uint32_t __fastcall CNetSession_IsTimeServer(net::NetSession*, void*) {
    return msvc6::StaticInit_7a7a18_470e00();
}
S3RE_FOLDED(0x00470e00, msvc6::StaticInit_7a7a18_470e00, CNetSession_IsTimeServer);

// Purpose: NetPlayerOfId (0x471590) as the net thread calls it, with the
// session in ECX.
framework::CPlayer* __fastcall CNetSession_PlayerOfId(net::NetSession*, void*, std::uint32_t id) { return NetPlayerOfId(id); }
S3RE_FOLDED(0x00471590, NetPlayerOfId, CNetSession_PlayerOfId);

// Purpose: The session's own player.
framework::CLocalPlayer* __fastcall CNetSession_LocalPlayer(net::NetSession* self, void*) { return self->local_player; }
S3RE_FOLDED(0x00424580, CListView_GetLineCount, CNetSession_LocalPlayer);

// Purpose: Marks our game as the session's host.
void __fastcall GameSettings_SetIsHost(GameSettings* self, void*, std::uint32_t) { self->is_host = 1; }
S3RE_FOLDED(0x005b7160, SetMemberByte7CToOne, GameSettings_SetIsHost);

// Purpose: Net_sub_5bb910 with 0 (probably a session query or close).
std::uint32_t __fastcall Net_CallSession5bb910(s3re::game::framework::CGameNetSession* self, void*) {
    return self->OpenFromLobby(0);
}

// Purpose: The record of a list's link (its link at +0x20), or none.
net::ExecuteTypesPair* __fastcall Net_IsvListFirst20(const s3re::watcom::SkipListIterBase* self, void*) {
    return self->current != nullptr ? &net::ExecuteTypesDict::Node::Of(self->current)->pair : nullptr;
}

// Purpose: The record of a list's link (its link at +0xc), or none.
const s3re::game::net::SyncInfoNode* __fastcall Net_IsvListFirst0c(const s3re::watcom::SkipListIterBase* self, void*) {
    return self->current == nullptr ? nullptr : net::SyncInfoNode::Of(self->current);
}

// Purpose: Initializes a two-dword link from a value (probably a list
// node's constructor).
s3re::watcom::SLink* __fastcall Net_LinkInit(s3re::watcom::SLink* self, void*, void* const* source) {
    self->next = nullptr;
    self->element = *source;
    return self;
}

// Purpose: Skip-list key comparison (key 0x20 before the link) for ==.
std::uint32_t __stdcall Net_EqualsKey20(s3re::watcom::SkipLinks* links, const std::uint32_t* key) {
    return net::ExecuteTypesDict::Node::Of(links)->pair.key == *key ? 1 : 0;
}

// Purpose: Skip-list key comparison (key 0x20 before the link) for <.
std::uint32_t __stdcall Net_LessKey20(s3re::watcom::SkipLinks* links, const std::uint32_t* key) {
    return net::ExecuteTypesDict::Node::Of(links)->pair.key < *key ? 1 : 0;
}

// Purpose: Key comparison of two unsigned keys for <.
std::uint32_t __stdcall Net_LessKey(const std::uint32_t* a, const std::uint32_t* b) {
    return *a < *b ? 1 : 0;
}

// Purpose: Inserts the record of a link (0x20 before it); 1 on success.
std::uint32_t __fastcall Net_InsertRecord20(s3re::watcom::SkipNonTempBase* self, void*, s3re::watcom::SkipLinks* links) {
    return self->BaseInsert(&net::ExecuteTypesDict::Node::Of(links)->pair) != nullptr ? 1 : 0;
}

// Purpose: Assignment of a WCValOrderedVector<DirectX::CConnectionShortcut> (0x40-byte elements).
void* __fastcall ConnectionShortcutVector_Assign(s3re::watcom::VectorBase* self, void*, const s3re::watcom::VectorBase* other) {
    S3RE_CALL(kNetVectorAssignBase, watcom::ConnectionShortcutVector_CopyPart)(self, nullptr, other);
    return FinishAssign(self, other);
}

// Purpose: Assignment of a WCValOrderedVector<DirectX::CRunningSession> (0x60-byte elements; the session list).
void* __fastcall RunningSessionVector_Assign(s3re::watcom::VectorBase* self, void*, const s3re::watcom::VectorBase* other) {
    S3RE_CALL(kMenuVectorAssignBase, watcom::RunningSessionVector_CopyPart)(self, nullptr, other);
    return FinishAssign(self, other);
}

// Purpose: Removes one entry of a Watcom pointer vector and returns it.
std::uint32_t __fastcall Net_PtrVectorRemoveAt(watcom::PtrVector* vector, void*, std::int32_t index) {
    void* const removed = static_cast<void**>(vector->data)[index];
    for (std::int32_t i = index; i < static_cast<std::int32_t>(vector->length) - 1; ++i) {
        void** const entries = static_cast<void**>(vector->data);  // re-read each step, as the original
        entries[i] = entries[i + 1];
    }
    --vector->length;
    --vector->filled;
    return msvc6::PointerLeftover(removed);  // (no caller reads it)
}

// ---------------------------------------------------------------------------
// Menus::CNetThread and the FTP thread
// ---------------------------------------------------------------------------

// Purpose: The menu network thread's shutdown: drops its pending entries
// and stops its timer.
void __fastcall MenuCNetThread_OnExit(menus::CNetThread* self, void*) {
    self->CNetThread::OnExit();
}

void menus::CNetThread::OnExit() {
    waits->ClearAndDestroy();
    S3RE_CALL(kTimerStop, Win32_CTimer_Stop)(timer, nullptr);
    S3RE_CALL(0x005b6470, DirectX_CGameThread_OnExit)(this, nullptr);
}

// Purpose: Leaves the network session for the menus (net state 6).
void __fastcall Menu_LeaveSessionState(s3re::game::menus::CNetThread* self, void*) {
    const menus::CNetThread* const thread = self;
    thread->shared->BeginNetOperation(0);
    thread->session->CloseJoining();
    {
        framework::CLock lock{};
        lock.Lock(thread->shared->GetLock());
        thread->shared->net_state = kSharedStateLeaving;
        lock.Unlock();
    }
    thread->shared->EndNetOperation(0);
}

// Purpose: Takes the entry with a key out of a waitable list; returns its
// value (+4), or 0.
s3re::game::framework::CWin32Waitable* __fastcall Menu_RemoveWaitable(s3re::watcom::IsvSList* self, void*, std::uint32_t key) {
    watcom::SLink* const node = self->Get(static_cast<std::int32_t>(key));
    if (node == nullptr) {
        return nullptr;
    }
    auto* const value = static_cast<framework::CWin32Waitable*>(node->element);
    self->DestroyLink(node);
    return value;
}

// Purpose: Compares two waitables by handle (a list predicate).
std::uint32_t __stdcall Menu_SameWaitable(framework::CWin32Waitable* const* a, framework::CWin32Waitable* const* b) {
    return (*a)->IsSame(*b);
}

// Purpose: Extends a Watcom vector's filled part with zeroed entries up to
// n.
std::uint32_t __fastcall Menu_VectorGrowZeroed(watcom::PtrVector* vector, void*, std::int32_t n) {
    if (n < vector->filled) {
        return 0;  // the caller's EAX in the original; no caller reads it
    }
    std::uint32_t* const entries = vector->Words();
    for (std::int32_t i = vector->filled; i <= n; ++i) {
        entries[i] = 0;
    }
    vector->filled = n + 1;
    return 0;
}

// Purpose: Resizes the vector of running sessions, clamping its length.
std::uint32_t __fastcall RunningSessionVector_Resize(s3re::watcom::VectorBase* self, void*, std::uint32_t n) {
    const std::uint32_t result = S3RE_CALL(kBareResize463510, watcom::RunningSessionVector_BareResize)(self, nullptr, n);
    if (result != 0 && self->length > n) {
        self->length = n;
    }
    return result;
}

// Purpose: The FTP transfer's position (its stream's +0x10 plus the start
// offset; probably).
std::uint32_t __fastcall Menu_FtpPosition(s3re::game::menus::CFTPThread* self, void*) {
    return S3RE_CALL(kGetMemberDword10, CFTPSession_BytesReceived)(&self->session, nullptr) + self->progress;
}

// Purpose: A flag of the FTP transfer (AL only).
std::uint8_t __fastcall Menu_FtpByte8C(menus::CFTPThread* self, void*) {
    return self->done;
}

// Purpose: Closes the FTP transfer's internet handle if it is open.
void __fastcall Menu_FtpCloseHandle(s3re::game::menus::CFTPThread* self, void*) {
    framework::CInternetHandle* const handle = &self->connection;
    const void* const open = handle->GetHandle();
    if (open == nullptr) {
        return;
    }
    handle->Close();
}

// Purpose: Deletes the FTP thread (called through its thread part).
menus::CFTPThread* __fastcall CFTPThread_ScalarDeletingDestructor(framework::ThreadThis<menus::CFTPThread>* part, void*,
                                                             std::uint32_t flags) {
    menus::CFTPThread* const object = framework::ObjectFromThread(part);
    S3RE_CALL(kFtpThreadDestroy, CFTPThread_Destroy)(part, nullptr);
    S3RE_CALL(0x005befd0, Win32_CObject_Destroy)(framework::QueueOverridePlace(object), nullptr);
    S3RE_CALL(kThreadDestroy, Win32_CThread_Destroy)(part, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(object);
    }
    return object;
}

// Purpose: Handles a player's "current step" network message: raises that
// player's step and notes when the step all players reached moved on.
void __fastcall CNetThread_OnNetCurrentStep(net::NetThread* self, void*, const s3re::game::net::CurrentStepMessage* message,
                                                     std::uint32_t player) {
    if (self->ttp_refused != 0) {
        if (self->debug_log != 0) {
            GameDebugLog(texts::kNetCurrentStepRefused);
        }
        return;
    }
    const std::uint32_t step = message->step;
    if (self->debug_log != 0) {
        GameDebugLog(texts::kNetOnNetCurrentStep, step, self->player_steps[player]);
    }
    const std::uint32_t before = self->MinActivePlayerStep();
    if (self->player_steps[player] <= step) {
        self->player_steps[player] = step;
    }
    if (self->MinActivePlayerStep() != before) {
        self->step_changed = 1;
    }
}

// Purpose: Passes a network status message on to the logic thread, at most
// every 2.5 seconds, with the reported player's step and delay filled in.
void __fastcall CNetThread_PostStatus(net::NetThread* self, void*, const net::PingInfoMessage* message) {
    alignas(4) net::PingInfoMessage copy = *message;
    if (static_cast<std::int32_t>(self->now - self->last_status - kStatusIntervalMs) < 0) {
        return;
    }
    if (self->is_host != 0) {
        copy.host = {0, 0};
    } else {
        const std::uint32_t player = self->host_index;
        copy.host.average_ping = static_cast<std::uint16_t>(self->average_ping[player]);
        copy.host.silence = static_cast<std::uint16_t>(self->now - self->player_times[player]);
    }
    S3RE_CALL(kMessageQueuePush, replay::Hooked_MessageQueue_Push)(self->from_net_queue, nullptr, &copy, kStatusDwords,
                                                                   0);
    self->last_status = self->now;
}

S3RE_HOOK(0x0046d610, CNetThread_OnNetCurrentStep,decltype(&CNetThread_OnNetCurrentStep), Original_CNetThread_OnNetCurrentStep,
          CNetThread_OnNetCurrentStep);
S3RE_HOOK(0x0046db40, CNetThread_PostStatus,decltype(&CNetThread_PostStatus), Original_CNetThread_PostStatus, CNetThread_PostStatus);
S3RE_HOOK(0x0046a390, CNetThread_ScalarDeletingDestructor, decltype(&CNetThread_ScalarDeletingDestructor), Original_CNetThread_ScalarDeletingDestructor,
          CNetThread_ScalarDeletingDestructor);
S3RE_HOOK(0x0046f610, CNetBounceThread_ScalarDeletingDestructor, decltype(&CNetBounceThread_ScalarDeletingDestructor),
          Original_CNetBounceThread_ScalarDeletingDestructor, CNetBounceThread_ScalarDeletingDestructor);
S3RE_HOOK(0x0045f030, MenuCNetThread_ScalarDeletingDestructor, decltype(&MenuCNetThread_ScalarDeletingDestructor),
          Original_MenuCNetThread_ScalarDeletingDestructor, MenuCNetThread_ScalarDeletingDestructor);
S3RE_HOOK(0x0046ab00, CNetThread_OnExit,decltype(&CNetThread_OnExit), Original_CNetThread_OnExit, CNetThread_OnExit);
S3RE_HOOK(0x0046f6b0, CNetBounceThread_OnExit, decltype(&CNetBounceThread_OnExit), Original_CNetBounceThread_OnExit, CNetBounceThread_OnExit);
S3RE_HOOK(0x0046c6c0, CNetThread_MarkPlayerAndUpdate,decltype(&CNetThread_MarkPlayerAndUpdate), Original_CNetThread_MarkPlayerAndUpdate,
          CNetThread_MarkPlayerAndUpdate);
S3RE_HOOK(0x0046c8b0, CNetThread_PassToLogic,decltype(&CNetThread_PassToLogic), Original_CNetThread_PassToLogic, CNetThread_PassToLogic);
S3RE_HOOK(0x0046dc20, CNetThread_InitCrcTable,decltype(&CNetThread_InitCrcTable), Original_CNetThread_InitCrcTable, CNetThread_InitCrcTable);
using CrcFn = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx, const void* data, std::int32_t dwords);
S3RE_HOOK(0x0046dbd0, CNetThread_Crc32, decltype(&CNetThread_Crc32), Original_CNetThread_Crc32, CNetThread_Crc32);
S3RE_HOOK(0x0046fab0, CNetSession_ScalarDeletingDestructor, decltype(&CNetSession_ScalarDeletingDestructor), Original_CNetSession_ScalarDeletingDestructor,
          CNetSession_ScalarDeletingDestructor);
S3RE_HOOK(0x00470df0, CNetSession_RemotePlayer, decltype(&CNetSession_RemotePlayer), Original_CNetSession_RemotePlayer, CNetSession_RemotePlayer);
S3RE_HOOK(0x00470b10, CNetSession_vf11, decltype(&CNetSession_vf11), Original_CNetSession_vf11, CNetSession_vf11);
S3RE_HOOK(0x004714d0, CNetSession_RememberRemotePlayer,decltype(&CNetSession_RememberRemotePlayer), Original_CNetSession_RememberRemotePlayer,
          CNetSession_RememberRemotePlayer);
S3RE_HOOK(0x00471800, CNetSession_SendKillPlayer,decltype(&CNetSession_SendKillPlayer), Original_CNetSession_SendKillPlayer,
          CNetSession_SendKillPlayer);
S3RE_HOOK(0x004717e0, CNetSession_KillPlayer,decltype(&CNetSession_KillPlayer), Original_CNetSession_KillPlayer, CNetSession_KillPlayer);
S3RE_HOOK(0x00471590, NetPlayerOfId, decltype(&NetPlayerOfId), Original_NetPlayerOfId, NetPlayerOfId);
S3RE_HOOK(0x00470440, Net_IsLocalPlayerId, decltype(&Net_IsLocalPlayerId), Original_Net_IsLocalPlayerId, Net_IsLocalPlayerId);
S3RE_HOOK(0x00470160, Net_CallSession5bb910, decltype(&Net_CallSession5bb910), Original_Net_CallSession5bb910, Net_CallSession5bb910);
S3RE_HOOK(0x00473100, Net_IsvListFirst20, decltype(&Net_IsvListFirst20), Original_Net_IsvListFirst20, Net_IsvListFirst20);
S3RE_HOOK(0x00473110, Net_IsvListFirst0c, decltype(&Net_IsvListFirst0c), Original_Net_IsvListFirst0c, Net_IsvListFirst0c);
S3RE_HOOK(0x00473270, Net_LinkInit, decltype(&Net_LinkInit), Original_Net_LinkInit, Net_LinkInit);
S3RE_HOOK(0x00472020, Net_EqualsKey20, decltype(&Net_EqualsKey20), Original_Net_EqualsKey20, Net_EqualsKey20);
S3RE_HOOK(0x00472040, Net_LessKey20, decltype(&Net_LessKey20), Original_Net_LessKey20, Net_LessKey20);
S3RE_HOOK(0x00472420, Net_LessKey, decltype(&Net_LessKey), Original_Net_LessKey, Net_LessKey);
S3RE_HOOK(0x00472100, Net_InsertRecord20, decltype(&Net_InsertRecord20), Original_Net_InsertRecord20, Net_InsertRecord20);
S3RE_HOOK(0x00472ad0, ConnectionShortcutVector_Assign, decltype(&ConnectionShortcutVector_Assign), Original_ConnectionShortcutVector_Assign, ConnectionShortcutVector_Assign);
S3RE_HOOK(0x00463b80, RunningSessionVector_Assign, decltype(&RunningSessionVector_Assign), Original_RunningSessionVector_Assign, RunningSessionVector_Assign);
using IndexFn = std::uint32_t(__fastcall*)(watcom::PtrVector* self, void* edx, std::int32_t index);
S3RE_HOOK(0x004730c0, Net_PtrVectorRemoveAt, decltype(&Net_PtrVectorRemoveAt), Original_Net_PtrVectorRemoveAt, Net_PtrVectorRemoveAt);
S3RE_HOOK(0x0045f4a0, MenuCNetThread_OnExit,decltype(&MenuCNetThread_OnExit), Original_MenuCNetThread_OnExit, MenuCNetThread_OnExit);
S3RE_HOOK(0x004619d0, Menu_LeaveSessionState, decltype(&Menu_LeaveSessionState), Original_Menu_LeaveSessionState, Menu_LeaveSessionState);
S3RE_HOOK(0x00462ff0, Menu_RemoveWaitable, decltype(&Menu_RemoveWaitable), Original_Menu_RemoveWaitable, Menu_RemoveWaitable);
S3RE_HOOK(0x004628d0, Menu_SameWaitable, decltype(&Menu_SameWaitable), Original_Menu_SameWaitable, Menu_SameWaitable);
S3RE_HOOK(0x00463960, Menu_VectorGrowZeroed, decltype(&Menu_VectorGrowZeroed), Original_Menu_VectorGrowZeroed, Menu_VectorGrowZeroed);
S3RE_HOOK(0x00463bc0, RunningSessionVector_Resize, decltype(&RunningSessionVector_Resize), Original_RunningSessionVector_Resize, RunningSessionVector_Resize);
S3RE_HOOK(0x004653a0, Menu_FtpPosition, decltype(&Menu_FtpPosition), Original_Menu_FtpPosition, Menu_FtpPosition);
S3RE_HOOK(0x004653c0, Menu_FtpByte8C, decltype(&Menu_FtpByte8C), Original_Menu_FtpByte8C, Menu_FtpByte8C);
S3RE_HOOK(0x004653d0, Menu_FtpCloseHandle,decltype(&Menu_FtpCloseHandle), Original_Menu_FtpCloseHandle, Menu_FtpCloseHandle);
S3RE_HOOK(0x00466240, CFTPThread_ScalarDeletingDestructor, decltype(&CFTPThread_ScalarDeletingDestructor), Original_CFTPThread_ScalarDeletingDestructor,
          CFTPThread_ScalarDeletingDestructor);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the object at kThis in a random buffer,
// callees recording stubs, pointer arguments into the buffer. Compared: EAX
// (masked where the original leaves the caller's bits), the calls, the
// whole buffer.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kSlotSend = 4;             // the DirectPlay object's send slot

S3RE_CODE_CONSTANT std::uintptr_t kCombinedStep = S3RE_CODE(0x0046dc60, CNetThread_MinActivePlayerStep);            // CNetThread::MinActivePlayerStep (ours)

S3RE_CODE_CONSTANT std::uintptr_t kNetSession471510 = S3RE_CODE(0x00471510, CNetSession_CloseJoining);        // CNetSession::CloseJoining

S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);             // Win32::CLock::~CLock (ours)

S3RE_CODE_CONSTANT std::uintptr_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);           // Win32::CLock::CLock (ours)

S3RE_CODE_CONSTANT std::uintptr_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);                 // CMenuSharedData::GetLock (ours)

S3RE_CODE_CONSTANT std::uintptr_t kEndNetOperation = S3RE_CODE(0x004682a0, CMenuSharedData_EndNetOperation);         // CMenuSharedData::EndNetOperation (ours)

S3RE_CODE_CONSTANT std::uintptr_t kBeginNetOperation = S3RE_CODE(0x00468270, CMenuSharedData_BeginNetOperation);       // CMenuSharedData::BeginNetOperation (ours)

constexpr std::uintptr_t kSession5bb910 = 0x005bb910;           // Net_sub_5bb910 (network code)

constexpr std::uintptr_t kSendKillPlayer = 0x00471800;          // CNetSession_SendKillPlayer (ours, below)

constexpr std::uintptr_t kSetupNetPlayer = 0x0049fbb0;          // Dirk::CPlayer::NetPlayer (ours)

constexpr std::uintptr_t kHasPlayerId = 0x00435590;             // GameSettings::HasPlayerId (ours)

constexpr std::uintptr_t kPlayerSetupById = 0x00435390;         // GameSettings::PlayerSetupById (ours)

constexpr std::uintptr_t kNetUpdate46e290 = 0x0046e290;         // CNetThread::UpdatePlayerPresence 0x46e290

S3RE_CODE_CONSTANT std::uintptr_t kGameThreadOnExit = S3RE_CODE(0x005b6470, DirectX_CGameThread_OnExit);        // DirectX::CGameThread::OnExit (ours)

constexpr std::uintptr_t kNetSessionDestroy = 0x0046fad0;       // CNetSession::~CNetSession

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
void Pair(test::Context& ctx, const char* name, int cases, void (*setup)(test::Rng&, std::uint8_t*), test::SameType<Fn> original,
          Fn ours, Call call, std::uint32_t mask = 0xffffffffu, kit::Effect effect = nullptr) {
    kit::Compare(
        ctx, name, cases, setup, [&](std::uintptr_t base, test::Rng& r) { return call(original, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, mask, effect);
}

struct Functions {
    decltype(&CNetThread_ScalarDeletingDestructor) netDeleting = &CNetThread_ScalarDeletingDestructor;
    Member0 netOnExit = static_cast<Member0>(test::AnyFunction(&CNetThread_OnExit));
    Member0 bounceOnExit = test::AnyFunction(&CNetBounceThread_OnExit);
    Member0 initCrc = static_cast<Member0>(test::AnyFunction(&CNetThread_InitCrcTable));
    CrcFn crc = &CNetThread_Crc32;
    Member3 sendKill = static_cast<Member3>(test::AnyFunction(&CNetSession_SendKillPlayer));
    IndexFn removeAt = &Net_PtrVectorRemoveAt;
    IndexFn growZeroed = &Menu_VectorGrowZeroed;
    Member1 vectorAssign = test::AnyFunction(&ConnectionShortcutVector_Assign);
    Member2 currentStep = static_cast<Member2>(test::AnyFunction(&CNetThread_OnNetCurrentStep));
    Member1 postStatus = static_cast<Member1>(test::AnyFunction(&CNetThread_PostStatus));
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
    const auto part4 = [](auto fn, std::uintptr_t base, test::Rng& r) {
        return static_cast<std::uint32_t>(
            reinterpret_cast<std::uintptr_t>(fn(test::AnyPointer(base + kThis + kHandlePart), nullptr, r.Next32())));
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
             &CNetBounceThread_ScalarDeletingDestructor, part4);
        Pair(ctx, "Menus::CNetThread deleting", cases, NoSetup, Original_MenuCNetThread_ScalarDeletingDestructor,
             &MenuCNetThread_ScalarDeletingDestructor, part4);
        Pair(ctx, "CNetSession deleting", cases, NoSetup, reinterpret_cast<Member1>(Original_CNetSession_ScalarDeletingDestructor),
             reinterpret_cast<Member1>(&CNetSession_ScalarDeletingDestructor),
             [](Member1 fn, std::uintptr_t base, test::Rng& r) { return fn(base + kThis, nullptr, r.Next32()); });
        Pair(ctx, "CFTPThread deleting", cases, NoSetup, test::AnyFunction(Original_CFTPThread_ScalarDeletingDestructor),
             Member1{test::AnyFunction(&CFTPThread_ScalarDeletingDestructor)}, [](Member1 fn, std::uintptr_t base, test::Rng& r) {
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
             static_cast<Member0>(test::AnyFunction(Original_CNetThread_OnExit)), f.netOnExit, m0, 0);
        Pair(ctx, "CNetBounceThread::OnExit", cases, bounceFlags,
             test::AnyFunction(Original_CNetBounceThread_OnExit), f.bounceOnExit, m0, 0);
        stubs.This<kListClearAndDestroy, 0>().This<kTimerStop, 0>();
        Pair(ctx, "Menus::CNetThread::OnExit", cases, NoSetup, static_cast<Member0>(test::AnyFunction(Original_MenuCNetThread_OnExit)),
             static_cast<Member0>(test::AnyFunction(&MenuCNetThread_OnExit)), m0);
    }
    {
        kit::Stubs stubs;
        stubs.This<kNetUpdate46e290, 0>().This<kMessageQueuePush, 3>();
        Pair(ctx, "MarkPlayerAndUpdate", cases, NoSetup, static_cast<Member1>(test::AnyFunction(Original_CNetThread_MarkPlayerAndUpdate)),
             static_cast<Member1>(test::AnyFunction(&CNetThread_MarkPlayerAndUpdate)), [](Member1 fn, std::uintptr_t base, test::Rng&) {
                 return fn(base + kThis - 0x200, nullptr, Ptr(base, kOther));  // marks inside the buffer
             });
        Pair(ctx, "PassToLogic", cases, NoSetup, static_cast<Member2>(test::AnyFunction(Original_CNetThread_PassToLogic)), static_cast<Member2>(test::AnyFunction(&CNetThread_PassToLogic)),
             [](Member2 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, Ptr(base, kOther), r.Next32());
             });
        Pair(ctx, "PostStatus", cases * 3, StatusSetup, static_cast<Member1>(test::AnyFunction(Original_CNetThread_PostStatus)), f.postStatus,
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
             static_cast<Member2>(test::AnyFunction(Original_CNetThread_OnNetCurrentStep)), f.currentStep,
             [](Member2 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, Ptr(base, kOther), r.Below(8));
             },
             0, CombinedStepEffect);
    }
    // The CRC table is at +0xe78 (0x400 bytes): `this` lies at the buffer's start.
    Pair(ctx, "InitCrcTable", cases, NoSetup, static_cast<Member0>(test::AnyFunction(Original_CNetThread_InitCrcTable)), f.initCrc,
         [](Member0 fn, std::uintptr_t base, test::Rng&) { return fn(base, nullptr); });
    Pair(ctx, "Crc32", cases, NoSetup, Original_CNetThread_Crc32, f.crc, [](CrcFn fn, std::uintptr_t base,
                                                                             test::Rng& r) {
        const std::int32_t dwords = r.Chance(1, 8) ? -r.Range(1, 5) : r.Range(0, 0x100);
        return fn(reinterpret_cast<NetThread*>(base), nullptr, reinterpret_cast<const void*>(Ptr(base, kOther)), dwords);
    });
    {
        kit::Stubs stubs;
        stubs.This<kSetMemberByte7CToOne, 1>().Cdecl<kDynamicCast, 5>();
        Pair(ctx, "CNetSession::RemotePlayer", cases, NoSetup, reinterpret_cast<Member0>(Original_CNetSession_RemotePlayer),
             reinterpret_cast<Member0>(&CNetSession_RemotePlayer), m0);
        Pair(ctx, "CNetSession::vf11", cases,
             [](test::Rng& r, std::uint8_t* b) { b[kThis + 0x100] = r.Chance(1, 2) ? 0 : 1; },
             reinterpret_cast<Member1>(Original_CNetSession_vf11), reinterpret_cast<Member1>(&CNetSession_vf11),
             [](Member1 fn, std::uintptr_t base, test::Rng& r) { return fn(test::AnyPointer(base + kThis), nullptr, r.Next32()); },
             0);  // EAX: SetMemberByte7CToOne keeps EAX (its stub doesn't); the emulator spec compares AL
        Pair(ctx, "RememberRemotePlayer", cases,
             [](test::Rng& r, std::uint8_t* b) {
                 if (r.Chance(1, 2)) {
                     kit::Put(b, kThis + 0xfc, 0);
                 }
             },
             static_cast<Member1>(test::AnyFunction(Original_CNetSession_RememberRemotePlayer)), static_cast<Member1>(test::AnyFunction(&CNetSession_RememberRemotePlayer)),
             [](Member1 fn, std::uintptr_t base, test::Rng& r) { return fn(test::AnyPointer(base + kThis), nullptr, r.Next32()); });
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
        Pair(ctx, "SendKillPlayer", cases, sessionSetup, static_cast<Member3>(test::AnyFunction(Original_CNetSession_SendKillPlayer)), f.sendKill,
             [](Member3 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, r.Next32(), r.Next32(), r.Next32());
             },
             0xffffffffu, &SendEffect);
        stubs.This<kSendKillPlayer, 3>();
        Pair(ctx, "KillPlayer", cases, NoSetup, static_cast<Member2>(test::AnyFunction(Original_CNetSession_KillPlayer)), static_cast<Member2>(test::AnyFunction(&CNetSession_KillPlayer)),
             [](Member2 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(test::AnyPointer(base + kThis), nullptr, r.Next32(), r.Next32());
             });
    }
    {
        kit::Stubs stubs;
        stubs.This<kPlayerSetupById, 1>().This<kSetupNetPlayer, 0>().This<kSetupType, 0>().This<kHasPlayerId, 1>();
        Pair(ctx, "NetPlayerOfId", cases, NoSetup, Std1{test::AnyFunction(Original_NetPlayerOfId)}, Std1{test::AnyFunction(&NetPlayerOfId)},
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
        Pair(ctx, "CallSession5bb910", cases, NoSetup, static_cast<Member0>(test::AnyFunction(Original_Net_CallSession5bb910)),
             Member0{test::AnyFunction(&Net_CallSession5bb910)}, m0);
        const kit::Effect sometimesZero = [](const kit::Call& call, const std::uint32_t*) -> std::uint32_t {
            return (call.args[0] & 3) == 0 ? 0 : call.args[0];
        };
        Pair(ctx, "InsertRecord20", cases, NoSetup, test::AnyFunction(Original_Net_InsertRecord20),
             Member1{test::AnyFunction(&Net_InsertRecord20)},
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
    Pair(ctx, "IsvListFirst20", cases, linkSetup, static_cast<Member0>(test::AnyFunction(Original_Net_IsvListFirst20)),
         static_cast<Member0>(test::AnyFunction(&Net_IsvListFirst20)), m0);
    Pair(ctx, "IsvListFirst0c", cases, linkSetup, static_cast<Member0>(test::AnyFunction(Original_Net_IsvListFirst0c)),
         static_cast<Member0>(test::AnyFunction(&Net_IsvListFirst0c)), m0);
    Pair(ctx, "LinkInit", cases, NoSetup, static_cast<Member1>(test::AnyFunction(Original_Net_LinkInit)),
         static_cast<Member1>(test::AnyFunction(&Net_LinkInit)),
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
        Pair(ctx, "EqualsKey20", cases, smallKeys, test::AnyFunction(Original_Net_EqualsKey20), Std2{test::AnyFunction(&Net_EqualsKey20)},
             keyCall);
        Pair(ctx, "LessKey20", cases, smallKeys, test::AnyFunction(Original_Net_LessKey20), Std2{test::AnyFunction(&Net_LessKey20)},
             keyCall);
        Pair(ctx, "LessKey", cases, smallKeys, test::AnyFunction(Original_Net_LessKey), Std2{test::AnyFunction(&Net_LessKey)},
             keyCall);
    }
    {
        kit::Stubs stubs;
        stubs.This<kNetVectorAssignBase, 1>().This<kMenuVectorAssignBase, 1>().This<kBareResize463510, 1>();
        const auto other = [](Member1 fn, std::uintptr_t base, test::Rng&) {
            return fn(base + kThis, nullptr, Ptr(base, kOther));
        };
        Pair(ctx, "Net vector assign", cases, VectorSetup, static_cast<Member1>(test::AnyFunction(Original_ConnectionShortcutVector_Assign)), f.vectorAssign, other);
        Pair(ctx, "Menu vector assign", cases, VectorSetup, static_cast<Member1>(test::AnyFunction(Original_RunningSessionVector_Assign)),
             Member1{test::AnyFunction(&RunningSessionVector_Assign)}, other);
        const kit::Effect sometimesZero = [](const kit::Call& call, const std::uint32_t*) -> std::uint32_t {
            return (call.args[0] % 3) == 0 ? 0 : call.args[0] + 1;
        };
        Pair(ctx, "VectorResize", cases, VectorSetup, static_cast<Member1>(test::AnyFunction(Original_RunningSessionVector_Resize)), Member1{test::AnyFunction(&RunningSessionVector_Resize)},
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
         [](IndexFn fn, std::uintptr_t base, test::Rng& r) { return fn(As<watcom::PtrVector>(base + kThis), nullptr, r.Range(0, 40)); });
    // EAX: the caller's in the original when nothing grows (no caller reads it).
    Pair(ctx, "VectorGrowZeroed", cases, dataVector, Original_Menu_VectorGrowZeroed, f.growZeroed,
         [](IndexFn fn, std::uintptr_t base, test::Rng& r) { return fn(As<watcom::PtrVector>(base + kThis), nullptr, r.Range(-3, 60)); }, 0);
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
             test::AnyFunction(Original_Menu_LeaveSessionState), Member0{test::AnyFunction(&Menu_LeaveSessionState)}, m0);
        // WCIsvSListBase::get: 0 or a node in the buffer.
        const kit::Effect node = [](const kit::Call& call, const std::uint32_t*) -> std::uint32_t {
            if (call.callee == kListGet) {
                return (call.args[0] & 3) == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kOther);
            }
            return (call.callee == kGetMember4 && (call.self & 4) == 0) ? 0 : call.callee ^ call.self;
        };
        Pair(ctx, "RemoveWaitable", cases, [](test::Rng&, std::uint8_t* b) { kit::FakeObject(b, kThis); },
             Member1{test::AnyFunction(Original_Menu_RemoveWaitable)}, Member1{test::AnyFunction(&Menu_RemoveWaitable)},
             [](Member1 fn, std::uintptr_t base, test::Rng& r) { return fn(base + kThis, nullptr, r.Next32()); },
             0xffffffffu, node);
        Pair(ctx, "SameWaitable", cases, NoSetup, test::AnyFunction(Original_Menu_SameWaitable),
             Std2{test::AnyFunction(&Menu_SameWaitable)},
             [](Std2 fn, std::uintptr_t base, test::Rng&) { return fn(Ptr(base, kThis), Ptr(base, kOther)); });
        Pair(ctx, "FtpPosition", cases, NoSetup, Member0{test::AnyFunction(Original_Menu_FtpPosition)}, Member0{test::AnyFunction(&Menu_FtpPosition)}, m0);
        Pair(ctx, "FtpByte8C", cases, NoSetup, Member0{test::AnyFunction(Original_Menu_FtpByte8C)}, Member0{test::AnyFunction(reinterpret_cast<menus::CFTPThread*>(&Menu_FtpByte8C))}, m0, 0xff);
        // `this` varies by 4 so that GetMember4's effect returns 0 sometimes.
        Pair(ctx, "FtpCloseHandle", cases, NoSetup, Member0{test::AnyFunction(Original_Menu_FtpCloseHandle)}, Member0{test::AnyFunction(&Menu_FtpCloseHandle)},
             [](Member0 fn, std::uintptr_t base, test::Rng& r) { return fn(base + kThis + 4 * r.Below(2), nullptr); },
             0xffffffffu, node);
    }
}

// Wrong: the bounce thread's header value without the + 5.
std::uint32_t __fastcall WrongBounceOnExit(std::uintptr_t self, void*) {
    const std::uint32_t result = Call0(kGameThreadOnExit, self);
    const BounceThread* const thread = As<BounceThread>(self);
    FinishEventFile(thread->recording, thread->playing, thread->event_file, thread->execute_step);
    return result;
}
// Wrong: the CRC without the final inversion.
std::uint32_t __fastcall WrongCrc(net::NetThread* self, void* edx, const void* data, std::int32_t dwords) {
    return ~CNetThread_Crc32(self, edx, data, dwords);
}
// Wrong: the kill message without the reason byte.
std::uint32_t __fastcall WrongSendKill(net::NetSession* self, void* edx, s3re::game::framework::CPlayer* to, std::uint32_t target,
                                       std::uint32_t) {
    return (CNetSession_SendKillPlayer(self, edx, to, target, 0), 0u);
}
// Wrong: the vector's length not decremented.
std::uint32_t __fastcall WrongRemoveAt(watcom::PtrVector* self, void* edx, std::int32_t index) {
    const std::uint32_t length = self->length;
    const std::uint32_t removed = Net_PtrVectorRemoveAt(self, edx, index);
    self->length = length;
    return removed;
}
// Wrong: the step lowered too (no max).
std::uint32_t __fastcall WrongCurrentStep(std::uintptr_t self, void*, std::uint32_t message, std::uint32_t player) {
    NetThread* const thread = As<NetThread>(self);
    if (thread->ttp_refused != 0) {
        CNetThread_OnNetCurrentStep(thread, nullptr, reinterpret_cast<const net::CurrentStepMessage*>(message), player);
        return 0;
    }
    const std::uint32_t before = thread->MinActivePlayerStep();
    thread->player_steps[player] = *reinterpret_cast<const std::uint32_t*>(message + 4);  // raw-ok: test
    if (thread->debug_log != 0) {
        GameDebugLog(texts::kNetOnNetCurrentStep, thread->player_steps[player], thread->player_steps[player]);
    }
    if (thread->MinActivePlayerStep() != before) {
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
    CNetThread_PostStatus(thread, edx, reinterpret_cast<const net::PingInfoMessage*>(message));
    if (thread->last_status != thread->now) {
        thread->last_status = last;
    }
    return 0;
}
// Wrong: one entry too few zeroed.
std::uint32_t __fastcall WrongGrowZeroed(watcom::PtrVector* self, void* edx, std::int32_t n) {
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
        case 2: wrong.sendKill = test::AnyFunction(&WrongSendKill); break;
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

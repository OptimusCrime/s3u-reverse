// CNetThread's step (Dirk\Net.cpp, wip/net-r15): the multiplayer lockstep
// thread's slot 9 and the parts it runs every step. thiscall (ECX = the
// thread; fields in net/net_thread_layout.h).
//
// CNetThread::Step (0x0046ab50, slot 9; was CNetThread::vf09): all in a
//   try block whose catch (Win32::CTimeout* e) deletes e (slot 0 with 1)
//   and returns: when the logic -> net queue (+0x48) is empty (its +0x24)
//   and the local player (+0x98) has no packets waiting (CLocalPlayer::
//   HasMessages 0x5c1440, AL), the bag at +0xac waits (WaitFor 0x463100
//   with App::WaitTime(1) 0x40d0e0 and 0). Then +0x378 = timeGetTime(),
//   ReceivePackets 0x46ada0,
//   ProcessLogicMessages 0x46ac80, PlayEventsFromFile 0x46b080,
//   CNetThread::ReportSilentPlayers 0x46de70, CNetThread::UpdatePlayerPresence 0x46e290. With d = +0x378 - +0x234: d >= +0x230
//   (signed) sets +0x23c; when +0x23c is set, d >= +0x238 and (+0xa4 or
//   +0xa0 is set): the log "NET: Transfer at %u" (the local player's step,
//   +0x1d4[+0x9c]) when +0x88, CNetThread::SendStepMessages 0x46b270 (the transfer) and +0x234 =
//   +0x378. Then +0x23c = 0. EAX: CGameThread::Main ignores it.
// CNetThread::ProcessLogicMessages (0x0046ac80; was Net_sub_46ac80): while
//   the logic -> net queue (+0x48) has messages (+0x24): the first dword
//   (MessageQueue::Pop 0x430980), with a size (byte 2) whose dword count
//   (size >> 2) is 2 or more the rest of the message, into a 100-dword
//   buffer; by type (byte 0): 5 MarkPlayerAndUpdate 0x46c6c0, 6
//   CNetThread::SendToPlayerMask 0x46c6e0, 0x20 CNetThread::OnLogicCurrentStep 0x46c170, 0x21 CNetThread::OnLogicRequest 0x46c3d0 (each with
//   the message); else Win32::ThrowAssertmentFailed("Ungültige
//   Logiknachricht", "E:\Siedler3\Dirk\Net.cpp", 499). EAX: Step ignores it.
// CNetThread::ReceivePackets (0x0046ada0; was Net_sub_46ada0): while the
//   local player (+0x98) has packets (slot 5): slot 7 (buffer, &size,
//   &sender) with size = 0x9c40 receives one into a 40,000-byte stack
//   buffer; when it fails (AL != 1) CNetThread::UpdatePlayerPresence 0x46e290 and on. Else the
//   sender's index i = GameSetup_sub_434ec0(g_gameSettings, sender +8),
//   the log "NET: Received netpacket at Step: %i From: %i Size: %i" (the
//   local player's step, i, size) when +0x88; with i != -1, +0x23d[i] set
//   and +0x251[i] clear: +0x268[i] = +0x378, +0x2b8[i] = 0, +0x54 += 1,
//   +0x58 += size, and when the packet's first dword is the CRC-32 of the
//   rest (CNetThread_Crc32 0x46dbd0 with (size - 4) >> 2 dwords) its
//   messages from offset 4 on (each at offset & ~3, advancing by its byte
//   2, while below size) go by type (byte 0) to: 6 PassToLogic 0x46c8b0,
//   0x10 NoOp_ret8 0x45c380, 0x13 CNetThread::OnNetAcknowledge 0x46d190, 0x16 CNetThread::OnNetNewHost 0x46d6a0,
//   0x17 CNetThread::OnMaxExecuteTo 0x46d7c0, 0x20 OnNetCurrentStep 0x46d610, 0x21
//   CNetThread::OnNetRequest 0x46c8d0 (message, i); 0x11 CNetThread::OnNetExecuteTo 0x46d370, 0x12 OnNetAnnounce
//   0x46cbd0, 0x18 CorrectExecuteTo 0x46d820, 0x22 PostStatus 0x46db40
//   (message); others: the log "Invalid NetMessage %i" and the packet's
//   end. A wrong CRC: +0x60 += 1 and ReportBadPacket(i). EAX: Step ignores
//   it.
// CNetThread::ReportBadPacket (0x0046b010; was Net_sub_46b010): (index)
//   ret 4: at most every 30 s per player (+0xe20[index], the difference to
//   +0x378 signed): +0xe20[index] = +0x378 and the 8-byte message {8, 0, 8,
//   1, index, 0, 0, 0} to the net -> logic queue (+0x4c; MessageQueue::Push
//   0x4309c0 with 2 dwords, 0). EAX: Push's, else index (no caller reads
//   it).
// CNetThread::FillPingInfo (0x0046bfe0): (message) ret 4: an unused local
//   Watcom vector of 10 ints (operator new(0x28), freed at the end after
//   its error hook 0x59f200); the 0x58-byte message zeroed, bytes 0..3 =
//   {0x22, +0xa4, 0x58, 1}; with +0xa4: words 4 / 6 = 0 and per player i
//   (of 20) the words at 8 + 4i: 0 / 0 for the local player (+0x9c), else
//   +0x380[i] / +0x378 - +0x268[i]; without: the log "NET: FillPingInfo
//   Time: %i LastReceive: %i Diff: %i" when +0x88, and the words 4 / 6 =
//   +0x380[p] / +0x378 - +0x268[p] for p = +0xa8. EAX: the callers ignore
//   it.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/logic/message_queue.h"
#include "game/net/net_thread_layout.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
std::uint32_t __fastcall CNetThread_CorrectExecuteTo(
    std::uint32_t self, void* edx, const net::ExecuteToMessage* message);  // game/net/net_thread_correct_execute.cpp
std::uint32_t __fastcall CNetThread_SendToPlayerMask(
    std::uint32_t self, void* edx, const net::NetMessageHead* message);  // game/net/net_thread_send_mask.cpp
std::uint32_t __fastcall CNetThread_OnLogicCurrentStep(
    std::uint32_t self, void* edx, const net::TickMessage* message);  // game/net/net_thread_tick_message.cpp
std::uint32_t __fastcall CNetThread_OnNetAnnounce(net::NetThread* self, void*,
                                                  const std::uint8_t* packet);  // game/net/net_thread_announce.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_HasMessages(void* self,
                                                          void*);  // game/framework/directx_play_players.cpp
std::uint32_t __fastcall App_WaitTime(std::uint32_t kind);         // game/framework/wait_times.cpp
std::uint32_t __fastcall CNetThread_ReceivePackets(std::uintptr_t self, void*);  // game/net/net_thread_step.cpp
std::uint32_t __fastcall CNetThread_ProcessLogicMessages(std::uintptr_t self,
                                                         void*);           // game/net/net_thread_step.cpp
void __fastcall CNetThread_PlayEventsFromFile(std::uint32_t self, void*);  // game/net/net_thread_play_events.cpp
std::uint32_t __fastcall CNetThread_ReportSilentPlayers(std::uint32_t self,
                                                        void*);  // game/net/net_thread_timeouts.cpp
std::uint32_t __fastcall CNetThread_UpdatePlayerPresence(std::uint32_t self,
                                                         void*);  // game/net/net_thread_left_players.cpp
std::uint32_t __fastcall CNetThread_SendStepMessages(std::uint32_t self,
                                                     void*);  // game/net/net_thread_send_steps.cpp
std::uint32_t __fastcall CNetThread_MarkPlayerAndUpdate(std::uintptr_t self, void*,
                                                        std::uint32_t packet);  // game/net/net_small.cpp
std::uint32_t __fastcall CNetThread_PassToLogic(std::uintptr_t self, void*, std::uint32_t packet,
                                                std::uint32_t);  // game/net/net_small.cpp
void NoOp_ret8();                                                // game/ui/ui_constant_slots.cpp
std::uint32_t __fastcall CNetThread_OnNetExecuteTo(
    ::s3re::game::net::NetThread* self, void*, const std::uint8_t* message);  // game/net/net_thread_execute_to.cpp
std::uint32_t __fastcall CNetThread_OnNetAcknowledge(::s3re::game::net::NetThread* self, void*,
                                                     const std::uint8_t* message,
                                                     std::uint32_t player);  // game/net/net_thread_acknowledge.cpp
std::uint32_t __fastcall CNetThread_OnNetNewHost(std::uintptr_t self, void*, std::uint32_t,
                                                 std::uint32_t player);  // game/net/net_session_small.cpp
std::uint32_t __fastcall CNetThread_OnMaxExecuteTo(std::uintptr_t self, void*, std::uint32_t message,
                                                   std::uint32_t player);  // game/net/net_session_small.cpp
std::uint32_t __fastcall CNetThread_OnNetCurrentStep(std::uintptr_t self, void*, std::uint32_t message,
                                                     std::uint32_t player);  // game/net/net_small.cpp
std::uint32_t __fastcall CNetThread_PostStatus(std::uintptr_t self, void*,
                                               std::uint32_t message);  // game/net/net_small.cpp
std::uint32_t __fastcall GameSettings_NetIdOfPlayer(::s3re::game::GameSettings* self, void*,
                                                    std::uint32_t id);  // game/ui/game_settings_player_update.cpp
std::uint32_t __fastcall CNetThread_Crc32(std::uintptr_t self, void*, std::uint32_t data,
                                          std::int32_t dwords);  // game/net/net_small.cpp
std::uint32_t __fastcall CNetThread_ReportBadPacket(std::uintptr_t self, void*,
                                                    std::uint32_t index);  // game/net/net_thread_step.cpp
void NoOp();                                                               // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game
namespace s3re::tooling {
std::uint32_t __fastcall OnLogicRequestWithTooling(std::uint32_t self, void* edx,
                                                   const std::uint8_t* message);  // tooling/net_schedule.cpp
std::uint32_t __fastcall OnNetRequestWithTooling(::s3re::game::net::NetThread* self, void* edx,
                                                 const std::uint8_t* message,
                                                 std::uint32_t player);  // tooling/net_schedule.cpp
}  // namespace s3re::tooling

namespace s3re::game {

namespace {

using net::kNetPlayers;
using net::NetThread;

constexpr std::uintptr_t kLocalPlayerHasMessages = 0x005c1440;  // DirectX::CLocalPlayer::HasMessages (ours)
constexpr std::uintptr_t kWaitTime = 0x0040d0e0;                // App::WaitTime (ours; ECX = the kind)
S3RE_CODE_CONSTANT std::uintptr_t kBagWaitFor = S3RE_CODE(0x00463100, Hooked_CWin32WaitableBag_WaitFor);              // CWin32WaitableBag<CWin32Waitable>::WaitFor
constexpr std::uintptr_t kReceivePackets = 0x0046ada0;          // ours, below
constexpr std::uintptr_t kProcessLogicMessages = 0x0046ac80;    // ours, below
constexpr std::uintptr_t kPlayEventsFromFile = 0x0046b080;      // CNetThread::PlayEventsFromFile
constexpr std::uintptr_t kNet46de70 = 0x0046de70;               // CNetThread::ReportSilentPlayers 0x46de70
constexpr std::uintptr_t kNet46e290 = 0x0046e290;               // CNetThread::UpdatePlayerPresence 0x46e290
constexpr std::uintptr_t kTransfer = 0x0046b270;                // CNetThread::SendStepMessages (the transfer)
constexpr std::uintptr_t kQueuePop = 0x00430980;                // MessageQueue::Pop (ours)
constexpr std::uintptr_t kQueuePush = 0x004309c0;               // MessageQueue::Push (ours)
constexpr std::uintptr_t kMarkPlayerAndUpdate = 0x0046c6c0;     // ours (net_small.cpp)
constexpr std::uintptr_t kNet46c6e0 = 0x0046c6e0;
constexpr std::uintptr_t kNet46c170 = 0x0046c170;
constexpr std::uintptr_t kNet46c3d0 = 0x0046c3d0;
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (ours)
constexpr std::uintptr_t kSettingsPlayerIndex = 0x00434ec0;     // GameSetup_sub_434ec0 (net id -> index)
constexpr std::uintptr_t kCrc32 = 0x0046dbd0;                   // CNetThread_Crc32 (ours)
constexpr std::uintptr_t kReportBadPacket = 0x0046b010;         // ours, below
constexpr std::uintptr_t kPassToLogic = 0x0046c8b0;             // ours (net_small.cpp)
constexpr std::uintptr_t kNoOpRet8 = 0x0045c380;                // NoOp_ret8
constexpr std::uintptr_t kNet46d370 = 0x0046d370;
constexpr std::uintptr_t kOnNetAnnounce = 0x0046cbd0;           // CNetThread::OnNetAnnounce
constexpr std::uintptr_t kNet46d190 = 0x0046d190;
constexpr std::uintptr_t kNet46d6a0 = 0x0046d6a0;
constexpr std::uintptr_t kNet46d7c0 = 0x0046d7c0;
constexpr std::uintptr_t kCorrectExecuteTo = 0x0046d820;        // CNetThread::CorrectExecuteTo
constexpr std::uintptr_t kOnNetCurrentStep = 0x0046d610;        // ours (net_small.cpp)
constexpr std::uintptr_t kNet46c8d0 = 0x0046c8d0;
constexpr std::uintptr_t kPostStatus = 0x0046db40;              // ours (net_small.cpp)
constexpr std::uintptr_t kErrorHook = 0x0059f200;               // the Watcom containers' (empty) error hook

constexpr std::uint32_t kWaitKindNet = 1;            // App::WaitTime's kind for this wait
constexpr std::uint32_t kSlotHasPackets = 5;         // the local player's slots
constexpr std::uint32_t kSlotReceive = 7;
constexpr std::uint32_t kPacketBufferBytes = 0x9c40;  // 40,000
constexpr std::uint32_t kPlayerNetId = 8;            // the sender's net id (DirectX::CPlayer +8)
constexpr std::uint32_t kPacketHeaderBytes = 4;      // the CRC
constexpr std::uint32_t kLogicMessageDwords = 100;   // ProcessLogicMessages' buffer
constexpr std::uint32_t kAssertLine = 499;           // Net.cpp line of the invalid-message assertion
constexpr std::int32_t kBadPacketIntervalMs = 30000;
constexpr std::uint32_t kPingVectorBytes = 0x28;     // FillPingInfo's unused vector (10 ints)
constexpr std::uint32_t kPingInfoBytes = 0x58;

// Logic -> net message types (ProcessLogicMessages).
enum class LogicMessage : std::uint8_t {
    MarkPlayer = 5,
    Type6 = 6,
    Type32 = 0x20,
    Type33 = 0x21,
};

// Net message types (ReceivePackets).
enum class NetMessage : std::uint8_t {
    ToLogic = 6,
    Ignored = 0x10,
    Type17 = 0x11,
    Announce = 0x12,
    Type19 = 0x13,
    Type22 = 0x16,
    Type23 = 0x17,
    CorrectExecuteTo = 0x18,
    CurrentStep = 0x20,
    Type33 = 0x21,
    Status = 0x22,
};

constexpr std::uint8_t kMessageBadPacket = 8;   // ReportBadPacket's message to the logic
constexpr std::uint8_t kMessagePingInfo = 0x22;  // FillPingInfo's message

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

NetThread* AsThread(std::uintptr_t self) {
    return reinterpret_cast<NetThread*>(self);
}

std::uint32_t Call0(std::uintptr_t function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}
std::uint32_t Call3(std::uintptr_t function, std::uintptr_t self, std::uint32_t a, std::uint32_t b,
                    std::uint32_t c) {
    return reinterpret_cast<Member3>(function)(self, nullptr, a, b, c);
}
std::uint32_t Slot(std::uint32_t object, std::uint32_t slot) {
    return (*reinterpret_cast<const std::uint32_t* const*>(object))[slot];
}
std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t QueueCount(std::uint32_t queue) {
    return *reinterpret_cast<const std::uint32_t*>(queue + 0x24);  // raw-ok: MessageQueue +0x24 (its count)
}
std::uint32_t LocalStep(const NetThread* thread) {
    return thread->player_steps[thread->local_index];
}

int TimeoutFilter(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCTimeoutPointer, ".PAVCTimeout@Win32@@");
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// 0x46ab75..0x46aba6: waits for work when there is none.
void WaitForWork(NetThread* thread) {
    if (QueueCount(thread->to_net_queue) == 0 &&
        static_cast<std::uint8_t>(S3RE_CALL(kLocalPlayerHasMessages, DirectX_CLocalPlayer_HasMessages)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(thread->local_player)), nullptr)) != 1) {
        const std::uint32_t timeout = S3RE_CALL_AS(kWaitTime, App_WaitTime, Member0)(kWaitKindNet, nullptr);
        reinterpret_cast<Member2>(kBagWaitFor)(Address(thread->bag), nullptr, timeout, 0);
    }
}

void StepBody(std::uintptr_t self);

}  // namespace

// Purpose: One step of the multiplayer network thread: waits for work,
// then receives the other players' packets, passes on the logic thread's
// messages and sends this player's commands when it is time to.
std::uint32_t __fastcall CNetThread_Step(std::uintptr_t self, void*) {
    void* caught = nullptr;
    __try {
        StepBody(self);
    } __except (TimeoutFilter(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
    return 0;
}

namespace {

// 0x46ab72..0x46ac4a: Step's try block.
void StepBody(std::uintptr_t self) {
    NetThread* const thread = AsThread(self);
    WaitForWork(thread);
    thread->now = g_importTimeGetTime.get()();
    S3RE_CALL(kReceivePackets, CNetThread_ReceivePackets)(self, nullptr);
    S3RE_CALL(kProcessLogicMessages, CNetThread_ProcessLogicMessages)(self, nullptr);
    S3RE_CALL(kPlayEventsFromFile, CNetThread_PlayEventsFromFile)(self, nullptr);
    S3RE_CALL(kNet46de70, CNetThread_ReportSilentPlayers)(self, nullptr);
    S3RE_CALL(kNet46e290, CNetThread_UpdatePlayerPresence)(self, nullptr);
    const std::int32_t sinceTransfer = static_cast<std::int32_t>(thread->now - thread->last_transfer);
    if (sinceTransfer >= thread->transfer_interval) {
        thread->step_changed = 1;
    }
    if (thread->step_changed != 0 && sinceTransfer >= thread->transfer_min &&
        (thread->status_zero != 0 || thread->unk0a0 != 0)) {
        if (thread->debug_log != 0) {
            GameDebugLog(texts::kNetTransferAt, LocalStep(thread));
        }
        S3RE_CALL(kTransfer, CNetThread_SendStepMessages)(self, nullptr);
        thread->last_transfer = thread->now;
    }
    thread->step_changed = 0;
}

}  // namespace

// Purpose: Handles the messages the logic thread sent to the network
// thread (commands to send, player changes).
std::uint32_t __fastcall CNetThread_ProcessLogicMessages(std::uintptr_t self, void*) {
    NetThread* const thread = AsThread(self);
    std::uint32_t message[kLogicMessageDwords];
    while (QueueCount(thread->to_net_queue) != 0) {
        message[0] = *reinterpret_cast<const std::uint32_t*>(Address(S3RE_CALL(kQueuePop, MessageQueue_Pop)(
            reinterpret_cast<MessageQueue*>(static_cast<std::uintptr_t>(thread->to_net_queue)), nullptr)));
        const std::uint32_t dwords = reinterpret_cast<const std::uint8_t*>(message)[2] >> 2;
        for (std::uint32_t i = 1; i < dwords; ++i) {
            message[i] = *reinterpret_cast<const std::uint32_t*>(Address(S3RE_CALL(kQueuePop, MessageQueue_Pop)(
                reinterpret_cast<MessageQueue*>(static_cast<std::uintptr_t>(thread->to_net_queue)), nullptr)));
        }
        const std::uint32_t at = Address(message);
        const auto type = static_cast<std::uint8_t>(message[0]);
        switch (static_cast<LogicMessage>(type)) {
            case LogicMessage::MarkPlayer:
                S3RE_CALL(kMarkPlayerAndUpdate, CNetThread_MarkPlayerAndUpdate)(self, nullptr, at);
                break;
            case LogicMessage::Type6:
                S3RE_CALL_AS(kNet46c6e0, CNetThread_SendToPlayerMask, Member1)(self, nullptr, at);
                break;
            case LogicMessage::Type32:
                S3RE_CALL_AS(kNet46c170, CNetThread_OnLogicCurrentStep, Member1)(self, nullptr, at);
                break;
            case LogicMessage::Type33:
                S3RE_CALL(kNet46c3d0, tooling::OnLogicRequestWithTooling)(
                    self, nullptr, reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(at)));
                break;
            default:
                S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(texts::kNetInvalidLogicMessage,
                                                                               texts::kNetCppFile, kAssertLine);
                break;
        }
    }
    return 0;
}

namespace {

// 0x46aeac..0x46af7d: the messages of one packet (from offset 4).
void DispatchPacket(std::uintptr_t self, const std::uint8_t* packet, std::uint32_t size, std::uint32_t sender) {
    std::uint32_t offset = kPacketHeaderBytes;
    while (offset < size) {
        const std::uint8_t* const message = packet + (offset & ~3u);
        const std::uint32_t at = Address(message);
        const std::uint8_t type = message[0];
        switch (static_cast<NetMessage>(type)) {
            case NetMessage::ToLogic:
                S3RE_CALL(kPassToLogic, CNetThread_PassToLogic)(self, nullptr, at, sender);
                break;
            case NetMessage::Ignored:
                S3RE_CALL_AS(kNoOpRet8, NoOp_ret8, Member2)(self, nullptr, at, sender);
                break;
            case NetMessage::Type17:
                S3RE_CALL(kNet46d370, CNetThread_OnNetExecuteTo)(
                    reinterpret_cast<net::NetThread*>(static_cast<std::uintptr_t>(self)), nullptr,
                    reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(at)));
                break;
            case NetMessage::Announce:
                S3RE_CALL_TOOLED(0x0046cbd0, Hooked_CNetThread_OnNetAnnounce, decltype(&CNetThread_OnNetAnnounce))(
                    reinterpret_cast<net::NetThread*>(static_cast<std::uintptr_t>(self)), nullptr,
                    reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(at)));
                break;
            case NetMessage::Type19:
                S3RE_CALL(kNet46d190, CNetThread_OnNetAcknowledge)(
                    reinterpret_cast<net::NetThread*>(static_cast<std::uintptr_t>(self)), nullptr,
                    reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(at)), sender);
                break;
            case NetMessage::Type22:
                S3RE_CALL(kNet46d6a0, CNetThread_OnNetNewHost)(self, nullptr, at, sender);
                break;
            case NetMessage::Type23:
                S3RE_CALL(kNet46d7c0, CNetThread_OnMaxExecuteTo)(self, nullptr, at, sender);
                break;
            case NetMessage::CorrectExecuteTo:
                S3RE_CALL_AS(kCorrectExecuteTo, CNetThread_CorrectExecuteTo, Member1)(self, nullptr, at);
                break;
            case NetMessage::CurrentStep:
                S3RE_CALL(kOnNetCurrentStep, CNetThread_OnNetCurrentStep)(self, nullptr, at, sender);
                break;
            case NetMessage::Type33:
                S3RE_CALL(kNet46c8d0, tooling::OnNetRequestWithTooling)(
                    reinterpret_cast<net::NetThread*>(static_cast<std::uintptr_t>(self)), nullptr,
                    reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(at)), sender);
                break;
            case NetMessage::Status:
                S3RE_CALL(kPostStatus, CNetThread_PostStatus)(self, nullptr, at);
                break;
            default:
                GameDebugLog(texts::kNetInvalidNetMessage, static_cast<std::uint32_t>(message[0]));
                return;  // (the original jumps past the end: size + 0x10000)
        }
        offset += message[2];
    }
}

}  // namespace

// Purpose: Receives the packets the other players sent, checks them and
// hands their messages to the handlers.
std::uint32_t __fastcall CNetThread_ReceivePackets(std::uintptr_t self, void*) {
    NetThread* const thread = AsThread(self);
    std::uint8_t packet[kPacketBufferBytes];
    while (Call0(Slot(thread->local_player, kSlotHasPackets), thread->local_player) != 0) {
        std::uint32_t size = kPacketBufferBytes;
        std::uint32_t sender = 0;  // (uninitialized in the original; the slot sets it)
        const auto received = static_cast<std::uint8_t>(Call3(Slot(thread->local_player, kSlotReceive),
                                                              thread->local_player, Address(packet),
                                                              Address(&size), Address(&sender)));
        if (received != 1) {
            S3RE_CALL(kNet46e290, CNetThread_UpdatePlayerPresence)(self, nullptr);
            continue;
        }
        const std::uint32_t netId = *reinterpret_cast<const std::uint32_t*>(sender + kPlayerNetId);  // raw-ok: CPlayer +8
        const std::uint32_t index = S3RE_CALL(kSettingsPlayerIndex, GameSettings_NetIdOfPlayer)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(g_gameSettings.address())), nullptr,
            netId);
        if (thread->debug_log != 0) {
            GameDebugLog(texts::kNetReceivedPacket, LocalStep(thread), index, size);
        }
        if (index == 0xffffffffu || thread->player_active[index] == 0 || thread->player_marks[index] != 0) {
            continue;
        }
        thread->player_times[index] = thread->now;
        thread->player_misses[index] = 0;
        thread->packets_received += 1;
        thread->bytes_received += size;
        std::uint32_t crc = 0;
        std::memcpy(&crc, packet, sizeof(crc));
        if (crc != S3RE_CALL(kCrc32, CNetThread_Crc32)(self, nullptr, Address(packet + kPacketHeaderBytes),
                                                       (size - kPacketHeaderBytes) >> 2)) {
            thread->bad_packets += 1;
            S3RE_CALL(kReportBadPacket, CNetThread_ReportBadPacket)(self, nullptr, index);
            continue;
        }
        if (size > kPacketHeaderBytes) {
            DispatchPacket(self, packet, size, index);
        }
    }
    return 0;
}

// Purpose: Tells the logic thread (at most every 30 seconds per player)
// that a player's packet arrived damaged.
std::uint32_t __fastcall CNetThread_ReportBadPacket(std::uintptr_t self, void*, std::uint32_t index) {
    NetThread* const thread = AsThread(self);
    const std::uint8_t message[8] = {kMessageBadPacket, 0, 8, 1, static_cast<std::uint8_t>(index), 0, 0, 0};
    if (static_cast<std::int32_t>(thread->now - thread->bad_packet_times[index]) < kBadPacketIntervalMs) {
        return index;
    }
    thread->bad_packet_times[index] = thread->now;
    return S3RE_CALL_TOOLED(0x004309c0, Hooked_MessageQueue_Push, Member3)(thread->from_net_queue, nullptr, Address(message),
                                                                sizeof(message) / 4, 0);
}

// Purpose: Fills the ping-information message (each player's step and the
// time since its last packet) for the other players.
std::uint32_t __fastcall CNetThread_FillPingInfo(std::uintptr_t self, void*, std::uint32_t messageAddress) {
    NetThread* const thread = AsThread(self);
    // An unused local Watcom vector of 10 ints: only its allocation is left
    // (its vtables on the stack are not stored).
    struct {
        std::uint32_t vtable;
        std::uint32_t unk04;
        void* data;
    } unused{0, 0, msvc6::GameOperatorNew(kPingVectorBytes)};
    auto* const message = reinterpret_cast<std::uint8_t*>(messageAddress);
    std::memset(message, 0, kPingInfoBytes);
    message[0] = kMessagePingInfo;
    message[1] = thread->status_zero;
    message[2] = kPingInfoBytes;
    message[3] = 1;
    auto putWords = [](std::uint8_t* at, std::uint32_t step, std::uint32_t time) {
        const std::uint16_t words[2] = {static_cast<std::uint16_t>(step), static_cast<std::uint16_t>(time)};
        std::memcpy(at, words, sizeof(words));
    };
    if (thread->status_zero != 0) {
        putWords(message + 4, 0, 0);
        for (int i = 0; i < kNetPlayers; ++i) {
            if (static_cast<std::uint32_t>(i) == thread->local_index) {
                putWords(message + 8 + 4 * i, 0, 0);
            } else {
                putWords(message + 8 + 4 * i, thread->average_ping[i], thread->now - thread->player_times[i]);
            }
        }
    } else {
        const std::uint32_t player = thread->status_player;
        if (thread->debug_log != 0) {
            GameDebugLog(texts::kNetFillPingInfo, thread->now, thread->player_times[player],
                         thread->now - thread->player_times[player]);
        }
        putWords(message + 4, thread->average_ping[player], thread->now - thread->player_times[player]);
    }
    if (unused.data == nullptr) {
        return 0;
    }
    S3RE_CALL_AS(kErrorHook, NoOp, Member0)(Address(&unused), nullptr);
    return msvc6::GameOperatorDelete(unused.data);
}

S3RE_HOOK(0x0046ab50, CNetThread_Step, Member0, Original_CNetThread_Step, CNetThread_Step);
S3RE_HOOK(0x0046ac80, CNetThread_ProcessLogicMessages, Member0, Original_CNetThread_ProcessLogicMessages,
          CNetThread_ProcessLogicMessages);
S3RE_HOOK(0x0046ada0, CNetThread_ReceivePackets, Member0, Original_CNetThread_ReceivePackets,
          CNetThread_ReceivePackets);
S3RE_HOOK(0x0046b010, CNetThread_ReportBadPacket, Member1, Original_CNetThread_ReportBadPacket,
          CNetThread_ReportBadPacket);
S3RE_HOOK(0x0046bfe0, CNetThread_FillPingInfo, Member1, Original_CNetThread_FillPingInfo, CNetThread_FillPingInfo);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the thread at kThis in a random buffer,
// callees recording stubs. Compared: EAX where defined, the calls (with the
// messages' first 16 bytes), the whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uint32_t kDebugLog = 0x00428720;
constexpr std::size_t kQueue = 0x2c00;      // the logic -> net queue (+0x24 count, +0x28 cursor)
constexpr std::size_t kPlayer = 0x2d00;     // the local player (own vtable)
constexpr std::size_t kSender = 0x2d80;     // the sender player (+8 its net id)
constexpr std::size_t kCaseFlags = 0x2e00;  // per-case choices read by the effects
constexpr std::size_t kThrown = 0x2e40;     // the thrown CTimeout (fake vtable)
constexpr std::size_t kMessages = 0x3000;   // queued logic messages (0x400 bytes)
constexpr std::size_t kOther = 0x3400;      // an argument area

std::uint8_t* Buffer() {
    return reinterpret_cast<std::uint8_t*>(kit::Current().base);
}
std::uint32_t& BufferDword(std::size_t offset) {
    return *reinterpret_cast<std::uint32_t*>(Buffer() + offset);
}

// The local player's slots 5 (no arguments) and 7 (3 output pointers:
// their contents are not recorded).
std::uint32_t __fastcall HasPacketsStub(std::uint32_t self, void*) {
    return kit::Record(kit::kVirtualId + 4 * kSlotHasPackets, self, nullptr, 0);
}
std::uint32_t __fastcall ReceiveStub(std::uint32_t self, void*, std::uint32_t buffer, std::uint32_t size,
                                     std::uint32_t sender) {
    const std::uint32_t args[3] = {buffer, size, sender};
    return kit::Record(kit::kVirtualId + 4 * kSlotReceive, self, args, 3, false);
}
std::uint32_t g_playerVtable[8];

// Callees with a message argument whose bytes past the message are stack
// leftovers: recorded without the pointee; the effect hashes the message.
template <std::uint32_t Id>
std::uint32_t __fastcall MessageStub(std::uint32_t self, void*, std::uint32_t message) {
    return kit::Record(Id, self, &message, 1, false);
}
std::uint32_t __fastcall PushStub(std::uint32_t self, void*, std::uint32_t message, std::uint32_t dwords,
                                  std::uint32_t flag) {
    const std::uint32_t args[3] = {message, dwords, flag};
    return kit::Record(kQueuePush, self, args, 3, false);
}
std::uint32_t HashBytes(const std::uint8_t* bytes, std::uint32_t count) {
    std::uint32_t hash = 0x811c9dc5u;
    for (std::uint32_t i = 0; i < count; ++i) {
        hash = (hash ^ bytes[i]) * 16777619u;
    }
    return hash;
}
// The defined dwords of a logic message (ProcessLogicMessages).
std::uint32_t LogicMessageBytes(const std::uint8_t* message) {
    const std::uint32_t dwords = message[2] >> 2;
    return 4 * (dwords > 1 ? dwords : 1);
}

std::uint32_t g_fakeNow = 0;
std::uint32_t __stdcall FakeTimeGetTime() {
    return g_fakeNow;
}

// The callees' results and side effects.
std::uint32_t Effects(const kit::Call& call, const std::uint32_t* raw) {
    const std::uint32_t flags = BufferDword(kCaseFlags);
    switch (call.callee) {
    case kLocalPlayerHasMessages:
        return (flags & 1) != 0 ? 1 : (flags & 0x100);
    case kProcessLogicMessages:  // a timeout later in Step's try block
        if ((flags & 0x30) == 0x30) {
            void* object = Buffer() + kThrown;
            using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t info);
            S3RE_CALL_AS(0x0061f027, msvc6::Crt_CxxThrowException, ThrowFn)(&object, throw_info::kCTimeoutPointer);
        }
        return 0;
    case kBagWaitFor:
        if ((flags & 2) != 0) {
            void* object = Buffer() + kThrown;
            using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t info);
            S3RE_CALL_AS(0x0061f027, msvc6::Crt_CxxThrowException, ThrowFn)(&object, throw_info::kCTimeoutPointer);
        }
        return 0;
    case kit::kVirtualId + 4 * kSlotHasPackets: {
        std::uint32_t& left = BufferDword(kCaseFlags + 4);
        if (left == 0) {
            return 0;
        }
        --left;
        return (flags & 4) != 0 ? 0x100 : 1;  // (a nonzero result, also outside AL)
    }
    case kit::kVirtualId + 4 * kSlotReceive: {
        // A packet: a CRC dword, then messages of the case's types.
        std::uint32_t& serial = BufferDword(kCaseFlags + 8);
        ++serial;
        test::Rng rng(flags * 977 + serial);
        auto* const packet = reinterpret_cast<std::uint8_t*>(raw[0]);
        const std::uint32_t size = rng.Chance(1, 8) ? rng.Below(6) : 4 + rng.Below(120);
        rng.Fill(packet, size + 64);
        static constexpr std::uint8_t kTypes[] = {6, 0x10, 0x11, 0x12, 0x13, 0x16, 0x17, 0x18, 0x20, 0x21, 0x22, 7};
        for (std::uint32_t at = 4; at < size + 64; at += 4) {
            packet[at] = rng.Chance(1, 16) ? static_cast<std::uint8_t>(rng.Next32()) : kTypes[rng.Below(11)];
            packet[at + 2] = static_cast<std::uint8_t>(1 + rng.Below(rng.Chance(1, 2) ? 12 : 40));
        }
        *reinterpret_cast<std::uint32_t*>(raw[1]) = size;
        *reinterpret_cast<std::uint32_t*>(raw[2]) = static_cast<std::uint32_t>(kit::Current().base + kSender);
        BufferDword(kSender + 8) = rng.Below(12);
        return rng.Chance(1, 6) ? 0x100 + rng.Below(2) * 2 : 0x1 | (rng.Below(2) << 8);
    }
    case kSettingsPlayerIndex:
        return raw[0] < 9 ? raw[0] : 0xffffffffu;
    case kCrc32: {
        const std::uint32_t stored = *reinterpret_cast<const std::uint32_t*>(raw[0] - 4);
        return (raw[1] % 5) == 0 ? stored + 1 : stored;
    }
    case kQueuePop: {
        std::uint32_t& count = BufferDword(kQueue + 0x24);
        std::uint32_t& cursor = BufferDword(kQueue + 0x28);
        if (count != 0) {  // (the rest of a message the queue doesn't have)
            count -= 1;
        }
        const std::uint32_t at = static_cast<std::uint32_t>(kit::Current().base + kMessages + (cursor & 0x3fc));
        cursor += 4;
        return at;
    }
    case kMarkPlayerAndUpdate:
    case kNet46c6e0:
    case kNet46c170:
    case kNet46c3d0: {
        const auto* message = reinterpret_cast<const std::uint8_t*>(raw[0]);
        return HashBytes(message, LogicMessageBytes(message));
    }
    case kQueuePush:
        return HashBytes(reinterpret_cast<const std::uint8_t*>(raw[0]), 4 * raw[1]) + raw[2];
    default:
        return call.callee ^ call.self;
    }
}

// Patches for the custom stubs (restored by the destructor).
class CustomStubs {
public:
    CustomStubs& Patch(std::uint32_t address, const void* stub) {
        test::PatchJump(address, stub);
        patched_[count_++] = address;
        return *this;
    }
    ~CustomStubs() {
        while (count_ > 0) {
            test::UnpatchJump(patched_[--count_]);
        }
    }

private:
    std::uint32_t patched_[8] = {};
    int count_ = 0;
};

void StepSetup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kThis + 0x48, kQueue);
    kit::Put(b, kQueue + 0x24, r.Chance(1, 2) ? 0 : r.Next32());
    kit::Link(b, kThis + 0x98, kPlayer);
    kit::Put(b, kCaseFlags, r.Next32());
    kit::FakeObject(b, kThrown);
    kit::Put(b, kThis + 0x9c, r.Below(20));                                         // raw-ok: test setup
    const std::uint32_t now = r.Next32();
    g_fakeNow = now;
    kit::Put(b, kThis + 0x234, now - static_cast<std::uint32_t>(r.Range(-50, 400)));  // raw-ok: test setup
    kit::Put(b, kThis + 0x230, static_cast<std::uint32_t>(r.Range(-10, 300)));        // raw-ok: test setup
    kit::Put(b, kThis + 0x238, static_cast<std::uint32_t>(r.Range(-10, 300)));        // raw-ok: test setup
    b[kThis + 0x23c] = r.Chance(1, 2) ? 0 : 1;                                         // raw-ok: test setup
    b[kThis + 0xa4] = r.Chance(1, 2) ? 0 : 1;                                          // raw-ok: test setup
    kit::Put(b, kThis + 0xa0, r.Chance(1, 2) ? 0 : r.Next32());                        // raw-ok: test setup
    b[kThis + 0x88] = r.Chance(1, 2) ? 0 : 1;                                          // raw-ok: test setup
}

void ReceiveSetup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kThis + 0x98, kPlayer);
    kit::Link(b, kPlayer, kOther + 0x200);
    std::memcpy(b + kOther + 0x200, g_playerVtable, sizeof(g_playerVtable));
    kit::Put(b, kCaseFlags, r.Next32());
    kit::Put(b, kCaseFlags + 4, r.Below(6));
    kit::Put(b, kThis + 0x9c, r.Below(20));  // raw-ok: test setup
    b[kThis + 0x88] = r.Chance(1, 2) ? 0 : 1;  // raw-ok: test setup
    for (int i = 0; i < 9; ++i) {
        b[kThis + 0x23d + i] = r.Chance(1, 4) ? 0 : 1;  // raw-ok: test setup
        b[kThis + 0x251 + i] = r.Chance(3, 4) ? 0 : 1;  // raw-ok: test setup
    }
}

void LogicSetup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kThis + 0x48, kQueue);
    kit::Put(b, kQueue + 0x24, r.Below(40));
    kit::Put(b, kQueue + 0x28, 0);
    static constexpr std::uint8_t kTypes[] = {5, 6, 0x20, 0x21};
    for (std::size_t at = kMessages; at < kMessages + 0x400; at += 4) {
        if (r.Chance(1, 3)) {
            b[at] = r.Chance(1, 8) ? static_cast<std::uint8_t>(r.Next32()) : kTypes[r.Below(4)];
            b[at + 2] = static_cast<std::uint8_t>(r.Chance(1, 2) ? r.Below(32) : r.Next32());
        }
    }
}

void BadPacketSetup(test::Rng& r, std::uint8_t* b) {
    const std::uint32_t now = r.Next32();
    kit::Put(b, kThis + 0x378, now);  // raw-ok: test setup
    for (int i = 0; i < 20; ++i) {
        kit::Put(b, kThis + 0xe20 + 4 * i,  // raw-ok: test setup
                 now - 30000 + static_cast<std::uint32_t>(r.Range(-3, 3)) *
                                   (r.Chance(1, 4) ? 0x40000000u : r.Chance(1, 2) ? 1u : 1000u));
    }
}

void PingSetup(test::Rng& r, std::uint8_t* b) {
    b[kThis + 0xa4] = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(r.Next32());  // raw-ok: test setup
    b[kThis + 0x88] = r.Chance(1, 2) ? 0 : 1;                                       // raw-ok: test setup
    kit::Put(b, kThis + 0x9c, r.Chance(1, 4) ? r.Next32() : r.Below(20));          // raw-ok: test setup
    kit::Put(b, kThis + 0xa8, r.Below(20));                                         // raw-ok: test setup
}

std::uint32_t PingEffect(const kit::Call& call, const std::uint32_t* raw) {
    if (call.callee == msvc6::kOperatorNew) {
        return (raw[0] & 1) == 0 && (BufferDword(kThis + 0xa8) & 3) == 0  // raw-ok: test
                   ? 0
                   : static_cast<std::uint32_t>(kit::Current().base + kOther);
    }
    return call.callee;
}

struct Functions {
    Member0 step = &CNetThread_Step;
    Member0 logic = &CNetThread_ProcessLogicMessages;
    Member0 receive = &CNetThread_ReceivePackets;
    Member1 badPacket = &CNetThread_ReportBadPacket;
    Member1 ping = &CNetThread_FillPingInfo;
};

template <typename Fn, typename Call>
void Pair(test::Context& ctx, const char* name, int cases, void (*setup)(test::Rng&, std::uint8_t*), Fn original,
          Fn ours, Call call, std::uint32_t mask, kit::Effect effect) {
    kit::Compare(
        ctx, name, cases, setup, [&](std::uintptr_t base, test::Rng& r) { return call(original, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, mask, effect);
}

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    const auto m0 = [](Member0 fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis, nullptr); };
    g_playerVtable[kSlotHasPackets] = Address(reinterpret_cast<const void*>(&HasPacketsStub));
    g_playerVtable[kSlotReceive] = Address(reinterpret_cast<const void*>(&ReceiveStub));
    {
        kit::Stubs stubs;
        stubs.This<kLocalPlayerHasMessages, 0>()
            .This<kWaitTime, 0>()
            .This<kBagWaitFor, 2>()
            .This<kReceivePackets, 0>()
            .This<kProcessLogicMessages, 0>()
            .This<kPlayEventsFromFile, 0>()
            .This<kNet46de70, 0>()
            .This<kNet46e290, 0>()
            .This<kTransfer, 0>()
            .Cdecl<kDebugLog, 2>();
        const std::uint32_t saved = g_importTimeGetTime.address();
        const auto fake = reinterpret_cast<std::uintptr_t>(&FakeTimeGetTime);
        test::PatchBytes(g_importTimeGetTime.address(), &fake, 4);
        Pair(ctx, "CNetThread::Step", cases * 4, StepSetup, Original_CNetThread_Step, f.step, m0, 0, Effects);
        test::UnpatchBytes(saved);
    }
    {
        kit::Stubs stubs;
        stubs.This<kQueuePop, 0>().Fast<kThrowAssertmentFailed, 1>();
        CustomStubs messages;
        messages.Patch(kMarkPlayerAndUpdate, reinterpret_cast<const void*>(&MessageStub<kMarkPlayerAndUpdate>))
            .Patch(kNet46c6e0, reinterpret_cast<const void*>(&MessageStub<kNet46c6e0>))
            .Patch(kNet46c170, reinterpret_cast<const void*>(&MessageStub<kNet46c170>))
            .Patch(kNet46c3d0, reinterpret_cast<const void*>(&MessageStub<kNet46c3d0>));
        Pair(ctx, "ProcessLogicMessages", cases * 2, LogicSetup, Original_CNetThread_ProcessLogicMessages, f.logic,
             m0, 0, Effects);
    }
    for (const bool logging : {false, true}) {
        kit::Stubs stubs;
        stubs.This<kNet46e290, 0>()
            .This<kSettingsPlayerIndex, 1>()
            .This<kCrc32, 2>()
            .This<kReportBadPacket, 1>()
            .This<kPassToLogic, 2>()
            .This<kNet46d370, 1>()
            .This<kOnNetAnnounce, 1>()
            .This<kNet46d190, 2>()
            .This<kNet46d6a0, 2>()
            .This<kNet46d7c0, 2>()
            .This<kCorrectExecuteTo, 1>()
            .This<kOnNetCurrentStep, 2>()
            .This<kNet46c8d0, 2>()
            .This<kPostStatus, 1>();
        // DebugLog with 4 arguments when logging (the received packet), else
        // 2 (an invalid message): one stub scope per path.
        if (logging) {
            stubs.Cdecl<kDebugLog, 4>();
        } else {
            stubs.Cdecl<kDebugLog, 2>();
        }
        Pair(ctx, logging ? "ReceivePackets (logging)" : "ReceivePackets", cases * 2,
             logging ? +[](test::Rng& r, std::uint8_t* b) {
                 ReceiveSetup(r, b);
                 b[kThis + 0x88] = 1;  // raw-ok: test setup
                 kit::Put(b, kCaseFlags + 4, r.Below(2));
             }
                     : +[](test::Rng& r, std::uint8_t* b) {
                           ReceiveSetup(r, b);
                           b[kThis + 0x88] = 0;  // raw-ok: test setup
                       },
             Original_CNetThread_ReceivePackets, f.receive, m0, 0, Effects);
    }
    {
        CustomStubs stubs;
        stubs.Patch(kQueuePush, reinterpret_cast<const void*>(&PushStub));
        Pair(ctx, "ReportBadPacket", cases, BadPacketSetup, Original_CNetThread_ReportBadPacket, f.badPacket,
             [](Member1 fn, std::uintptr_t base, test::Rng& r) { return fn(base + kThis, nullptr, r.Below(20)); },
             0xffffffffu, Effects);
    }
    {
        kit::Stubs stubs;
        stubs.Cdecl<kDebugLog, 4>().Cdecl<msvc6::kOperatorNew, 1>().Cdecl<msvc6::kOperatorDelete, 1>();
        Pair(ctx, "FillPingInfo", cases, PingSetup, Original_CNetThread_FillPingInfo, f.ping,
             [](Member1 fn, std::uintptr_t base, test::Rng&) {
                 return fn(base + kThis, nullptr, static_cast<std::uint32_t>(base + kOther + 0x100));
             },
             0, PingEffect);
    }
}

// Wrong: no transfer when only +0xa0 is set.
std::uint32_t __fastcall WrongStep(std::uintptr_t self, void* edx) {
    const std::uint32_t saved = AsThread(self)->unk0a0;
    AsThread(self)->unk0a0 = 0;
    CNetThread_Step(self, edx);
    AsThread(self)->unk0a0 = saved;
    return 0;
}
// Wrong: the sender's index not checked against the marks.
std::uint32_t __fastcall WrongReceive(std::uintptr_t self, void* edx) {
    std::uint8_t marks[kNetPlayers];
    std::memcpy(marks, AsThread(self)->player_marks, sizeof(marks));
    std::memset(AsThread(self)->player_marks, 0, sizeof(marks));
    CNetThread_ReceivePackets(self, edx);
    std::memcpy(AsThread(self)->player_marks, marks, sizeof(marks));
    return 0;
}
// Wrong: the interval compared unsigned.
std::uint32_t __fastcall WrongBadPacket(std::uintptr_t self, void*, std::uint32_t index) {
    NetThread* const thread = AsThread(self);
    if (thread->now - thread->bad_packet_times[index] < static_cast<std::uint32_t>(kBadPacketIntervalMs)) {
        return index;
    }
    const std::uint32_t saved = thread->bad_packet_times[index];
    thread->bad_packet_times[index] = thread->now - kBadPacketIntervalMs;
    const std::uint32_t result = CNetThread_ReportBadPacket(self, nullptr, index);
    if (thread->bad_packet_times[index] != thread->now) {
        thread->bad_packet_times[index] = saved;
    }
    return result;
}
// Wrong: the local player's words not zeroed.
std::uint32_t __fastcall WrongPing(std::uintptr_t self, void* edx, std::uint32_t message) {
    const std::uint32_t local = AsThread(self)->local_index;
    AsThread(self)->local_index = 0xffffffffu;
    CNetThread_FillPingInfo(self, edx, message);
    AsThread(self)->local_index = local;
    return 0;
}

}  // namespace

S3RE_TEST(NetThreadStep_MatchOriginal) {
    CompareAll(ctx, Functions{}, 300);
}

S3RE_TEST(NetThreadStep_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 4; ++k) {
        Functions wrong;
        switch (k) {
        case 0: wrong.step = &WrongStep; break;
        case 1: wrong.receive = &WrongReceive; break;
        case 2: wrong.badPacket = &WrongBadPacket; break;
        default: wrong.ping = &WrongPing; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 200);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

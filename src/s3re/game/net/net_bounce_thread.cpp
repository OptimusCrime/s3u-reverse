// CNetBounceThread (Dirk\Net.cpp, wip/net-r16): the single-player network
// thread. It echoes the logic thread's commands back in order (the lockstep
// of a game without other players, re/commands_lockstep.md) and records them
// to / replays them from the event file of the -record / -play options
// (CEventFile, net_player_setup.cpp). thiscall; derives from CNetThreadBase
// (net_thread_base.cpp: +0x48 the logic -> net queue, +0x4c the net ->
// logic queue).
//
// CNetBounceThread::CNetBounceThread (0x0046f4e0): CNetThreadBase()
//   0x46a000; +0x54 = 0, +0x58 = g_optionNetMon, +0x59 / +0x5a = 0, +0x5c =
//   +0x60 = 0, the byte +0x64 = 0, +0x6c = +0x70 = 0; the two vtables; +0x59
//   = g_optionRecord, +0x5a = g_optionPlay. With either: +0x54 = new
//   CEventFile (operator new(0x80), CEventFile() 0x49da20; null when new
//   fails), Win32::ThrowOutOfMemory("lpEventFile", Net.cpp, 2047) when null.
//   Recording: Open(GameSettings::String18(), 1) 0x49db10 (write); else
//   playing: Open(String18(), 0) (read), +0x60 = the file's header value
//   (GetMemberDword70 0x49dec0: the last step), +0x5c = ReadEvent()
//   0x49de10 (the first event). EAX = this. An exception thrown by the
//   callees unwinds the original's base part (EH funcinfo); ours doesn't
//   (CEventFile::Open and ThrowOutOfMemory end the game then).
// CNetBounceThread::Step (0x0046f6f0, slot 9): the logic -> net queue's
//   slot 0 (App::WaitTime(1) 0x40d0e0, 0) waits for messages; then while
//   the queue has messages (+0x24): the next dword (MessageQueue::Pop
//   0x430980) goes to the message buffer +0x74 at +0x70 (+0x70 += 1); by
//   its type (byte 0):
//   - 0x21 (a command): the type becomes 1 (the command as the logic thread
//     executes it). Recording: +0x68 = +0x70, +0x5c = operator new(size +
//     8) (ThrowOutOfMemory("lpEvent", Net.cpp, 2179) on failure) with the
//     12-byte event header {0x12, byte 1, size + 8, byte 3, 0, the serial
//     +0x64, dword at 6 = +0x6c + 2} (bytes 10, 11 left as they are), the
//     log "NET: Event recorded at ExecuteStep: %u" (+0x6c + 2) with -netmon
//     (+0x58), +0x64 += 1. Then the rest of the command (size >> 2 - 1
//     dwords when (size & ~3) > 4) popped into the buffer; recording: the
//     size - 4 bytes from the buffer at +0x68 copied behind the header,
//     WriteEvent(event) 0x49ddf0, operator delete, +0x5c = 0.
//   - 0x20 (the logic thread's step): the next dword is the new execute
//     step (+0x6c); in place of the message the acknowledgement {2, 0, 8,
//     1} and the step + 5 go into the buffer, and the whole buffer
//     (+0x70 dwords) to the net -> logic queue (MessageQueue::Push 0x4309c0
//     with flag 1); +0x70 = 0. Playing: while there is an event (+0x5c)
//     whose step (dword at 6) is at most +0x6c + 2 (unsigned): the log "NET:
//     Event queued for ExecuteStep: %u" with -netmon, the event's type = 1,
//     its size byte -= 8, its first dword and its size - 4 bytes from offset
//     12 into the buffer (+0x70 += size >> 2), operator delete, +0x5c =
//     ReadEvent(). When the file's last step (+0x60) is +0x6c + 2, the
//     message {4, 0, 4, 1} (the end of the replay) follows.
//   - 6 and others: left in the buffer as they are.
//   EAX: left over; CGameThread::Main ignores it.

#include "game/net/event_file_layout.h"
#include "game/call.h"
#include "game/net/net_bounce_thread_layout.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/logic/message_queue.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
net::NetThreadBase* __fastcall CNetThreadBase_Construct(net::NetThreadBase* self,
                                                        void*);  // game/net/net_thread_base.cpp
}  // namespace s3re::game
namespace s3re::game {
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
std::uint32_t __fastcall App_WaitTime(std::uint32_t kind);     // game/framework/wait_times.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kEventFileConstruct = 0x0049da20;      // CEventFile::CEventFile (ours)
constexpr std::uintptr_t kEventFileOpen = 0x0049db10;           // CEventFile::Open(path, mode)
constexpr std::uintptr_t kEventFileHeaderValue = 0x0049dec0;    // GetMemberDword70 (the header's last step)
constexpr std::uintptr_t kEventFileReadEvent = 0x0049de10;      // CEventFile::ReadEvent (ours)
constexpr std::uintptr_t kEventFileWriteEvent = 0x0049ddf0;     // CEventFile::WriteEvent (ours)
constexpr std::uintptr_t kSettingsString18 = 0x00431880;        // GameSettings::String18 (the map path)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;        // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kWaitTime = 0x0040d0e0;                // App::WaitTime (ECX = the kind)
constexpr std::uintptr_t kQueuePop = 0x00430980;                // MessageQueue::Pop
constexpr std::uintptr_t kQueuePush = 0x004309c0;               // MessageQueue::Push

constexpr std::uint32_t kEventFileBytes = sizeof(net::CEventFile);  // 0x80
constexpr std::uint32_t kEventFileLine = 2047;  // Net.cpp
constexpr std::uint32_t kEventLine = 2179;      // Net.cpp
constexpr std::uint32_t kOpenRead = 0;
constexpr std::uint32_t kOpenWrite = 1;
constexpr std::uint32_t kWaitKindNet = 1;
constexpr std::uint32_t kPushFlag = 1;

// Message types (byte 0 of a message's first dword).
constexpr std::uint8_t kMessageExecuted = 1;   // a command as the logic thread executes it
constexpr std::uint8_t kMessageStep = 0x20;    // the logic thread's step; the next dword is the step
constexpr std::uint8_t kMessageCommand = 0x21;  // a command from the logic thread
constexpr std::uint8_t kEventType = 0x12;       // a recorded event in the file
constexpr std::uint32_t kEventHeaderBytes = 12;
constexpr std::uint32_t kEventSizeExtra = 8;    // the event header's bytes beyond the message's first dword
constexpr std::uint32_t kStepAhead = 2;         // commands execute two steps after they were given
constexpr std::uint32_t kAckStepAhead = 5;
constexpr std::uint32_t kAcknowledge = 0x01080002;  // {2, 0, 8, 1}: the step's acknowledgement (2 dwords)  // raw-ok: message id
constexpr std::uint32_t kReplayEnd = 0x01040004;    // {4, 0, 4, 1}: the replay has ended  // raw-ok: message id

using net::BounceThread;

// The next dword of the logic -> net queue (its address; the queue is
// re-read each time, as in the original).
std::uint32_t PopDword(const BounceThread* thread) {
    return *S3RE_CALL(kQueuePop, MessageQueue_Pop)(thread->to_net_queue, nullptr);
}
void Append(BounceThread* thread, std::uint32_t value) {
    thread->messages[thread->count] = value;
    thread->count += 1;
}
void CopyBytes(std::uint8_t* to, const std::uint8_t* from, std::uint32_t count) {
    for (std::uint32_t i = 0; i < count; ++i) {  // the original's forward rep movs
        to[i] = from[i];
    }
}
// The bytes of the message that starts at dword `at` of the buffer.
std::uint8_t* MessageBytes(BounceThread* thread, std::uint32_t at) {
    return &thread->messageBytes[at * 4];
}
std::uint32_t QueueCount(const BounceThread* thread) {
    return static_cast<std::uint32_t>(thread->to_net_queue->count);
}

// 0x46f771..0x46f892: a command from the logic thread, at `at` in the buffer.
void BounceCommand(BounceThread* thread, std::uint32_t at) {
    std::uint8_t* const message = MessageBytes(thread, at);
    message[0] = kMessageExecuted;
    if (thread->recording != 0) {
        thread->command_at = thread->count;
        thread->event = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(message[2] + kEventSizeExtra));
        if (thread->event == nullptr) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpEvent.c_str(),
                                                                 texts::kNetCppFile.c_str(), kEventLine);
        }
        std::uint8_t* const event = thread->event;
        event[0] = kEventType;
        event[1] = message[1];
        event[2] = static_cast<std::uint8_t>(message[2] + kEventSizeExtra);
        event[3] = message[3];
        event[4] = 0;
        event[5] = thread->event_serial;
        const std::uint32_t step = thread->execute_step + kStepAhead;
        std::memcpy(event + 6, &step, 4);
        if (thread->netmon != 0) {
            GameDebugLog(texts::kNetEventRecorded, thread->execute_step + kStepAhead);
        }
        thread->event_serial += 1;
    }
    // The rest of the command (its size byte is read again each time).
    if ((message[2] & ~3u) > 4) {
        for (std::uint32_t k = 1; k < static_cast<std::uint32_t>(message[2] >> 2); ++k) {
            Append(thread, PopDword(thread));
        }
    }
    if (thread->recording != 0) {
        CopyBytes(thread->event + kEventHeaderBytes,
                  MessageBytes(thread, thread->command_at),
                  static_cast<std::uint32_t>(message[2]) - 4);
        thread->event_file->WriteEvent(thread->event);
        msvc6::GameOperatorDelete(thread->event);
        thread->event = nullptr;
    }
}

// 0x46f8ee..0x46f9b1: the recorded events for the coming step go into the
// buffer, and the end of the replay after its last step.
void ReplayEvents(BounceThread* thread, std::uint32_t replayEnd) {
    while (thread->event != nullptr) {
        std::uint8_t* const event = thread->event;
        std::uint32_t step;
        std::memcpy(&step, event + 6, 4);
        if (step > thread->execute_step + kStepAhead) {
            break;
        }
        if (thread->netmon != 0) {
            GameDebugLog(texts::kNetEventQueued, step);
        }
        event[0] = kMessageExecuted;
        event[2] = static_cast<std::uint8_t>(event[2] - kEventSizeExtra);
        std::uint32_t first;
        std::memcpy(&first, event, 4);
        thread->messages[thread->count] = first;
        CopyBytes(MessageBytes(thread, thread->count + 1), event + kEventHeaderBytes,
                  static_cast<std::uint32_t>(event[2]) - 4);
        thread->count += static_cast<std::uint32_t>(event[2] >> 2);
        msvc6::GameOperatorDelete(event);
        thread->event = thread->event_file->ReadEvent();
    }
    if (thread->last_step == thread->execute_step + kStepAhead) {
        Append(thread, replayEnd);
    }
}

// 0x46f897..0x46f8e8: the logic thread's step: acknowledged, and the buffer
// sent back.
void BounceStep(BounceThread* thread, std::uint32_t acknowledge, std::uint32_t replayEnd) {
    thread->execute_step = PopDword(thread);
    thread->count -= 1;  // the step message itself is replaced
    Append(thread, acknowledge);
    Append(thread, thread->execute_step + kAckStepAhead);
    S3RE_CALL_TOOLED(0x004309c0, Hooked_MessageQueue_Push, decltype(&MessageQueue_Push))(
        thread->from_net_queue, nullptr,
        thread->messages, thread->count, kPushFlag);
    thread->count = 0;
    if (thread->playing != 0) {
        ReplayEvents(thread, replayEnd);
    }
}

}  // namespace

s3re::game::net::BounceThread* __fastcall CNetBounceThread_Construct(s3re::game::net::BounceThread* self, void* edx);
void __fastcall CNetBounceThread_Step(s3re::game::net::BounceThread* self, void* edx);

using ConstructFn = decltype(&CNetBounceThread_Construct);
S3RE_HOOK(0x0046f4e0, CNetBounceThread_Construct, ConstructFn, Original_CNetBounceThread_Construct,
          CNetBounceThread_Construct);
using StepFn = decltype(&CNetBounceThread_Step);
S3RE_HOOK(0x0046f6f0, CNetBounceThread_Step, StepFn, Original_CNetBounceThread_Step,
                     CNetBounceThread_Step);

// Purpose: Builds the single-player network thread and opens the event file
// of the -record / -play options.
s3re::game::net::BounceThread* __fastcall CNetBounceThread_Construct(BounceThread* thread, void*) {
    return ::new (thread) BounceThread;
}

net::BounceThread::BounceThread() {
    event_file = 0;
    netmon = g_optionNetMon.get();
    recording = 0;
    playing = 0;
    event = nullptr;
    last_step = 0;
    event_serial = 0;
    execute_step = 0;
    count = 0;
    framework::CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCNetBounceThread);
    S3RE_ORIGINAL_VTABLE(handlePart, kCNetBounceThread_sub4);
    recording = g_optionRecord.get();
    playing = g_optionPlay.get();
    if (recording != 0 || playing != 0) {
        net::CEventFile* const block = static_cast<net::CEventFile*>(msvc6::GameOperatorNew(kEventFileBytes));
        event_file = block != 0 ? block->Construct() : 0;
        if (event_file == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpEventFile.c_str(),
                                                                 texts::kNetCppFile.c_str(), kEventFileLine);
        }
    }
    if (recording != 0) {
        event_file
            ->Open(g_gameSettings->String18(), kOpenWrite);
    } else if (playing != 0) {
        event_file
            ->Open(g_gameSettings->String18(), kOpenRead);
        last_step = event_file->GetLastStep();
        event = event_file->ReadEvent();
    }
}

// Purpose: One step of the single-player network thread: echoes the logic
// thread's commands back with the acknowledgement of each step, recording
// them or adding the replayed ones for -record / -play.
void __fastcall CNetBounceThread_Step(BounceThread* thread, void*) {
    thread->BounceThread::Step();
}

void net::BounceThread::Step() {
    // The two messages are built in the original's frame first.
    const std::uint32_t acknowledge = kAcknowledge;
    const std::uint32_t replayEnd = kReplayEnd;
    to_net_queue->Wait(S3RE_CALL(kWaitTime, App_WaitTime)(kWaitKindNet), 0);
    while (QueueCount(this) != 0) {
        const std::uint32_t at = count;
        Append(this, PopDword(this));
        const std::uint8_t type = static_cast<std::uint8_t>(this->messages[at]);
        if (type == kMessageStep) {
            BounceStep(this, acknowledge, replayEnd);
        } else if (type == kMessageCommand) {
            BounceCommand(this, at);
        }
    }
}

}  // namespace s3re::game

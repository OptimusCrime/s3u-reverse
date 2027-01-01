// The single-player network thread (Dirk\Net.cpp): echoes the logic thread's commands back in order (the lockstep of a
// game without other players, re/commands_lockstep.md) and records them to or replays them from the event file of the
// -record / -play options.

#include "game/framework/wait_times.h"
#include "game/framework/win32_errors.h"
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
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uint32_t kEventLine = 2179;  // Net.cpp
constexpr std::uint32_t kOpenRead = 0;
constexpr std::uint32_t kOpenWrite = 1;
constexpr std::uint32_t kWaitKindNet = 1;
constexpr std::uint32_t kPushFlag = 1;

// Message types (byte 0 of a message's first dword).
constexpr std::uint8_t kMessageExecuted = 1;    // a command as the logic thread executes it
constexpr std::uint8_t kMessageStep = 0x20;     // the logic thread's step; the next dword is the step
constexpr std::uint8_t kMessageCommand = 0x21;  // a command from the logic thread
constexpr std::uint8_t kEventType = 0x12;       // a recorded event in the file
constexpr std::uint32_t kEventHeaderBytes = 12;
constexpr std::uint32_t kEventSizeExtra = 8;  // the event header's bytes beyond the message's first dword
constexpr std::uint32_t kStepAhead = 2;       // commands execute two steps after they were given
constexpr std::uint32_t kAckStepAhead = 5;
// {2, 0, 8, 1}: the step's acknowledgement (2 dwords)  // raw-ok: message id
constexpr std::uint32_t kAcknowledge = 0x01080002;
constexpr std::uint32_t kReplayEnd = 0x01040004;  // {4, 0, 4, 1}: the replay has ended  // raw-ok: message id

using net::BounceThread;

// The next dword of the logic -> net queue.
std::uint32_t PopDword(const BounceThread* thread) { return *MessageQueue_Pop(thread->to_net_queue); }
void Append(BounceThread* thread, std::uint32_t value) {
    thread->messages[thread->count] = value;
    thread->count += 1;
}
void CopyBytes(std::uint8_t* to, const std::uint8_t* from, std::uint32_t count) {
    for (std::uint32_t i = 0; i < count; ++i) {
        to[i] = from[i];
    }
}
// The bytes of the message that starts at dword `at` of the buffer.
std::uint8_t* MessageBytes(BounceThread* thread, std::uint32_t at) {
    return reinterpret_cast<std::uint8_t*>(&thread->messages[at]);
}
std::uint32_t QueueCount(const BounceThread* thread) { return static_cast<std::uint32_t>(thread->to_net_queue->count); }

// A command from the logic thread, at `at` in the buffer.
void BounceCommand(BounceThread* thread, std::uint32_t at) {
    std::uint8_t* const message = MessageBytes(thread, at);
    message[0] = kMessageExecuted;
    if (thread->recording != 0) {
        thread->command_at = thread->count;
        thread->event = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(message[2] + kEventSizeExtra));
        if (thread->event == nullptr) {
            Win32_ThrowOutOfMemory(texts::kLpEvent.c_str(), texts::kNetCppFile.c_str(), kEventLine);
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
            DebugLog(texts::kNetEventRecorded, thread->execute_step + kStepAhead);
        }
        thread->event_serial += 1;
    }
    // The rest of the command.
    if ((message[2] & ~3u) > 4) {
        for (std::uint32_t k = 1; k < static_cast<std::uint32_t>(message[2] >> 2); ++k) {
            Append(thread, PopDword(thread));
        }
    }
    if (thread->recording != 0) {
        CopyBytes(thread->event + kEventHeaderBytes, MessageBytes(thread, thread->command_at),
                  static_cast<std::uint32_t>(message[2]) - 4);
        thread->event_file->WriteEvent(thread->event);
        msvc6::GameOperatorDelete(thread->event);
        thread->event = nullptr;
    }
}

// The recorded events for the coming step go into the buffer, and the end of the replay after its last step.
void ReplayEvents(BounceThread* thread, std::uint32_t replayEnd) {
    while (thread->event != nullptr) {
        std::uint8_t* const event = thread->event;
        std::uint32_t step;
        std::memcpy(&step, event + 6, 4);
        if (step > thread->execute_step + kStepAhead) {
            break;
        }
        if (thread->netmon != 0) {
            DebugLog(texts::kNetEventQueued, step);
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

// The logic thread's step: acknowledged, and the buffer sent back.
void BounceStep(BounceThread* thread, std::uint32_t acknowledge, std::uint32_t replayEnd) {
    thread->execute_step = PopDword(thread);
    thread->count -= 1;  // the step message itself is replaced
    Append(thread, acknowledge);
    Append(thread, thread->execute_step + kAckStepAhead);
    replay::Hooked_MessageQueue_Push(thread->from_net_queue, thread->messages, thread->count, kPushFlag);
    thread->count = 0;
    if (thread->playing != 0) {
        ReplayEvents(thread, replayEnd);
    }
}

}  // namespace

S3RE_METHOD(0x0046f4e0, net::BounceThread::BounceThread);
S3RE_METHOD(0x0046f6f0, net::BounceThread::Step);

// Builds the single-player network thread and opens the event file of the -record / -play options.
net::BounceThread::BounceThread() {
    event_file = nullptr;
    netmon = g_optionNetMon.get();
    recording = 0;
    playing = 0;
    event = nullptr;
    last_step = 0;
    event_serial = 0;
    execute_step = 0;
    count = 0;
    recording = g_optionRecord.get();
    playing = g_optionPlay.get();
    if (recording != 0 || playing != 0) {
        event_file = new net::CEventFile();
    }
    if (recording != 0) {
        event_file->Open(g_gameSettings->String18(), kOpenWrite);
    } else if (playing != 0) {
        event_file->Open(g_gameSettings->String18(), kOpenRead);
        last_step = event_file->GetLastStep();
        event = event_file->ReadEvent();
    }
}

// One step of the single-player network thread: echoes the logic thread's commands back with the acknowledgement of
// each step, recording them or adding the replayed ones for -record / -play.
void net::BounceThread::Step() {
    const std::uint32_t acknowledge = kAcknowledge;
    const std::uint32_t replayEnd = kReplayEnd;
    to_net_queue->Wait(App_WaitTime(kWaitKindNet), false);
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

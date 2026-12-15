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

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/logic/message_queue.h"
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
namespace s3re::game {
net::NetThreadBase* __fastcall CNetThreadBase_Construct(net::NetThreadBase* self,
                                                        void*);  // game/net/net_thread_base.cpp
}  // namespace s3re::game
namespace s3re::game {
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
std::uint32_t __fastcall CEventFile_WriteEvent(std::uintptr_t self, void*,
                                               std::uint32_t packet);       // game/net/net_player_setup.cpp
std::uint32_t __fastcall CEventFile_ReadEvent(std::uintptr_t self, void*);  // game/net/net_player_setup.cpp
std::uint32_t __fastcall CEventFile_Construct(std::uintptr_t self, void*);  // game/net/net_help_types.cpp
std::uint32_t __fastcall CEventFile_Open(std::uintptr_t self, void*, const msvc6::String* path,
                                         std::uint32_t mode);  // game/net/event_file_open.cpp
msvc6::String* __fastcall GameSettings_String18(::s3re::game::GameSettings* self,
                                                void*);        // game/ui/game_settings_access.cpp
std::uint32_t __fastcall GetMemberDword70(void* self, void*);  // game/framework/folded_getters.cpp
std::uint32_t __fastcall App_WaitTime(std::uint32_t kind);     // game/framework/wait_times.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kNetThreadBaseConstruct = 0x0046a000;  // CNetThreadBase::CNetThreadBase (ours)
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

constexpr std::uint32_t kEventFileBytes = 0x80;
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

#pragma pack(push, 1)
struct BounceThread {
    std::uint32_t vtable;          // +0x00
    std::uint32_t handle_vtable;   // +0x04
    std::uint8_t unk08[0x48 - 0x08];
    std::uint32_t to_net_queue;    // +0x48 logic -> net messages
    std::uint32_t from_net_queue;  // +0x4c net -> logic messages
    std::uint32_t game_counter;    // +0x50
    std::uint32_t event_file;      // +0x54 the CEventFile of -record / -play (0: none)
    std::uint8_t netmon;           // +0x58 -netmon: log the events
    std::uint8_t recording;        // +0x59 -record
    std::uint8_t playing;          // +0x5a -play
    std::uint8_t unk05b;
    std::uint32_t event;           // +0x5c the event being written, or the next one to replay
    std::uint32_t last_step;       // +0x60 the replay file's last step (its header value)
    std::uint8_t event_serial;     // +0x64 the recorded events' running number
    std::uint8_t unk065[3];
    std::uint32_t command_at;      // +0x68 the recorded command's index in the buffer
    std::uint32_t execute_step;    // +0x6c the step the logic thread reported last
    std::uint32_t count;           // +0x70 dwords in the buffer
    std::uint32_t messages[1];     // +0x74 the message buffer (for the net -> logic queue)
};
#pragma pack(pop)
static_assert(offsetof(BounceThread, event_file) == 0x54);
static_assert(offsetof(BounceThread, event) == 0x5c);
static_assert(offsetof(BounceThread, event_serial) == 0x64);
static_assert(offsetof(BounceThread, execute_step) == 0x6c);
static_assert(offsetof(BounceThread, messages) == 0x74);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint8_t* Bytes(std::uint32_t address) {
    return reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(address));
}

// The next dword of the logic -> net queue (its address; the queue is
// re-read each time, as in the original).
std::uint32_t PopDword(const BounceThread* thread) {
    return *reinterpret_cast<const std::uint32_t*>(
        static_cast<std::uintptr_t>(Word(S3RE_CALL(kQueuePop, MessageQueue_Pop)(
            reinterpret_cast<MessageQueue*>(static_cast<std::uintptr_t>(thread->to_net_queue)), nullptr))));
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
std::uint32_t QueueCount(const BounceThread* thread) {
    return *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(thread->to_net_queue + 0x24));
}

// 0x46f771..0x46f892: a command from the logic thread, at `at` in the buffer.
void BounceCommand(BounceThread* thread, std::uint32_t at) {
    std::uint8_t* const message = reinterpret_cast<std::uint8_t*>(&thread->messages[at]);
    message[0] = kMessageExecuted;
    if (thread->recording != 0) {
        thread->command_at = thread->count;
        thread->event = Word(msvc6::GameOperatorNew(message[2] + kEventSizeExtra));
        if (thread->event == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpEvent.c_str(),
                                                                 texts::kNetCppFile.c_str(), kEventLine);
        }
        std::uint8_t* const event = Bytes(thread->event);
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
        CopyBytes(Bytes(thread->event + kEventHeaderBytes),
                  reinterpret_cast<const std::uint8_t*>(&thread->messages[thread->command_at]),
                  static_cast<std::uint32_t>(message[2]) - 4);
        S3RE_CALL(kEventFileWriteEvent, CEventFile_WriteEvent)(thread->event_file, nullptr, thread->event);
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(thread->event)));
        thread->event = 0;
    }
}

// 0x46f8ee..0x46f9b1: the recorded events for the coming step go into the
// buffer, and the end of the replay after its last step.
void ReplayEvents(BounceThread* thread, std::uint32_t replayEnd) {
    while (thread->event != 0) {
        std::uint8_t* const event = Bytes(thread->event);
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
        CopyBytes(reinterpret_cast<std::uint8_t*>(&thread->messages[thread->count + 1]), event + kEventHeaderBytes,
                  static_cast<std::uint32_t>(event[2]) - 4);
        thread->count += static_cast<std::uint32_t>(event[2] >> 2);
        msvc6::GameOperatorDelete(event);
        thread->event = S3RE_CALL(kEventFileReadEvent, CEventFile_ReadEvent)(thread->event_file, nullptr);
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
        reinterpret_cast<MessageQueue*>(static_cast<std::uintptr_t>(thread->from_net_queue)), nullptr,
        reinterpret_cast<const std::uint32_t*>(thread->messages), thread->count, kPushFlag);
    thread->count = 0;
    if (thread->playing != 0) {
        ReplayEvents(thread, replayEnd);
    }
}

}  // namespace

using ConstructFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using StepFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);

std::uint32_t __fastcall CNetBounceThread_Construct(std::uint32_t self, void* edx);
std::uint32_t __fastcall CNetBounceThread_Step(std::uint32_t self, void* edx);

S3RE_HOOK(0x0046f4e0, CNetBounceThread_Construct, ConstructFn, Original_CNetBounceThread_Construct,
          CNetBounceThread_Construct);
S3RE_HOOK(0x0046f6f0, CNetBounceThread_Step, StepFn, Original_CNetBounceThread_Step,
                     CNetBounceThread_Step);

// Purpose: Builds the single-player network thread and opens the event file
// of the -record / -play options.
std::uint32_t __fastcall CNetBounceThread_Construct(std::uint32_t self, void*) {
    S3RE_CALL_AS(kNetThreadBaseConstruct, CNetThreadBase_Construct, Member0)(self, nullptr);
    BounceThread* const thread = reinterpret_cast<BounceThread*>(static_cast<std::uintptr_t>(self));
    thread->event_file = 0;
    thread->netmon = g_optionNetMon.get();
    thread->recording = 0;
    thread->playing = 0;
    thread->event = 0;
    thread->last_step = 0;
    thread->event_serial = 0;
    thread->execute_step = 0;
    thread->count = 0;
    thread->vtable = vtables::kCNetBounceThread;
    thread->handle_vtable = vtables::kCNetBounceThread_sub4;
    thread->recording = g_optionRecord.get();
    thread->playing = g_optionPlay.get();
    if (thread->recording != 0 || thread->playing != 0) {
        const std::uint32_t block = Word(msvc6::GameOperatorNew(kEventFileBytes));
        thread->event_file = block != 0 ? S3RE_CALL(kEventFileConstruct, CEventFile_Construct)(block, nullptr) : 0;
        if (thread->event_file == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpEventFile.c_str(),
                                                                 texts::kNetCppFile.c_str(), kEventFileLine);
        }
    }
    const std::uint32_t settings = g_gameSettings.address();
    if (thread->recording != 0) {
        S3RE_CALL(kEventFileOpen, CEventFile_Open)(
            thread->event_file, nullptr,
            reinterpret_cast<const msvc6::String*>(
                static_cast<std::uintptr_t>(Word(S3RE_CALL(kSettingsString18, GameSettings_String18)(
                    reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(settings)), nullptr)))),
            kOpenWrite);
    } else if (thread->playing != 0) {
        S3RE_CALL(kEventFileOpen, CEventFile_Open)(
            thread->event_file, nullptr,
            reinterpret_cast<const msvc6::String*>(
                static_cast<std::uintptr_t>(Word(S3RE_CALL(kSettingsString18, GameSettings_String18)(
                    reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(settings)), nullptr)))),
            kOpenRead);
        thread->last_step = S3RE_CALL(kEventFileHeaderValue, GetMemberDword70)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(thread->event_file)), nullptr);
        thread->event = S3RE_CALL(kEventFileReadEvent, CEventFile_ReadEvent)(thread->event_file, nullptr);
    }
    return self;
}

// Purpose: One step of the single-player network thread: echoes the logic
// thread's commands back with the acknowledgement of each step, recording
// them or adding the replayed ones for -record / -play.
std::uint32_t __fastcall CNetBounceThread_Step(std::uint32_t self, void*) {
    BounceThread* const thread = reinterpret_cast<BounceThread*>(static_cast<std::uintptr_t>(self));
    // The two messages are built in the original's frame first.
    const std::uint32_t acknowledge = kAcknowledge;
    const std::uint32_t replayEnd = kReplayEnd;
    const std::uint32_t queue = thread->to_net_queue;
    const std::uint32_t wait = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(queue));
    const std::uint32_t timeout = S3RE_CALL_AS(kWaitTime, App_WaitTime, Member0)(kWaitKindNet, nullptr);
    reinterpret_cast<Member2>(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(wait)))(
        thread->to_net_queue, nullptr, timeout, 0);
    while (QueueCount(thread) != 0) {
        const std::uint32_t at = thread->count;
        Append(thread, PopDword(thread));
        const std::uint8_t type = static_cast<std::uint8_t>(thread->messages[at]);
        if (type == kMessageStep) {
            BounceStep(thread, acknowledge, replayEnd);
        } else if (type == kMessageCommand) {
            BounceCommand(thread, at);
        }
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

constexpr std::uintptr_t kDebugLog = 0x00428720;
constexpr std::size_t kQueueIn = 0x2000;    // the logic -> net queue (its vtable: g_queueVtable)
constexpr std::size_t kQueueOut = 0x2040;   // the net -> logic queue
constexpr std::size_t kStream = 0x2100;     // the dwords the queue hands out (0x200 bytes)
constexpr std::size_t kNewBlock = 0x2400;   // operator new's block (0x100 bytes)
constexpr std::size_t kEvents = 0x2600;     // replay events, 0x40 bytes each (12)
constexpr std::size_t kState = 0x2f00;      // the stubs' counters
constexpr std::size_t kEventFile = 0x3000;  // the event file object

std::uint8_t* Buffer() {
    return reinterpret_cast<std::uint8_t*>(kit::Current().base);
}
std::uint32_t& BufferDword(std::size_t offset) {
    return *reinterpret_cast<std::uint32_t*>(Buffer() + offset);
}

std::uint32_t g_queueVtable[1];
std::uint32_t __fastcall WaitStub(std::uint32_t self, void*, std::uint32_t timeout, std::uint32_t zero) {
    const std::uint32_t args[2] = {timeout, zero};
    return kit::Record(kit::kVirtualId, self, args, 2);
}

std::uint32_t Effects(const kit::Call& call, const std::uint32_t*) {
    switch (call.callee) {
    case kQueuePop: {
        std::uint32_t& count = BufferDword(kQueueIn + 0x24);
        std::uint32_t& cursor = BufferDword(kState);
        if (count != 0) {
            count -= 1;
        }
        const auto at = static_cast<std::uint32_t>(kit::Current().base + kStream + (cursor & 0x1fc));
        cursor += 4;
        return at;
    }
    case msvc6::kOperatorNew:
        return static_cast<std::uint32_t>(kit::Current().base + kNewBlock);
    case kEventFileReadEvent: {
        std::uint32_t& next = BufferDword(kState + 4);
        if (next >= 12 || (BufferDword(kState + 8) >> next) & 1) {
            return 0;
        }
        return static_cast<std::uint32_t>(kit::Current().base + kEvents + 0x40 * next++);
    }
    case kEventFileConstruct:
        return call.self >= 0xbe000000u ? static_cast<std::uint32_t>(kit::Current().base + (call.self - 0xbe000000u))
                                        : call.self;
    default: {
        std::uint32_t hash = 0x9e3779b9u ^ call.callee;
        for (std::uint32_t i = 0; i < call.count; ++i) {
            hash = hash * 31 + call.args[i];
        }
        return hash ^ (hash >> 15);
    }
    }
}

void StepSetup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kThis + 0x48, kQueueIn);
    kit::Link(b, kThis + 0x4c, kQueueOut);
    kit::Link(b, kThis + 0x54, kEventFile);
    kit::Put(b, kQueueIn, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_queueVtable)));
    b[kThis + 0x58] = r.Chance(1, 2) ? 0 : 1;
    b[kThis + 0x59] = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(1 + r.Below(255));
    b[kThis + 0x5a] = r.Chance(1, 2) ? 0 : 1;
    kit::Put(b, kThis + 0x70, r.Below(12));
    const std::uint32_t step = r.Chance(1, 8) ? r.Next32() : r.Below(1000);
    kit::Put(b, kThis + 0x6c, step);
    kit::Put(b, kThis + 0x60, r.Chance(1, 3) ? step + 2 + r.Below(4) : r.Next32());
    // The stream: messages of types 6, 0x20 (with the step), 0x21 (size 4..40),
    // others; the queue's count the number of dwords (sometimes fewer).
    std::uint32_t dwords = 0;
    std::uint32_t at = 0;
    const std::uint32_t messages = r.Below(10);
    for (std::uint32_t m = 0; m < messages && at < 0x60; ++m) {  // noqa-style: offsets
        std::uint8_t* const header = b + kStream + 4 * at;
        const std::uint32_t kind = r.Below(8);
        header[0] = kind < 3 ? kMessageCommand : (kind < 5 ? kMessageStep : (kind < 7 ? 6 : r.Below(256)));
        header[2] = header[0] == kMessageCommand ? static_cast<std::uint8_t>(4 + r.Below(37)) : 8;
        if (header[0] == kMessageStep) {
            kit::Put(b, kStream + 4 * (at + 1), r.Chance(1, 2) ? step + r.Below(3) : r.Next32() % 2000);
            at += 2;
        } else if (header[0] == kMessageCommand) {
            at += header[2] >> 2 > 1 ? header[2] >> 2 : 1;
        } else {
            at += 1;
        }
        dwords = at;
    }
    kit::Put(b, kQueueIn + 0x24, r.Chance(1, 6) ? r.Below(dwords + 1) : dwords);
    kit::Put(b, kState, 0);
    kit::Put(b, kState + 4, 0);
    kit::Put(b, kState + 8, r.Next32() & r.Next32());  // the events ReadEvent doesn't hand out
    // Replay events: sizes 12..56, steps near the current one.
    std::uint32_t eventStep = step - 2 + r.Below(3);
    for (std::uint32_t e = 0; e < 12; ++e) {
        std::uint8_t* const event = b + kEvents + 0x40 * e;
        event[2] = static_cast<std::uint8_t>(12 + r.Below(45));
        eventStep += r.Below(2);
        const std::uint32_t value = r.Chance(1, 10) ? r.Next32() : eventStep;
        std::memcpy(event + 6, &value, 4);
    }
    kit::Put(b, kThis + 0x5c, r.Chance(1, 4) ? 0 : static_cast<std::uint32_t>(
                                                       reinterpret_cast<std::uintptr_t>(b + kEvents + 0x3c0)));
    b[kEvents + 0x3c0 + 2] = static_cast<std::uint8_t>(12 + r.Below(45));
}

void ConstructSetup(test::Rng& r, std::uint8_t*) {
    g_optionNetMon.get() = static_cast<std::uint8_t>(r.Chance(1, 2) ? 0 : 1);
    g_optionRecord.get() = static_cast<std::uint8_t>(r.Chance(1, 2) ? 0 : 1);
    g_optionPlay.get() = static_cast<std::uint8_t>(r.Chance(1, 2) ? 0 : r.Next32());
}

std::uint32_t NewSometimesFails(const kit::Call& call, const std::uint32_t* raw) {
    if (call.callee == msvc6::kOperatorNew) {
        return Buffer()[kState + 12] < 40 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kEventFile);
    }
    return Effects(call, raw);
}

struct Functions {
    ConstructFn construct = &CNetBounceThread_Construct;
    StepFn step = &CNetBounceThread_Step;
};

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    g_queueVtable[0] = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&WaitStub));
    {
        kit::Stubs stubs;
        stubs.This<kWaitTime, 0>()
            .This<kQueuePop, 0>()
            .This<kQueuePush, 3>()
            .Cdecl<msvc6::kOperatorNew, 1>()
            .Cdecl<msvc6::kOperatorDelete, 1>()
            .Fast<kThrowOutOfMemory, 1>()
            .This<kEventFileWriteEvent, 1>()
            .This<kEventFileReadEvent, 0>()
            .Cdecl<kDebugLog, 2>();
        kit::Compare(
            ctx, "Step", cases, StepSetup,
            [](std::uintptr_t base, test::Rng&) { return Original_CNetBounceThread_Step(base + kThis, nullptr); },
            [&](std::uintptr_t base, test::Rng&) { return f.step(base + kThis, nullptr); }, 0, &Effects);
    }
    {
        const std::uint8_t savedNetMon = g_optionNetMon.get();
        const std::uint8_t savedRecord = g_optionRecord.get();
        const std::uint8_t savedPlay = g_optionPlay.get();
        kit::Stubs stubs;
        stubs.This<kNetThreadBaseConstruct, 0>()
            .Cdecl<msvc6::kOperatorNew, 1>()
            .This<kEventFileConstruct, 0>()
            .Fast<kThrowOutOfMemory, 1>()
            .This<kSettingsString18, 0>()
            .This<kEventFileOpen, 2>()
            .This<kEventFileHeaderValue, 0>()
            .This<kEventFileReadEvent, 0>();
        for (int i = 0; i < cases; ++i) {
            test::Rng globals(ctx.rng().Next64());
            ConstructSetup(globals, nullptr);
            // (one case each: the globals are set outside the kit's buffer)
            kit::Compare(
                ctx, "Construct", 1, [](test::Rng&, std::uint8_t*) {},
                [](std::uintptr_t base, test::Rng&) {
                    return Original_CNetBounceThread_Construct(base + kThis, nullptr);
                },
                [&](std::uintptr_t base, test::Rng&) { return f.construct(base + kThis, nullptr); }, 0xffffffffu,
                &NewSometimesFails);
        }
        g_optionNetMon.get() = savedNetMon;
        g_optionRecord.get() = savedRecord;
        g_optionPlay.get() = savedPlay;
    }
}

// Wrong: the acknowledgement's step is one step early.
std::uint32_t __fastcall WrongStep(std::uint32_t self, void* edx) {
    BounceThread* const thread = reinterpret_cast<BounceThread*>(static_cast<std::uintptr_t>(self));
    const std::uint32_t pushes = thread->count;
    CNetBounceThread_Step(self, edx);
    if (pushes == 0 && thread->count == 0) {
        thread->messages[1] -= 1;
    }
    return 0;
}
// Wrong: the replay flag isn't copied.
std::uint32_t __fastcall WrongConstruct(std::uint32_t self, void* edx) {
    CNetBounceThread_Construct(self, edx);
    reinterpret_cast<BounceThread*>(static_cast<std::uintptr_t>(self))->playing = 0;
    return self;
}

}  // namespace

S3RE_TEST(NetBounceThread_MatchOriginal) {
    CompareAll(ctx, Functions{}, 3000);
}

S3RE_TEST(NetBounceThread_ComparisonDetectsWrongImplementation) {
    Functions a;
    a.step = &WrongStep;
    Functions b;
    b.construct = &WrongConstruct;
    for (const Functions& wrong : {a, b}) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 3000);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

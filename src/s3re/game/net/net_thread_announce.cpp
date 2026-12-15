// CNetThread::OnNetAnnounce (0x0046cbd0, Dirk\Net.cpp; s5, a passthrough
// for --log-commands before). thiscall (packet) ret 4, EAX not read. Every
// announce packet (type 0x12: a player's or computer player's command for
// an ExecuteStep; layout in net_thread.cpp) passes through it: from the
// network, from our own sends and from -play (PlayEventsFromFile 0x46b080).
//
//   ttp_refused (+0x30c): with debug logging (+0x88) DebugLog "NET:
//     Announce due to TTP not accepted"; nothing else.
//   Otherwise, with debug logging DebugLog "NET: OnNetAnnounce %i %i %i %i"
//   (sender +4, sequence +5, ExecuteStep +6, command +1); announces (+0x6c)
//   + 1.
//   1. Our own packet (status_zero +0xa4 clear and the sender == the local
//      index +0x9c): a CRequestType(sender, sequence) (new 0x14, 0x49d7b0;
//      null: ThrowOutOfMemory("lpReq", Net.cpp, 1226)) is looked up in the
//      sent requests (+0x160, a pointer vector; its slot 3 find(&value, 1,
//      &index) on a non-empty one). Found: the entry removed (the later
//      pointers moved down, signed compare with length - 1; length and
//      filled - 1); a non-null entry: the ping
//      OnPingTimeReceived(status_player +0xa8, now +0x378 - its send time
//      +0x10 (0x49f4d0)) 0x46ec90 and the entry appended to the
//      acknowledged requests (+0x17c, PtrVector::insertAt(length, &entry)
//      0x428d10). Not found or a null entry: `missed` set and the misses
//      (+0x78) + 1. The CRequestType is deleted (its slot 0 with 1).
//   2. The command for the logic: a block of size - 6 bytes (size: the
//      packet's byte +2; null: ThrowOutOfMemory("exe", 1250)) with the
//      packet's first dword, then byte 0 = 1, byte 2 = size - 8 (a byte),
//      byte 3 = 0, and the payload (packet +12, byte 2 - 4 bytes) at +4; a
//      CStatusMessage(block, sender, sequence) (new 0xc, 0x5dc820; null:
//      ThrowOutOfMemory("temp1", 1261)).
//   3. The step's list: the skip list +0xc8 keyed by the ExecuteStep (the
//      key stored in +0x140; base_find 0x60bab0, else base_insert 0x60bbe0;
//      the entry is the node - 0x1c, a pointer vector). When it is not
//      empty and its slot 3 find(&message, 0, &index) finds the message (a
//      repeat): the message destroyed (0x49d980) and deleted; then for our
//      own packet DebugLog "NET: bMultiple == false" unless `missed`, for
//      others the misses + 1; done.
//   4. With recording (+0x89): DebugLog "NET: OnNetAnnounce: Event recorded
//      at ExecuteStep: %u" (with debug logging) and CEventFile::WriteEvent
//      (+0x94)(packet) 0x49ddf0.
//   5. The message inserted into the step's list (looked up again as in 3)
//      at the index its slot 3 find(&message, 3, &index) gives (0 for an
//      empty list), the inlined WCValOrderedVector insert of
//      net_thread_play_events.cpp (clamped to 0..length with the error hook
//      0x59f200; when full, grow 0 or a failing resize 0x429a00 inserts
//      nothing).
//   6. The acknowledge: a block of 8 bytes (null: ThrowOutOfMemory("ack",
//      1289)): byte 0 = 0x13, 2 = 8, 3 = 0, 4/5 the sender and sequence
//      (1, 6, 7 not written). With status_zero: OnNetAcknowledge(block,
//      local index) 0x46d190 and the block deleted. Otherwise a
//      NetSession pair (new 8, 0x5bd200(block, ExecuteStep); null:
//      ThrowOutOfMemory("temp2", 1304)) appended to the outgoing list
//      +0x1b4 (inlined insert at its length; a negative one: the error hook
//      and 0), and step_changed (+0x23c) = 1.
//   EH states: the new blocks of CRequestType / CStatusMessage / the pair
//   are deleted when their constructors throw (as ours).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kRequestTypeConstruct = S3RE_CODE(0x0049d7b0, CRequestType_ConstructKey);    // CRequestType::CRequestType(sender, sequence)
S3RE_CODE_CONSTANT std::uintptr_t kSendTime = S3RE_CODE(0x0049f4d0, GetMemberDword10);                // GetMemberDword10: the request's send time
S3RE_CODE_CONSTANT std::uintptr_t kPingReceived = S3RE_CODE(0x0046ec90, CNetThread_OnPingTimeReceived);            // CNetThread::OnPingTimeReceived(player, ms)
S3RE_CODE_CONSTANT std::uintptr_t kPtrVectorInsertAt = S3RE_CODE(0x00428d10, WordVectorInsertAt);       // watcom::PtrVector::insertAt(index, &value)
S3RE_CODE_CONSTANT std::uintptr_t kStatusMessageConstruct = S3RE_CODE(0x005dc820, LobbyClient_CStatusMessage_Construct);  // LobbyClient::CStatusMessage(block, sender, seq)
S3RE_CODE_CONSTANT std::uintptr_t kSkipFind = S3RE_CODE(0x0060bab0, WCSkipNonTempBase_BaseFind);                // WCSkipNonTempBase::base_find(&key)
S3RE_CODE_CONSTANT std::uintptr_t kSkipInsert = S3RE_CODE(0x0060bbe0, WCSkipNonTempBase_BaseInsert);              // WCSkipNonTempBase::base_insert(&key)
S3RE_CODE_CONSTANT std::uintptr_t kDeleteMessage = S3RE_CODE(0x0049d980, Net_DeletePointee_49d980);           // Net::DeletePointee_49d980
S3RE_CODE_CONSTANT std::uintptr_t kWriteEvent = S3RE_CODE(0x0049ddf0, CEventFile_WriteEvent);              // CEventFile::WriteEvent(packet)
S3RE_CODE_CONSTANT std::uintptr_t kPtrVectorResize = S3RE_CODE(0x00429a00, PtrVector_Resize);         // watcom::PtrVector::resize(capacity)
S3RE_CODE_CONSTANT std::uintptr_t kOnNetAcknowledge = S3RE_CODE(0x0046d190, CNetThread_OnNetAcknowledge);        // CNetThread::OnNetAcknowledge(message, player)
S3RE_CODE_CONSTANT std::uintptr_t kSetPair = S3RE_CODE(0x005bd200, NetSession_SetPair_5bd200);                 // NetSession::SetPair_5bd200(block, step)
S3RE_CODE_CONSTANT std::uintptr_t kErrorHook = S3RE_CODE(0x0059f200, NoOp);               // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;        // Win32::ThrowOutOfMemory (never returns)

constexpr std::uint32_t kRequestTypeBytes = 0x14;
constexpr std::uint32_t kStatusMessageBytes = 0xc;
constexpr std::uint32_t kAcknowledgeBytes = 8;
constexpr std::uint32_t kPairBytes = 8;
constexpr std::uint32_t kAnnounceHeader = 12;    // the packet's payload starts here
constexpr std::uint32_t kCommandHeader = 4;      // the logic's command block's payload starts here
constexpr std::uint8_t kCommandMessage = 1;      // the command block's type byte
constexpr std::uint8_t kAcknowledgeMessage = 0x13;
constexpr std::uint32_t kSkipNodeToEntry = 0x1c;  // the skip list node -> its value (the step's list)
constexpr std::uint32_t kFindSlot = 3;
constexpr std::uint32_t kFindExact = 1;          // the sent requests: find by value
constexpr std::uint32_t kFindRepeat = 0;         // the step's list: a repeat of the message
constexpr std::uint32_t kFindInsertPosition = 3;  // the step's list: where it goes
constexpr std::uint32_t kLineRequest = 1226;     // Dirk\Net.cpp
constexpr std::uint32_t kLineCommand = 1250;
constexpr std::uint32_t kLineMessage = 1261;
constexpr std::uint32_t kLineAcknowledge = 1289;
constexpr std::uint32_t kLinePair = 1304;

// The packet's fields (net_thread.cpp).
constexpr std::size_t kPacketCommand = 1;
constexpr std::size_t kPacketSize = 2;
constexpr std::size_t kPacketSender = 4;
constexpr std::size_t kPacketSequence = 5;
constexpr std::size_t kPacketStep = 6;  // unaligned dword

#pragma pack(push, 1)
// The members of CNetThread used here besides net_thread_layout.h's.
struct AnnounceView {
    std::uint8_t unk000[0x6c];
    std::uint32_t announces;      // +0x6c OnNetAnnounce calls (not refused)
    std::uint8_t unk070[0x78 - 0x70];
    std::uint32_t misses;         // +0x78 own announces without a sent request, repeats from others
    std::uint8_t unk07c[0xc8 - 0x7c];
    std::uint8_t steps[0x78];     // +0xc8 WCSkipNonTempBase: the commands per ExecuteStep
    std::uint32_t step_key;       // +0x140 the key the skip list is searched with
    std::uint8_t unk144[0x160 - 0x144];
    watcom::VectorBase sent;      // +0x160 our announces not seen back yet (CRequestType*)
    watcom::VectorBase answered;  // +0x17c our announces seen back (PtrVector)
    std::uint8_t unk198[0x1b4 - 0x198];
    watcom::VectorBase outgoing;  // +0x1b4 the acknowledges to send (NetSession pairs)
};
#pragma pack(pop)
static_assert(offsetof(AnnounceView, announces) == 0x6c);
static_assert(offsetof(AnnounceView, misses) == 0x78);
static_assert(offsetof(AnnounceView, steps) == 0xc8);
static_assert(offsetof(AnnounceView, step_key) == 0x140);
static_assert(offsetof(AnnounceView, sent) == 0x160);
static_assert(offsetof(AnnounceView, answered) == 0x17c);
static_assert(offsetof(AnnounceView, outgoing) == 0x1b4);

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

std::uint32_t* Words(std::uint32_t address) {
    return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(address));
}

template <class... Args>
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uint32_t, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(fn)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

[[noreturn]] void ThrowOutOfMemory(const GameText& what, std::uint32_t line) {
    using ThrowFn = void(__fastcall*)(const char* what, const char* file, std::uint32_t line);
    S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(what.c_str(), texts::kNetCppFile.c_str(), line);
    __assume(0);
}

// operator new(bytes) and a constructor on the block (thiscall, its
// arguments); the block is deleted when the constructor throws. Null when
// operator new fails.
template <class... Args>
std::uint32_t NewObject(std::uint32_t bytes, std::uintptr_t construct, Args... args) {
    void* const block = msvc6::GameOperatorNew(bytes);
    if (block == nullptr) {
        return 0;
    }
    std::uint32_t object = 0;
    __try {
        object = Call(construct, Address(block), args...);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(block);
        }
    }
    return object;
}

std::uint32_t VectorFind(watcom::VectorBase* v, std::uint32_t* value, std::uint32_t mode, std::int32_t* index) {
    const std::uint32_t find = Words(v->vtable)[kFindSlot];
    return Call(find, Address(v), Address(value), mode, Address(index));
}

std::uint32_t* Data(const watcom::VectorBase* v) { return Words(v->data); }

// 0x46ccc9..0x46cd16: the entry at `index` taken out of the vector.
std::uint32_t RemoveAt(watcom::VectorBase* v, std::int32_t index) {
    const std::uint32_t entry = Data(v)[index];
    for (std::int32_t k = index; k < static_cast<std::int32_t>(v->length - 1); ++k) {
        Data(v)[k] = Data(v)[k + 1];
    }
    --v->length;
    --v->filled;
    return entry;
}

// The inlined WCValOrderedVector<T*>::insertAt after its index checks: when
// full, the error hook and a growth by `grow` (none: nothing inserted); the
// value stored at the end or the tail moved up one.
void InsertAt(watcom::VectorBase* v, std::int32_t index, std::uint32_t value) {
    if (v->length == v->capacity) {
        Call(kErrorHook, Address(v));
        if (v->grow == 0) {
            return;
        }
        const std::uint32_t size = v->capacity + v->grow;
        if (Call(kPtrVectorResize, Address(v), size) == 0) {
            return;
        }
        if (v->length > size) {
            v->length = size;
        }
    }
    const auto length = static_cast<std::int32_t>(v->length);
    if (index == length) {
        std::uint32_t* const slot = Data(v) + index;
        if (slot != nullptr) {
            *slot = value;
        }
    } else {
        std::uint32_t* const end = Data(v) + length;
        if (end != nullptr) {
            *end = end[-1];
        }
        for (std::int32_t k = length - 2; k >= index; --k) {
            Data(v)[k + 1] = Data(v)[k];
        }
        Data(v)[index] = value;
    }
    ++v->length;
    ++v->filled;
}

// The list of the commands for `step` (the skip list's entry; found or
// inserted).
watcom::VectorBase* StepList(AnnounceView* view, std::uint32_t step) {
    view->step_key = step;
    std::uint32_t node = Call(kSkipFind, Address(view->steps), Address(&view->step_key));
    if (node == 0) {
        node = Call(kSkipInsert, Address(view->steps), Address(&view->step_key));
    }
    return node != 0 ? reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(node - kSkipNodeToEntry))
                     : nullptr;
}

std::uint32_t ExecuteStepOf(const std::uint8_t* packet) {
    std::uint32_t step;
    std::memcpy(&step, packet + kPacketStep, 4);
    return step;
}

// 1. Our own announce came back: its sent request is answered. Returns
// whether none was found (`missed`).
bool MatchSentRequest(net::NetThread* self, AnnounceView* view, const std::uint8_t* packet) {
    const std::uint32_t request =
        NewObject(kRequestTypeBytes, kRequestTypeConstruct, packet[kPacketSender], packet[kPacketSequence]);
    if (request == 0) {
        ThrowOutOfMemory(texts::kNetLpReq, kLineRequest);
    }
    std::uint32_t entry = 0;
    std::int32_t index = 0;
    if (view->sent.length > 0) {
        std::uint32_t value = request;
        if (VectorFind(&view->sent, &value, kFindExact, &index) != 0) {
            entry = RemoveAt(&view->sent, index);
        }
    }
    bool missed = false;
    if (entry != 0) {
        const std::uint32_t sent = Call(kSendTime, entry);
        Call(kPingReceived, Address(self), self->status_player, self->now - sent);
        std::uint32_t value = entry;
        Call(kPtrVectorInsertAt, Address(&view->answered), view->answered.length, Address(&value));
    } else {
        missed = true;
        ++view->misses;
    }
    const std::uint32_t destroy = Words(Words(request)[0])[0];  // its scalar deleting destructor
    Call(destroy, request, 1);
    return missed;
}

// 2. The block the logic executes: the packet without its network header.
std::uint32_t NewCommandBlock(const std::uint8_t* packet) {
    auto* const block = static_cast<std::uint8_t*>(
        msvc6::GameOperatorNew(static_cast<std::uint32_t>(packet[kPacketSize]) - 6));
    if (block == nullptr) {
        ThrowOutOfMemory(texts::kNetExe, kLineCommand);
    }
    std::memcpy(block, packet, 4);
    block[0] = kCommandMessage;
    block[2] = static_cast<std::uint8_t>(block[2] - 8);
    block[3] = 0;
    std::memcpy(block + kCommandHeader, packet + kAnnounceHeader, static_cast<std::uint32_t>(block[2]) - 4);
    return Address(block);
}

}  // namespace

// Purpose: Takes an announced command (a player's, or a computer player's)
// into the queue of its ExecuteStep, records it with -record, matches our
// own announces with their sent requests and acknowledges the packet.
std::uint32_t __fastcall CNetThread_OnNetAnnounce(net::NetThread* self, void*, const std::uint8_t* packet) {
    auto* const view = reinterpret_cast<AnnounceView*>(self);
    if (self->ttp_refused != 0) {
        if (self->debug_log != 0) {
            GameDebugLog(texts::kNetAnnounceRefused);
        }
        return 0;
    }
    if (self->debug_log != 0) {
        GameDebugLog(texts::kNetOnNetAnnounce, static_cast<std::uint32_t>(packet[kPacketSender]),
                     static_cast<std::uint32_t>(packet[kPacketSequence]), ExecuteStepOf(packet),
                     static_cast<std::uint32_t>(packet[kPacketCommand]));
    }
    ++view->announces;
    bool missed = false;
    if (self->status_zero == 0 && packet[kPacketSender] == self->local_index) {
        missed = MatchSentRequest(self, view, packet);
    }

    const std::uint32_t command = NewCommandBlock(packet);
    std::uint32_t message =
        NewObject(kStatusMessageBytes, kStatusMessageConstruct, command, packet[kPacketSender], packet[kPacketSequence]);
    if (message == 0) {
        ThrowOutOfMemory(texts::kNetTemp1, kLineMessage);
    }

    watcom::VectorBase* list = StepList(view, ExecuteStepOf(packet));
    std::int32_t index = 0;
    if (list->length != 0 && VectorFind(list, &message, kFindRepeat, &index) != 0) {
        if (message != 0) {
            Call(kDeleteMessage, message);
            msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(message)));
        }
        if (packet[kPacketSender] == self->local_index) {
            if (!missed) {
                GameDebugLog(texts::kNetMultipleFalse);
            }
        } else {
            ++view->misses;
        }
        return 0;
    }

    if (self->recording != 0) {
        if (self->debug_log != 0) {
            GameDebugLog(texts::kNetAnnounceRecorded, ExecuteStepOf(packet));
        }
        Call(kWriteEvent, self->event_file, Address(packet));
    }

    list = StepList(view, ExecuteStepOf(packet));
    std::uint32_t value = message;
    index = 0;
    if (list->length > 0) {
        VectorFind(list, &value, kFindInsertPosition, &index);
    }
    if (index > static_cast<std::int32_t>(list->length)) {
        Call(kErrorHook, Address(list));
        index = static_cast<std::int32_t>(list->length);
    } else if (index < 0) {
        Call(kErrorHook, Address(list));
        index = 0;
    }
    InsertAt(list, index, value);

    auto* const acknowledge = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(kAcknowledgeBytes));
    if (acknowledge == nullptr) {
        ThrowOutOfMemory(texts::kNetAck, kLineAcknowledge);
    }
    acknowledge[0] = kAcknowledgeMessage;
    acknowledge[2] = static_cast<std::uint8_t>(kAcknowledgeBytes);
    acknowledge[3] = 0;
    acknowledge[4] = packet[kPacketSender];
    acknowledge[5] = packet[kPacketSequence];
    if (self->status_zero != 0) {
        Call(kOnNetAcknowledge, Address(self), Address(acknowledge), self->local_index);
        return msvc6::GameOperatorDelete(acknowledge);
    }
    const std::uint32_t pair = NewObject(kPairBytes, kSetPair, Address(acknowledge), ExecuteStepOf(packet));
    if (pair == 0) {
        ThrowOutOfMemory(texts::kNetTemp2, kLinePair);
    }
    auto at = static_cast<std::int32_t>(view->outgoing.length);
    if (at < 0) {
        Call(kErrorHook, Address(&view->outgoing));
        at = 0;
    }
    InsertAt(&view->outgoing, at, pair);
    self->step_changed = 1;
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h)
//
// The thread at the scene's start, the packet at kPacketAt (size 12..40,
// sender the local index now and then); the three vectors' blocks in the
// scene (capacity 2..8 with room for 16, grow 0 or not), their vtables
// tables of our own whose slot 3 answers from the case's Rng (found or not,
// an index -1..length+1; the sent requests' find a slot whose entry may be
// null); the skip list's find / insert return a node (an entry in the
// scene) or null (find; insert never: both would crash). Every callee is a
// recording stub; operator new comes from the scene (fails for one of the
// sizes now and then: ThrowOutOfMemory is a stub that throws). Compared
// (scene::Same): the exception, the stub calls, the heap log, the DebugLog
// calls, the scene.

namespace {

constexpr std::size_t kPacketAt = 0x1000;
constexpr std::size_t kSentBlock = 0x1100;
constexpr std::size_t kAnsweredBlock = 0x1180;
constexpr std::size_t kOutgoingBlock = 0x1200;
constexpr std::size_t kStepEntry = 0x1300;  // the step's list (a VectorBase), its node at + 0x1c
constexpr std::size_t kStepBlock = 0x1340;
constexpr std::size_t kVtableAt = 0x1400;   // 8 slots
constexpr std::size_t kRequestVtableAt = 0x1440;
constexpr std::size_t kRequestsAt = 0x1480;  // entries of the sent requests (0x20 each)

struct AnnounceTest {
    std::uint32_t calls = 0;
    std::uint32_t throwAt = 0;
};
AnnounceTest g_announce;

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

void ThrowNow() {
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(&thrown,
        reinterpret_cast<const void*>(throw_info::kCHResultPointer));
}

void MaybeThrow() {
    if (++g_announce.calls == g_announce.throwAt) {
        ThrowNow();
    }
}

std::uint32_t __fastcall FakeFind(std::uint32_t self, void*, std::uint32_t element, std::uint32_t mode,
                                  std::uint32_t out) {
    test::scene::Log({0xf14d0000u, test::scene::Norm(self),
                      test::scene::Norm(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(element))),
                      mode});
    MaybeThrow();
    test::Rng& rng = test::scene::Current().rng;
    const auto* const v = reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(self));
    const std::int32_t index = mode == kFindExact ? static_cast<std::int32_t>(rng.Below(v->length))
                                                  : static_cast<std::int32_t>(rng.Below(v->length + 3)) - 1;
    std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(out)), &index, 4);
    return rng.Chance(1, 2) ? 0 : rng.Next32() | 1;
}

std::uint32_t __fastcall FakeRequestDelete(std::uint32_t self, void*, std::uint32_t flags) {
    test::scene::Log({0xde1e0000u, test::scene::Norm(self), flags});
    MaybeThrow();
    return self;
}

void InstallAnnounceStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    auto constructed = [](CGameData*, std::uint32_t self, A) {
        MaybeThrow();
        return self + test::scene::SceneAt(0);  // the block (ECX is recorded relative to the scene)
    };
    stubs.Install<2, kRequestTypeConstruct>([](CGameData*, std::uint32_t self, A) {
        MaybeThrow();
        const std::uint32_t object = self + test::scene::SceneAt(0);
        Words(object)[0] = test::scene::SceneAt(kRequestVtableAt);
        return object;
    });
    stubs.Install<0, kSendTime>(plain);
    stubs.Install<2, kPingReceived>(plain);
    stubs.Install<2, kPtrVectorInsertAt>(plain);
    stubs.Install<3, kStatusMessageConstruct>(constructed);
    stubs.Install<1, kSkipFind>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Chance(1, 3) ? 0u
                                                      : test::scene::SceneAt(kStepEntry) + kSkipNodeToEntry;
    });
    stubs.Install<1, kSkipInsert>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::SceneAt(kStepEntry) + kSkipNodeToEntry;
    });
    stubs.Install<0, kDeleteMessage>(plain);
    stubs.Install<1, kWriteEvent>(plain);
    stubs.Install<2, kOnNetAcknowledge>(plain);
    stubs.Install<2, kSetPair>(constructed);
    stubs.Install<0, kErrorHook>(plain);
    stubs.Install<1, kPtrVectorResize>([](CGameData*, std::uint32_t self, A a) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        if (rng.Chance(1, 4) || a[0] > 16) {
            return 0u;
        }
        reinterpret_cast<watcom::VectorBase*>(test::scene::ScenePtr(0) + self)->capacity = a[0];
        return 1u;
    });
    stubs.Install<1, kThrowOutOfMemory>([](CGameData*, std::uint32_t, A) {
        ThrowNow();
        return 0u;
    });
}

void PutVector(test::Rng& rng, watcom::VectorBase* v, std::size_t block) {
    v->capacity = 2 + rng.Below(7);
    v->length = rng.Below(v->capacity + 1);
    v->filled = static_cast<std::int32_t>(v->length + rng.Below(2));
    v->grow = rng.Chance(1, 4) ? 0 : 1 + rng.Below(4);
    v->data = test::scene::SceneAt(block);
}

using OnNetAnnounceFn = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx, const std::uint8_t* packet);

OnNetAnnounceFn OriginalOnNetAnnounce() {
    std::uintptr_t address = 0;
    const void* original = nullptr;
    hooks::FindHook("CNetThread_OnNetAnnounce", &address, &original);
    return reinterpret_cast<OnNetAnnounceFn>(const_cast<void*>(original));
}

void CompareAnnounce(test::Context& ctx, OnNetAnnounceFn ours, int cases) {
    const OnNetAnnounceFn original = OriginalOnNetAnnounce();
    if (!S3RE_EXPECT(original != nullptr)) {
        return;
    }
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const thread = reinterpret_cast<net::NetThread*>(initial.data());
        thread->ttp_refused = static_cast<std::uint8_t>(rng.Chance(1, 8) ? 1 + rng.Below(255) : 0);
        thread->debug_log = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1 + rng.Below(255));
        thread->recording = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1);
        thread->status_zero = static_cast<std::uint8_t>(rng.Chance(2, 3) ? 0 : 1);
        thread->local_index = rng.Chance(1, 8) ? rng.Next32() : rng.Below(4);
        std::uint8_t* const packet = initial.data() + kPacketAt;
        packet[kPacketSize] = static_cast<std::uint8_t>(12 + rng.Below(29));
        packet[kPacketSender] = static_cast<std::uint8_t>(rng.Below(4));
        auto* const view = reinterpret_cast<AnnounceView*>(initial.data());
        PutVector(rng, &view->sent, kSentBlock);
        PutVector(rng, &view->answered, kAnsweredBlock);
        PutVector(rng, &view->outgoing, kOutgoingBlock);
        auto* const step = reinterpret_cast<watcom::VectorBase*>(initial.data() + kStepEntry);
        PutVector(rng, step, kStepBlock);
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        static constexpr std::uint32_t kSizes[] = {kRequestTypeBytes, kStatusMessageBytes, kAcknowledgeBytes, 0};
        options.failSize = rng.Chance(1, 8) ? kSizes[rng.Below(4)] : 0;
        if (rng.Chance(1, 16)) {
            options.failSize = static_cast<std::uint32_t>(packet[kPacketSize]) - 6;
        }
        const std::uint32_t throwAt = rng.Chance(1, 4) ? 1 + rng.Below(30) : 0;
        const std::uint32_t nullEntries = rng.Next32();
        auto run = [&](OnNetAnnounceFn fn) {
            g_announce = AnnounceTest{0, throwAt};
            test::CalleeStubs stubs;
            InstallAnnounceStubs(stubs);
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    std::uint8_t* const scene = test::scene::ScenePtr(0);
                    auto* const table = reinterpret_cast<std::uint32_t*>(scene + kVtableAt);
                    for (std::uint32_t s = 0; s < 8; ++s) {
                        table[s] = 0;
                    }
                    table[kFindSlot] = Address(reinterpret_cast<const void*>(&FakeFind));
                    auto* const requestTable = reinterpret_cast<std::uint32_t*>(scene + kRequestVtableAt);
                    requestTable[0] = Address(reinterpret_cast<const void*>(&FakeRequestDelete));
                    auto* const v = reinterpret_cast<AnnounceView*>(scene);
                    v->sent.vtable = Address(table);
                    v->answered.vtable = Address(table);
                    v->outgoing.vtable = Address(table);
                    reinterpret_cast<watcom::VectorBase*>(scene + kStepEntry)->vtable = Address(table);
                    for (std::uint32_t k = 0; k < 16; ++k) {
                        const bool null = ((nullEntries >> k) & 3) == 0;
                        test::scene::Put32(kSentBlock + 4 * k,
                                           null ? 0u : test::scene::SceneAt(kRequestsAt + 0x20 * (k % 8)));
                    }
                    return fn(reinterpret_cast<net::NetThread*>(scene), nullptr, scene + kPacketAt);
                },
                &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0, "OnNetAnnounce", i)) {
            return;
        }
    }
}

// Wrong: a repeat from another player is not counted as a miss.
std::uint32_t __fastcall WrongAnnounce(net::NetThread* self, void* edx, const std::uint8_t* packet) {
    auto* const view = reinterpret_cast<AnnounceView*>(self);
    const std::uint32_t misses = view->misses;
    const std::uint32_t result = CNetThread_OnNetAnnounce(self, edx, packet);
    if (view->misses == misses + 1 && packet[kPacketSender] != self->local_index) {
        view->misses = misses;
    }
    return result;
}

}  // namespace

S3RE_TEST(NetAnnounce_MatchOriginal) {
    CompareAnnounce(ctx, &CNetThread_OnNetAnnounce, 4000);
}

S3RE_TEST(NetAnnounce_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAnnounce(probe, &WrongAnnounce, 400);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

// CNetThread::PlayEventsFromFile (0x0046b080, Dirk\Net.cpp; b2-part2):
// thiscall, no arguments, EAX not read (CNetThread::Step). The game's -play
// option: feeds the packets of the event file (written by -record) to the
// network code as if they had arrived.
//
//   Only with the byte +0x8a (playing). While a packet was read before
//   (+0x90, its ExecuteStep, non-zero) and that step is at most 300 steps
//   past MinActivePlayerStep 0x46dc60 (unsigned difference, +0x90 read
//   again after the call), nothing happens. Otherwise, in a loop:
//   - a packet from the event file (+0x94, CEventFile::ReadEvent 0x49de10;
//     none: done); its ExecuteStep (the unaligned dword at +6) to +0x90;
//     with the byte +0x88 the DebugLog "NET: Event queued for ExecuteStep:
//     %u";
//   - a CAnnounceType (operator new(0x30); null: 0; else 0x49d820(packet,
//     now +0x378, &player_active +0x23d)), inserted into the sorted pointer
//     vector +0x198 at the index its slot 3 (find(&element, 3, &index))
//     gives (0 for an empty vector), inlined: an index past the length ->
//     the error hook 0x59f200 and the length, a negative one -> the hook
//     and 0; full (length == capacity): the hook, then no growth (grow 0)
//     or a failing resize 0x429a00 -> nothing inserted (the element leaks,
//     as in the original), else the length clamped to the new capacity;
//     the element stored at the end or the tail moved up one; length and
//     filled counted up;
//   - CNetThread::OnNetAnnounce 0x46cbd0(packet), the byte +0x23c = 1;
//   - the next packet only while this one's ExecuteStep is at most
//     MinActivePlayerStep + 300.
//   EH map 0x675e18: the new block deleted when the constructor throws.

#include "watcom/ptr_vector.h"
#include "game/net/event_file_layout.h"
#include "game/net/net_help_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/game_new.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/error_hook.h"
#include "watcom/vector_base.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacement called here (S3RE_CALL, game/call.h).
// The functions called here.
namespace s3re::game {
void __cdecl NoOp();  // 0x59f200
std::uint32_t __fastcall CNetThread_OnNetAnnounce(net::NetThread* self, void* edx,
                                                  const std::uint8_t* packet);  // game/net/net_thread_announce.cpp
}  // namespace s3re::game

namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kMinActivePlayerStep = S3RE_CODE(0x0046dc60, CNetThread_MinActivePlayerStep);  // CNetThread::MinActivePlayerStep
S3RE_CODE_CONSTANT std::uintptr_t kReadEvent = S3RE_CODE(0x0049de10, CEventFile_ReadEvent);            // CEventFile::ReadEvent -> packet or null
S3RE_CODE_CONSTANT std::uintptr_t kPendingPacket = S3RE_CODE(0x0049d820, CAnnounceType_Construct);        // CAnnounceType(packet, now, active flags)
S3RE_CODE_CONSTANT std::uintptr_t kOnNetAnnounce = S3RE_CODE(0x0046cbd0, Hooked_CNetThread_OnNetAnnounce);        // CNetThread::OnNetAnnounce(packet)
S3RE_CODE_CONSTANT std::uintptr_t kErrorHook = S3RE_CODE(0x0059f200, NoOp);            // the Watcom containers' (empty) error hook
S3RE_CODE_CONSTANT std::uintptr_t kPtrVectorResize = S3RE_CODE(0x00429a00, PtrVector_Resize);      // watcom::PtrVector::resize
constexpr std::uint32_t kPendingPacketBytes = sizeof(net::CAnnounceType);  // 0x30
constexpr std::uint32_t kLookAheadSteps = 300;
constexpr std::uint32_t kExecuteStepAt = 6;  // the packet's ExecuteStep (unaligned)
constexpr std::uint32_t kFindSlot = 3;
constexpr auto kFindMode = watcom::FindMode::AfterLast;

std::uint32_t ExecuteStepOf(const std::uint8_t* packet) {
    std::uint32_t step;
    std::memcpy(&step, packet + kExecuteStepAt, 4);
    return step;
}

using PendingVector = net::AnnounceVector;

// operator new + CAnnounceType(packet, now, flags); the block deleted
// when the constructor throws.
net::CAnnounceType* NewPendingPacket(net::NetThread* thread, std::uint8_t* packet) {
    net::CAnnounceType* const block = framework::AllocateObject<net::CAnnounceType>(kPendingPacketBytes);
    if (block == nullptr) {
        return nullptr;
    }
    net::CAnnounceType* element = nullptr;
    S3RE_TRY {
        element = block->Construct(packet, thread->now, thread->player_active);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::GameOperatorDelete(block);
        }
    } S3RE_END;
    return element;
}

// The inlined insert of the sorted pointer vector.
void InsertSorted(PendingVector& v, net::CAnnounceType* element) {
    std::int32_t index = 0;
    void* const value = element;
    if (v.length > 0) {
        v.Find(&value, kFindMode, &index);
    }
    if (index > static_cast<std::int32_t>(v.length)) {
        watcom::ErrorHook(&v);
        index = static_cast<std::int32_t>(v.length);
    } else if (index < 0) {
        watcom::ErrorHook(&v);
        index = 0;
    }
    if (v.length == v.capacity) {
        watcom::ErrorHook(&v);
        if (v.grow == 0) {
            return;
        }
        const std::uint32_t size = v.capacity + v.grow;
        if (v.Plain()->Resize(size) == 0) {
            return;
        }
        if (v.length > size) {
            v.length = size;
        }
    }
    const auto length = static_cast<std::int32_t>(v.length);
    if (index == length) {
        void** const slot = v.Elements() + index;
        if (slot != nullptr) {
            *slot = element;
        }
    } else {
        void** const end = v.Elements() + length;
        if (end != nullptr) {
            *end = end[-1];
        }
        for (std::int32_t k = length - 2; k >= index; --k) {
            v[k + 1] = v[k];
        }
        v[index] = element;
    }
    ++v.length;
    ++v.filled;
}

}  // namespace

using PlayEventsFn = void(__fastcall*)(net::NetThread* self, void* edx);

void __fastcall CNetThread_PlayEventsFromFile(net::NetThread* self, void* edx);

S3RE_HOOK(0x0046b080, CNetThread_PlayEventsFromFile, decltype(&CNetThread_PlayEventsFromFile), Original_CNetThread_PlayEventsFromFile,
          CNetThread_PlayEventsFromFile);

// Purpose: The -play option: replays the packets recorded by -record, each
// handed to the network code as if it had just arrived, up to 300 steps
// ahead of the slowest player.
void __fastcall CNetThread_PlayEventsFromFile(net::NetThread* self, void*) {
    if (self->playing == 0) {
        return;
    }
    if (self->play_next_step != 0) {
        const std::uint32_t step = self->MinActivePlayerStep();
        if (self->play_next_step - step <= kLookAheadSteps) {
            return;
        }
    }
    for (;;) {
        std::uint8_t* const packet = self->event_file->ReadEvent();
        if (packet == nullptr) {
            return;
        }
        self->play_next_step = ExecuteStepOf(packet);
        if (self->debug_log != 0) {
            GameDebugLog(texts::kNetEventQueued, ExecuteStepOf(packet));
        }
        InsertSorted(self->pending, NewPendingPacket(self, packet));
        S3RE_CALL_TOOLED(0x0046cbd0, Hooked_CNetThread_OnNetAnnounce, decltype(&CNetThread_OnNetAnnounce))(
            self, nullptr, packet);
        self->step_changed = 1;
        const std::uint32_t limit = self->MinActivePlayerStep() + kLookAheadSteps;
        if (ExecuteStepOf(packet) > limit) {
            return;
        }
    }
}

}  // namespace s3re::game

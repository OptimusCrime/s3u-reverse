// CNetThread::OnLogicRequest (0x0046c3d0, Dirk\Net.cpp; was
// Net_sub_46c3d0; r18-part3). thiscall (const message*) ret 4; message
// type 0x21 of CNetThread::Step (net_thread_step.cpp). Named from its DebugLog;
// probably a message of the local player on its way out.
//
//   With the byte +0x88 a DebugLog 0x428720 (0x69cbd4, byte 1, byte 2).
//   A copy 4 bytes longer (operator new(size + 4); null ->
//   Win32::ThrowOutOfMemory 0x610960 (0x69cbcc, 0x69c6c4; 0x40f)): the
//   first dword of the message, size byte + 4, byte 3 = 0, byte 4 = the
//   byte +0x9c, byte 5 = the counter byte +0x1d0 (counted up); bytes 6 and 7
//   stay as the heap left them; then the message from +4 (size - 4 bytes)
//   at +8. Then:
//   - without the byte +0xa4: a 0x14-byte packet (0x49d760(copy, +0x378);
//     null when new fails) appended to the pointer vector +0x160 (the
//     inlined insertAt(length)) and the byte +0x23c = 1;
//   - else with the byte +0x30c: DebugLog(0x69cba4), the same packet
//     appended to the vector +0x17c;
//   - else 0x46c8d0(copy, +0x9c) and the copy deleted.
//   The inlined insertAt: a negative index -> 0 (empty hook 0x59f200); full
//   (length == capacity): the hook, no growth (grow 0) or a failing resize
//   0x429a00 -> nothing inserted (the packet leaks, as in the original);
//   else length clamped to the new capacity; the element stored at the end
//   or the tail moved up one; length and filled counted up.
//   EAX: unused by the caller (not compared).

#include "game/net/net_help_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void NoOp();  // game/ai/ai_constant_slots.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game
namespace s3re::tooling {
std::uint32_t __fastcall OnNetRequestWithTooling(::s3re::game::net::NetThread* self, void* edx,
                                                 const std::uint8_t* message,
                                                 std::uint32_t player);  // tooling/net_schedule.cpp
}  // namespace s3re::tooling

namespace s3re::game {

namespace {

constexpr std::uintptr_t kDebugLog = 0x00428720;         // DebugLog (cdecl)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (fastcall text, file; line)
constexpr std::uintptr_t kPacketConstruct = 0x0049d760;   // the 0x14-byte packet (copy, value)
constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;   // watcom::PtrVector::resize
constexpr std::uintptr_t kSendDirect = 0x0046c8d0;        // CNetThread member (copy, slot)
const std::uintptr_t kLogOwnMessage = texts::kNetOnLogicRequest.address();
constexpr std::uint32_t kOutOfMemoryLine = 0x40f;
constexpr std::uint32_t kPacketBytes = sizeof(net::CRequestType);  // 0x14

using net::RequestVector;

// The inlined insertAt(length) of a pointer vector.
void Append(RequestVector& v, net::CRequestType* value) {
    std::int32_t index = static_cast<std::int32_t>(v.length);
    if (index < 0) {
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
            *slot = value;
        }
    } else {
        void** const end = v.Elements() + length;
        if (end != nullptr) {
            *end = end[-1];
        }
        for (std::int32_t k = length - 2; k >= index; --k) {
            v[k + 1] = v[k];
        }
        v[index] = value;
    }
    ++v.length;
    ++v.filled;
}

net::CRequestType* NewPacket(const net::NetThread* thread, std::uint8_t* copy) {
    void* const block = msvc6::GameOperatorNew(kPacketBytes);
    if (block == nullptr) {
        return nullptr;
    }
    return static_cast<net::CRequestType*>(block)->Construct(copy, thread->now);
}

}  // namespace

using OnLogicRequestFn = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx, const std::uint8_t* message);

std::uint32_t __fastcall CNetThread_OnLogicRequest(net::NetThread* self, void* edx, const std::uint8_t* message);

// The hook (S3RE_HOOK_ALWAYS, for --net-fixed-delay) is registered in
// tooling/net_schedule.cpp.
extern OnLogicRequestFn Original_CNetThread_OnLogicRequest;

// Purpose: Probably takes a message of the local player, stamps it with the
// player's slot and a sequence number and queues it for sending (or sends
// it at once).
std::uint32_t __fastcall CNetThread_OnLogicRequest(net::NetThread* self, void*, const std::uint8_t* message) {
    if (self->debug_log != 0) {
        S3RE_CALL(kDebugLog, Hooked_DebugLog)(texts::kNetOnLogicRequest.c_str(), static_cast<std::uint32_t>(message[1]),
                                              static_cast<std::uint32_t>(message[2]));
    }
    auto* const copy = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(message[2] + 4u));
    if (copy == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
            texts::kLpNew.c_str(), texts::kNetCppFile.c_str(), kOutOfMemoryLine);
    }
    std::memcpy(copy, message, 4);
    copy[2] = static_cast<std::uint8_t>(copy[2] + 4);
    copy[3] = 0;
    copy[4] = static_cast<std::uint8_t>(self->local_index);
    copy[5] = self->sequence;
    ++self->sequence;
    std::memcpy(copy + 8, message + 4, static_cast<std::uint32_t>(message[2]) - 4);
    if (self->is_host == 0) {
        Append(self->outgoing, NewPacket(self, copy));
        self->step_changed = 1;
        return 0;
    }
    if (self->ttp_refused != 0) {
        S3RE_CALL(kDebugLog, Hooked_DebugLog)(texts::kNetLogicRequestBuffered.c_str());
        Append(self->requests_sorted, NewPacket(self, copy));
        return 0;
    }
    S3RE_CALL(kSendDirect, tooling::OnNetRequestWithTooling)(
        self, nullptr,
        copy, self->local_index);
    return msvc6::GameOperatorDelete(copy);
}

}  // namespace s3re::game

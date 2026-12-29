// CNetThread::OnNetExecuteTo (0x0046d370; was Net_sub_46d370; Dirk\Net.cpp,
// wip/r18-part4). thiscall (message) ret 4: the handler of net message 0x11
// (CNetThread::Step 0x46b9b0 ignores EAX).
//
//   ttp_refused (+0x30c) set: with debug logging DebugLog "NET: ExecuteTo
//     due to TTP not accepted"; nothing else.
//   Otherwise: last_step (+0x224) = max(it, message +4) (unsigned); with
//     debug logging DebugLog "NET: ExecuteTo: %u" (message +4). Then the
//     acknowledge list (+0x1b4, CAcknowledgeType pointers {packet, step};
//     the length +0x1c8 re-read; inlined operator[]) is walked: an entry whose step is
//     above last_step is kept (next index); otherwise, when its data's
//     byte +4 is the local index (+0x9c), the matching request is dropped:
//     a CRequestType key (new 0x14, 0x49d7b0(data +4, data +5); none:
//     Win32::ThrowOutOfMemory("req", Net.cpp, 1420)) is looked up in the
//     request list (+0x17c; find, slot 3 with mode 1, on a non-empty list);
//     found: the request removed (the later pointers moved down, signed
//     compare with length - 1; length and filled - 1) and, if not null,
//     deleted (slot 0 with 1); not found or null: DebugLog "NET: req2 ==
//     NULL"; the key deleted (slot 0 with 1). Either way the entry is
//     removed (0x4730c0 at the index; nothing on an empty list) and, if
//     not null, its data freed (0x49d980) and the entry deleted (operator
//     delete); the index stays.
// Known difference (as elsewhere in net/): an exception from a callee is
// not unwound the same way (the key's constructor runs in an EH state that
// frees the block; ours leaks it). Out of memory only.

#include "game/net/net_help_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/virtuals.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/value_vectors.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
std::uint32_t __fastcall Net_PtrVectorRemoveAt(watcom::PtrVector* self, void*,
                                               std::int32_t index);    // game/net/net_small.cpp
std::uint32_t __fastcall CExecuteType_Destroy(net::OwnedBlock* self, void*);  // game/net/net_help_types.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using net::NetThread;
using watcom::VectorBase;

constexpr std::uintptr_t kRemoveAt = 0x004730c0;          // Net_PtrVectorRemoveAt(index)
constexpr std::uintptr_t kFreeEntry = 0x0049d980;         // ~CAcknowledgeType
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory(expression, file, line)
constexpr std::uint32_t kRequestBytes = sizeof(net::CRequestType);  // 0x14
constexpr std::uint32_t kLineRequest = 1420;
constexpr std::uint32_t kFindSlot = 3;
constexpr auto kFindExact = static_cast<watcom::FindMode>(1);

// 0x46d482..0x46d56c: the local player's request for this entry dropped.
void DropRequest(net::NetThread* view, const net::CAcknowledgeType* entry) {
    auto* const block = static_cast<net::CRequestType*>(msvc6::GameOperatorNew(kRequestBytes));
    net::CRequestType* const key = block == nullptr ? nullptr : block->ConstructKey(entry->block[4], entry->block[5]);
    if (key == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kReq.c_str(), texts::kNetCppFile.c_str(),
                                                             kLineRequest);
    }
    bool dropped = false;
    net::RequestVector& requests = view->requests_sorted;
    std::int32_t pos = 0;
    void* value = key;
    if (requests.length != 0 && requests.Find(&value, kFindExact, &pos) != 0) {
        net::CRequestType* const request = requests.At(pos);
        for (; pos < static_cast<std::int32_t>(requests.length - 1); ++pos) {
            requests[pos] = requests[pos + 1];
        }
        --requests.length;
        --requests.filled;
        if (request != nullptr) {
            delete request;  // slot 0, the deleting destructor, with flags 1
            dropped = true;
        }
    }
    if (!dropped) {
        GameDebugLog(texts::kNetReq2Null);
    }
    delete key;  // slot 0, the deleting destructor, with flags 1
}

}  // namespace

void __fastcall CNetThread_OnNetExecuteTo(NetThread* self, void* edx, const net::ExecuteToMessage* message);
using OnNetExecuteToFn = decltype(&CNetThread_OnNetExecuteTo);

S3RE_HOOK(0x0046d370, CNetThread_OnNetExecuteTo, decltype(&CNetThread_OnNetExecuteTo), Original_CNetThread_OnNetExecuteTo,
          CNetThread_OnNetExecuteTo);

// Purpose: Another player announced how far the game may execute: raises
// the step the simulation may run to and drops the queued execute entries
// (and the local player's matching requests) that step covers.
void __fastcall CNetThread_OnNetExecuteTo(NetThread* self, void*, const net::ExecuteToMessage* message) {
    net::NetThread* const view = self;
    if (self->ttp_refused != 0) {
        if (self->debug_log != 0) {
            GameDebugLog(texts::kNetExecuteToRefused);
        }
        return;
    }
    const std::uint32_t step = message->step;
    if (self->last_step <= step) {
        self->last_step = step;
    }
    if (self->debug_log != 0) {
        GameDebugLog(texts::kNetExecuteTo, message->step);
    }
    net::AcknowledgeVector* const executes = &view->acknowledge_vector;
    std::uint32_t i = 0;
    while (i < executes->length) {
        net::CAcknowledgeType* const entry = executes->At(i);
        if (entry->step > self->last_step) {
            ++i;
            continue;
        }
        if (entry->block[4] == self->local_index) {
            DropRequest(view, entry);
        }
        if (executes->length != 0) {
            S3RE_CALL(kRemoveAt, Net_PtrVectorRemoveAt)(executes->Plain(), nullptr, i);
        }
        if (entry != nullptr) {
            S3RE_CALL(kFreeEntry, CExecuteType_Destroy)(entry, nullptr);
            msvc6::GameOperatorDelete(entry);
        }
    }
}

}  // namespace s3re::game

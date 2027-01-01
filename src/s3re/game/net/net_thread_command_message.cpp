// The logic's message 0x21: a command of the local player on its way out (Dirk\Net.cpp).

#include "game/framework/win32_errors.h"
#include "game/net/net_thread_command_message.h"
#include "tooling/net_schedule.h"
#include "game/net/net_help_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {}     // namespace s3re::game
namespace s3re::tooling {}  // namespace s3re::tooling

namespace s3re::game {

namespace {

const std::uintptr_t kLogOwnMessage = texts::kNetOnLogicRequest.address();
constexpr std::uint32_t kOutOfMemoryLine = 0x40f;
constexpr std::uint32_t kPacketBytes = sizeof(net::CRequestType);  // 0x14

net::CRequestType* NewPacket(const net::NetThread* thread, std::uint8_t* copy) {
    void* const block = msvc6::GameOperatorNew(kPacketBytes);
    if (block == nullptr) {
        return nullptr;
    }
    return ::new (block) net::CRequestType(copy, thread->now);
}

}  // namespace

std::uint32_t CNetThread_OnLogicRequest(net::NetThread* self, const std::uint8_t* message);

// (With --net-fixed-delay the tooling goes around it: tooling/net_schedule.cpp.)

// Stamps the command with the player's slot and a sequence number and queues it for sending (or sends it at once).
std::uint32_t CNetThread_OnLogicRequest(net::NetThread* self, const std::uint8_t* message) {
    if (self->debug_log != 0) {
        DebugLog(texts::kNetOnLogicRequest.c_str(), static_cast<std::uint32_t>(message[1]),
                 static_cast<std::uint32_t>(message[2]));
    }
    auto* const copy = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(message[2] + 4u));
    if (copy == nullptr) {
        Win32_ThrowOutOfMemory(texts::kLpNew.c_str(), texts::kNetCppFile.c_str(), kOutOfMemoryLine);
    }
    std::memcpy(copy, message, 4);
    copy[2] = static_cast<std::uint8_t>(copy[2] + 4);
    copy[3] = 0;
    copy[4] = static_cast<std::uint8_t>(self->local_index);
    copy[5] = self->sequence;
    ++self->sequence;
    std::memcpy(copy + 8, message + 4, static_cast<std::uint32_t>(message[2]) - 4);
    if (self->is_host == 0) {
        self->outgoing.Append(NewPacket(self, copy));
        self->step_changed = 1;
        return 0;
    }
    if (self->ttp_refused != 0) {
        DebugLog(texts::kNetLogicRequestBuffered.c_str());
        self->requests_sorted.Append(NewPacket(self, copy));
        return 0;
    }
    tooling::OnNetRequestWithTooling(self, copy, self->local_index);
    return msvc6::GameOperatorDelete(copy);
}

}  // namespace s3re::game

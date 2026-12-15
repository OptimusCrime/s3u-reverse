// --net-fixed-delay D (S3RE_NET_FIXED_DELAY): a command schedule in network
// games that does not depend on timing, so that two runs (ours and the
// original) with commands give the same game (re/commands_lockstep.md,
// "Command steps in network games").
//
// Tooling, also in original mode. Without the option both hooks just run
// our function (or the original in original mode).
//
// How the game schedules a command: the issuing instance's net thread
// turns the logic's 0x21 message into a request (CNetThread::OnLogicRequest
// 0x46c3d0: a copy 4 bytes longer whose bytes 6 and 7 are left as the heap
// gave them) and sends it to the host, or, on the host, hands it to
// CNetThread::OnNetRequest 0x46c8d0 at once. The host stamps it with the
// execute step max(last_step + 1, MinActivePlayerStep() + ping_steps),
// where MinActivePlayerStep is the lowest step the host has heard of: that
// depends on how fast the instances and the messages are.
//
// With the option:
//   - OnLogicRequest: the request's bytes 6..7 get the issuing step, the
//     local player's net step (player_steps[local_index], set by the
//     logic's 0x20 messages, which come in queue order with the commands);
//     the request is found after the call as the last element of the
//     outgoing (+0x160) or queued (+0x17c) packet vector (a CRequestType,
//     the request at +4), or passed on directly on the host (below);
//   - OnNetRequest (host): target = issuing step + D; when it is above
//     MinActivePlayerStep() + ping_steps, ping_steps is raised for the call
//     so that the original's formula gives max(last_step + 1, target), and
//     put back afterwards. When it is not (the instances are more than D
//     steps apart), the original's step stands and a "net-schedule: missed"
//     line is logged: that run is not timing-independent.
// The issuing step is 16 bits on the wire; the host extends it with its
// last_step's high bits.

#include "game/call.h"
#include "game/net/net_thread_layout.h"
#include "hooks.h"
#include "log.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

namespace s3re::game {

std::uint32_t __fastcall CNetThread_OnNetRequest(net::NetThread* self, void* edx, const std::uint8_t* message,
                                                 std::uint32_t player);
std::uint32_t __fastcall CNetThread_OnLogicRequest(std::uint32_t self, void* edx, const std::uint8_t* message);
using OnNetRequestFn = decltype(&CNetThread_OnNetRequest);
using OnLogicRequestFn = decltype(&CNetThread_OnLogicRequest);
extern OnNetRequestFn Original_CNetThread_OnNetRequest;
extern OnLogicRequestFn Original_CNetThread_OnLogicRequest;

}  // namespace s3re::game

namespace s3re::tooling {

namespace {

using game::net::NetThread;

S3RE_CODE_CONSTANT std::uintptr_t kMinActivePlayerStep = S3RE_CODE(0x0046dc60, CNetThread_MinActivePlayerStep);  // CNetThread::MinActivePlayerStep() (ours or the original)
constexpr std::uint32_t kOutgoing = 0x160;                   // WCPtrVector<CRequestType>: requests to send
constexpr std::uint32_t kQueued = 0x17c;                     // the same while TTP is refused
constexpr std::uint32_t kRequestOfType = 4;                  // CRequestType +4: the request
constexpr std::uint32_t kIssueStepOffset = 6;                // the request's bytes 6..7 (unused by the game)
constexpr int kLoggedSchedules = 20;

int Delay() {
    static const int delay = [] {
        char text[16] = {};
        const DWORD n = GetEnvironmentVariableA("S3RE_NET_FIXED_DELAY", text, sizeof(text));
        return n > 0 && n < sizeof(text) ? std::atoi(text) : 0;
    }();
    return delay;
}

// Set while the host's own request goes from OnLogicRequest straight to
// OnNetRequest (both on the net thread).
bool g_localRequest = false;
std::uint32_t g_localIssueStep = 0;
int g_logged = 0;

std::uint32_t RunLogicRequest(std::uint32_t self, void* edx, const std::uint8_t* message) {
    return hooks::OriginalMode() ? game::Original_CNetThread_OnLogicRequest(self, edx, message)
                                 : game::CNetThread_OnLogicRequest(self, edx, message);
}

std::uint32_t RunNetRequest(NetThread* self, void* edx, const std::uint8_t* message, std::uint32_t player) {
    return hooks::OriginalMode() ? game::Original_CNetThread_OnNetRequest(self, edx, message, player)
                                 : game::CNetThread_OnNetRequest(self, edx, message, player);
}

const watcom::VectorBase* VectorAt(std::uint32_t thread, std::uint32_t offset) {
    return reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(thread + offset));
}

// The request of the vector's last CRequestType gets the issuing step.
void StampLast(const watcom::VectorBase* vector, std::uint32_t step) {
    const std::uint32_t type = reinterpret_cast<const std::uint32_t*>(
        static_cast<std::uintptr_t>(vector->data))[vector->length - 1];
    const std::uint32_t request = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(type + kRequestOfType));
    const auto stamp = static_cast<std::uint16_t>(step);
    std::memcpy(reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(request)) + kIssueStepOffset, &stamp, 2);
}

// The 16-bit step from the wire, extended around `reference`.
constexpr std::uint32_t kWireRange = 65536;      // 16 bits
constexpr std::uint32_t kWireHalf = kWireRange / 2;
constexpr std::uint32_t kHighBits = 0xffff0000u;  // mask

std::uint32_t Extend(std::uint16_t low, std::uint32_t reference) {
    std::uint32_t full = (reference & kHighBits) | low;
    if (full > reference + kWireHalf) {
        full -= kWireRange;
    } else if (full + kWireHalf < reference) {
        full += kWireRange;
    }
    return full;
}

}  // namespace

std::uint32_t __fastcall OnLogicRequestWithTooling(std::uint32_t self, void* edx, const std::uint8_t* message) {
    if (Delay() <= 0) {
        return RunLogicRequest(self, edx, message);
    }
    const auto* const thread = reinterpret_cast<const NetThread*>(static_cast<std::uintptr_t>(self));
    const std::uint32_t issue = thread->player_steps[thread->local_index];
    const watcom::VectorBase* const outgoing = VectorAt(self, kOutgoing);
    const watcom::VectorBase* const queued = VectorAt(self, kQueued);
    const std::uint32_t outgoingBefore = outgoing->length;
    const std::uint32_t queuedBefore = queued->length;
    g_localRequest = true;
    g_localIssueStep = issue;
    const std::uint32_t result = RunLogicRequest(self, edx, message);
    g_localRequest = false;
    if (outgoing->length > outgoingBefore) {
        StampLast(outgoing, issue);
    } else if (queued->length > queuedBefore) {
        StampLast(queued, issue);
    }
    return result;
}

std::uint32_t __fastcall OnNetRequestWithTooling(NetThread* self, void* edx, const std::uint8_t* message,
                                                 std::uint32_t player) {
    const int delay = Delay();
    if (delay <= 0 || self->ttp_refused != 0) {
        return RunNetRequest(self, edx, message, player);
    }
    std::uint16_t low = 0;
    std::memcpy(&low, message + kIssueStepOffset, 2);
    const std::uint32_t issue = g_localRequest ? g_localIssueStep : Extend(low, self->last_step);
    const std::int32_t target = static_cast<std::int32_t>(issue) + delay;
    using MinStepFn = std::int32_t(__fastcall*)(NetThread*, void*);
    const std::int32_t minStep = reinterpret_cast<MinStepFn>(kMinActivePlayerStep)(self, nullptr);
    const std::int32_t ping = self->ping_steps22c;
    if (minStep == -1 || target < minStep + ping) {
        S3RE_LOG("net-schedule: missed: player %u, issued at %u, target %d, min step %d + ping %d (last %u)", player,
                 issue, target, minStep, ping, self->last_step);
        return RunNetRequest(self, edx, message, player);
    }
    if (g_logged < kLoggedSchedules) {
        ++g_logged;
        S3RE_LOG("net-schedule: player %u, issued at %u -> step %d (min step %d + ping %d, last %u)", player, issue,
                 target, minStep, ping, self->last_step);
    }
    self->ping_steps22c = target - minStep;
    const std::uint32_t result = RunNetRequest(self, edx, message, player);
    self->ping_steps22c = ping;
    return result;
}

S3RE_TEST(NetSchedule_ExtendsTheWireStep) {
    S3RE_EXPECT_EQ(Extend(40, 17), 40u);
    S3RE_EXPECT_EQ(Extend(65535, 65540), 65535u);   // just below a wrap of the reference
    S3RE_EXPECT_EQ(Extend(3, 65534), 65539u);       // the issuing step wrapped, the reference not yet
    S3RE_EXPECT_EQ(Extend(65530, 131080), 131066u); // two wraps up
    S3RE_EXPECT_EQ(Extend(0, 0), 0u);
}

}  // namespace s3re::tooling

namespace s3re::game {
S3RE_HOOK_ALWAYS(0x0046c3d0, CNetThread_OnLogicRequest, OnLogicRequestFn, Original_CNetThread_OnLogicRequest,
                 ::s3re::tooling::OnLogicRequestWithTooling);
S3RE_HOOK_ALWAYS(0x0046c8d0, CNetThread_OnNetRequest, OnNetRequestFn, Original_CNetThread_OnNetRequest,
                 ::s3re::tooling::OnNetRequestWithTooling);
}  // namespace s3re::game

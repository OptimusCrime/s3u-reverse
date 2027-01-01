// The network thread's timing from the measured ping (Dirk\Net.cpp): floating point in exactly the original's order
// (docs/reimplementation_notes.md).

#include "game/net/net_thread_layout.h"
#include "registration.h"

#include <bit>
#include <cstdint>

namespace s3re::game {

namespace {

// The original's constants (`float`).
constexpr float kLongFactor = 2.5f;       // 0x657504
constexpr float kShortFactor = 2.4f;      // 0x657514
constexpr float kIntervalFactor = 0.7f;   // 0x65750c
constexpr float kStepsPerMs = 1.0f / 68;  // 0x6576b4
constexpr float kMinLead = 500;           // 0x6576bc
constexpr float kMaxLongLead = 7000;      // 0x6576b8
constexpr float kMaxShortLead = 6500;     // 0x6576b0
constexpr float kMinInterval = 150;       // 0x6576ac
constexpr float kMaxInterval = 1000;      // 0x6576a8
constexpr float kZero = 0;                // 0x657508 / 0x657518 / 0x657510
constexpr std::uint32_t kMaxTransferMin = 100;
static_assert(std::bit_cast<std::uint32_t>(kShortFactor) == 0x4019999a);
static_assert(std::bit_cast<std::uint32_t>(kIntervalFactor) == 0x3f333333);
static_assert(std::bit_cast<std::uint32_t>(kStepsPerMs) == 0x3c70f0f1);

double Clamp(double value, float low, float high) {
    if (value <= low) {
        return low;
    }
    if (value >= high) {
        return high;
    }
    return value;
}

// Truncation toward zero.
std::int32_t Truncate(double value) { return static_cast<std::int32_t>(value); }

}  // namespace

S3RE_METHOD(0x0046f100, net::NetThread::SetTimesFromPing);

// Derives the multiplayer lockstep's lead and transfer times from the measured ping (longer pings: commands planned
// further ahead, rarer transfers).
void net::NetThread::SetTimesFromPing() {
    const std::uint32_t ping = this->ping;
    const double p = static_cast<double>(ping);
    ping_steps22c = Truncate(Clamp(p * kLongFactor + kZero, kMinLead, kMaxLongLead) * kStepsPerMs);
    ping_steps228 = Truncate(Clamp(p * kShortFactor + kZero, kMinLead, kMaxShortLead) * kStepsPerMs);
    transfer_interval = Truncate(Clamp(p * kIntervalFactor + kZero, kMinInterval, kMaxInterval));
    transfer_min = static_cast<std::int32_t>(ping < kMaxTransferMin ? ping : kMaxTransferMin);
}

}  // namespace s3re::game

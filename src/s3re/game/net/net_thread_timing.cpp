// CNetThread's timing from the measured ping (Dirk\Net.cpp, wip/net-r16;
// fields in net/net_thread_layout.h). thiscall. x87 code, written with
// double in the original's order of operations (CLAUDE.md "Floating
// point"); the float constants are S3.EXE's (0x657504.. / 0x6576a8..).
//
// CNetThread::SetTimesFromPing (0x0046f100; was Net_sub_46f100; callers the
//   constructor 0x46a0d0 and the ping handler Net_sub_46ec90): p = the ping
//   +0x37c (unsigned, through a qword fild):
//   +0x22c = _ftol(clamp(p * 2.5 + 0, 500, 7000) * (1/68)),
//   +0x228 = _ftol(clamp(p * 2.4f + 0, 500, 6500) * (1/68)),
//   +0x230 (the transfer interval) = _ftol(clamp(p * 0.7f + 0, 150, 1000)),
//   +0x238 (the shortest time between transfers) = min(p, 100) (unsigned).
//   clamp(x, lo, hi): lo when x <= lo, else hi when x >= hi, else x (the
//   original compares with lo a second time after the hi test; dead). The
//   factors are floats (2.4f = 2.4000000953674316, 0.7f, 1/68 =
//   0.014705882407724857). EAX: left over (the constructor and the ping
//   handler don't read it).

#include "game/net/net_thread_layout.h"
#include "hooks.h"

#include <bit>
#include <cstdint>

namespace s3re::game {

namespace {

using net::NetThread;

// The float constants as stored in S3.EXE.
constexpr float kLongFactor = 2.5f;        // 0x657504
constexpr float kShortFactor = 2.4f;       // 0x657514
constexpr float kIntervalFactor = 0.7f;    // 0x65750c
constexpr float kStepsPerMs = 1.0f / 68;   // 0x6576b4
constexpr float kMinLead = 500;            // 0x6576bc
constexpr float kMaxLongLead = 7000;       // 0x6576b8
constexpr float kMaxShortLead = 6500;      // 0x6576b0
constexpr float kMinInterval = 150;        // 0x6576ac
constexpr float kMaxInterval = 1000;       // 0x6576a8
constexpr float kZero = 0;                 // 0x657508 / 0x657518 / 0x657510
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

// _ftol 0x61fe98: truncation toward zero.
std::int32_t Truncate(double value) {
    return static_cast<std::int32_t>(value);
}

}  // namespace

using SetTimesFn = std::uint32_t(__fastcall*)(NetThread* self, void* edx);
void __fastcall CNetThread_SetTimesFromPing(NetThread* self, void* edx);

S3RE_HOOK(0x0046f100, CNetThread_SetTimesFromPing, decltype(&CNetThread_SetTimesFromPing), Original_CNetThread_SetTimesFromPing,
          CNetThread_SetTimesFromPing);

// Purpose: Derives the multiplayer lockstep's lead and transfer times from
// the measured ping (longer pings: commands planned further ahead, rarer
// transfers).
void __fastcall CNetThread_SetTimesFromPing(NetThread* self, void*) {
    const std::uint32_t ping = self->ping;
    const double p = static_cast<double>(ping);
    self->ping_steps22c = Truncate(Clamp(p * kLongFactor + kZero, kMinLead, kMaxLongLead) * kStepsPerMs);
    self->ping_steps228 = Truncate(Clamp(p * kShortFactor + kZero, kMinLead, kMaxShortLead) * kStepsPerMs);
    self->transfer_interval = Truncate(Clamp(p * kIntervalFactor + kZero, kMinInterval, kMaxInterval));
    self->transfer_min = static_cast<std::int32_t>(ping < kMaxTransferMin ? ping : kMaxTransferMin);
}

}  // namespace s3re::game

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
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "test/difftest.h"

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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

// Pings around the clamps' edges and the steps' rounding edges.
std::uint32_t RandomPing(test::Rng& r) {
    static constexpr std::uint32_t kEdges[] = {0, 1, 99, 100, 101, 200, 208, 209, 214, 215, 1428, 1429, 2708, 2709,
                                               2800, 2801, 0xffffffffu, 0x80000000u};
    switch (r.Below(4)) {
    case 0: return kEdges[r.Below(sizeof(kEdges) / sizeof(kEdges[0]))];
    case 1: return r.Next32();
    case 2: {  // 2.5p or 2.4p near a multiple of 68
        const std::uint32_t k = 8 + r.Below(96);
        return (68 * k) * 10 / (r.Chance(1, 2) ? 25 : 24) + r.Below(3) - 1;
    }
    default: return r.Below(3000);
    }
}

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::Put(b, kThis + 0x37c, RandomPing(r));
}

int Compare(test::Context& ctx, SetTimesFn ours, int cases) {
    const int before = ctx.failures();
    kit::Compare(
        ctx, "SetTimesFromPing", cases, Setup,
        [](std::uintptr_t base, test::Rng&) {
            return Original_CNetThread_SetTimesFromPing(reinterpret_cast<NetThread*>(base + kThis), nullptr);
        },
        [&](std::uintptr_t base, test::Rng&) { return ours(reinterpret_cast<NetThread*>(base + kThis), nullptr); },
        0);
    return ctx.failures() - before;
}

// Wrong: the shortest transfer time compared signed.
std::uint32_t __fastcall WrongSetTimes(NetThread* self, void* edx) {
    CNetThread_SetTimesFromPing(self, edx);
    const auto ping = static_cast<std::int32_t>(self->ping);
    self->transfer_min = ping < 100 ? ping : 100;
    return 0;
}

}  // namespace

S3RE_TEST(NetThreadTiming_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, test::AnyFunction(&CNetThread_SetTimesFromPing), 20000), 0);
}

S3RE_TEST(NetThreadTiming_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongSetTimes, 20000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

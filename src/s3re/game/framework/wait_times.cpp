// The game's thread wait times (Dirk\ConsoleInit.cpp).

#include "game/framework/wait_times.h"
#include "game/globals.h"
#include "registration.h"

#include <cstdint>
#include <initializer_list>

namespace s3re::game {

namespace {

constexpr std::uint32_t kInfinite = 0xffffffffu;

struct WaitTimes {
    std::uint32_t normal;
    std::uint32_t debug;  // with -debug
};

constexpr WaitTimes kWaitTimes[] = {
    {60000, kInfinite}, {1000, 1000}, {5000, kInfinite},   {500, 500},         {5000, 5000},
    {5000, kInfinite},  {500, 500},   {300000, kInfinite}, {80000, kInfinite},
};

}  // namespace

// How long a game thread waits for an event of the given kind before it gives up (ms; INFINITE in some kinds with
// -debug).
std::uint32_t App_WaitTime(std::uint32_t kind) {
    const WaitTimes& times = kWaitTimes[kind];  // (callers pass 0..8)
    return g_debugSwitch != 0 ? times.debug : times.normal;
}

S3RE_FUNCTION(0x0040d0e0, App_WaitTime);

}  // namespace s3re::game

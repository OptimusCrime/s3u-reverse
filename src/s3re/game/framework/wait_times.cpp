// The game's thread wait times (Dirk\ConsoleInit.cpp).
//
// App::WaitTime (0x0040d0e0): __fastcall (ECX = kind 0..8), no stack
//   arguments: the wait time in ms of a kind of thread wait, from a table
//   the function builds on its stack: normally the first column, with the
//   "-debug" command-line switch (g_debugSwitch 0x7e916c, set by the
//   command-line parser 0x405e50) the second, where -1 (INFINITE) means no
//   time-out. Callers: the draw, net, bounce and logic threads (CLogicThread::
//   Step, OnStart, ExecuteCommands with kind 5). Kinds above 8 read past the
//   table in the original (other stack slots); all callers pass constants
//   0..8.

#include "game/globals.h"
#include "hooks.h"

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
    {60000, kInfinite}, {1000, 1000}, {5000, kInfinite}, {500, 500},   {5000, 5000},
    {5000, kInfinite},  {500, 500},   {300000, kInfinite}, {80000, kInfinite},
};
constexpr std::uint32_t kWaitKinds = sizeof(kWaitTimes) / sizeof(kWaitTimes[0]);

}  // namespace

// Purpose: How long a game thread waits for an event of the given kind
// before it gives up (ms; INFINITE in some kinds with -debug).
std::uint32_t __fastcall App_WaitTime(std::uint32_t kind) {
    const WaitTimes& times = kWaitTimes[kind];  // (callers pass 0..8)
    return g_debugSwitch != 0 ? times.debug : times.normal;
}

using WaitTimeFn = decltype(&App_WaitTime);
S3RE_HOOK(0x0040d0e0, App_WaitTime, WaitTimeFn, Original_App_WaitTime, App_WaitTime);

}  // namespace s3re::game

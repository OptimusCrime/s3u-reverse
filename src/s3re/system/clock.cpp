// Dates and times as the system gives them, and its timer.
// Each function is the system's own, reached through the original's table of them (game/globals.h).

#include "system/clock.h"

#include "game/globals.h"

namespace s3re {

std::uint32_t MillisecondsSinceStart() { return game::g_importGetTickCount.get()(); }
std::uint32_t Milliseconds() { return game::g_importTimeGetTime.get()(); }
void UniversalTime(void* systemTime) { game::g_importGetSystemTime.get()(systemTime); }
int FineCounter(std::int64_t* value) { return game::g_importQueryPerformanceCounter.get()(value); }
int FineCounterRate(std::int64_t* value) { return game::g_importQueryPerformanceFrequency.get()(value); }
std::uint32_t AskForFineTimers(std::uint32_t period) { return game::g_importTimeBeginPeriod.get()(period); }
std::uint32_t EndFineTimers(std::uint32_t period) { return game::g_importTimeEndPeriod.get()(period); }
std::uint32_t StartTimer(std::uint32_t delay, std::uint32_t resolution, TimerProcedure proc, std::uintptr_t user,
                         std::uint32_t flags) {
    return game::g_importTimeSetEvent.get()(delay, resolution, proc, user, flags);
}
std::uint32_t StopTimer(std::uint32_t id) { return game::g_importTimeKillEvent.get()(id); }

}  // namespace s3re

// --tutorial-walk <ticks> (S3RE_TUTORIAL_WALK): walks the tutorial through
// all its steps, for the whole-game checks (tools/check_menus.py with the
// `tutorial` menu script, or check_scripted.py).
//
// The tutorial (g_campaignMission 99) goes on to its next step when the
// player has done what the current step asks (CLogicThread::UpdateTutorial
// 0x53fbb0 checks the step's goal every tick: buildings and settlers of
// player 0 counted, menus opened, ...); nobody plays in a check, so it
// stays at the first step that waits for the player, and the goal checks of
// the later steps never run. This tooling ends a step the game has not
// ended itself within <ticks> ticks, with the game's own
// CLogicThread::AdvanceTutorialStep 0x53f950 (the call UpdateTutorial makes
// when a goal is reached: next step, its text), so every step's goal check
// runs for about <ticks> ticks. Only steps whose next step is in the step
// table (g_tutorialSteps 0x72faf0, 58 entries; its search has no end marker)
// are ended, so the walk stops at step 600 (next 610, the last text).
//
// It changes the game (the tutorial step, world +0x2d308, and its texts),
// identically in original and ours mode: it runs on the logic thread after
// a step (logic step hook), in original mode too, and reads only the
// deterministic world, once per game tick (a logic step that does not
// advance the tick, which depends on timing, is skipped). "tutorial-walk:"
// lines in s3re.log.

#include "game/call.h"
#include "system/environment.h"
#include "tooling/tutorial_walk.h"

#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/tables.h"
#include "game/world.h"
#include "log.h"

#include <windows.h>

#include <cstdint>
#include <cstdlib>

namespace s3re::tooling {

namespace {

using U = std::uint32_t;

S3RE_CODE_CONSTANT std::uintptr_t kAdvanceTutorialStep = S3RE_CODE(0x0053f950, CLogicThread_AdvanceTutorialStep);  // CLogicThread::AdvanceTutorialStep
constexpr std::int32_t kTutorialMission = 99;
constexpr U kTutorialStepEntries = 58;  // g_tutorialSteps: steps 0 .. 600

// S3RE_TUTORIAL_WALK, or 0 if unset.
U WalkTicks() {
    static const U value = [] {
        char text[32] = {};
        const DWORD length = LauncherOption("S3RE_TUTORIAL_WALK", text, sizeof(text));
        return (length > 0 && length < sizeof(text)) ? static_cast<U>(std::strtoul(text, nullptr, 10)) : 0U;
    }();
    return value;
}

bool InStepTable(std::int32_t step) {
    for (U i = 0; i < kTutorialStepEntries; ++i) {
        if (game::g_tutorialSteps[i].step == step) {
            return true;
        }
    }
    return false;
}

std::int32_t NextStep(std::int32_t step) {
    for (U i = 0; i < kTutorialStepEntries; ++i) {
        if (game::g_tutorialSteps[i].step == step) {
            return game::g_tutorialSteps[i].next;
        }
    }
    return -1;
}

// Only touched by the logic thread.
std::int32_t g_step = -1;
U g_since = 0;
U g_lastTick = 0xffffffffu;
bool g_done = false;

}  // namespace

void TutorialWalkIfDue(game::CLogicThread* self) {
    const U ticks = WalkTicks();
    if (ticks == 0 || g_done || self->world == nullptr || game::g_campaignMission != kTutorialMission) {
        return;
    }
    game::CGameData* world = self->world;
    const std::int32_t step = world->tutorial_step;
    const U tick = game::g_gameTick;
    // Once per tick: a step that does not advance the tick (it depends on
    // timing) must not see the world a second time.
    if (tick == g_lastTick) {
        return;
    }
    g_lastTick = tick;
    if (step != g_step) {
        S3RE_LOG("tutorial-walk: tick %u: step %d", tick, step);
        g_step = step;
        g_since = tick;
        return;
    }
    if (step == 0 || tick - g_since < ticks) {
        return;  // step 0: UpdateTutorial advances it itself
    }
    if (!InStepTable(step) || !InStepTable(NextStep(step))) {
        S3RE_LOG("tutorial-walk: tick %u: step %d is the last one walked", tick, step);
        g_done = true;
        return;
    }
    S3RE_LOG("tutorial-walk: tick %u: step %d not reached in %u ticks; AdvanceTutorialStep", tick, step, ticks);
    using AdvanceFn = void(__fastcall*)(game::CLogicThread*, void*);
    reinterpret_cast<AdvanceFn>(kAdvanceTutorialStep)(self, nullptr);
}

}  // namespace s3re::tooling

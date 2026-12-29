// CLogicThread::Step (0x0053db30): one iteration of the logic thread; vtable
// slot 9, called repeatedly by DirectX::CGameThread::Main. thiscall, no
// stack arguments, plain `ret` (EAX not used by the caller). Reimplemented
// as CLogicThread_Step_Impl (wip/logic-r8); the hook that runs it is the
// tooling wrapper in logic_thread.cpp (S3RE_HOOK_ALWAYS: original code in
// original mode, ours otherwise).
//
// What it does:
//   1. g_logicStartState 250 (the first step after a game was built): wait
//      for the graphics-data semaphore (vtable slot 0 of *0x7a800c,
//      (App::WaitTime(7), 1)), BuildMinimap, redraw 0, camera_drawn 10^7 /
//      10^7, minimap_ready 1, refresh_ui 1, ClampCamera, g_logicStartState 0.
//   2. start_state (+0x3ac): 1 FinishInitialising, then 0 and mouse_x/mouse_y 1;
//      2 the no-op 0x59f200, then 3. Nothing else while it is not 0.
//   3. previous_step_time = step_time, step_time = timeGetTime().
//   4. The wait: without a fast-forward countdown (g_stepCountdown 0)
//      g_fastForwarding = 0 and the wait set (+0x3dc) WaitFor(App::WaitTime
//      (4), 1), which returns the signalled object (with --fast a poll,
//      tooling/fast.h). During the game's own fast-forward (F12;
//      ProcessEvents adds 882 to the countdown) the countdown drops by one:
//      not yet 0, g_fastForwarding 1; at 0, g_fastForwarding 0,
//      camera_drawn 10^7 / 10^7 and the timer (+0x3bc) Wait(WaitTime(4),
//      1). In that branch the original leaves its "signalled" local
//      unwritten, so it keeps the value of the last wait of an earlier step
//      (the same stack slot); ours keeps it in g_lastSignalled.
//   5. ProcessEvents 0x524fa0, UpdateLobby 0x541170.
//   6. g_worldUpdateDisabled: pause_state 1 and the UI mode (11 with the
//      game objectives on and the counters off; 12 in campaign missions
//      68/69 when won; else 10) with refresh_ui 1.
//   7. A tick only when g_logicStartState is 0, the timer was signalled or
//      g_fastForwarding is set, and pause_state is not 1 (2: this tick, then
//      1). command_attempts += 4; ExecuteCommands; unless it returns 1 the
//      tick stops here (and g_gameTick is still updated). Then: won
//      (g_gameOutcome 1): message 0x21 0xf1 (2 dwords) to the network; at
//      every 256th tick (low byte 0) the RNG's first word goes into
//      g_syncRandomHistory[(tick >> 8) & 31] and, unless the game is lost,
//      the sync message 0x21 0xfb (3 dwords: the slot and that word
//      big-endian, the local player).
//   8. tick + 1; the pile claim at g_pileClaimsCursor cleared, the cursor
//      moves on (0..127).
//   9. Unless option2a of the game settings (a ladder "Liga" game,
//      re/logic_thread.md) or a lost game: every 28125
//      ticks (30 min) after the last multiplayer save the reminder text
//      0x80153 with ++g_global7deb50 * 30 (minutes), in the local player's
//      colour.
//  10. With the game objectives on: counters off -> g_worldUpdateDisabled
//      1, every tile's draw flags 0x3f, minimap_ready 1, the 64 minimap
//      slices and the border flags; otherwise at the tick
//      (objective_timeout - end_warning_minutes) * 60000 >> 6 (32-bit) the
//      text "Spiel endet in %u min".
//  11. The local player's map reveal (spell 31) ends 15 s after it began:
//      map_revealed 0, g_revealMap 0, DebugLog.
//  12. PrepareDrawData(0) (when no countdown runs) before and after each of
//      UpdateEnvironment, UpdateEconomy and UpdateSettlers, which only run
//      while g_simulationPaused is 0; then (paused re-checked) every
//      computer player's Step.
//  13. Tutorial (g_campaignMission 99): UpdateTutorial. While the outcome is
//      open (-1) and the world updates run: CheckGameEnd (its AL sign-
//      extended into g_gameOutcome); lost: message 0x21 0xfc, won: 0x21
//      0xfd (2 dwords, the local player in byte 4).
//  14. g_gameTick = tick (only when a tick was due), AgeMessages, and
//      without countdown PrepareDrawData(signalled == the draw request
//      event +0x3d8).
// The network messages' unwritten bytes are stack leftovers in the
// original (byte 3 is 0 in every recording, bytes 9..11 vary and are
// ignored by the recorder); ours are 0. The callees are called through
// their S3.EXE addresses (ProcessEvents, UpdateLobby, UpdateTutorial and
// PrepareDrawData are not ours yet). The texts of 9 and 10 go through a
// std::string built like the original's (two temporaries, then erased and
// freed); their allocator bytes are uninitialized stack bytes in the
// original and never copied, ours are 0.

#include "game/call.h"
#include "game/logic/message_queue.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/layout.h"
#include "game/logic/logic_step.h"
#include "game/logic/logic_thread_layout.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/thread_order.h"
#include "game/ui/game_settings_layout.h"
#include "game/world.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "hooks.h"
#include "system/clock.h"
#include "tooling/fast.h"
#include "msvc6/format.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::replay {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Hooked_MessageQueue_Push(game::MessageQueue* self, void* edx, const void* dwords, std::int32_t count,
                                         std::int32_t signal);  // tooling/replay/command_log.cpp (the hook on
                                                                // MessageQueue::Push, recorder and replay)
}  // namespace s3re::replay

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall App_WaitTime(std::uint32_t kind);  // framework/wait_times.cpp
msvc6::WString* __fastcall NarrowToWideString(msvc6::WString* result, const msvc6::String* source);  // framework/wide_strings.cpp
void __fastcall CLogicThread_ShowMessage(CLogicThread* self, void*, msvc6::WString text, std::int32_t kind);  // logic/message_lines.cpp
std::uint32_t __fastcall CGameData_BuildMinimap(CGameData* world, void*);  // map/minimap.cpp
std::uint32_t __fastcall CGameData_UpdateAllBorderFlags(CGameData* world, void*);  // map/map_terrain.cpp
void __fastcall CGameData_UpdateEnvironment(CGameData* world, void*);  // environment/environment.cpp
std::uint32_t __fastcall CGameData_UpdateEconomy(CGameData* world, void*);  // economy/update_economy.cpp
void __fastcall CComputerPlayer_Step(ai::ComputerPlayer* self, void*);  // ai/ai_computer_player_step.cpp
std::uint8_t __fastcall CLogicThread_CheckGameEnd(CLogicThread* self, void*);  // logic/game_end_check.cpp
void __fastcall CLogicThread_UpdateTutorial(CLogicThread* self, void*);  // logic/tutorial.cpp
std::uint32_t __fastcall CGameData_FinishInitialising(CGameData* world, void*);  // world/finish_initialising.cpp
void __cdecl NoOp();  // ai/ai_constant_slots.cpp
void __fastcall CLogicThread_ProcessEvents(CLogicThread* self, void*);  // logic/events/process_events.cpp
void __fastcall CLogicThread_UpdateLobby(CLogicThread* self, void*);  // logic/logic_thread_calls.cpp
std::uint32_t __fastcall CLogicThread_AgeMessages(CLogicThread* self, void*);  // logic/logic_thread_members.cpp

namespace {

using msvc6::String;
using msvc6::WString;

constexpr std::uint32_t kStartStateReady = 250;      // g_logicStartState: the first step of a built game
constexpr std::int32_t kCameraNotDrawn = 10000000;  // camera_drawn_x/y: forces the draw thread to redraw
constexpr std::uint32_t kStartFinishInitialising = 1;  // start_state
constexpr std::uint32_t kStartNoOp = 2;
constexpr std::uint32_t kStartAfterNoOp = 3;
constexpr std::uint32_t kPausePaused = 1;  // pause_state
constexpr std::uint32_t kPauseOneTick = 2;
constexpr std::uint32_t kWaitGraphicsLock = 7;  // App::WaitTime kinds
constexpr std::uint32_t kWaitLogicTimer = 4;
constexpr std::uint32_t kThrowOnTimeout = 1;
constexpr std::int32_t kUiModeObjectivesTimeout = 11;  // ui_selection_mode while the world updates are off
constexpr std::int32_t kUiModeMissionWon = 12;
constexpr std::int32_t kUiModeGameOver = 10;
constexpr std::int32_t kMissionAmazonsA = 68;  // g_campaignMission (0x44 / 0x45)
constexpr std::int32_t kMissionAmazonsB = 69;
constexpr std::int32_t kMissionTutorial = 99;
constexpr std::int32_t kOutcomeLost = 0;  // g_gameOutcome
constexpr std::int32_t kOutcomeWon = 1;
constexpr std::int32_t kOutcomeOpen = -1;
constexpr std::int32_t kCommandAttemptStep = 4;
constexpr std::uint32_t kCommandsDone = 1;  // ExecuteCommands: the step's commands were all there
constexpr std::uint32_t kSyncTickMask = 0xff;
constexpr std::uint32_t kSyncSlots = 32;
constexpr std::uint16_t kPileClaims = 128;
constexpr std::uint32_t kSaveReminderTicks = 28125;  // 30 min of 64 ms ticks
constexpr std::int32_t kSaveReminderMinutes = 30;
constexpr std::uint32_t kTextSaveReminder = 0x80153;  // raw-ok: text id of the graphics data
constexpr std::uint32_t kCurrentLanguage = 0xffffffff;
constexpr std::uint8_t kTileDrawAllFog = 0x3f;
constexpr std::uint32_t kMinimapSlices = 64;
constexpr std::uint32_t kMsPerMinute = 60000;
constexpr std::uint32_t kTickShift = 6;  // 64 ms per tick
constexpr std::uint32_t kMsPerTick = 64;
constexpr std::uint32_t kRevealSeconds = 15;
constexpr std::size_t kTextBytes = 0x100;  // the original's sprintf buffers

// Network message bytes (0x21 = a command of the logic thread).
constexpr std::uint8_t kCommandMessage = 0x21;
constexpr std::uint8_t kCommandGameWon = 0xf1;
constexpr std::uint8_t kCommandSync = 0xfb;
constexpr std::uint8_t kCommandLost = 0xfc;
constexpr std::uint8_t kCommandWonFinal = 0xfd;
constexpr std::uint8_t kTwoDwordsBytes = 8;
constexpr std::uint8_t kThreeDwordsBytes = 12;
constexpr std::uint32_t kSignal = 1;

// Callees, through their S3.EXE addresses (whatever is installed runs).
constexpr std::uintptr_t kWaitTime = 0x0040d0e0;            // App::WaitTime (fastcall kind)
constexpr std::uintptr_t kBuildMinimap = 0x004fb650;        // CGameData::BuildMinimap
constexpr std::uintptr_t kClampCamera = 0x0051b4d0;         // CGameData::ClampCamera
constexpr std::uintptr_t kFinishInitialising = 0x004fce90;  // CGameData::FinishInitialising
constexpr std::uintptr_t kNoOp = 0x0059f200;                // ret
constexpr std::uintptr_t kProcessEvents = 0x00524fa0;       // CLogicThread::ProcessEvents
constexpr std::uintptr_t kUpdateLobby = 0x00541170;         // CLogicThread::UpdateLobby
constexpr std::uintptr_t kExecuteCommands = 0x00535990;     // CLogicThread::ExecuteCommands
constexpr std::uintptr_t kPush = 0x004309c0;                // MessageQueue::Push
constexpr std::uintptr_t kTextAddress = 0x005faaa0;         // CGraphicsData::TextAddress
constexpr std::uintptr_t kWiden = 0x0060b840;               // NarrowToWideString (fastcall wide out, narrow)
constexpr std::uintptr_t kShowMessage = 0x0051e440;         // CLogicThread::ShowMessage
constexpr std::uintptr_t kUpdateMinimapSlice = 0x004fb520;  // CGameData::UpdateMinimapSlice
constexpr std::uintptr_t kUpdateAllBorderFlags = 0x0051a420;
constexpr std::uintptr_t kPrepareDrawData = 0x0051f110;     // CLogicThread::PrepareDrawData(bool)
constexpr std::uintptr_t kUpdateEnvironment = 0x004e7810;
constexpr std::uintptr_t kUpdateEconomy = 0x004e05e0;
constexpr std::uintptr_t kUpdateSettlers = 0x004e9670;
constexpr std::uintptr_t kComputerPlayerStep = 0x00550f80;  // CComputerPlayer::Step
constexpr std::uintptr_t kUpdateTutorial = 0x0053fbb0;      // CLogicThread::UpdateTutorial
constexpr std::uintptr_t kCheckGameEnd = 0x00511c50;        // CLogicThread::CheckGameEnd
constexpr std::uintptr_t kAgeMessages = 0x0051e680;         // CLogicThread::AgeMessages

using WaitFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t timeout, std::uint32_t throwOnTimeout);
using StepFn = void(__fastcall*)(CLogicThread* self, void* edx);

// The "signalled" local of the original step, which its fast-forward
// branch doesn't write (see 4. above). Only the logic thread uses it.
void* g_lastSignalled = nullptr;

std::uint32_t WaitTime(std::uint32_t kind) {
    return S3RE_CALL(kWaitTime, App_WaitTime)(kind);
}

// Slot 0 of a Win32 waitable: Wait(timeout, throw on timeout).
void WaitOn(framework::CWin32Waitable* waitable, std::uint32_t kind) {
    waitable->Wait(WaitTime(kind), kThrowOnTimeout);
}

void PrepareDrawData(CLogicThread* self, bool requested) {
    self->PrepareDrawData(requested ? 1 : 0);
}

// PrepareDrawData between the update phases, unless the game's own
// fast-forward runs.
void PrepareDrawDataUnlessFastForward(CLogicThread* self) {
    if (g_stepCountdown == 0) {
        PrepareDrawData(self, false);
    }
}

// A message of `dwords` dwords to the network thread (signalled).
void PushToNet(CLogicThread* self, const std::uint8_t* bytes, std::int32_t dwords) {
    S3RE_CALL(kPush, replay::Hooked_MessageQueue_Push)(self->toNet, nullptr, bytes, dwords, kSignal);
}

// The message 0x21 `command` of two dwords with the local player in byte 4.
void PushPlayerMessage(CLogicThread* self, std::uint8_t command) {
    std::uint8_t message[8] = {kCommandMessage, command, kTwoDwordsBytes};
    message[4] = static_cast<std::uint8_t>(self->world->local_player);
    PushToNet(self, message, 2);
}

// Shows a narrow text as a message in the local player's colour: a
// std::string from the text through two temporaries, widened (0x60b840)
// into ShowMessage's by-value argument (which ShowMessage destroys), then
// the string erased and freed.
void ShowText(CLogicThread* self, const char* text) {
    String narrow{};
    framework::AssignThroughAssigns(&narrow, text, 0);
    const std::uint32_t colour = g_playerColourIndex[self->world->local_player];
    WString wide;
    S3RE_CALL(kWiden, NarrowToWideString)(&wide, &narrow);
    S3RE_CALL(kShowMessage, CLogicThread_ShowMessage)(self, nullptr, wide, colour);
    framework::EraseAndFree(&narrow);
}

// 1. The first step of a built game: the minimap and the camera.
void FirstStepOfGame(CLogicThread* self) {
    WaitOn(g_graphicsDataLock.get(), kWaitGraphicsLock);
    S3RE_CALL(kBuildMinimap, CGameData_BuildMinimap)(self->world, nullptr);
    self->world->redraw = 0;
    self->world->camera_drawn_x = kCameraNotDrawn;
    self->world->camera_drawn_y = kCameraNotDrawn;
    self->world->minimap_ready = 1;
    self->world->refresh_ui = 1;
    S3RE_CALL(kClampCamera, CGameData_ClampCamera)(self->world, nullptr);
    g_logicStartState = 0;
}

// 4. The wait for the next tick (or the game's own fast-forward).
void WaitForTick(CLogicThread* self) {
    if (g_stepCountdown == 0) {
        g_fastForwarding = 0;
        const std::uint32_t timeout = WaitTime(kWaitLogicTimer);
        g_lastSignalled = tooling::WaitForLogicTick(self->wait_set.get(), timeout, kThrowOnTimeout);
        return;
    }
    const std::uint32_t left = g_stepCountdown - 1;
    g_stepCountdown = left;
    if (left != 0) {
        g_fastForwarding = 1;
        return;
    }
    g_fastForwarding = 0;
    self->world->camera_drawn_x = kCameraNotDrawn;
    self->world->camera_drawn_y = kCameraNotDrawn;
    WaitOn(self->timer, kWaitLogicTimer);
}

// 6. While the world updates are off: paused, and the UI shows why.
void ShowWorldStopped(CLogicThread* self) {
    self->pause_state = kPausePaused;
    CGameData* world = self->world;
    std::int32_t mode = kUiModeGameOver;
    if (world->objectives_enabled != 0 && world->counters_disabled != 0) {
        mode = kUiModeObjectivesTimeout;
    } else if ((g_campaignMission == kMissionAmazonsA || g_campaignMission == kMissionAmazonsB) &&
               g_gameOutcome == kOutcomeWon) {
        mode = kUiModeMissionWon;
    }
    world->ui_selection_mode = mode;
    self->world->refresh_ui = 1;
}

// 7. The sync message every 256 ticks.
void SendSyncMessage(CLogicThread* self) {
    const std::uint32_t slot = (self->tick >> 8) & (kSyncSlots - 1);
    const std::uint16_t random = self->world->random_state[0];
    std::uint8_t message[12] = {kCommandMessage, kCommandSync, kThreeDwordsBytes};
    message[4] = static_cast<std::uint8_t>(slot >> 8);
    message[5] = static_cast<std::uint8_t>(slot);
    message[6] = static_cast<std::uint8_t>(random >> 8);
    message[7] = static_cast<std::uint8_t>(random);
    message[8] = static_cast<std::uint8_t>(self->world->local_player);
    g_syncRandomHistory[slot] = random;
    if (g_gameOutcome != kOutcomeLost) {
        PushToNet(self, message, 3);
    }
}

// 8. The pile claim ring: one slot cleared per tick.
void AdvancePileClaims(CLogicThread* self) {
    self->world->pile_claims[g_pileClaimsCursor].settler = 0;
    self->world->pile_claims[g_pileClaimsCursor].pile = 0;
    const auto cursor = static_cast<std::uint16_t>(g_pileClaimsCursor + 1);
    g_pileClaimsCursor = cursor;
    if (cursor >= kPileClaims) {
        g_pileClaimsCursor = 0;
    }
}

// 9. The reminder to save, every 30 minutes after the last save.
void RemindToSave(CLogicThread* self) {
    if (g_gameSettings->option2a != 0 || g_gameOutcome == kOutcomeLost) {
        return;
    }
    const std::uint32_t tick = g_gameTick;
    if (tick == 0 || tick == g_lastSaveTick || (tick - g_lastSaveTick) % kSaveReminderTicks != 0) {
        return;
    }
    g_global7deb50 = g_global7deb50 + 1;
    const std::int32_t minutes = g_global7deb50 * kSaveReminderMinutes;
    using TextFn = const char*(__fastcall*)(void* gfx, void* edx, std::uint32_t id, std::uint32_t language);
    const char* format = g_gfxData.get()->TextAddress(kTextSaveReminder, kCurrentLanguage);
    char text[kTextBytes];
    msvc6::Sprintf(text, format, minutes);
    ShowText(self, text);
}

// 10. The game objectives: the end of the game time, or the warning before.
void CheckObjectiveTime(CLogicThread* self) {
    CGameData* world = self->world;
    if (world->objectives_enabled == 0) {
        return;
    }
    if (world->counters_disabled != 0) {
        g_worldUpdateDisabled = 1;
        for (std::int16_t x = 0; x < static_cast<std::int32_t>(self->world->map_size); ++x) {
            for (std::int16_t y = 0; y < static_cast<std::int32_t>(self->world->map_size); ++y) {
                self->world->tiles[x][y].draw_flags = kTileDrawAllFog;
            }
        }
        self->world->minimap_ready = 1;
        for (std::uint32_t slice = 0; slice < kMinimapSlices; ++slice) {
            self->world->UpdateMinimapSlice(slice);
        }
        S3RE_CALL(kUpdateAllBorderFlags, CGameData_UpdateAllBorderFlags)(self->world, nullptr);
        return;
    }
    const std::uint32_t warningTick = (static_cast<std::uint32_t>(world->objective_timeout) * kMsPerMinute -
                                       static_cast<std::uint32_t>(world->end_warning_minutes) * kMsPerMinute) >>
                                      kTickShift;
    if (g_gameTick != warningTick) {
        return;
    }
    char text[kTextBytes];
    msvc6::Sprintf(text, texts::kGameEndsInMinutes.c_str(), world->end_warning_minutes);
    ShowText(self, text);
}

// 11. The map reveal spell of the local player ends after 15 seconds.
void EndMapReveal(CLogicThread* self) {
    auto& player = self->world->players[self->world->local_player];
    if (player.map_revealed == 0) {
        return;
    }
    const std::uint32_t elapsedMs = (g_gameTick - static_cast<std::uint32_t>(player.map_revealed_tick)) * kMsPerTick;
    if (elapsedMs / 1000 < kRevealSeconds) {
        return;
    }
    player.map_revealed = 0;
    const std::uint32_t tick = g_gameTick;
    g_revealMap = 0;
    GameDebugLog(texts::kRevealMapTimeout, tick);
}

// 12. The world update phases and the computer players.
void UpdateWorld(CLogicThread* self) {
    PrepareDrawDataUnlessFastForward(self);
    if (g_simulationPaused != 0) {
        return;
    }
    S3RE_CALL(kUpdateEnvironment, CGameData_UpdateEnvironment)(self->world, nullptr);
    PrepareDrawDataUnlessFastForward(self);
    S3RE_CALL(kUpdateEconomy, CGameData_UpdateEconomy)(self->world, nullptr);
    PrepareDrawDataUnlessFastForward(self);
    S3RE_CALL(kUpdateSettlers, CGameData_UpdateSettlers)(self->world, nullptr);
    PrepareDrawDataUnlessFastForward(self);
    if (g_simulationPaused != 0) {
        return;
    }
    for (ai::ComputerPlayer* const player : self->computer_players) {
        if (player != nullptr) {
            S3RE_CALL(kComputerPlayerStep, CComputerPlayer_Step)(player, nullptr);
        }
    }
}

// 13. The game end check (and its message to the other players).
void CheckGameEnd(CLogicThread* self) {
    if (g_gameOutcome != kOutcomeOpen || g_worldUpdateDisabled != 0) {
        return;
    }
    const std::int32_t outcome = static_cast<std::int8_t>(S3RE_CALL(kCheckGameEnd, CLogicThread_CheckGameEnd)(self, nullptr));
    g_gameOutcome = outcome;
    if (outcome == kOutcomeLost) {
        PushPlayerMessage(self, kCommandLost);
    } else if (outcome == kOutcomeWon) {
        PushPlayerMessage(self, kCommandWonFinal);
    }
}

// 7..13: one tick of the simulation; it stops after ExecuteCommands when
// the step's commands weren't all there yet.
void RunTick(CLogicThread* self) {
    self->world->command_attempts += kCommandAttemptStep;
    if (S3RE_CALL(kExecuteCommands, CLogicThread_ExecuteCommands)(self, nullptr) != kCommandsDone) {
        return;
    }
    if (g_gameOutcome == kOutcomeWon) {
        const std::uint8_t message[8] = {kCommandMessage, kCommandGameWon, kTwoDwordsBytes};
        PushToNet(self, message, 2);
    }
    if ((self->tick & kSyncTickMask) == 0) {
        SendSyncMessage(self);
    }
    ++self->tick;
    AdvancePileClaims(self);
    RemindToSave(self);
    CheckObjectiveTime(self);
    EndMapReveal(self);
    UpdateWorld(self);
    if (g_campaignMission == kMissionTutorial) {
        S3RE_CALL(kUpdateTutorial, CLogicThread_UpdateTutorial)(self, nullptr);
    }
    CheckGameEnd(self);
}

}  // namespace

// Purpose: One iteration of the logic thread: waits for the next 64 ms
// tick and runs it (the players' commands, the world updates, the computer
// players, the game end check), and keeps the draw data and the on-screen
// messages up to date.
void __fastcall CLogicThread_Step_Impl(CLogicThread* self, void* /*edx*/) {
    if (Published(g_logicStartState) == kStartStateReady) {
        FirstStepOfGame(self);
    }
    if (self->start_state == kStartFinishInitialising) {
        S3RE_CALL(kFinishInitialising, CGameData_FinishInitialising)(self->world, nullptr);
        self->start_state = 0;
        self->mouse_x = 1;
        self->mouse_y = 1;
    } else if (self->start_state == kStartNoOp) {
        S3RE_CALL(kNoOp, NoOp)();  // 0x59f200 is a bare `ret` (shared by many callers); the original passes the world in ECX
        self->start_state = kStartAfterNoOp;
    }
    if (self->start_state != 0) {
        return;
    }
    self->previous_step_time = self->step_time;
    self->step_time = Milliseconds();
    WaitForTick(self);
    S3RE_CALL(kProcessEvents, CLogicThread_ProcessEvents)(self, nullptr);
    S3RE_CALL(kUpdateLobby, CLogicThread_UpdateLobby)(self, nullptr);
    if (g_worldUpdateDisabled != 0) {
        ShowWorldStopped(self);
    }
    if (g_logicStartState == 0 && (g_lastSignalled == self->timer || g_fastForwarding != 0) &&
        self->pause_state != kPausePaused) {
        if (self->pause_state == kPauseOneTick) {
            self->pause_state = kPausePaused;
        }
        RunTick(self);
        g_gameTick = self->tick;
    }
    S3RE_CALL(kAgeMessages, CLogicThread_AgeMessages)(self, nullptr);
    if (g_stepCountdown == 0) {
        PrepareDrawData(self, g_lastSignalled == self->draw_request_event);
    }
}

}  // namespace s3re::game

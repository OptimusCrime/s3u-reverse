// The tutorial's texts (Volker\LogicInit.cpp; re/logic_thread.md
// "Tutorial"; wip/logic-r8).
//
// CLogicThread::AdvanceTutorialStep (0x0053f950): () thiscall, EAX not used
//   (UpdateTutorial returns it to Step, which ignores it). Finds the
//   current step (world tutorial_step) in g_tutorialSteps (0x72faf0; no end
//   marker), sets the next step, StartTutorialWait 0x515af0, takes the
//   step's text from the graphics data (TextAddress(id, -1)), makes a
//   std::string of it (empty when the text is null; otherwise through two
//   temporaries as usual), widens it (0x60b840) and shows it with
//   ShowTutorialText(wide, kind); then the wide string is destroyed and the
//   string erased and freed (all inlined in the original).
// CLogicThread::ShowTutorialText (0x00540400): (const wstring& text, kind)
//   thiscall, ret 8, EAX not used. ClearMessages, then cuts the text into
//   lines of at most 75 characters: a line that doesn't reach the end of
//   the text ends after the last space before character 75 (the search
//   goes back without a limit, as in the original). Only the first four
//   lines are shown (ShowMessage with a wstring(text, pos, n) 0x541410):
//   the first with `kind`, the others with 255; with kind 253 the line that
//   reaches the end of the text gets 252 instead. The text's length is
//   re-read after each line. The allocator byte of the line strings is an
//   uninitialized stack byte in the original (never copied by ShowMessage),
//   ours is 0.
// CLogicThread::UpdateTutorial (0x0053fbb0): () thiscall, every tick of the
//   tutorial (g_campaignMission 99, from Step); EAX not used. Advances the
//   tutorial (AdvanceTutorialStep) at step 0, or when the goal of the
//   current step is reached: a wait that is over (TutorialWaitDone), a
//   number of buildings or settlers of player 0, a UI mode or selection,
//   the camera moved away from the start, the soldiers' strength, the game
//   won (TutorialGoalReached; each goal calls the world's helpers in the
//   original's order, short-circuited like the original). Other steps do
//   nothing.

#include "game/world.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/job_ids.h"
#include "game/enums/settler_types.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall CLogicThread_ShowMessage(CLogicThread* self, void*, msvc6::WString text, std::int32_t kind);  // logic/message_lines.cpp
msvc6::WString* __fastcall NarrowToWideString(msvc6::WString* result, const msvc6::String* source);  // framework/wide_strings.cpp
std::uint32_t __fastcall CGameData_CountBuildings(CGameData* world, void*, std::uint32_t player, std::uint32_t type);  // world/counting.cpp
std::uint32_t __fastcall CGameData_CountBuildingsWithFlag21Clear(CGameData* world, void*, std::uint32_t player, std::uint32_t type);  // world/counting.cpp
std::uint32_t __fastcall CGameData_TutorialWaitDone(CGameData* world, void*);  // logic/ui_state.cpp
std::uint32_t __fastcall CGameData_ScreenCenterTileY(CGameData* world, void*);  // logic/ui_state.cpp
std::uint32_t __fastcall CGameData_ScreenCenterTileX(CGameData* world, void*);  // logic/ui_state.cpp
std::uint32_t __fastcall CGameData_IsUiSelectionMode(CGameData* world, void*, std::uint32_t mode);  // logic/ui_state.cpp
std::uint32_t __fastcall CGameData_IsUiSelectionParam1(CGameData* world, void*, std::uint32_t value);  // logic/ui_state.cpp
std::uint32_t __fastcall CGameData_IsUiSelectionParam2(CGameData* world, void*, std::uint32_t value);  // logic/ui_state.cpp
std::uint32_t __fastcall CGameData_CountBuildingsWithWord8(CGameData* world, void*, std::uint32_t player, std::uint32_t type);  // world/counting.cpp
std::uint32_t __fastcall CGameData_CountSettlers(CGameData* world, void*, std::uint32_t player, std::uint32_t type);  // world/counting.cpp
std::uint32_t __fastcall CGameData_CountSettlersWithJob(CGameData* world, void*, std::uint32_t player, std::uint32_t job);  // world/counting.cpp
std::uint32_t __fastcall CGameData_IsUiSelectionMode4Field298Is2(CGameData* world, void*);  // logic/ui_state.cpp
std::uint32_t __fastcall CGameData_IsUiField298(CGameData* world, void*, std::uint32_t value);  // logic/ui_state.cpp
std::uint32_t __fastcall CGameData_IsGameOutcome1(CGameData*, void*, std::uint32_t);  // logic/ui_state.cpp

namespace {

using msvc6::String;
using msvc6::WString;

constexpr std::uintptr_t kClearMessages = 0x0051e650;      // CLogicThread::ClearMessages
constexpr std::uintptr_t kShowMessage = 0x0051e440;        // CLogicThread::ShowMessage(wstring, kind)
constexpr std::uintptr_t kStartTutorialWait = 0x00515af0;  // CGameData::StartTutorialWait
constexpr std::uintptr_t kTextAddress = 0x005faaa0;        // CGraphicsData::TextAddress(id, language)
constexpr std::uintptr_t kWiden = 0x0060b840;              // NarrowToWideString (fastcall wide out, narrow)
constexpr std::uintptr_t kShowTutorialText = 0x00540400;

constexpr std::uint32_t kCurrentLanguage = 0xffffffff;
constexpr std::uint32_t kLineCharacters = 75;
constexpr std::int32_t kShownLines = 4;
constexpr char16_t kSpace = 0x20;
constexpr std::int32_t kKindTutorial = 253;   // a text that waits for the player (probably)
constexpr std::int32_t kKindLastLine = 252;   // its last line
constexpr std::int32_t kKindFollowLine = 255;  // the second to fourth line of a text

using AdvanceFn = void(__fastcall*)(CLogicThread* self, void* edx);

// The inlined ~wstring: one reference less of a shared buffer, else freed.
void DestroyWide(WString* s) {
    if (s->ptr != nullptr) {
        std::uint8_t& count = s->ReferenceCount();
        if (count != 0 && count != 0xff) {
            --count;
        } else {
            msvc6::GameOperatorDelete(s->ptr - 1);
        }
    }
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

}  // namespace

void __fastcall CLogicThread_ShowTutorialText(CLogicThread* self, void* edx, const WString* text, std::int32_t kind);
void __fastcall CLogicThread_AdvanceTutorialStep(CLogicThread* self, void* edx);
void __fastcall CLogicThread_UpdateTutorial(CLogicThread* self, void* edx);

using ShowTutorialTextFn = decltype(&CLogicThread_ShowTutorialText);
S3RE_HOOK(0x00540400, CLogicThread_ShowTutorialText, ShowTutorialTextFn, Original_CLogicThread_ShowTutorialText,
          CLogicThread_ShowTutorialText);
S3RE_HOOK(0x0053f950, CLogicThread_AdvanceTutorialStep, decltype(&CLogicThread_AdvanceTutorialStep), Original_CLogicThread_AdvanceTutorialStep,
          CLogicThread_AdvanceTutorialStep);
S3RE_HOOK(0x0053fbb0, CLogicThread_UpdateTutorial, decltype(&CLogicThread_UpdateTutorial), Original_CLogicThread_UpdateTutorial,
          CLogicThread_UpdateTutorial);

namespace {

// The world's helpers the goals use (thiscall on the world).
constexpr std::uintptr_t kIsUiSelectionMode = 0x005157b0;          // (mode)
constexpr std::uintptr_t kIsUiField298 = 0x005157d0;               // (value)
constexpr std::uintptr_t kIsUiSelectionParam1 = 0x005157f0;        // (value)
constexpr std::uintptr_t kIsUiSelectionParam2 = 0x00515810;        // (value)
constexpr std::uintptr_t kIsUiMode4Field298Is2 = 0x00515830;
constexpr std::uintptr_t kCountBuildings = 0x00515850;             // (player, type)
constexpr std::uintptr_t kCountBuildingsFlag21Clear = 0x005158a0;  // (player, type)
constexpr std::uintptr_t kScreenCenterTileX = 0x005158f0;
constexpr std::uintptr_t kScreenCenterTileY = 0x00515980;
constexpr std::uintptr_t kCountBuildingsWord8 = 0x005159d0;        // (player, type)
constexpr std::uintptr_t kCountSettlers = 0x00515a30;              // (player, type)
constexpr std::uintptr_t kCountSettlersWithJob = 0x00515a80;       // (player, job)
constexpr std::uintptr_t kIsGameOutcome1 = 0x00515ad0;             // (unused)
constexpr std::uintptr_t kTutorialWaitDone = 0x00515b00;
constexpr std::uintptr_t kTileDistance = 0x004ff320;               // (x1, y1, x2, y2)
constexpr std::uintptr_t kAdvanceTutorialStep = 0x0053f950;

constexpr std::uint32_t kTutorialPlayer = 0;
constexpr std::uint32_t kCameraMovedTiles = 30;
constexpr std::uint32_t kStrengthGoal = 170;

std::uint32_t Buildings(CGameData* world, BuildingType type) {
    return S3RE_CALL(kCountBuildings, CGameData_CountBuildings)(world, nullptr, kTutorialPlayer, static_cast<std::uint32_t>(type));
}
std::uint32_t BuildingsFlag21Clear(CGameData* world, BuildingType type) {
    return S3RE_CALL(kCountBuildingsFlag21Clear, CGameData_CountBuildingsWithFlag21Clear)(world, nullptr, kTutorialPlayer, static_cast<std::uint32_t>(type));
}
// Medium, small and large residences (in that order, as the original).
std::uint32_t Residences(CGameData* world) {
    std::uint32_t count = Buildings(world, BuildingType::MediumResidence);
    count += Buildings(world, BuildingType::SmallResidence);
    count += Buildings(world, BuildingType::LargeResidence);
    return count;
}
bool WaitDone(CGameData* world) {
    return S3RE_CALL(kTutorialWaitDone, CGameData_TutorialWaitDone)(world, nullptr) != 0;
}

// Whether the goal of tutorial step `step` is reached (the checks of
// 0x53fbb0, one per step).
bool TutorialGoalReached(CLogicThread* self, std::int32_t step) {
    CGameData* world = self->world;
    switch (step) {
        case 1: case 2: case 3: case 10: case 20: case 30: case 80: case 90: case 115: case 150: case 155:
        case 170: case 180: case 200: case 210: case 250: case 360: case 370: case 380: case 510: case 530:
        case 540: case 550: case 560: case 580: case 600:
            return WaitDone(world);
        case 22: {
            // The camera moved at least 30 tiles away from the start.
            const std::uint32_t y = S3RE_CALL(kScreenCenterTileY, CGameData_ScreenCenterTileY)(world, nullptr);
            const std::uint32_t x = S3RE_CALL(kScreenCenterTileX, CGameData_ScreenCenterTileX)(self->world, nullptr);
            const auto& player = world->players[kTutorialPlayer];
            return S3RE_CALL(kTileDistance, TileDistance)(static_cast<std::uint32_t>(player.start_x), static_cast<std::uint32_t>(player.start_y), x, y) >=
                   kCameraMovedTiles;
        }
        case 40:
            return S3RE_CALL(kIsUiSelectionMode, CGameData_IsUiSelectionMode)(world, nullptr, 1) != 0;
        case 50:
            return S3RE_CALL(kIsUiSelectionParam1, CGameData_IsUiSelectionParam1)(world, nullptr, 1) != 0;
        case 55:
            return S3RE_CALL(kIsUiSelectionParam1, CGameData_IsUiSelectionParam1)(world, nullptr, 1) != 0 &&
                   S3RE_CALL(kIsUiSelectionParam2, CGameData_IsUiSelectionParam2)(self->world, nullptr, 1) != 0;
        case 60:
            return Buildings(world, BuildingType::Woodcutter) != 0;
        case 70:
            return BuildingsFlag21Clear(world, BuildingType::Woodcutter) != 0;
        case 95:
            return Buildings(world, BuildingType::Sawmill) != 0;
        case 100:
            return Buildings(world, BuildingType::Stonecutter) != 0;
        case 110:
            return Buildings(world, BuildingType::SmallTower) >= 4;
        case 120:
            return Residences(world) >= 1;
        case 130:
            return Buildings(world, BuildingType::Forester) != 0;
        case 135:
            return S3RE_CALL(kCountBuildingsWord8, CGameData_CountBuildingsWithWord8)(world, nullptr, kTutorialPlayer, static_cast<std::uint32_t>(BuildingType::SmallTower)) >= 4;
        case 140:
            return Buildings(world, BuildingType::Woodcutter) >= 2;
        case 160:
            return S3RE_CALL(kCountSettlers, CGameData_CountSettlers)(world, nullptr, kTutorialPlayer, static_cast<std::uint32_t>(SettlerType::Geologist)) >= 3;
        case 190:
            return S3RE_CALL(kCountSettlersWithJob, CGameData_CountSettlersWithJob)(world, nullptr, kTutorialPlayer, static_cast<std::uint32_t>(SettlerJob::GeologistWork)) != 0;
        case 220:
            return Buildings(world, BuildingType::CoalMine) != 0 && Buildings(self->world, BuildingType::IronMine) != 0;
        case 225:
            return Buildings(world, BuildingType::IronSmelter) != 0 &&
                   Buildings(self->world, BuildingType::Toolsmith) != 0 &&
                   Buildings(self->world, BuildingType::Weaponsmith) != 0;
        case 230:
            return Residences(world) >= 2;
        case 240:
            return BuildingsFlag21Clear(world, BuildingType::IronSmelter) != 0 &&
                   BuildingsFlag21Clear(self->world, BuildingType::Toolsmith) != 0 &&
                   BuildingsFlag21Clear(self->world, BuildingType::Weaponsmith) != 0;
        case 320:
            return Buildings(world, BuildingType::Farm) != 0;
        case 330:
            return Buildings(world, BuildingType::PigFarm) != 0;
        case 340:
            return Buildings(world, BuildingType::Slaughterhouse) != 0;
        case 350:
            return BuildingsFlag21Clear(world, BuildingType::Waterworks) != 0;
        case 355:
            return S3RE_CALL(kIsUiMode4Field298Is2, CGameData_IsUiSelectionMode4Field298Is2)(world, nullptr) != 0;
        case 390:
            return S3RE_CALL(kIsUiSelectionMode, CGameData_IsUiSelectionMode)(world, nullptr, 4) != 0 &&
                   S3RE_CALL(kIsUiField298, CGameData_IsUiField298)(self->world, nullptr, 1) != 0;
        case 400:
            return Buildings(world, BuildingType::Farm) != 0 && Buildings(self->world, BuildingType::Mill) != 0 &&
                   Buildings(self->world, BuildingType::Bakery) != 0;
        case 500:
            return Buildings(world, BuildingType::Barracks) != 0;
        case 505:
            return Residences(world) >= 3;
        case 520:
            return S3RE_CALL(kCountSettlers, CGameData_CountSettlers)(world, nullptr, kTutorialPlayer, static_cast<std::uint32_t>(SettlerType::Thief)) >= 1;
        case 570:
            return world->players[kTutorialPlayer].soldier_strength >= kStrengthGoal;
        case 590:
            return S3RE_CALL(kIsGameOutcome1, CGameData_IsGameOutcome1)(world, nullptr, 0) != 0;
        default:
            return false;
    }
}

}  // namespace

// Purpose: The tutorial's progress: goes on to the next step (and its
// text) once the player did what the current step asks.
void __fastcall CLogicThread_UpdateTutorial(CLogicThread* self, void* /*edx*/) {
    const std::int32_t step = self->world->tutorial_step;
    if (step == 0 || TutorialGoalReached(self, step)) {
        self->AdvanceTutorialStep();
    }
}

// Purpose: Shows a tutorial text in the message area: cut into lines of at
// most 75 characters at spaces, the first four lines shown.
void __fastcall CLogicThread_ShowTutorialText(CLogicThread* self, void* /*edx*/, const WString* text,
                                              std::int32_t kind) {
    self->ClearMessages();
    std::uint32_t length = text->len;
    std::int32_t line = 0;
    for (std::uint32_t pos = 0; pos < length; ++line) {
        std::uint32_t end = pos + kLineCharacters;
        if (end >= length) {
            end = length;
        } else {
            const char16_t* at = text->ptr + end - 1;
            while (*(text->ptr != nullptr ? at : g_wstringNullBuffer.get()) != kSpace) {
                --end;
                --at;
            }
        }
        if (line < kShownLines) {
            std::int32_t lineKind = line == 0 ? kind : kKindFollowLine;
            if (kind == kKindTutorial && end >= length) {
                lineKind = kKindLastLine;
            }
            WString part;
            const std::uint8_t allocator = 0;
            part.SubstrConstruct(text, pos, end - pos, &allocator);
            S3RE_CALL(kShowMessage, CLogicThread_ShowMessage)(self, nullptr, part, lineKind);
        }
        length = text->len;
        pos = end;
    }
}

// Purpose: Goes on to the next tutorial step and shows its text.
void __fastcall CLogicThread_AdvanceTutorialStep(CLogicThread* self, void* /*edx*/) {
    CGameData* world = self->world;
    std::uint32_t index = 0;
    while (g_tutorialSteps[index].step != world->tutorial_step) {
        ++index;
    }
    const TutorialStep& entry = g_tutorialSteps[index];
    world->tutorial_step = entry.next;
    self->world->StartTutorialWait();
    using TextFn = const char*(__fastcall*)(void* gfx, void* edx, std::uint32_t id, std::uint32_t language);
    const char* textChars = g_gfxData.get()->TextAddress(entry.text, kCurrentLanguage);
    String narrow;
    framework::MakeEmpty(&narrow, 0);
    if (textChars != nullptr) {
        framework::AssignThroughAssigns(&narrow, textChars, 0);
    }
    WString wide;
    const WString* widened = S3RE_CALL(kWiden, NarrowToWideString)(&wide, &narrow);
    self->ShowTutorialText(widened, entry.kind);
    DestroyWide(&wide);
    framework::EraseAndFree(&narrow);
}

}  // namespace s3re::game

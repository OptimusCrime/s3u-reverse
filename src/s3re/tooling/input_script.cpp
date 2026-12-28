// --input-script FILE (S3RE_INPUT_SCRIPT): scripted mouse and keyboard input
// in a running game, as real window messages to the game's window
// procedure (input_inject.cpp), at fixed game ticks.
//
// Called by the logic step hook (logic_thread.cpp) before each step, on the
// logic thread: every script line whose tick has come is sent then. The
// sends are synchronous, and the main window's handlers push the input
// messages on the console queue, which in a game is the logic thread's
// ui_events: so ProcessEvents 0x524fa0 handles them in this very step, and
// a run with --fast handles every line at the same tick each time. (A
// right button down ends ProcessEvents' loop; the events after it wait for
// the next step, as with a real mouse.) What the handlers do with them can
// still depend on the draw thread (the hit areas of PickHitArea are the
// draw thread's), so a check that compares traces should replay a
// recording (live commands are then dropped) or compare runs that only
// use positions where that does not matter.
//
// The file: one action per line, `#` comments, empty lines ignored:
//   TICK ACTION ARGS
// TICK is a game tick (g_gameTick), or +N: N ticks after the first tick
// the script saw (a game started from the menus or a savegame).
// Actions (P is a point: X,Y screen pixels | panel:C,R the centre of cell
// (C, R) of the sidebar's grid (g_drawOriginX/Y + g_uiCellSize * C/R) |
// minimap:C,R the same from the minimap's origin (g_minimapLeft/Top: the
// buttons left of the minimap, e.g. minimap:3,3 the players menu) |
// map:DX,DY from the centre of the map view):
//   move P          WM_MOUSEMOVE
//   click P         move, WM_LBUTTONDOWN, WM_LBUTTONUP
//   dclick P        click, then WM_LBUTTONDBLCLK and WM_LBUTTONUP
//   ldown P, lup P  one left button message (after a move to P)
//   rclick P        move, WM_RBUTTONDOWN, WM_RBUTTONUP
//   rdown P, rup P  one right button message (after a move to P)
//   drag P1 P2      move to P1, left down, moves to P2 in 4 steps (with
//                   MK_LBUTTON), left up: a box selection on the map
//   key K...        WM_KEYDOWN + WM_KEYUP for each key; K is a letter or
//                   digit, a name (enter esc tab space back delete home end
//                   left right up down f1..f12 add subtract), 0xNN, or with
//                   a prefix ctrl+ / shift+ / alt+ (the modifier's down
//                   before, up after)
//                   (alt+ sends VK_MENU as WM_KEYDOWN, not WM_SYSKEYDOWN, whose
//                   default handling would open the window menu; OnKey and
//                   OnSysKey set the same modifier bit. Note: OnKey sets bit
//                   4 for Ctrl and 2 for Alt, and ProcessEvents stores a
//                   settler group on bit 2 (kModAlt in process_events.h):
//                   the game stores groups with Alt+digit.)
//   keydown K, keyup K
//   type TEXT       WM_CHAR for each character of the rest of the line
//   note TEXT       a line in s3re.log
//   screen LABEL    syncs with the draw thread as before a mouse action, has the
//                   whole terrain drawn again, then
//                   logs the hash of the picture ("screen: LABEL ...") and with
//                   --screen-dump writes it as LABEL.bmp (screen_hash.cpp)
//   buildings       logs the local player's buildings: per type the count
//                   (finished / under construction)
//   view-building T[,T...] [N]  the camera on the N-th (default 0)
//                   finished building of the local player whose type is
//                   one of T (decimal or 0x..; tried in that order), by the
//                   game's CenterCameraOnTile 0x51b560, as Home or a
//                   notification jump does; the building becomes the target
//   view-site T[,T...] [N]  the same for a building under construction
//   click-building  a left click that selects the target building: a
//                   point whose click box (LeftUp 0x5339d1: 20 x 37
//                   pixels) holds the target's hit area (kind 100) and no
//                   settler or other building area (the click selects
//                   settlers first), searched around the hit area; logged
//                   with the point, skipped when there is none
//   view-settler T  the camera on the local player's first settler of type T
//                   (decimal or 0x..), which becomes the target
//   click-settler   the same click for the target settler
//   play-as P       the local player becomes player P (0..19) or the first active
//                   player of the race P (roman egyptian asian amazon): its panel,
//                   pictures, view and buildings (this changes what commands do)
//   reveal 0|1      the whole map shown (g_revealMap), as spell 31 does
//   view-tile X,Y   the camera on a map tile
//   view-unit T[,T...] [N]   on the N-th settler, of any player, of these types
//   view-job J[,J...] [N]    on the N-th settler, of any player, with these jobs
//   view-effect [N]          on the N-th running map effect (shots, spells, smoke)
//   view-terrain T[,T...] [N]  on the N-th place (of every 16th tile) of these terrains
//   settle          draws until the marks for good building places are worked out for every
//                   tile (MarkBuildingSite: one in 16 per frame), so that a picture, or where a click
//                   builds, doesn't depend on how many frames the time before allowed
//   make-building T [STAGE]  a building of the local player near its home, which becomes
//                   the target and is looked at: finished, or a site (1 being levelled,
//                   2 levelled, more: per cent built; showroom.cpp)
//   make-unit T [N]          N (default 1) settlers of a type near the place last looked at
//   survey          logs the players, the settler types, jobs' and terrains' counts
// Mouse actions on the map are matched against the draw thread's hit areas
// (g_hitAreas, filled while it draws a frame). Before the first mouse
// action of a tick the script syncs with the draw thread: the logic thread
// hands it the world as it is now (PrepareDrawData 0x51f110, once the draw
// thread asks for data), waits until the draw thread has taken that draw data and
// until its next frame is done (g_hitAreaReadHalf flips when a frame's hit
// areas become readable), at most 2 s. So the hit areas show this tick's
// world, not whatever frame the draw thread last finished.
// Safety: a click into the sidebar while the save/load menu (menu 7) is
// open is skipped (logged), so a script can never save a game into Save\.
// The one exception is the action `open-save-list` (coverage round
// 2026-12-14): in a single-player game, on menu 7's first page only, a
// click on its "save" button (panel cell 20,25: columns 3..37, rows
// 22..29), which only reads the slots' captions (ReadSaveSlotInfo) and
// shows page 2, the slot list (CDrawer::PanelCaption); the slot buttons
// there stay blocked like every other click in menu 7. Leave it by a key.
// Every action is logged ("input: tick T: ..."), with the UI state before
// it (open menu, special page, selected building).
// Tooling, not a reimplementation: runs in --original mode too.

#include "game/call.h"
#include "msvc6/system_c.h"
#include "system/environment_variables.h"
#include "tooling/input_script.h"

#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/world.h"
#include "log.h"
#include "system/clock.h"
#include "system/environment_variables.h"
#include "system/threads.h"
#include "tooling/input_codes.h"
#include "tooling/input_inject.h"
#include "tooling/screen_hash.h"
#include "tooling/showroom.h"


#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

namespace s3re::tooling {

namespace {

constexpr std::int32_t kMenuSaveLoad = 7;  // world ui_selection_mode of the save/load menu

struct Line {
    std::uint32_t tick = 0;
    bool relative = false;
    std::string action;
    std::vector<std::string> args;
    std::string rest;  // the text after the action (type, note)
    int number = 0;    // line number in the file
};

struct ScriptState {
    bool initialized = false;
    std::vector<Line> lines;
    std::size_t next = 0;
    bool haveBase = false;
    std::uint32_t base = 0;
    bool loggedGeometry = false;
    std::uint32_t viewX = 0;   // the tile a view- action last looked at
    std::uint32_t viewY = 0;
    std::uint32_t target = 0;  // view-building: the building click-building selects
    std::uint32_t settler = 0;  // view-settler: the settler click-settler selects
};

ScriptState g_script;  // only touched by the logic thread

std::string Trim(const std::string& s) {
    std::size_t a = 0;
    std::size_t b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::string Lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

void Load(ScriptState& s) {
    s.initialized = true;
    char path[260] = {};
    const std::uint32_t length = LauncherOption("S3RE_INPUT_SCRIPT", path, sizeof(path));
    if (length == 0 || length >= sizeof(path)) {
        return;
    }
    std::FILE* const file = system_c::OpenFile(path, "r");
    if (file == nullptr) {
        S3RE_LOG("input-script: cannot open '%s'", path);
        return;
    }
    char buffer[1024];
    int number = 0;
    while (std::fgets(buffer, sizeof(buffer), file) != nullptr) {
        ++number;
        std::string text = Trim(buffer);
        if (text.empty() || text[0] == '#') {
            continue;
        }
        Line line;
        line.number = number;
        std::size_t pos = text.find_first_of(" \t");
        const std::string tick = text.substr(0, pos);
        line.relative = !tick.empty() && tick[0] == '+';
        line.tick = static_cast<std::uint32_t>(std::strtoul(tick.c_str() + (line.relative ? 1 : 0), nullptr, 10));
        text = pos == std::string::npos ? std::string() : Trim(text.substr(pos));
        pos = text.find_first_of(" \t");
        line.action = Lower(text.substr(0, pos));
        line.rest = pos == std::string::npos ? std::string() : text.substr(pos + 1);
        std::string word;
        for (char c : line.rest + " ") {
            if (std::isspace(static_cast<unsigned char>(c))) {
                if (!word.empty()) line.args.push_back(word);
                word.clear();
            } else {
                word += c;
            }
        }
        s.lines.push_back(line);
    }
    std::fclose(file);
    S3RE_LOG("input-script: '%s', %u actions", path, static_cast<unsigned>(s.lines.size()));
}

bool ParsePair(const std::string& text, int* a, int* b) {
    const std::size_t comma = text.find(',');
    if (comma == std::string::npos) {
        return false;
    }
    *a = std::atoi(text.substr(0, comma).c_str());
    *b = std::atoi(text.substr(comma + 1).c_str());
    return true;
}

// A point of the script in screen pixels.
bool ParsePoint(const std::string& text, int* x, int* y) {
    int a = 0;
    int b = 0;
    if (text.rfind("panel:", 0) == 0) {
        if (!ParsePair(text.substr(6), &a, &b)) return false;
        const int cell = game::g_uiCellSize;
        *x = static_cast<int>(game::g_drawOriginX.get()) + a * cell + cell / 2;
        *y = static_cast<int>(game::g_drawOriginY.get()) + b * cell + cell / 2;
        return true;
    }
    if (text.rfind("minimap:", 0) == 0) {
        if (!ParsePair(text.substr(8), &a, &b)) return false;
        const int cell = game::g_uiCellSize;
        *x = static_cast<int>(game::g_minimapLeft.get()) + a * cell + cell / 2;
        *y = static_cast<int>(game::g_minimapTop.get()) + b * cell + cell / 2;
        return true;
    }
    if (text.rfind("map:", 0) == 0) {
        if (!ParsePair(text.substr(4), &a, &b)) return false;
        *x = (game::g_sidebarWidth + game::g_displayWidth) / 2 + a;
        *y = game::g_displayHeight / 2 + b;
        return true;
    }
    if (!ParsePair(text, &a, &b)) return false;
    *x = a;
    *y = b;
    return true;
}

struct Key {
    unsigned vk = 0;
    unsigned modifier = 0;  // VK_CONTROL, VK_SHIFT, VK_MENU or 0
};

bool ParseKey(const std::string& text, Key* key) {
    std::string name = Lower(text);
    key->modifier = 0;
    if (name.rfind("ctrl+", 0) == 0) {
        key->modifier = kControlKey;
        name = name.substr(5);
    } else if (name.rfind("shift+", 0) == 0) {
        key->modifier = kShiftKey;
        name = name.substr(6);
    } else if (name.rfind("alt+", 0) == 0) {
        key->modifier = kAltKey;
        name = name.substr(4);
    }
    struct Named {
        const char* name;
        unsigned vk;
    };
    static const Named kNames[] = {
        {"enter", kEnterKey}, {"esc", kEscapeKey},   {"tab", kTabKey},      {"space", kSpaceKey},
        {"back", kBackspaceKey},    {"delete", kDeleteKey}, {"home", kHomeKey},    {"end", kEndKey},
        {"left", kLeftKey},    {"right", kRightKey},   {"up", kUpKey},        {"down", kDownKey},
        {"add", kAddKey},      {"subtract", kSubtractKey}, {"shift", kShiftKey}, {"ctrl", kControlKey},
        {"alt", kAltKey},
    };
    for (const Named& n : kNames) {
        if (name == n.name) {
            key->vk = n.vk;
            return true;
        }
    }
    if (name.size() >= 2 && name[0] == 'f' && std::isdigit(static_cast<unsigned char>(name[1]))) {
        const int number = std::atoi(name.c_str() + 1);
        if (number >= 1 && number <= 12) {
            key->vk = kF1Key + static_cast<unsigned>(number - 1);
            return true;
        }
    }
    if (name.rfind("0x", 0) == 0) {
        key->vk = static_cast<unsigned>(std::strtoul(name.c_str() + 2, nullptr, 16));
        return key->vk != 0;
    }
    if (name.size() == 1 && std::isalnum(static_cast<unsigned char>(name[0]))) {
        key->vk = static_cast<unsigned>(std::toupper(static_cast<unsigned char>(name[0])));
        return true;
    }
    return false;
}

void PressKey(const Key& key) {
    if (key.modifier != 0) InjectKey(key.modifier, true);
    InjectKey(key.vk, true);
    InjectKey(key.vk, false);
    if (key.modifier != 0) InjectKey(key.modifier, false);
}

bool InSidebar(int x) {
    return x < game::g_sidebarWidth;
}

void LogGeometry() {
    S3RE_LOG("input-script: display %dx%d, sidebar %d, cell %d, draw origin %u,%u, minimap bottom %d",
             game::g_displayWidth.get(), game::g_displayHeight.get(), game::g_sidebarWidth.get(),
             game::g_uiCellSize.get(), game::g_drawOriginX.get(), game::g_drawOriginY.get(),
             game::g_minimapBottom.get());
}

S3RE_CODE_CONSTANT std::uintptr_t kPrepareDrawData = S3RE_CODE(0x0051f110, CLogicThread_PrepareDrawData);  // CLogicThread::PrepareDrawData(bool force)
constexpr std::uint32_t kSyncTimeoutMs = 2000;
#ifdef S3RE_PORTABLE
// As long as Windows' pause of 1 ms, which lasts until its next clock tick. How many frames are prepared
// between two actions depends on it (with a shorter one the waits below end before the draw
// thread is done and has asked for the next), and on their number the marks for good building
// places (MarkBuildingSite: some tiles per frame) and so where a click places a building.
constexpr std::uint32_t kSyncPauseMs = 15;
#else
constexpr std::uint32_t kSyncPauseMs = 1;
#endif

void SyncDrawThread(game::CLogicThread* thread) {
    using PrepareFn = void(__fastcall*)(game::CLogicThread* self, void* edx, std::uint32_t force);
    auto* const slot = static_cast<void* volatile*>(thread->draw_slot);
    const std::uint32_t start = MillisecondsSinceStart();
    // Only when the draw thread asks for data (force = 0), as in the game:
    // data published over data that was not drawn yet would lose what is in
    // one frame only (the panel's redraw flag and values, the tooltip's text
    // number), which the game never does.
    const auto* const before = thread->draw_data;
    while (thread->draw_data == before && MillisecondsSinceStart() - start < kSyncTimeoutMs) {
        reinterpret_cast<PrepareFn>(kPrepareDrawData)(thread, nullptr, 0);
        if (thread->draw_data == before) {
            PauseThread(kSyncPauseMs);
        }
    }
#ifdef S3RE_PORTABLE
    // (What was the logic thread's is now in the slot; read from there, it could be the draw
    // thread's old data already, which nobody takes.)
    const void* const published = before;
#else
    // (As it was when the kept runs of the original were made: a change here, which also runs in
    // --original mode, needs a new S3RE_ORIGINAL_TOOLING_VERSION and all of them again.)
    void* const published = slot != nullptr ? *slot : nullptr;
#endif
    while (slot != nullptr && *slot == published && MillisecondsSinceStart() - start < kSyncTimeoutMs) {
        PauseThread(kSyncPauseMs);
    }
    const bool taken = slot != nullptr && *slot != published;
    const std::int32_t half = game::g_hitAreaReadHalf;
    while (taken && game::g_hitAreaReadHalf == half && MillisecondsSinceStart() - start < kSyncTimeoutMs) {
        PauseThread(kSyncPauseMs);
    }
    const bool drawn = taken && game::g_hitAreaReadHalf != half;
    if (!drawn) {
        S3RE_LOG("input-script: sync with the draw thread timed out (draw data %s)", taken ? "taken" : "not taken");
    }
}

void Bad(const Line& line, const char* why) {
    S3RE_LOG("input-script: line %d (%s): %s; skipped", line.number, line.action.c_str(), why);
}

// ---- buildings: view-building, view-site, click-building, buildings

constexpr std::uint32_t kBuildingSlots = 4000;          // CGameData::buildings
S3RE_CODE_CONSTANT std::uintptr_t kCenterCameraOnTile = S3RE_CODE(0x0051b560, CGameData_CenterCameraOnTile);  // CGameData, thiscall (x, y) ret 8
constexpr std::uint16_t kHitBuilding = 100;             // HitArea::kind of a building

bool OwnBuilding(const game::CGameData* world, std::uint32_t n) {
    const game::layout::Building& b = world->buildings[n];
    return b.owner != 0xff && b.owner == static_cast<std::uint32_t>(world->local_player);
}

void LogBuildings(const game::CGameData* world) {
    int finished[256] = {};
    int sites[256] = {};
    for (std::uint32_t n = 1; n < kBuildingSlots; ++n) {
        if (!OwnBuilding(world, n)) continue;
        const game::layout::Building& b = world->buildings[n];
        (b.buildup == 0 ? finished : sites)[game::Value(b.art)]++;
    }
    std::string text;
    for (int type = 0; type < 256; ++type) {
        if (finished[type] == 0 && sites[type] == 0) continue;
        char item[48];
        std::snprintf(item, sizeof(item), " 0x%02x:%d/%d", type, finished[type], sites[type]);
        text += item;
    }
    S3RE_LOG("input-script: buildings of player %d (type:finished/sites):%s", world->local_player, text.c_str());
}

// view-building / view-site: the camera on the building, which becomes the target.
void ViewBuilding(game::CGameData* world, const Line& line, bool site) {
    if (line.args.empty()) {
        Bad(line, "expected building types");
        return;
    }
    const int wanted = line.args.size() > 1 ? std::atoi(line.args[1].c_str()) : 0;
    std::string list = line.args[0];
    std::size_t start = 0;
    while (start <= list.size()) {
        const std::size_t comma = list.find(',', start);
        const std::string item = list.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        const auto type = static_cast<std::uint32_t>(std::strtoul(item.c_str(), nullptr, 0));
        int seen = 0;
        for (std::uint32_t n = 1; n < kBuildingSlots; ++n) {
            if (!OwnBuilding(world, n)) continue;
            const game::layout::Building& b = world->buildings[n];
            if (game::Value(b.art) != type || (b.buildup != 0) != site || seen++ != wanted) continue;
            using CenterFn = void(__fastcall*)(game::CGameData*, void*, std::int32_t, std::int32_t);
            reinterpret_cast<CenterFn>(kCenterCameraOnTile)(world, nullptr, b.x, b.y);
            g_script.target = n;
            g_script.viewX = b.x;
            g_script.viewY = b.y;
            S3RE_LOG("input-script: view building %u (type 0x%02x, %s) at %u,%u; camera %d,%d", n, type,
                     site ? "site" : "finished", b.x, b.y, world->camera_x, world->camera_y);
            return;
        }
        if (comma == std::string::npos) break;
        start = comma + 1;
    }
    g_script.target = 0;
    S3RE_LOG("input-script: line %d: no %s building of the types %s (#%d)", line.number, site ? "site" : "finished",
             list.c_str(), wanted);
}

// ---- any player's: play-as, view-tile, view-unit, view-job, view-effect, view-terrain, survey

constexpr const char* kRaceNames[] = {"roman", "egyptian", "asian", "amazon"};
constexpr std::uint32_t kPlayerSlots = 20;
constexpr std::uint32_t kSurveyStep = 16;  // tiles between the places view-terrain looks at

void CenterOn(game::CGameData* world, std::uint32_t x, std::uint32_t y, const Line& line, std::uint32_t what) {
    using CenterFn = void(__fastcall*)(game::CGameData*, void*, std::int32_t, std::int32_t);
    reinterpret_cast<CenterFn>(kCenterCameraOnTile)(world, nullptr, static_cast<std::int32_t>(x),
                                                    static_cast<std::int32_t>(y));
    g_script.viewX = x;
    g_script.viewY = y;
    S3RE_LOG("input-script: %s %s: %u at %u,%u; camera %d,%d", line.action.c_str(), line.rest.c_str(), what, x, y,
             world->camera_x, world->camera_y);
}

// Whether `value` is in the list "1,2,0x30".
bool InList(const std::string& list, std::uint32_t value) {
    std::size_t start = 0;
    while (start < list.size()) {
        if (std::strtoul(list.c_str() + start, nullptr, 0) == value) return true;
        const std::size_t comma = list.find(',', start);
        if (comma == std::string::npos) return false;
        start = comma + 1;
    }
    return false;
}

void PlayAs(game::CGameData* world, const Line& line) {
    const std::string wanted = line.args.empty() ? std::string() : Lower(line.args[0]);
    std::uint32_t player = kPlayerSlots;
    if (!wanted.empty() && std::isdigit(static_cast<unsigned char>(wanted[0]))) {
        player = static_cast<std::uint32_t>(std::strtoul(wanted.c_str(), nullptr, 10));
    } else {
        for (std::uint32_t n = kPlayerSlots; n-- > 0;) {
            const game::layout::Player& p = world->players[n];
            const std::uint32_t race = static_cast<std::uint32_t>(p.race);  // -1: no race
            if (p.active != 0 && race < game::kRaces && wanted == kRaceNames[race]) player = n;
        }
    }
    if (player >= kPlayerSlots || world->players[player].active == 0) {
        Bad(line, "no such player");
        return;
    }
    world->local_player = static_cast<std::int32_t>(player);
    S3RE_LOG("input-script: the local player is now %u", player);
}

// view-unit, view-job, view-effect, view-terrain: the N-th that matches.
void ViewAny(game::CGameData* world, const Line& line) {
    const bool effects = line.action == "view-effect";
    const std::size_t numberAt = effects ? 0 : 1;
    if (line.args.size() < numberAt) {
        Bad(line, "expected a list");
        return;
    }
    int skip = line.args.size() > numberAt ? std::atoi(line.args[numberAt].c_str()) : 0;
    if (effects) {
        const std::int32_t used = world->map_effects.slots_used;
        for (std::int32_t n = 1; n <= used && n < 5000; ++n) {
            const game::layout::MapEffect& effect = world->map_effects.records[n];
            if (effect.start_tick == 0 || skip-- > 0) continue;
            CenterOn(world, effect.end_tile_x, effect.end_tile_y, line, effect.graphic);
            return;
        }
    } else if (line.action == "view-terrain") {
        for (std::uint32_t x = kSurveyStep; x < world->map_size; x += kSurveyStep) {
            for (std::uint32_t y = kSurveyStep; y < world->map_size; y += kSurveyStep) {
                const std::uint32_t terrain = world->tiles[x][y].terrain;
                if (!InList(line.args[0], terrain) || skip-- > 0) continue;
                CenterOn(world, x, y, line, terrain);
                return;
            }
        }
    } else {
        for (std::uint32_t n = 1; n < std::size(world->settlers); ++n) {
            const game::layout::Settler& settler = world->settlers[n];
            const std::uint32_t value =
                line.action == "view-job" ? game::Value(settler.job) : game::Value(settler.art);
            if (settler.owner >= kPlayerSlots || !InList(line.args[0], value) || skip-- > 0) continue;
            CenterOn(world, settler.x, settler.y, line, n);
            return;
        }
    }
    S3RE_LOG("input-script: line %d: nothing for %s %s", line.number, line.action.c_str(), line.rest.c_str());
}

template <typename Counts>
void LogCounts(const char* what, const Counts& counts) {
    std::string text;
    for (std::size_t n = 0; n < std::size(counts); ++n) {
        if (counts[n] != 0) text += " " + std::to_string(n) + ":" + std::to_string(counts[n]);
    }
    S3RE_LOG("input-script: %s:%s", what, text.c_str());
}

void Survey(const game::CGameData* world) {
    for (std::uint32_t n = 0; n < kPlayerSlots; ++n) {
        const game::layout::Player& p = world->players[n];
        if (p.active == 0) continue;
        S3RE_LOG("input-script: player %u: race %d, team %d, start %d,%d%s", n, game::Value(p.race), p.team,
                 p.start_x, p.start_y, static_cast<std::int32_t>(n) == world->local_player ? ", local" : "");
    }
    std::uint32_t types[256] = {};
    std::uint32_t jobs[512] = {};
    std::uint32_t terrains[256] = {};
    for (std::uint32_t n = 1; n < std::size(world->settlers); ++n) {
        const game::layout::Settler& settler = world->settlers[n];
        if (settler.owner >= kPlayerSlots) continue;
        ++types[game::Value(settler.art)];
        ++jobs[static_cast<std::uint32_t>(settler.job) % 512];
    }
    for (std::uint32_t x = kSurveyStep; x < world->map_size; x += kSurveyStep) {
        for (std::uint32_t y = kSurveyStep; y < world->map_size; y += kSurveyStep) {
            ++terrains[world->tiles[x][y].terrain];
        }
    }
    LogCounts("settler types", types);
    LogCounts("jobs", jobs);
    LogCounts("terrains", terrains);
}

bool InClickBox(const game::HitArea& area, int px, int py) {
    // LeftUp's box for a click (0x5339d1) away from the screen edges.
    return area.x >= px - 10 && area.x <= px + 10 && area.y >= py - 5 && area.y <= py + 32;
}

bool Selectable(std::uint16_t kind) {
    return (kind >= 1 && kind <= 29) || kind == 40 || kind == 50 || kind == 51 || kind == kHitBuilding;
}

// view-settler: the camera on the player's first settler of a type.
void ViewSettler(game::CGameData* world, const Line& line) {
    const auto type = static_cast<std::uint32_t>(line.args.empty() ? 0 : std::strtoul(line.args[0].c_str(), nullptr, 0));
    g_script.settler = 0;
    for (std::uint32_t n = 1; n <= world->settler_high_water; ++n) {
        const game::layout::Settler& settler = world->settlers[n];
        if (settler.owner != static_cast<std::uint32_t>(world->local_player) || game::Value(settler.art) != type) {
            continue;
        }
        using CenterFn = void(__fastcall*)(game::CGameData*, void*, std::int32_t, std::int32_t);
        reinterpret_cast<CenterFn>(kCenterCameraOnTile)(world, nullptr, settler.x, settler.y);
        g_script.settler = n;
        S3RE_LOG("input-script: view settler %u (type %u) at %u,%u", n, type, settler.x, settler.y);
        return;
    }
    S3RE_LOG("input-script: line %d: no settler of type %u", line.number, type);
}

// click-building / click-settler: a click point that selects the target.
bool FindTargetClick(const char* what, std::uint32_t number, int* x, int* y) {
    const bool building = std::strcmp(what, "building") == 0;
    const std::int32_t half = game::g_hitAreaReadHalf;
    const std::int32_t count = game::g_hitAreaReadCount;
    const game::HitArea* areas = game::g_hitAreas.get();
    auto at = [&](std::int32_t k) -> const game::HitArea& { return areas[half + 2 * k]; };
    for (std::int32_t k = 0; k < count; ++k) {
        const game::HitArea& target = at(k);
        if (!Selectable(target.kind) || (target.kind == kHitBuilding) != building || target.value1 != number) continue;
        // Nearest points first: the hit area's own point, then rings around it.
        for (int ring = 0; ring <= 32; ++ring) {
            for (int dy = -ring; dy <= ring; ++dy) {
                for (int dx = -ring; dx <= ring; ++dx) {
                    if (std::abs(dx) != ring && std::abs(dy) != ring) continue;
                    const int px = target.x + dx;
                    const int py = target.y + dy;
                    if (px < game::g_sidebarWidth + 10 || px >= game::g_displayWidth - 10 || py < 5 ||
                        py >= game::g_displayHeight - 32 || !InClickBox(target, px, py)) {
                        continue;
                    }
                    bool clean = true;
                    for (std::int32_t j = 0; j < count && clean; ++j) {
                        if (j != k && Selectable(at(j).kind) && InClickBox(at(j), px, py)) clean = false;
                    }
                    if (clean) {
                        *x = px;
                        *y = py;
                        return true;
                    }
                }
            }
        }
        S3RE_LOG("input-script: %s %u: hit area at %d,%d, but no click point without other objects", what, number,
                 target.x, target.y);
        return false;
    }
    S3RE_LOG("input-script: %s %u has no hit area (%d areas)", what, number, count);
    return false;
}

void Perform(game::CLogicThread* thread, const Line& line) {
    game::CGameData* world = thread->world;
    const std::int32_t menu = world != nullptr ? world->ui_selection_mode : -1;
    S3RE_LOG("input: tick %lu: %s %s (menu %d, special %d, building %d, mouse %d,%d)",
             static_cast<unsigned long>(game::g_gameTick), line.action.c_str(), line.rest.c_str(), menu,
             world != nullptr ? world->ui_special_menu : -1, game::g_selectedBuilding.get(), thread->mouse_x,
             thread->mouse_y);
    const std::string& a = line.action;
    int x = 0;
    int y = 0;
    auto point = [&](std::size_t index) {
        if (index >= line.args.size() || !ParsePoint(line.args[index], &x, &y)) {
            Bad(line, "expected a point");
            return false;
        }
        if (InSidebar(x) && menu == kMenuSaveLoad &&
            (a == "click" || a == "dclick" || a == "ldown" || a == "lup")) {
            Bad(line, "a click into the sidebar while the save/load menu is open (never saves)");
            return false;
        }
        return true;
    };
    if (a == "note") {
        return;
    }
    if (a == "settle") {
        constexpr int kFramesPerRound = 16;  // of draw_call_counter, which starts at 0 with new marks
        for (int k = 0; k <= kFramesPerRound; ++k) {
            SyncDrawThread(thread);
        }
        return;
    }
    if (a == "screen") {
        // All of the terrain drawn anew first. When only a part is, the original takes
        // some transitions between three terrains from the triangle it drew before
        // (landscape_render.cpp, PairChoice), so the picture depends on how many frames
        // were drawn while the view moved.
        if (world != nullptr) {
            constexpr std::int32_t kCameraNotDrawn = 10000000;  // the game's own value for it
            world->camera_drawn_x = kCameraNotDrawn;
            world->camera_drawn_y = kCameraNotDrawn;
            // The side panel's numbers are those of the frame that last drew it, one of
            // the first two after a multiple of 32 ticks (CopyTeamsAndPanelRedraw): of
            // which tick depends on the drawing speed too. So it is drawn again as well.
            world->refresh_ui = 1;
            SyncDrawThread(thread);
        }
        // The frame's picture is finished a little after its hit areas; the
        // draw thread then waits for new draw data, which only this (the
        // logic) thread makes.
        constexpr std::uint32_t kFrameEndMs = 150;
        PauseThread(kFrameEndMs);
        LogGameScreen(line.args.empty() ? "game" : line.args[0].c_str());
        return;
    }
    if (a == "open-save-list") {
        using IsMultiplayerFn = std::uint32_t(__fastcall*)(void* settings, void* edx);
        S3RE_CODE_CONSTANT std::uintptr_t kIsMultiplayer = S3RE_CODE(0x004318d0, GameSettings_IsMultiplayer);  // GameSettings::IsMultiplayer (AL)
        const bool multiplayer = (reinterpret_cast<IsMultiplayerFn>(kIsMultiplayer)(
                                      reinterpret_cast<void*>(game::g_gameSettings.address()), nullptr) &
                                  0xff) != 0;
        if (world == nullptr || menu != kMenuSaveLoad || world->ui_special_menu != 0 || multiplayer) {
            Bad(line, "open-save-list needs a single-player game with menu 7's first page open");
            return;
        }
        if (!ParsePoint("panel:20,25", &x, &y)) return;
        InjectMouse(kMouseMoveMessage, 0, x, y);
        InjectMouse(kLeftDownMessage, kLeftHeld, x, y);
        InjectMouse(kLeftUpMessage, 0, x, y);
        return;
    }
    if (a == "buildings") {
        if (world != nullptr) LogBuildings(world);
        return;
    }
    if (a == "view-building" || a == "view-site") {
        if (world != nullptr) ViewBuilding(world, line, a == "view-site");
        return;
    }
    if (world != nullptr && a == "play-as") {
        PlayAs(world, line);
        return;
    }
    if (world != nullptr && (a == "make-building" || a == "make-unit")) {
        const auto number = [&](std::size_t index, std::uint32_t otherwise) {
            return index < line.args.size()
                       ? static_cast<std::uint32_t>(std::strtoul(line.args[index].c_str(), nullptr, 0))
                       : otherwise;
        };
        if (a == "make-unit") {
            S3RE_LOG("input-script: made %u settlers of type %u",
                     MakeUnits(world, number(0, 0), number(1, 1), g_script.viewX, g_script.viewY), number(0, 0));
            return;
        }
        g_script.target = MakeBuilding(world, number(0, 0), number(1, 0));
        if (g_script.target == 0) {
            Bad(line, "no place for the building");
            return;
        }
        const game::layout::Building& building = world->buildings[g_script.target];
        CenterOn(world, building.x, building.y, line, g_script.target);
        return;
    }
    if (world != nullptr && a == "survey") {
        Survey(world);
        return;
    }
    if (a == "reveal") {
        game::g_revealMap = line.args.empty() || line.args[0] != "0" ? 1 : 0;
        return;
    }
    if (world != nullptr && a == "view-tile") {
        if (line.args.empty() || !ParsePair(line.args[0], &x, &y)) {
            Bad(line, "expected X,Y");
            return;
        }
        CenterOn(world, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), line, 0);
        return;
    }
    if (world != nullptr && (a == "view-unit" || a == "view-job" || a == "view-effect" || a == "view-terrain")) {
        ViewAny(world, line);
        return;
    }
    if (a == "view-settler") {
        if (world != nullptr) ViewSettler(world, line);
        return;
    }
    if (a == "click-building" || a == "click-settler") {
        const char* const what = a == "click-building" ? "building" : "settler";
        const std::uint32_t target = a == "click-building" ? g_script.target : g_script.settler;
        if (target == 0) {
            Bad(line, "no target (view-building, view-settler)");
            return;
        }
        if (!FindTargetClick(what, target, &x, &y)) {
            return;
        }
        S3RE_LOG("input-script: click %s %u at %d,%d", what, target, x, y);
        InjectMouse(kMouseMoveMessage, 0, x, y);
        InjectMouse(kLeftDownMessage, kLeftHeld, x, y);
        InjectMouse(kLeftUpMessage, 0, x, y);
        return;
    }
    if (a == "move") {
        if (point(0)) InjectMouse(kMouseMoveMessage, 0, x, y);
    } else if (a == "click" || a == "dclick") {
        if (!point(0)) return;
        InjectMouse(kMouseMoveMessage, 0, x, y);
        InjectMouse(kLeftDownMessage, kLeftHeld, x, y);
        InjectMouse(kLeftUpMessage, 0, x, y);
        if (a == "dclick") {
            InjectMouse(kLeftDoubleMessage, kLeftHeld, x, y);
            InjectMouse(kLeftUpMessage, 0, x, y);
        }
    } else if (a == "ldown" || a == "lup" || a == "rdown" || a == "rup") {
        if (!point(0)) return;
        InjectMouse(kMouseMoveMessage, 0, x, y);
        const unsigned message = a == "ldown"   ? kLeftDownMessage
                                 : a == "lup"   ? kLeftUpMessage
                                 : a == "rdown" ? kRightDownMessage
                                                : kRightUpMessage;
        const std::uint32_t keys = a == "ldown" ? kLeftHeld : a == "rdown" ? kRightHeld : 0;
        InjectMouse(message, keys, x, y);
    } else if (a == "rclick") {
        if (!point(0)) return;
        InjectMouse(kMouseMoveMessage, 0, x, y);
        InjectMouse(kRightDownMessage, kRightHeld, x, y);
        InjectMouse(kRightUpMessage, 0, x, y);
    } else if (a == "drag") {
        if (!point(0)) return;
        const int x1 = x;
        const int y1 = y;
        if (!point(1)) return;
        InjectMouse(kMouseMoveMessage, 0, x1, y1);
        InjectMouse(kLeftDownMessage, kLeftHeld, x1, y1);
        for (int i = 1; i <= 4; ++i) {
            InjectMouse(kMouseMoveMessage, kLeftHeld, x1 + (x - x1) * i / 4, y1 + (y - y1) * i / 4);
        }
        InjectMouse(kLeftUpMessage, 0, x, y);
    } else if (a == "key" || a == "keydown" || a == "keyup") {
        if (line.args.empty()) {
            Bad(line, "expected a key");
            return;
        }
        for (const std::string& name : line.args) {
            Key key;
            if (!ParseKey(name, &key)) {
                Bad(line, "unknown key");
                return;
            }
            if (a == "key") {
                PressKey(key);
            } else {
                InjectKey(key.vk, a == "keydown");
            }
        }
    } else if (a == "msg") {
        // msg MESSAGE WPARAM LPARAM (numbers, 0x for hex): any window message
        // to the game window, e.g. the non-client mouse messages or
        // WM_SYSKEYDOWN that no other action sends.
        if (line.args.size() != 3) {
            Bad(line, "expected MESSAGE WPARAM LPARAM");
            return;
        }
        InjectMessage(static_cast<unsigned>(std::strtoul(line.args[0].c_str(), nullptr, 0)),
                      static_cast<std::uintptr_t>(std::strtoul(line.args[1].c_str(), nullptr, 0)),
                      static_cast<std::intptr_t>(std::strtoul(line.args[2].c_str(), nullptr, 0)));
    } else if (a == "type") {
        for (char c : line.rest) {
            InjectChar(static_cast<unsigned char>(c));
        }
    } else {
        Bad(line, "unknown action");
    }
}

}  // namespace

void InjectScriptedInput(game::CLogicThread* self) {
    ScriptState& s = g_script;
    if (!s.initialized) {
        Load(s);
    }
    if (s.next >= s.lines.size() || self == nullptr || self->world == nullptr) {
        return;
    }
    const std::uint32_t tick = game::g_gameTick;
    if (!s.haveBase) {
        s.haveBase = true;
        s.base = tick;
        S3RE_LOG("input-script: first tick %lu", static_cast<unsigned long>(tick));
    }
    bool synced = false;
    while (s.next < s.lines.size()) {
        const Line& line = s.lines[s.next];
        const std::uint32_t due = line.relative ? s.base + line.tick : line.tick;
        if (tick < due) {
            break;
        }
        if (!s.loggedGeometry) {
            s.loggedGeometry = true;
            LogGeometry();
        }
        ++s.next;
        const bool mouse = line.action != "note" && line.action != "type" && line.action.rfind("key", 0) != 0 &&
                           line.action != "buildings" && line.action.rfind("view-", 0) != 0 &&
                           line.action != "play-as" && line.action != "reveal" && line.action != "survey" &&
                           line.action.rfind("make-", 0) != 0;
        if (mouse && !synced) {
            synced = true;
            SyncDrawThread(self);
        }
        Perform(self, line);
    }
    if (s.next == s.lines.size()) {
        S3RE_LOG("input-script: done at tick %lu", static_cast<unsigned long>(tick));
        ++s.next;  // log once
    }
}

}  // namespace s3re::tooling

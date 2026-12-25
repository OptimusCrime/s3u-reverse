// Tests of CLogicThread::PrepareDrawData (prepare_draw_data.cpp).
//
// One buffer holds the world, the thread behind it and the draw buffer
// behind that; it is filled with random bytes and then made consistent the
// way the emulator spec's presets do (tools/emutest/specs/logic.py,
// pdd_world): a small map with the view over it, settlers 0..48 whose
// chains end, buildings 1..24 on the map, areas 0..8, small map offsets,
// the local player 0..19; every string empty (the string code itself is
// covered by the emulator spec). The original runs on the buffer, its
// result is saved, the buffer is restored and ours runs. Stubs (CalleeStubs,
// results from their arguments): TakeDrawRequest, PublishDrawData,
// MapEffects::CollectVisible, CheckBuildingSite and the three settler
// counts; DebugLog calls are recorded. 1 case in 5 starts without a draw
// buffer (operator new hands out the random block behind the draw buffer,
// DrawData::DrawData runs on it). The globals PrepareDrawData uses are set per
// case and restored. Compared: EAX, the whole buffer, g_lastDrawnTick, the
// stub calls (the effect buffer's address relative to the draw buffer),
// the DebugLog calls.

#include "game/debug_log.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/settlers/settler_groups.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/world_buffer.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using PrepareDrawDataTestFn = std::uint32_t(__fastcall*)(CLogicThread* self, void* edx, std::uint32_t force);
void __fastcall CLogicThread_PrepareDrawData(CLogicThread* self, void*, std::uint32_t force);
extern decltype(&CLogicThread_PrepareDrawData) Original_CLogicThread_PrepareDrawData;

namespace {

constexpr std::size_t kThreadOffset = (sizeof(CGameData) + 0xfff) & ~static_cast<std::size_t>(0xfff);
constexpr std::size_t kDrawOffset = kThreadOffset + 0x1000;
constexpr std::size_t kDrawBytes = sizeof(DrawDataView);
constexpr std::size_t kNewOffset = (kDrawOffset + kDrawBytes + 0xfff) & ~static_cast<std::size_t>(0xfff);
constexpr std::size_t kBufferBytes = (kNewOffset + kDrawBytes + 0xfff) & ~static_cast<std::size_t>(0xfff);
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
constexpr std::uint32_t kSettlers = 49;
constexpr std::uint32_t kBuildings = 24;

constexpr std::uintptr_t kTakeDrawRequest = 0x0051f0b0;
constexpr std::uintptr_t kPublishDrawData = 0x0051f0e0;
constexpr std::uintptr_t kCollectVisible = 0x00544390;
constexpr std::uintptr_t kCheckBuildingSite = 0x004d99e0;
constexpr std::uintptr_t kCountClass0 = 0x0050e750;
constexpr std::uintptr_t kCountOfType = 0x0050e820;
constexpr std::uintptr_t kCountListNear = 0x0050e8f0;

// operator new while a test runs: the block behind the draw buffer (random
// bytes, the same for both runs) for the draw data, null otherwise (nothing
// else allocates: every string is empty).
std::uint8_t* g_newBlock = nullptr;
void* __cdecl FakeNew(std::uint32_t size) {
    return size == kDrawBytes ? g_newBlock : nullptr;
}

// A stub's result from its arguments (the same calls give the same results).
std::uint32_t Mix(const std::uint32_t* args, int count, std::uint32_t salt) {
    std::uint32_t h = 0x9e3779b9u ^ salt;
    for (int i = 0; i < count; ++i) {
        h = (h ^ args[i]) * 0x01000193u;
        h ^= h >> 15;
    }
    return h;
}

template <typename T>
T Pick(test::Rng& rng, std::initializer_list<T> values) {
    return *(values.begin() + rng.Below(static_cast<std::uint32_t>(values.size())));
}

// The globals PrepareDrawData reads (and g_lastDrawnTick, which it
// writes), saved by the constructor and restored by the destructor.
struct SavedGlobals {
    std::uint32_t config74 = g_config->dwords74[0];
    std::uint32_t tick = g_gameTick;
    std::uint32_t lastDrawn = g_lastDrawnTick;
    std::uint32_t startState = g_logicStartState;
    std::uint32_t width = g_screenWidth;
    std::uint32_t height = g_screenHeight;
    std::uint8_t buildCosts = g_showBuildCosts;
    std::int32_t dword80 = g_configDword80;
    std::int32_t group = g_currentSettlerGroup;
    std::int32_t selected = g_selectedBuilding;
    SettlerGroups groups = g_settlerGroups;
    ~SavedGlobals() {
        g_config->dwords74[0] = config74;
        g_gameTick = tick;
        g_lastDrawnTick = lastDrawn;
        g_logicStartState = startState;
        g_screenWidth = width;
        g_screenHeight = height;
        g_showBuildCosts = buildCosts;
        g_configDword80 = dword80;
        g_currentSettlerGroup = group;
        g_selectedBuilding = selected;
        g_settlerGroups = groups;
    }
};

struct CaseGlobals {
    std::uint32_t config74, tick, lastDrawn, startState, width, height;
    std::uint8_t buildCosts;
    std::int32_t dword80, group, selected;
    SettlerGroups groups;
    void Apply() const {
        g_config->dwords74[0] = config74;
        g_gameTick = tick;
        g_lastDrawnTick = lastDrawn;
        g_logicStartState = startState;
        g_screenWidth = width;
        g_screenHeight = height;
        g_showBuildCosts = buildCosts;
        g_configDword80 = dword80;
        g_currentSettlerGroup = group;
        g_selectedBuilding = selected;
        g_settlerGroups = groups;
    }
};

void ClearString(void* string) {
    std::memset(string, 0, 16);
}

// Makes the random buffer consistent (see the file comment).
void SetUpCase(test::Rng& rng, std::uint8_t* buffer, CaseGlobals& g, bool withDrawBuffer) {
    CGameData* world = reinterpret_cast<CGameData*>(buffer);
    CLogicThread* thread = reinterpret_cast<CLogicThread*>(buffer + kThreadOffset);
    DrawDataView* draw = reinterpret_cast<DrawDataView*>(buffer + kDrawOffset);
    // Strings: all empty.
    for (auto& slot : thread->save_slot_captions) {
        for (auto& caption : slot) {
            ClearString(&caption);
        }
    }
    ClearString(&thread->chat_text);
    for (MessageLine& line : thread->messages) {
        ClearString(&line.text);
    }
    for (auto& slot : draw->panel_captions) {
        for (auto& caption : slot) {
            ClearString(&caption);
        }
    }
    ClearString(&draw->message_header.text);
    for (MessageLine& line : draw->messages) {
        ClearString(&line.text);
    }
    thread->world = world;
    thread->draw_data = withDrawBuffer ? draw : nullptr;
    thread->published_panel_values = rng.Below(100);
    thread->chart_shown = Pick<std::uint32_t>(rng, {0, 0, 1, rng.Next32()});
    // The view.
    g.width = rng.Below(100);
    g.height = rng.Below(60);
    const std::int32_t rows = (static_cast<std::int32_t>(g.height) + 255) / 9 + 11;
    const std::int32_t columns = (static_cast<std::int32_t>(g.width) + 23) / 16 + 10;
    const std::int32_t ms = Pick<std::int32_t>(rng, {8, 12, 16, 20, 24, 32, 40, 64});
    std::int32_t originRow = rng.Range(-30, ms);
    std::int32_t originColumn = rng.Range(-20, ms);
    if (ms > 16 && rng.Chance(3, 5)) {
        const std::int32_t cx = rng.Range(8, ms - 9);
        const std::int32_t cy = rng.Range(8, ms - 9);
        originRow = cy - rows / 2;
        originColumn = cx - rows / 4 - columns / 2;
    }
    world->camera_y = 200 + 9 * originRow + rng.Range(0, 8);
    world->camera_x = 208 + 16 * (originColumn + (ms - originRow) / 2) + rng.Range(0, 15);
    world->map_size = static_cast<std::uint32_t>(ms);
    const std::int32_t local = static_cast<std::int32_t>(rng.Below(20));
    world->local_player = local;
    // The UI state.
    const std::int32_t menu = Pick<std::int32_t>(rng, {1, 1, 2, 2, 3, 3, 4, 4, 4, 5, 5, 6, 7, 7, 11, 11, 0});
    world->ui_selection_mode = menu;
    world->ui_special_menu = static_cast<std::int32_t>(menu == 4 ? rng.Below(20) : menu == 7 ? Pick<std::uint32_t>(rng, {0, 2, 2})
                                                                                 : rng.Below(10));
    world->ui_selection_param1 = static_cast<std::int32_t>(rng.Below(5));
    world->ui_selection_param2 = static_cast<std::int32_t>(rng.Below(3));
    world->ui_2d290[0] = static_cast<std::int32_t>(rng.Below(5));
    world->ui_2d2a0 = static_cast<std::int32_t>(rng.Below(5));
    world->refresh_ui = rng.Chance(3, 4) ? 1 : 0;
    world->draw_flag_2d280 = rng.Chance(1, 3) ? 1 : 0;
    world->chart_selection = static_cast<std::int32_t>(rng.Below(40));
    world->ui_feedback_count = rng.Below(13);
    for (std::int32_t k = 0; k < 6; ++k) {
        world->ui_2d2a4[3 + k] = static_cast<std::int32_t>(rng.Below(50));
    }
    if (rng.Chance(1, 3)) {
        world->last_search_x = static_cast<std::int32_t>(rng.Below(static_cast<std::uint32_t>(ms)));
        world->last_search_y = static_cast<std::int32_t>(rng.Below(static_cast<std::uint32_t>(ms)));
    }
    // The map offsets.
    for (std::int32_t k = 0; k < 100; ++k) {
        layout::MapOffset& offset = world->offsets[k];
        const std::int32_t reach = k / 6 + 1;
        offset.dx = rng.Range(-reach, reach);
        offset.dy = rng.Range(-reach, reach);
        offset.distance = k == 0 ? Pick<std::int32_t>(rng, {0, 0, 0, 6, 9}) : k / 6;
    }
    // Players.
    for (layout::Player& player : world->players) {
        player.active = Pick<std::int32_t>(rng, {0, 1, 1});
        player.team = static_cast<std::int32_t>(rng.Below(4));
        player.chat_recipient = Pick<std::int32_t>(rng, {0, 0, 1, 1, 5});
    }
    layout::Player& me = world->players[local];
    me.race = static_cast<Race>(rng.Below(5));
    me.promotion_cost = Pick<std::int32_t>(rng, {-1, 1, 100, static_cast<std::int32_t>(rng.Range(1, 1000))});
    me.mana_total = static_cast<std::int32_t>(rng.Below(2000));
    for (std::int32_t& level : me.soldier_levels) {
        level = static_cast<std::int32_t>(rng.Below(3));
    }
    // Settlers 0..48.
    for (std::uint32_t s = 0; s < kSettlers; ++s) {
        layout::Settler& settler = world->settlers[s];
        settler.owner = static_cast<std::uint8_t>(rng.Chance(1, 2) ? local : rng.Below(21) == 20 ? 0xff : rng.Below(20));
        settler.art = static_cast<SettlerType>(Pick<std::uint8_t>(
            rng, {0, 1, 2, 3, 5, 8, 15, 22, 23, 30, 32, 35, 36, 39, 40, 41, 43, 44, static_cast<std::uint8_t>(rng.Below(48))}));
        const std::uint16_t job = Pick<std::uint16_t>(rng, {0x145, 0xae, static_cast<std::uint16_t>(rng.Next32())});
        settler.job = static_cast<SettlerJob>(job);
        settler.next = static_cast<std::uint16_t>(s == 0 || rng.Chance(1, 6) ? 0 : rng.Chance(1, 2) ? s - 1 : rng.Below(s));
        settler.slot = Pick<std::uint8_t>(rng, {0, 1, 2, 5, 8});
    }
    world->settler_high_water = rng.Below(60);
    // Buildings 1..24.
    for (std::uint32_t b = 1; b <= kBuildings; ++b) {
        layout::Building& building = world->buildings[b];
        building.owner = static_cast<std::uint8_t>(rng.Chance(3, 4) ? local : rng.Below(21) == 20 ? 0xff : rng.Below(20));
        building.x = static_cast<std::uint16_t>(rng.Below(static_cast<std::uint32_t>(ms)));
        building.y = static_cast<std::uint16_t>(rng.Below(static_cast<std::uint32_t>(ms)));
        building.door_x = static_cast<std::uint16_t>(rng.Below(static_cast<std::uint32_t>(ms)));
        building.door_y = static_cast<std::uint16_t>(rng.Below(static_cast<std::uint32_t>(ms)));
        building.art = Truncated<BuildingType>(Pick<std::uint8_t>(rng, {15, 16, 18, 7, 8, 9, 29, 37, 56, 19, 23, 49, 31, 47, 48, 2}));
        building.garrison = static_cast<std::uint16_t>(rng.Chance(1, 4) ? 0 : rng.Range(1, kSettlers - 1));
        building.buildup = rng.Chance(3, 5) ? 0 : static_cast<std::uint8_t>(rng.Below(256));
        building.levelling_slot = static_cast<std::uint16_t>(rng.Below(40));
        building.trade = static_cast<std::uint16_t>(rng.Below(1000));
    }
    world->building_high_water = rng.Below(kBuildings + 1);
    // Areas 0..8.
    for (std::uint32_t a = 0; a <= 8; ++a) {
        world->areas[a].player = static_cast<std::uint8_t>(rng.Chance(2, 3) ? local : rng.Below(20));
        world->areas[a].settlers_by_type[0] = static_cast<std::uint16_t>(rng.Below(kSettlers));
    }
    // The tiles of the map.
    for (std::int32_t x = 0; x < ms; ++x) {
        for (std::int32_t y = 0; y < ms; ++y) {
            layout::Tile& tile = world->tiles[x][y];
            tile.settler = static_cast<std::uint16_t>(rng.Chance(3, 4) ? 0 : rng.Range(1, kSettlers - 1));
            tile.object_number = static_cast<std::uint16_t>((tile.flags & layout::kTileHasBuilding) != 0
                                                                ? rng.Range(1, kBuildings)
                                                                : rng.Chance(1, 2) ? 0 : rng.Next32());
            tile.area = static_cast<std::uint16_t>(rng.Below(9));
        }
    }
    // The globals.
    g.config74 = Pick<std::uint32_t>(rng, {0, 1, 2, 3, rng.Below(64)});
    g.tick = rng.Next32();
    g.lastDrawn = Pick<std::uint32_t>(rng, {g.tick, g.tick ^ rng.Below(32), rng.Next32()});
    g.startState = rng.Next32();
    g.buildCosts = static_cast<std::uint8_t>(rng.Below(2));
    g.dword80 = static_cast<std::int32_t>(rng.Below(2));
    g.group = static_cast<std::int32_t>(rng.Below(10));
    g.selected = static_cast<std::int32_t>(rng.Below(kBuildings + 1));
    for (std::size_t group = 0; group < SettlerGroups::kGroups; ++group) {
        g.groups.counts[group] = static_cast<std::uint16_t>(rng.Below(12));
        for (std::size_t k = 0; k < SettlerGroups::kWords; ++k) {
            g.groups.lists[group][k] = static_cast<std::uint16_t>(rng.Below(kSettlers));
        }
    }
}

struct Outcome {
    std::uint32_t eax = 0;
    std::uint32_t lastDrawn = 0;
    std::vector<std::uint8_t> bytes;
    std::vector<test::StubCall> calls;
    std::vector<DebugLogCall> logs;
};

Outcome Run(PrepareDrawDataTestFn function, std::uint8_t* buffer, const std::vector<std::uint8_t>& initial,
            const CaseGlobals& globals, std::uint32_t force, std::uint32_t request) {
    std::memcpy(buffer, initial.data(), initial.size());
    globals.Apply();
    CGameData* world = reinterpret_cast<CGameData*>(buffer);
    CLogicThread* thread = reinterpret_cast<CLogicThread*>(buffer + kThreadOffset);
    Outcome out;
    test::CalleeStubs stubs;
    stubs.SetWorld(world);
    stubs.Install<0, kTakeDrawRequest>([request](CGameData*, std::uint32_t, const std::uint32_t*) { return request; });
    stubs.Install<0, kPublishDrawData>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x5eedu; });
    stubs.Install<8, kCollectVisible>([](CGameData*, std::uint32_t, const std::uint32_t* a) {
        return Mix(a + 1, 5, 1) % 101;
    });
    stubs.Install<5, kCheckBuildingSite>([](CGameData*, std::uint32_t, const std::uint32_t* a) {
        static constexpr std::uint32_t kMarks[8] = {0, 0, 1, 5, 16, 17, 0x20, 0xff};
        const std::uint32_t h = Mix(a, 5, 2);
        return (h & 0xffffff00u) | kMarks[h % 8];
    });
    stubs.Install<1, kCountClass0>([](CGameData*, std::uint32_t, const std::uint32_t* a) { return Mix(a, 1, 3) % 40; });
    stubs.Install<2, kCountOfType>([](CGameData*, std::uint32_t, const std::uint32_t* a) { return Mix(a, 2, 4) % 60; });
    stubs.Install<5, kCountListNear>([](CGameData*, std::uint32_t, const std::uint32_t* a) { return Mix(a, 5, 5) % 20; });
    g_newBlock = buffer + kNewOffset;
    test::ScopedJump fakeNew{kOperatorNew, reinterpret_cast<const void*>(&FakeNew)};
    DebugLogRecorder logs;
    out.eax = function(thread, nullptr, force);
    out.lastDrawn = g_lastDrawnTick;
    out.calls = stubs.Take();
    out.logs = logs.Take();
    out.bytes.assign(buffer, buffer + initial.size());
    return out;
}

void ComparePrepare(test::Context& ctx, PrepareDrawDataTestFn candidate, int cases) {
    test::WorldBuffer buffer(kBufferBytes);
    SavedGlobals saved;
    std::vector<std::uint8_t> initial(kBufferBytes);
    for (int i = 0; i < cases; ++i) {
        ctx.rng().Fill(buffer.data(), kBufferBytes);
        CaseGlobals globals{};
        const bool withDrawBuffer = !ctx.rng().Chance(1, 5);
        SetUpCase(ctx.rng(), buffer.data(), globals, withDrawBuffer);
        std::memcpy(initial.data(), buffer.data(), kBufferBytes);
        const std::uint32_t force = Pick<std::uint32_t>(ctx.rng(), {0, 0, 1, 0x100, 0x101});
        const std::uint32_t request = ctx.rng().Chance(1, 6) ? 0 : 1 + ctx.rng().Below(3);
        const Outcome expected =
            Run(test::AnyFunction(Original_CLogicThread_PrepareDrawData), buffer.data(), initial, globals, force, request);
        const Outcome actual = Run(candidate, buffer.data(), initial, globals, force, request);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same &= S3RE_EXPECT_EQ(expected.lastDrawn, actual.lastDrawn);
        same &= S3RE_EXPECT_MEM_EQ(expected.bytes.data(), actual.bytes.data(), kBufferBytes);
        same &= S3RE_EXPECT(expected.calls == actual.calls);
        same &= S3RE_EXPECT(expected.logs == actual.logs);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (menu %d, special %d, calls %u / %u)", i,
                     reinterpret_cast<CGameData*>(initial.data())->ui_selection_mode,
                     reinterpret_cast<CGameData*>(initial.data())->ui_special_menu,
                     static_cast<unsigned>(expected.calls.size()), static_cast<unsigned>(actual.calls.size()));
            return;
        }
    }
}

// Wrong: the tooltip is cleared to 0 instead of -1.
std::uint32_t __fastcall WrongPrepareDrawData(CLogicThread* self, void* edx, std::uint32_t force) {
    const std::uint32_t tooltip = self->tooltip;
    const std::uint32_t eax = (CLogicThread_PrepareDrawData(self, edx, force), 0u);
    if (self->tooltip != tooltip) {
        self->tooltip = 0;
    }
    return eax;
}

}  // namespace

S3RE_TEST(CLogicThread_PrepareDrawData_MatchesOriginal) {
    ComparePrepare(ctx, test::AnyFunction(&CLogicThread_PrepareDrawData), 60);
}

S3RE_TEST(CLogicThread_PrepareDrawData_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    ComparePrepare(probe, &WrongPrepareDrawData, 10);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game

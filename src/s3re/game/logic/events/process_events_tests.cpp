// Differential tests of CLogicThread::ProcessEvents (0x00524fa0): the
// original (through its trampoline) and ours run on two identical
// world-sized buffers. Each buffer holds the world and, after it at the
// same offsets on both sides, the CLogicThread, the input queue (+0x3c0)
// and the logic -> network queue (+0x3c4) with their rings; the game's own
// MessageQueue::Pop / Push run on them. The callees that draw, load, touch
// the sound or reach much of the world are recording stubs (compared); the
// small UI helpers, PushUiFeedback, NextSearchGeneration, TileDistance and
// GoodsPriorityPosition run. The S3.EXE globals the function changes are
// saved before the original runs, restored before ours, and compared.
//
// The cases: 1..4 events of every type (keys, clicks on the panel with each
// menu open, the minimap and the map, the drag selection, the right click,
// mouse moves, drags), or the hover event. Left out (the emulator spec
// covers them): the paths that build texts (chat, the campaign cheat, the
// allied-tile message, which pass stack or heap addresses to ShowMessage),
// the save/load menu (7) and the multiplayer chat.

#include "game/logic/events/process_events.h"

#include "game/debug_log.h"
#include "game/globals.h"
#include "game/settlers/settler_groups.h"
#include "hooks.h"
#include "msvc6/wstring.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/world_buffer.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace s3re::game {

using ProcessEventsFn = void(__fastcall*)(CLogicThread* self, void* edx);
extern ProcessEventsFn Original_CLogicThread_ProcessEvents;
void __fastcall CLogicThread_ProcessEvents(CLogicThread* self, void*);

namespace events {

namespace {

constexpr std::size_t kThreadOffset = (sizeof(CGameData) + 0xfff) & ~static_cast<std::size_t>(0xfff);
constexpr std::size_t kThreadBytes = 0x1000;
constexpr std::size_t kEventsOffset = kThreadOffset + kThreadBytes;
constexpr std::size_t kToNetOffset = kEventsOffset + 0x40;
constexpr std::size_t kRingDwords = 1024;
constexpr std::size_t kEventRingOffset = kEventsOffset + 0x100;
constexpr std::size_t kNetRingOffset = kEventRingOffset + kRingDwords * 4;
constexpr std::size_t kBufferBytes = kNetRingOffset + kRingDwords * 4;

constexpr std::uint32_t kMapSize = 128;
constexpr std::uint32_t kSettlers = 60;
constexpr std::uint32_t kBuildings = 12;

// The S3.EXE globals the function reads and writes (saved, set per case,
// compared).
const std::pair<std::uintptr_t, std::size_t> kGlobalRegions[] = {
    // settler groups and their changed flags
    {g_settlerGroupChanged.address(), g_hitAreas.address() - g_settlerGroupChanged.address()},
    {g_hitAreas.address(), 10 * 80},  // the first hit areas
    // UI globals (drag start .. campaign mission: selection, cheat, step countdown)
    {g_dragStartY.address(), g_campaignMission.address() + 4 - g_dragStartY.address()},
    // layout, minimap modes, game outcome
    {g_displayMode.address(), g_gameOutcome.address() + 4 - g_displayMode.address()},
    {g_showBuildCosts.address(), 0x10},  // build costs, victory protection, world update
    {g_scrollSpeed.address(), 4},
    {g_optionRecord.address(), 2},  // -record / -play
};

struct SharedQueueObjects {
    CRITICAL_SECTION lock;
    struct {
        std::uint32_t pad[2];
        HANDLE handle;  // +8, signalled by Push
    } event;
    SharedQueueObjects() {
        InitializeCriticalSection(&lock);
        event.pad[0] = event.pad[1] = 0;
        event.handle = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    }
};
SharedQueueObjects& Shared() {
    static SharedQueueObjects objects;
    return objects;
}

CLogicThread* ThreadOf(CGameData* world) {
    return reinterpret_cast<CLogicThread*>(reinterpret_cast<std::uint8_t*>(world) + kThreadOffset);  // raw-ok: the bench's objects after the world
}
std::uint8_t* At(CGameData* world, std::size_t offset) {
    return reinterpret_cast<std::uint8_t*>(world) + offset;  // raw-ok: the bench's objects after the world
}

void InitQueue(MessageQueue* queue, std::uint32_t* ring, std::uint32_t count) {
    std::memset(queue, 0, sizeof(MessageQueue));
    static void* const kVtable[4] = {nullptr, nullptr, nullptr, nullptr};
    queue->vtable = kVtable;
    queue->buffer = ring;
    queue->capacity = static_cast<std::uint32_t>(kRingDwords);
    queue->write = count;
    queue->count = static_cast<std::int32_t>(count);
    queue->event = &Shared().event;
    queue->lock = &Shared().lock;
}

// One case: the events, the thread and world fields, the globals.
struct Case {
    std::vector<std::uint32_t> events;
    std::uint32_t idle = 0;
    std::int32_t mouseX = 0;
    std::int32_t mouseY = 0;
    std::uint8_t multiplayer = 0;
    std::vector<std::uint8_t> globals;  // the bytes of kGlobalRegions, concatenated
};

std::vector<std::uint8_t> SaveGlobals() {
    std::vector<std::uint8_t> bytes;
    for (const auto& region : kGlobalRegions) {
        const auto* p = reinterpret_cast<const std::uint8_t*>(region.first);
        bytes.insert(bytes.end(), p, p + region.second);
    }
    return bytes;
}
void RestoreGlobals(const std::vector<std::uint8_t>& bytes) {
    std::size_t at = 0;
    for (const auto& region : kGlobalRegions) {
        std::memcpy(reinterpret_cast<void*>(region.first), bytes.data() + at, region.second);
        at += region.second;
    }
}

template <typename T>
void SetGlobal(std::uintptr_t address, T value) {
    std::memcpy(reinterpret_cast<void*>(address), &value, sizeof(T));
}

std::uint32_t Pick(test::Rng& rng, std::initializer_list<std::uint32_t> values) {
    const std::uint32_t i = rng.Below(static_cast<std::uint32_t>(values.size()));
    return *(values.begin() + i);
}

std::vector<std::uint32_t> MakeEvent(test::Rng& rng, std::uint8_t type, std::int32_t sidebar) {
    std::uint8_t data[20];
    for (auto& b : data) {
        b = static_cast<std::uint8_t>(rng.Next32());
    }
    data[0] = type;
    data[1] = static_cast<std::uint8_t>(Pick(rng, {0, 0, 1, 2, 4, 6}));
    if (type == Value(UiEventType::KeyDown)) {
        // Keys without texts (no Enter, no cheat F8).
        data[4] = static_cast<std::uint8_t>(Pick(rng, {9, 0x1b, 0x20, 0x24, 0x25, 0x26, 0x27, 0x28, 0x31, 0x32, 0x35,
                                                       0x39, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x49, 0x4a,
                                                       0x4b, 0x4f, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57,
                                                       0x58, 0x59, 0x5a, 0x6b, 0x6d, 0x74, 0x75, 0x76, 0x7b,
                                                       rng.Next32() & 0xff}));
    }
    if (type == Value(UiEventType::Music)) {
        data[2] = static_cast<std::uint8_t>(rng.Below(2));
    }
    if (type == Value(UiEventType::MouseMove) || type == Value(UiEventType::RightUp)) {
        const std::uint32_t x = rng.Chance(1, 2) ? rng.Below(static_cast<std::uint32_t>(sidebar))
                                                 : static_cast<std::uint32_t>(sidebar) + rng.Below(600);
        const std::uint32_t y = rng.Below(600);
        std::memcpy(data + 8, &x, 2);
        std::memcpy(data + 10, &y, 2);
    }
    if (type == Value(UiEventType::RightDrag)) {
        const auto dx = static_cast<std::uint16_t>(static_cast<std::int16_t>(rng.Below(41)) - 20);
        const auto dy = static_cast<std::uint16_t>(static_cast<std::int16_t>(rng.Below(41)) - 20);
        std::memcpy(data + 8, &dx, 2);
        std::memcpy(data + 10, &dy, 2);
    }
    std::vector<std::uint32_t> dwords(5);
    std::memcpy(dwords.data(), data, 20);
    return dwords;
}

// The world fields of a case (the same on both sides).
void PrepareWorld(test::Rng& rng, CGameData* w, std::uint32_t seed) {
    test::Rng r(seed);
    w->map_size = kMapSize;
    w->local_player = static_cast<std::int32_t>(r.Below(4));
    w->ui_selection_mode = static_cast<std::int32_t>(Pick(r, {0, 1, 2, 3, 4, 5, 6, 8, 11}));
    w->ui_selection_param1 = static_cast<std::int32_t>(r.Below(5));
    w->ui_selection_param2 = static_cast<std::int32_t>(r.Below(3));
    w->ui_2d290[0] = static_cast<std::int32_t>(r.Below(5));
    w->ui_2d2a0 = static_cast<std::int32_t>(r.Below(5));
    w->ui_special_menu = static_cast<std::int32_t>(Pick(r, {0, 1, 2, 3, 6, 9, 13, 14, 16, 17}));
    w->ui_2d29c = static_cast<std::int32_t>(r.Below(4));
    w->ui_cursor_mode = static_cast<std::int32_t>(r.Below(60));
    w->last_search_x = static_cast<std::int32_t>(20 + r.Below(80));
    w->last_search_y = static_cast<std::int32_t>(20 + r.Below(80));
    w->command_attempts = static_cast<std::int32_t>(r.Below(100));
    w->ui_feedback_count = r.Below(10);
    w->objectives_enabled = static_cast<std::uint8_t>(r.Below(2));
    w->search_generation = static_cast<std::uint8_t>(1 + r.Below(199));
    for (std::uint32_t list = 0; list < 4; ++list) {
        w->notifications[list][0].type = static_cast<std::int32_t>(r.Below(2));
    }
    for (auto& player : w->players) {
        player.active = static_cast<std::int32_t>(r.Below(2));
        player.race = static_cast<std::int32_t>(r.Below(4));
        player.team = static_cast<std::int32_t>(r.Below(3));
        player.mana = static_cast<std::int32_t>(r.Below(80));
        for (auto& cost : player.spell_mana) {
            cost = static_cast<std::int32_t>(r.Below(40));
        }
    }
    for (std::uint32_t n = 0; n <= kSettlers; ++n) {
        layout::Settler& s = w->settlers[n];
        s.owner = static_cast<std::uint8_t>(r.Chance(4, 5) ? w->local_player : r.Below(4));
        s.art = static_cast<std::uint8_t>(Pick(r, {0x24, 0x17, 1, 2, 5, 10, 11, 20, r.Below(0x30)}));
        s.health = static_cast<std::uint8_t>(r.Below(3));
        s.x = static_cast<std::uint16_t>(20 + r.Below(80));
        s.y = static_cast<std::uint16_t>(20 + r.Below(80));
    }
    for (std::uint32_t n = 0; n <= kBuildings; ++n) {
        layout::Building& b = w->buildings[n];
        b.owner = static_cast<std::uint8_t>(r.Chance(4, 5) ? w->local_player : r.Below(4));
        b.x = static_cast<std::uint16_t>(20 + r.Below(80));
        b.y = static_cast<std::uint16_t>(20 + r.Below(80));
        b.door_x = static_cast<std::uint16_t>(20 + r.Below(80));
        b.door_y = static_cast<std::uint16_t>(20 + r.Below(80));
        b.art = static_cast<std::uint8_t>(Pick(r, {1, 2, 3, 5, 0x0e, 0x1f, 0x20, 0x21, 0x22, 0x24, 0x33, r.Below(60)}));
        b.buildup = static_cast<std::uint8_t>(r.Chance(1, 5));
    }
    for (std::uint32_t x = 0; x < kMapSize; ++x) {
        for (std::uint32_t y = 0; y < kMapSize; ++y) {
            layout::Tile& t = w->tiles[x][y];
            t.area = static_cast<std::uint16_t>(r.Below(2));
            t.owner = static_cast<std::uint8_t>(Pick(r, {static_cast<std::uint32_t>(w->local_player), 0xff, r.Below(4)}));
            t.settler = static_cast<std::uint16_t>(r.Chance(1, 4) ? 1 + r.Below(kSettlers) : 0);
        }
    }
    for (std::uint32_t k = 0; k < 3000; ++k) {
        layout::MapOffset& o = w->offsets[k];
        o.dx = static_cast<std::int32_t>(r.Below(7)) - 3;
        o.dy = static_cast<std::int32_t>(r.Below(7)) - 3;
        o.distance = static_cast<std::int32_t>(k / 8);
    }
    (void)rng;
}

void PrepareGlobals(test::Rng& r) {
    const std::uint32_t mode = r.Below(3);
    constexpr std::int32_t kLayouts[3][8] = {{640, 480, 136, 128, 5, 10, 142, 3},
                                             {800, 600, 176, 128, 8, 5, 170, 4},
                                             {1024, 768, 216, 128, 6, 8, 224, 5}};
    const std::int32_t* l = kLayouts[mode];
    SetGlobal<std::int32_t>(g_displayMode.address(), static_cast<std::int32_t>(mode + 1));
    SetGlobal<std::int32_t>(g_displayWidth.address(), l[0]);
    SetGlobal<std::int32_t>(g_displayHeight.address(), l[1]);
    SetGlobal<std::int32_t>(g_sidebarWidth.address(), l[2]);
    SetGlobal<std::int32_t>(g_minimapWidth.address(), l[3]);
    SetGlobal<std::int32_t>(g_minimapLeft.address(), l[4]);
    SetGlobal<std::int32_t>(g_minimapTop.address(), l[5]);
    SetGlobal<std::int32_t>(g_minimapBottom.address(), l[6]);
    SetGlobal<std::int32_t>(g_uiCellSize.address(), l[7]);
    SetGlobal<std::uint32_t>(g_drawOriginX.address(), r.Below(4));
    SetGlobal<std::uint32_t>(g_drawOriginY.address(), static_cast<std::uint32_t>(l[6]) + r.Below(8));
    SetGlobal<std::int32_t>(g_minimapMode.address(), static_cast<std::int32_t>(r.Below(3)));
    SetGlobal<std::int32_t>(g_minimapShowBuildings.address(), static_cast<std::int32_t>(r.Below(2)));
    SetGlobal<std::int32_t>(g_minimapShowSettlers.address(), static_cast<std::int32_t>(r.Below(3)));
    SetGlobal<std::int32_t>(g_gameOutcome.address(), static_cast<std::int32_t>(Pick(r, {0xffffffff, 0, 1, 2})));
    SetGlobal<std::int32_t>(g_placeOneBuilding.address(), static_cast<std::int32_t>(r.Below(2)));
    SetGlobal<std::uint8_t>(g_worldUpdateDisabled.address(), static_cast<std::uint8_t>(r.Chance(1, 8)));
    SetGlobal<std::uint8_t>(g_optionRecord.address(), static_cast<std::uint8_t>(r.Chance(1, 10)));
    SetGlobal<std::uint8_t>(g_optionPlay.address(), static_cast<std::uint8_t>(r.Chance(1, 20)));
    SetGlobal<std::int32_t>(g_scrollSpeed.address(), static_cast<std::int32_t>(Pick(r, {4, 8, 16, 40})));
    SetGlobal<std::int32_t>(g_scrollMode.address(), static_cast<std::int32_t>(r.Below(2)));
    SetGlobal<std::int32_t>(g_cheatMode.address(), 0);  // no cheat input (texts)
    SetGlobal<std::int32_t>(g_cheatKeys.address(), static_cast<std::int32_t>(r.Below(6)));
    SetGlobal<std::int32_t>(g_campaignMission.address(), static_cast<std::int32_t>(Pick(r, {0, 0, 3, 0x44, 0x45, 99})));
    SetGlobal<std::int32_t>(g_dragSelecting.address(), static_cast<std::int32_t>(r.Below(2)));
    const std::uint32_t startX = r.Below(1024);
    const std::uint32_t startY = r.Below(768);
    SetGlobal<std::uint32_t>(g_dragStartX.address(), startX);
    SetGlobal<std::uint32_t>(g_dragStartY.address(), startY);
    SetGlobal<std::uint32_t>(g_lastMouseX.address(), r.Chance(1, 2) ? startX + r.Below(5) : r.Below(1024));
    SetGlobal<std::uint32_t>(g_lastMouseY.address(), r.Chance(1, 2) ? startY + r.Below(5) : r.Below(768));
    SetGlobal<std::int32_t>(g_rightDownTime.address(), static_cast<std::int32_t>(r.Below(100)));
    SetGlobal<std::int32_t>(g_selectedBuilding.address(), static_cast<std::int32_t>(r.Below(kBuildings + 1)));
    SetGlobal<std::int32_t>(g_currentSettlerGroup.address(), static_cast<std::int32_t>(Pick(r, {0xffffffff, 0, 1, 2, 9})));
    SettlerGroups& groups = g_settlerGroups;
    for (std::size_t g = 0; g < SettlerGroups::kGroups; ++g) {
        const std::uint32_t count = Pick(r, {0, 1, 1, 2, 5, 6, 21, r.Below(8)});
        groups.counts[g] = static_cast<std::uint16_t>(count);
        for (std::size_t i = 0; i < SettlerGroups::kWords; ++i) {
            groups.lists[g][i] = static_cast<std::uint16_t>(1 + r.Below(kSettlers));
        }
        g_settlerGroupChanged.get()[g] = static_cast<std::int32_t>(r.Below(2));
    }
    // The hit areas of the read half, most near the drag start.
    const std::uint32_t half = r.Below(2);
    const std::uint32_t count = Pick(r, {0, 1, 3, 8, 20});
    g_hitAreaReadHalf = static_cast<std::int32_t>(half);
    g_hitAreaReadCount = static_cast<std::int32_t>(count);
    for (std::uint32_t k = 0; k < count; ++k) {
        HitArea& a = g_hitAreas.get()[half + 2 * k];
        a.kind = static_cast<std::uint16_t>(Pick(r, {1, 5, 9, 0x0a, 0x0b, 0x14, 0x15, 0x1d, 0x28, 0x32, 0x33, 100, 100}));
        a.x = static_cast<std::int16_t>(startX + r.Below(25) - 12);
        a.y = static_cast<std::int16_t>(startY + r.Below(40) - 6);
        a.value1 = static_cast<std::uint16_t>(a.kind == 100 ? 1 + r.Below(kBuildings) : 1 + r.Below(kSettlers));
    }
}

void PrepareThread(CGameData* w, const Case& c) {
    CLogicThread* thread = ThreadOf(w);
    std::memset(thread, 0, kThreadBytes);
    thread->world = w;
    thread->ui_events = reinterpret_cast<MessageQueue*>(At(w, kEventsOffset));
    thread->toNet = reinterpret_cast<MessageQueue*>(At(w, kToNetOffset));
    thread->idle_steps = c.idle;
    thread->mouse_x = c.mouseX;
    thread->mouse_y = c.mouseY;
    thread->volume = -500;
    thread->area_in_view = 1;
    thread->message_count = 20;  // ShowMessage runs (verified) on the empty lines
    auto* eventRing = reinterpret_cast<std::uint32_t*>(At(w, kEventRingOffset));
    auto* netRing = reinterpret_cast<std::uint32_t*>(At(w, kNetRingOffset));
    std::memset(eventRing, 0, kRingDwords * 4);
    std::memset(netRing, 0, kRingDwords * 4);
    std::memcpy(eventRing, c.events.data(), c.events.size() * 4);
    InitQueue(thread->ui_events, eventRing, static_cast<std::uint32_t>(c.events.size()));
    InitQueue(thread->toNet, netRing, 0);
}

// Stubs of the callees (recorded); the effects give results.
void InstallStubs(test::CalleeStubs& stubs, const std::uint8_t* multiplayer) {
    stubs.Install<0, callee::kClearSelection>();
    stubs.Install<2, callee::kPickHitArea>();
    stubs.Install<2, callee::kTileAtScreenPoint>();
    stubs.Install<2, callee::kCenterCameraOnTile>();
    stubs.Install<0, callee::kClampCamera>();
    stubs.Install<0, callee::kCenterCameraOnLocalPlayer>();
    stubs.Install<0, callee::kBuildMinimap>();
    stubs.Install<1, callee::kGoToNotification>();
    stubs.Install<0, callee::kFinishGame>();
    stubs.Install<0, callee::kPlayNextMusicTrack>();
    stubs.Install<1, callee::kChatInputChar>();
    stubs.Install<1, callee::kChatInputKey>([](CGameData*, std::uint32_t, const std::uint32_t* a) { return a[0] & 1; });
    stubs.Install<1, callee::kStoreSettlerGroup>();
    stubs.Install<1, callee::kSelectSettlerGroup>();
    stubs.Install<2, callee::kRemoveSettlerFromGroups>();
    stubs.Install<1, callee::kUpdateGroupMenu>();
    stubs.Install<2, callee::kSelectSettlersOfType>();
    stubs.Install<5, callee::kCheckBuildingSite>(
        [](CGameData*, std::uint32_t, const std::uint32_t* a) { return (a[0] + a[1] + a[2]) % 3; });
    stubs.Install<1, callee::kSettlerStartHealth>([](CGameData*, std::uint32_t, const std::uint32_t* a) { return a[0] % 3; });
    stubs.Install<1, callee::kDrawBuildingRouteOverlay>();
    stubs.Install<1, callee::kDrawWorkAreaOverlay>();
    stubs.Install<0, callee::kIsMultiplayer>([multiplayer](CGameData*, std::uint32_t, const std::uint32_t*) {
        return static_cast<std::uint32_t>(*multiplayer);
    });
    stubs.Install<3, 0x0060f480>();  // Win32::CMessagedThread::PostThreadMessage
    stubs.Install<2, callee::kSaveGameToSlot>();
    stubs.Install<1, 0x0049ded0>();  // the display mode setter (F1..F3)
    // CountMilitaryBuildings(out int[20]): the local player has one or two.
    stubs.Install<1, callee::kCountMilitaryBuildings>([](CGameData* w, std::uint32_t, const std::uint32_t* a) {
        auto* counts = reinterpret_cast<std::int32_t*>(static_cast<std::uintptr_t>(a[0]));
        for (int p = 0; p < 20; ++p) {
            counts[p] = 0;
        }
        counts[w->local_player] = 1 + (w->command_attempts & 1);
        return 0u;
    });
    stubs.Install<2, callee::kTextAddress>([](CGameData*, std::uint32_t, const std::uint32_t*) {
        static const char kText[] = "text";
        return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(kText));
    });
}

struct Outcome {
    std::vector<test::StubCall> calls;
    std::vector<DebugLogCall> logs;
    std::vector<std::uint8_t> globals;
};

// Zeroes the stack below the caller, so that the original's uninitialized
// frame locals (the command bytes it never writes, see FrameLocals) read 0
// as ours do.
__declspec(noinline) void ClearStackBelow() {
    volatile std::uint8_t area[0x8000];
    for (std::size_t i = 0; i < sizeof(area); ++i) {
        area[i] = 0;
    }
}

Outcome RunSide(test::CalleeStubs& stubs, CGameData* world, ProcessEventsFn function) {
    stubs.SetWorld(world);
    Outcome out;
    {
        DebugLogRecorder recorder;
        ClearStackBelow();
        function(ThreadOf(world), nullptr);
        out.logs = recorder.Take();
    }
    out.calls = stubs.Take();
    for (test::StubCall& call : out.calls) {
        // ECX outside the buffer (g_gameSettings, g_config): recorded absolute.
        const std::uint32_t absolute = call.self + static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world));
        if (call.self >= kBufferBytes) {
            call.self = absolute;
        }
        // Arguments pointing into the stack (out arrays) differ between the sides.
        const auto* tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
        for (std::uint32_t& arg : call.args) {
            if (arg >= reinterpret_cast<std::uintptr_t>(tib->StackLimit) &&
                arg < reinterpret_cast<std::uintptr_t>(tib->StackBase)) {
                arg = 0;
            }
        }
    }
    out.globals = SaveGlobals();
    return out;
}

// The thread without its pointers, the queues without theirs, both rings.
bool SameObjects(test::Context& ctx, test::WorldPair& worlds, int i) {
    bool same = worlds.Same(ctx, kThreadOffset, offsetof(CLogicThread, world)) &&
                worlds.Same(ctx, kThreadOffset + offsetof(CLogicThread, unk3a4),
                            offsetof(CLogicThread, ui_events) - offsetof(CLogicThread, unk3a4)) &&
                worlds.Same(ctx, kThreadOffset + offsetof(CLogicThread, fromNet),
                            offsetof(CLogicThread, messages) - offsetof(CLogicThread, fromNet)) &&
                worlds.Same(ctx, kThreadOffset + offsetof(CLogicThread, message_count),
                            kThreadBytes - offsetof(CLogicThread, message_count));
    // The message lines: their texts' heap pointers differ between the
    // sides; the lengths and the other fields are compared.
    for (std::size_t line = 0; same && line < 20; ++line) {
        const std::size_t at = kThreadOffset + offsetof(CLogicThread, messages) + line * sizeof(MessageLine);
        same = worlds.Same(ctx, at + 8, sizeof(MessageLine) - 8);
    }
    for (const std::size_t queue : {kEventsOffset, kToNetOffset}) {
        same = same && worlds.Same(ctx, queue + offsetof(MessageQueue, capacity),
                                   sizeof(MessageQueue) - offsetof(MessageQueue, capacity));
    }
    same = same && worlds.Same(ctx, kEventRingOffset, 2 * kRingDwords * 4);
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "  case %d: thread, queues or rings differ", i);
    }
    return same;
}

void CompareProcessEvents(test::Context& ctx, ProcessEventsFn candidate, int cases) {
    test::WorldPair worlds(ctx, kBufferBytes);
    test::Rng& rng = ctx.rng();
    std::uint8_t multiplayer = 0;
    test::CalleeStubs stubs;
    InstallStubs(stubs, &multiplayer);
    const std::vector<std::uint8_t> saved = SaveGlobals();
    for (int i = 0; i < cases; ++i) {
        const std::uint32_t worldSeed = rng.Next32();
        worlds.Both([&](CGameData* w) { PrepareWorld(rng, w, worldSeed); });
        PrepareGlobals(rng);
        const std::int32_t sidebar = g_sidebarWidth;
        Case c;
        multiplayer = 0;
        if (rng.Chance(1, 6)) {
            c.idle = 9;  // the hover event, after the queue
        } else {
            c.idle = Pick(rng, {0, 3, 10, 11});
        }
        static constexpr std::uint8_t kTypes[] = {0x10, 0x10, 0x10, 0x11, 0x12, 0x12, 0x13, 0x15, 0x15,
                                                  0x16, 0x16, 0x17, 0x01, 0x01, 0x01, 0x03, 0x20, 0x00};
        const std::uint32_t count = rng.Below(5);
        for (std::uint32_t k = 0; k < count; ++k) {
            const std::vector<std::uint32_t> e = MakeEvent(rng, kTypes[rng.Below(sizeof(kTypes))], sidebar);
            c.events.insert(c.events.end(), e.begin(), e.end());
        }
        const std::uint32_t where = rng.Below(4);
        c.mouseX = where == 0 ? static_cast<std::int32_t>(rng.Below(static_cast<std::uint32_t>(sidebar) + 20))
                              : where == 1 ? static_cast<std::int32_t>(rng.Below(static_cast<std::uint32_t>(sidebar)))
                                           : sidebar + static_cast<std::int32_t>(rng.Below(600));
        c.mouseY = static_cast<std::int32_t>(rng.Below(600));
        worlds.Both([&](CGameData* w) { PrepareThread(w, c); });
        const std::vector<std::uint8_t> before = SaveGlobals();
        const Outcome expected = RunSide(stubs, worlds.original(), Original_CLogicThread_ProcessEvents);
        RestoreGlobals(before);
        const Outcome actual = RunSide(stubs, worlds.ours(), candidate);
        bool same = ctx.Expect(expected.globals == actual.globals, "globals", __FILE__, __LINE__);
        same &= ctx.Expect(expected.calls == actual.calls, "stub calls", __FILE__, __LINE__);
        same &= ctx.Expect(expected.logs == actual.logs, "DebugLog calls", __FILE__, __LINE__);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: %zu / %zu stub calls", i, expected.calls.size(),
                     actual.calls.size());
            for (std::size_t k = 0; k < expected.calls.size() || k < actual.calls.size(); ++k) {
                const test::StubCall* x = k < expected.calls.size() ? &expected.calls[k] : nullptr;
                const test::StubCall* y = k < actual.calls.size() ? &actual.calls[k] : nullptr;
                ctx.Fail(__FILE__, __LINE__, "    call %zu: %08x(%x, %x, %x, %x, %x) / %08x(%x, %x, %x, %x, %x)", k,
                         x ? static_cast<unsigned>(x->callee) : 0u, x ? x->self : 0u, x ? x->args[0] : 0u,
                         x ? x->args[1] : 0u, x ? x->args[2] : 0u, x ? x->args[3] : 0u,
                         y ? static_cast<unsigned>(y->callee) : 0u, y ? y->self : 0u, y ? y->args[0] : 0u,
                         y ? y->args[1] : 0u, y ? y->args[2] : 0u, y ? y->args[3] : 0u);
            }
            break;
        }
        if (!SameObjects(ctx, worlds, i)) {
            break;
        }
        if (i % 16 == 15 && !worlds.Same(ctx, 0, sizeof(CGameData))) {
            ctx.Fail(__FILE__, __LINE__, "  world differs (by case %d)", i);
            break;
        }
    }
    RestoreGlobals(saved);
}

// Enter in multiplayer with the chat closed (0x5254c0): the prompt is the
// player's name, GameSettings::PlayerSetupById(slot) (ret 4) and its
// GetText(&result) (ret 4). The general cases leave out Enter and
// multiplayer; a version that passed &result to PlayerSetupById unbalanced
// the stack (a run-time check failure here, a crash in a LAN game,
// 2026-12-11). The stubs pop what the original's callees pop; the prompt
// (a fresh wstring on each side) is compared by its characters.
constexpr std::uintptr_t kPlayerSetupById = 0x00435390;
constexpr std::uintptr_t kPlayerGetText = 0x005db260;
constexpr std::uint32_t kVkReturn = 0x0d;

std::vector<std::uint16_t> ChatText(CGameData* w) {
    const auto* chat = reinterpret_cast<const msvc6::WString*>(ThreadOf(w)->chat_text);
    if (chat->ptr == nullptr) {
        return {};
    }
    return std::vector<std::uint16_t>(chat->ptr, chat->ptr + chat->len);
}

void CompareChatEnter(test::Context& ctx, ProcessEventsFn candidate, int cases) {
    test::WorldPair worlds(ctx, kBufferBytes);
    test::Rng& rng = ctx.rng();
    std::uint8_t multiplayer = 1;
    test::CalleeStubs stubs;
    InstallStubs(stubs, &multiplayer);
    static std::uint8_t player[64];
    stubs.Install<1, kPlayerSetupById>([](CGameData*, std::uint32_t, const std::uint32_t*) {
        return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(player));
    });
    // The result: an empty std::string (null pointer), EAX = the result.
    stubs.Install<1, kPlayerGetText>([](CGameData*, std::uint32_t, const std::uint32_t* a) {
        std::memset(reinterpret_cast<void*>(static_cast<std::uintptr_t>(a[0])), 0, 16);
        return a[0];
    });
    const std::vector<std::uint8_t> saved = SaveGlobals();
    int opened = 0;
    for (int i = 0; i < cases; ++i) {
        const std::uint32_t worldSeed = rng.Next32();
        worlds.Both([&](CGameData* w) { PrepareWorld(rng, w, worldSeed); });
        PrepareGlobals(rng);
        Case c;
        c.idle = Pick(rng, {0, 3, 10, 11});
        std::vector<std::uint32_t> e = MakeEvent(rng, Value(UiEventType::KeyDown), g_sidebarWidth);
        e[0] &= 0xffff00ffu;                // no modifiers
        e[1] = (e[1] & ~0xffu) | kVkReturn;  // the key: Enter
        c.events = e;
        c.mouseX = static_cast<std::int32_t>(rng.Below(600));
        c.mouseY = static_cast<std::int32_t>(rng.Below(600));
        const auto slot = static_cast<std::uint8_t>(rng.Below(8));
        worlds.Both([&](CGameData* w) {
            PrepareThread(w, c);
            ThreadOf(w)->setup_3b8 = slot;
        });
        const std::vector<std::uint8_t> before = SaveGlobals();
        const Outcome expected = RunSide(stubs, worlds.original(), Original_CLogicThread_ProcessEvents);
        RestoreGlobals(before);
        const Outcome actual = RunSide(stubs, worlds.ours(), candidate);
        const CLogicThread* x = ThreadOf(worlds.original());
        const CLogicThread* y = ThreadOf(worlds.ours());
        bool same = ctx.Expect(expected.globals == actual.globals, "globals", __FILE__, __LINE__);
        same &= ctx.Expect(expected.calls == actual.calls, "stub calls", __FILE__, __LINE__);
        same &= ctx.Expect(expected.logs == actual.logs, "DebugLog calls", __FILE__, __LINE__);
        same &= ctx.Expect(x->chat_open == y->chat_open, "chat open", __FILE__, __LINE__);
        opened += x->chat_open;
        same &= ctx.Expect(x->chat_prompt_length == y->chat_prompt_length && x->chat_dirty == y->chat_dirty,
                           "chat prompt length / dirty", __FILE__, __LINE__);
        same &= ctx.Expect(ChatText(worlds.original()) == ChatText(worlds.ours()), "chat prompt", __FILE__, __LINE__);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            break;
        }
    }
    // Most cases open the chat (the others are paused or the like).
    ctx.Expect(opened > cases / 2, "the chat opened in most cases", __FILE__, __LINE__);
    RestoreGlobals(saved);
}

// A deliberately wrong version: opens the chat with a prompt one character
// shorter.
void __fastcall WrongChatEnter(CLogicThread* self, void* edx) {
    CLogicThread_ProcessEvents(self, edx);
    auto* chat = reinterpret_cast<msvc6::WString*>(self->chat_text);
    if (chat->len > 0) {
        --chat->len;
    }
}

// A deliberately wrong version: forgets the tooltip of the hover event.
void __fastcall WrongProcessEvents(CLogicThread* self, void* edx) {
    CLogicThread_ProcessEvents(self, edx);
    self->tooltip ^= 1;
}

}  // namespace

S3RE_TEST(CLogicThread_ProcessEvents_MatchesOriginal) {
    CompareProcessEvents(ctx, &CLogicThread_ProcessEvents, 3000);
}
S3RE_TEST(CLogicThread_ProcessEvents_ChatEnterMatchesOriginal) {
    CompareChatEnter(ctx, &CLogicThread_ProcessEvents, 200);
}
S3RE_TEST(CLogicThread_ProcessEvents_ChatEnterDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareChatEnter(probe, &WrongChatEnter, 20);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(CLogicThread_ProcessEvents_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareProcessEvents(probe, &WrongProcessEvents, 50);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace events

}  // namespace s3re::game

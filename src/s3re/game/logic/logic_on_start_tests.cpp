// Tests of CLogicThread::OnStart (logic_on_start.cpp): the original and ours
// on two world-sized buffers (the thread object lies behind the world), with
// every callee that builds, loads or starts something a recording stub
// (CalleeStubs: ECX relative to the side's world) or fake:
//   - CGameData's constructor frees the 22 MB block operator new gave and
//     returns the side's world; the computer players' constructor returns
//     its block (or null in some cases; the blocks are freed afterwards);
//   - GameSettings' getters give the case's values; PlayerSetup returns one
//     of 20 static setup records (types, races, parties, network ids, start
//     slots, names);
//   - LoadMap records the slot -> player table's contents, the lobby
//     client's group writes a member vector (0..5 members with names) into
//     OnStart's frame, the wait-set insert records the link's contents;
//   - ShowMessage records the text, Sleep and the graphics lock are fakes,
//     DebugLog is captured;
//   - in some cases a computer player's constructor or Option2A (inside
//     the lobby group's EH state) throws a game exception (c5): the
//     unwinding (the setup's destructor, the block's free, the group's
//     destructor stub) then shows in the log and the heap.
// The DirkPlayer members, the wide string constructor, the name and
// member getters and SavedValues run. Compared: the thread object (without
// its heap pointers), the world fields OnStart writes, the globals, the
// call log, the texts, the DebugLogs and the links.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/world_buffer.h"
#include "msvc6/throw.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
DirkPlayer* __fastcall DirkPlayer_Construct(DirkPlayer* self, void*);  // ui/game_settings_players.cpp

void __fastcall CLogicThread_OnStart(CLogicThread* self, void* edx);
using OnStartFn = void(__fastcall*)(CLogicThread* self, void* edx);
extern OnStartFn Original_CLogicThread_OnStart;

namespace {

using msvc6::String;
using msvc6::WString;

constexpr std::size_t kThreadOffset = (sizeof(CGameData) + 0xfff) & ~static_cast<std::size_t>(0xfff);
constexpr std::size_t kObjectsOffset = kThreadOffset + 0x1000;  // timer, lock, lobby, app, sound data
constexpr std::size_t kBufferBytes = kObjectsOffset + 0x1000;
constexpr std::uintptr_t kFakeComputer = 0xc0de0000u;  // fake computer players (never dereferenced)
constexpr std::uint32_t kTimer = 0x000;
constexpr std::uint32_t kLock = 0x100;
constexpr std::uint32_t kLobby = 0x200;
constexpr std::uint32_t kLobbyClient = 0x300;
constexpr std::uint32_t kApp = 0x400;
constexpr std::uint32_t kSound = 0x500;
constexpr std::uint32_t kEvent = 0x600;
constexpr std::uint32_t kMapFile = 0x5ee00000;
constexpr std::int32_t kTestMapSize = 6;
constexpr std::uint32_t kSetups = 20;
constexpr std::uint32_t kMembers = 5;

// One case: the getters' answers and the setup records.
struct Case {
    std::uint32_t seed;
    std::uint8_t savegame, amazons, objectives, multiplayer, randomMusic, option2a;
    std::uint32_t playerCount;
    std::uint32_t randomSeed;
    bool randomChunk;
    std::uint32_t cdPattern;  // bit k: the k-th CD check finds the CD
    std::uint32_t computerFails;  // bit k: the k-th computer player's constructor fails
    std::uint32_t computerThrows;  // bit k: the k-th computer player's constructor throws (c5)
    std::uint8_t option2aThrows;   // Option2A throws (inside the lobby group's state; c5)
    std::uint32_t memberCount;
    bool lobby, lobbyOnline;
    bool disableUpdates;
    std::int32_t campaignMission, cdCopy0, installedCd, cdCopy3, cdCopy4;
    std::uint8_t localNetId;
    std::int32_t localPlayer;
    std::uint8_t objectivesEnabled, firstComputer;
    std::uint32_t setupType[kSetups], setupRace[kSetups], setupParty[kSetups], setupNetId[kSetups];
    std::uint32_t setupSlot[kSetups];
    std::uint32_t setupName[kSetups], memberName[kMembers], memberId[kMembers];
    std::uint8_t revealed[layout::kPlayers];
};

const char* const kNames[] = {"", "Ann", "Bob", "Cyrill"};

// The static setup records and lobby members (shared by both sides).
DirkPlayer g_setups[kSetups];
std::uint8_t g_members[kMembers][0x54];
char g_nameBuffers[4][16];
bool g_setupsBuilt = false;

void SetName(String* s, std::uint32_t name) {
    const char* text = kNames[name % 4];
    if (text[0] == 0) {
        *s = String{};
        return;
    }
    char* buffer = g_nameBuffers[name % 4];
    buffer[0] = 0;  // unshared: copies share it (and give it back)
    std::strcpy(buffer + 1, text);
    *s = String{};
    s->ptr = buffer + 1;
    s->len = static_cast<std::uint32_t>(std::strlen(text));
    s->res = s->len;
}

void BuildRecords(const Case& c) {
    if (!g_setupsBuilt) {
        for (DirkPlayer& setup : g_setups) {
            setup.Construct();
        }
        g_setupsBuilt = true;
    }
    for (std::uint32_t i = 0; i < kSetups; ++i) {
        DirkPlayer& s = g_setups[i];
        s.type = c.setupType[i];
        s.race = c.setupRace[i];
        s.party = c.setupParty[i];
        s.value10 = c.setupNetId[i];
        s.saved_values[0] = c.setupSlot[i];
        s.saved_values[1] = 100 + i;
        s.saved_values[2] = 200 + i;
        SetName(&s.text18, c.setupName[i]);
    }
    std::memset(g_members, 0, sizeof(g_members));
    for (std::uint32_t m = 0; m < kMembers; ++m) {
        std::memcpy(&g_members[m][4], &c.memberId[m], 4);
        SetName(reinterpret_cast<String*>(&g_members[m][0xc]), c.memberName[m]);
    }
}

Case RandomCase(test::Rng& rng) {
    Case c{};
    c.seed = rng.Next32();
    c.savegame = static_cast<std::uint8_t>(rng.Chance(1, 3));
    c.amazons = static_cast<std::uint8_t>(rng.Below(2));
    c.objectives = static_cast<std::uint8_t>(rng.Chance(1, 3) ? rng.Next32() : 0);
    c.multiplayer = static_cast<std::uint8_t>(rng.Chance(1, 4));
    c.randomMusic = static_cast<std::uint8_t>(rng.Below(2));
    c.option2a = static_cast<std::uint8_t>(rng.Below(2));
    c.playerCount = rng.Chance(1, 5) ? rng.Below(25) : rng.Below(9);
    c.randomSeed = rng.Next32();
    c.randomChunk = rng.Chance(1, 3);
    c.cdPattern = rng.Chance(1, 5) ? 0 : rng.Next32() | (rng.Chance(1, 2) ? 1u : 0u);
    c.computerFails = 0;  // (a failing constructor throws out of memory: not tested here)
    c.computerThrows = rng.Chance(1, 4) ? 1u << rng.Below(8) : 0;
    c.option2aThrows = static_cast<std::uint8_t>(rng.Chance(1, 6));
    c.memberCount = rng.Below(kMembers + 1);
    c.lobby = rng.Chance(2, 3);
    c.lobbyOnline = rng.Chance(2, 3);
    c.disableUpdates = rng.Chance(1, 4);
    c.campaignMission = rng.Chance(1, 2) ? 0xff : static_cast<std::int32_t>(rng.Below(10));
    c.cdCopy0 = static_cast<std::int32_t>(rng.Below(4));
    c.installedCd = static_cast<std::int32_t>(rng.Below(6));
    c.cdCopy3 = static_cast<std::int32_t>(rng.Below(4));
    c.cdCopy4 = static_cast<std::int32_t>(rng.Below(8));
    c.localNetId = static_cast<std::uint8_t>(rng.Below(5));
    c.localPlayer = static_cast<std::int32_t>(rng.Below(20));
    c.objectivesEnabled = static_cast<std::uint8_t>(rng.Below(3) == 0);
    c.firstComputer = static_cast<std::uint8_t>(rng.Below(2));
    static const std::uint32_t kRaces[] = {0, 1, 2, 3, 0xff, 0xff};
    for (std::uint32_t i = 0; i < kSetups; ++i) {
        c.setupType[i] = rng.Chance(1, 12) ? rng.Next32() : rng.Below(4);
        c.setupRace[i] = kRaces[rng.Below(6)];
        c.setupParty[i] = rng.Below(6);
        c.setupNetId[i] = rng.Below(5);
        c.setupSlot[i] = rng.Chance(1, 8) ? rng.Next32() : rng.Below(24);
        c.setupName[i] = rng.Below(4);
    }
    for (std::uint32_t m = 0; m < kMembers; ++m) {
        c.memberName[m] = rng.Below(4);
        c.memberId[m] = rng.Next32();
    }
    for (std::uint8_t& r : c.revealed) {
        r = static_cast<std::uint8_t>(rng.Chance(1, 3));
    }
    return c;
}

// --- the fakes ---------------------------------------------------------------
struct Log {
    std::vector<std::uint32_t> events;
    std::vector<void*> blocks;  // heap blocks to free after the run
    std::uint32_t random = 0, cdCalls = 0, computers = 0;
    const Case* c = nullptr;
    std::uint8_t* base = nullptr;
};
Log* g_log = nullptr;

// A stub's throw: a game C++ exception (an int).
void ThrowTestException() {
    static std::uint32_t value = 0x7e57;
    msvc6::ThrowObject(&value, throw_info::kInt);
}

// OnStart with a game C++ exception caught: true when one came out.
bool CallOnStartGuarded(OnStartFn onStart, CLogicThread* thread) {
    __try {
        onStart(thread, nullptr);
        return false;
    } __except (GetExceptionCode() == 0xE06D7363u ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return true;
    }
}

void __fastcall FakeShowMessage(CLogicThread*, void*, WString text, std::uint32_t kind) {
    auto& e = g_log->events;
    e.insert(e.end(), {0x5400u, text.len, kind});
    for (std::uint32_t i = 0; i < text.len; ++i) {
        e.push_back(text.ptr[i]);
    }
    if (text.ptr != nullptr) {
        msvc6::GameOperatorDelete(text.Block());  // (the count byte's word)
    }
}

void __stdcall FakeSleep(std::uint32_t ms) {
    g_log->events.insert(g_log->events.end(), {0x51ee9u, ms});
}

std::uint32_t __fastcall FakeWait(void* self, void*, std::uint32_t timeout, std::uint32_t flag) {
    g_log->events.insert(g_log->events.end(),
                         {0x5a17u, static_cast<std::uint32_t>(static_cast<std::uint8_t*>(self) - g_log->base), timeout, flag});
    return 1;
}
void* const g_fakeWaitVtable[1] = {reinterpret_cast<void*>(&FakeWait)};

struct Outcome {
    std::vector<std::uint8_t> thread, world, globals;
    std::vector<test::StubCall> calls;
    std::vector<std::uint32_t> events;
    std::vector<DebugLogCall> logs;
};

// The S3.EXE globals OnStart reads or writes.
struct Globals {
    std::int32_t scrollMode, scrollSpeed, configDword80, placeOne, minimapMode, minimapBuildings, minimapSettlers,
        revealMap, global7deb50, campaignMission, gameOutcome, cdCopy0, installedCd, cdCopy3, cdCopy4;
    std::uint32_t lastSaveTick;
    std::uint8_t worldUpdateDisabled, victoryProtect, showBuildCosts, flag7deb48;
    std::uint16_t paused;
    framework::CWin32Waitable* lock;
    game::sound::CSoundData* sound;
    framework::CApplication* app;

    static Globals Read() {
        Globals g{};
        g.scrollMode = g_scrollMode;
        g.scrollSpeed = g_scrollSpeed;
        g.configDword80 = g_configDword80;
        g.placeOne = g_placeOneBuilding;
        g.minimapMode = g_minimapMode;
        g.minimapBuildings = g_minimapShowBuildings;
        g.minimapSettlers = g_minimapShowSettlers;
        g.revealMap = g_revealMap;
        g.global7deb50 = g_global7deb50;
        g.campaignMission = g_campaignMission;
        g.gameOutcome = g_gameOutcome;
        g.cdCopy0 = g_installedCdCopy0;
        g.installedCd = g_installedCd;
        g.cdCopy3 = g_installedCdCopy3;
        g.cdCopy4 = g_installedCdCopy4;
        g.lastSaveTick = g_lastSaveTick;
        g.worldUpdateDisabled = g_worldUpdateDisabled;
        g.victoryProtect = g_victoryProtectActive;
        g.showBuildCosts = g_showBuildCosts;
        g.flag7deb48 = g_flag7deb48;
        g.paused = g_simulationPaused;
        g.lock = g_graphicsDataLock;
        g.sound = g_soundData;
        g.app = g_app;
        return g;
    }
    void Write() const {
        g_scrollMode = scrollMode;
        g_scrollSpeed = scrollSpeed;
        g_configDword80 = configDword80;
        g_placeOneBuilding = placeOne;
        g_minimapMode = minimapMode;
        g_minimapShowBuildings = minimapBuildings;
        g_minimapShowSettlers = minimapSettlers;
        g_revealMap = revealMap;
        g_global7deb50 = global7deb50;
        g_campaignMission = campaignMission;
        g_gameOutcome = gameOutcome;
        g_installedCdCopy0 = cdCopy0;
        g_installedCd = installedCd;
        g_installedCdCopy3 = cdCopy3;
        g_installedCdCopy4 = cdCopy4;
        g_lastSaveTick = lastSaveTick;
        g_worldUpdateDisabled = worldUpdateDisabled;
        g_victoryProtectActive = victoryProtect;
        g_showBuildCosts = showBuildCosts;
        g_flag7deb48 = flag7deb48;
        g_simulationPaused = paused;
        g_graphicsDataLock = lock;
        g_soundData = sound;
        g_app = app;
    }
    // The values that don't point into a side's buffer.
    std::vector<std::uint8_t> Bytes() const {
        Globals copy = *this;
        copy.lock = nullptr;
        copy.sound = nullptr;
        copy.app = nullptr;
        const auto* p = reinterpret_cast<const std::uint8_t*>(&copy);
        return std::vector<std::uint8_t>(p, p + sizeof(copy));
    }
};

Outcome RunOnStart(const Case& c, OnStartFn onStart, std::uint8_t* buffer) {
    auto* world = reinterpret_cast<CGameData*>(buffer);
    auto* thread = reinterpret_cast<CLogicThread*>(buffer + kThreadOffset);
    std::uint8_t* objects = buffer + kObjectsOffset;
    std::memset(thread, 0, 0x1000);
    std::memset(objects, 0, 0x1000);
    std::memset(world->players, 0, sizeof(world->players));
    std::memset(world->per_player_1195d7c, 0, sizeof(world->per_player_1195d7c));
    std::memset(world->player_races, 0, sizeof(world->player_races));
    for (std::uint32_t i = 0; i < layout::kPlayers; ++i) {
        world->players[i].map_revealed = c.revealed[i];
        world->players[i].race = static_cast<Race>(i % 4);
        thread->computer_players[i] = test::AnyPointer(kFakeComputer + i);
    }
    world->local_player = c.localPlayer;
    world->objectives_enabled = c.objectivesEnabled;
    world->flag15394b0 = c.firstComputer;
    world->map_size = kTestMapSize;
    world->objective_timeout = 77;
    for (std::uint32_t k = 0; k < 7; ++k) {
        world->objectives[k] = static_cast<std::uint8_t>(k * 3 + 1);
    }
    for (int x = 0; x < kTestMapSize; ++x) {
        for (int y = 0; y < kTestMapSize; ++y) {
            world->tiles[x][y].draw_flags = 0;
        }
    }
    thread->world = world;
    thread->timer = reinterpret_cast<framework::CTimer*>(objects + kTimer);
    thread->draw_request_event = reinterpret_cast<game::framework::CEvent*>(objects + kEvent);
    thread->toNet = reinterpret_cast<MessageQueue*>(objects + 0x700);
    thread->setup_3a8 = 0x3a8;
    thread->setup_3b8 = c.localNetId;
    thread->lobby = c.lobby ? reinterpret_cast<lobby::LobbyClient*>(objects + kLobby) : nullptr;
    thread->lobby_client = reinterpret_cast<game::CLobbyManager*>(objects + kLobbyClient);
    objects[kLobby + 0xb0] = c.lobbyOnline ? 1 : 0;
    *reinterpret_cast<void* const**>(objects + kLock) = g_fakeWaitVtable;
    g_graphicsDataLock = reinterpret_cast<framework::CWin32Waitable*>(objects + kLock);
    g_soundData = reinterpret_cast<game::sound::CSoundData*>(objects + kSound);
    g_app = test::AnyPointer(objects + kApp);
    g_campaignMission = c.campaignMission;
    g_installedCdCopy0 = c.cdCopy0;
    g_installedCd = c.installedCd;
    g_installedCdCopy3 = c.cdCopy3;
    g_installedCdCopy4 = c.cdCopy4;
    BuildRecords(c);

    Log log;
    log.c = &c;
    log.base = buffer;
    g_log = &log;
    static std::uint8_t chunk[0x20];
    const std::uint32_t chunkSeed = c.seed ^ 0x1234;
    std::memset(chunk, 0, sizeof(chunk));
    chunk[8] = 77;
    chunk[0x10] = 3;
    std::memcpy(&chunk[0x14], &chunkSeed, 4);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(world);
        using test::StubCall;
        auto value = [](std::uint32_t v) { return [v](CGameData*, std::uint32_t, const std::uint32_t*) { return v; }; };
        stubs.Install<0, 0x005b6160>();  // CGameThread::OnStart
        stubs.Install<0, 0x004fc990>([](CGameData* w, std::uint32_t self, const std::uint32_t*) {
            msvc6::GameOperatorDelete(reinterpret_cast<std::uint8_t*>(w) + self);  // the 22 MB block  // raw-ok: the block operator new gave
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(w));
        });
        stubs.Install<1, 0x00508fa0>([&c](CGameData*, std::uint32_t, const std::uint32_t*) {
            g_worldUpdateDisabled = c.disableUpdates ? 1 : 0;
            return 0u;
        });
        stubs.Install<3, 0x005166d0>();
        stubs.Install<1, 0x004feb40>();
        stubs.Install<0, 0x004feb70>([](CGameData*, std::uint32_t, const std::uint32_t*) {
            g_log->random = g_log->random * 1103515245u + 12345u + g_log->c->seed;
            return g_log->random;
        });
        stubs.Install<2, 0x004fd540>([&c](CGameData*, std::uint32_t, const std::uint32_t* args) {
            const auto* table = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(args[1]));
            g_log->events.push_back(0x10adu);
            g_log->events.insert(g_log->events.end(), table, table + 20);
            g_worldUpdateDisabled = c.disableUpdates ? 1 : 0;
            return 0u;
        });
        stubs.Install<0, 0x004fd020>();
        stubs.Install<0, 0x004ff3f0>();
        stubs.Install<0, 0x004ffa50>();
        stubs.Install<0, 0x004ffbc0>();
        stubs.Install<1, 0x004fb520>();
        stubs.Install<0, 0x0051a420>();
        stubs.Install<4, 0x00550900>([](CGameData* w, std::uint32_t self, const std::uint32_t*) {
            void* block = reinterpret_cast<std::uint8_t*>(w) + self;  // raw-ok: the block operator new gave
            const std::uint32_t k = g_log->computers++ & 31;
            if (((g_log->c->computerThrows >> k) & 1) != 0) {
                ThrowTestException();  // (the block freed by OnStart's unwinding)
            }
            g_log->blocks.push_back(block);
            const bool fails = ((g_log->c->computerFails >> k) & 1) != 0;
            return fails ? 0u : static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(block));
        });
        stubs.Install<1, 0x00551210>();
        stubs.Install<1, 0x0053f580>();
        stubs.Install<1, 0x00540500>();
        stubs.Install<0, 0x005ffa30>(value(0xfffffc18u));
        stubs.Install<1, 0x0060e9d0>();
        stubs.Install<3, 0x0060d040>();
        stubs.Install<1, 0x0060d3a0>();
        stubs.Install<1, 0x0060b430>([](CGameData*, std::uint32_t, const std::uint32_t* args) {
            auto* link = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[0]));
            g_log->events.insert(g_log->events.end(),
                                 {0x11c4u, link[0], link[1] - static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_log->base))});
            g_log->blocks.push_back(link);
            return 0u;
        });
        stubs.Install<3, 0x0060f480>();
        stubs.Install<1, 0x004131b0>([](CGameData*, std::uint32_t, const std::uint32_t*) {
            return (g_log->c->cdPattern >> (g_log->cdCalls++ & 31)) & 1u;
        });
        stubs.Install<0, 0x00412820>(value(c.randomMusic));
        stubs.Install<0, 0x00412340>(value(kMapFile));
        stubs.Install<0, 0x0049f540>(value(c.playerCount));
        stubs.Install<1, 0x004351e0>([](CGameData*, std::uint32_t, const std::uint32_t* args) {
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&g_setups[args[0] % kSetups]));
        });
        stubs.Install<0, 0x00435aa0>([&c](CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
            if (c.option2aThrows != 0) {
                ThrowTestException();
            }
            return c.option2a;
        });
        stubs.Install<0, 0x00437050>(value(c.randomSeed & 0xffff));  // GetRandomSeed: AX
        stubs.Install<0, 0x004373c0>(value(c.savegame));
        stubs.Install<0, 0x004373d0>();
        stubs.Install<0, 0x00437450>(value(c.amazons));
        stubs.Install<0, 0x00437460>(value(c.objectives));
        stubs.Install<0, 0x004318d0>(value(c.multiplayer));
        stubs.Install<2, 0x004a60f0>(value(c.randomChunk ? static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(chunk)) : 0));
        stubs.Install<2, 0x004a6310>();
        stubs.Install<2, 0x00452390>([&c](CGameData*, std::uint32_t, const std::uint32_t* args) {
            auto* vector = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[0]) + 0x9c);
            vector[0] = 0;
            vector[1] = 0;
            vector[2] = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_members));
            vector[3] = 1;
            vector[4] = 0;
            vector[5] = c.memberCount;
            return 0u;
        });
        stubs.Install<0, 0x005dac50>();
        test::ScopedJump show{0x0051e440, reinterpret_cast<const void*>(&FakeShowMessage)};
        const void* sleep = reinterpret_cast<const void*>(&FakeSleep);
        test::PatchBytes(reinterpret_cast<std::uintptr_t>(&g_importSleep), &sleep, sizeof(sleep));
        DebugLogRecorder logs;

        const bool thrown = CallOnStartGuarded(onStart, thread);

        test::UnpatchBytes(reinterpret_cast<std::uintptr_t>(&g_importSleep));
        Outcome out;
        out.logs = logs.Take();
        out.calls = stubs.Take();
        for (test::StubCall& call : out.calls) {
            const std::uint32_t inBuffer = static_cast<std::uint32_t>(kBufferBytes);
            if (call.self >= inBuffer) {
                call.self = 0;  // (g_gameSettings, g_config, a heap block, OnStart's frame)
            }
            if (call.callee == 0x004fd540 || call.callee == 0x00452390 || call.callee == 0x0060b430) {
                call.args[0] = call.callee == 0x004fd540 ? call.args[0] : 0;
                call.args[1] = call.callee == 0x004fd540 ? 0 : call.args[1];  // (stack or heap addresses)
            }
            if (call.callee == 0x00550900) {
                call.args[0] -= static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(buffer));
                call.args[1] -= static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(buffer));
                call.args[3] &= 0xff;
            }
        }
        g_log = nullptr;
        out.thread.assign(reinterpret_cast<std::uint8_t*>(thread), reinterpret_cast<std::uint8_t*>(thread) + sizeof(CLogicThread));
        auto* image = reinterpret_cast<CLogicThread*>(out.thread.data());
        image->world = nullptr;
        image->timer = nullptr;
        image->draw_request_event = nullptr;
        image->toNet = nullptr;
        image->lobby = nullptr;
        image->lobby_client = nullptr;
        image->wait_set->last = nullptr;  // (a heap link)
        for (ai::ComputerPlayer*& computer : image->computer_players) {
            const std::uintptr_t address = test::AnyPointer(computer);
            if (address >= kFakeComputer && address < kFakeComputer + 20) {
                continue;
            }
            computer = test::AnyPointer(computer != nullptr ? 1u : 0u);  // (a heap block)
        }
        auto add = [&out](const void* p, std::size_t n) {
            const auto* bytes = static_cast<const std::uint8_t*>(p);
            out.world.insert(out.world.end(), bytes, bytes + n);
        };
        add(world->players, sizeof(world->players));
        add(world->per_player_1195d7c, sizeof(world->per_player_1195d7c));
        add(world->player_races, sizeof(world->player_races));
        add(&world->local_player, 4);
        add(&world->objectives_enabled, 1);
        add(&world->flag15394b0, 1);
        add(&world->search_generation, 1);
        add(&world->warmap_max_player, 4);
        add(&world->end_warning_minutes, 4);
        add(&world->minimap_ready, 4);
        for (int x = 0; x < kTestMapSize; ++x) {
            for (int y = 0; y < kTestMapSize; ++y) {
                add(&world->tiles[x][y].draw_flags, 1);
            }
        }
        out.globals = Globals::Read().Bytes();
        out.events = std::move(log.events);
        out.events.push_back(thrown ? 0x7e57u : 0u);
        for (void* block : log.blocks) {
            msvc6::GameOperatorDelete(block);
        }
        return out;
    }
}

void CompareOnStart(test::Context& ctx, OnStartFn candidate, int cases) {
    test::WorldBuffer a(kBufferBytes), b(kBufferBytes);
    const Globals saved = Globals::Read();
    for (int i = 0; i < cases; ++i) {
        const Case c = RandomCase(ctx.rng());
        const Outcome expected = RunOnStart(c, Original_CLogicThread_OnStart, a.data());
        const Outcome actual = RunOnStart(c, candidate, b.data());
        bool same = S3RE_EXPECT(expected.thread == actual.thread);
        same &= S3RE_EXPECT(expected.world == actual.world);
        same &= S3RE_EXPECT(expected.globals == actual.globals);
        same &= S3RE_EXPECT(expected.calls == actual.calls);
        same &= S3RE_EXPECT(expected.events == actual.events);
        same &= S3RE_EXPECT(expected.logs == actual.logs);
        if (!same) {
            for (std::size_t k = 0; k < expected.calls.size() || k < actual.calls.size(); ++k) {
                const test::StubCall none{};
                const test::StubCall& e = k < expected.calls.size() ? expected.calls[k] : none;
                const test::StubCall& o = k < actual.calls.size() ? actual.calls[k] : none;
                if (!(e == o)) {
                    ctx.Fail(__FILE__, __LINE__, "  call %u: 0x%x(0x%x; 0x%x 0x%x 0x%x) vs 0x%x(0x%x; 0x%x 0x%x 0x%x)",
                             static_cast<unsigned>(k), static_cast<unsigned>(e.callee), e.self, e.args[0], e.args[1],
                             e.args[2], static_cast<unsigned>(o.callee), o.self, o.args[0], o.args[1], o.args[2]);
                    break;
                }
            }
            for (std::size_t k = 0; k < expected.thread.size(); ++k) {
                if (expected.thread[k] != actual.thread[k]) {
                    ctx.Fail(__FILE__, __LINE__, "  thread +0x%zx: 0x%02x vs 0x%02x", k, expected.thread[k], actual.thread[k]);
                    break;
                }
            }
            ctx.Fail(__FILE__, __LINE__, "  case %d: savegame %u, players %u, lobby %d/%d, chunk %d", i, c.savegame,
                     c.playerCount, c.lobby ? 1 : 0, c.lobbyOnline ? 1 : 0, c.randomChunk ? 1 : 0);
            break;
        }
    }
    saved.Write();
}

// Wrong: the human players' teams are left alone.
void __fastcall WrongOnStart(CLogicThread* self, void* edx) {
    CLogicThread_OnStart(self, edx);
    for (layout::Player& player : self->world->players) {
        if (player.active == 1) {
            player.team += 1;
        }
    }
}

}  // namespace

S3RE_TEST(CLogicThread_OnStart_MatchesOriginal) {
    CompareOnStart(ctx, &CLogicThread_OnStart, 300);
}

S3RE_TEST(CLogicThread_OnStart_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareOnStart(probe, &WrongOnStart, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game

// CLogicThread::OnStart (0x0053c9e0), Volker\LogicInit.cpp: () thiscall,
// the logic thread's Win32::CThread slot 4 (CThread::Execute calls it once
// before the step loop). It builds the game's world:
//
//  1. (0x53ca0a..0x53cb2f) DirectX::CGameThread::OnStart, the UI globals
//     (scroll options from g_config, minimap modes, "place one building"),
//     the thread's game state (pause, finished, multiplayer save counters,
//     the message ring: 5 lines, index 4, lifetimes 0, tick 0), then the
//     graphics lock is waited for (App::WaitTime(7)).
//  2. (0x53cb31..0x53cb7f) new CGameData (0x153a128 bytes; null:
//     ThrowOutOfMemory("lpGameData", line 130)).
//  3. A savegame (GameSettings::IsSavegame, 0x53cba1..0x53cdf4):
//     LoadSaveGame, the tick from g_gameTick, the players' kinds from the
//     setup (DebugLog "LOGIC: Reading Player"), their teams and network
//     slots, and a CComputerPlayer per computer (unless new-game objectives
//     are on) that loads its state from the file (AI::LoadGlobals); then
//     the search generation is reset and the map file dropped.
//     A map (0x53cdf9..0x53d5da): a random-map chunk (5) goes through
//     GenerateRandomMap; the RNG is seeded from the game settings; the
//     players' kinds, teams, network slots, races (0xff: random, from 3 or,
//     with the Amazons, 4 races, drawn with CGameData::Random) and start
//     slots (the slot -> player table for LoadMap); the local player is the
//     one whose network id equals Setup's byte (+0x3b8). Then LoadMap and
//     InitAfterMapLoad, and per player slot: the lobby block (below), the
//     DebugLog "LOGIC: Slot %i LobbyId %i Name %s" and a computer player for
//     each computer; then the map file is dropped, the goods recounted and
//     the new-game objectives chosen.
//  4. (0x53d5df..0x53d72e) common: "optionviewall" from the local player's
//     map_revealed (g_revealMap), the objectives' DebugLogs, the highest team
//     number, the player table's DebugLogs.
//  5. (0x53d72e..0x53d836) the volume from CSoundData, thread priority 1,
//     the 64 ms timer (Create, StartPeriodic(64)), the timer and the draw
//     request event appended to the wait set (the inlined WCPtrSList
//     append), message 0x800 to the app's message thread, the hover and
//     selection fields.
//  6. (0x53d836..0x53d99f) the CD check (exactly as the original: up to ten
//     tries of the first CD, half a second apart, then the installed one;
//     without it the game outcome is cleared and the "needs the CD"
//     messages are shown) and, in a multiplayer game whose campaign mission
//     is 0xff, the "does not recognize your CD" messages.
//  7. (0x53d99f..0x53da8a) the music (StartMusic: -1 with the random-music
//     option, else the local player's race), with g_worldUpdateDisabled the
//     revealed map (draw flags 0x3f on every tile, the minimap slices,
//     the border flags), SendGameStatusToLobby(1)
//     and the final DebugLog.
//
// The lobby block (0x53d0af..0x53d3fd), for each human player while a
// lobby is set and online: the lobby client's group (0x452390, a local
// LobbyClient::CGroup), the player's lobby flag (+0x235) set, the group's
// members searched for the player's name (DirkPlayer's name at +0x18
// against each member's name, through the inlined Watcom operator[] that
// clamps the index and grows an empty vector to one entry), the found
// member's lobby id into the world (+0x1195d7c), GameSettings::Option2A
// (result unused) and the group destroyed. The lobby functions are the
// originals.
//
// Unwinding (only on the way to a fatal error): the original's EH map
// 0x67e0d8 (11 states, handler 0x643312) destroys the player setup (state
// 0, ~CPlayer 0x49ec80), frees the new'd CGameData / CComputerPlayer
// blocks if their constructors throw (states 1, 2, 10), destroys the lobby
// group (3, ~CGroup 0x5dac50) and the name strings (~string 0x401b60 while
// complete: 4, 8; _Tidy_free 0x401d20 while being erased: 6, 7, 9; state 5
// is never entered); ours: one framework::UndoOnUnwind per state, nested as
// the map chains them (c5). The 4th CComputerPlayer argument's upper bytes
// are whatever ECX held after operator new in the original (the constructor
// reads only the low byte); ours passes 0 or 1.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/replacements.h"
#include "game/sound/sound_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"

#include <cstddef>
#include <cstdint>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall LobbyPlayerVector_BareResize(VectorBase* self, void*, std::uint32_t n);  // watcom/lobby_record_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CLobbyManager_GetStateGroup(std::uint32_t self, void*, std::uint32_t result, std::uint32_t which);  // ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
void __fastcall CLogicThread_ShowMessage(CLogicThread* self, void*, msvc6::WString text, std::int32_t kind);  // logic/message_lines.cpp
std::uint32_t __fastcall App_WaitTime(std::uint32_t kind);  // framework/wait_times.cpp
std::uint32_t __fastcall GetMemberDword64(void* self, void*);  // framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberDword14(void* self, void*);  // framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberDword5C(void* self, void*);  // framework/folded_getters.cpp
ai::ComputerPlayer* __fastcall CComputerPlayer_Construct(ai::ComputerPlayer* self, void*, std::uint32_t world, std::uint32_t queue, std::uint32_t player, std::uint32_t first);  // ai/ai_computer_player_init.cpp
std::uint32_t __fastcall DirectX_CGameThread_OnStart(void* self, void*);  // framework/directx_com_start.cpp
std::uint32_t __fastcall GameConfig_Dword78(const GameConfig* self, void*);  // framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_Dword7C(const GameConfig* self, void*);  // framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_Dword80(const GameConfig* self, void*);  // framework/game_config_fields.cpp
CGameData* __fastcall CGameData_Construct(CGameData* self, void*);  // world/game_data_ctor.cpp
void __fastcall CLogicThread_LoadSaveGame(CLogicThread* self, void*, fileformats::CMapFile* file);  // logic/load_save_game.cpp
std::uint32_t __fastcall GetMemberDword84(const void* self, void*);  // framework/game_config_fields.cpp
std::uint32_t __fastcall DirkPlayer_RequestedRace(DirkPlayer* self, void*);  // net/net_player_setup.cpp
DirkPlayer* __fastcall DirkPlayer_Assign(DirkPlayer* self, void*, const DirkPlayer* from);  // ui/game_settings_players.cpp
DirkPlayer* __fastcall GameSettings_PlayerSetup(GameSettings* self, void*, std::int32_t index);  // ui/game_settings_players.cpp
std::uint32_t __fastcall GetMemberDword10(void* self, void*);  // framework/folded_getters.cpp
std::uint32_t __stdcall AI_LoadGlobals(void* file);  // ai/ai_state.cpp
void __fastcall GameSettings_DeleteMapFile(GameSettings* self, void*);  // ui/game_settings_access.cpp
std::uint8_t __fastcall GameSettings_RandomRaceAmazons(const GameSettings* self, void*);  // ui/game_settings_access.cpp
std::uint32_t __fastcall DirkPlayer_SavedValues(DirkPlayer* self, void*, std::uint32_t* a, std::uint32_t* b, std::uint32_t* c);  // framework/folded_getters.cpp
void __cdecl NoOp();  // ai/ai_constant_slots.cpp
std::uint32_t __fastcall LobbyClient_CLobbyClient_IsLoggedIn(lobby::LobbyClient* self, void*);  // net/lobby_client.cpp
std::uint32_t __fastcall LobbyClient_CGroup_GetVector9c(lobby::Group* self, void*);  // net/lobby_client_records.cpp
std::uint32_t __fastcall LobbyClient_CGroup_GetText(lobby::Group* self, void*, std::uint32_t result);  // net/lobby_group.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void*, std::uint32_t result);  // net/lobby_player_records.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);  // framework/folded_getters.cpp
std::uint8_t __fastcall GameSettings_Option2A(const GameSettings* self, void*);  // ui/game_settings_access.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Destroy(void* self, void*);  // net/lobby_group.cpp
std::uint8_t* __fastcall CMapFile_GetChunk(fileformats::CMapFile* self, void*, std::uint32_t type, std::uint32_t subIndex);  // fileformats/map_file.cpp
std::uint32_t __fastcall CGameData_GenerateRandomMap(CGameData* world, void*, std::uint32_t seed, std::int32_t mapSize, std::uint32_t symmetry);  // mapgen/world_create.cpp
std::uint32_t __fastcall CMapFile_ReleaseChunk(fileformats::CMapFile* self, void*, std::uint32_t type, std::uint32_t subIndex);  // fileformats/map_file.cpp
void __fastcall CGameData_SeedRandom(CGameData* world, void* edx, std::uint32_t seed);  // world/random.cpp
std::uint16_t __fastcall GameSettings_GetRandomSeed(const GameSettings* self, void*);  // ui/game_settings_access.cpp
void __fastcall CGameData_LoadMap(CGameData* world, void*, fileformats::CMapFile* file, const std::uint32_t* slotToPlayer);  // map/load_map.cpp
void __fastcall CGameData_InitAfterMapLoad(CGameData* world, void*);  // world/init_after_map_load.cpp
std::uint32_t __fastcall CGameData_RecountPlayerGoods(CGameData* world, void*);  // economy/goods_piles.cpp
std::uint8_t __fastcall GameSettings_GoodsObjective(const GameSettings* self, void*);  // ui/game_settings_access.cpp
void __fastcall CGameData_ChooseNewGameObjectives(CGameData* world, void*);  // logic/objectives.cpp
std::uint32_t __fastcall WCIsvList_Insert(void* self, void*, std::uint32_t node);  // framework/framework_small.cpp
std::int32_t __fastcall CSoundData_GetVolume(sound::CSoundData* self, void*);  // sound/sound_data.cpp
std::uint32_t __fastcall Win32_CThread_SetPriority(void* self, void*, std::uint32_t priority);  // framework/win32_synchronize.cpp
std::uint32_t __fastcall Win32_CMessagedThread_PostThreadMessage(void* self, void*, std::uint32_t message, std::uint32_t wParam, std::uint32_t lParam);  // framework/win32_synchronize.cpp
std::uint32_t __fastcall GameConfig_FindCDByValue(GameConfig* self, void*, std::int32_t which);  // framework/game_config_fields.cpp
std::uint32_t __fastcall GameSettings_IsMultiplayer(GameSettings* self, void*);  // ui/game_settings_load.cpp
void __fastcall CGameData_UpdateMinimapSlice(CGameData* world, void*, std::uint32_t slice);  // map/minimap.cpp
std::uint32_t __fastcall CGameData_UpdateAllBorderFlags(CGameData* world, void*);  // map/map_terrain.cpp
DirkPlayer* __fastcall DirkPlayer_Construct(DirkPlayer* self, void*);  // ui/game_settings_players.cpp
std::uint8_t __fastcall GameSettings_IsSavegame(const GameSettings* self, void*);  // ui/game_settings_access.cpp
std::uint32_t __fastcall GameConfig_Byte5F(const GameConfig* self, void*);  // framework/game_config_fields.cpp
void __fastcall CLogicThread_StartMusic(CLogicThread* self, void*, std::int32_t playlist);  // logic/logic_music.cpp
void __fastcall CLogicThread_SendGameStatusToLobby(CLogicThread* self, void*, std::uint32_t force);  // logic/logic_lobby.cpp
void __fastcall DirkPlayer_Destruct(void* self, void*);  // framework/framework_helpers.cpp

namespace {

using layout::Player;
using msvc6::String;
using msvc6::WString;

// --- callees -------------------------------------------------------------
constexpr std::uintptr_t kGameThreadOnStart = 0x005b6160;     // DirectX::CGameThread::OnStart
constexpr std::uintptr_t kSetupConstruct = 0x0049e8f0;        // Dirk::CPlayer::CPlayer
constexpr std::uintptr_t kSetupDestruct = 0x0049ec80;         // Dirk::CPlayer::~CPlayer
constexpr std::uintptr_t kSetupAssign = 0x0049edf0;           // Dirk::CPlayer::operator=
constexpr std::uintptr_t kSetupType = 0x0049f350;             // +0x5c
constexpr std::uintptr_t kSetupNetId = 0x0049f4d0;            // +0x10
constexpr std::uintptr_t kSetupRace = 0x0049f510;             // +0x64
constexpr std::uintptr_t kSetupParty = 0x0049f590;            // +0x14
constexpr std::uintptr_t kSetupSavedValues = 0x0049fed0;      // (slot*, x*, y*)
constexpr std::uintptr_t kSetupName = 0x005db260;             // a copy of the name (+0x18) into a result string
constexpr std::uintptr_t kConfigScrollMode = 0x00412310;      // GameConfig::Dword78
constexpr std::uintptr_t kConfigScrollSpeed = 0x00412320;     // GameConfig::Dword7C
constexpr std::uintptr_t kConfigDword80 = 0x00412330;         // GameConfig::Dword80
constexpr std::uintptr_t kConfigRandomMusic = 0x00412820;     // GameConfig::Byte5F
constexpr std::uintptr_t kConfigHasCd = 0x004131b0;           // (CD number): the CD is in a drive
constexpr std::uintptr_t kSettingsMapFile = 0x00412340;       // GetMemberDword84: the game's CMapFile
constexpr std::uintptr_t kSettingsPlayerCount = 0x0049f540;   // +0x6c
constexpr std::uintptr_t kSettingsPlayerSetup = 0x004351e0;   // GameSettings::PlayerSetup(i)
constexpr std::uintptr_t kSettingsOption2A = 0x00435aa0;      // GameSettings::Option2A (ladder game)
constexpr std::uintptr_t kSettingsRandomSeed = 0x00437050;    // GameSettings::GetRandomSeed
constexpr std::uintptr_t kSettingsIsSavegame = 0x004373c0;
constexpr std::uintptr_t kSettingsDeleteMapFile = 0x004373d0;
constexpr std::uintptr_t kSettingsAmazons = 0x00437450;       // GameSettings::RandomRaceAmazons
constexpr std::uintptr_t kSettingsGoodsObjective = 0x00437460;
constexpr std::uintptr_t kSettingsIsMultiplayer = 0x004318d0;
constexpr std::uintptr_t kWaitTime = 0x0040d0e0;              // App::WaitTime (fastcall kind)
constexpr std::uintptr_t kGameDataConstruct = 0x004fc990;     // CGameData::CGameData
constexpr std::uintptr_t kLoadSaveGame = 0x00508fa0;          // CLogicThread::LoadSaveGame(map file)
constexpr std::uintptr_t kGetChunk = 0x004a60f0;              // Dirk::CMapFile::GetChunk(type, sub)
constexpr std::uintptr_t kReleaseChunk = 0x004a6310;          // Dirk::CMapFile::ReleaseChunk(type, sub)
constexpr std::uintptr_t kGenerateRandomMap = 0x005166d0;     // CGameData::GenerateRandomMap(seed, size, symmetry)
constexpr std::uintptr_t kSeedRandom = 0x004feb40;            // CGameData::SeedRandom
constexpr std::uintptr_t kRandom = 0x004feb70;                // CGameData::Random
constexpr std::uintptr_t kLoadMap = 0x004fd540;               // CGameData::LoadMap(map file, slot -> player)
constexpr std::uintptr_t kInitAfterMapLoad = 0x004fd020;
constexpr std::uintptr_t kNextSearchGeneration = 0x004ff3f0;
constexpr std::uintptr_t kRecountPlayerGoods = 0x004ffa50;
constexpr std::uintptr_t kChooseObjectives = 0x004ffbc0;      // CGameData::ChooseNewGameObjectives
constexpr std::uintptr_t kUpdateMinimapSlice = 0x004fb520;
constexpr std::uintptr_t kUpdateAllBorderFlags = 0x0051a420;
constexpr std::uintptr_t kComputerConstruct = 0x00550900;     // CComputerPlayer::CComputerPlayer(world, queue, player, first)
constexpr std::uintptr_t kAiLoadGlobals = 0x00551210;         // AI::LoadGlobals(map file)
constexpr std::uintptr_t kShowMessage = 0x0051e440;           // CLogicThread::ShowMessage(wstring, kind)
constexpr std::uintptr_t kWideFromText = 0x0053ba60;          // std::wstring(const wchar_t*, alloc)
constexpr std::uintptr_t kStartMusic = 0x0053f580;            // CLogicThread::StartMusic(playlist)
constexpr std::uintptr_t kSendGameStatus = 0x00540500;        // CLogicThread::SendGameStatusToLobby
constexpr std::uintptr_t kSoundGetVolume = 0x005ffa30;        // CSoundData::GetVolume
constexpr std::uintptr_t kSetPriority = 0x0060e9d0;           // Win32::CThread::SetPriority
S3RE_CODE_CONSTANT std::uintptr_t kTimerCreate = S3RE_CODE(0x0060d040, Win32_CTimer_Create);           // Win32::CTimer::Create(0, 0, 0)
S3RE_CODE_CONSTANT std::uintptr_t kTimerStartPeriodic = S3RE_CODE(0x0060d3a0, Win32_CTimer_StartPeriodic);    // Win32::CTimer::StartPeriodic(ms)
constexpr std::uintptr_t kListInsert = 0x0060b430;            // WCIsvList::insert(link)
constexpr std::uintptr_t kNoOp = 0x0059f200;                  // (the Watcom exception hooks)
constexpr std::uintptr_t kPostThreadMessage = 0x0060f480;     // Win32::CMessagedThread::PostThreadMessage
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;      // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kLobbyOnline = 0x005dd3a0;           // the lobby's +0xb0 byte
constexpr std::uintptr_t kLobbyGetGroup = 0x00452390;         // lobby client: (result group*, 0)
constexpr std::uintptr_t kGroupMembers = 0x005db530;          // the group's +0x9c (a vector of members)
constexpr std::uintptr_t kGroupDestruct = 0x005dac50;         // LobbyClient::CGroup::~CGroup
constexpr std::uintptr_t kMemberName = 0x005da3b0;            // a copy of the member's name (+0xc)
constexpr std::uintptr_t kMemberLobbyId = 0x00618250;         // the member's +4
constexpr std::uintptr_t kMembersResize = 0x0044d0d0;         // the members vector's resize(n)

// --- values -----------------------------------------------------------------
constexpr std::uint32_t kGameDataBytes = 0x153a128;
constexpr std::uint32_t kComputerPlayerBytes = 0x780;
constexpr std::uint32_t kGameDataCheckLine = 130;
constexpr std::uint32_t kSavedComputerCheckLine = 192;
constexpr std::uint32_t kComputerCheckLine = 354;
constexpr std::uint32_t kWaitGraphicsLock = 7;           // App::WaitTime kinds
constexpr std::uint32_t kThrowOnTimeout = 1;
constexpr std::int32_t kFirstMessageCount = 5;
constexpr std::int32_t kFirstMessageIndex = 4;
constexpr std::uint32_t kRandomMapChunk = 5;
constexpr std::uint32_t kRandomRace = 0xff;
constexpr std::uint32_t kNoSlot = 0xff;
constexpr std::uint32_t kStartSlots = 20;
constexpr std::int32_t kRacesWithAmazons = 4;
constexpr std::int32_t kRacesWithoutAmazons = 3;
constexpr std::uint8_t kSearchGenerationReset = 0xff;
constexpr std::int32_t kObjectiveWarningMinutes = 10;
constexpr std::uint32_t kObjectives = 7;
constexpr std::uint32_t kTimerPeriodMs = 64;
constexpr std::uint32_t kAppMessageLogicStarted = 0x800;
constexpr std::uint32_t kCdTries = 10;
constexpr std::uint32_t kCdRetryMs = 500;
constexpr std::int32_t kNoCampaignMission = 0xff;
constexpr std::int32_t kAllPlaylists = -1;
constexpr std::uint32_t kMinimapSlices = 64;
constexpr std::uint8_t kRevealedDrawFlags = 0x3f;
constexpr std::uint32_t kMemberBytes = 0x54;
constexpr std::uint32_t kLinkBytes = 8;
constexpr std::uint32_t kWholeString = 0xffffffffu;

// The setup's player types (DirkPlayer +0x5c) and the world's
// Player::active they give.
constexpr std::uint32_t kSetupHuman = 1;
constexpr std::uint32_t kSetupComputer = 2;
constexpr std::uint32_t kSetupHuman3 = 3;
constexpr std::int32_t kActiveNone = 0;
constexpr std::int32_t kActiveHuman = 1;
constexpr std::int32_t kActiveComputer = 2;

// The waitable bag's list (+0x3e0, a WCPtrSList<CWin32Waitable>): the
// fields the inlined append uses.
struct WaitableList {
    std::uint32_t vtable;          // +0x00
    std::uint32_t list_04;         // +0x04 0x7f from the constructor
    std::uint32_t tail;            // +0x08 the last link (the list is circular through it)
    std::uint32_t entries;         // +0x0c
    std::uint32_t allocator;       // +0x10 a fastcall link allocator (size), or null for operator new
    std::uint32_t deallocator;     // +0x14
};
static_assert(sizeof(WaitableList) == 0x18);
struct WaitableLink {
    std::uint32_t next;
    std::uint32_t waitable;
};

// The lobby group's member vector (LobbyClient::CGroup +0x9c): a Watcom
// ordered vector of 0x54-byte members.
struct MemberVector {
    void* const* vtable;     // +0x00 slot 1: (0), called when an empty vector is first indexed
    std::uint32_t unk04;
    std::uint8_t* data;      // +0x08
    std::uint32_t capacity;  // +0x0c (0: grow with resize(1) first)
    std::uint32_t unk10;
    std::uint32_t count;     // +0x14
};

// A LobbyClient::CGroup returned by value into OnStart's frame (its size is
// not known; the frame has 0x11c bytes for it).
struct LobbyGroup {
    std::uint8_t bytes[0x11c];
};

// --- call helpers -----------------------------------------------------------
template <typename... Args>
std::uint32_t Call(std::uintptr_t address, const void* self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

template <typename T>
std::uint32_t U(T* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

template <typename T = void>
T* P(std::uint32_t value) {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(value));
}

GameSettings* Settings() {
    return &g_gameSettings.get();
}

void ThrowOutOfMemory(const char* what, std::uint32_t line) {
    S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(what, texts::kLogicInitFile.c_str(), line);
}

// framework::EraseAndFree with the erase's EH state (states 6, 7, 9): the
// string freed with _Tidy_free (0x401d20) if the erase throws.
void EraseAndFreeUnwinding(String* s) {
    framework::UndoOnUnwind([&] { msvc6::detail::Erase(s, 0, msvc6::detail::Npos()); },
                            [&] { msvc6::String_TidyFree(s, nullptr); });
    msvc6::String_Tidy(s, nullptr, 1);
}

// `body`, with the complete string `s` destroyed (~string) while an
// exception from it unwinds (states 4, 8).
template <typename Body>
void WithStringLive(String* s, Body body) {
    framework::UndoOnUnwind(body, [&] { msvc6::String_Destroy(s, nullptr); });
}

// `construct(block)` on a new'd block (not null), the block freed with
// operator delete while an exception from the constructor unwinds (states
// 1, 2, 10).
template <typename Construct>
std::uint32_t ConstructOrFree(void* block, Construct construct) {
    std::uint32_t result = 0;
    framework::UndoOnUnwind([&] { result = construct(); }, [&] { msvc6::GameOperatorDelete(block); });
    return result;
}

Player& PlayerOf(CGameData* world, std::uint32_t i) {
    return world->players[i];
}

// ShowMessage(wstring(text), 0): the wide string is built in the argument
// slot and destroyed by ShowMessage.
void ShowWideText(CLogicThread* self, const GameWideText& text) {
    const std::uint8_t allocator = 0;  // (an unrelated frame byte in the original; not kept)
    WString wide;
    using FromTextFn = WString*(__fastcall*)(WString*, void*, const void*, const std::uint8_t*);
    S3RE_CALL_AS(kWideFromText, msvc6::WString_FromWcs, FromTextFn)(&wide, nullptr, text.c_str(), &allocator);
    S3RE_CALL(kShowMessage, CLogicThread_ShowMessage)(self, nullptr, wide, 0);
}

// "LOGIC: Reading Player %i, %i, %i, %i" (index, type, party, race): the
// getters are called race first, as the original pushes them.
void LogReadingPlayer(const DirkPlayer* setup, std::uint32_t i) {
    const std::uint32_t race = Call(CallAddress(S3RE_CALL(kSetupRace, GetMemberDword64)), setup);
    const std::uint32_t party = Call(CallAddress(S3RE_CALL(kSetupParty, GetMemberDword14)), setup);
    const std::uint32_t type = Call(CallAddress(S3RE_CALL(kSetupType, GetMemberDword5C)), setup);
    GameDebugLog(texts::kReadingPlayer, i, type, party, race);
}

// Player::active from the setup's type (1 and 3: human, 2: computer).
void SetPlayerKind(CGameData* world, const DirkPlayer* setup, std::uint32_t i) {
    const std::uint32_t type = Call(CallAddress(S3RE_CALL(kSetupType, GetMemberDword5C)), setup);
    if (type == kSetupHuman || Call(CallAddress(S3RE_CALL(kSetupType, GetMemberDword5C)), setup) == kSetupHuman3) {
        PlayerOf(world, i).active = kActiveHuman;
    } else if (Call(CallAddress(S3RE_CALL(kSetupType, GetMemberDword5C)), setup) == kSetupComputer) {
        PlayerOf(world, i).active = kActiveComputer;
    } else {
        PlayerOf(world, i).active = kActiveNone;
    }
}

// A computer player for player i (operator new 0x780, its constructor with
// "first computer" = the world's flag15394b0 not set yet); null: out of
// memory at `line`. The flag is set afterwards.
std::uint32_t NewComputerPlayer(CLogicThread* self, std::uint32_t i, std::uint32_t line) {
    void* block = msvc6::GameOperatorNew(kComputerPlayerBytes);
    std::uint32_t computer = 0;
    if (block != nullptr) {
        CGameData* world = self->world;
        const std::uint32_t first = world->flag15394b0 == 0 ? 1 : 0;
        computer = ConstructOrFree(block, [&] { return Call(CallAddress(S3RE_CALL(kComputerConstruct, CComputerPlayer_Construct)), block, U(world), U(self->toNet), i, first); });
    }
    self->computer_players[i] = computer;
    if (computer == 0) {
        ThrowOutOfMemory(texts::kLpComputer.c_str(), line);
    }
    return computer;
}

// 1. 0x53ca0a..0x53cb2f.
void ResetGameState(CLogicThread* self) {
    Call(CallAddress(S3RE_CALL(kGameThreadOnStart, DirectX_CGameThread_OnStart)), self);
    for (std::uint8_t& flag : self->player_flags) {
        flag = 0;
    }
    g_scrollMode = static_cast<std::int32_t>(Call(CallAddress(S3RE_CALL(kConfigScrollMode, GameConfig_Dword78)), &g_config.get()));
    g_scrollSpeed = static_cast<std::int32_t>(Call(CallAddress(S3RE_CALL(kConfigScrollSpeed, GameConfig_Dword7C)), &g_config.get()) << 2);
    g_configDword80 = static_cast<std::int32_t>(Call(CallAddress(S3RE_CALL(kConfigDword80, GameConfig_Dword80)), &g_config.get()));
    g_placeOneBuilding = 1;
    g_minimapMode = 2;
    g_minimapShowBuildings = 1;
    g_minimapShowSettlers = 1;
    g_revealMap = 0;
    self->pause_state = 0;
    g_worldUpdateDisabled = 0;
    g_victoryProtectActive = 0;
    g_global7deb50 = 0;
    g_lastSaveTick = 0;
    g_showBuildCosts = 1;
    g_flag7deb48 = 1;
    self->game_finished = 0;
    self->save_request_tick = 0;
    self->save_failures = 0;
    self->save_acks = 0;
    g_simulationPaused = 0;
    self->message_count = kFirstMessageCount;
    self->message_index = kFirstMessageIndex;
    for (MessageLine& line : self->messages) {
        line.lifetime = 0;
    }
    self->tick = 0;
    self->panel_value_count = 0;
    self->published_panel_values = 0;
    void* lock = g_graphicsDataLock.get();
    const auto wait = reinterpret_cast<std::uint32_t(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t)>(
        (*static_cast<void* const* const*>(lock))[0]);
    const std::uint32_t timeout = S3RE_CALL(kWaitTime, App_WaitTime)(kWaitGraphicsLock);
    wait(g_graphicsDataLock.get(), nullptr, timeout, kThrowOnTimeout);
}

// 2. 0x53cb31..0x53cb7f.
void CreateWorld(CLogicThread* self) {
    void* block = msvc6::GameOperatorNew(kGameDataBytes);
    CGameData* world = nullptr;
    if (block != nullptr) {
        world = P<CGameData>(ConstructOrFree(block, [&] { return Call(CallAddress(S3RE_CALL(kGameDataConstruct, CGameData_Construct)), block); }));
    }
    self->world = world;
    if (world == nullptr) {
        ThrowOutOfMemory(texts::kLpGameData.c_str(), kGameDataCheckLine);
    }
}

// 3a. 0x53cba1..0x53cdf4: a savegame.
void StartFromSavegame(CLogicThread* self, DirkPlayer* setup) {
    Call(CallAddress(S3RE_CALL(kLoadSaveGame, CLogicThread_LoadSaveGame)), self, Call(CallAddress(S3RE_CALL(kSettingsMapFile, GetMemberDword84)), Settings()));
    self->tick = g_gameTick.get();
    const std::uint32_t tickAgain = g_gameTick.get();  // (read again, as the original does)
    g_lastSaveTick = tickAgain;
    for (std::uint32_t i = 0; i < Call(CallAddress(S3RE_CALL(kSettingsPlayerCount, DirkPlayer_RequestedRace)), Settings()); ++i) {
        Call(CallAddress(S3RE_CALL(kSetupAssign, DirkPlayer_Assign)), setup, Call(CallAddress(S3RE_CALL(kSettingsPlayerSetup, GameSettings_PlayerSetup)), Settings(), i));
        LogReadingPlayer(setup, i);
        SetPlayerKind(self->world, setup, i);
    }
    for (std::uint32_t i = 0; i < layout::kPlayers; ++i) {
        Call(CallAddress(S3RE_CALL(kSetupAssign, DirkPlayer_Assign)), setup, Call(CallAddress(S3RE_CALL(kSettingsPlayerSetup, GameSettings_PlayerSetup)), Settings(), i));
        if (PlayerOf(self->world, i).active != kActiveNone) {
            PlayerOf(self->world, i).team = static_cast<std::int32_t>(Call(CallAddress(S3RE_CALL(kSetupParty, GetMemberDword14)), setup));
            PlayerOf(self->world, i).net_slot = static_cast<std::int32_t>(Call(CallAddress(S3RE_CALL(kSetupNetId, GetMemberDword10)), setup));
            CGameData* world = self->world;
            world->player_races[i] = world->players[i].race;
        }
        if (PlayerOf(self->world, i).active != kActiveComputer) {
            self->computer_players[i] = 0;
            continue;
        }
        if (self->world->objectives_enabled != 0) {
            continue;  // (computer_players[i] is left as it is)
        }
        const std::uint32_t computer = NewComputerPlayer(self, i, kSavedComputerCheckLine);
        Call(CallAddress(S3RE_CALL(kAiLoadGlobals, AI_LoadGlobals)), P(computer), Call(CallAddress(S3RE_CALL(kSettingsMapFile, GetMemberDword84)), Settings()));
        self->world->flag15394b0 = 1;
    }
    self->world->search_generation = kSearchGenerationReset;
    Call(CallAddress(S3RE_CALL(kNextSearchGeneration, CGameData_NextSearchGeneration)), self->world);
    Call(CallAddress(S3RE_CALL(kSettingsDeleteMapFile, GameSettings_DeleteMapFile)), Settings());
}

// 3b, 0x53cf6e..0x53cfee: a player's race; 0xff draws one.
std::int32_t ChooseRace(CLogicThread* self, const DirkPlayer* setup) {
    if (Call(CallAddress(S3RE_CALL(kSetupRace, GetMemberDword64)), setup) != kRandomRace) {
        return static_cast<std::int32_t>(Call(CallAddress(S3RE_CALL(kSetupRace, GetMemberDword64)), setup));
    }
    if (static_cast<std::uint8_t>(Call(CallAddress(S3RE_CALL(kSettingsAmazons, GameSettings_RandomRaceAmazons)), Settings())) != 0) {
        const auto draw = static_cast<std::int32_t>(Call(CallAddress(S3RE_CALL(kRandom, CGameData_Random)), self->world) & 0xffff);
        return draw % kRacesWithAmazons;
    }
    const auto draw = static_cast<std::int32_t>(Call(CallAddress(S3RE_CALL(kRandom, CGameData_Random)), self->world) & 0xffff);
    return draw % kRacesWithoutAmazons;
}

// 3b, 0x53ce77..0x53d07a: the players of a map.
void ReadMapPlayers(CLogicThread* self, DirkPlayer* setup, std::uint32_t* slotToPlayer) {
    for (std::uint32_t i = 0; i < Call(CallAddress(S3RE_CALL(kSettingsPlayerCount, DirkPlayer_RequestedRace)), Settings()); ++i) {
        Call(CallAddress(S3RE_CALL(kSetupAssign, DirkPlayer_Assign)), setup, Call(CallAddress(S3RE_CALL(kSettingsPlayerSetup, GameSettings_PlayerSetup)), Settings(), i));
        LogReadingPlayer(setup, i);
        SetPlayerKind(self->world, setup, i);
        if (PlayerOf(self->world, i).active == kActiveNone) {
            continue;
        }
        PlayerOf(self->world, i).team = static_cast<std::int32_t>(Call(CallAddress(S3RE_CALL(kSetupParty, GetMemberDword14)), setup));
        PlayerOf(self->world, i).net_slot = static_cast<std::int32_t>(Call(CallAddress(S3RE_CALL(kSetupNetId, GetMemberDword10)), setup));
        const std::int32_t race = ChooseRace(self, setup);
        PlayerOf(self->world, i).race = race;
        CGameData* world = self->world;
        world->player_races[i] = world->players[i].race;
        std::uint32_t slot = 0;  // (written by SavedValues)
        Player& player = PlayerOf(self->world, i);
        Call(CallAddress(S3RE_CALL(kSetupSavedValues, DirkPlayer_SavedValues)), setup, U(&slot), U(&player.start_x), U(&player.start_y));
        if (slot < kStartSlots) {
            slotToPlayer[slot] = i;
        }
        if (Call(CallAddress(S3RE_CALL(kSetupNetId, GetMemberDword10)), setup) == self->setup_3b8) {
            self->world->local_player = static_cast<std::int32_t>(i);
        }
    }
}

// The inlined Watcom operator[] of the member vector (0x53d15d..0x53d1c8,
// again at 0x53d356..0x53d3b7): an index outside 0..count-1 is clamped (an
// empty vector first grows to one entry); the member's address.
std::uint8_t* MemberAt(MemberVector* members, std::int32_t index) {
    std::int32_t at = index;
    const std::uint32_t count = members->count;
    if (index < 0 || index > static_cast<std::int32_t>(count - 1)) {
        if (count == 0) {
            Call(CallAddress(S3RE_CALL(kNoOp, NoOp)), members);
            Call(CallAddress(S3RE_CALL(kNoOp, NoOp)), members);
            bool grown = true;
            if (members->capacity == 0) {
                grown = Call(CallAddress(S3RE_CALL(kMembersResize, watcom::LobbyPlayerVector_BareResize)), members, 1) != 0;
                if (grown && members->count > 1) {
                    members->count = 1;
                }
            }
            if (grown) {
                Call(U(members->vtable[1]), members, 0);
                members->count = 1;
            }
            at = 0;
        } else {
            at = index < 0 ? 0 : static_cast<std::int32_t>(count - 1);
            Call(CallAddress(S3RE_CALL(kNoOp, NoOp)), members);
        }
    }
    return members->data + static_cast<std::uint32_t>(at) * kMemberBytes;
}

// The inlined string compare of 0x53d1e4..0x53d22c: true when the texts
// differ. `name`'s text is c_str() (the static "" without a buffer), the
// member's its raw pointer.
bool NamesDiffer(const String* name, const String* memberName) {
    const char* left = msvc6::detail::CStr(name);
    const std::uint32_t leftLength = name->len;
    const char* right = memberName->ptr;
    const std::uint32_t rightLength = memberName->len;
    const std::uint32_t n = rightLength < leftLength ? rightLength : leftLength;
    for (std::uint32_t k = 0; k < n; ++k) {
        if (right[k] != left[k]) {
            return true;
        }
    }
    return rightLength != leftLength;
}

// 0x53d0af..0x53d3fd: the lobby id of human player i.
void ReadLobbyId(CLogicThread* self, std::uint32_t i) {
    if (self->lobby == nullptr || static_cast<std::uint8_t>(Call(CallAddress(S3RE_CALL(kLobbyOnline, LobbyClient_CLobbyClient_IsLoggedIn)), self->lobby)) == 0 ||
        PlayerOf(self->world, i).active != kActiveHuman) {
        return;
    }
    LobbyGroup group;
    Call(CallAddress(S3RE_CALL(kLobbyGetGroup, game::ui::CLobbyManager_GetStateGroup)), self->lobby_client, U(&group), 0);
    framework::UndoOnUnwind(  // state 3
        [&] {
            self->player_flags[i] = 1;
            std::int32_t found = 0;
            auto members = [&group]() { return P<MemberVector>(Call(CallAddress(S3RE_CALL(kGroupMembers, LobbyClient_CGroup_GetVector9c)), &group)); };
            if (members()->count > 0) {
                for (;;) {
                    String name;
                    const DirkPlayer* setup = P<DirkPlayer>(Call(CallAddress(S3RE_CALL(kSettingsPlayerSetup, GameSettings_PlayerSetup)), Settings(), i));
                    const String* playerName = P<String>(Call(CallAddress(S3RE_CALL(kSetupName, LobbyClient_CGroup_GetText)), setup, U(&name)));
                    bool differ = false;
                    WithStringLive(&name, [&] {  // state 4
                        std::uint8_t* member = MemberAt(members(), found);
                        String memberName;
                        const String* nameOfMember = P<String>(Call(CallAddress(S3RE_CALL(kMemberName, LobbyClient_CPlayer_GetName)), member, U(&memberName)));
                        differ = NamesDiffer(playerName, nameOfMember);
                        EraseAndFreeUnwinding(&memberName);  // state 6
                    });
                    EraseAndFreeUnwinding(&name);  // state 7
                    if (!differ) {
                        break;
                    }
                    ++found;
                    if (static_cast<std::uint32_t>(found) >= members()->count) {
                        break;
                    }
                }
            }
            if (static_cast<std::uint32_t>(found) < members()->count) {
                std::uint8_t* member = MemberAt(members(), found);
                self->world->per_player_1195d7c[i] = static_cast<std::int32_t>(Call(CallAddress(S3RE_CALL(kMemberLobbyId, Folded_GetMember4)), member));
            }
            Call(CallAddress(S3RE_CALL(kSettingsOption2A, GameSettings_Option2A)), Settings());
        },
        [&] { Call(CallAddress(S3RE_CALL(kGroupDestruct, LobbyClient_CGroup_Destroy)), &group); });
    Call(CallAddress(S3RE_CALL(kGroupDestruct, LobbyClient_CGroup_Destroy)), &group);
}

// 3b, 0x53d0af..0x53d5a3: per player slot of a map.
void SetUpMapPlayerSlots(CLogicThread* self) {
    for (std::uint32_t i = 0; i < layout::kPlayers; ++i) {
        ReadLobbyId(self, i);
        String name;
        const DirkPlayer* setup = P<DirkPlayer>(Call(CallAddress(S3RE_CALL(kSettingsPlayerSetup, GameSettings_PlayerSetup)), Settings(), i));
        Call(CallAddress(S3RE_CALL(kSetupName, LobbyClient_CGroup_GetText)), setup, U(&name));
        WithStringLive(&name, [&] {  // state 8
            GameDebugLog(texts::kSlotLobbyId, i, self->world->per_player_1195d7c[i], msvc6::detail::CStr(&name));
        });
        EraseAndFreeUnwinding(&name);  // state 9
        if (PlayerOf(self->world, i).active != kActiveComputer) {
            self->computer_players[i] = 0;
            continue;
        }
        NewComputerPlayer(self, i, kComputerCheckLine);
        self->world->flag15394b0 = 1;
    }
}

// 3b. 0x53cdf9..0x53d5da: a map.
void StartFromMap(CLogicThread* self, DirkPlayer* setup, void* mapFile, std::uint32_t* slotToPlayer) {
    const auto* chunk = P<const std::uint8_t>(Call(CallAddress(S3RE_CALL(kGetChunk, CMapFile_GetChunk)), mapFile, kRandomMapChunk, 0));
    if (chunk != nullptr) {
        struct RandomMapChunk {
            std::uint8_t header[8];
            std::uint32_t size;      // +0x08
            std::uint8_t unk0c[4];
            std::uint32_t symmetry;  // +0x10
            std::uint32_t seed;      // +0x14 GenerateRandomMap's seed
        };
        const auto* random = reinterpret_cast<const RandomMapChunk*>(chunk);
        // (The original reloads only AX after the DebugLog; DebugLog keeps
        // every register, so the whole dword is passed.)
        GameDebugLog(texts::kCreateRandomWorld, random->seed, random->size, random->symmetry);
        Call(CallAddress(S3RE_CALL(kGenerateRandomMap, CGameData_GenerateRandomMap)), self->world, random->seed, random->size, random->symmetry);
        Call(CallAddress(S3RE_CALL(kReleaseChunk, CMapFile_ReleaseChunk)), mapFile, kRandomMapChunk, 0);
    }
    Call(CallAddress(S3RE_CALL(kSeedRandom, CGameData_SeedRandom)), self->world, Call(CallAddress(S3RE_CALL(kSettingsRandomSeed, GameSettings_GetRandomSeed)), Settings()));
    GameDebugLog(texts::kGameLogicSeed, Call(CallAddress(S3RE_CALL(kSettingsRandomSeed, GameSettings_GetRandomSeed)), Settings()) & 0xffff);
    ReadMapPlayers(self, setup, slotToPlayer);
    Call(CallAddress(S3RE_CALL(kLoadMap, CGameData_LoadMap)), self->world, U(mapFile), U(slotToPlayer));
    Call(CallAddress(S3RE_CALL(kInitAfterMapLoad, CGameData_InitAfterMapLoad)), self->world);
    SetUpMapPlayerSlots(self);
    Call(CallAddress(S3RE_CALL(kSettingsDeleteMapFile, GameSettings_DeleteMapFile)), Settings());
    Call(CallAddress(S3RE_CALL(kRecountPlayerGoods, CGameData_RecountPlayerGoods)), self->world);
    self->world->objectives_enabled = static_cast<std::uint8_t>(Call(CallAddress(S3RE_CALL(kSettingsGoodsObjective, GameSettings_GoodsObjective)), Settings()));
    Call(CallAddress(S3RE_CALL(kChooseObjectives, CGameData_ChooseNewGameObjectives)), self->world);
}

// 4. 0x53d5df..0x53d72e.
void LogGameSetup(CLogicThread* self) {
    CGameData* world = self->world;
    if (world->players[world->local_player].map_revealed != 0) {
        g_revealMap = 1;
        GameDebugLog(texts::kOptionViewAllSet);
    } else {
        GameDebugLog(texts::kOptionViewAllNot);
    }
    if (self->world->objectives_enabled != 0) {
        GameDebugLog(texts::kObjectivesEnabled, self->world->objective_timeout);
        self->world->end_warning_minutes = kObjectiveWarningMinutes;
        for (std::uint32_t k = 0; k < kObjectives; ++k) {
            GameDebugLog(texts::kObjectiveGood, k, static_cast<std::uint32_t>(self->world->objectives[k]));
        }
    } else {
        GameDebugLog(texts::kObjectivesDisabled);
    }
    self->world->warmap_max_player = 0;
    for (std::uint32_t i = 0; i < layout::kPlayers; ++i) {
        CGameData* w = self->world;
        const auto team = static_cast<std::uint32_t>(w->players[i].team);
        if (team > w->warmap_max_player) {
            w->warmap_max_player = team;
        }
    }
    GameDebugLog(texts::kEverythingFine, self->world->local_player);
    GameDebugLog(texts::kPlayerTableHeader);
    for (std::uint32_t i = 0; i < layout::kPlayers; ++i) {
        const Player& p = self->world->players[i];
        GameDebugLog(texts::kPlayerTableRow, p.active, p.team, p.race, p.start_x, p.start_y);
    }
}

// 5, 0x53d766..0x53d7f5: the inlined WCPtrSList append of a waitable.
void AppendWaitable(WaitableList* list, std::uint32_t waitable) {
    WaitableLink* link;
    if (list->allocator != 0) {
        link = P<WaitableLink>(reinterpret_cast<std::uint32_t(__fastcall*)(std::uint32_t)>(
            static_cast<std::uintptr_t>(list->allocator))(kLinkBytes));
    } else {
        link = static_cast<WaitableLink*>(msvc6::GameOperatorNew(kLinkBytes));
    }
    if (link == nullptr) {
        Call(CallAddress(S3RE_CALL(kNoOp, NoOp)), list);
        return;
    }
    link->next = 0;
    link->waitable = waitable;
    Call(CallAddress(S3RE_CALL(kListInsert, WCIsvList_Insert)), list, U(link));
    list->tail = U(link);
}

// 5. 0x53d72e..0x53d836.
void StartTimers(CLogicThread* self) {
    self->volume = static_cast<std::int32_t>(Call(CallAddress(S3RE_CALL(kSoundGetVolume, CSoundData_GetVolume)), g_soundData.get()));
    Call(CallAddress(S3RE_CALL(kSetPriority, Win32_CThread_SetPriority)), self, 1);
    Call(kTimerCreate, self->timer, 0, 0, 0);
    Call(kTimerStartPeriodic, self->timer, kTimerPeriodMs);
    auto* list = reinterpret_cast<WaitableList*>(self->wait_set + 4);
    AppendWaitable(list, U(self->timer));
    AppendWaitable(list, U(self->draw_request_event));
    Call(CallAddress(S3RE_CALL(kPostThreadMessage, Win32_CMessagedThread_PostThreadMessage)), g_app.get() + 0xc, kAppMessageLogicStarted, self->setup_3a8, 0);  // raw-ok: the app's message thread part
    self->caption_format = 0;
    self->caption_text = -1;
    self->tooltip = 0xffffffffu;
    self->hover_state = 0;
    self->idle_steps = 0;
    self->pending_ui_refresh = 0;
    self->unk068 = 0;
    self->unk06c = -1;
    self->unk668 = 0;
}

// 6. 0x53d836..0x53d99f.
void CheckCd(CLogicThread* self) {
    if (g_worldUpdateDisabled == 0) {
        for (std::uint32_t tries = 0; tries < kCdTries; ++tries) {
            if (static_cast<std::uint8_t>(Call(CallAddress(S3RE_CALL(kConfigHasCd, GameConfig_FindCDByValue)), &g_config.get(), g_cdTriedFirst.get())) != 0) {
                break;
            }
            g_importSleep.get()(kCdRetryMs);
        }
        if (static_cast<std::uint8_t>(Call(CallAddress(S3RE_CALL(kConfigHasCd, GameConfig_FindCDByValue)), &g_config.get(), g_installedCd.get())) == 0) {
            g_gameOutcome = 0;
            ShowWideText(self, texts::kWideNeedsCd);
            if ((g_cdUnk20.get() & g_installedCd.get()) == 0) {
                ShowWideText(self, texts::kWideInsertCd1);
            } else if ((g_cdUnk1c.get() | g_cdTriedFirst.get()) == 1) {
                ShowWideText(self, texts::kWideInsertCd2);
            } else if ((g_cdUnk1c.get() | g_cdTriedFirst.get()) == 2) {
                ShowWideText(self, texts::kWideInsertMissionCd);
            } else {
                ShowWideText(self, texts::kWideInsertCd);
            }
        }
    }
    if (static_cast<std::uint8_t>(Call(CallAddress(S3RE_CALL(kSettingsIsMultiplayer, GameSettings_IsMultiplayer)), Settings())) != 0 &&
        g_campaignMission == kNoCampaignMission) {
        g_campaignMission = 0;
        g_gameOutcome = 0;
        ShowWideText(self, texts::kWideInvalidCd);
        ShowWideText(self, texts::kWideInsertCorrectCd);
    }
}

// 7, 0x53d9df..0x53da65: with g_worldUpdateDisabled, the revealed map: every
// tile of the map_size x map_size square gets draw flags 0x3f (16-bit
// counters as in the original; the tile's byte offset computed in 32 bits).
void RevealWholeMap(CLogicThread* self) {
    for (std::int16_t a = 0; a < static_cast<std::int32_t>(self->world->map_size); ++a) {
        for (std::int16_t b = 0; b < static_cast<std::int32_t>(self->world->map_size); ++b) {
            TileAtOffset(self->world, TileOffset(static_cast<std::uint32_t>(static_cast<std::int32_t>(a)),
                                                 static_cast<std::uint32_t>(static_cast<std::int32_t>(b))))
                .draw_flags = kRevealedDrawFlags;
        }
    }
    self->world->minimap_ready = 1;
    for (std::uint32_t slice = 0; slice < kMinimapSlices; ++slice) {
        Call(CallAddress(S3RE_CALL(kUpdateMinimapSlice, CGameData_UpdateMinimapSlice)), self->world, slice);
    }
    Call(CallAddress(S3RE_CALL(kUpdateAllBorderFlags, CGameData_UpdateAllBorderFlags)), self->world);
}

}  // namespace

using OnStartFn = void(__fastcall*)(CLogicThread* self, void* edx);
void __fastcall CLogicThread_OnStart(CLogicThread* self, void* edx);

S3RE_HOOK(0x0053c9e0, CLogicThread_OnStart, OnStartFn, Original_CLogicThread_OnStart, CLogicThread_OnStart);

// Purpose: Starts the logic thread: builds the game's world from the
// savegame, random map or map chosen in the menus, sets up the players and
// computer players, starts the 64 ms tick timer and the music.
void __fastcall CLogicThread_OnStart(CLogicThread* self, void* /*edx*/) {
    DirkPlayer setup;
    Call(CallAddress(S3RE_CALL(kSetupConstruct, DirkPlayer_Construct)), &setup);
    framework::UndoOnUnwind(  // state 0
        [&] {
            ResetGameState(self);
            std::uint32_t slotToPlayer[kStartSlots];
            for (std::uint32_t& player : slotToPlayer) {
                player = kNoSlot;
            }
            CreateWorld(self);
            void* mapFile = P(Call(CallAddress(S3RE_CALL(kSettingsMapFile, GetMemberDword84)), Settings()));
            if (static_cast<std::uint8_t>(Call(CallAddress(S3RE_CALL(kSettingsIsSavegame, GameSettings_IsSavegame)), Settings())) != 0) {
                StartFromSavegame(self, &setup);
            } else {
                StartFromMap(self, &setup, mapFile, slotToPlayer);
            }
            LogGameSetup(self);
            StartTimers(self);
            CheckCd(self);
            if (static_cast<std::uint8_t>(Call(CallAddress(S3RE_CALL(kConfigRandomMusic, GameConfig_Byte5F)), &g_config.get())) != 0) {
                Call(CallAddress(S3RE_CALL(kStartMusic, CLogicThread_StartMusic)), self, kAllPlaylists);
            } else {
                CGameData* world = self->world;
                Call(CallAddress(S3RE_CALL(kStartMusic, CLogicThread_StartMusic)), self, world->players[world->local_player].race);
            }
            if (g_worldUpdateDisabled != 0) {
                RevealWholeMap(self);
            }
            Call(CallAddress(S3RE_CALL(kSendGameStatus, CLogicThread_SendGameStatusToLobby)), self, 1);
            GameDebugLog(texts::kLogicInitDone);
        },
        [&] { Call(CallAddress(S3RE_CALL(kSetupDestruct, DirkPlayer_Destruct)), &setup); });
    Call(CallAddress(S3RE_CALL(kSetupDestruct, DirkPlayer_Destruct)), &setup);
}

}  // namespace s3re::game

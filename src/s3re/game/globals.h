#pragma once

// Global variables of S3.EXE (its .data section, plus a few import slots).
// One typed declaration per global, the only place its address appears
// (see game/global_access.h for the mechanism; tables are in game/tables.h,
// strings in game/texts.h). re/globals.csv records what is known about each
// one, with the evidence. Names and meanings are ours; "unk" or the address
// in a name means the purpose is not known yet.
//
// Record types used here are forward-declared; include their header
// (layout.h, ai_layout.h, gfx_layout.h, game_settings_layout.h,
// settler_groups.h) to use the
// fields.

#include "game/global_access.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

struct GameSettings;  // game_settings_layout.h
struct CGameData;
struct SettlerGroups;

namespace framework {
struct CStructuredException;  // framework/structured_exception.h
}  // namespace framework

namespace ai {
struct AiAgentData;
struct AiArmyState;
struct AiCommandSender;
struct AiGroupOrders;
struct AiLandEvaluation;
struct AiPlayerData;
struct AiPlayerSetup;
struct AiToolAndWorker;
struct AiVector;
struct ComputerPlayer;
struct SiteTreeNode;
}  // namespace ai

namespace gfx {
struct CGraphicsData;
}  // namespace gfx

#pragma pack(push, 1)

// The statistics part of a player info record (+0x18..+0x44): eleven dwords
// that savegames copy as a block and the end-of-game screen shows. The
// simulation counts into +0x24..+0x40 during the game, CLogicThread::
// FinishGame 0x53e720 computes the score from them. Offsets below are the
// record's (PlayerInfo); was g_playerTallies 0x7acfd4 (= +0x2c), a view
// that started in the middle of the record.
struct PlayerStatistics {
    std::int32_t team;              // +0x18 the player's team (Player +0x0c; InitPlayerInfo 0x4fd0d0)
    std::int32_t player;            // +0x1c the player's index (InitPlayerInfo)
    std::int32_t score;             // +0x20 final score, computed by FinishGame
    std::int32_t houses_left;       // +0x24 +1 per settler leaving its house (job 0x64, 0x4eef09); counts twice
    std::int32_t materials_used;    // +0x28 +1 per board or stone a builder builds in (BuilderBuild, job 0x12)
    std::int32_t meals;             // +0x2c +1 per food a miner eats (MinerJobFood 0x4f9b80)
    std::int32_t ore_found;         // +0x30 +1 per successful dig (MinerJobDig 0x4fa220)
    std::int32_t points;            // +0x34 gold bars (+1 race 1, else +2), resource 0x40 by race 1 (+4),
                                    //       UpdateSettlers (+2); halved by FinishGame after the score
    std::int32_t offerings;         // +0x38 temples: +8 by BuildingDone 0x4dbc50 for a finished temple, the
                                    //       offerings counted by UpdateEconomy; mission goals test it
    std::int32_t soldiers_trained;  // +0x3c +1 per soldier recruited at a barracks (job 0x8a); counts twice
    std::int32_t kills;             // +0x40 UpdateSoldier: +1 per settler a soldier kills, +5 for a seven-tile
                                    //       target; counts five times

    // The eleven dwords in record order (the savegame copy, the tests).
    std::int32_t* words() { return &team; }
    const std::int32_t* words() const { return &team; }
};
static_assert(sizeof(PlayerStatistics) == 11 * 4);

// One entry of the player info table (g_playerInfo): 20 entries of 0x44
// bytes. Savegames store it in chunk 1 (SavedPlayerInfo, the name as 0x100
// characters).
struct PlayerInfo {
    std::int32_t unk00;          // +0x00
    std::int32_t rank;           // +0x04 the final rank 1..20, 0 = not ranked yet (FinishGame)
    msvc6::String name;          // +0x08 the player's name
    PlayerStatistics stats;      // +0x18..+0x44
};
static_assert(offsetof(PlayerInfo, name) == 0x08);
static_assert(offsetof(PlayerInfo, stats) == 0x18);
static_assert(offsetof(PlayerInfo, stats) + offsetof(PlayerStatistics, meals) == 0x2c);
static_assert(offsetof(PlayerInfo, stats) + offsetof(PlayerStatistics, offerings) == 0x38);
static_assert(offsetof(PlayerInfo, stats) + offsetof(PlayerStatistics, kills) == 0x40);
static_assert(sizeof(PlayerInfo) == 0x44);

// The configuration read from the registry at startup (g_config;
// Dirk\DGlobals.cpp). Size not known.
struct GameConfig {
    std::uint8_t serial_unencoded;     // +0x00 the serial was read without its seed (GameConfig::ReadSerial
                                       //       0x40fb40); GameConfig::WriteSerial 0x40ff70 then stores it
                                       //       encoded under a new seed and clears this
    std::uint8_t unk001[3];
    msvc6::String serial;              // +0x04 the serial number (ReadSerial / WriteSerial; copied out by
                                       //       GameConfig::SerialNumber 0x411a90)
    msvc6::String player_name;         // +0x14 registry "Playername" (set by 0x412130, its address from 0x412120)
    std::uint8_t clan_flag;            // +0x24 registry "ClanFlag" (0x412270 / 0x412280)
    std::uint8_t unk025[3];
    std::uint32_t dword28;             // +0x28 (0x4120a0 / 0x4120b0; 14 readers)
    std::uint32_t dword2c;             // +0x2c (set by 0x4120c0)
    std::uint8_t has_direct_draw;      // +0x30 DirectDraw works (GameConfig::DetectDirectX; getter 0x4120d0, checked
                                       //       by CConsoleThread::OnStart)
    std::uint8_t has_direct_sound;     // +0x31 DirectSound works (DetectDirectX)
    std::uint8_t unk032[2];
    std::uint32_t directplay;          // +0x34 non-zero when DirectPlay 6 is installed (0x4120e0; DetectDirectX
                                       //       stores the dword the DirectPlay object's +4 getter returns)
    std::uint8_t has_direct_input;     // +0x38 the DirectInput mouse works (DetectDirectX; getter 0x4120f0, checked
                                       //       by CConsoleThread::OnStart)
    std::uint8_t byte39;               // +0x39 (0x412100)
    std::uint8_t unk03a[2];
    std::uint8_t object3c[0x58 - 0x3c];  // +0x3c its address from 0x412110
    std::uint8_t bytes58[8];           // +0x58..+0x5f flags (0x412290 .. 0x412820; +0x5c set by 0x4122f0);
                                       //       +0x59 registry "GDIMouse", +0x5c "WaitVBlank"
    std::uint8_t unk060[4];            // +0x60 registry "Intro" (a byte)
    std::uint32_t notification_level;  // +0x64 notifications shown if their level >= 9 - this (GetMemberDword64)
    std::uint32_t game_zone_selection; // +0x68 registry "GameZoneSelection"; read and set by the lobby dialogs
                                       //       (0x413b60 / 0x413b70)
    std::uint8_t first_logon;          // +0x6c registry "FirstLogon" (0x412800)
    std::uint8_t unk06d[3];
    std::uint32_t screen_layout;       // +0x70 0/1/2 = 640x480/800x600/1024x768 (CDrawer::ApplyScreenLayout 0x4c6d40)
    std::uint32_t dwords74[9];         // +0x74..+0x94 (getters 0x412300 .. 0x412370; +0x88 has none)
    std::uint8_t byte98;               // +0x98 set by 0x412380, returned by 0x4125c0
    std::uint8_t unk099[3];
    msvc6::String string9c;            // +0x9c set by 0x412380 / read by 0x4125c0
    msvc6::String stringAC;            // +0xac the same
    std::uint8_t byteBC;               // +0xbc the same
    std::uint8_t unk0bd[3];
    msvc6::String paths[6];            // +0xc0..+0x110 the data paths GameConfig::PathString 0x412b00 copies out
    std::uint32_t cd_found[5];         // +0x120..+0x130 the CD each kind of check last found (FindCD's `which`):
                                       //       0, 5, -2, 0x1c, 16 from GameConfig::GameConfig 0x40d170;
                                       //       CDrawThread::PromptForCD 0x497040 stores the CD found in all
                                       //       five, the menu thread sets them to -1 (0x493ae6) and combines
                                       //       them for IsCDPresent 0x497020 (was dwords120)
    msvc6::String font_name;           // +0x134 "MS Sans Serif" (GameConfig::FontName 0x413070 copies it out)
    std::uint32_t font_size;           // +0x144 15 from the constructor; the dialog fonts' base height (Dialog::Init
                                       //       scales them by it; getter GameConfig::FontSize 0x4131a0)
    std::uint32_t banner_ids[2];       // +0x148 registry "BannerId" / "BannerSubId"; the lobby dialog reads and
                                       //       stores them (0x413b80 / 0x413ba0)
    std::uint8_t has_mission_cd;       // +0x150 registry "Mission": the mission CD is installed (getter
                                       //       GameConfig::HasMissionCD 0x413bc0; was byte150)
    std::uint8_t unk151[3];
    std::uint32_t dword154;            // +0x154 -1 from the constructor
    std::uint8_t has_amazons;          // +0x158 registry "Plus": the Amazons add-on is installed (getter
                                       //       GameConfig::HasAmazons 0x413bd0; copied to GameSettings +0xcc
                                       //       by 0x431ab0; was random_race_amazons)
    std::uint8_t gfx_group61;          // +0x159 CGraphicsData::Open loads GFX group 61 only when set (getter 0x413be0)
    std::uint8_t byte15a;              // +0x15a (0x414020)
    std::uint8_t unk15b;
    msvc6::String start_map;           // +0x15c probably the map to start from the command line (0x413c20 / 0x413d50)
    std::uint8_t campaign_ids[0x1c];   // +0x16c a WCValSortedVector<int> (watcom::VectorBase; HasCampaignId 0x413ee0 /
                                       //       SetCampaignId 0x413f20; probably the campaign missions done)
    std::uint8_t campaign_ids_changed; // +0x188 set by SetCampaignId
    std::uint8_t unk189;               // +0x189 registry "Newbie"; weakens computer players in campaigns
                                       //       (GetMemberByte189; set by 0x414040)
};
static_assert(offsetof(GameConfig, serial) == 0x04);
static_assert(offsetof(GameConfig, clan_flag) == 0x24);
static_assert(offsetof(GameConfig, directplay) == 0x34);
static_assert(offsetof(GameConfig, object3c) == 0x3c);
static_assert(offsetof(GameConfig, bytes58) == 0x58);
static_assert(offsetof(GameConfig, notification_level) == 0x64);
static_assert(offsetof(GameConfig, game_zone_selection) == 0x68);
static_assert(offsetof(GameConfig, first_logon) == 0x6c);
static_assert(offsetof(GameConfig, dwords74) == 0x74);
static_assert(offsetof(GameConfig, paths) == 0xc0);
static_assert(offsetof(GameConfig, banner_ids) == 0x148);
static_assert(offsetof(GameConfig, has_mission_cd) == 0x150);
static_assert(offsetof(GameConfig, has_amazons) == 0x158);
static_assert(offsetof(GameConfig, byte15a) == 0x15a);
static_assert(offsetof(GameConfig, start_map) == 0x15c);
static_assert(offsetof(GameConfig, unk189) == 0x189);
static_assert(offsetof(GameConfig, string9c) == 0x9c);
static_assert(offsetof(GameConfig, byteBC) == 0xbc);
static_assert(offsetof(GameConfig, font_name) == 0x134);
static_assert(offsetof(GameConfig, dword154) == 0x154);
static_assert(offsetof(GameConfig, campaign_ids) == 0x16c);
static_assert(offsetof(GameConfig, campaign_ids_changed) == 0x188);

// A colour as three uint32 channels (g_playerColours).
struct ColourChannels {
    std::uint32_t c0, c1, c2;
};
static_assert(sizeof(ColourChannels) == 12);

// The screen's pixel format: per colour channel the shift and the scale
// factor (Render::PackColour 0x4c7b00: (c * scale) >> 8 << shift).
struct PixelFormat {
    std::uint32_t shift[3];  // +0x00
    std::uint32_t scale[3];  // +0x0c
};
static_assert(sizeof(PixelFormat) == 0x18);

// The bit masks of the three colour channels (DDPIXELFORMAT's, stored by
// CLandscapeSurface::Create 0x54bec0 right after g_pixelFormat).
struct PixelMasks {
    std::uint32_t blue;   // +0x00
    std::uint32_t green;  // +0x04
    std::uint32_t red;    // +0x08
};
static_assert(sizeof(PixelMasks) == 12);

// The pixel-format masks of the 16-bit shading code (Dirk\graphicsdata.cpp),
// set at the end of CGraphicsData::Open (0x5fa011..0x5fa0fe): per k = 1..5
// the mask that keeps, after x >> k, only the bits that stayed inside their
// colour channel. RGB565: 0x7bef, 0x39e7, 0x18e3, 0x861, 0x20; RGB555:
// 0x3def, 0x1ce7, 0xc63, 0x421, 0.
struct ShadeMasks {
    std::uint32_t pixel[5];  // +0x00 one 16-bit pixel, for x >> 1 .. x >> 5
    std::uint32_t pair[5];   // +0x14 the same for two pixels in a dword (0x7bef7bef, ...)
    std::uint32_t shadow[2]; // +0x28 pair[0] again; CGraphicsData::SetShadowMethod passes them on
};
static_assert(sizeof(ShadeMasks) == 0x30);

// The shadow drawing state, set by SetShadowSpan (0x5fcd30).
struct ShadowSpanState {
    std::uint32_t method;      // +0x00 0 = halve the destination, 1 = black checkerboard
    std::uint32_t halfMask16;  // +0x04 copies of the masks it was given (not read by the spans)
    std::uint32_t halfMask32;  // +0x08
    std::uint32_t unk0c;       // +0x0c not written by SetShadowSpan
    std::uint32_t mask18;      // +0x10
    std::uint32_t mask1c;      // +0x14
    std::uint32_t span;        // +0x18 the span function the shadow blitters call (0x5fd0c0 or 0x5fd080)
};
static_assert(sizeof(ShadowSpanState) == 0x1c);

// One hit area of a drawn object (g_hitAreas): what was drawn where, so a
// click can be matched to it (CDrawer::AddHitArea 0x4d8240).
struct HitArea {
    std::uint16_t kind;    // +0x0 (e.g. 100)
    std::int16_t x;        // +0x2 screen position
    std::int16_t y;        // +0x4
    std::uint16_t value1;  // +0x6 PickHitArea stores these two into world+0x2d2e4/+0x2d2e8
    std::uint16_t value2;  // +0x8
};
static_assert(sizeof(HitArea) == 10);

#pragma pack(pop)

// ------------------------------------------------------------ simulation
// Simulation tick counter, copied from CLogicThread+0x70 at the end of each
// CLogicThread::Step; read by other threads too.
inline constexpr GameGlobal<volatile std::uint32_t> g_gameTick{0x7dfd48};
// Non-zero: UpdateEnvironment returns at once, Step skips the game-end check.
inline constexpr GameGlobal<std::uint8_t> g_worldUpdateDisabled{0x7deb55};
// Steps still to catch up (CLogicThread::Step); the single-player F12 key
// adds 882 (ProcessEvents 0x525cd2, the game's own fast-forward).
inline constexpr GameGlobal<volatile std::uint32_t> g_stepCountdown{0x7dfd2c};
// Set while CLogicThread::Step catches up (fog of war and minimap skipped).
inline constexpr GameGlobal<std::int32_t> g_fastForwarding{0x7dfd30};
// CLogicThread::Step does one-time setup when this is 250, then sets it to
// 0 (the display mode change 0x4c7490 sets it to 250).
inline constexpr GameGlobal<std::uint32_t> g_logicStartState{0x7dfd44};
// Non-zero while the whole map is shown (reveal spell, CLogicThread).
inline constexpr GameGlobal<std::int32_t> g_revealMap{0x7dfd84};
// Number of the running campaign mission, 0 outside campaigns.
inline constexpr GameGlobal<std::int32_t> g_campaignMission{0x7dfdb0};
// Non-zero: the build menu shows each building's costs (CDrawer::DrawPanel
// 0x4b4d00); set elsewhere, not traced.
inline constexpr GameGlobal<std::uint8_t> g_showBuildCosts{0x7deb49};
// The goods shown in the four input slots of the side panel's building
// menu and their columns (cells); written by CDrawer::DrawPanel 0x4b4d00,
// probably read by the panel's click handling.
inline constexpr GameGlobal<std::int32_t[4]> g_panelInputGoods{0x7dfd88};
inline constexpr GameGlobal<std::int32_t[4]> g_panelInputColumns{0x7dfd98};
// Non-zero: CLogicThread::Step skips the world updates; ExecuteCommands
// (0xf4 SyncCheck) counts it up after a checksum mismatch, so a desync
// stops the simulation.
inline constexpr GameGlobal<std::uint16_t> g_simulationPaused{0x7ace62};
// Lockstep checks (ExecuteCommands 0xf4): per player seven checksum words
// (world, economy, trade, -, pile, settler, buildings) and, at [7], the
// step stamp they belong to.
inline constexpr GameGlobal<std::uint32_t[20][8]> g_syncChecksums{0x7deb58};
// RNG a-words of past ticks (CLogicThread::Step stores one every 256
// ticks); ExecuteCommands 0xfb compares another player's word with it.
inline constexpr GameGlobal<std::uint16_t[]> g_syncRandomHistory{0x7dfb58};
// Set to 0 by ExecuteCommands 0xf8 after a committed multiplayer save
// (meaning unknown).
inline constexpr GameGlobal<std::int32_t> g_global7deb50{0x7deb50};
// Game tick of the last committed multiplayer save (ExecuteCommands 0xf8).
inline constexpr GameGlobal<std::uint32_t> g_lastSaveTick{0x7dfd50};
// The statically linked CRT's small-block heap state (__sbh_* globals of
// malloc/free, code 0x6284d2..0x628b6f); tests skip it when they compare
// S3.EXE's globals around code that allocates.
inline constexpr GameGlobal<std::uint8_t[0x1c]> g_crtSmallBlockHeap{0x7e9728};
// The CRT time()'s cache (0x61f6a7): +0 the last result, +8 the SYSTEMTIME
// of GetLocalTime it came from; depends on the clock, so tests skip it.
inline constexpr GameGlobal<std::uint8_t[0x18]> g_crtTimeCache{0x7e93b0};
// The application object (DirectX::CGameApp; returned by 0x53ba50).
inline constexpr GameGlobal<std::uint8_t*> g_app{0x7e9168};
// 1 when the command line has "-debug" (set by the parser 0x405e50); picks the
// debug column of App::WaitTime 0x40d0e0 (game/framework/wait_times.cpp).
inline constexpr GameGlobal<std::uint32_t> g_debugSwitch{0x7e916c};
// The game's main window (DirectX::CGameMainWindow; set by its constructor
// 0x5b5cf0).
inline constexpr GameGlobal<std::uint8_t*> g_gameMainWindow{0x7e8be8};
// Outcome of the current game: -1 while undecided, then set by the game-end
// check 0x511c50 (1 or 0 by the mission's goals).
inline constexpr GameGlobal<std::int32_t> g_gameOutcome{0x730f64};
// The number of active players (counted by InitPlayerInfo 0x4fd0d0, saved in
// chunk 1); UpdateEnvironment divides the soldier strength 0x600 by value + 4.
// Was g_strengthDivisor.
inline constexpr GameGlobal<std::uint32_t> g_activePlayerCount{0x7acfa4};
// First landscape object that ages (0xd8 in the image), see UpdateEnvironment.
inline constexpr GameGlobal<std::uint32_t> g_objectAgeStart{0x730efc};
// Divisor of soldier damage (256 in the image), UpdateSoldier.
inline constexpr GameGlobal<std::uint32_t> g_damageDivisor{0x730eec};
// The building whose menu the UI shows (ExecuteCommands refreshes the
// building menu, 4, when a command changes it; DestroyBuilding clears it);
// also read by UpdateSettlers (job 0x50) and 0x4a99e8, 0x520415. Was
// g_global7dfd6c.
inline constexpr GameGlobal<std::int32_t> g_selectedBuilding{0x7dfd6c};
// A byte in .data read by UpdateSettlers (carrier job 0x4f) and 0x42f7a1;
// meaning still to be named.
inline constexpr GameGlobal<const std::uint8_t> g_byte730ef8{0x730ef8};
// The player info table (names, ranks and the statistics shown after a game;
// the savegame's chunk 1). Was also declared as g_playerTallies 0x7acfd4 (+0x2c
// into it, now PlayerStatistics::meals on).
inline constexpr GameGlobal<PlayerInfo[20]> g_playerInfo{0x7acfa8};
// The game tick at the last update of the draw data (0x5230e0 stores
// g_gameTick before calling 0x51f0e0); saved in chunk 1.
inline constexpr GameGlobal<std::uint32_t> g_lastDrawnTick{0x7dfd4c};
// Set to 1 when the loaded victory conditions protect players for a time
// (LoadMap 0x4fe503, LoadSaveGame 0x509738; also 0x4ffc6c), cleared by
// CLogicThread::OnStart 0x53caa3; read by 0x4b3f95 and 0x5260f1.
inline constexpr GameGlobal<std::uint8_t> g_victoryProtectActive{0x7deb54};
// Cursor 0..127 into the 128 pile claims at world+0x1195dd4 (pile_claims).
inline constexpr GameGlobal<std::uint16_t> g_pileClaimsCursor{0x7ace60};
// The ten settler groups (probably the player's selection groups).
inline constexpr GameGlobal<SettlerGroups> g_settlerGroups{0x7ad620};
// Per settler group: set to 1 when the group's list changed (ProcessEvents
// 0x5257f3 and ExecuteCommands 0x10 set it, the group UI 0x52ecd0 reads and
// clears it).
inline constexpr GameGlobal<std::int32_t[10]> g_settlerGroupChanged{0x7ad5f8};
// The settler group the UI shows (index into g_settlerGroups); ExecuteCommands
// 0x10 sets it to 0 when the local player's carriers become units.
inline constexpr GameGlobal<std::int32_t> g_currentSettlerGroup{0x7dfd68};
// The hit areas of the drawn objects (CDrawer::AddHitArea 0x4d8240,
// CGameData::PickHitArea 0x4ff0a0): two interleaved halves of 10,000
// entries (entry 2 * i + half); the draw thread fills half 1 -
// g_hitAreaReadHalf while the UI reads half g_hitAreaReadHalf (0x4b3f4b
// swaps them after a frame).
inline constexpr GameGlobal<HitArea[20000]> g_hitAreas{0x7ade08};
inline constexpr GameGlobal<std::int32_t> g_hitAreaReadCount{0x7dfd5c};   // entries in the half the UI reads
inline constexpr GameGlobal<std::int32_t> g_hitAreaDrawCount{0x7dfd60};   // entries drawn so far (at most 10000)
inline constexpr GameGlobal<std::int32_t> g_hitAreaReadHalf{0x7dfd64};    // 0 or 1
// Cleared by CGameData::FinishInitialising (0x4fce90), meaning unknown
// (0x7dfd34..0x7dfd3c are also set by 0x4b26c0 and ProcessEvents).
inline constexpr GameGlobal<std::int32_t> g_dragSelecting{0x7dfd34};
inline constexpr GameGlobal<std::int32_t> g_lastMouseX{0x7dfd38};
inline constexpr GameGlobal<std::int32_t> g_lastMouseY{0x7dfd3c};
inline constexpr GameGlobal<std::int32_t> g_unk7dfd40{0x7dfd40};
// Set by CGameData::CGameData 0x4fc990 (meaning unknown): 0x7dfd70..0x7dfd7c
// = 0, 0x730f4c = 1, 0x730f50 = 3, 0x7deb4c = 0.
inline constexpr GameGlobal<std::int32_t> g_rightDownTime{0x7dfd70};
inline constexpr GameGlobal<std::int32_t> g_unk7dfd74{0x7dfd74};
inline constexpr GameGlobal<std::int32_t> g_unk7dfd78{0x7dfd78};
inline constexpr GameGlobal<std::int32_t> g_unk7dfd7c{0x7dfd7c};
inline constexpr GameGlobal<std::int32_t> g_unk730f4c{0x730f4c};
inline constexpr GameGlobal<std::int32_t> g_unk730f50{0x730f50};
inline constexpr GameGlobal<std::int32_t> g_unk7deb4c{0x7deb4c};
// The pathfinder's progress marker (pathing.h, PathPhase).
inline constexpr GameGlobal<volatile std::uint32_t> g_pathPhase{0x7a9d98};
// Logged with g_pathPhase by CDrawThread's "DRAW: Kein Daten %i %i"
// (0x42c746, 0x42c7e0); no code writes it by address (meaning unknown).
inline constexpr GameGlobal<std::int32_t> g_unk7dfd28{0x7dfd28};

// ------------------------------------------------------------ settings
// The settings of the current game.
inline constexpr GameGlobal<GameSettings> g_gameSettings{0x7a7a18};
// The configuration from the registry.
// The installed CD (3 the mission CD, 4 Gold Edition CD 1, 5 Gold CD 2,
// anything else the original CD); written by 0x493af0 / 0x4976ad, chooses
// the music track table (CLogicThread::PlayNextMusicTrack).
inline constexpr GameGlobal<std::int32_t> g_installedCd{0x7a7c18};
// The game's draw thread (DirectX::CGameDrawThread; RequestFullRedraw
// 0x5b6730); null before it exists.
inline constexpr GameGlobal<void*> g_drawThread{0x7e8bec};
// The CD audio player (Win32::CCDAudio, Play 0x615ea0 / Stop 0x615f70).
inline constexpr GameGlobal<std::uint8_t[0x10]> g_cdAudio{0x7a7a00};
inline constexpr GameGlobal<GameConfig> g_config{0x7a7af0};
// The folder the game's files are found in (a prefix of "Save\" and
// "Save\Multi"; empty or ending in a backslash). CLogicThread::SaveGame
// builds its paths from it; the tests point it at a temporary folder.
inline constexpr GameGlobal<msvc6::String> g_gameFolder{0x7a7c80};
// "Saved Game" (a static string, StaticInit_7a8f38 0x45eea0): the map name
// of a loaded game in a lobby game's description (CreateSession 0x4611e0).
inline constexpr GameGlobal<msvc6::String> g_savedGameName{0x7a8f38};
// The game's version x100 (0xa0: 1.60), written as the savegame version.
inline constexpr GameGlobal<std::int32_t> g_versionNumber{0x6970f0};
// The game's DirectPlay application GUID (the sessions' guidApplication;
// CNetSession::OpenGame 0x46ff80).
inline constexpr GameGlobal<const std::uint32_t[4]> g_applicationGuid{0x6970f8};
// Two build values (CConsoleThread::OnStart from 0x60eff0), saved in chunk 0.
inline constexpr GameGlobal<std::uint32_t[2]> g_buildInfo{0x7a8000};

// ------------------------------------------------------------ graphics and minimap
// The loaded graphics (gfx::CGraphicsData, game/graphics/gfx_layout.h).
inline constexpr GameGlobal<gfx::CGraphicsData*> g_gfxData{0x7a8010};
// Dirk::Globals::lpGraphicsDataLock (re/ui_classes.md): a Win32::CSemaphore
// (created in 0x405630); CDrawer::ReleaseSurfaces 0x42caa0 waits on it
// (slot 0, Wait(5000, 1)) before closing the graphics data.
inline constexpr GameGlobal<void*> g_graphicsDataLock{0x7a800c};
// A byte CConsoleThread::EnterGame passes to CDrawThread::Setup (read only
// there; no code writes it).
inline constexpr GameGlobal<std::uint8_t> g_drawSetupByte{0x7a8008};
// Dirk::Globals::lpMouseTypeChanged: a Win32::CEvent* CConsoleThread::OnStart
// creates and OnExit 0x404b10 deletes.
inline constexpr GameGlobal<void*> g_mouseTypeChanged{0x7a7c90};
// The screen's pixel format (shifts at 0x7dfba0, scales at 0x7dfbac).
inline constexpr GameGlobal<PixelFormat> g_pixelFormat{0x7dfba0};
// The landscape surface's colour masks (CLandscapeSurface::Create 0x54bec0).
inline constexpr GameGlobal<PixelMasks> g_pixelMasks{0x7dfbb8};
// Width and height of the game view in pixels.
inline constexpr GameGlobal<std::uint32_t> g_screenWidth{0x730f18};
inline constexpr GameGlobal<std::uint32_t> g_screenHeight{0x730f1c};
// Origin added to drawing positions (Render helpers, graphics_helpers.cpp).
inline constexpr GameGlobal<std::uint32_t> g_drawOriginX{0x730f3c};
inline constexpr GameGlobal<std::uint32_t> g_drawOriginY{0x730f40};
// The 16-bit shading masks (ShadeMasks) and the shadow state.
inline constexpr GameGlobal<ShadeMasks> g_shadeMasks{0x7e8dd8};
inline constexpr GameGlobal<ShadowSpanState> g_shadowSpan{0x7e8e08};
// The span functions the 16-bit sprite blitters call, picked by brightness
// (SelectBrightnessSpans 0x5fb4c0 from g_shadeSpans / g_maskedSpans).
inline constexpr GameGlobal<std::uint32_t> g_maskedSpan{0x7e8c70};
inline constexpr GameGlobal<std::uint32_t> g_shadeSpan{0x7e8c74};
// Minimap: width (and height) in pixels, colour mode, what it shows, and
// which of its 64 slices were recomputed.
inline constexpr GameGlobal<std::int32_t> g_minimapWidth{0x730f28};
inline constexpr GameGlobal<std::int32_t> g_minimapMode{0x730f58};
inline constexpr GameGlobal<std::int32_t> g_minimapShowBuildings{0x730f5c};
inline constexpr GameGlobal<std::int32_t> g_minimapShowSettlers{0x730f60};
inline constexpr GameGlobal<std::int32_t[64]> g_minimapSliceDirty{0x7ad4f8};
// The screen layout of the display mode, set by Render::SetScreenLayout
// (0x4c6d70) for mode 0/1/2 (640x480, 800x600, 1024x768); the values per
// mode are in screen_layout.cpp. Names from that function and a few uses.
inline constexpr GameGlobal<std::int32_t> g_displayMode{0x730f08};       // 1, 2, 3 (451 uses)
inline constexpr GameGlobal<std::int32_t> g_displayWidth{0x730f0c};      // 640, 800, 1024
inline constexpr GameGlobal<std::int32_t> g_displayHeight{0x730f10};     // 480, 600, 768
inline constexpr GameGlobal<std::int32_t> g_displayBitsPerPixel{0x730f14};  // 16 (SetConfiguredDisplayMode)
inline constexpr GameGlobal<std::int32_t> g_layout730f20{0x730f20};      // 437, 540, 697
inline constexpr GameGlobal<std::int32_t> g_sidebarWidth{0x730f24};      // 136, 176, 216 (display - view width)
inline constexpr GameGlobal<std::int32_t> g_minimapLeft{0x730f2c};       // 5, 8, 6: x of the minimap's origin
inline constexpr GameGlobal<std::int32_t> g_minimapTop{0x730f30};        // 10, 5, 8: y of the minimap's origin
inline constexpr GameGlobal<std::int32_t> g_minimapBottom{0x730f34};     // 142, 170, 224: the minimap's bottom edge
inline constexpr GameGlobal<std::int32_t> g_uiCellSize{0x730f38};        // 3, 4, 5 (CDrawer::DrawStatisticsBar)
inline constexpr GameGlobal<std::int32_t> g_layout7dfd58{0x7dfd58};      // 0 in every mode
// Per player the index of its colour in g_playerColours.
inline constexpr GameGlobal<std::uint16_t[]> g_playerColourIndex{0x7ace64};
// Player colours as three channels.
inline constexpr GameGlobal<ColourChannels[]> g_playerColours{0x7ace90};

// ------------------------------------------------------------ dialogs and UI
// The dialog system's drawing resources, filled by Dialog::Init (0x416190),
// freed by Dialog::Shutdown (0x416760); read through the Dialog_* getters in
// screen_element.cpp.
inline constexpr GameGlobal<std::uint32_t[8]> g_dialogPixelFormat{0x7a8020};  // the GDI surface's DDPIXELFORMAT
inline constexpr GameGlobal<std::uint32_t[14]> g_dialogColors{0x7a8064};      // colour table
inline constexpr GameGlobal<std::uint32_t[]> g_dialogFonts{0x7a809c};         // font table (HFONTs)
inline constexpr GameGlobal<std::uint32_t> g_dialogGraphicsData{0x7a8238};    // CGraphicsData* (texts, GUI images)
inline constexpr GameGlobal<std::uint32_t> g_dialogSurface{0x7a823c};         // the DirectDraw surface used for GDI
inline constexpr GameGlobal<std::uint32_t> g_dialogPen{0x7a8240};             // HPEN (cursor and frames)
// wip/dialog-r9: the HFONTs Dialog::Init 0x416190 created, a Watcom
// pointer vector (watcom::VectorBase layout) that Dialog::Shutdown deletes.
inline constexpr GameGlobal<std::uint32_t[7]> g_dialogFontHandles{0x7a8048};
}  // namespace s3re::game
namespace s3re::game::credits {
struct TextStyle;
}  // namespace s3re::game::credits
namespace s3re::game {
// The credits text's font cache (libs-r11): a list of TextStyles with their
// HFONTs (ui/credits_text.h; FontCache::Add 0x5a1df0, ~FontCache 0x5a1a60).
inline constexpr GameGlobal<credits::TextStyle*> g_creditsFontCache{0x7e8630};

// ------------------------------------------------------------ computer players
// The AI code reaches the game through globals set before each player's
// turn (AI_SetCurrentPlayer 0x551a30 and 0x551b80).
inline constexpr GameGlobal<CGameData*> g_aiWorld{0x7e3408};
inline constexpr GameGlobal<ai::ComputerPlayer*> g_aiPlayer{0x7e3130};
inline constexpr GameGlobal<std::uint8_t> g_aiPlayerNumber{0x7e2eb8};
inline constexpr GameGlobal<ai::AiPlayerSetup*> g_aiPlayerSetup{0x7e2eb4};
inline constexpr GameGlobal<ai::AiPlayerData*> g_aiPlayerData{0x7e2eb0};
// The settings table g_aiPlayerSetup points into (0x180-byte entries).
inline constexpr GameGlobal<ai::AiPlayerSetup[]> g_aiPlayerSetups{0x731488};
// The map size as the AI sees it (copied from the world by 0x551b80).
inline constexpr GameGlobal<std::uint16_t> g_aiMapSizeY{0x7e3412};
inline constexpr GameGlobal<std::uint16_t> g_aiMapSizeX{0x7e3414};
// A second copy of the AI's world pointer (0x58fa7b).
inline constexpr GameGlobal<CGameData*> g_aiMapWorld{0x7e7b60};
// The shared land evaluation object: reference count and instance.
inline constexpr GameGlobal<std::uint32_t> g_aiEvaLandRefCount{0x7e0568};
inline constexpr GameGlobal<ai::AiLandEvaluation*> g_aiEvaLand{0x7e056c};
// The CEvaLand in use (the same object as g_aiEvaLand): set to `this` at the
// end of CEvaLand::Init (0x553ea0), cleared by AI_CEvaLand_Destroy and by
// CComputerPlayer::InitAiGlobals (0x551b80); the AI code reads the land grid
// and the per-player area lists through it.
inline constexpr GameGlobal<std::uint32_t> g_aiLandEvaluation{0x7e3134};
// The nil node shared by every AI::SiteTree (MSVC6 _Tree::_Nil; black, made
// by the first tree, freed with the last) and the number of trees using it.
inline constexpr GameGlobal<ai::SiteTreeNode*> g_aiSiteTreeNil{0x7e0570};
inline constexpr GameGlobal<std::uint32_t> g_aiSiteTreeNilRefs{0x7e0574};
// The nil node and its reference count of the farm, rice farm and vineyard
// finders' std::map<u8, position, greater<u8>> (a second MSVC6 _Tree
// instance; library code 0x59cb70.., ai_work_area_finders.cpp).
inline constexpr GameGlobal<ai::SiteTreeNode*> g_aiFieldMapNil{0x7e80a8};
inline constexpr GameGlobal<std::uint32_t> g_aiFieldMapNilRefs{0x7e80ac};
// 1 until the first computer player's set-up (0x550a30) has run
// AI::MarkBuildingTypesInLandGrid (0x5723a0); set by InitAiGlobals.
inline constexpr GameGlobal<std::uint32_t> g_aiMarkBuildingTypesPending{0x7312ac};
// AI::CountPlayersTakingPart at the set-up (InitAiGlobals; no reader found).
inline constexpr GameGlobal<std::uint32_t> g_aiPlayersTakingPart{0x7e02f0};
// Cleared by InitAiGlobals; no other access found.
inline constexpr GameGlobal<std::uint32_t> g_aiUnk7e340c{0x7e340c};
// Per player a std::vector<u32> of the settler ids of its catapults (filled
// by AI::Census::CountSettlers 0x55b880, read by AI::Army::AttackEnemyCatapults
// 0x593180; emptied by AI_ResetAgentData). Was g_aiAgentVectors.
inline constexpr GameGlobal<ai::AiVector[20]> g_aiCatapultVectors{0x7e7a24};
// Per player a std::vector of {hunter settler, target settler} pairs (the
// 16-byte vector objects start at 0x7e3688; like g_aiCatapultVectors this
// array starts at the first vector's begin pointer). AI::Army::Reset
// (0x591e00) empties them.
inline constexpr GameGlobal<ai::AiVector[20]> g_aiHunterVectors{0x7e368c};
// Per population stage, the extra buildings wanted per settler (floats
// set by static initializers, 0x566xxx: (wanted[s + 1] - wanted[s]) /
// (stages[s + 1] - stages[s])). Stored in reverse: stage s at [3 - s].
inline constexpr GameGlobal<float[4]> g_aiWantedWeaponsmithSlopes{0x7e1290};
inline constexpr GameGlobal<float[4]> g_aiWantedGoldMineSlopes{0x7e12b0};
// The extra carriers wanted per settler for the residences condition
// (0x568890; static initializers 0x566130.., 0.5, 0.5, 0.375, 0.2 from
// g_aiWantedCarriers), stored in reverse like the tables above.
inline constexpr GameGlobal<float[4]> g_aiResidenceSlopes{0x7e1380};
// Per building type, the tool its worker needs and the worker's settler type
// (a constant table in .rdata; AiToolAndWorker; AI::OrderMissingTools
// 0x59bf70, CheckWorkerOrTool 0x57abc0; the type is not range-checked).
inline constexpr GameGlobal<const ai::AiToolAndWorker[57]> g_aiBuildingToolAndWorker{0x732804};
// The same slopes per race and stage for the stonecutter (0x568420) and
// woodcutter (0x567e00) conditions: [3 - race][3 - stage] the slope of the
// wanted cutters, [7 - race][3 - stage] that of the wanted stock (set by
// static initializers; g_aiWantedWeaponsmithSlopes / GoldMineSlopes are
// rows 2 and 0 of the stonecutters' table).
inline constexpr GameGlobal<float[8][4]> g_aiStonecutterSlopes{0x7e1280};
inline constexpr GameGlobal<float[8][4]> g_aiWoodcutterSlopes{0x7e1300};
// Rainer\CompMapWorkerAgent.cpp's global objects (ai_layout.h) and a
// per-player array cleared with the army state (0x593f50; meaning unknown).
inline constexpr GameGlobal<ai::AiGroupOrders> g_aiGroupOrders{0x7e37d0};
inline constexpr GameGlobal<ai::AiArmyState> g_aiArmyState{0x7e58c8};
// The message queue (MessageQueue*) the military AI's commands go to: the
// current computer player's, set by AI::RunMilitary 0x58f990.
inline constexpr GameGlobal<std::uint32_t> g_aiMilitaryQueue{0x7e37c8};
// The thiscall `this` of the military AI's enemy counts near a tile (0x58a2c0,
// 0x58a610, ...); dword +0 is a MapOffset search limit (0x595050 sets 5000
// or 500).
inline constexpr GameGlobal<std::uint32_t> g_aiEnemySearch{0x7e5de4};
// The military AI's command sender (the thiscall `this` of 0x590990..
// 0x590c80): battle-spell slots and the command buffer (ai_layout.h).
inline constexpr GameGlobal<ai::AiCommandSender> g_aiCommandSender{0x7e5de8};
// The computer players' census (savegame chunk 0x16; AI_ResetAgentData,
// the AI_Census functions).
inline constexpr GameGlobal<ai::AiAgentData> g_aiCensus{0x7e5ef8};
// AI::Census::CountSettlers 0x55b880: the step 0..8 of its slice state
// machine and the last settler id counted so far.
inline constexpr GameGlobal<std::uint32_t> g_aiCensusStep{0x7e06e0};
inline constexpr GameGlobal<std::uint32_t> g_aiCensusCursor{0x7e0578};
// AI::RunMilitary 0x58f990: per player the steps since the last
// AttackEnemyCatapults 0x593180 (runs above 50; was g_aiPerPlayer7e79d0).
inline constexpr GameGlobal<std::uint32_t[20]> g_aiCatapultHuntSteps{0x7e79d0};
// AI::RunMilitary: 1 asks the upkeep to run RebuildAssignedSettlers at once
// (AI::LoadState 0x596380 sets it); 1 also skips the next reset request
// (g_aiSkipMilitaryReset).
inline constexpr GameGlobal<std::uint8_t> g_aiRebuildSettlersPending{0x7e7cc8};
// 1 asks T_ATTACK_AGENT::Run 0x55ec10 to pass the reset request to
// AI::RunMilitary (set by the CComputerPlayer constructor 0x550900, cleared
// after each Run).
inline constexpr GameGlobal<std::uint8_t> g_aiMilitaryResetRequest{0x7e3410};
inline constexpr GameGlobal<std::uint8_t> g_aiSkipMilitaryReset{0x7e7cc9};
// Cleared by RunMilitary's reset (no other access found).
inline constexpr GameGlobal<std::uint32_t> g_aiUnk7e7ccc{0x7e7ccc};
inline constexpr GameGlobal<std::uint32_t> g_aiUnk7e7cd0{0x7e7cd0};
// std::bitset<4000> of buildings (Rainer\CompMapWorkerAgent.cpp): a computer
// player's military building whose bit is set has a garrison or one on the
// way (set by AI::RunMilitary 0x58f990, read by
// AI::FirstUnassignedMilitaryBuilding 0x58ae90; cleared by
// AI::ProcessWorldEvents 0x590da0). Index checks call _Xran 0x58b520.
inline constexpr GameGlobal<std::uint32_t[125]> g_aiGarrisonedBuildings{0x7e77dc};

// ------------------------------------------------------------ Watcom skip lists
// WCSkipNonTempBase::base_random_level (0x60bca0) draws node levels two bits
// at a time from a cached CRT rand() value; every skip-list insert (e.g.
// CMapFile's chunk cache) consumes them.
inline constexpr GameGlobal<std::uint32_t> g_skipListRandomBits{0x7e8e24};
inline constexpr GameGlobal<std::int32_t> g_skipListRandomBitsLeft{0x7a4030};

// ------------------------------------------------------------ imports
// S3.EXE's import address table slots (called through by the original;
// in-process tests may point one at a fake).
using SleepImport = void(__stdcall*)(std::uint32_t milliseconds);
using CloseHandleImport = int(__stdcall*)(void* handle);
using TimeGetTimeImport = std::uint32_t(__stdcall*)();
using OutputDebugStringAImport = void(__stdcall*)(const char* text);
using GetDriveTypeAImport = std::uint32_t(__stdcall*)(const char* root);
inline constexpr GameGlobal<SleepImport> g_importSleep{0x6550dc};
inline constexpr GameGlobal<CloseHandleImport> g_importCloseHandle{0x655180};
inline constexpr GameGlobal<TimeGetTimeImport> g_importTimeGetTime{0x655358};  // from _INMM.dll
inline constexpr GameGlobal<OutputDebugStringAImport> g_importOutputDebugStringA{0x6550b0};
inline constexpr GameGlobal<GetDriveTypeAImport> g_importGetDriveTypeA{0x6550a4};
using UuidToStringAImport = std::int32_t(__stdcall*)(const void* uuid, char** text);
using RpcStringFreeAImport = std::int32_t(__stdcall*)(char** text);
inline constexpr GameGlobal<UuidToStringAImport> g_importUuidToStringA{0x655298};    // RPCRT4.dll
inline constexpr GameGlobal<RpcStringFreeAImport> g_importRpcStringFreeA{0x65529c};  // RPCRT4.dll
// ---- wip/settings-load (session 58): GameSettings::LoadSaveGame's GUID for a savegame without chunk 0x1a.
using CoCreateGuidImport = std::int32_t(__stdcall*)(void* guid);
inline constexpr GameGlobal<CoCreateGuidImport> g_importCoCreateGuid{0x655378};  // ole32.dll
// The C runtime's _heap_alloc 0x6217c2 allocates blocks above the small-block
// heap's threshold with it (tooling: --fault heap-alloc).
using HeapAllocImport = void*(__stdcall*)(void* heap, std::uint32_t flags, std::uint32_t bytes);
inline constexpr GameGlobal<HeapAllocImport> g_importHeapAlloc{0x655254};  // KERNEL32.dll
using MciSendCommandAImport = std::uint32_t(__stdcall*)(std::uint32_t device, std::uint32_t message,
                                                         std::uint32_t flags, void* parameters);
using PostMessageAImport = int(__stdcall*)(void* window, std::uint32_t message, std::uint32_t wParam,
                                           std::uint32_t lParam);
inline constexpr GameGlobal<MciSendCommandAImport> g_importMciSendCommandA{0x65536c};  // from _INMM.dll
inline constexpr GameGlobal<PostMessageAImport> g_importPostMessageA{0x6552f0};        // USER32.dll
using InterlockedExchangeImport = std::int32_t(__stdcall*)(volatile std::int32_t* target, std::int32_t value);
inline constexpr GameGlobal<InterlockedExchangeImport> g_importInterlockedExchange{0x6550e4};  // KERNEL32.dll
using DeleteCriticalSectionImport = void(__stdcall*)(void* section);
inline constexpr GameGlobal<DeleteCriticalSectionImport> g_importDeleteCriticalSection{0x6550f8};  // KERNEL32.dll
// session 58 (wip/framework-errors): the exception descriptions
// (CHResult::Describe 0x6134d0, CMCIException::Describe 0x614250).
using FormatMessageAImport = std::uint32_t(__stdcall*)(std::uint32_t flags, const void* source, std::uint32_t id,
                                                        std::uint32_t language, char* buffer, std::uint32_t size,
                                                        void* arguments);
using LocalFreeImport = void*(__stdcall*)(void* memory);
using MciGetErrorStringAImport = int(__stdcall*)(std::uint32_t error, char* text, std::uint32_t size);
inline constexpr GameGlobal<FormatMessageAImport> g_importFormatMessageA{0x6551ec};
inline constexpr GameGlobal<LocalFreeImport> g_importLocalFree{0x6551e8};
inline constexpr GameGlobal<MciGetErrorStringAImport> g_importMciGetErrorStringA{0x655354};  // from _INMM.dll
// CMCIException::Describe copies this word (zero) to the start of its
// 1024-byte text buffer (the compiler's `char text[1024] = ""`).
inline constexpr GameGlobal<std::uint16_t> g_emptyTextWord{0x7e9178};
// The synchronization objects and windows of the framework
// (win32_synchronize.cpp).
using HandleCallImport = int(__stdcall*)(void* handle);  // SetEvent, ResetEvent, PulseEvent, DestroyWindow
using ReleaseSemaphoreImport = int(__stdcall*)(void* semaphore, std::int32_t count, std::int32_t* previous);
using CreateEventAImport = void*(__stdcall*)(void* security, std::uint32_t manualReset, std::uint32_t initialState,
                                             const char* name);
using CreateSemaphoreAImport = void*(__stdcall*)(void* security, std::int32_t initial, std::int32_t maximum,
                                                 const char* name);
using CreateMutexAImport = void*(__stdcall*)(void* security, std::uint32_t initialOwner, const char* name);
using SetThreadPriorityImport = int(__stdcall*)(void* thread, std::int32_t priority);
using PostThreadMessageAImport = int(__stdcall*)(std::uint32_t thread, std::uint32_t message, std::uint32_t wParam,
                                                 std::uint32_t lParam);
using WaitForSingleObjectImport = std::uint32_t(__stdcall*)(void* handle, std::uint32_t milliseconds);
inline constexpr GameGlobal<HandleCallImport> g_importSetEvent{0x6550e0};
inline constexpr GameGlobal<HandleCallImport> g_importResetEvent{0x6550bc};
inline constexpr GameGlobal<HandleCallImport> g_importPulseEvent{0x6550d4};
inline constexpr GameGlobal<ReleaseSemaphoreImport> g_importReleaseSemaphore{0x6550d0};
inline constexpr GameGlobal<CreateEventAImport> g_importCreateEventA{0x6551c4};
inline constexpr GameGlobal<CreateSemaphoreAImport> g_importCreateSemaphoreA{0x6550f0};
inline constexpr GameGlobal<CreateMutexAImport> g_importCreateMutexA{0x6551cc};
inline constexpr GameGlobal<SetThreadPriorityImport> g_importSetThreadPriority{0x6551e0};
inline constexpr GameGlobal<HandleCallImport> g_importDestroyWindow{0x655348};               // USER32.dll
inline constexpr GameGlobal<PostThreadMessageAImport> g_importPostThreadMessageA{0x6552e0};  // USER32.dll
// wip/menus-r5 (win32_synchronize.cpp): threads, windows, the message queue.
using InitializeCriticalSectionImport = void(__stdcall*)(void* section);
using ShowWindowImport = int(__stdcall*)(void* window, std::int32_t show);
using PeekMessageAImport = int(__stdcall*)(void* msg, void* window, std::uint32_t first, std::uint32_t last,
                                           std::uint32_t remove);
using CoUninitializeImport = void(__stdcall*)();
using ResumeThreadImport = std::uint32_t(__stdcall*)(void* thread);
inline constexpr GameGlobal<InitializeCriticalSectionImport> g_importInitializeCriticalSection{0x6551d0};
inline constexpr GameGlobal<ShowWindowImport> g_importShowWindow{0x655344};    // USER32.dll
inline constexpr GameGlobal<PeekMessageAImport> g_importPeekMessageA{0x655334};  // USER32.dll
inline constexpr GameGlobal<CoUninitializeImport> g_importCoUninitialize{0x655380};  // ole32.dll
inline constexpr GameGlobal<ResumeThreadImport> g_importResumeThread{0x65512c};
inline constexpr GameGlobal<WaitForSingleObjectImport> g_importWaitForSingleObject{0x6551c0};
// The registry functions of Win32::CRegistryKey (win32_registry.cpp;
// ADVAPI32.dll). Keys are HKEYs passed as numbers; results are Windows error
// codes (0 = ERROR_SUCCESS).
using RegOpenKeyExAImport = std::int32_t(__stdcall*)(std::uint32_t key, const char* subKey, std::uint32_t options,
                                                     std::uint32_t sam, std::uint32_t* result);
using RegCreateKeyExAImport = std::int32_t(__stdcall*)(std::uint32_t key, const char* subKey, std::uint32_t reserved,
                                                       const char* keyClass, std::uint32_t options, std::uint32_t sam,
                                                       const void* security, std::uint32_t* result,
                                                       std::uint32_t* disposition);
using RegCloseKeyImport = std::int32_t(__stdcall*)(std::uint32_t key);
using RegDeleteKeyAImport = std::int32_t(__stdcall*)(std::uint32_t key, const char* subKey);
using RegQueryInfoKeyAImport = std::int32_t(__stdcall*)(std::uint32_t key, char* keyClass, std::uint32_t* classLength,
                                                        std::uint32_t* reserved, std::uint32_t* subKeys,
                                                        std::uint32_t* maxSubKeyLength,
                                                        std::uint32_t* maxClassLength, std::uint32_t* values,
                                                        std::uint32_t* maxValueNameLength,
                                                        std::uint32_t* maxValueLength,
                                                        std::uint32_t* securityDescriptorSize, void* lastWrite);
using RegEnumKeyExAImport = std::int32_t(__stdcall*)(std::uint32_t key, std::uint32_t index, char* name,
                                                     std::uint32_t* nameLength, std::uint32_t* reserved,
                                                     char* keyClass, std::uint32_t* classLength, void* lastWrite);
using RegEnumValueAImport = std::int32_t(__stdcall*)(std::uint32_t key, std::uint32_t index, char* name,
                                                     std::uint32_t* nameLength, std::uint32_t* reserved,
                                                     std::uint32_t* type, void* data, std::uint32_t* dataSize);
using RegQueryValueExAImport = std::int32_t(__stdcall*)(std::uint32_t key, const char* name, std::uint32_t* reserved,
                                                        std::uint32_t* type, void* data, std::uint32_t* dataSize);
using RegSetValueExAImport = std::int32_t(__stdcall*)(std::uint32_t key, const char* name, std::uint32_t reserved,
                                                      std::uint32_t type, const void* data, std::uint32_t size);
inline constexpr GameGlobal<RegQueryInfoKeyAImport> g_importRegQueryInfoKeyA{0x655000};
inline constexpr GameGlobal<RegSetValueExAImport> g_importRegSetValueExA{0x655004};
inline constexpr GameGlobal<RegCloseKeyImport> g_importRegCloseKey{0x655008};
inline constexpr GameGlobal<RegCreateKeyExAImport> g_importRegCreateKeyExA{0x655010};
inline constexpr GameGlobal<RegDeleteKeyAImport> g_importRegDeleteKeyA{0x655014};
inline constexpr GameGlobal<RegOpenKeyExAImport> g_importRegOpenKeyExA{0x655018};
inline constexpr GameGlobal<RegEnumKeyExAImport> g_importRegEnumKeyExA{0x65501c};
inline constexpr GameGlobal<RegEnumValueAImport> g_importRegEnumValueA{0x655020};
inline constexpr GameGlobal<RegQueryValueExAImport> g_importRegQueryValueExA{0x655024};

// Win32\Mapping.cpp, Win32\Detach.cpp and the graphics loader.
using CreateFileAImport = void*(__stdcall*)(const char* name, std::uint32_t access, std::uint32_t share,
                                            void* security, std::uint32_t disposition, std::uint32_t flags,
                                            void* templateFile);
using ReadFileImport = int(__stdcall*)(void* file, void* buffer, std::uint32_t size, std::uint32_t* done,
                                       void* overlapped);
using WriteFileImport = int(__stdcall*)(void* file, const void* buffer, std::uint32_t size, std::uint32_t* done,
                                        void* overlapped);
using SetFilePointerImport = std::uint32_t(__stdcall*)(void* file, std::int32_t low, std::int32_t* high,
                                                       std::uint32_t method);
using GetFileSizeImport = std::uint32_t(__stdcall*)(void* file, std::uint32_t* high);
using CreateFileMappingAImport = void*(__stdcall*)(void* file, void* security, std::uint32_t protect,
                                                   std::uint32_t sizeHigh, std::uint32_t sizeLow, const char* name);
using MapViewOfFileImport = void*(__stdcall*)(void* mapping, std::uint32_t access, std::uint32_t offsetHigh,
                                              std::uint32_t offsetLow, std::uint32_t size);
using UnmapViewOfFileImport = int(__stdcall*)(const void* view);
using GetLastErrorImport = std::uint32_t(__stdcall*)();
using GetSystemInfoImport = void(__stdcall*)(void* info);
using VirtualQueryImport = std::uint32_t(__stdcall*)(const void* address, void* info, std::uint32_t size);
using VirtualProtectImport = int(__stdcall*)(void* address, std::uint32_t size, std::uint32_t protect,
                                             std::uint32_t* old);
using GetCurrentDirectoryAImport = std::uint32_t(__stdcall*)(std::uint32_t size, char* buffer);
using SetCurrentDirectoryAImport = int(__stdcall*)(const char* path);
using FindFirstFileAImport = void*(__stdcall*)(const char* name, void* data);
using FindCloseImport = int(__stdcall*)(void* find);
inline constexpr GameGlobal<CreateFileAImport> g_importCreateFileA{0x655194};
inline constexpr GameGlobal<ReadFileImport> g_importReadFile{0x6551f4};
inline constexpr GameGlobal<WriteFileImport> g_importWriteFile{0x6551a0};
inline constexpr GameGlobal<SetFilePointerImport> g_importSetFilePointer{0x6551f8};
inline constexpr GameGlobal<GetFileSizeImport> g_importGetFileSize{0x655190};
inline constexpr GameGlobal<CreateFileMappingAImport> g_importCreateFileMappingA{0x65518c};
inline constexpr GameGlobal<MapViewOfFileImport> g_importMapViewOfFile{0x655188};
inline constexpr GameGlobal<UnmapViewOfFileImport> g_importUnmapViewOfFile{0x655184};
inline constexpr GameGlobal<GetLastErrorImport> g_importGetLastError{0x6550e8};
using SetErrorModeImport = std::uint32_t(__stdcall*)(std::uint32_t mode);
inline constexpr GameGlobal<SetErrorModeImport> g_importSetErrorMode{0x65517c};  // (libs-r7: CTextException's constructor)
inline constexpr GameGlobal<GetSystemInfoImport> g_importGetSystemInfo{0x655200};
inline constexpr GameGlobal<VirtualQueryImport> g_importVirtualQuery{0x6551fc};
inline constexpr GameGlobal<VirtualProtectImport> g_importVirtualProtect{0x6550a8};
inline constexpr GameGlobal<GetCurrentDirectoryAImport> g_importGetCurrentDirectoryA{0x6550b8};
inline constexpr GameGlobal<SetCurrentDirectoryAImport> g_importSetCurrentDirectoryA{0x6550c8};
using CreateDirectoryAImport = int(__stdcall*)(const char* path, void* security);
inline constexpr GameGlobal<CreateDirectoryAImport> g_importCreateDirectoryA{0x6550cc};  // (r21-part1: CFTPThread::Main)
inline constexpr GameGlobal<FindFirstFileAImport> g_importFindFirstFileA{0x65508c};
inline constexpr GameGlobal<FindCloseImport> g_importFindClose{0x655098};

// DirectX::CDirectSound (DirectX\*.cpp): LoadLibraryA / GetProcAddress
// load dsound.dll in CDirectSound::Connect; the DirectSound object
// registers itself in g_directSound (constructor 0x5c1cc0, cleared by the
// destructor), where the buffers find it.
using LoadLibraryAImport = void*(__stdcall*)(const char* name);
using GetProcAddressImport = void*(__stdcall*)(void* module, const char* name);
inline constexpr GameGlobal<LoadLibraryAImport> g_importLoadLibraryA{0x65519c};
inline constexpr GameGlobal<GetProcAddressImport> g_importGetProcAddress{0x6551b4};
inline constexpr GameGlobal<void*> g_directSound{0x7e8c0c};
// Win32::priv::CWininetLoader (framework/win32_wininet_loader.cpp): loaded
// once per process (first constructor), failed when a step was missing; the
// six wininet.dll entry points the lobby's Internet code calls through.
inline constexpr GameGlobal<std::uint8_t> g_wininetLoadTried{0x7e9218};
inline constexpr GameGlobal<std::uint8_t> g_wininetLoadFailed{0x7e9219};
inline constexpr GameGlobal<void*> g_wininetInternetCloseHandle{0x7e921c};
inline constexpr GameGlobal<void*> g_wininetInternetSetStatusCallback{0x7e9208};
inline constexpr GameGlobal<void*> g_wininetInternetOpenA{0x7e920c};
inline constexpr GameGlobal<void*> g_wininetInternetConnectA{0x7e9214};
inline constexpr GameGlobal<void*> g_wininetInternetGetLastResponseInfoA{0x7e9204};
inline constexpr GameGlobal<void*> g_wininetFtpGetFileA{0x7e9210};
// The wrappers of those entry points (framework/win32_internet.cpp) set
// ERROR_MOD_NOT_FOUND (126) when wininet.dll is missing.
using SetLastErrorImport = void(__stdcall*)(std::uint32_t error);
inline constexpr GameGlobal<SetLastErrorImport> g_importSetLastError{0x6551f0};
// Lobby::CWinsockLoader (net/lobby_winsock.cpp, wip/lobby-r14): wsock32.dll
// is loaded once per process (first constructor); failed when it or one of
// its entry points is missing. The 17 entry points, in load order (socket,
// bind, getsockname, htonl, htons, inet_addr, ntohs, inet_ntoa,
// WSAGetLastError, gethostbyname, WSAStartup, WSACleanup, closesocket,
// shutdown, sendto, recvfrom, select), that the lobby's wrappers call.
inline constexpr GameGlobal<std::uint8_t> g_winsockLoadTried{0x7e8c28};
inline constexpr GameGlobal<std::uint8_t> g_winsockLoadFailed{0x7e8c29};
inline constexpr GameGlobal<void*[17]> g_winsockEntryPoints{0x7e8c2c};
// DirectX::CSoundEffect::Play (0x5c2fc0): the next key of a duplicate buffer.
inline constexpr GameGlobal<std::uint32_t> g_soundDuplicateCounter{0x7a0c00};

// Win32::DetachMemory (0x61ab60): the page size, read once with
// GetSystemInfo (dwPageSize) and kept (0 until the first call).
inline constexpr GameGlobal<std::uint32_t> g_detachPageSize{0x7e9220};

// ---- wip/ddraw-render: the DirectDraw wrappers (game/framework/directx_draw*.cpp)
using SetRectImport = int(__stdcall*)(void* rect, std::int32_t left, std::int32_t top, std::int32_t right,
                                      std::int32_t bottom);
using SendMessageAImport = std::int32_t(__stdcall*)(void* window, std::uint32_t message, std::uint32_t wParam,
                                                    std::uint32_t lParam);
using CoCreateInstanceImport = std::int32_t(__stdcall*)(const void* clsid, void* outer, std::uint32_t context,
                                                        const void* iid, void** out);
inline constexpr GameGlobal<SetRectImport> g_importSetRect{0x655330};                    // USER32.dll
inline constexpr GameGlobal<SendMessageAImport> g_importSendMessageA{0x6552f4};          // USER32.dll
inline constexpr GameGlobal<CoCreateInstanceImport> g_importCoCreateInstance{0x655384};  // ole32.dll
// The DirectX::CGameDrawer (in the game the CDrawer); set by its
// constructor 0x5b6c80, cleared by the destructor.
inline constexpr GameGlobal<void*> g_drawer{0x7e8bf0};
// The primary surface's RECT (0, 0, width, height), copied by
// CGameDrawer::SetPrimarySurface 0x5b7040, zeroed when it goes.
inline constexpr GameGlobal<std::int32_t[4]> g_primarySurfaceRect{0x7e8bf8};
// wip/ui-gdi batch: GDI32 imports of the UI text code (CControl::ShowTooltip
// 0x418550 measures the tooltip text; test/fake_gdi.h fakes them).
using SelectObjectImport = void*(__stdcall*)(void* dc, void* object);
using GetTextExtentPoint32AImport = int(__stdcall*)(void* dc, const char* text, std::int32_t length, void* size);
using SetBkModeImport = std::int32_t(__stdcall*)(void* dc, std::int32_t mode);
using SetTextColorImport = std::uint32_t(__stdcall*)(void* dc, std::uint32_t colour);
using SetBkColorImport = std::uint32_t(__stdcall*)(void* dc, std::uint32_t colour);
using TextOutAImport = int(__stdcall*)(void* dc, std::int32_t x, std::int32_t y, const char* text, std::int32_t length);
inline constexpr GameGlobal<SelectObjectImport> g_importSelectObject{0x655030};
inline constexpr GameGlobal<GetTextExtentPoint32AImport> g_importGetTextExtentPoint32A{0x655038};
inline constexpr GameGlobal<SetBkModeImport> g_importSetBkMode{0x655054};
inline constexpr GameGlobal<SetTextColorImport> g_importSetTextColor{0x655058};
inline constexpr GameGlobal<SetBkColorImport> g_importSetBkColor{0x655078};
inline constexpr GameGlobal<TextOutAImport> g_importTextOutA{0x655068};
using DeleteObjectImport = int(__stdcall*)(void* object);  // wip/dialog-r9 (Dialog::Shutdown)
inline constexpr GameGlobal<DeleteObjectImport> g_importDeleteObject{0x65505c};
// wip/text-r6 batch: the text surface (Dirk\Text.cpp: CTextSurface::DrawText
// 0x4a8090, Lock 0x4a8bd0; test/fake_gdi.h fakes them).
using CreateCompatibleDCImport = void*(__stdcall*)(void* dc);
using DeleteDCImport = int(__stdcall*)(void* dc);
using GdiFlushImport = int(__stdcall*)();
using DrawTextAImport = std::int32_t(__stdcall*)(void* dc, const char* text, std::int32_t length, void* rect,
                                                 std::uint32_t format);
inline constexpr GameGlobal<CreateCompatibleDCImport> g_importCreateCompatibleDC{0x65506c};
inline constexpr GameGlobal<DeleteDCImport> g_importDeleteDC{0x655064};
inline constexpr GameGlobal<GdiFlushImport> g_importGdiFlush{0x655080};
inline constexpr GameGlobal<DrawTextAImport> g_importDrawTextA{0x6552ec};  // USER32.dll
using GetStockObjectImport = void*(__stdcall*)(std::int32_t object);
using CreateFontIndirectAImport = void*(__stdcall*)(const void* logFont);
inline constexpr GameGlobal<GetStockObjectImport> g_importGetStockObject{0x65503c};
inline constexpr GameGlobal<CreateFontIndirectAImport> g_importCreateFontIndirectA{0x655040};
using GetDCImport = void*(__stdcall*)(void* window);
using ReleaseDCImport = int(__stdcall*)(void* window, void* dc);
using CreateDIBSectionImport = void*(__stdcall*)(void* dc, const void* info, std::uint32_t usage, void** bits,
                                                 void* section, std::uint32_t offset);
inline constexpr GameGlobal<GetDCImport> g_importGetDC{0x6552b4};          // USER32.dll
inline constexpr GameGlobal<ReleaseDCImport> g_importReleaseDC{0x6552d8};  // USER32.dll
inline constexpr GameGlobal<CreateDIBSectionImport> g_importCreateDIBSection{0x655060};
// wip/drawer-r9: CMouseSurface::SetPosition 0x4691e0 (USER32) and
// CTextSurface::Destroy 0x4a7d30 (GDI32).
using IntersectRectImport = int(__stdcall*)(void* out, const void* a, const void* b);
inline constexpr GameGlobal<IntersectRectImport> g_importIntersectRect{0x6552fc};  // USER32.dll
// (DeleteObject: g_importDeleteObject above.)
// wip/dialog-r10: the GDI text code of Dirk\dialog.cpp (ui_text_draws.cpp,
// ui_dialog_fonts.cpp, ui_edit_text.cpp; test/fake_gdi.h fakes them).
using CreateRectRgnImport = void*(__stdcall*)(std::int32_t left, std::int32_t top, std::int32_t right,
                                              std::int32_t bottom);
using SelectClipRgnImport = std::int32_t(__stdcall*)(void* dc, void* region);
using GetTextMetricsAImport = int(__stdcall*)(void* dc, void* metrics);
using GetTextExtentExPointAImport = int(__stdcall*)(void* dc, const char* text, std::int32_t length,
                                                    std::int32_t maxExtent, std::int32_t* fit, std::int32_t* dx,
                                                    void* size);
using MoveToExImport = int(__stdcall*)(void* dc, std::int32_t x, std::int32_t y, void* point);
using LineToImport = int(__stdcall*)(void* dc, std::int32_t x, std::int32_t y);
using CreatePenImport = void*(__stdcall*)(std::int32_t style, std::int32_t width, std::uint32_t colour);
using GetDeviceCapsImport = std::int32_t(__stdcall*)(void* dc, std::int32_t index);
inline constexpr GameGlobal<CreateRectRgnImport> g_importCreateRectRgn{0x655048};
inline constexpr GameGlobal<SelectClipRgnImport> g_importSelectClipRgn{0x65504c};
inline constexpr GameGlobal<GetTextMetricsAImport> g_importGetTextMetricsA{0x655034};
// libs-r11: the credits text's fonts (ui/credits_fonts.cpp).
using GetCurrentObjectImport = void*(__stdcall*)(void* dc, std::uint32_t type);
using CreateFontAImport = void*(__stdcall*)(std::int32_t height, std::int32_t width, std::int32_t escapement,
                                            std::int32_t orientation, std::int32_t weight, std::uint32_t italic,
                                            std::uint32_t underline, std::uint32_t strikeOut, std::uint32_t charSet,
                                            std::uint32_t outPrecision, std::uint32_t clipPrecision,
                                            std::uint32_t quality, std::uint32_t pitchAndFamily, const char* face);
inline constexpr GameGlobal<GetCurrentObjectImport> g_importGetCurrentObject{0x655084};
inline constexpr GameGlobal<CreateFontAImport> g_importCreateFontA{0x65507c};
inline constexpr GameGlobal<GetTextExtentExPointAImport> g_importGetTextExtentExPointA{0x655074};
inline constexpr GameGlobal<MoveToExImport> g_importMoveToEx{0x655070};
inline constexpr GameGlobal<LineToImport> g_importLineTo{0x65502c};
inline constexpr GameGlobal<CreatePenImport> g_importCreatePen{0x655050};
inline constexpr GameGlobal<GetDeviceCapsImport> g_importGetDeviceCaps{0x655044};
// DirectX::CGameMainWindow's handlers (Gamebase.cpp 0x5b5dc0..0x5b5e50; USER32).
using DefWindowProcAImport = std::uint32_t(__stdcall*)(void* window, std::uint32_t message, std::uint32_t wParam,
                                                       std::uint32_t lParam);
using PaintImport = std::uint32_t(__stdcall*)(void* window, void* paint);
inline constexpr GameGlobal<DefWindowProcAImport> g_importDefWindowProcA{0x655324};  // USER32.dll
inline constexpr GameGlobal<PaintImport> g_importBeginPaint{0x65532c};               // USER32.dll
inline constexpr GameGlobal<PaintImport> g_importEndPaint{0x655328};                 // USER32.dll
// The critical-section imports (Win32::CCriticalSection::Enter / Leave
// 0x60d670 / 0x60d680; they return void, EAX is passed on).
using CriticalSectionImport = std::uint32_t(__stdcall*)(void* section);
inline constexpr GameGlobal<CriticalSectionImport> g_importEnterCriticalSection{0x6550fc};  // KERNEL32.dll
inline constexpr GameGlobal<CriticalSectionImport> g_importLeaveCriticalSection{0x655128};  // KERNEL32.dll
// wip/ui-gdi batch: the dropdown whose list is open (CDropdown::OnArrowClicked
// 0x422590 sets it; OnFocusChanged and Draw close other open lists).
inline constexpr GameGlobal<std::uint32_t> g_openDropdown{0x7a8244};

// wip/images-r4 batch: the C runtime's stderr (&_iob[2]), where libpng's
// default error and warning handlers print (png_error 0x5a9e20).
struct CrtFile {
    std::uint8_t opaque[0x20];  // MSVC 6 FILE
};
inline constexpr GameGlobal<CrtFile> g_crtStderr{0x7a5a90};
// PaintLib's trace file name (operator new copy; ~CPicDecoder frees it).
inline constexpr GameGlobal<char*> g_paintlibTraceFile{0x7e8bbc};
// PaintLib's trace level: messages are traced from level 0 up (libs-r13).
inline constexpr GameGlobal<std::int32_t> g_paintlibTraceLevel{0x7e8bb8};

// stubs-r5 batch: the C runtime's atexit table (__onexitbegin/__onexitend,
// grown by _onexit 0x61e794; exit() runs it backwards). The in-process
// tests of the static-initializer stubs take back the entries they add.
inline constexpr GameGlobal<std::uintptr_t*> g_onexitEnd{0x7eaac0};
inline constexpr GameGlobal<std::uintptr_t*> g_onexitBegin{0x7eaac4};


// wip/events-r8 batch: CLogicThread::ProcessEvents (logic/events/).
// The scroll mode from the game config (GameConfig::Dword78, OnStart
// 0x53ca52): 0 = scroll by dragging with the right button, 1 = at the
// screen edges (ProcessEvents' EdgeScroll; RightUp then allows longer
// clicks).
inline constexpr GameGlobal<std::int32_t> g_scrollMode{0x7dfd80};
// The scroll speed: GameConfig::Dword7C * 4 (OnStart 0x53ca64); keys and
// drags move the camera by it.
inline constexpr GameGlobal<std::int32_t> g_scrollSpeed{0x7acf84};
// Where the drag selection started (the map click, ProcessEvents 0x533980).
inline constexpr GameGlobal<std::int32_t> g_dragStartX{0x7dfb9c};
inline constexpr GameGlobal<std::int32_t> g_dragStartY{0x7dfb98};
// The cheat input: g_cheatKeys counts the keys of the sequence typed so far
// (O I U J K: 1..5); at K (5) g_cheatMode becomes 9 and the next keys go to
// the cheat handler (F7 ends it).
inline constexpr GameGlobal<std::int32_t> g_cheatMode{0x7dfda8};
inline constexpr GameGlobal<std::int32_t> g_cheatKeys{0x7dfdac};
// 1 from OnStart (0x53ca78): a building placed from the build menu ends the
// placement (ProcessEvents 0x533109); name from that use.
inline constexpr GameGlobal<std::int32_t> g_placeOneBuilding{0x730f54};
// The -record / -play command-line options (CConsoleThread::OnStart):
// commands go to / also come from Siedler3.evt. ProcessEvents sends
// scrolls as commands while recording and ignores map input while playing.
inline constexpr GameGlobal<std::uint8_t> g_optionRecord{0x7a800a};
inline constexpr GameGlobal<std::uint8_t> g_optionPlay{0x7a800b};
// Set by the -netmon command-line option (App_sub_405e50 0x405f7b); copied to
// CNetBounceThread +0x58, which then logs the events it records or replays.
inline constexpr GameGlobal<std::uint8_t> g_optionNetMon{0x7a8009};
// Set by the -demo command-line option (App_sub_405e50 0x406052); the main
// window then hides the system cursor (CSiedlerMainWindow::Create).
inline constexpr GameGlobal<std::uint8_t> g_optionDemo{0x7a8018};
// --- events-r8 part A (build menu, settler menus) ---
// (end of the part)
//
// --- events-r8 part B (statistics) ---
// (end of the part)
//
// --- events-r8 part C (building info) ---
// (end of the part)
//
// --- events-r8 part D (message menus, players, soldiers) ---
// (end of the part)
//
// --- events-r8 end ---
//
// --- console-r9 ---
// CSiedlerMainWindow::WindowProc 0x45c820: how deep window procedures are
// nested (incremented around the dispatch) and the message being handled.
inline constexpr GameGlobal<std::uint32_t> g_windowProcDepth{0x7a8dd0};
inline constexpr GameGlobal<std::uint32_t> g_windowProcMessage{0x7a8dd4};
// (end of the part)

// --- logic-r9 ---
// CLogicThread::CommitMultiplayerSave / DiscardMultiplayerTempSave (0x50af70, 0x50b3c0).
using DeleteFileAImport = int(__stdcall*)(const char* path);
using MoveFileAImport = int(__stdcall*)(const char* existing, const char* target);
inline constexpr GameGlobal<DeleteFileAImport> g_importDeleteFileA{0x6550a0};  // KERNEL32.dll
inline constexpr GameGlobal<MoveFileAImport> g_importMoveFileA{0x6550c0};      // KERNEL32.dll
// CLogicThread::OnStart (0x53c9e0).
inline constexpr GameGlobal<std::int32_t> g_configDword80{0x7acf80};  // GameConfig::Dword80 at game start (read by PrepareDrawData 0x52233d)
inline constexpr GameGlobal<std::uint8_t> g_flag7deb48{0x7deb48};     // 1 at game start (no other use found)
inline constexpr GameGlobal<void*> g_soundData{0x7a8014};             // the CSoundData (the drawer's +0x5f6bc, stored by 0x42edc2)
// CD numbers (the menu's -map start sets all of them to -1, 0x493ae6):
inline constexpr GameGlobal<std::int32_t> g_cdTriedFirst{0x7a7c10};   // OnStart waits up to 5 s for this CD
inline constexpr GameGlobal<std::int32_t> g_cdUnk14{0x7a7c14};        // OnMainMenuResult code 10: (this & g_cdUnk1c) | g_cdUnk20 is the CD asked for
inline constexpr GameGlobal<std::int32_t> g_cdUnk1c{0x7a7c1c};        // or-ed with g_cdTriedFirst: 1 "insert CD 2", 2 "the Mission CD"
inline constexpr GameGlobal<std::int32_t> g_cdUnk20{0x7a7c20};        // and-ed with g_installedCd: 0 "insert CD 1"
// (end of logic-r9)

// --- libs-r10 ---
// Win32::RecordExceptionInfo and its helpers (Dawson's crash report,
// thirdparty/exception_handler.cpp).
using GetModuleFileNameAImport = std::uint32_t(__stdcall*)(const void* module, char* buffer, std::uint32_t size);
using WvsprintfAImport = int(__stdcall*)(char* buffer, const char* format, char* arguments);
using WsprintfAImport = int(__cdecl*)(char* buffer, const char* format, ...);
using LstrlenAImport = int(__stdcall*)(const char* text);
using LstrcpyAImport = char*(__stdcall*)(char* to, const char* from);
using GetFileTimeImport = int(__stdcall*)(void* file, void* creation, void* access, void* write);
using FileTimeToLocalFileTimeImport = int(__stdcall*)(const void* time, void* local);
using FileTimeToDosDateTimeImport = int(__stdcall*)(const void* time, std::uint16_t* date, std::uint16_t* timeOfDay);
using GetSystemTimeAsFileTimeImport = void(__stdcall*)(void* time);
using GetUserNameAImport = int(__stdcall*)(char* buffer, std::uint32_t* size);
using GlobalMemoryStatusImport = void(__stdcall*)(void* status);
inline constexpr GameGlobal<GetModuleFileNameAImport> g_importGetModuleFileNameA{0x6550ac};  // KERNEL32.dll
inline constexpr GameGlobal<WvsprintfAImport> g_importWvsprintfA{0x655310};  // USER32.dll
inline constexpr GameGlobal<WsprintfAImport> g_importWsprintfA{0x6552d0};  // USER32.dll
inline constexpr GameGlobal<LstrlenAImport> g_importLstrlenA{0x655208};  // KERNEL32.dll
inline constexpr GameGlobal<LstrcpyAImport> g_importLstrcpyA{0x655204};  // KERNEL32.dll
inline constexpr GameGlobal<GetFileTimeImport> g_importGetFileTime{0x65520c};  // KERNEL32.dll
inline constexpr GameGlobal<FileTimeToLocalFileTimeImport> g_importFileTimeToLocalFileTime{0x655214};  // KERNEL32.dll
inline constexpr GameGlobal<FileTimeToDosDateTimeImport> g_importFileTimeToDosDateTime{0x655210};  // KERNEL32.dll
inline constexpr GameGlobal<GetSystemTimeAsFileTimeImport> g_importGetSystemTimeAsFileTime{0x65521c};  // KERNEL32.dll
inline constexpr GameGlobal<GetUserNameAImport> g_importGetUserNameA{0x65500c};  // ADVAPI32.dll
inline constexpr GameGlobal<GlobalMemoryStatusImport> g_importGlobalMemoryStatus{0x655218};  // KERNEL32.dll
// Set by RecordExceptionInfo 0x61b990: the report is written only once.
inline constexpr GameGlobal<std::uint32_t> g_crashReportWritten{0x7e9224};
// (end of libs-r10)
// --- drawer-r10 ---
// DirectX::CGameThread::OnStart / CApplication::OnStart (0x5b6160 / 0x5b8d40):
// CoInitializeEx through GetProcAddress(GetModuleHandleA("ole32")), else CoInitialize.
using GetModuleHandleAImport = void*(__stdcall*)(const char* name);
using CoInitializeImport = std::int32_t(__stdcall*)(void* reserved);
inline constexpr GameGlobal<GetModuleHandleAImport> g_importGetModuleHandleA{0x6551ac};  // KERNEL32.dll
inline constexpr GameGlobal<CoInitializeImport> g_importCoInitialize{0x65537c};          // ole32.dll
// SurfaceCopy_MeasureTime (0x5c4140): the timers.
using QueryPerformanceImport = int(__stdcall*)(std::int64_t* value);  // (LARGE_INTEGER*)
using GetTickCountImport = std::uint32_t(__stdcall*)();
inline constexpr GameGlobal<QueryPerformanceImport> g_importQueryPerformanceCounter{0x6551b8};    // KERNEL32.dll
inline constexpr GameGlobal<QueryPerformanceImport> g_importQueryPerformanceFrequency{0x6551bc};  // KERNEL32.dll
inline constexpr GameGlobal<GetTickCountImport> g_importGetTickCount{0x6550b4};                   // KERNEL32.dll
// ImportThunk_622a41 (msvc6/import_thunks.cpp): jmp [GetCurrentThreadId].
using GetCurrentThreadIdImport = std::uint32_t(__stdcall*)();
inline constexpr GameGlobal<GetCurrentThreadIdImport> g_importGetCurrentThreadId{0x65526c};  // KERNEL32.dll
// Cpu_Detect / Cpu_HasMmx (0x5c3810 / 0x5c3970): what was found about the
// CPU (written only; SurfaceCopy_SelectFastest reads g_cpuHasMmx).
inline constexpr GameGlobal<std::uint32_t> g_cpuSignature{0x7e8c10};    // cpuid(1) EAX & 0x3fff, 0 without cpuid
inline constexpr GameGlobal<std::uint32_t> g_cpuIsPentium{0x7e8c14};    // 1: family 5
inline constexpr GameGlobal<std::uint32_t> g_cpuIsPentiumPro{0x7e8c18}; // 1: family 6 model 1
inline constexpr GameGlobal<std::uint32_t> g_cpuIsPentiumII{0x7e8c1c};  // 1: family 6 model 3
inline constexpr GameGlobal<std::uint32_t> g_cpuHasMmx{0x7e8c20};       // Cpu_HasMmx's result
inline constexpr GameGlobal<std::uint32_t> g_cpuidUsable{0x7a12ac};     // 1 at start; 0 when cpuid faulted (see Cpu_HasMmx)
inline constexpr GameGlobal<const char*> g_cpuName{0x7a12b0};           // "Unknown CPU" (0x7a12b4) or a name Cpu_Detect set
// CDrawer::InitSurfaces (0x42e430).
inline constexpr GameGlobal<std::int32_t> g_landscapeExtraWidth{0x730f44};   // 32: the landscape surface is this much wider than the view
inline constexpr GameGlobal<std::int32_t> g_landscapeExtraHeight{0x730f48};  // 102: and this much higher
inline constexpr GameGlobal<std::uint32_t> g_gfxGroupSet{0x7a7ff8};          // CGraphicsData::Open's groupSet (set by 0x40ee3b / 0x40ef2e)
// (end of drawer-r10)
// --- console-r10 ---
// Win32::CTimer (win32_timer.cpp), CMessageQueue::ProcessMessage, CCDAudio::
// CreateCallbackWindow, DetachModule.
using TimePeriodImport = std::uint32_t(__stdcall*)(std::uint32_t period);
using TimeSetEventImport = std::uint32_t(__stdcall*)(std::uint32_t delay, std::uint32_t resolution, void* proc,
                                                     std::uint32_t user, std::uint32_t flags);
using TimeKillEventImport = std::uint32_t(__stdcall*)(std::uint32_t id);
using GetMessageAImport = int(__stdcall*)(void* message, void* window, std::uint32_t first, std::uint32_t last);
using MessageCallImport = std::int32_t(__stdcall*)(const void* message);  // TranslateMessage / DispatchMessageA (MSG*)
using RegisterClassExAImport = std::uint16_t(__stdcall*)(const void* windowClass);  // WNDCLASSEXA*
using CreateWindowExAImport = void*(__stdcall*)(std::uint32_t exStyle, const char* className, const char* title,
                                                std::uint32_t style, std::int32_t x, std::int32_t y,
                                                std::int32_t width, std::int32_t height, void* parent, void* menu,
                                                void* instance, void* param);
inline constexpr GameGlobal<TimePeriodImport> g_importTimeBeginPeriod{0x65535c};            // _INMM.dll
inline constexpr GameGlobal<TimePeriodImport> g_importTimeEndPeriod{0x655360};              // _INMM.dll
inline constexpr GameGlobal<TimeSetEventImport> g_importTimeSetEvent{0x655364};             // _INMM.dll
inline constexpr GameGlobal<TimeKillEventImport> g_importTimeKillEvent{0x655368};           // _INMM.dll
inline constexpr GameGlobal<GetMessageAImport> g_importGetMessageA{0x65533c};               // USER32.dll
inline constexpr GameGlobal<MessageCallImport> g_importTranslateMessage{0x6552e8};          // USER32.dll
inline constexpr GameGlobal<MessageCallImport> g_importDispatchMessageA{0x6552e4};          // USER32.dll
inline constexpr GameGlobal<RegisterClassExAImport> g_importRegisterClassExA{0x655314};     // USER32.dll
inline constexpr GameGlobal<CreateWindowExAImport> g_importCreateWindowExA{0x655340};       // USER32.dll
// CSiedlerMainWindow's input members (main_window_input.cpp).
using GetMessagePosImport = std::uint32_t(__stdcall*)();
using ShowCursorImport = std::int32_t(__stdcall*)(std::int32_t show);
using SetCursorImport = void*(__stdcall*)(void* cursor);
using ClientToScreenImport = std::int32_t(__stdcall*)(void* window, void* point);  // POINT*
inline constexpr GameGlobal<GetMessagePosImport> g_importGetMessagePos{0x6552b0};    // USER32.dll
inline constexpr GameGlobal<ShowCursorImport> g_importShowCursor{0x6552f8};          // USER32.dll
inline constexpr GameGlobal<SetCursorImport> g_importSetCursor{0x6552ac};            // USER32.dll
inline constexpr GameGlobal<ClientToScreenImport> g_importClientToScreen{0x6552bc};  // USER32.dll
// Menus::priv::CDrawer::PlayVideo (menu_drawer_video.cpp, b3-part6).
using GetClientRectImport = std::int32_t(__stdcall*)(void* window, void* rect);  // RECT*
using MoveWindowImport = std::int32_t(__stdcall*)(void* window, std::int32_t x, std::int32_t y, std::int32_t width,
                                                  std::int32_t height, std::int32_t repaint);
inline constexpr GameGlobal<GetClientRectImport> g_importGetClientRect{0x6552cc};    // USER32.dll
inline constexpr GameGlobal<MoveWindowImport> g_importMoveWindow{0x6552c8};          // USER32.dll
// CSiedlerMainWindow::OnDisplayChange (main_window_display.cpp, console-r11).
using LoadCursorAImport = void*(__stdcall*)(void* instance, const char* name);
inline constexpr GameGlobal<LoadCursorAImport> g_importLoadCursorA{0x6552b8};        // USER32.dll
// The CRT's __mb_cur_max (1 for single-byte code pages; CSiedlerMainWindow::OnChar).
inline constexpr GameGlobal<std::int32_t> g_mbCurMax{0x7a5808};
// The CRT's _pctype: the character-class table (C locale: 0x7a5f8a, so that
// index -1, EOF, works), read by isdigit / isspace / atol (libs-r11).
inline constexpr GameGlobal<const std::uint16_t*> g_pctype{0x7a5f80};
using GetCursorPosImport = std::int32_t(__stdcall*)(void* point);     // POINT*
using ClipCursorImport = std::int32_t(__stdcall*)(const void* rect);  // const RECT* or null
inline constexpr GameGlobal<GetCursorPosImport> g_importGetCursorPos{0x6552c4};  // USER32.dll
inline constexpr GameGlobal<ClipCursorImport> g_importClipCursor{0x6552c0};      // USER32.dll
// (end of console-r10)
// wip/dialog-r10: the CRT's MB_CUR_MAX (__mb_cur_max; 1 in the single-byte
// locale; CEditControl::OnChar accepts non-ASCII characters only when it
// isn't 1).
// (end of dialog-r10)

// framework-r11: the Win32 window classes (framework/win32_windows.cpp).
using RegisterClassAImport = std::uint16_t(__stdcall*)(const void* windowClass);  // const WNDCLASSA*
using LoadResourceIdImport = void*(__stdcall*)(void* instance, std::uintptr_t name);  // LoadIconA / LoadCursorA
using GetSystemMetricsImport = std::int32_t(__stdcall*)(std::int32_t index);
using PostQuitMessageImport = void(__stdcall*)(std::int32_t exitCode);
using GetWindowLongAImport = std::int32_t(__stdcall*)(void* window, std::int32_t index);
using SetWindowLongAImport = std::int32_t(__stdcall*)(void* window, std::int32_t index, std::int32_t value);
inline constexpr GameGlobal<RegisterClassAImport> g_importRegisterClassA{0x65534c};      // USER32.dll
inline constexpr GameGlobal<LoadResourceIdImport> g_importLoadIconA{0x65530c};          // USER32.dll
// g_importLoadCursorA (0x6552b8) is declared above (console-r11, a const char* name).
inline constexpr GameGlobal<GetSystemMetricsImport> g_importGetSystemMetrics{0x655308};  // USER32.dll
inline constexpr GameGlobal<PostQuitMessageImport> g_importPostQuitMessage{0x65531c};    // USER32.dll
using MsgWaitForMultipleObjectsImport = std::uint32_t(__stdcall*)(std::uint32_t count, const void* handles,
                                                                  std::int32_t waitAll, std::uint32_t timeout,
                                                                  std::uint32_t wakeMask);
inline constexpr GameGlobal<MsgWaitForMultipleObjectsImport> g_importMsgWaitForMultipleObjects{0x6552dc};  // USER32
using WaitForMultipleObjectsImport = std::uint32_t(__stdcall*)(std::uint32_t count, const void* handles,
                                                               std::int32_t waitAll, std::uint32_t timeout);
inline constexpr GameGlobal<WaitForMultipleObjectsImport> g_importWaitForMultipleObjects{0x6550c4};  // KERNEL32 (s5)
inline constexpr GameGlobal<GetWindowLongAImport> g_importGetWindowLongA{0x655318};      // USER32.dll
inline constexpr GameGlobal<SetWindowLongAImport> g_importSetWindowLongA{0x655338};      // USER32.dll
// Where a Win32::CWindow keeps its object pointer in the window's extra
// bytes (the class's own cbWndExtra, set by CWindow::CreateEx), and the
// window being created (attached by the window procedure on its first
// message, then cleared).
inline constexpr GameGlobal<std::int32_t> g_windowObjectOffset{0x7e9170};
inline constexpr GameGlobal<void*> g_windowBeingCreated{0x7e9174};
using GetCurrentThreadImport = void*(__stdcall*)();
inline constexpr GameGlobal<GetCurrentThreadImport> g_importGetCurrentThread{0x6551e4};  // KERNEL32.dll
// DirectX::CGameApp::StopThreads runs (its re-entry guard).
inline constexpr GameGlobal<std::uint8_t> g_stoppingThreads{0x7e8c08};
// (end of framework-r11)

// console-r12: the registry names of the configuration (std::strings built
// by static initializers; Dirk\ConsoleInit.cpp).
// The settings key: the base key 0x7a7fc8 + "\General" (initializer 0x40bb40).
inline constexpr GameGlobal<msvc6::String> g_settingsKeyPath{0x7a7fb8};
// The value the serial number is stored in (initializer 0x40bf60; S3.EXE's
// GOG patch renamed it, so that it is never found there).
inline constexpr GameGlobal<msvc6::String> g_serialValueName{0x7a7f88};
// A CLSID key under HKEY_CLASSES_ROOT that keeps the serial's seed and the
// campaign progress (initializer 0x40ca00).
inline constexpr GameGlobal<msvc6::String> g_clsidKeyPath{0x7a7d68};
// "Seed": the serial's keystream seed in that key (initializer 0x40ca50).
inline constexpr GameGlobal<msvc6::String> g_seedValueName{0x7a7d58};
// r20-part4: "S3Qota1.DAT" (static initializer 0x473390, Dirk\Net.cpp), the
// marker file handed to ProtectCD_RunEmbeddedCheck by PromptForCD 0x497040.
inline constexpr GameGlobal<msvc6::String> g_amazonsCdMarker{0x7a9808};
// The random maps' folder name "Random" (static std::string of Dirk/Net.cpp,
// initialized by 0x473da0); CMapSelectDialog::UpdateMapTypeTabs 0x482d00
// copies it into the dialog's folder on the random-map tab (r20-part4).
inline constexpr GameGlobal<msvc6::String> g_randomMapFolder{0x7a96a8};
// The registry value names of the settings (GameConfig::ReadCampaigns
// 0x410370, GameConfig::WriteSettings 0x40f4a0).
inline constexpr GameGlobal<msvc6::String> g_campaignsValueName{0x7a7ce8};        // "Campaigns"
inline constexpr GameGlobal<msvc6::String> g_campaignsPlusValueName{0x7a7cd8};    // "CampaignsPlus"
inline constexpr GameGlobal<msvc6::String> g_playerNameValueName{0x7a7f78};       // "Playername"
inline constexpr GameGlobal<msvc6::String> g_clanFlagValueName{0x7a7cb8};         // "ClanFlag"
inline constexpr GameGlobal<msvc6::String> g_waitVBlankValueName{0x7a7f48};       // "WaitVBlank"
inline constexpr GameGlobal<msvc6::String> g_resolutionValueName{0x7a7e48};       // "Resolution"
inline constexpr GameGlobal<msvc6::String> g_introValueName{0x7a7dc8};            // "Intro"
inline constexpr GameGlobal<msvc6::String> g_gdiMouseValueName{0x7a7e58};         // "GDIMouse"
inline constexpr GameGlobal<msvc6::String> g_gameZoneSelectionValueName{0x7a7da8};  // "GameZoneSelection"
inline constexpr GameGlobal<msvc6::String> g_firstLogonValueName{0x7a7d98};       // "FirstLogon"
inline constexpr GameGlobal<msvc6::String> g_fontValueName{0x7a7d88};             // "Font"
inline constexpr GameGlobal<msvc6::String> g_fontSizeValueName{0x7a7d78};         // "FontSize"
inline constexpr GameGlobal<msvc6::String> g_bannerIdValueName{0x7a7d48};         // "BannerId"
inline constexpr GameGlobal<msvc6::String> g_bannerSubIdValueName{0x7a7d38};      // "BannerSubId"
inline constexpr GameGlobal<msvc6::String> g_newbieValueName{0x7a7ca8};           // "Newbie"
// r20-part1: the other value names GameConfig::ReadSettings 0x40d700 reads.
inline constexpr GameGlobal<msvc6::String> g_noAlphaValueName{0x7a7f58};          // "NoAlpha"
inline constexpr GameGlobal<msvc6::String> g_noFlipValueName{0x7a7f68};           // "NoFlip"
inline constexpr GameGlobal<msvc6::String> g_systemBackBufferValueName{0x7a7e68}; // "SystemBackBuffer"
inline constexpr GameGlobal<msvc6::String> g_fogSpeedValueName{0x7a7e38};         // "FogSpeed"
inline constexpr GameGlobal<msvc6::String> g_scrollModeValueName{0x7a7e28};       // "ScrollMode"
inline constexpr GameGlobal<msvc6::String> g_scrollSpeedValueName{0x7a7e18};      // "ScrollSpeed"
inline constexpr GameGlobal<msvc6::String> g_buildHelpValueName{0x7a7e08};        // "BuildHelp"
inline constexpr GameGlobal<msvc6::String> g_soundFormatValueName{0x7a7df8};      // "SoundFormat"
inline constexpr GameGlobal<msvc6::String> g_cdAudioValueName{0x7a7de8};          // "CDAudio"
inline constexpr GameGlobal<msvc6::String> g_videoFormatValueName{0x7a7dd8};      // "VideoFormat"
inline constexpr GameGlobal<msvc6::String> g_messageLevelValueName{0x7a7db8};     // "MessageLevel"
inline constexpr GameGlobal<msvc6::String> g_missionValueName{0x7a7d28};          // "Mission"
inline constexpr GameGlobal<msvc6::String> g_plusValueName{0x7a7d18};             // "Plus"
inline constexpr GameGlobal<msvc6::String> g_goldValueName{0x7a7d08};             // "Gold"
inline constexpr GameGlobal<msvc6::String> g_tipsAndTricksValueName{0x7a7cc8};    // "Tips&Tricks"
inline constexpr GameGlobal<msvc6::String> g_languageValueName{0x7a7cf8};         // "Language"
// The lobby's index server list key: the base key 0x7a7fc8 + "\Index Server"
// (initializer 0x40bca0); its values' names are "host:port" entries.
inline constexpr GameGlobal<msvc6::String> g_indexServerKeyPath{0x7a7fa8};
// The index server used when that key lists none.
inline constexpr GameGlobal<msvc6::String> g_defaultIndexServer{0x7a7c98};  // "siedler3svr.bluebyte.de:3344"
// The key the CD callback window's procedure looks its CCDAudio up with
// (an HWND; the skip-list dictionary 0x7e9180 takes it by address).
inline constexpr GameGlobal<std::uint32_t> g_cdAudioWindowKey{0x7e91f8};
// (end of console-r12)
// framework-r12: MSVCIRT's ios::basefield (a static const long: dec | oct |
// hex; the inlined "<< hex" of CStructuredException::Describe).
inline constexpr GameGlobal<std::int32_t> g_iosBasefield{0x65da24};
using MessageBoxAImport = int(__stdcall*)(void* window, const char* text, const char* caption, std::uint32_t type);
inline constexpr GameGlobal<MessageBoxAImport> g_importMessageBoxA{0x655320};  // USER32.dll (the error boxes)
using GetSystemTimeImport = void(__stdcall*)(void* systemTime);  // SYSTEMTIME*
inline constexpr GameGlobal<GetSystemTimeImport> g_importGetSystemTime{0x6550d8};  // KERNEL32 (WinMain's year check, s5)
// s5: ProtectCD_RunEmbeddedCheck 0x5b2f70 (framework/protect_cd.cpp).
using GetVersionExAImport = int(__stdcall*)(void* info);  // OSVERSIONINFOA*
using GetTempPathAImport = std::uint32_t(__stdcall*)(std::uint32_t size, char* buffer);
using GetTempFileNameAImport = std::uint32_t(__stdcall*)(const char* folder, const char* prefix, std::uint32_t unique,
                                                         char* name);
using FreeLibraryImport = int(__stdcall*)(void* module);
inline constexpr GameGlobal<GetVersionExAImport> g_importGetVersionExA{0x6551b0};        // KERNEL32
inline constexpr GameGlobal<GetTempPathAImport> g_importGetTempPathA{0x6551a8};          // KERNEL32
inline constexpr GameGlobal<GetTempFileNameAImport> g_importGetTempFileNameA{0x6551a4};  // KERNEL32
inline constexpr GameGlobal<FreeLibraryImport> g_importFreeLibrary{0x655198};            // KERNEL32
// Set by ProtectCD_RunEmbeddedCheck: 1 on Windows NT (platform id 2).
inline constexpr GameGlobal<std::uint8_t> g_isWindowsNT{0x7e8bc0};
// The copy protection's cookie: -1 until the first check, then (day of the
// week + 1) * 253; returned when the check passes.
inline constexpr GameGlobal<std::int32_t> g_protectCdCookie{0x735b1c};
// The embedded ProtectCD.dll image (0x68000 bytes), its size, and the RVA
// of the export the check calls (_Z8799@8, 0x49c0).
inline constexpr GameGlobal<std::uint8_t> g_protectCdImage{0x735b58};
inline constexpr GameGlobal<std::uint32_t> g_protectCdImageSize{0x79db58};
inline constexpr GameGlobal<std::uint32_t> g_protectCdExportOffset{0x79db68};
// MSVCIRT's cerr (an ostream_withassign; CThread::HandleUnhandledException
// writes the report there when nobody is told).
inline constexpr GameGlobal<std::uint8_t> g_cerr{0x7e92d0};
// (end of framework-r12)
// libs-r12: the C runtime's _newmode (set by _set_new_mode; malloc passes it
// to _nh_malloc: non-zero calls the new handler when the heap is full).
inline constexpr GameGlobal<std::int32_t> g_crtNewMode{0x7e95cc};
// r20-part1: MSVCIRT's filebuf::openprot (a static const int, the default
// protection GameConfig::ParseCommandLine 0x410da0 passes to ofstream::open).
inline constexpr GameGlobal<std::int32_t> g_filebufOpenprot{0x65da4c};
// r20-part1: the name of the application mutex CConsoleThread::OnStart
// 0x40b3f0 creates (a static std::string "MutexSiedler3", initializer 0x40b3b0).
inline constexpr GameGlobal<msvc6::String> g_appMutexName{0x7a7870};
// libs-r12: the printf engine's (msvc6/crt_output.cpp). The CRT's floating
// point conversion pointers (set at start-up to _cfltcvt 0x62498c,
// _cropzeros 0x624636, _forcdecpt 0x6245dc) and its "(null)" texts.
using CrtFloatConvertFn = void(__cdecl*)(double* value, char* buffer, std::int32_t format, std::int32_t precision,
                                         std::int32_t capitalExponent);
using CrtTextFixFn = void(__cdecl*)(char* buffer);
inline constexpr GameGlobal<CrtFloatConvertFn> g_crtFloatConvert{0x7a5d24};
inline constexpr GameGlobal<CrtTextFixFn> g_crtCropZeros{0x7a5d28};
inline constexpr GameGlobal<CrtTextFixFn> g_crtForceDecimalPoint{0x7a5d30};
inline constexpr GameGlobal<const char*> g_crtNullString{0x7a5e00};                // "(null)" 0x65df84
inline constexpr GameGlobal<const std::uint16_t*> g_crtWideNullString{0x7a5e04};  // L"(null)" 0x65df74
// libs-r13: the scanf engine's (msvc6/crt_input.cpp). The CRT's floating
// point assignment pointer (_cfltcvt_tab[2], set at start-up to _fassign
// 0x62469c) and the locale's decimal point character.
using CrtFloatAssignFn = void*(__cdecl*)(std::int32_t isDouble, void* target, char* number);
inline constexpr GameGlobal<CrtFloatAssignFn> g_crtFloatAssign{0x7a5d2c};
inline constexpr GameGlobal<char> g_crtDecimalPoint{0x7a580c};  // '.' in the C locale
// libs-r13: _mbsnbicoll's locale (msvc6/crt_float.cpp): the multi-byte code
// page and its locale id.
inline constexpr GameGlobal<std::uint32_t> g_crtMbCodePage{0x7e9744};
inline constexpr GameGlobal<std::uint32_t> g_crtMbLocaleId{0x7e9964};
// libs-r13: _CxxThrowException (msvc6/crt_support.cpp): RaiseException and
// the exception record it starts from (code 0xe06d7363 "msc", flags
// EXCEPTION_NONCONTINUABLE, three parameters, the first 0x19930520).
using RaiseExceptionImport = void(__stdcall*)(std::uint32_t code, std::uint32_t flags, std::uint32_t count,
                                              const std::uint32_t* arguments);
inline constexpr GameGlobal<RaiseExceptionImport> g_importRaiseException{0x655224};  // KERNEL32.dll
struct CxxExceptionRecordTemplate {
    std::uint32_t code;            // +0x00
    std::uint32_t flags;           // +0x04
    std::uint32_t record;          // +0x08
    std::uint32_t address;         // +0x0c
    std::uint32_t parameterCount;  // +0x10
    std::uint32_t parameters[3];   // +0x14 magic, object, throw info
};
static_assert(sizeof(CxxExceptionRecordTemplate) == 32);
inline constexpr GameGlobal<const CxxExceptionRecordTemplate> g_cxxExceptionTemplate{0x65db90};
// --- netdialogs-r17 ---
// Menus::PlayBriefingAudio / StopBriefingAudio's MCI command strings.
using MciSendStringAImport = std::uint32_t(__stdcall*)(const char* command, char* returnString,
                                                       std::uint32_t returnLength, void* callbackWindow);
inline constexpr GameGlobal<MciSendStringAImport> g_importMciSendStringA{0x655370};  // from _INMM.dll
// Menus::priv::CDrawer::StopVideo's wait for the window thread.
using SendMessageTimeoutAImport = std::uint32_t(__stdcall*)(void* window, std::uint32_t message, std::uint32_t wParam,
                                                            std::uint32_t lParam, std::uint32_t flags,
                                                            std::uint32_t timeout, std::uint32_t* result);
inline constexpr GameGlobal<SendMessageTimeoutAImport> g_importSendMessageTimeoutA{0x6552d4};  // USER32.dll
// CMainMenu::OnHelpButton's viewer start.
using ShellExecuteExAImport = int(__stdcall*)(void* info);
inline constexpr GameGlobal<ShellExecuteExAImport> g_importShellExecuteExA{0x6552a4};  // SHELL32.dll

// The command line options of CConsoleThread::ParseCommandLine 0x405e50 (r18-part1).
inline constexpr GameGlobal<std::uint8_t> g_optionNoPatch{0x7a8019};  // "-nopatch": registry patches not run
inline constexpr GameGlobal<std::uint8_t> g_cout{0x7e9230};           // MSVCIRT's cout (an ostream_withassign)
// The map type directories of CMapSelectDialog (static strings; r19-part5).
inline constexpr GameGlobal<msvc6::String> g_mapDirSingle{0x7a9688};      // "Single" (map type 1)
inline constexpr GameGlobal<msvc6::String> g_mapDirMulti{0x7a9678};       // "Multi" (2)
inline constexpr GameGlobal<msvc6::String> g_mapDirUser{0x7a9668};        // "User" (3)
inline constexpr GameGlobal<msvc6::String> g_mapDirSavedMulti{0x7a9658};  // "Save\Multi" (4)

// The static string "Tutorial\t1.map" (initialized by 0x473f80; r19-part4).
inline constexpr GameGlobal<msvc6::String> g_tutorialMapName{0x7a9648};
// r19-part1: the value names of the patch entries (std::string globals built
// at startup; CConsoleThread::DeleteDonePatchKeys 0x408f10).
inline constexpr GameGlobal<msvc6::String> g_patchDoneValueName{0x7a7788};   // a dword: 0 until handled
inline constexpr GameGlobal<msvc6::String> g_patchFileValueName{0x7a7798};   // a string: the patch's file
inline constexpr GameGlobal<msvc6::String> g_patchValue7a7758Name{0x7a7758}; // a dword (read and dropped)

// r20-part1: GameSettings::RemoteSetup 0x4322e0 compares the map name with "\\" + it.
inline constexpr GameGlobal<msvc6::String> g_randomMapName{0x7a8680};  // "Random" (StaticInit_7a8680 0x4316f0)

// r20-part1: the patch runner 0x407c30 and InstallMissionCDGraphics 0x409270
// (console_patch_runner.cpp, console_mission_cd.cpp). More std::string
// globals built at startup next to the patch value names (StaticInit stubs
// 0x4040c0..0x4042f0), and KERNEL32 imports.
inline constexpr GameGlobal<msvc6::String> g_convertGfxArgument{0x7a7708};  // "gfx" (FileConvert's mode argument)
inline constexpr GameGlobal<msvc6::String> g_fileConvertExeName{0x7a7718};  // "fileconvert.exe"
inline constexpr GameGlobal<msvc6::String> g_s3ExeName{0x7a7728};           // "s3.exe"
inline constexpr GameGlobal<msvc6::String> g_updateExeName{0x7a7738};       // "update.exe"
inline constexpr GameGlobal<msvc6::String> g_patchConvertValueName{0x7a7748};  // "Convert" (a string value of the patch key)
inline constexpr GameGlobal<msvc6::String> g_patchKeyNameValueName{0x7a7768};  // "KeyName" (a string value)
inline constexpr GameGlobal<msvc6::String> g_patchInPatchValueName{0x7a7778};  // "InPatch" (a dword value)
inline constexpr GameGlobal<msvc6::String> g_patchesKeyPath{0x7a7808};  // the registry path of the patch key (+ "\Patches")
// r21-part1: Dirk\MenuNetThread.cpp's own copies (CFTPThread::Main 0x465520
// records a downloaded patch in the registry).
inline constexpr GameGlobal<msvc6::String> g_ftpPatchesKeyPath{0x7a91b8};      // the registry path + "\Patches"
inline constexpr GameGlobal<msvc6::String> g_ftpPatchIdValueName{0x7a9158};    // "PatchId" (a dword value)
inline constexpr GameGlobal<msvc6::String> g_ftpFileNameValueName{0x7a9148};   // "FileName" (a string value)
inline constexpr GameGlobal<msvc6::String> g_ftpInstalledValueName{0x7a9138};  // "Installed" (a dword value)
inline constexpr GameGlobal<msvc6::String> g_ftpVersionValueName{0x7a9108};    // "Version" (a dword value)
using CopyFileAImport = int(__stdcall*)(const char* existing, const char* target, int failIfExists);
using SetFileAttributesAImport = int(__stdcall*)(const char* name, std::uint32_t attributes);
using GetCurrentProcessImport = void*(__stdcall*)();
using DuplicateHandleImport = int(__stdcall*)(void* sourceProcess, void* source, void* targetProcess, void** target,
                                              std::uint32_t access, int inherit, std::uint32_t options);
inline constexpr GameGlobal<CopyFileAImport> g_importCopyFileA{0x6550ec};
inline constexpr GameGlobal<SetFileAttributesAImport> g_importSetFileAttributesA{0x655094};
inline constexpr GameGlobal<GetCurrentProcessImport> g_importGetCurrentProcess{0x655090};
inline constexpr GameGlobal<DuplicateHandleImport> g_importDuplicateHandle{0x65509c};
// u1: Win32::CThread::Execute 0x60e2d0's function-local static: the copy of
// the first CStructuredException a thread's body let through (passed to
// HandleUnhandledException; destroyed at exit by the stub 0x60e480), and
// its guard (bit 0: constructed).
inline constexpr GameGlobal<std::uint8_t> g_caughtStructuredGuard{0x7e8e28};
inline constexpr GameGlobal<framework::CStructuredException> g_caughtStructuredException{0x7e8e30};

// host (host/host_mode.cpp): the C runtime's start-up and exit tables,
// which WinMainCRTStartup 0x621bc6 and doexit 0x61f0b9 walk with _initterm
// 0x61f170 (s3re_host.exe walks them itself).
using CrtInitFn = void(__cdecl*)();
inline constexpr GameGlobal<CrtInitFn> g_crtFpInit{0x7a5778};                 // _FPinit 0x61ef6a
inline constexpr GameGlobal<CrtInitFn[5]> g_crtCInitializers{0x695974};      // __xi_a..__xi_z
inline constexpr GameGlobal<CrtInitFn[3676]> g_crtCppInitializers{0x692000};  // __xc_a..__xc_z
inline constexpr GameGlobal<CrtInitFn[2]> g_crtPreTerminators{0x69598c};     // __xp_a..__xp_z
inline constexpr GameGlobal<CrtInitFn[2]> g_crtTerminators{0x695998};        // __xt_a..__xt_z

// host-ios: the old iostream library's statics (MSVCIRT; msvc6/host_crt_iostream.cpp).
struct CrtCriticalSection {
    std::uint8_t opaque[0x18];  // a 32-bit CRITICAL_SECTION
};
inline constexpr GameGlobal<CrtFile> g_crtStdout{0x7a5a70};                 // &_iob[1]
inline constexpr GameGlobal<std::uint8_t> g_coutIostreamInit{0x7e9228};     // cout's Iostream_init object
inline constexpr GameGlobal<CrtCriticalSection> g_iosStaticLock{0x7e9288};  // ios::x_lockc
inline constexpr GameGlobal<std::int32_t> g_iosStaticLockUsers{0x7e92c0};   // ios::fLockcInit
inline constexpr GameGlobal<std::uint8_t> g_cerrIostreamInit{0x7e92c8};     // cerr's Iostream_init object
inline constexpr GameGlobal<std::int32_t> g_filebufShNone{0x65da50};        // filebuf::sh_none (0x800)
inline constexpr GameGlobal<std::int32_t> g_filebufShRead{0x65da54};        // filebuf::sh_read (0xa00)
inline constexpr GameGlobal<std::int32_t> g_filebufShWrite{0x65da58};       // filebuf::sh_write (0xc00)

// host-crt (msvc6/host_crt_float.cpp, host_crt_eh.cpp): the C runtime data
// the host versions of its floating point and exception code read or set.
// _cfltcvt_tab[4] (_positive 0x624684) and [5] (_cldcvt, also _cfltcvt);
// _adjust_fdiv (1 when the Pentium FDIV bug needs the slow divide).
using CrtPositiveFn = std::int32_t(__cdecl*)(const double* value);
inline constexpr GameGlobal<CrtPositiveFn> g_crtPositive{0x7a5d34};
inline constexpr GameGlobal<CrtFloatConvertFn> g_crtLongDoubleConvert{0x7a5d38};
inline constexpr GameGlobal<std::int32_t> g_crtAdjustFdiv{0x7e9348};
// __lc_codepage: the C locale's ANSI code page (__crtCompareStringA).
inline constexpr GameGlobal<std::uint32_t> g_crtCodePage{0x7e9574};
// The 12-byte long doubles of __multtenpow12 0x62e952: 10^1..10^7,
// 10^8..10^56, 10^64..10^448, 10^512..10^3584, 10^4096 (_pow10pos) and the
// same negative powers (_pow10neg).
struct CrtLongDouble12 {
    std::uint8_t bytes[12];
};
inline constexpr GameGlobal<const CrtLongDouble12[29]> g_crtPowersOfTen{0x7a6ff8};
inline constexpr GameGlobal<const CrtLongDouble12[29]> g_crtNegativePowersOfTen{0x7a7158};
// _ld12cvt 0x62b441's format descriptors (FpFormatDescriptor) for double
// (_ld12tod) and float (_ld12tof).
struct CrtFloatFormat {
    std::int32_t maxExponent;
    std::int32_t minExponent;
    std::int32_t precision;
    std::int32_t exponentWidth;
    std::int32_t formatWidth;
    std::int32_t bias;
};
inline constexpr GameGlobal<const CrtFloatFormat> g_crtDoubleFormat{0x7a6c90};
inline constexpr GameGlobal<const CrtFloatFormat> g_crtFloatFormat{0x7a6ca8};
// _NLG_Destination: the record _NLG_Notify 0x61ef52 fills for debuggers
// (magic 0x19930520, the target, the frame, the code).
inline constexpr GameGlobal<std::uint32_t[4]> g_crtNlgDestination{0x7a5760};


// wip/host-crt: static data of the MSVC 6 C runtime that the host versions
// of its functions (msvc6/host_crt_*.cpp) read and write the way the
// original does: the new handler, the locale state setlocale 0x620001
// sets (read by verified code: _pctype, __mb_cur_max, __decimal_point,
// and by the host's own mbtowc, _isctype, _Strftime ...), the multi-byte
// tables _setmbcp 0x625ed2 fills, and the error-report settings.
using CrtNewHandler = std::int32_t(__cdecl*)(std::uint32_t size);
inline constexpr GameGlobal<CrtNewHandler> g_crtNewHandler{0x7e95d0};  // _pnhHeap (never set by the game)
// __lc_handle: per category (LC_ALL, LC_COLLATE, LC_CTYPE, LC_MONETARY,
// LC_NUMERIC, LC_TIME) the locale's language id, 0 in the C locale.
inline constexpr GameGlobal<std::uint32_t[6]> g_crtLcHandle{0x7e955c};
inline constexpr GameGlobal<std::uint32_t> g_crtLcCollateCodePage{0x7e9578};  // __lc_collate_cp
struct CrtLocaleId {  // LC_ID
    std::uint16_t language;
    std::uint16_t country;
    std::uint16_t codePage;
};
static_assert(sizeof(CrtLocaleId) == 6);
inline constexpr GameGlobal<CrtLocaleId[6]> g_crtLcId{0x7e957c};              // __lc_id
inline constexpr GameGlobal<const std::uint16_t*> g_crtPwctype{0x7a5f84};     // _pwctype
inline constexpr GameGlobal<std::int32_t> g_crtDecimalPointLength{0x7a5810};  // __decimal_point_length
inline constexpr GameGlobal<void*> g_crtLcTimeCurrent{0x7a5978};  // __lc_time_curr (initially the C names 0x7a5980)
inline constexpr GameGlobal<std::uint8_t[0xac]> g_crtLcTimeC{0x7a5980};  // __lc_time_c: the C locale's names
inline constexpr GameGlobal<std::uint8_t[257]> g_crtMbCtype{0x7e9860};     // _mbctype (entry 0 for EOF)
inline constexpr GameGlobal<std::uint8_t[256]> g_crtMbCaseMap{0x7e9760};   // _mbcasemap
inline constexpr GameGlobal<std::int32_t> g_crtIsMbCodePage{0x7e975c};     // __ismbcodepage
inline constexpr GameGlobal<std::uint32_t[3]> g_crtMbUlInfo{0x7e9750};     // __mbulinfo
inline constexpr GameGlobal<std::int32_t> g_crtAppType{0x7e93dc};          // __app_type (0: unknown)
inline constexpr GameGlobal<std::int32_t> g_crtErrorMode{0x7a5a34};        // __error_mode (2: message box)
// __lc_category: per category its name ("LC_ALL", "LC_COLLATE", ...), the
// current locale name and its init function (0x61d9b2, __init_ctype
// 0x627065, __init_monetary 0x626e2a, __init_numeric 0x626c1e,
// __init_time 0x6266af). The host keeps its own names; only the
// category names are read.
struct CrtLocaleCategory {
    const char* name;
    char* locale;
    void* init;
};
static_assert(sizeof(CrtLocaleCategory) == 12);
inline constexpr GameGlobal<CrtLocaleCategory[6]> g_crtLcCategories{0x7a5930};
using CrtExitFn = void(__cdecl*)(std::int32_t code);
inline constexpr GameGlobal<CrtExitFn> g_crtExitRoutine{0x7a5a30};  // _aexit_rtn: _exit 0x61f0a8
// &_iob[1] (stdout): libpng's fprintf targets besides stderr; the host
// writes both to today's stdout / stderr.
// The time zone __tzset 0x625744 sets (read by %Z / %z of _Strftime; the
// host fills them from today's _tzset): _tzname (pointers to two 64-byte
// static buffers), _timezone (seconds west of UTC), _daylight, _dstbias.
inline constexpr GameGlobal<char* [2]> g_crtTzName{0x7a6218};
inline constexpr GameGlobal<std::int32_t> g_crtTimezone{0x7a618c};
inline constexpr GameGlobal<std::int32_t> g_crtDaylight{0x7a6190};
inline constexpr GameGlobal<std::int32_t> g_crtDstBias{0x7a6194};
}  // namespace s3re::game

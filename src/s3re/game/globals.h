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

#include "game/graphics/span_types.h"
#include "game/class_types.h"
#include "game/framework/guid.h"
#include "game/global_access.h"
#include "game/ui/game_settings_layout.h"
#include "msvc6/crt_file.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/string.h"
#include "system/handles.h"
#include "watcom/skip_list.h"
#include "system/geometry.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>


namespace s3re::game {

struct CGameData;
struct SettlerGroups;

namespace framework {
struct CApplication;          // framework/thread_layout.h
struct CCDAudio;              // framework/win32_cdaudio_layout.h
struct CWindow;               // framework/framework_layout.h
struct CGameMainWindow;       // framework/framework_layout.h
struct CStructuredException;  // framework/structured_exception.h
}  // namespace framework

namespace ai {
struct AiAgentData;
struct AiArmyState;
struct AiCommandSender;
struct AiGroupOrders;
struct AiLandEvaluation;
struct AiAreaNode;
struct AiPlayerSetup;
struct AiToolAndWorker;
template <typename Element>
struct AiVector;
struct HunterEntry;
using AiHunterVector = AiVector<HunterEntry>;
using AiCatapultVector = AiVector<std::uint32_t>;
struct ComputerPlayer;
struct SiteTreeNode;
}  // namespace ai

namespace gfx {
struct CGraphicsData;
}  // namespace gfx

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
static_assert(sizeof(void*) != 4 || offsetof(PlayerInfo, stats) == 0x18);
static_assert(sizeof(void*) != 4 || offsetof(PlayerInfo, stats) + offsetof(PlayerStatistics, meals) == 0x2c);
static_assert(sizeof(void*) != 4 || offsetof(PlayerInfo, stats) + offsetof(PlayerStatistics, offerings) == 0x38);
static_assert(sizeof(void*) != 4 || offsetof(PlayerInfo, stats) + offsetof(PlayerStatistics, kills) == 0x40);
static_assert(sizeof(void*) != 4 || sizeof(PlayerInfo) == 0x44);

// The configuration read from the registry at startup (g_config;
// Dirk\DGlobals.cpp). Size not known.
#pragma pack(push, 1)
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
    std::uint8_t winsock_works;        // +0x39 set by CheckWinsock (getter 0x412100; was byte39)
    std::uint8_t unk03a[2];
    watcom::VectorBase index_servers;  // +0x3c a WCValOrderedVector<string>: registry "IndexServer0"..: the lobby's
                                       //       index servers (ReadIndexServers; address from 0x412110; was object3c)
    std::uint8_t bytes58[8];           // +0x58..+0x5f flags (0x412290 .. 0x412820; +0x5c set by 0x4122f0);
                                       //       +0x59 registry "GDIMouse", +0x5c "WaitVBlank"
    std::uint8_t unk060[4];            // +0x60 registry "Intro" (a byte)
    std::uint32_t notification_level;  // +0x64 notifications shown if their level >= 9 - this (GetMemberDword64)
    std::uint32_t game_zone_selection; // +0x68 registry "GameZoneSelection"; read and set by the lobby dialogs
                                       //       (0x413b60 / 0x413b70)
    std::uint8_t first_logon;          // +0x6c registry "FirstLogon" (0x412800)
    std::uint8_t unk06d[3];
    std::uint32_t screen_layout;       // +0x70 0/1/2 = 640x480/800x600/1024x768 (CDrawer::ApplyScreenLayout 0x4c6d40)
    // The player's settings (SETUPS3.EXE; values: docs/game_folder.md). Getters 0x412300 .. 0x412370, none for +0x88.
    std::uint32_t fog_speed;           // +0x74 mask: in which phases of a fading tile it is drawn again (1, 3, 7, 15)
    std::uint32_t scroll_mode;         // +0x78 0: with the right button, 1: at the screen's edges
    std::uint32_t scroll_speed;        // +0x7c 1 to 10
    std::uint32_t build_help;          // +0x80 1: the best building sites are marked, 0: dots only
    std::uint32_t sound_format;        // +0x84 1, 2 or 4
    std::uint32_t video_format;        // +0x88
    std::uint32_t window_width;        // +0x8c the menus' size
    std::uint32_t window_height;       // +0x90
    std::uint32_t color_bits;          // +0x94
    std::uint8_t byte98;               // +0x98 set by 0x412380, returned by 0x4125c0
    std::uint8_t unk099[3];
    msvc6::String string9c;            // +0x9c set by 0x412380 / read by 0x4125c0
    msvc6::String stringAC;            // +0xac the same
    std::uint8_t byteBC;               // +0xbc the same
    std::uint8_t unk0bd[3];
    msvc6::String paths[6];            // +0xc0..+0x110 the data paths GameConfig::PathString 0x412b00 copies out
    // +0x120..+0x130: the CD found, five times. PromptForCD 0x497040 stores the same number in all five, the
    // menu thread sets all to -1 (0x493ae6: any CD), and every use combines two or three copies with & and |,
    // which gives that number back. The constructor's 0, 5, -2, 0x1c, 16 don't: probably so that a start that
    // skips PromptForCD never finds its CD. (Was cd_found, dwords120.)
    std::uint32_t cd_copies[5];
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
    watcom::VectorBase campaign_ids;   // +0x16c a WCValSortedVector<int> ( HasCampaignId 0x413ee0 /
                                       //       SetCampaignId 0x413f20; probably the campaign missions done)
    std::uint8_t campaign_ids_changed; // +0x188 set by SetCampaignId
    std::uint8_t unk189;               // +0x189 registry "Newbie"; weakens computer players in campaigns
                                       //       (GetMemberByte189; set by 0x414040)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t BuildHelp() const;
    std::uint32_t Byte15A() const;
    std::uint32_t Byte24() const;
    std::uint32_t Byte39() const;
    std::uint32_t Byte58() const;
    std::uint32_t Byte59() const;
    std::uint32_t Byte5A() const;
    std::uint32_t Byte5B() const;
    std::uint32_t Byte5C() const;
    std::uint32_t Byte5D() const;
    std::uint32_t Byte5E() const;
    std::uint32_t Byte5F() const;
    std::uint32_t Byte6C() const;
    std::uint32_t CampaignMissionCD(std::int32_t mission);
    void CheckWinsock();
    void ClearStartMap();
    std::uint32_t ColorBits() const;
    s3re::game::GameConfig* Construct();
    void Destruct();
    void DetectDirectX();
    std::uint32_t Dword28() const;
    std::uint32_t FindCD(std::int32_t* which);
    std::uint32_t FindCDByValue(std::int32_t which);
    s3re::msvc6::String* FontName(s3re::msvc6::String* out) const;
    std::uint32_t FontSize() const;
    s3re::msvc6::String* GetCDVideoDirectory(s3re::msvc6::String* result, std::int32_t which) const;
    std::uint32_t GetLobbyLogin(s3re::msvc6::String* a, s3re::msvc6::String* b, std::uint8_t* c) const;
    std::uint32_t GetLobbyPair148(std::uint32_t* a, std::uint32_t* b) const;
    std::uint32_t GfxGroup61() const;
    std::uint32_t HasAmazons() const;
    std::uint32_t HasCampaignId(std::int32_t id);
    std::uint32_t HasDirectDraw() const;
    std::uint32_t HasDirectInput() const;
    std::uint32_t HasDirectPlay() const;
    std::uint32_t HasMissionCD() const;
    std::uint32_t IsValidSerial(const s3re::msvc6::String* serial);
    std::uint32_t LobbyValue68() const;
    const s3re::watcom::VectorBase* Object3C() const;
    void ParseCommandLine(const s3re::msvc6::String* line);
    std::int32_t PathIndexForFileKind(std::int32_t kind) const;
    s3re::msvc6::String* PathString(s3re::msvc6::String* out, std::uint32_t index) const;
    void ReadCampaigns();
    void ReadSerial();
    std::uint32_t ScrollMode() const;
    std::uint32_t ScrollSpeed() const;
    std::uint32_t SerialCheckDigit(const char* text);
    s3re::msvc6::String* SerialNumber(s3re::msvc6::String* out) const;
    void SetByte189(std::uint32_t value);
    void SetByte24(std::uint32_t value);
    std::uint32_t SetByte5C(std::uint32_t value);
    s3re::msvc6::String* SetCDDrive(std::int32_t which, const s3re::msvc6::String* path);
    void SetCampaignId(std::int32_t id, std::uint32_t add);
    void SetDword28(std::uint32_t value);
    void SetDword2C(std::uint32_t value);
    void SetLobbyLogin(std::uint32_t flag, const s3re::msvc6::String* a, const s3re::msvc6::String* b, std::uint32_t c);
    void SetLobbyPair148(std::uint32_t a, std::uint32_t b);
    void SetLobbyValue68(std::uint32_t value);
    void SetSerial(const s3re::msvc6::String* serial);
    s3re::msvc6::String* StartMap(s3re::msvc6::String* out) const;
    const s3re::msvc6::String* String14() const;
    void WriteCampaigns();
    void WriteSerial();
    void WriteSettings();
    std::uint32_t GetDetachFlags() const;
    std::uint32_t GetScreenLayout() const;
    void SetPlayerName(const s3re::msvc6::String* x) const;
    std::uint8_t GetByte189() const;
    std::uint32_t GetByte60() const;
    std::uint32_t GetSoundFormat() const;
    std::uint32_t GetDisplayWidth() const;
    std::uint32_t GetDisplayHeight() const;
    // </generated methods>
};
#pragma pack(pop)
static_assert(offsetof(GameConfig, serial) == 0x04);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, clan_flag) == 0x24);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, directplay) == 0x34);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, index_servers) == 0x3c);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, bytes58) == 0x58);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, notification_level) == 0x64);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, game_zone_selection) == 0x68);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, first_logon) == 0x6c);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, fog_speed) == 0x74);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, paths) == 0xc0);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, banner_ids) == 0x148);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, has_mission_cd) == 0x150);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, has_amazons) == 0x158);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, byte15a) == 0x15a);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, start_map) == 0x15c);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, unk189) == 0x189);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, string9c) == 0x9c);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, byteBC) == 0xbc);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, font_name) == 0x134);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, dword154) == 0x154);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, campaign_ids) == 0x16c);
static_assert(sizeof(void*) != 4 || offsetof(GameConfig, campaign_ids_changed) == 0x188);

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
    ShadowSpanFn span;         // +0x18 the span function the shadow blitters call (0x5fd0c0 or 0x5fd080)
};
static_assert(sizeof(void*) != 4 || sizeof(ShadowSpanState) == 0x1c);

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

// ------------------------------------------------------------ simulation
// Simulation tick counter, copied from CLogicThread+0x70 at the end of each
// CLogicThread::Step; read by other threads too.
S3RE_GLOBAL(g_gameTick, 0x7dfd48, volatile std::uint32_t);
// Non-zero: UpdateEnvironment returns at once, Step skips the game-end check.
S3RE_GLOBAL(g_worldUpdateDisabled, 0x7deb55, std::uint8_t);
// Steps still to catch up (CLogicThread::Step); the single-player F12 key
// adds 882 (ProcessEvents 0x525cd2, the game's own fast-forward).
S3RE_GLOBAL(g_stepCountdown, 0x7dfd2c, volatile std::uint32_t);
// Set while CLogicThread::Step catches up (fog of war and minimap skipped).
S3RE_GLOBAL(g_fastForwarding, 0x7dfd30, std::int32_t);
// CLogicThread::Step does one-time setup when this is 250, then sets it to
// 0 (the display mode change 0x4c7490 sets it to 250).
S3RE_GLOBAL(g_logicStartState, 0x7dfd44, std::uint32_t);
// Non-zero while the whole map is shown (reveal spell, CLogicThread).
S3RE_GLOBAL(g_revealMap, 0x7dfd84, std::int32_t);
// Number of the running campaign mission, 0 outside campaigns.
S3RE_GLOBAL(g_campaignMission, 0x7dfdb0, std::int32_t);
// Non-zero: the build menu shows each building's costs (CDrawer::DrawPanel
// 0x4b4d00); set elsewhere, not traced.
S3RE_GLOBAL(g_showBuildCosts, 0x7deb49, std::uint8_t);
// The goods shown in the four input slots of the side panel's building
// menu and their columns (cells); written by CDrawer::DrawPanel 0x4b4d00,
// probably read by the panel's click handling.
S3RE_GLOBAL(g_panelInputGoods, 0x7dfd88, std::int32_t[4]);
S3RE_GLOBAL(g_panelInputColumns, 0x7dfd98, std::int32_t[4]);
// Non-zero: CLogicThread::Step skips the world updates; ExecuteCommands
// (0xf4 SyncCheck) counts it up after a checksum mismatch, so a desync
// stops the simulation.
S3RE_GLOBAL(g_simulationPaused, 0x7ace62, std::uint16_t);
// Lockstep checks (ExecuteCommands 0xf4): per player seven checksum words
// (world, economy, trade, -, pile, settler, buildings) and, at [7], the
// step stamp they belong to.
S3RE_GLOBAL(g_syncChecksums, 0x7deb58, std::uint32_t[128][8]);  // 20 rows used; CGameData's constructor clears all 0x1000 bytes
// RNG a-words of past ticks (CLogicThread::Step stores one every 256
// ticks); ExecuteCommands 0xfb compares another player's word with it.
S3RE_GLOBAL(g_syncRandomHistory, 0x7dfb58, std::uint16_t[32]);
// Set to 0 by ExecuteCommands 0xf8 after a committed multiplayer save
// (meaning unknown).
S3RE_GLOBAL(g_global7deb50, 0x7deb50, std::int32_t);
// Game tick of the last committed multiplayer save (ExecuteCommands 0xf8).
S3RE_GLOBAL(g_lastSaveTick, 0x7dfd50, std::uint32_t);
// The statically linked CRT's small-block heap state (__sbh_* globals of
// malloc/free, code 0x6284d2..0x628b6f); tests skip it when they compare
// S3.EXE's globals around code that allocates.
S3RE_GLOBAL(g_crtSmallBlockHeap, 0x7e9728, std::uint8_t[0x1c]);
// The CRT time()'s cache (0x61f6a7): +0 the last result, +8 the SYSTEMTIME
// of GetLocalTime it came from; depends on the clock, so tests skip it.
S3RE_GLOBAL(g_crtTimeCache, 0x7e93b0, std::uint8_t[0x18]);
// The application object (set by Win32::CApplication's constructor; the
// game's is a CConsoleThread, a DirectX::CGameAppDraw; returned by 0x53ba50).
S3RE_GLOBAL(g_app, 0x7e9168, framework::CApplication*);
// 1 when the command line has "-debug" (set by the parser 0x405e50); picks the
// debug column of App::WaitTime 0x40d0e0 (game/framework/wait_times.cpp).
S3RE_GLOBAL(g_debugSwitch, 0x7e916c, std::uint32_t);
// The game's main window (DirectX::CGameMainWindow; set by its constructor
// 0x5b5cf0).
S3RE_GLOBAL(g_gameMainWindow, 0x7e8be8, framework::CGameMainWindow*);
// Outcome of the current game: -1 while undecided, then set by the game-end
// check 0x511c50 (1 or 0 by the mission's goals).
S3RE_GLOBAL(g_gameOutcome, 0x730f64, std::int32_t);
// The number of active players (counted by InitPlayerInfo 0x4fd0d0, saved in
// chunk 1); UpdateEnvironment divides the soldier strength 0x600 by value + 4.
// Was g_strengthDivisor.
S3RE_GLOBAL(g_activePlayerCount, 0x7acfa4, std::uint32_t);
// Seven numbers of the game's rules side by side in .data. CDrawer's
// CreateSurfaces 0x42ed60 logs them together, some readers take only the
// low byte. Were g_damageDivisor, g_goodType0B, g_manaPerOffering,
// g_byte730ef8, g_objectAgeStart, g_residenceUnit and g_smithInputFull.
struct RuleNumbers {
    std::uint32_t damage_divisor;     // +0x00 of soldier damage (256 in the image), UpdateSoldier
    std::uint32_t smelter_good;       // +0x04 the output good of building type 0xb (11)
    std::uint32_t mana_per_offering;  // +0x08 (1)
    std::uint32_t field0c;            // +0x0c its low byte is added to a pile (UpdateSettlers, carrier job 0x4f); to be named
    std::uint32_t object_age_start;   // +0x10 the first landscape object that ages (0xd8), UpdateEnvironment
    std::uint32_t residence_unit;     // +0x14 the residence capacity unit (10)
    std::uint32_t smith_input_full;   // +0x18 the smith's full input amount (8)
};
static_assert(sizeof(RuleNumbers) == 0x1c);
S3RE_GLOBAL(g_ruleNumbers, 0x730eec, RuleNumbers);
// The building whose menu the UI shows (ExecuteCommands refreshes the
// building menu, 4, when a command changes it; DestroyBuilding clears it);
// also read by UpdateSettlers (job 0x50) and 0x4a99e8, 0x520415. Was
// g_global7dfd6c.
S3RE_GLOBAL(g_selectedBuilding, 0x7dfd6c, std::int32_t);
// The player info table (names, ranks and the statistics shown after a game;
// the savegame's chunk 1). Was also declared as g_playerTallies 0x7acfd4 (+0x2c
// into it, now PlayerStatistics::meals on).
S3RE_GLOBAL(g_playerInfo, 0x7acfa8, PlayerInfo[20]);
// The game tick at the last update of the draw data (0x5230e0 stores
// g_gameTick before calling 0x51f0e0); saved in chunk 1.
S3RE_GLOBAL(g_lastDrawnTick, 0x7dfd4c, std::uint32_t);
// Set to 1 when the loaded victory conditions protect players for a time
// (LoadMap 0x4fe503, LoadSaveGame 0x509738; also 0x4ffc6c), cleared by
// CLogicThread::OnStart 0x53caa3; read by 0x4b3f95 and 0x5260f1.
S3RE_GLOBAL(g_victoryProtectActive, 0x7deb54, std::uint8_t);
// Cursor 0..127 into the 128 pile claims at world+0x1195dd4 (pile_claims).
S3RE_GLOBAL(g_pileClaimsCursor, 0x7ace60, std::uint16_t);
// The ten settler groups (probably the player's selection groups).
S3RE_GLOBAL(g_settlerGroups, 0x7ad620, SettlerGroups);
// Per settler group: set to 1 when the group's list changed (ProcessEvents
// 0x5257f3 and ExecuteCommands 0x10 set it, the group UI 0x52ecd0 reads and
// clears it).
S3RE_GLOBAL(g_settlerGroupChanged, 0x7ad5f8, std::int32_t[10]);
// The settler group the UI shows (index into g_settlerGroups); ExecuteCommands
// 0x10 sets it to 0 when the local player's carriers become units.
S3RE_GLOBAL(g_currentSettlerGroup, 0x7dfd68, std::int32_t);
// The hit areas of the drawn objects (CDrawer::AddHitArea 0x4d8240,
// CGameData::PickHitArea 0x4ff0a0): two interleaved halves of 10,000
// entries (entry 2 * i + half); the draw thread fills half 1 -
// g_hitAreaReadHalf while the UI reads half g_hitAreaReadHalf (0x4b3f4b
// swaps them after a frame).
S3RE_GLOBAL(g_hitAreas, 0x7ade08, HitArea[20000]);
S3RE_GLOBAL(g_hitAreaReadCount, 0x7dfd5c, std::int32_t);   // entries in the half the UI reads
S3RE_GLOBAL(g_hitAreaDrawCount, 0x7dfd60, std::int32_t);   // entries drawn so far (at most 10000)
S3RE_GLOBAL(g_hitAreaReadHalf, 0x7dfd64, std::int32_t);    // 0 or 1
// Cleared by CGameData::FinishInitialising (0x4fce90), meaning unknown
// (0x7dfd34..0x7dfd3c are also set by 0x4b26c0 and ProcessEvents).
S3RE_GLOBAL(g_dragSelecting, 0x7dfd34, std::int32_t);
S3RE_GLOBAL(g_lastMouseX, 0x7dfd38, std::int32_t);
S3RE_GLOBAL(g_lastMouseY, 0x7dfd3c, std::int32_t);
S3RE_GLOBAL(g_unk7dfd40, 0x7dfd40, std::int32_t);
// Set by CGameData::CGameData 0x4fc990 (meaning unknown): 0x7dfd70..0x7dfd7c
// = 0, 0x730f4c = 1, 0x730f50 = 3, 0x7deb4c = 0.
S3RE_GLOBAL(g_rightDownTime, 0x7dfd70, std::int32_t);
S3RE_GLOBAL(g_unk7dfd74, 0x7dfd74, std::int32_t);
S3RE_GLOBAL(g_unk7dfd78, 0x7dfd78, std::int32_t);
S3RE_GLOBAL(g_unk7dfd7c, 0x7dfd7c, std::int32_t);
S3RE_GLOBAL(g_unk730f4c, 0x730f4c, std::int32_t);
S3RE_GLOBAL(g_unk730f50, 0x730f50, std::int32_t);
S3RE_GLOBAL(g_unk7deb4c, 0x7deb4c, std::int32_t);
// The pathfinder's progress marker (pathing.h, PathPhase).
S3RE_GLOBAL(g_pathPhase, 0x7a9d98, volatile std::uint32_t);
// Logged with g_pathPhase by CDrawThread's "DRAW: Kein Daten %i %i"
// (0x42c746, 0x42c7e0); no code writes it by address (meaning unknown).
S3RE_GLOBAL(g_unk7dfd28, 0x7dfd28, std::int32_t);

// ------------------------------------------------------------ settings
// The settings of the current game.
S3RE_GLOBAL(g_gameSettings, 0x7a7a18, GameSettings);
// The configuration from the registry.
S3RE_GLOBAL(g_config, 0x7a7af0, GameConfig);
// The installed CD (3 the mission CD, 4 Gold Edition CD 1, 5 Gold CD 2,
// anything else the original CD); written by 0x493af0 / 0x4976ad, chooses
// the music track table (CLogicThread::PlayNextMusicTrack).
S3RE_GLOBAL_MEMBER(g_installedCd, 0x7a7c18, g_config, offsetof(GameConfig, cd_copies[2]), std::int32_t);
// The game's draw thread (DirectX::CGameDrawThread; RequestFullRedraw
// 0x5b6730); null before it exists.
S3RE_GLOBAL(g_drawThread, 0x7e8bec, framework::CGameDrawThread*);
// The CD audio player (Win32::CCDAudio, Play 0x615ea0 / Stop 0x615f70).
S3RE_GLOBAL(g_cdAudio, 0x7a7a00, framework::CCDAudio);
// The folder the game's files are found in (a prefix of "Save\" and
// "Save\Multi"; empty or ending in a backslash). CLogicThread::SaveGame
// builds its paths from it; the tests point it at a temporary folder.
S3RE_GLOBAL(g_gameFolder, 0x7a7c80, msvc6::String);
// "Saved Game" (a static string, StaticInit_7a8f38 0x45eea0): the map name
// of a loaded game in a lobby game's description (CreateSession 0x4611e0).
S3RE_GLOBAL(g_savedGameName, 0x7a8f38, msvc6::String);
// The game's version x100 (0xa0: 1.60), written as the savegame version.
S3RE_GLOBAL(g_versionNumber, 0x6970f0, std::int32_t);
// The game's DirectPlay application GUID (the sessions' guidApplication;
// CNetSession::OpenGame 0x46ff80).
S3RE_CONSTANT(g_applicationGuid, 0x6970f8, const framework::Guid);
// Two build values (CConsoleThread::OnStart from 0x60eff0), saved in chunk 0.
S3RE_GLOBAL(g_buildInfo, 0x7a8000, std::uint32_t[2]);

// ------------------------------------------------------------ graphics and minimap
// The loaded graphics (gfx::CGraphicsData, game/graphics/gfx_layout.h).
S3RE_GLOBAL(g_gfxData, 0x7a8010, gfx::CGraphicsData*);
// Dirk::Globals::lpGraphicsDataLock (re/ui_classes.md): a Win32::CSemaphore
// (created in 0x405630); CDrawer::ReleaseSurfaces 0x42caa0 waits on it
// (slot 0, Wait(5000, 1)) before closing the graphics data.
S3RE_GLOBAL(g_graphicsDataLock, 0x7a800c, framework::CWin32Waitable*);
// A byte CConsoleThread::EnterGame passes to CDrawThread::Setup (read only
// there; no code writes it).
S3RE_GLOBAL(g_drawSetupByte, 0x7a8008, std::uint8_t);
// Dirk::Globals::lpMouseTypeChanged: a Win32::CEvent* CConsoleThread::OnStart
// creates and OnExit 0x404b10 deletes.
S3RE_GLOBAL(g_mouseTypeChanged, 0x7a7c90, framework::CEvent*);
// The screen's pixel format (shifts at 0x7dfba0, scales at 0x7dfbac).
S3RE_GLOBAL(g_pixelFormat, 0x7dfba0, PixelFormat);
// The landscape surface's colour masks (CLandscapeSurface::Create 0x54bec0).
S3RE_GLOBAL(g_pixelMasks, 0x7dfbb8, PixelMasks);
// Width and height of the game view in pixels.
S3RE_GLOBAL(g_screenWidth, 0x730f18, std::uint32_t);
S3RE_GLOBAL(g_screenHeight, 0x730f1c, std::uint32_t);
// Origin added to drawing positions (Render helpers, graphics_helpers.cpp).
S3RE_GLOBAL(g_drawOriginX, 0x730f3c, std::uint32_t);
S3RE_GLOBAL(g_drawOriginY, 0x730f40, std::uint32_t);
// The 16-bit shading masks (ShadeMasks) and the shadow state.
S3RE_GLOBAL(g_shadeMasks, 0x7e8dd8, ShadeMasks);
S3RE_GLOBAL(g_shadowSpan, 0x7e8e08, ShadowSpanState);
// The span functions the 16-bit sprite blitters call, picked by brightness
// (SelectBrightnessSpans 0x5fb4c0 from g_shadeSpans / g_maskedSpans).
S3RE_GLOBAL(g_maskedSpan, 0x7e8c70, MaskedSpanFn);
S3RE_GLOBAL(g_shadeSpan, 0x7e8c74, ShadeSpanFn);
// Minimap: width (and height) in pixels, colour mode, what it shows, and
// which of its 64 slices were recomputed.
S3RE_GLOBAL(g_minimapWidth, 0x730f28, std::int32_t);
S3RE_GLOBAL(g_minimapMode, 0x730f58, std::int32_t);
S3RE_GLOBAL(g_minimapShowBuildings, 0x730f5c, std::int32_t);
S3RE_GLOBAL(g_minimapShowSettlers, 0x730f60, std::int32_t);
S3RE_GLOBAL(g_minimapSliceDirty, 0x7ad4f8, std::int32_t[64]);
// The screen layout of the display mode, set by Render::SetScreenLayout
// (0x4c6d70) for mode 0/1/2 (640x480, 800x600, 1024x768); the values per
// mode are in screen_layout.cpp. Names from that function and a few uses.
S3RE_GLOBAL(g_displayMode, 0x730f08, std::int32_t);       // 1, 2, 3 (451 uses)
S3RE_GLOBAL(g_displayWidth, 0x730f0c, std::int32_t);      // 640, 800, 1024
S3RE_GLOBAL(g_displayHeight, 0x730f10, std::int32_t);     // 480, 600, 768
S3RE_GLOBAL(g_displayBitsPerPixel, 0x730f14, std::int32_t);  // 16 (SetConfiguredDisplayMode)
S3RE_GLOBAL(g_layout730f20, 0x730f20, std::int32_t);      // 437, 540, 697
S3RE_GLOBAL(g_sidebarWidth, 0x730f24, std::int32_t);      // 136, 176, 216 (display - view width)
S3RE_GLOBAL(g_minimapLeft, 0x730f2c, std::int32_t);       // 5, 8, 6: x of the minimap's origin
S3RE_GLOBAL(g_minimapTop, 0x730f30, std::int32_t);        // 10, 5, 8: y of the minimap's origin
S3RE_GLOBAL(g_minimapBottom, 0x730f34, std::int32_t);     // 142, 170, 224: the minimap's bottom edge
S3RE_GLOBAL(g_uiCellSize, 0x730f38, std::int32_t);        // 3, 4, 5 (CDrawer::DrawStatisticsBar)
S3RE_GLOBAL(g_layout7dfd58, 0x7dfd58, std::int32_t);      // 0 in every mode
// Per player the index of its colour in g_playerColours (20 players; room
// for 22 up to the next variable).
S3RE_GLOBAL(g_playerColourIndex, 0x7ace64, std::uint16_t[22]);
// Player colours as three channels.
S3RE_GLOBAL(g_playerColours, 0x7ace90, ColourChannels[20]);

// ------------------------------------------------------------ dialogs and UI
// The dialog system's drawing resources, filled by Dialog::Init (0x416190),
// freed by Dialog::Shutdown (0x416760); read through the Dialog_* getters in
// screen_element.cpp.
S3RE_GLOBAL(g_dialogPixelFormat, 0x7a8020, std::uint32_t[8]);  // the GDI surface's DDPIXELFORMAT
S3RE_GLOBAL(g_dialogColors, 0x7a8064, std::uint32_t[14]);      // colour table
S3RE_GLOBAL(g_dialogFonts, 0x7a809c, void*[14]);                 // font table (HFONTs)
S3RE_GLOBAL(g_dialogGraphicsData, 0x7a8238, gfx::CGraphicsData*);  // texts, GUI images
S3RE_GLOBAL(g_dialogSurface, 0x7a823c, framework::CSurface*);         // the DirectDraw surface used for GDI
S3RE_GLOBAL(g_dialogPen, 0x7a8240, void*);                     // HPEN (cursor and frames)
// wip/dialog-r9: the HFONTs Dialog::Init 0x416190 created, a Watcom
// pointer vector that Dialog::Shutdown deletes.
S3RE_GLOBAL(g_dialogFontHandles, 0x7a8048, watcom::PointerVector<void>);
}  // namespace s3re::game
namespace s3re::game::credits {
struct TextStyle;
}  // namespace s3re::game::credits
namespace s3re::game {
// The credits text's font cache (libs-r11): a list of TextStyles with their
// HFONTs (ui/credits_text.h; FontCache::Add 0x5a1df0, ~FontCache 0x5a1a60).
S3RE_GLOBAL(g_creditsFontCache, 0x7e8630, credits::TextStyle*);

// ------------------------------------------------------------ computer players
// The AI code reaches the game through globals set before each player's
// turn (AI_SetCurrentPlayer 0x551a30 and 0x551b80).
S3RE_GLOBAL(g_aiWorld, 0x7e3408, CGameData*);
S3RE_GLOBAL(g_aiPlayer, 0x7e3130, ai::ComputerPlayer*);
S3RE_GLOBAL(g_aiPlayerNumber, 0x7e2eb8, std::uint8_t);
S3RE_GLOBAL(g_aiPlayerSetup, 0x7e2eb4, ai::AiPlayerSetup*);
S3RE_GLOBAL(g_aiPlayerData, 0x7e2eb0, ai::AiAreaNode*);
// The settings table g_aiPlayerSetup points into (0x180-byte entries).
S3RE_GLOBAL(g_aiPlayerSetups, 0x731488, ai::AiPlayerSetup[4]);
// The map size as the AI sees it (copied from the world by 0x551b80).
S3RE_GLOBAL(g_aiMapSizeY, 0x7e3412, std::uint16_t);
S3RE_GLOBAL(g_aiMapSizeX, 0x7e3414, std::uint16_t);
// A second copy of the AI's world pointer (0x58fa7b).
S3RE_GLOBAL(g_aiMapWorld, 0x7e7b60, CGameData*);
// The shared land evaluation object: reference count and instance.
S3RE_GLOBAL(g_aiEvaLandRefCount, 0x7e0568, std::uint32_t);
S3RE_GLOBAL(g_aiEvaLand, 0x7e056c, ai::AiLandEvaluation*);
// The CEvaLand in use (the same object as g_aiEvaLand): set to `this` at the
// end of CEvaLand::Init (0x553ea0), cleared by AI_CEvaLand_Destroy and by
// CComputerPlayer::InitAiGlobals (0x551b80); the AI code reads the land grid
// and the per-player area lists through it.
S3RE_GLOBAL(g_aiLandEvaluation, 0x7e3134, ai::AiLandEvaluation*);
// The nil node shared by every AI::SiteTree (MSVC6 _Tree::_Nil; black, made
// by the first tree, freed with the last) and the number of trees using it.
S3RE_GLOBAL(g_aiSiteTreeNil, 0x7e0570, ai::SiteTreeNode*);
S3RE_GLOBAL(g_aiSiteTreeNilRefs, 0x7e0574, std::uint32_t);
// The nil node and its reference count of the farm, rice farm and vineyard
// finders' std::map<u8, position, greater<u8>> (a second MSVC6 _Tree
// instance; library code 0x59cb70.., ai_work_area_finders.cpp).
S3RE_GLOBAL(g_aiFieldMapNil, 0x7e80a8, ai::SiteTreeNode*);
S3RE_GLOBAL(g_aiFieldMapNilRefs, 0x7e80ac, std::uint32_t);
// 1 until the first computer player's set-up (0x550a30) has run
// AI::MarkBuildingTypesInLandGrid (0x5723a0); set by InitAiGlobals.
S3RE_GLOBAL(g_aiMarkBuildingTypesPending, 0x7312ac, std::uint32_t);
// AI::CountPlayersTakingPart at the set-up (InitAiGlobals; no reader found).
S3RE_GLOBAL(g_aiPlayersTakingPart, 0x7e02f0, std::uint32_t);
// Cleared by InitAiGlobals; no other access found.
S3RE_GLOBAL(g_aiUnk7e340c, 0x7e340c, std::uint32_t);
// Per player a std::vector<u32> of the settler ids of its catapults (filled
// by AI::Census::CountSettlers 0x55b880, read by AI::Army::AttackEnemyCatapults
// 0x593180; emptied by AI_ResetAgentData). Was g_aiAgentVectors.
S3RE_GLOBAL(g_aiCatapultVectors, 0x7e7a20, ai::AiCatapultVector[20]);
// Per player a std::vector of {hunter settler, target settler} pairs.
// AI::Army::Reset (0x591e00) empties them.
S3RE_GLOBAL(g_aiHunterVectors, 0x7e3688, ai::AiHunterVector[20]);
// Per population stage, the extra buildings wanted per settler (floats
// set by static initializers, 0x566xxx: (wanted[s + 1] - wanted[s]) /
// (stages[s + 1] - stages[s])). Stored in reverse: stage s at [3 - s].
// (parts of the stonecutter table, declared first; described below)
S3RE_GLOBAL(g_aiStonecutterSlopes, 0x7e1280, float[8][4]);
S3RE_GLOBAL_PART(g_aiWantedWeaponsmithSlopes, 0x7e1290, g_aiStonecutterSlopes, float[4]);
S3RE_GLOBAL_PART(g_aiWantedGoldMineSlopes, 0x7e12b0, g_aiStonecutterSlopes, float[4]);
// The extra carriers wanted per settler for the residences condition
// (0x568890; static initializers 0x566130.., 0.5, 0.5, 0.375, 0.2 from
// g_aiWantedCarriers), stored in reverse like the tables above.
S3RE_GLOBAL(g_aiResidenceSlopes, 0x7e1380, float[4]);
// Per building type, the tool its worker needs and the worker's settler type
// (a constant table in .rdata; AiToolAndWorker; AI::OrderMissingTools
// 0x59bf70, CheckWorkerOrTool 0x57abc0; the type is not range-checked).
S3RE_CONSTANT(g_aiBuildingToolAndWorker, 0x732804, const ai::AiToolAndWorker[57]);
// The same slopes per race and stage for the stonecutter (0x568420) and
// woodcutter (0x567e00) conditions: [3 - race][3 - stage] the slope of the
// wanted cutters, [7 - race][3 - stage] that of the wanted stock (set by
// static initializers; g_aiWantedWeaponsmithSlopes / GoldMineSlopes are
// rows 1 and 3 of the stonecutters' table, g_aiStonecutterSlopes above).
S3RE_GLOBAL(g_aiWoodcutterSlopes, 0x7e1300, float[8][4]);
// Rainer\CompMapWorkerAgent.cpp's global objects (ai_layout.h) and a
// per-player array cleared with the army state (0x593f50; meaning unknown).
S3RE_GLOBAL(g_aiGroupOrders, 0x7e37d0, ai::AiGroupOrders);
S3RE_GLOBAL(g_aiArmyState, 0x7e58c8, ai::AiArmyState);
// The message queue (MessageQueue*) the military AI's commands go to: the
// current computer player's, set by AI::RunMilitary 0x58f990.
S3RE_GLOBAL(g_aiMilitaryQueue, 0x7e37c8, MessageQueue*);
// The thiscall `this` of the military AI's enemy counts near a tile (0x58a2c0,
// 0x58a610, ...); dword +0 is a MapOffset search limit (0x595050 sets 5000
// or 500).
S3RE_GLOBAL(g_aiEnemySearch, 0x7e5de4, std::int32_t);
// The military AI's command sender (the thiscall `this` of 0x590990..
// 0x590c80): battle-spell slots and the command buffer (ai_layout.h).
S3RE_GLOBAL(g_aiCommandSender, 0x7e5de8, ai::AiCommandSender);
// The computer players' census (savegame chunk 0x16; AI_ResetAgentData,
// the AI_Census functions).
S3RE_GLOBAL(g_aiCensus, 0x7e5ef8, ai::AiAgentData);
// AI::Census::CountSettlers 0x55b880: the step 0..8 of its slice state
// machine and the last settler id counted so far.
S3RE_GLOBAL(g_aiCensusStep, 0x7e06e0, std::uint32_t);
S3RE_GLOBAL(g_aiCensusCursor, 0x7e0578, std::uint32_t);
// AI::RunMilitary 0x58f990: per player the steps since the last
// AttackEnemyCatapults 0x593180 (runs above 50; was g_aiPerPlayer7e79d0).
S3RE_GLOBAL(g_aiCatapultHuntSteps, 0x7e79d0, std::uint32_t[20]);
// AI::RunMilitary: 1 asks the upkeep to run RebuildAssignedSettlers at once
// (AI::LoadState 0x596380 sets it); 1 also skips the next reset request
// (g_aiSkipMilitaryReset).
S3RE_GLOBAL(g_aiRebuildSettlersPending, 0x7e7cc8, std::uint8_t);
// 1 asks T_ATTACK_AGENT::Run 0x55ec10 to pass the reset request to
// AI::RunMilitary (set by the CComputerPlayer constructor 0x550900, cleared
// after each Run).
S3RE_GLOBAL(g_aiMilitaryResetRequest, 0x7e3410, std::uint8_t);
S3RE_GLOBAL(g_aiSkipMilitaryReset, 0x7e7cc9, std::uint8_t);
// Cleared by RunMilitary's reset (no other access found).
S3RE_GLOBAL(g_aiUnk7e7ccc, 0x7e7ccc, std::uint32_t);
S3RE_GLOBAL(g_aiUnk7e7cd0, 0x7e7cd0, std::uint32_t);
// std::bitset<4000> of buildings (Rainer\CompMapWorkerAgent.cpp): a computer
// player's military building whose bit is set has a garrison or one on the
// way (set by AI::RunMilitary 0x58f990, read by
// AI::FirstUnassignedMilitaryBuilding 0x58ae90; cleared by
// AI::ProcessWorldEvents 0x590da0). Index checks call _Xran 0x58b520.
S3RE_GLOBAL_PART(g_aiGarrisonedBuildings, 0x7e77dc, g_aiCensus, std::uint32_t[125]);

// ------------------------------------------------------------ Watcom skip lists
// WCSkipNonTempBase::base_random_level (0x60bca0) draws node levels two bits
// at a time from a cached CRT rand() value; every skip-list insert (e.g.
// CMapFile's chunk cache) consumes them.
S3RE_GLOBAL(g_skipListRandomBits, 0x7e8e24, std::uint32_t);
S3RE_GLOBAL(g_skipListRandomBitsLeft, 0x7a4030, std::int32_t);

// ------------------------------------------------------------ imports
// S3.EXE's import address table slots (called through by the original;
// in-process tests may point one at a fake).
using SleepImport = void(__stdcall*)(std::uint32_t milliseconds);
using CloseHandleImport = int(__stdcall*)(void* handle);
using TimeGetTimeImport = std::uint32_t(__stdcall*)();
using OutputDebugStringAImport = void(__stdcall*)(const char* text);
using GetDriveTypeAImport = std::uint32_t(__stdcall*)(const char* root);
S3RE_IMPORT(g_importSleep, 0x6550dc, SleepImport);
S3RE_IMPORT(g_importCloseHandle, 0x655180, CloseHandleImport);
S3RE_IMPORT(g_importTimeGetTime, 0x655358, TimeGetTimeImport);  // from _INMM.dll
S3RE_IMPORT(g_importOutputDebugStringA, 0x6550b0, OutputDebugStringAImport);
S3RE_IMPORT(g_importGetDriveTypeA, 0x6550a4, GetDriveTypeAImport);
using UuidToStringAImport = std::int32_t(__stdcall*)(const void* uuid, char** text);
using RpcStringFreeAImport = std::int32_t(__stdcall*)(char** text);
S3RE_IMPORT(g_importUuidToStringA, 0x655298, UuidToStringAImport);    // RPCRT4.dll
S3RE_IMPORT(g_importRpcStringFreeA, 0x65529c, RpcStringFreeAImport);  // RPCRT4.dll
// ---- wip/settings-load (session 58): GameSettings::LoadSaveGame's GUID for a savegame without chunk 0x1a.
using CoCreateGuidImport = std::int32_t(__stdcall*)(void* guid);
S3RE_IMPORT(g_importCoCreateGuid, 0x655378, CoCreateGuidImport);  // ole32.dll
// The C runtime's _heap_alloc 0x6217c2 allocates blocks above the small-block
// heap's threshold with it (tooling: --fault heap-alloc).
using HeapAllocImport = void*(__stdcall*)(void* heap, std::uint32_t flags, std::uintptr_t bytes);
S3RE_IMPORT(g_importHeapAlloc, 0x655254, HeapAllocImport);  // KERNEL32.dll
using MciSendCommandAImport = std::uint32_t(__stdcall*)(std::uint32_t device, std::uint32_t message,
                                                         std::uintptr_t flags, void* parameters);
using PostMessageAImport = int(__stdcall*)(void* window, std::uint32_t message, std::uintptr_t wParam,
                                           std::uintptr_t lParam);
S3RE_IMPORT(g_importMciSendCommandA, 0x65536c, MciSendCommandAImport);  // from _INMM.dll
S3RE_IMPORT(g_importPostMessageA, 0x6552f0, PostMessageAImport);        // USER32.dll
using InterlockedExchangeImport = std::int32_t(__stdcall*)(volatile std::int32_t* target, std::int32_t value);
S3RE_IMPORT(g_importInterlockedExchange, 0x6550e4, InterlockedExchangeImport);  // KERNEL32.dll
using DeleteCriticalSectionImport = void(__stdcall*)(void* section);
S3RE_IMPORT(g_importDeleteCriticalSection, 0x6550f8, DeleteCriticalSectionImport);  // KERNEL32.dll
// session 58 (wip/framework-errors): the exception descriptions
// (CHResult::Describe 0x6134d0, CMCIException::Describe 0x614250).
using FormatMessageAImport = std::uint32_t(__stdcall*)(std::uint32_t flags, const void* source, std::uint32_t id,
                                                        std::uint32_t language, char* buffer, std::uint32_t size,
                                                        void* arguments);
using LocalFreeImport = void*(__stdcall*)(void* memory);
using MciGetErrorStringAImport = int(__stdcall*)(std::uint32_t error, char* text, std::uint32_t size);
S3RE_IMPORT(g_importFormatMessageA, 0x6551ec, FormatMessageAImport);
S3RE_IMPORT(g_importLocalFree, 0x6551e8, LocalFreeImport);
S3RE_IMPORT(g_importMciGetErrorStringA, 0x655354, MciGetErrorStringAImport);  // from _INMM.dll
// CMCIException::Describe copies this word (zero) to the start of its
// 1024-byte text buffer (the compiler's `char text[1024] = ""`).
S3RE_GLOBAL(g_emptyTextWord, 0x7e9178, std::uint16_t);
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
using PostThreadMessageAImport = int(__stdcall*)(std::uint32_t thread, std::uint32_t message, std::uintptr_t wParam,
                                                 std::uintptr_t lParam);
using WaitForSingleObjectImport = std::uint32_t(__stdcall*)(void* handle, std::uint32_t milliseconds);
S3RE_IMPORT(g_importSetEvent, 0x6550e0, HandleCallImport);
S3RE_IMPORT(g_importResetEvent, 0x6550bc, HandleCallImport);
S3RE_IMPORT(g_importPulseEvent, 0x6550d4, HandleCallImport);
S3RE_IMPORT(g_importReleaseSemaphore, 0x6550d0, ReleaseSemaphoreImport);
S3RE_IMPORT(g_importCreateEventA, 0x6551c4, CreateEventAImport);
S3RE_IMPORT(g_importCreateSemaphoreA, 0x6550f0, CreateSemaphoreAImport);
S3RE_IMPORT(g_importCreateMutexA, 0x6551cc, CreateMutexAImport);
S3RE_IMPORT(g_importSetThreadPriority, 0x6551e0, SetThreadPriorityImport);
S3RE_IMPORT(g_importDestroyWindow, 0x655348, HandleCallImport);               // USER32.dll
S3RE_IMPORT(g_importPostThreadMessageA, 0x6552e0, PostThreadMessageAImport);  // USER32.dll
// wip/menus-r5 (win32_synchronize.cpp): threads, windows, the message queue.
using InitializeCriticalSectionImport = void(__stdcall*)(void* section);
using ShowWindowImport = int(__stdcall*)(void* window, std::int32_t show);
using PeekMessageAImport = int(__stdcall*)(void* msg, void* window, std::uint32_t first, std::uint32_t last,
                                           std::uint32_t remove);
using CoUninitializeImport = void(__stdcall*)();
using ResumeThreadImport = std::uint32_t(__stdcall*)(void* thread);
S3RE_IMPORT(g_importInitializeCriticalSection, 0x6551d0, InitializeCriticalSectionImport);
S3RE_IMPORT(g_importShowWindow, 0x655344, ShowWindowImport);    // USER32.dll
S3RE_IMPORT(g_importPeekMessageA, 0x655334, PeekMessageAImport);  // USER32.dll
S3RE_IMPORT(g_importCoUninitialize, 0x655380, CoUninitializeImport);  // ole32.dll
S3RE_IMPORT(g_importResumeThread, 0x65512c, ResumeThreadImport);
S3RE_IMPORT(g_importWaitForSingleObject, 0x6551c0, WaitForSingleObjectImport);
// The registry functions of Win32::CRegistryKey (win32_registry.cpp;
// ADVAPI32.dll). Keys are HKEYs (struct HKEY__ of <windows.h>); results are
// Windows error codes (0 = ERROR_SUCCESS).
using RegOpenKeyExAImport = std::int32_t(__stdcall*)(SystemRegistryKey* key, const char* subKey, std::uint32_t options,
                                                     std::uint32_t sam, SystemRegistryKey** result);
using RegCreateKeyExAImport = std::int32_t(__stdcall*)(SystemRegistryKey* key, const char* subKey, std::uint32_t reserved,
                                                       const char* keyClass, std::uint32_t options, std::uint32_t sam,
                                                       const void* security, SystemRegistryKey** result,
                                                       std::uint32_t* disposition);
using RegCloseKeyImport = std::int32_t(__stdcall*)(SystemRegistryKey* key);
using RegDeleteKeyAImport = std::int32_t(__stdcall*)(SystemRegistryKey* key, const char* subKey);
using RegQueryInfoKeyAImport = std::int32_t(__stdcall*)(SystemRegistryKey* key, char* keyClass, std::uint32_t* classLength,
                                                        std::uint32_t* reserved, std::uint32_t* subKeys,
                                                        std::uint32_t* maxSubKeyLength,
                                                        std::uint32_t* maxClassLength, std::uint32_t* values,
                                                        std::uint32_t* maxValueNameLength,
                                                        std::uint32_t* maxValueLength,
                                                        std::uint32_t* securityDescriptorSize, void* lastWrite);
using RegEnumKeyExAImport = std::int32_t(__stdcall*)(SystemRegistryKey* key, std::uint32_t index, char* name,
                                                     std::uint32_t* nameLength, std::uint32_t* reserved,
                                                     char* keyClass, std::uint32_t* classLength, void* lastWrite);
using RegEnumValueAImport = std::int32_t(__stdcall*)(SystemRegistryKey* key, std::uint32_t index, char* name,
                                                     std::uint32_t* nameLength, std::uint32_t* reserved,
                                                     std::uint32_t* type, void* data, std::uint32_t* dataSize);
using RegQueryValueExAImport = std::int32_t(__stdcall*)(SystemRegistryKey* key, const char* name, std::uint32_t* reserved,
                                                        std::uint32_t* type, void* data, std::uint32_t* dataSize);
using RegSetValueExAImport = std::int32_t(__stdcall*)(SystemRegistryKey* key, const char* name, std::uint32_t reserved,
                                                      std::uint32_t type, const void* data, std::uint32_t size);
S3RE_IMPORT(g_importRegQueryInfoKeyA, 0x655000, RegQueryInfoKeyAImport);
S3RE_IMPORT(g_importRegSetValueExA, 0x655004, RegSetValueExAImport);
S3RE_IMPORT(g_importRegCloseKey, 0x655008, RegCloseKeyImport);
S3RE_IMPORT(g_importRegCreateKeyExA, 0x655010, RegCreateKeyExAImport);
S3RE_IMPORT(g_importRegDeleteKeyA, 0x655014, RegDeleteKeyAImport);
S3RE_IMPORT(g_importRegOpenKeyExA, 0x655018, RegOpenKeyExAImport);
S3RE_IMPORT(g_importRegEnumKeyExA, 0x65501c, RegEnumKeyExAImport);
S3RE_IMPORT(g_importRegEnumValueA, 0x655020, RegEnumValueAImport);
S3RE_IMPORT(g_importRegQueryValueExA, 0x655024, RegQueryValueExAImport);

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
                                              std::uint32_t offsetLow, std::uintptr_t size);
using UnmapViewOfFileImport = int(__stdcall*)(const void* view);
using GetLastErrorImport = std::uint32_t(__stdcall*)();
using GetSystemInfoImport = void(__stdcall*)(void* info);
using VirtualQueryImport = std::uint32_t(__stdcall*)(const void* address, void* info, std::uintptr_t size);
using VirtualProtectImport = int(__stdcall*)(void* address, std::uintptr_t size, std::uint32_t protect,
                                             std::uint32_t* old);
using GetCurrentDirectoryAImport = std::uint32_t(__stdcall*)(std::uint32_t size, char* buffer);
using SetCurrentDirectoryAImport = int(__stdcall*)(const char* path);
using FindFirstFileAImport = void*(__stdcall*)(const char* name, void* data);
using FindCloseImport = int(__stdcall*)(void* find);
S3RE_IMPORT(g_importCreateFileA, 0x655194, CreateFileAImport);
S3RE_IMPORT(g_importReadFile, 0x6551f4, ReadFileImport);
S3RE_IMPORT(g_importWriteFile, 0x6551a0, WriteFileImport);
S3RE_IMPORT(g_importSetFilePointer, 0x6551f8, SetFilePointerImport);
S3RE_IMPORT(g_importGetFileSize, 0x655190, GetFileSizeImport);
S3RE_IMPORT(g_importCreateFileMappingA, 0x65518c, CreateFileMappingAImport);
S3RE_IMPORT(g_importMapViewOfFile, 0x655188, MapViewOfFileImport);
S3RE_IMPORT(g_importUnmapViewOfFile, 0x655184, UnmapViewOfFileImport);
S3RE_IMPORT(g_importGetLastError, 0x6550e8, GetLastErrorImport);
using SetErrorModeImport = std::uint32_t(__stdcall*)(std::uint32_t mode);
S3RE_IMPORT(g_importSetErrorMode, 0x65517c, SetErrorModeImport);  // (libs-r7: CTextException's constructor)
S3RE_IMPORT(g_importGetSystemInfo, 0x655200, GetSystemInfoImport);
S3RE_IMPORT(g_importVirtualQuery, 0x6551fc, VirtualQueryImport);
S3RE_IMPORT(g_importVirtualProtect, 0x6550a8, VirtualProtectImport);
S3RE_IMPORT(g_importGetCurrentDirectoryA, 0x6550b8, GetCurrentDirectoryAImport);
S3RE_IMPORT(g_importSetCurrentDirectoryA, 0x6550c8, SetCurrentDirectoryAImport);
using CreateDirectoryAImport = int(__stdcall*)(const char* path, void* security);
S3RE_IMPORT(g_importCreateDirectoryA, 0x6550cc, CreateDirectoryAImport);  // (r21-part1: CFTPThread::Main)
S3RE_IMPORT(g_importFindFirstFileA, 0x65508c, FindFirstFileAImport);
S3RE_IMPORT(g_importFindClose, 0x655098, FindCloseImport);

// DirectX::CDirectSound (DirectX\*.cpp): LoadLibraryA / GetProcAddress
// load dsound.dll in CDirectSound::Connect; the DirectSound object
// registers itself in g_directSound (constructor 0x5c1cc0, cleared by the
// destructor), where the buffers find it.
using LoadLibraryAImport = void*(__stdcall*)(const char* name);
using GetProcAddressImport = void*(__stdcall*)(void* module, const char* name);
S3RE_IMPORT(g_importLoadLibraryA, 0x65519c, LoadLibraryAImport);
S3RE_IMPORT(g_importGetProcAddress, 0x6551b4, GetProcAddressImport);
S3RE_GLOBAL(g_directSound, 0x7e8c0c, framework::CDirectSound*);
// Win32::priv::CWininetLoader (framework/win32_wininet_loader.cpp): loaded
// once per process (first constructor), failed when a step was missing; the
// six wininet.dll entry points the lobby's Internet code calls through.
S3RE_GLOBAL(g_wininetLoadTried, 0x7e9218, std::uint8_t);
S3RE_GLOBAL(g_wininetLoadFailed, 0x7e9219, std::uint8_t);
S3RE_GLOBAL(g_wininetInternetCloseHandle, 0x7e921c, void*);
S3RE_GLOBAL(g_wininetInternetSetStatusCallback, 0x7e9208, void*);
S3RE_GLOBAL(g_wininetInternetOpenA, 0x7e920c, void*);
S3RE_GLOBAL(g_wininetInternetConnectA, 0x7e9214, void*);
S3RE_GLOBAL(g_wininetInternetGetLastResponseInfoA, 0x7e9204, void*);
S3RE_GLOBAL(g_wininetFtpGetFileA, 0x7e9210, void*);
// The wrappers of those entry points (framework/win32_internet.cpp) set
// ERROR_MOD_NOT_FOUND (126) when wininet.dll is missing.
using SetLastErrorImport = void(__stdcall*)(std::uint32_t error);
S3RE_IMPORT(g_importSetLastError, 0x6551f0, SetLastErrorImport);
// Lobby::CWinsockLoader (net/lobby_winsock.cpp, wip/lobby-r14): wsock32.dll
// is loaded once per process (first constructor); failed when it or one of
// its entry points is missing. The 17 entry points, in load order (socket,
// bind, getsockname, htonl, htons, inet_addr, ntohs, inet_ntoa,
// WSAGetLastError, gethostbyname, WSAStartup, WSACleanup, closesocket,
// shutdown, sendto, recvfrom, select), that the lobby's wrappers call.
S3RE_GLOBAL(g_winsockLoadTried, 0x7e8c28, std::uint8_t);
S3RE_GLOBAL(g_winsockLoadFailed, 0x7e8c29, std::uint8_t);
S3RE_GLOBAL(g_winsockEntryPoints, 0x7e8c2c, void*[17]);
// DirectX::CSoundEffect::Play (0x5c2fc0): the next key of a duplicate buffer.
S3RE_GLOBAL(g_soundDuplicateCounter, 0x7a0c00, std::uint32_t);

// Win32::DetachMemory (0x61ab60): the page size, read once with
// GetSystemInfo (dwPageSize) and kept (0 until the first call).
S3RE_GLOBAL(g_detachPageSize, 0x7e9220, std::uint32_t);

// ---- wip/ddraw-render: the DirectDraw wrappers (game/framework/directx_draw*.cpp)
using SetRectImport = int(__stdcall*)(void* rect, std::int32_t left, std::int32_t top, std::int32_t right,
                                      std::int32_t bottom);
using SendMessageAImport = std::int32_t(__stdcall*)(void* window, std::uint32_t message, std::uintptr_t wParam,
                                                    std::uintptr_t lParam);
using CoCreateInstanceImport = std::int32_t(__stdcall*)(const void* clsid, void* outer, std::uint32_t context,
                                                        const void* iid, void** out);
S3RE_IMPORT(g_importSetRect, 0x655330, SetRectImport);                    // USER32.dll
S3RE_IMPORT(g_importSendMessageA, 0x6552f4, SendMessageAImport);          // USER32.dll
S3RE_IMPORT(g_importCoCreateInstance, 0x655384, CoCreateInstanceImport);  // ole32.dll
// The DirectX::CGameDrawer (in the game the CDrawer); set by its
// constructor 0x5b6c80, cleared by the destructor.
S3RE_GLOBAL(g_drawer, 0x7e8bf0, void*);
// The primary surface's RECT (0, 0, width, height), copied by
// CGameDrawer::SetPrimarySurface 0x5b7040, zeroed when it goes.
S3RE_GLOBAL(g_primarySurfaceRect, 0x7e8bf8, std::int32_t[4]);
// wip/ui-gdi batch: GDI32 imports of the UI text code (CControl::ShowTooltip
// 0x418550 measures the tooltip text; test/fake_gdi.h fakes them).
using SelectObjectImport = void*(__stdcall*)(void* dc, void* object);
using GetTextExtentPoint32AImport = int(__stdcall*)(void* dc, const char* text, std::int32_t length, void* size);
using SetBkModeImport = std::int32_t(__stdcall*)(void* dc, std::int32_t mode);
using SetTextColorImport = std::uint32_t(__stdcall*)(void* dc, std::uint32_t colour);
using SetBkColorImport = std::uint32_t(__stdcall*)(void* dc, std::uint32_t colour);
using TextOutAImport = int(__stdcall*)(void* dc, std::int32_t x, std::int32_t y, const char* text, std::int32_t length);
S3RE_IMPORT(g_importSelectObject, 0x655030, SelectObjectImport);
S3RE_IMPORT(g_importGetTextExtentPoint32A, 0x655038, GetTextExtentPoint32AImport);
S3RE_IMPORT(g_importSetBkMode, 0x655054, SetBkModeImport);
S3RE_IMPORT(g_importSetTextColor, 0x655058, SetTextColorImport);
S3RE_IMPORT(g_importSetBkColor, 0x655078, SetBkColorImport);
S3RE_IMPORT(g_importTextOutA, 0x655068, TextOutAImport);
using DeleteObjectImport = int(__stdcall*)(void* object);  // wip/dialog-r9 (Dialog::Shutdown)
S3RE_IMPORT(g_importDeleteObject, 0x65505c, DeleteObjectImport);
// wip/text-r6 batch: the text surface (Dirk\Text.cpp: CTextSurface::DrawText
// 0x4a8090, Lock 0x4a8bd0; test/fake_gdi.h fakes them).
using CreateCompatibleDCImport = void*(__stdcall*)(void* dc);
using DeleteDCImport = int(__stdcall*)(void* dc);
using GdiFlushImport = int(__stdcall*)();
using DrawTextAImport = std::int32_t(__stdcall*)(void* dc, const char* text, std::int32_t length, void* rect,
                                                 std::uint32_t format);
S3RE_IMPORT(g_importCreateCompatibleDC, 0x65506c, CreateCompatibleDCImport);
S3RE_IMPORT(g_importDeleteDC, 0x655064, DeleteDCImport);
S3RE_IMPORT(g_importGdiFlush, 0x655080, GdiFlushImport);
S3RE_IMPORT(g_importDrawTextA, 0x6552ec, DrawTextAImport);  // USER32.dll
using GetStockObjectImport = void*(__stdcall*)(std::int32_t object);
using CreateFontIndirectAImport = void*(__stdcall*)(const void* logFont);
S3RE_IMPORT(g_importGetStockObject, 0x65503c, GetStockObjectImport);
S3RE_IMPORT(g_importCreateFontIndirectA, 0x655040, CreateFontIndirectAImport);
using GetDCImport = void*(__stdcall*)(void* window);
using ReleaseDCImport = int(__stdcall*)(void* window, void* dc);
using CreateDIBSectionImport = void*(__stdcall*)(void* dc, const void* info, std::uint32_t usage, void** bits,
                                                 void* section, std::uint32_t offset);
S3RE_IMPORT(g_importGetDC, 0x6552b4, GetDCImport);          // USER32.dll
S3RE_IMPORT(g_importReleaseDC, 0x6552d8, ReleaseDCImport);  // USER32.dll
S3RE_IMPORT(g_importCreateDIBSection, 0x655060, CreateDIBSectionImport);
// wip/drawer-r9: CMouseSurface::SetPosition 0x4691e0 (USER32) and
// CTextSurface::Destroy 0x4a7d30 (GDI32).
using IntersectRectImport = int(__stdcall*)(void* out, const void* a, const void* b);
S3RE_IMPORT(g_importIntersectRect, 0x6552fc, IntersectRectImport);  // USER32.dll
using IsRectEmptyImport = int(__stdcall*)(const void* rect);
using PtInRectImport = int(__stdcall*)(const void* rect, PixelPoint point);
S3RE_IMPORT(g_importIsRectEmpty, 0x655300, IsRectEmptyImport);  // USER32.dll
S3RE_IMPORT(g_importPtInRect, 0x655304, PtInRectImport);        // USER32.dll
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
S3RE_IMPORT(g_importCreateRectRgn, 0x655048, CreateRectRgnImport);
S3RE_IMPORT(g_importSelectClipRgn, 0x65504c, SelectClipRgnImport);
S3RE_IMPORT(g_importGetTextMetricsA, 0x655034, GetTextMetricsAImport);
// libs-r11: the credits text's fonts (ui/credits_fonts.cpp).
using GetCurrentObjectImport = void*(__stdcall*)(void* dc, std::uint32_t type);
using CreateFontAImport = void*(__stdcall*)(std::int32_t height, std::int32_t width, std::int32_t escapement,
                                            std::int32_t orientation, std::int32_t weight, std::uint32_t italic,
                                            std::uint32_t underline, std::uint32_t strikeOut, std::uint32_t charSet,
                                            std::uint32_t outPrecision, std::uint32_t clipPrecision,
                                            std::uint32_t quality, std::uint32_t pitchAndFamily, const char* face);
S3RE_IMPORT(g_importGetCurrentObject, 0x655084, GetCurrentObjectImport);
S3RE_IMPORT(g_importCreateFontA, 0x65507c, CreateFontAImport);
S3RE_IMPORT(g_importGetTextExtentExPointA, 0x655074, GetTextExtentExPointAImport);
S3RE_IMPORT(g_importMoveToEx, 0x655070, MoveToExImport);
S3RE_IMPORT(g_importLineTo, 0x65502c, LineToImport);
S3RE_IMPORT(g_importCreatePen, 0x655050, CreatePenImport);
S3RE_IMPORT(g_importGetDeviceCaps, 0x655044, GetDeviceCapsImport);
// DirectX::CGameMainWindow's handlers (Gamebase.cpp 0x5b5dc0..0x5b5e50; USER32).
using DefWindowProcAImport = std::uintptr_t(__stdcall*)(void* window, std::uint32_t message, std::uintptr_t wParam,
                                                       std::uintptr_t lParam);
using BeginPaintImport = void*(__stdcall*)(void* window, void* paint);
using PaintImport = std::uint32_t(__stdcall*)(void* window, void* paint);
S3RE_IMPORT(g_importDefWindowProcA, 0x655324, DefWindowProcAImport);  // USER32.dll
S3RE_IMPORT(g_importBeginPaint, 0x65532c, BeginPaintImport);          // USER32.dll
S3RE_IMPORT(g_importEndPaint, 0x655328, PaintImport);                 // USER32.dll
// The critical-section imports (Win32::CCriticalSection::Enter / Leave
// 0x60d670 / 0x60d680; they return void, EAX is passed on).
using CriticalSectionImport = std::uint32_t(__stdcall*)(void* section);
S3RE_IMPORT(g_importEnterCriticalSection, 0x6550fc, CriticalSectionImport);  // KERNEL32.dll
S3RE_IMPORT(g_importLeaveCriticalSection, 0x655128, CriticalSectionImport);  // KERNEL32.dll
// wip/ui-gdi batch: the dropdown whose list is open (CDropdown::OnArrowClicked
// 0x422590 sets it; OnFocusChanged and Draw close other open lists).
S3RE_GLOBAL(g_openDropdown, 0x7a8244, s3re::game::CDropdown*);

// wip/images-r4 batch: the C runtime's stderr (&_iob[2]), where libpng's
// default error and warning handlers print (png_error 0x5a9e20).
using CrtFile = msvc6::Msvc6File;  // msvc6/crt_file.h
S3RE_GLOBAL(g_crtStderr, 0x7a5a90, CrtFile);
// PaintLib's trace file name (operator new copy; ~CPicDecoder frees it).
S3RE_GLOBAL(g_paintlibTraceFile, 0x7e8bbc, char*);
// PaintLib's trace level: messages are traced from level 0 up (libs-r13).
S3RE_GLOBAL(g_paintlibTraceLevel, 0x7e8bb8, std::int32_t);

// stubs-r5 batch: the C runtime's atexit table (__onexitbegin/__onexitend,
// grown by _onexit 0x61e794; exit() runs it backwards). The in-process
// tests of the static-initializer stubs take back the entries they add.
S3RE_GLOBAL(g_onexitEnd, 0x7eaac0, std::uintptr_t*);
S3RE_GLOBAL(g_onexitBegin, 0x7eaac4, std::uintptr_t*);

// wip/events-r8 batch: CLogicThread::ProcessEvents (logic/events/).
// The scroll mode from the game config (GameConfig::ScrollMode, OnStart
// 0x53ca52): 0 = scroll by dragging with the right button, 1 = at the
// screen edges (ProcessEvents' EdgeScroll; RightUp then allows longer
// clicks).
S3RE_GLOBAL(g_scrollMode, 0x7dfd80, std::int32_t);
// The scroll speed: GameConfig::ScrollSpeed * 4 (OnStart 0x53ca64); keys and
// drags move the camera by it.
S3RE_GLOBAL(g_scrollSpeed, 0x7acf84, std::int32_t);
// Where the drag selection started (the map click, ProcessEvents 0x533980).
S3RE_GLOBAL(g_dragStartX, 0x7dfb9c, std::int32_t);
S3RE_GLOBAL(g_dragStartY, 0x7dfb98, std::int32_t);
// The cheat input: g_cheatKeys counts the keys of the sequence typed so far
// (O I U J K: 1..5); at K (5) g_cheatMode becomes 9 and the next keys go to
// the cheat handler (F7 ends it).
S3RE_GLOBAL(g_cheatMode, 0x7dfda8, std::int32_t);
S3RE_GLOBAL(g_cheatKeys, 0x7dfdac, std::int32_t);
// 1 from OnStart (0x53ca78): a building placed from the build menu ends the
// placement (ProcessEvents 0x533109); name from that use.
S3RE_GLOBAL(g_placeOneBuilding, 0x730f54, std::int32_t);
// The -record / -play command-line options (CConsoleThread::OnStart):
// commands go to / also come from Siedler3.evt. ProcessEvents sends
// scrolls as commands while recording and ignores map input while playing.
S3RE_GLOBAL(g_optionRecord, 0x7a800a, std::uint8_t);
S3RE_GLOBAL(g_optionPlay, 0x7a800b, std::uint8_t);
// Set by the -netmon command-line option (App_sub_405e50 0x405f7b); copied to
// CNetBounceThread +0x58, which then logs the events it records or replays.
S3RE_GLOBAL(g_optionNetMon, 0x7a8009, std::uint8_t);
// Set by the -demo command-line option (App_sub_405e50 0x406052); the main
// window then hides the system cursor (CSiedlerMainWindow::Create).
S3RE_GLOBAL(g_optionDemo, 0x7a8018, std::uint8_t);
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
S3RE_GLOBAL(g_windowProcDepth, 0x7a8dd0, std::uint32_t);
S3RE_GLOBAL(g_windowProcMessage, 0x7a8dd4, std::uint32_t);
// (end of the part)

// --- logic-r9 ---
// CLogicThread::CommitMultiplayerSave / DiscardMultiplayerTempSave (0x50af70, 0x50b3c0).
using DeleteFileAImport = int(__stdcall*)(const char* path);
using MoveFileAImport = int(__stdcall*)(const char* existing, const char* target);
S3RE_IMPORT(g_importDeleteFileA, 0x6550a0, DeleteFileAImport);  // KERNEL32.dll
S3RE_IMPORT(g_importMoveFileA, 0x6550c0, MoveFileAImport);      // KERNEL32.dll
// CLogicThread::OnStart (0x53c9e0).
S3RE_GLOBAL(g_buildHelp, 0x7acf80, std::int32_t);  // GameConfig::BuildHelp at game start (read by PrepareDrawData 0x52233d)
S3RE_GLOBAL(g_flag7deb48, 0x7deb48, std::uint8_t);     // 1 at game start (no other use found)
S3RE_GLOBAL(g_soundData, 0x7a8014, sound::CSoundData*);             // the CSoundData (the drawer's +0x5f6bc, stored by 0x42edc2)
// CD numbers (the menu's -map start sets all of them to -1, 0x493ae6):
S3RE_GLOBAL_MEMBER(g_installedCdCopy0, 0x7a7c10, g_config, offsetof(GameConfig, cd_copies[0]), std::int32_t);  // OnStart waits up to 5 s for this CD
S3RE_GLOBAL_MEMBER(g_installedCdCopy1, 0x7a7c14, g_config, offsetof(GameConfig, cd_copies[1]), std::int32_t);  // a loaded game: (copy 1 & copy 3) | copy 4
S3RE_GLOBAL_MEMBER(g_installedCdCopy3, 0x7a7c1c, g_config, offsetof(GameConfig, cd_copies[3]), std::int32_t);  // copy 3 | copy 0: 1 "insert CD 2", 2 "the Mission CD"
S3RE_GLOBAL_MEMBER(g_installedCdCopy4, 0x7a7c20, g_config, offsetof(GameConfig, cd_copies[4]), std::int32_t);  // copy 4 & g_installedCd (copy 2): 0 "insert CD 1"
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
S3RE_IMPORT(g_importGetModuleFileNameA, 0x6550ac, GetModuleFileNameAImport);  // KERNEL32.dll
S3RE_IMPORT(g_importWvsprintfA, 0x655310, WvsprintfAImport);  // USER32.dll
S3RE_IMPORT(g_importWsprintfA, 0x6552d0, WsprintfAImport);  // USER32.dll
S3RE_IMPORT(g_importLstrlenA, 0x655208, LstrlenAImport);  // KERNEL32.dll
S3RE_IMPORT(g_importLstrcpyA, 0x655204, LstrcpyAImport);  // KERNEL32.dll
S3RE_IMPORT(g_importGetFileTime, 0x65520c, GetFileTimeImport);  // KERNEL32.dll
S3RE_IMPORT(g_importFileTimeToLocalFileTime, 0x655214, FileTimeToLocalFileTimeImport);  // KERNEL32.dll
S3RE_IMPORT(g_importFileTimeToDosDateTime, 0x655210, FileTimeToDosDateTimeImport);  // KERNEL32.dll
S3RE_IMPORT(g_importGetSystemTimeAsFileTime, 0x65521c, GetSystemTimeAsFileTimeImport);  // KERNEL32.dll
S3RE_IMPORT(g_importGetUserNameA, 0x65500c, GetUserNameAImport);  // ADVAPI32.dll
S3RE_IMPORT(g_importGlobalMemoryStatus, 0x655218, GlobalMemoryStatusImport);  // KERNEL32.dll
// Set by RecordExceptionInfo 0x61b990: the report is written only once.
S3RE_GLOBAL(g_crashReportWritten, 0x7e9224, std::uint32_t);
// (end of libs-r10)
// --- drawer-r10 ---
// DirectX::CGameThread::OnStart / CApplication::OnStart (0x5b6160 / 0x5b8d40):
// CoInitializeEx through GetProcAddress(GetModuleHandleA("ole32")), else CoInitialize.
using GetModuleHandleAImport = void*(__stdcall*)(const char* name);
using CoInitializeImport = std::int32_t(__stdcall*)(void* reserved);
S3RE_IMPORT(g_importGetModuleHandleA, 0x6551ac, GetModuleHandleAImport);  // KERNEL32.dll
S3RE_IMPORT(g_importCoInitialize, 0x65537c, CoInitializeImport);          // ole32.dll
// SurfaceCopy_MeasureTime (0x5c4140): the timers.
using QueryPerformanceImport = int(__stdcall*)(std::int64_t* value);  // (LARGE_INTEGER*)
using GetTickCountImport = std::uint32_t(__stdcall*)();
S3RE_IMPORT(g_importQueryPerformanceCounter, 0x6551b8, QueryPerformanceImport);    // KERNEL32.dll
S3RE_IMPORT(g_importQueryPerformanceFrequency, 0x6551bc, QueryPerformanceImport);  // KERNEL32.dll
S3RE_IMPORT(g_importGetTickCount, 0x6550b4, GetTickCountImport);                   // KERNEL32.dll
// ImportThunk_622a41 (msvc6/import_thunks.cpp): jmp [GetCurrentThreadId].
using GetCurrentThreadIdImport = std::uint32_t(__stdcall*)();
S3RE_IMPORT(g_importGetCurrentThreadId, 0x65526c, GetCurrentThreadIdImport);  // KERNEL32.dll
// Cpu_Detect / Cpu_HasMmx (0x5c3810 / 0x5c3970): what was found about the
// CPU (written only; SurfaceCopy_SelectFastest reads g_cpuHasMmx).
S3RE_GLOBAL(g_cpuSignature, 0x7e8c10, std::uint32_t);    // cpuid(1) EAX & 0x3fff, 0 without cpuid
S3RE_GLOBAL(g_cpuIsPentium, 0x7e8c14, std::uint32_t);    // 1: family 5
S3RE_GLOBAL(g_cpuIsPentiumPro, 0x7e8c18, std::uint32_t); // 1: family 6 model 1
S3RE_GLOBAL(g_cpuIsPentiumII, 0x7e8c1c, std::uint32_t);  // 1: family 6 model 3
S3RE_GLOBAL(g_cpuHasMmx, 0x7e8c20, std::uint32_t);       // Cpu_HasMmx's result
S3RE_GLOBAL(g_cpuidUsable, 0x7a12ac, std::uint32_t);     // 1 at start; 0 when cpuid faulted (see Cpu_HasMmx)
S3RE_GLOBAL(g_cpuName, 0x7a12b0, const char*);           // "Unknown CPU" (0x7a12b4) or a name Cpu_Detect set
// CDrawer::InitSurfaces (0x42e430).
S3RE_GLOBAL(g_landscapeExtraWidth, 0x730f44, std::int32_t);   // 32: the landscape surface is this much wider than the view
S3RE_GLOBAL(g_landscapeExtraHeight, 0x730f48, std::int32_t);  // 102: and this much higher
S3RE_GLOBAL(g_gfxGroupSet, 0x7a7ff8, std::uint32_t);          // CGraphicsData::Open's groupSet (set by 0x40ee3b / 0x40ef2e)
// (end of drawer-r10)
// --- console-r10 ---
// Win32::CTimer (win32_timer.cpp), CMessageQueue::ProcessMessage, CCDAudio::
// CreateCallbackWindow, DetachModule.
using TimePeriodImport = std::uint32_t(__stdcall*)(std::uint32_t period);
// timeSetEvent's callback (LPTIMECALLBACK).
using TimerProcedure = std::uint32_t(__stdcall*)(std::uint32_t id, std::uint32_t message, std::uintptr_t user,
                                                 std::uintptr_t reserved1, std::uintptr_t reserved2);
using TimeSetEventImport = std::uint32_t(__stdcall*)(std::uint32_t delay, std::uint32_t resolution, TimerProcedure proc,
                                                     std::uintptr_t user, std::uint32_t flags);
using TimeKillEventImport = std::uint32_t(__stdcall*)(std::uint32_t id);
using GetMessageAImport = int(__stdcall*)(void* message, void* window, std::uint32_t first, std::uint32_t last);
using MessageCallImport = std::int32_t(__stdcall*)(const void* message);  // TranslateMessage / DispatchMessageA (MSG*)
using RegisterClassExAImport = std::uint16_t(__stdcall*)(const void* windowClass);  // WNDCLASSEXA*
using CreateWindowExAImport = void*(__stdcall*)(std::uint32_t exStyle, const char* className, const char* title,
                                                std::uint32_t style, std::int32_t x, std::int32_t y,
                                                std::int32_t width, std::int32_t height, void* parent, void* menu,
                                                void* instance, void* param);
S3RE_IMPORT(g_importTimeBeginPeriod, 0x65535c, TimePeriodImport);            // _INMM.dll
S3RE_IMPORT(g_importTimeEndPeriod, 0x655360, TimePeriodImport);              // _INMM.dll
S3RE_IMPORT(g_importTimeSetEvent, 0x655364, TimeSetEventImport);             // _INMM.dll
S3RE_IMPORT(g_importTimeKillEvent, 0x655368, TimeKillEventImport);           // _INMM.dll
S3RE_IMPORT(g_importGetMessageA, 0x65533c, GetMessageAImport);               // USER32.dll
S3RE_IMPORT(g_importTranslateMessage, 0x6552e8, MessageCallImport);          // USER32.dll
S3RE_IMPORT(g_importDispatchMessageA, 0x6552e4, MessageCallImport);          // USER32.dll
S3RE_IMPORT(g_importRegisterClassExA, 0x655314, RegisterClassExAImport);     // USER32.dll
S3RE_IMPORT(g_importCreateWindowExA, 0x655340, CreateWindowExAImport);       // USER32.dll
// CSiedlerMainWindow's input members (main_window_input.cpp).
using GetMessagePosImport = std::uint32_t(__stdcall*)();
using ShowCursorImport = std::int32_t(__stdcall*)(std::int32_t show);
using SetCursorImport = void*(__stdcall*)(void* cursor);
using ClientToScreenImport = std::int32_t(__stdcall*)(void* window, void* point);  // POINT*
S3RE_IMPORT(g_importGetMessagePos, 0x6552b0, GetMessagePosImport);    // USER32.dll
S3RE_IMPORT(g_importShowCursor, 0x6552f8, ShowCursorImport);          // USER32.dll
S3RE_IMPORT(g_importSetCursor, 0x6552ac, SetCursorImport);            // USER32.dll
S3RE_IMPORT(g_importClientToScreen, 0x6552bc, ClientToScreenImport);  // USER32.dll
// Menus::priv::CDrawer::PlayVideo (menu_drawer_video.cpp, b3-part6).
using GetClientRectImport = std::int32_t(__stdcall*)(void* window, void* rect);  // RECT*
using MoveWindowImport = std::int32_t(__stdcall*)(void* window, std::int32_t x, std::int32_t y, std::int32_t width,
                                                  std::int32_t height, std::int32_t repaint);
S3RE_IMPORT(g_importGetClientRect, 0x6552cc, GetClientRectImport);    // USER32.dll
S3RE_IMPORT(g_importMoveWindow, 0x6552c8, MoveWindowImport);          // USER32.dll
// CSiedlerMainWindow::OnDisplayChange (main_window_display.cpp, console-r11).
using LoadCursorAImport = void*(__stdcall*)(void* instance, const char* name);
S3RE_IMPORT(g_importLoadCursorA, 0x6552b8, LoadCursorAImport);        // USER32.dll
// The CRT's __mb_cur_max (1 for single-byte code pages; CSiedlerMainWindow::OnChar).
S3RE_GLOBAL(g_mbCurMax, 0x7a5808, std::int32_t);
// The CRT's _pctype: the character-class table (C locale: 0x7a5f8a, so that
// index -1, EOF, works), read by isdigit / isspace / atol (libs-r11).
S3RE_GLOBAL(g_pctype, 0x7a5f80, const std::uint16_t*);
using GetCursorPosImport = std::int32_t(__stdcall*)(void* point);     // POINT*
using ClipCursorImport = std::int32_t(__stdcall*)(const void* rect);  // const RECT* or null
S3RE_IMPORT(g_importGetCursorPos, 0x6552c4, GetCursorPosImport);  // USER32.dll
S3RE_IMPORT(g_importClipCursor, 0x6552c0, ClipCursorImport);      // USER32.dll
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
using GetWindowLongAImport = std::intptr_t(__stdcall*)(void* window, std::int32_t index);
using SetWindowLongAImport = std::intptr_t(__stdcall*)(void* window, std::int32_t index, std::intptr_t value);
S3RE_IMPORT(g_importRegisterClassA, 0x65534c, RegisterClassAImport);      // USER32.dll
S3RE_IMPORT(g_importLoadIconA, 0x65530c, LoadResourceIdImport);          // USER32.dll
// g_importLoadCursorA (0x6552b8) is declared above (console-r11, a const char* name).
S3RE_IMPORT(g_importGetSystemMetrics, 0x655308, GetSystemMetricsImport);  // USER32.dll
S3RE_IMPORT(g_importPostQuitMessage, 0x65531c, PostQuitMessageImport);    // USER32.dll
using MsgWaitForMultipleObjectsImport = std::uint32_t(__stdcall*)(std::uint32_t count, const void* handles,
                                                                  std::int32_t waitAll, std::uint32_t timeout,
                                                                  std::uint32_t wakeMask);
S3RE_IMPORT(g_importMsgWaitForMultipleObjects, 0x6552dc, MsgWaitForMultipleObjectsImport);  // USER32
using WaitForMultipleObjectsImport = std::uint32_t(__stdcall*)(std::uint32_t count, const void* handles,
                                                               std::int32_t waitAll, std::uint32_t timeout);
S3RE_IMPORT(g_importWaitForMultipleObjects, 0x6550c4, WaitForMultipleObjectsImport);  // KERNEL32 (s5)
S3RE_IMPORT(g_importGetWindowLongA, 0x655318, GetWindowLongAImport);      // USER32.dll
S3RE_IMPORT(g_importSetWindowLongA, 0x655338, SetWindowLongAImport);      // USER32.dll
// Where a Win32::CWindow keeps its object pointer in the window's extra
// bytes (the class's own cbWndExtra, set by CWindow::CreateEx), and the
// window being created (attached by the window procedure on its first
// message, then cleared).
S3RE_GLOBAL(g_windowObjectOffset, 0x7e9170, std::int32_t);
S3RE_GLOBAL(g_windowBeingCreated, 0x7e9174, framework::CWindow*);
using GetCurrentThreadImport = void*(__stdcall*)();
S3RE_IMPORT(g_importGetCurrentThread, 0x6551e4, GetCurrentThreadImport);  // KERNEL32.dll
// DirectX::CGameApp::StopThreads runs (its re-entry guard).
S3RE_GLOBAL(g_stoppingThreads, 0x7e8c08, std::uint8_t);
// (end of framework-r11)

// console-r12: the registry names of the configuration (std::strings built
// by static initializers; Dirk\ConsoleInit.cpp).
// The settings key: the base key 0x7a7fc8 + "\General" (initializer 0x40bb40).
S3RE_GLOBAL(g_settingsKeyPath, 0x7a7fb8, msvc6::String);
// The game's registry key, "Software\\BlueByte\\Siedler3\\1.0", in the three
// source files that build key paths from it (static initializers only).
S3RE_GLOBAL(g_settingsBaseKey, 0x7a7fc8, msvc6::String);
S3RE_GLOBAL(g_patchBaseKey, 0x7a7838, msvc6::String);
S3RE_GLOBAL(g_ftpBaseKey, 0x7a91e8, msvc6::String);
// An empty 16-bit text: Dirk::CPlayer::SetType 0x49f360 and AttachNetPlayer
// 0x49f190 reset the setup's 16-bit string +0x28 to it, chat inputs are
// compared with it (0x419065, 0x48d7a0 and the lobby).
S3RE_GLOBAL(g_setupWideText, 0x7a8248, const char16_t[1]);
// The value the serial number is stored in (initializer 0x40bf60; S3.EXE's
// GOG patch renamed it, so that it is never found there).
S3RE_GLOBAL(g_serialValueName, 0x7a7f88, msvc6::String);
// A CLSID key under HKEY_CLASSES_ROOT that keeps the serial's seed and the
// campaign progress (initializer 0x40ca00).
S3RE_GLOBAL(g_clsidKeyPath, 0x7a7d68, msvc6::String);
// "Seed": the serial's keystream seed in that key (initializer 0x40ca50).
S3RE_GLOBAL(g_seedValueName, 0x7a7d58, msvc6::String);
// r20-part4: "S3Qota1.DAT" (static initializer 0x473390, Dirk\Net.cpp), the
// marker file handed to ProtectCD_RunEmbeddedCheck by PromptForCD 0x497040.
S3RE_GLOBAL(g_amazonsCdMarker, 0x7a9808, msvc6::String);
// The random maps' folder name "Random" (static std::string of Dirk/Net.cpp,
// initialized by 0x473da0); CMapSelectDialog::UpdateMapTypeTabs 0x482d00
// copies it into the dialog's folder on the random-map tab (r20-part4).
S3RE_GLOBAL(g_randomMapFolder, 0x7a96a8, msvc6::String);
// The registry value names of the settings (GameConfig::ReadCampaigns
// 0x410370, GameConfig::WriteSettings 0x40f4a0).
S3RE_GLOBAL(g_campaignsValueName, 0x7a7ce8, msvc6::String);        // "Campaigns"
S3RE_GLOBAL(g_campaignsPlusValueName, 0x7a7cd8, msvc6::String);    // "CampaignsPlus"
S3RE_GLOBAL(g_playerNameValueName, 0x7a7f78, msvc6::String);       // "Playername"
S3RE_GLOBAL(g_clanFlagValueName, 0x7a7cb8, msvc6::String);         // "ClanFlag"
S3RE_GLOBAL(g_waitVBlankValueName, 0x7a7f48, msvc6::String);       // "WaitVBlank"
S3RE_GLOBAL(g_resolutionValueName, 0x7a7e48, msvc6::String);       // "Resolution"
S3RE_GLOBAL(g_introValueName, 0x7a7dc8, msvc6::String);            // "Intro"
S3RE_GLOBAL(g_gdiMouseValueName, 0x7a7e58, msvc6::String);         // "GDIMouse"
S3RE_GLOBAL(g_gameZoneSelectionValueName, 0x7a7da8, msvc6::String);  // "GameZoneSelection"
S3RE_GLOBAL(g_firstLogonValueName, 0x7a7d98, msvc6::String);       // "FirstLogon"
S3RE_GLOBAL(g_fontValueName, 0x7a7d88, msvc6::String);             // "Font"
S3RE_GLOBAL(g_fontSizeValueName, 0x7a7d78, msvc6::String);         // "FontSize"
S3RE_GLOBAL(g_bannerIdValueName, 0x7a7d48, msvc6::String);         // "BannerId"
S3RE_GLOBAL(g_bannerSubIdValueName, 0x7a7d38, msvc6::String);      // "BannerSubId"
S3RE_GLOBAL(g_newbieValueName, 0x7a7ca8, msvc6::String);           // "Newbie"
// r20-part1: the other value names GameConfig::ReadSettings 0x40d700 reads.
S3RE_GLOBAL(g_noAlphaValueName, 0x7a7f58, msvc6::String);          // "NoAlpha"
S3RE_GLOBAL(g_noFlipValueName, 0x7a7f68, msvc6::String);           // "NoFlip"
S3RE_GLOBAL(g_systemBackBufferValueName, 0x7a7e68, msvc6::String); // "SystemBackBuffer"
S3RE_GLOBAL(g_fogSpeedValueName, 0x7a7e38, msvc6::String);         // "FogSpeed"
S3RE_GLOBAL(g_scrollModeValueName, 0x7a7e28, msvc6::String);       // "ScrollMode"
S3RE_GLOBAL(g_scrollSpeedValueName, 0x7a7e18, msvc6::String);      // "ScrollSpeed"
S3RE_GLOBAL(g_buildHelpValueName, 0x7a7e08, msvc6::String);        // "BuildHelp"
S3RE_GLOBAL(g_soundFormatValueName, 0x7a7df8, msvc6::String);      // "SoundFormat"
S3RE_GLOBAL(g_cdAudioValueName, 0x7a7de8, msvc6::String);          // "CDAudio"
S3RE_GLOBAL(g_videoFormatValueName, 0x7a7dd8, msvc6::String);      // "VideoFormat"
S3RE_GLOBAL(g_messageLevelValueName, 0x7a7db8, msvc6::String);     // "MessageLevel"
S3RE_GLOBAL(g_missionValueName, 0x7a7d28, msvc6::String);          // "Mission"
S3RE_GLOBAL(g_plusValueName, 0x7a7d18, msvc6::String);             // "Plus"
S3RE_GLOBAL(g_goldValueName, 0x7a7d08, msvc6::String);             // "Gold"
S3RE_GLOBAL(g_tipsAndTricksValueName, 0x7a7cc8, msvc6::String);    // "Tips&Tricks"
S3RE_GLOBAL(g_languageValueName, 0x7a7cf8, msvc6::String);         // "Language"
// The lobby's index server list key: the base key 0x7a7fc8 + "\Index Server"
// (initializer 0x40bca0); its values' names are "host:port" entries.
S3RE_GLOBAL(g_indexServerKeyPath, 0x7a7fa8, msvc6::String);
// The index server used when that key lists none.
S3RE_GLOBAL(g_defaultIndexServer, 0x7a7c98, msvc6::String);  // "siedler3svr.bluebyte.de:3344"
// The key the CD callback window's procedure looks its CCDAudio up with
// (an HWND; the skip-list dictionary 0x7e9180 takes it by address).
S3RE_GLOBAL(g_cdAudioWindowKey, 0x7e91f8, void*);
// The CD audio players by their window: a WCValSkipListDict<HWND, CCDAudio*>
// (watcom/skiplist_base.cpp; CCDAudio::CallbackWindowProc 0x615bd0).
S3RE_GLOBAL(g_cdAudioWindows, 0x7e9180, msvc6::ObjectBytes<watcom::SkipNonTempBase>);
// Static objects' "already constructed / destroyed" bits (bit 0; the
// compiler stubs in msvc6/static_stub_*.cpp): of g_dialogFontHandles, of
// g_cdAudioWindows, and of two statics with empty destructors.
S3RE_GLOBAL(g_dialogFontHandlesDestroyed, 0x7a8040, std::uint8_t);
S3RE_GLOBAL(g_cdAudioWindowsDestroyed, 0x7e9200, std::uint8_t);
S3RE_GLOBAL(g_emptyStaticGuard1, 0x7e9724, std::uint8_t);
S3RE_GLOBAL(g_emptyStaticGuard2, 0x7e9725, std::uint8_t);
// (end of console-r12)
// framework-r12: MSVCIRT's ios::basefield (a static const long: dec | oct |
// hex; the inlined "<< hex" of CStructuredException::Describe).
S3RE_GLOBAL(g_iosBasefield, 0x65da24, std::int32_t);
using MessageBoxAImport = int(__stdcall*)(void* window, const char* text, const char* caption, std::uint32_t type);
S3RE_IMPORT(g_importMessageBoxA, 0x655320, MessageBoxAImport);  // USER32.dll (the error boxes)
using GetSystemTimeImport = void(__stdcall*)(void* systemTime);  // SYSTEMTIME*
S3RE_IMPORT(g_importGetSystemTime, 0x6550d8, GetSystemTimeImport);  // KERNEL32 (WinMain's year check, s5)
// s5: ProtectCD_RunEmbeddedCheck 0x5b2f70 (framework/protect_cd.cpp).
using GetVersionExAImport = int(__stdcall*)(void* info);  // OSVERSIONINFOA*
using GetTempPathAImport = std::uint32_t(__stdcall*)(std::uint32_t size, char* buffer);
using GetTempFileNameAImport = std::uint32_t(__stdcall*)(const char* folder, const char* prefix, std::uint32_t unique,
                                                         char* name);
using FreeLibraryImport = int(__stdcall*)(void* module);
S3RE_IMPORT(g_importGetVersionExA, 0x6551b0, GetVersionExAImport);        // KERNEL32
S3RE_IMPORT(g_importGetTempPathA, 0x6551a8, GetTempPathAImport);          // KERNEL32
S3RE_IMPORT(g_importGetTempFileNameA, 0x6551a4, GetTempFileNameAImport);  // KERNEL32
S3RE_IMPORT(g_importFreeLibrary, 0x655198, FreeLibraryImport);            // KERNEL32
// Set by ProtectCD_RunEmbeddedCheck: 1 on Windows NT (platform id 2).
S3RE_GLOBAL(g_isWindowsNT, 0x7e8bc0, std::uint8_t);
// The copy protection's cookie: -1 until the first check, then (day of the
// week + 1) * 253; returned when the check passes.
S3RE_GLOBAL(g_protectCdCookie, 0x735b1c, std::int32_t);
// The embedded ProtectCD.dll image (0x68000 bytes), its size, and the RVA
// of the export the check calls (_Z8799@8, 0x49c0).
S3RE_GLOBAL(g_protectCdImage, 0x735b58, std::uint8_t[0x68000]);
S3RE_GLOBAL(g_protectCdImageSize, 0x79db58, std::uint32_t);
S3RE_GLOBAL(g_protectCdExportOffset, 0x79db68, std::uint32_t);
// MSVCIRT's cerr (an ostream_withassign; CThread::HandleUnhandledException
// writes the report there when nobody is told).
S3RE_GLOBAL(g_cerr, 0x7e92d0, msvc6::old_ios::OstreamWithassign);
// (end of framework-r12)
// libs-r12: the C runtime's _newmode (set by _set_new_mode; malloc passes it
// to _nh_malloc: non-zero calls the new handler when the heap is full).
S3RE_GLOBAL(g_crtNewMode, 0x7e95cc, std::int32_t);
// r20-part1: MSVCIRT's filebuf::openprot (a static const int, the default
// protection GameConfig::ParseCommandLine 0x410da0 passes to ofstream::open).
S3RE_GLOBAL(g_filebufOpenprot, 0x65da4c, std::int32_t);
// r20-part1: the name of the application mutex CConsoleThread::OnStart
// 0x40b3f0 creates (a static std::string "MutexSiedler3", initializer 0x40b3b0).
S3RE_GLOBAL(g_appMutexName, 0x7a7870, msvc6::String);
// libs-r12: the printf engine's (msvc6/crt_output.cpp). The CRT's floating
// point conversion pointers (set at start-up to _cfltcvt 0x62498c,
// _cropzeros 0x624636, _forcdecpt 0x6245dc) and its "(null)" texts.
using CrtFloatConvertFn = char*(__cdecl*)(double* value, char* buffer, std::int32_t format, std::int32_t precision,
                                         std::int32_t capitalExponent);
using CrtTextFixFn = void(__cdecl*)(char* buffer);
S3RE_GLOBAL(g_crtFloatConvert, 0x7a5d24, CrtFloatConvertFn);
S3RE_GLOBAL(g_crtCropZeros, 0x7a5d28, CrtTextFixFn);
S3RE_GLOBAL(g_crtForceDecimalPoint, 0x7a5d30, CrtTextFixFn);
S3RE_GLOBAL(g_crtNullString, 0x7a5e00, const char*);                // "(null)" 0x65df84
S3RE_GLOBAL(g_crtWideNullString, 0x7a5e04, const char16_t*);  // L"(null)" 0x65df74
// libs-r13: the scanf engine's (msvc6/crt_input.cpp). The CRT's floating
// point assignment pointer (_cfltcvt_tab[2], set at start-up to _fassign
// 0x62469c) and the locale's decimal point character.
using CrtFloatAssignFn = void*(__cdecl*)(std::int32_t isDouble, void* target, char* number);
S3RE_GLOBAL(g_crtFloatAssign, 0x7a5d2c, CrtFloatAssignFn);
S3RE_GLOBAL(g_crtDecimalPoint, 0x7a580c, char);  // '.' in the C locale
// libs-r13: _mbsnbicoll's locale (msvc6/crt_float.cpp): the multi-byte code
// page and its locale id.
S3RE_GLOBAL(g_crtMbCodePage, 0x7e9744, std::uint32_t);
S3RE_GLOBAL(g_crtMbLocaleId, 0x7e9964, std::uint32_t);
// libs-r13: _CxxThrowException (msvc6/crt_support.cpp): RaiseException and
// the exception record it starts from (code 0xe06d7363 "msc", flags
// EXCEPTION_NONCONTINUABLE, three parameters, the first 0x19930520).
using RaiseExceptionImport = void(__stdcall*)(std::uint32_t code, std::uint32_t flags, std::uint32_t count,
                                              const std::uint32_t* arguments);
S3RE_IMPORT(g_importRaiseException, 0x655224, RaiseExceptionImport);  // KERNEL32.dll
struct CxxExceptionRecordTemplate {
    std::uint32_t code;            // +0x00
    std::uint32_t flags;           // +0x04
    std::uint32_t record;          // +0x08
    std::uint32_t address;         // +0x0c
    std::uint32_t parameterCount;  // +0x10
    std::uint32_t parameters[3];   // +0x14 magic, object, throw info
};
static_assert(sizeof(CxxExceptionRecordTemplate) == 32);
S3RE_CONSTANT(g_cxxExceptionTemplate, 0x65db90, const CxxExceptionRecordTemplate);
// --- netdialogs-r17 ---
// Menus::PlayBriefingAudio / StopBriefingAudio's MCI command strings.
using MciSendStringAImport = std::uint32_t(__stdcall*)(const char* command, char* returnString,
                                                       std::uint32_t returnLength, void* callbackWindow);
S3RE_IMPORT(g_importMciSendStringA, 0x655370, MciSendStringAImport);  // from _INMM.dll
// Menus::priv::CDrawer::StopVideo's wait for the window thread.
using SendMessageTimeoutAImport = std::uint32_t(__stdcall*)(void* window, std::uint32_t message, std::uintptr_t wParam,
                                                            std::uintptr_t lParam, std::uint32_t flags,
                                                            std::uint32_t timeout, std::uintptr_t* result);
S3RE_IMPORT(g_importSendMessageTimeoutA, 0x6552d4, SendMessageTimeoutAImport);  // USER32.dll
// CMainMenu::OnHelpButton's viewer start.
using ShellExecuteExAImport = int(__stdcall*)(void* info);
S3RE_IMPORT(g_importShellExecuteExA, 0x6552a4, ShellExecuteExAImport);  // SHELL32.dll

// The command line options of CConsoleThread::ParseCommandLine 0x405e50 (r18-part1).
S3RE_GLOBAL(g_optionNoPatch, 0x7a8019, std::uint8_t);  // "-nopatch": registry patches not run
S3RE_GLOBAL(g_cout, 0x7e9230, msvc6::old_ios::OstreamWithassign);           // MSVCIRT's cout (an ostream_withassign)
// The map type directories of CMapSelectDialog (static strings; r19-part5).
S3RE_GLOBAL(g_mapDirSingle, 0x7a9688, msvc6::String);      // "Single" (map type 1)
S3RE_GLOBAL(g_mapDirMulti, 0x7a9678, msvc6::String);       // "Multi" (2)
S3RE_GLOBAL(g_mapDirUser, 0x7a9668, msvc6::String);        // "User" (3)
S3RE_GLOBAL(g_mapDirSavedMulti, 0x7a9658, msvc6::String);  // "Save\Multi" (4)

// The static string "Tutorial\t1.map" (initialized by 0x473f80; r19-part4).
S3RE_GLOBAL(g_tutorialMapName, 0x7a9648, msvc6::String);
// r19-part1: the value names of the patch entries (std::string globals built
// at startup; CConsoleThread::DeleteDonePatchKeys 0x408f10).
S3RE_GLOBAL(g_patchDoneValueName, 0x7a7788, msvc6::String);   // a dword: 0 until handled
S3RE_GLOBAL(g_patchFileValueName, 0x7a7798, msvc6::String);   // a string: the patch's file
S3RE_GLOBAL(g_patchValue7a7758Name, 0x7a7758, msvc6::String); // a dword (read and dropped)

// r20-part1: GameSettings::RemoteSetup 0x4322e0 compares the map name with "\\" + it.
S3RE_GLOBAL(g_randomMapName, 0x7a8680, msvc6::String);  // "Random" (StaticInit_7a8680 0x4316f0)

// r20-part1: the patch runner 0x407c30 and InstallMissionCDGraphics 0x409270
// (console_patch_runner.cpp, console_mission_cd.cpp). More std::string
// globals built at startup next to the patch value names (StaticInit stubs
// 0x4040c0..0x4042f0), and KERNEL32 imports.
S3RE_GLOBAL(g_convertGfxArgument, 0x7a7708, msvc6::String);  // "gfx" (FileConvert's mode argument)
S3RE_GLOBAL(g_fileConvertExeName, 0x7a7718, msvc6::String);  // "fileconvert.exe"
S3RE_GLOBAL(g_s3ExeName, 0x7a7728, msvc6::String);           // "s3.exe"
S3RE_GLOBAL(g_updateExeName, 0x7a7738, msvc6::String);       // "update.exe"
S3RE_GLOBAL(g_patchConvertValueName, 0x7a7748, msvc6::String);  // "Convert" (a string value of the patch key)
S3RE_GLOBAL(g_patchKeyNameValueName, 0x7a7768, msvc6::String);  // "KeyName" (a string value)
S3RE_GLOBAL(g_patchInPatchValueName, 0x7a7778, msvc6::String);  // "InPatch" (a dword value)
S3RE_GLOBAL(g_patchesKeyPath, 0x7a7808, msvc6::String);  // the registry path of the patch key (+ "\Patches")
// r21-part1: Dirk\MenuNetThread.cpp's own copies (CFTPThread::Main 0x465520
// records a downloaded patch in the registry).
S3RE_GLOBAL(g_ftpPatchesKeyPath, 0x7a91b8, msvc6::String);      // the registry path + "\Patches"
S3RE_GLOBAL(g_ftpPatchIdValueName, 0x7a9158, msvc6::String);    // "PatchId" (a dword value)
S3RE_GLOBAL(g_ftpFileNameValueName, 0x7a9148, msvc6::String);   // "FileName" (a string value)
S3RE_GLOBAL(g_ftpInstalledValueName, 0x7a9138, msvc6::String);  // "Installed" (a dword value)
S3RE_GLOBAL(g_ftpVersionValueName, 0x7a9108, msvc6::String);    // "Version" (a dword value)
using CopyFileAImport = int(__stdcall*)(const char* existing, const char* target, int failIfExists);
using SetFileAttributesAImport = int(__stdcall*)(const char* name, std::uint32_t attributes);
using GetCurrentProcessImport = void*(__stdcall*)();
using DuplicateHandleImport = int(__stdcall*)(void* sourceProcess, void* source, void* targetProcess, void** target,
                                              std::uint32_t access, int inherit, std::uint32_t options);
S3RE_IMPORT(g_importCopyFileA, 0x6550ec, CopyFileAImport);
S3RE_IMPORT(g_importSetFileAttributesA, 0x655094, SetFileAttributesAImport);
S3RE_IMPORT(g_importGetCurrentProcess, 0x655090, GetCurrentProcessImport);
S3RE_IMPORT(g_importDuplicateHandle, 0x65509c, DuplicateHandleImport);
// u1: Win32::CThread::Execute 0x60e2d0's function-local static: the copy of
// the first CStructuredException a thread's body let through (passed to
// HandleUnhandledException; destroyed at exit by the stub 0x60e480), and
// its guard (bit 0: constructed).
S3RE_GLOBAL(g_caughtStructuredGuard, 0x7e8e28, std::uint8_t);
S3RE_GLOBAL(g_caughtStructuredException, 0x7e8e30, msvc6::ObjectBytes<framework::CStructuredException>);

// host (host/game_start.cpp): the C runtime's start-up and exit tables,
// which WinMainCRTStartup 0x621bc6 and doexit 0x61f0b9 walk with _initterm
// 0x61f170 (s3re_host.exe walks them itself).
using CrtInitFn = void(__cdecl*)();
S3RE_GLOBAL(g_crtFpInit, 0x7a5778, CrtInitFn);                 // _FPinit 0x61ef6a
S3RE_GLOBAL(g_crtCInitializers, 0x695974, CrtInitFn[5]);      // __xi_a..__xi_z
S3RE_GLOBAL(g_crtCppInitializers, 0x692000, CrtInitFn[3676]);  // __xc_a..__xc_z
S3RE_GLOBAL(g_crtPreTerminators, 0x69598c, CrtInitFn[2]);     // __xp_a..__xp_z
S3RE_GLOBAL(g_crtTerminators, 0x695998, CrtInitFn[2]);        // __xt_a..__xt_z

// host-ios: the old iostream library's statics (MSVCIRT; msvc6/host_crt_iostream.cpp).
struct CrtCriticalSection {
    std::uint8_t opaque[sizeof(void*) == 4 ? 0x18 : 40];  // a CRITICAL_SECTION
};
S3RE_GLOBAL(g_crtStdout, 0x7a5a70, CrtFile);                 // &_iob[1]
S3RE_GLOBAL(g_coutIostreamInit, 0x7e9228, std::uint8_t);     // cout's Iostream_init object
S3RE_GLOBAL(g_iosStaticLock, 0x7e9288, CrtCriticalSection);  // ios::x_lockc
S3RE_GLOBAL(g_iosStaticLockUsers, 0x7e92c0, std::int32_t);   // ios::fLockcInit
S3RE_GLOBAL(g_cerrIostreamInit, 0x7e92c8, std::uint8_t);     // cerr's Iostream_init object
S3RE_GLOBAL(g_filebufShNone, 0x65da50, std::int32_t);        // filebuf::sh_none (0x800)
S3RE_GLOBAL(g_filebufShRead, 0x65da54, std::int32_t);        // filebuf::sh_read (0xa00)
S3RE_GLOBAL(g_filebufShWrite, 0x65da58, std::int32_t);       // filebuf::sh_write (0xc00)

// host-crt (msvc6/host_crt_float.cpp, host_crt_eh.cpp): the C runtime data
// the host versions of its floating point and exception code read or set.
// _cfltcvt_tab[4] (_positive 0x624684) and [5] (_cldcvt, also _cfltcvt);
// _adjust_fdiv (1 when the Pentium FDIV bug needs the slow divide).
using CrtPositiveFn = std::int32_t(__cdecl*)(const double* value);
S3RE_GLOBAL(g_crtPositive, 0x7a5d34, CrtPositiveFn);
S3RE_GLOBAL(g_crtLongDoubleConvert, 0x7a5d38, CrtFloatConvertFn);
S3RE_GLOBAL(g_crtAdjustFdiv, 0x7e9348, std::int32_t);
// __lc_codepage: the C locale's ANSI code page (__crtCompareStringA).
S3RE_GLOBAL(g_crtCodePage, 0x7e9574, std::uint32_t);
// The 12-byte long doubles of __multtenpow12 0x62e952: 10^1..10^7,
// 10^8..10^56, 10^64..10^448, 10^512..10^3584, 10^4096 (_pow10pos) and the
// same negative powers (_pow10neg).
struct CrtLongDouble12 {
    std::uint8_t bytes[12];
};
S3RE_CONSTANT(g_crtPowersOfTen, 0x7a6ff8, const CrtLongDouble12[29]);
S3RE_CONSTANT(g_crtNegativePowersOfTen, 0x7a7158, const CrtLongDouble12[29]);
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
S3RE_CONSTANT(g_crtDoubleFormat, 0x7a6c90, const CrtFloatFormat);
S3RE_CONSTANT(g_crtFloatFormat, 0x7a6ca8, const CrtFloatFormat);
// _NLG_Destination: the record _NLG_Notify 0x61ef52 fills for debuggers
// (magic 0x19930520, the target, the frame, the code).
S3RE_GLOBAL(g_crtNlgDestination, 0x7a5760, std::uint32_t[4]);

// wip/host-crt: static data of the MSVC 6 C runtime that the host versions
// of its functions (msvc6/host_crt_*.cpp) read and write the way the
// original does: the new handler, the locale state setlocale 0x620001
// sets (read by verified code: _pctype, __mb_cur_max, __decimal_point,
// and by the host's own mbtowc, _isctype, _Strftime ...), the multi-byte
// tables _setmbcp 0x625ed2 fills, and the error-report settings.
using CrtNewHandler = std::int32_t(__cdecl*)(std::uint32_t size);
S3RE_GLOBAL(g_crtNewHandler, 0x7e95d0, CrtNewHandler);  // _pnhHeap (never set by the game)
// __lc_handle: per category (LC_ALL, LC_COLLATE, LC_CTYPE, LC_MONETARY,
// LC_NUMERIC, LC_TIME) the locale's language id, 0 in the C locale.
S3RE_GLOBAL(g_crtLcHandle, 0x7e955c, std::uint32_t[6]);
S3RE_GLOBAL(g_crtLcCollateCodePage, 0x7e9578, std::uint32_t);  // __lc_collate_cp
struct CrtLocaleId {  // LC_ID
    std::uint16_t language;
    std::uint16_t country;
    std::uint16_t codePage;
};
static_assert(sizeof(CrtLocaleId) == 6);
S3RE_GLOBAL(g_crtLcId, 0x7e957c, CrtLocaleId[6]);              // __lc_id
S3RE_GLOBAL(g_crtPwctype, 0x7a5f84, const std::uint16_t*);     // _pwctype
S3RE_GLOBAL(g_crtDecimalPointLength, 0x7a5810, std::int32_t);  // __decimal_point_length
S3RE_GLOBAL(g_crtLcTimeCurrent, 0x7a5978, void*);  // __lc_time_curr (initially the C names 0x7a5980)
S3RE_GLOBAL(g_crtLcTimeC, 0x7a5980, const char* [43]);  // __lc_time_c: the C locale's names
S3RE_GLOBAL(g_crtMbCtype, 0x7e9860, std::uint8_t[257]);     // _mbctype (entry 0 for EOF)
S3RE_GLOBAL(g_crtMbCaseMap, 0x7e9760, std::uint8_t[256]);   // _mbcasemap
S3RE_GLOBAL(g_crtIsMbCodePage, 0x7e975c, std::int32_t);     // __ismbcodepage
S3RE_GLOBAL(g_crtMbUlInfo, 0x7e9750, std::uint32_t[3]);     // __mbulinfo
S3RE_GLOBAL(g_crtAppType, 0x7e93dc, std::int32_t);          // __app_type (0: unknown)
S3RE_GLOBAL(g_crtErrorMode, 0x7a5a34, std::int32_t);        // __error_mode (2: message box)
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
static_assert(sizeof(void*) != 4 || sizeof(CrtLocaleCategory) == 12);
S3RE_GLOBAL(g_crtLcCategories, 0x7a5930, CrtLocaleCategory[6]);
using CrtExitFn = void(__cdecl*)(std::int32_t code);
S3RE_GLOBAL(g_crtExitRoutine, 0x7a5a30, CrtExitFn);  // _aexit_rtn: _exit 0x61f0a8
// &_iob[1] (stdout): libpng's fprintf targets besides stderr; the host
// writes both to today's stdout / stderr.
// The time zone __tzset 0x625744 sets (read by %Z / %z of _Strftime; the
// host fills them from today's _tzset): _tzname (pointers to two 64-byte
// static buffers), _timezone (seconds west of UTC), _daylight, _dstbias.
S3RE_GLOBAL(g_crtTzName, 0x7a6218, char* [2]);
S3RE_GLOBAL(g_crtTimezone, 0x7a618c, std::int32_t);
S3RE_GLOBAL(g_crtDaylight, 0x7a6190, std::int32_t);
S3RE_GLOBAL(g_crtDstBias, 0x7a6194, std::int32_t);
}  // namespace s3re::game

#include "game/framework/game_config_methods.h"

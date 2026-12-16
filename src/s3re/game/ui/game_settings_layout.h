#pragma once

// Layout of the game settings object (g_gameSettings, the global object at
// 0x7a7a18; no RTTI, so the name is ours; Dirk\GameParams.cpp and
// neighbours). It describes the game being started or loaded: the map, the
// seed, the players. GameSettings::NewGame 0x431ab0 and
// GameSettings::LoadSaveGame 0x432b00 fill it; CLogicThread::OnStart and the
// savegame code read it. Only the fields our code uses are named.

#include "game/class_types.h"
#include "game/framework/thread_layout.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "watcom/value_vectors.h"

namespace s3re::game::framework {
struct CPlayer;
}

namespace s3re::game::fileformats {
struct CMapFile;
}

#include <cstddef>
#include <cstdint>

namespace s3re::game::lobby {
struct Group;
}  // namespace s3re::game::lobby

namespace s3re::game {

#pragma pack(push, 1)

// One player's setup (0xcc bytes; the vector at GameSettings +0x58;
// filled by Dirk::CPlayer::Set 0x49f120). Members: constructor 0x49e8f0,
// copy constructor 0x49eaf0, operator= 0x49edf0, destructor 0x49ec80 (it
// owns std::strings at +0x18 and +0xbc, a 16-bit string at +0x28 and a
// Watcom vector at +0x38, which the copy functions don't copy).
struct DirkPlayer {
    s3re::game::framework::CPlayer* net_player;  // +0x00 the network player object (AttachNetPlayer 0x49f190; 0: none)
    std::uint32_t id04;     // +0x04 the second of the "SLOT: Ids: %i %x" (Dirk::CPlayer::LogSlot 0x4a01c0);
                            //       AttachNetPlayer's second argument
    std::uint32_t version;  // +0x08 "Version" in that log line (AttachNetPlayer: a size of the net player's
                            //       data, or 0)
    std::uint8_t is_local;     // +0x0c AttachNetPlayer's fourth argument; probably this computer's player
                               //       (only it sends its setup and records typed keys; was attach_flag)
    std::uint8_t unk00d[3];
    std::uint32_t value10;  // +0x10 saved as a byte in chunk 0x14 (getter 0x49f4d0); the first of the
                            //       "SLOT: Ids": the network id (SetupLocalPlayer passes the lowest free one)
    std::uint32_t party;    // +0x14 Set's third argument (getter 0x49f590)
    msvc6::String text18;   // +0x18 the network player's name (AttachNetPlayer; "NET: Reading name %i %s")
    msvc6::WString wtext28; // +0x28 a 16-bit string, reset to the text at 0x7a8248 by SetType / AttachNetPlayer
    watcom::VectorBase keys;  // +0x38 a WCValOrderedVector<unsigned short> (net_player_setup_chat.cpp reads it)
    std::uint8_t flag54;    // +0x54
    std::uint8_t unk055[3];
    std::uint32_t value58;  // +0x58
    std::uint32_t type;     // +0x5c 0 human, 1 the local player (SetupLocalPlayer), 2 computer, 3 (unknown)
                            //       (Set's first argument; getter 0x49f350; SetType 0x49f360)
    std::uint8_t byte60;    // +0x60 Set's second argument
    std::uint8_t unk061[3];
    std::uint32_t race;     // +0x64 0xff = random (Set's fourth argument; getter GetMemberDword64 0x49f510)
    std::uint8_t race_byte; // +0x68 Set's fifth argument (a byte; getter 0x49f580)
    std::uint8_t unk069[3];
    std::uint32_t race6c;   // +0x6c a copy of the race (Set when -1; SetType / AttachNetPlayer)
    std::uint32_t party70;  // +0x70 a copy of the party (the same); the requested party (-1: none;
                            //       Dirk::CPlayer::RequestParty 0x49f5a0)
    std::uint32_t request74;  // +0x74 the request's stamp (GameSetup_sub_435e90), 0: none
    std::uint32_t ping_count;  // +0x78 pings measured, at most 10 (AddPing 0x49fae0); cleared by SetType /
                               //       AttachNetPlayer
    std::int32_t ping_times[10];  // +0x7c ring of the last ping times in ms (AddPing)
    std::int32_t ping_next;    // +0xa4 next ring slot; cleared by SetType / AttachNetPlayer
    std::uint32_t saved_values[3];  // +0xa8 Set's arguments 6..8; chunk 0x14 +0xc..+0x14 (getter 0x49fed0)
    std::uint32_t colour;  // +0xb4 colour index: LoadMap copies it into g_playerColourIndex (getter 0x49fec0)
    std::uint32_t clan;    // +0xb8 "Clan" in the SLOT log line (0x4a01c0; getter Clan 0x4a01b0)
    msvc6::String textBC;  // +0xbc the text that log line ends with (probably the player's name)

    // The getters the linker folded with other classes' (GetMemberDwordNN,
    // framework/folded_getters.cpp), and the name's, folded with
    // LobbyClient::CGroup::GetText.
    std::uint32_t NetPlayerId() const;     // id04 (0x618250)
    std::uint32_t PlayerId() const;        // value10 (0x49f4d0)
    std::uint32_t Party() const;           // (0x49f590)
    std::uint32_t Type() const;            // (0x49f350)
    std::uint32_t Race() const;            // (0x49f510)
    std::uint8_t RaceLocked() const;      // race_byte, in AL (0x49f580)
    std::uint32_t RequestedParty() const;  // party70 (0x49dec0)
    msvc6::String* Name(msvc6::String* result);  // text18 (0x5db260)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t AddPing(std::uint32_t sent);
    s3re::game::DirkPlayer* Assign(const s3re::game::DirkPlayer* from);
    std::uint32_t AttachNetPlayer(std::uint32_t id, std::uint32_t b, s3re::game::framework::CPlayer* netPlayer, std::uint32_t flag);
    std::uint32_t Byte60();
    s3re::msvc6::WString* ChatLine(s3re::msvc6::WString* result);
    std::uint32_t Clan() const;
    std::uint32_t Colour() const;
    s3re::game::DirkPlayer* Construct();
    s3re::game::DirkPlayer* CopyConstruct(const s3re::game::DirkPlayer* from);
    void Destruct();
    std::uint32_t Equal(const s3re::game::DirkPlayer* other) const;
    std::uint32_t Flag54();
    std::uint32_t LogSlot() const;
    std::uint32_t NetPlayer();
    std::uint32_t PingBars();
    std::uint32_t ReadNetPlayerData();
    std::uint32_t RefreshSlots();
    std::uint32_t RequestParty(std::uint32_t party);
    std::uint32_t RequestedRace();
    std::uint32_t SavedValues(std::uint32_t* a, std::uint32_t* b, std::uint32_t* c);
    s3re::game::DirkPlayer* ScalarDeletingDestructor(std::uint32_t flags);
    std::uint32_t SendSetup();
    std::uint32_t SetFlag54(std::uint32_t flag);
    std::uint32_t SetRace(std::uint32_t race);
    std::uint32_t SetRequestedRace(std::uint32_t race);
    void SetType(std::uint32_t type);
    std::uint32_t SetValue58(std::uint32_t value);
    std::uint32_t TakePlayer(s3re::game::DirkPlayer* other);
    s3re::watcom::VectorBase* TakeTypedKeys(s3re::watcom::VectorBase* result);
    std::uint32_t TypeChatKey(std::uint32_t ch);
    std::uint32_t Value58();
    std::uint8_t IsLocal() const;
    // </generated methods>
};
static_assert(sizeof(DirkPlayer) == 0xcc);
static_assert(offsetof(DirkPlayer, id04) == 0x04);
static_assert(offsetof(DirkPlayer, version) == 0x08);
static_assert(offsetof(DirkPlayer, value10) == 0x10);
static_assert(offsetof(DirkPlayer, is_local) == 0x0c);
static_assert(offsetof(DirkPlayer, text18) == 0x18);
static_assert(offsetof(DirkPlayer, wtext28) == 0x28);
static_assert(offsetof(DirkPlayer, flag54) == 0x54);
static_assert(offsetof(DirkPlayer, race6c) == 0x6c);
static_assert(offsetof(DirkPlayer, ping_count) == 0x78);
static_assert(offsetof(DirkPlayer, ping_times) == 0x7c);
static_assert(offsetof(DirkPlayer, ping_next) == 0xa4);
static_assert(offsetof(DirkPlayer, clan) == 0xb8);
static_assert(offsetof(DirkPlayer, type) == 0x5c);
static_assert(offsetof(DirkPlayer, race) == 0x64);
static_assert(offsetof(DirkPlayer, race_byte) == 0x68);
static_assert(offsetof(DirkPlayer, saved_values) == 0xa8);
static_assert(offsetof(DirkPlayer, colour) == 0xb4);
static_assert(offsetof(DirkPlayer, textBC) == 0xbc);

// Dirk::CTeam (RTTI name; 0x40 bytes): one team of the game setup, in a
// WCValSortedVector<Dirk::CTeam> of the game settings (members in
// game_teams.cpp and game_settings_vectors.cpp).
struct CTeam {
    std::int32_t id;               // +0x00 -1 from the default constructor; the sort key
    std::uint32_t unk04;           // +0x04 (not copied by the copy constructor or operator=)
    watcom::VectorBase player_ids; // +0x08 WCValSortedVector<int> (vtable 0x655a0c), probably the ids of
                                   //       the team's players
    watcom::VectorBase players;    // +0x24 WCValOrderedVector<Dirk::CPlayer> (vtable 0x656b6c; DirkPlayer
                                   //       elements)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t AddPlayerId(std::int32_t id);
    std::uint32_t AddWaitingPlayer(std::uint32_t player);
    std::uint32_t CheckClans(std::uint32_t arg2);
    std::uint32_t FirstClan();
    std::uint32_t FitsPlayerCounts(std::int32_t minHumans, std::int32_t maxHumans, std::int32_t minComputers, std::int32_t maxComputers);
    std::int32_t MissingFreeSlots();
    std::uint32_t PlaceWaitingPlayers();
    // </generated methods>
};
static_assert(sizeof(CTeam) == 0x40);
static_assert(offsetof(CTeam, player_ids) == 0x08);
static_assert(offsetof(CTeam, players) == 0x24);

// The player-setup vector (a Watcom value vector of DirkPlayer, the
// layout of watcom/ptr_vector.h with 0xcc-byte elements). Its element
// access is inlined into GameSettings::PlayerSetup 0x4351e0 and SaveSetup
// 0x433490 (game_settings_players.cpp).
struct PlayerSetupVector {
    std::uint32_t vtable;    // +0x00 slot 1 is called with 0 when an empty vector gets its first element
    std::uint32_t unk04;
    DirkPlayer* data;   // +0x08 the elements (the game's operator new)
    std::uint32_t capacity;  // +0x0c elements allocated
    std::int32_t filled;     // +0x10 elements constructed (signed)
    std::uint32_t length;    // +0x14 elements in use
};
static_assert(sizeof(PlayerSetupVector) == 0x18);

struct GameSettings {
    framework::CCriticalSection lock;  // +0x00: PlayerSetup holds it
    msvc6::String string18;      // +0x18 a std::string handed out by address (GameSettings::String18
                                 //       0x431880) to CNetThread::OnStart / CNetBounceThread; destroyed by
                                 //       ~GameSettings 0x40cf10
    std::uint8_t is_savegame;    // +0x28 1: a savegame is being loaded (LoadSaveGame); selects how
                                 //       SetupLocalPlayer 0x433e50 finds the local player
    std::uint8_t multiplayer;    // +0x29 NewGame arg 1 / LoadSaveGame arg 2 (getter IsMultiplayer 0x4318d0;
                                 //       F12 fast-forward only when 0)
    std::uint8_t option2a;       // +0x2a NewGame arg 2 (0 when a savegame is loaded)
    std::uint8_t by_clan;        // +0x2b NewGame arg 3: SetupLocalPlayer picks the local player's team by
                                 //       clan (FindTeamForClan 0x433a90); 0 when a savegame is loaded
    msvc6::String map_name;      // +0x2c probably the map's name: GameSettings::MapName 0x436a60 returns a copy,
                                 //       CLogicThread::SaveGame writes it into the savegame header
    watcom::VectorBase teams;    // +0x3c WCValSortedVector<Dirk::CTeam> (CTeam elements; length +0x50)
    PlayerSetupVector player_setups;  // +0x58 one record per player; its length (+0x6c) is the player count
                                      //       GameSettings::SaveSetup 0x433490 saves
    std::uint32_t player_setups_grow;  // +0x70 the player vector's growth step (watcom::VectorBase +0x18)
    std::uint32_t start_goods;   // +0x74 NewGame arg 9: 0 the map's own, 1 low, 2 medium, 3 high (re/game_setup.md;
                                 //       getter GameSettings::StartGoods 0x412300)
    std::uint32_t local_player_id;  // +0x78 logged by SaveSetup ("CFG: Saving local player id %i"), chunk 0x1a
    std::uint8_t is_host;        // +0x7c GameSettings::IsHost 0x4318a0; LoadSaveGame sets it to 1
    std::uint8_t unk07d[3];
    std::uint32_t value80;       // +0x80 set by GameSettings::SetValue80 0x435a70 (from CConsoleThread::vf04)
    fileformats::CMapFile* map_file;  // +0x84 the map or savegame being started (a random map: a memory file
                                      //       with chunk 5, re/game_setup.md)
    std::uint16_t seed;          // +0x88 the game's random seed (CGameData::SeedRandom; re/globals.csv)
    std::uint8_t unk08a[2];
    std::uint8_t slot_infos_requested;  // +0x8c set by GameSettings::RequestSlotInfos 0x437060 ("NET:
                                        //       SendSlotInfos requested")
    std::uint8_t unk08d[3];
    watcom::IntVector net_ids;  // +0x90 a vector of ints (watcom::PtrVector code; length +0xa4): the network
                                 //       id of each player slot (LoadSaveGame fills it from chunk 0x14 +4 and
                                 //       logs "NET: Mapping %i to %i")
    std::uint32_t local_net_id;  // +0xac the local player's network id: a savegame's chunk 0x1a +8 (the saved
                                 //       +0x78), -1 before, 0 for a savegame without chunk 0x1a ("CFG:
                                 //       Searching for NetId %i", SetupLocalPlayer)
    std::uint32_t game_guid[4];  // +0xb0 the game's GUID (NewGame; GameSettings::GameGuid 0x437400 copies it,
                                 //       CLogicThread::SaveGameToSlot turns it into text with UuidToStringA)
    std::uint32_t saved_tick;    // +0xc0 a savegame's tick (chunk 0x1a +0x1c, "CFG: Counter %i")
    std::uint16_t saved_seed;    // +0xc4 a savegame's RNG word (chunk 0x1a +0x20)
    std::uint8_t unk0c6[2];
    std::uint32_t valueC8;       // +0xc8 read by CNetThread::OnStart and CNetSession; chunk 0x1b
    std::uint8_t randomRaceAmazons;  // +0xcc whether random races include the Amazons (random.cpp)
    std::uint8_t goods_objective;    // +0xcd the "NGO" goods objective is on (re/game_setup.md); chunk 0x1e
    std::uint8_t unk0ce[2];
    std::uint32_t ngo_timeout;       // +0xd0 the new game objectives' time in minutes (GameSettings::NgoTimeout
                                     //       0x437470; CGameData::ChooseNewGameObjectives logs it)

    // The number of player setups (+0x6c), by a getter folded with
    // Dirk::CPlayer::RequestedRace (0x49f540).
    std::uint32_t PlayerCount();

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t AddNetPlayer(std::uintptr_t player, std::uint32_t netId);
    std::uint32_t AttachNetPlayerToSlot(std::uintptr_t player);
    std::uint8_t ByClan() const;
    std::uint32_t ClearSlotInfosRequested();
    std::uint32_t ComputerPlayerCount();
    void DeleteMapFile();
    std::uint32_t DestroyPlayer(std::uint32_t id, std::uint32_t flag);
    void Destruct();
    std::uint32_t FindTeamForClan(std::uint32_t clan);
    std::uint32_t FirstSetupHasParty();
    void* GameGuid(std::uint32_t* out);
    std::uint16_t GetRandomSeed() const;
    std::uint8_t GoodsObjective() const;
    std::uint32_t HasPlayerId(std::uint32_t id);
    std::uint32_t HumanPlayerCount();
    std::uint32_t IsHost();
    std::uint32_t IsMultiplayer();
    std::uint8_t IsSavegame() const;
    std::uint32_t LoadSaveGame(const s3re::msvc6::String* path, std::uint32_t multiplayer);
    std::uint32_t LocalNetId();
    std::uint32_t LocalPlayerId();
    std::uint32_t LowestFreeNetId();
    s3re::msvc6::String* MapName(s3re::msvc6::String* result) const;
    std::uint32_t NetIdOfPlayer(std::uint32_t id);
    std::uint32_t NextRequestStamp();
    std::uint32_t NgoTimeout() const;
    std::uint8_t Option2A() const;
    s3re::game::DirkPlayer* PlayerSetup(std::int32_t index);
    s3re::game::DirkPlayer* PlayerSetupById(std::uint32_t id);
    void RandomMapParams(std::uint32_t* mapSize, std::uint32_t* field0c, std::uint32_t* symmetry, std::uint32_t* mapSeed, std::uint32_t* settingsSeed) const;
    std::uint32_t RandomMapSize() const;
    std::uint32_t RandomMapSymmetry() const;
    std::uint8_t RandomRaceAmazons() const;
    std::uint32_t RemoteSetup(std::uint32_t playerCount, std::uint32_t option2a, std::uint32_t byClan, const s3re::msvc6::String* mapName, std::uint32_t checksum, std::uint32_t startGoods, std::uint32_t seed, std::uint32_t mapSize, std::uint32_t field0c, std::uint32_t symmetry, std::uint32_t mapSeed, std::uint32_t savegame, const std::uint32_t* guid, std::uint32_t counter, std::uint32_t savedSeed, std::uint32_t valueC8, std::uint32_t amazons, std::uint32_t goodsObjective, std::uint32_t ngoTimeout);
    void RequestSlotInfos();
    void Reset();
    std::uint32_t ResolveTeamRequests();
    void SaveSetup(s3re::game::fileformats::CMapFile* file, std::uint32_t tick, std::uint32_t seed);
    std::uint32_t SavedTickAndSeed(std::uint32_t tick, std::uint32_t seed);
    void SetPlayerType(std::int32_t index, std::uint32_t type);
    void SetValue80(std::uint32_t value);
    std::uint32_t SetupLocalPlayer(std::uint32_t netPlayer, std::uint32_t clan);
    s3re::watcom::VectorBase* SortedPlayerIdsOfType1(s3re::watcom::VectorBase* result);
    std::uint32_t StartGoods() const;
    s3re::msvc6::String* String18();
    std::uint32_t TeamCount();
    std::uint32_t TeamLayoutKind();
    std::uint32_t UpdatePlayerFromNet(std::uint32_t id);
    std::uint32_t ValueC8();
    std::uint32_t GetMapFile() const;
    std::uint8_t AreSlotInfosRequested() const;
    // </generated methods>
};
static_assert(offsetof(GameSettings, is_savegame) == 0x28);
static_assert(offsetof(GameSettings, by_clan) == 0x2b);
static_assert(offsetof(GameSettings, map_name) == 0x2c);
static_assert(offsetof(GameSettings, teams) == 0x3c);
static_assert(offsetof(GameSettings, player_setups_grow) == 0x70);
static_assert(offsetof(GameSettings, is_host) == 0x7c);
static_assert(offsetof(GameSettings, net_ids) == 0x90);
static_assert(offsetof(GameSettings, local_net_id) == 0xac);
static_assert(offsetof(GameSettings, saved_tick) == 0xc0);
static_assert(offsetof(GameSettings, saved_seed) == 0xc4);
static_assert(offsetof(GameSettings, player_setups) == 0x58);
static_assert(offsetof(GameSettings, player_setups) + offsetof(PlayerSetupVector, length) == 0x6c);
static_assert(offsetof(GameSettings, start_goods) == 0x74);
static_assert(offsetof(GameSettings, local_player_id) == 0x78);
static_assert(offsetof(GameSettings, map_file) == 0x84);
static_assert(offsetof(GameSettings, string18) == 0x18);
static_assert(offsetof(GameSettings, value80) == 0x80);
static_assert(offsetof(GameSettings, slot_infos_requested) == 0x8c);
static_assert(offsetof(GameSettings, seed) == 0x88);
static_assert(offsetof(GameSettings, game_guid) == 0xb0);
static_assert(offsetof(GameSettings, valueC8) == 0xc8);
static_assert(offsetof(GameSettings, randomRaceAmazons) == 0xcc);
static_assert(offsetof(GameSettings, goods_objective) == 0xcd);
static_assert(offsetof(GameSettings, ngo_timeout) == 0xd0);

// The slot message's data as the caller copies it onto the stack: the
// by-value argument of GameSettings_ApplySlotInfo 0x437080
// (ui/game_settings_slot_info.cpp; called from net/net_session_sync_players.cpp).
struct SlotInfo {
    std::uint32_t netId;    // +0x00 AttachNetPlayer's second argument
    std::uint8_t id;        // +0x04 the player id (AttachNetPlayer's first; the local player id)
    std::uint8_t slot;      // +0x05 the player setup's index
    std::uint8_t party;     // +0x06 the team
    std::uint8_t type;      // +0x07 Set's type
    std::uint8_t race;      // +0x08
    std::uint8_t byte09;    // +0x09 Set's fifth argument is the dword at +0x09 (this byte and the next three)
    std::uint8_t colour;    // +0x0a
    std::uint8_t unk0b;
    std::uint32_t a;        // +0x0c Set's arguments 6..8
    std::uint32_t b;        // +0x10
    std::uint32_t c;        // +0x14
};
static_assert(sizeof(SlotInfo) == 24);
static_assert(offsetof(SlotInfo, slot) == 5 && offsetof(SlotInfo, colour) == 0xa && offsetof(SlotInfo, a) == 0xc);

#pragma pack(pop)

}  // namespace s3re::game

#include "game/ui/game_settings_methods.h"
#include "game/ui/dirk_player_methods.h"

namespace s3re::game {

// framework/folded_getters.cpp, net/lobby_group.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);
std::uint32_t __fastcall GetMemberDword10(void* self, void*);
std::uint32_t __fastcall GetMemberDword14(void* self, void*);
std::uint32_t __fastcall GetMemberDword5C(void* self, void*);
std::uint32_t __fastcall GetMemberDword64(void* self, void*);
std::uint8_t __fastcall GetMemberByte68(void* self, void*);
std::uint32_t __fastcall GetMemberDword70(void* self, void*);
std::uint32_t __fastcall LobbyClient_CGroup_GetText(lobby::Group* self, void*, std::uint32_t result);

inline std::uint32_t DirkPlayer::NetPlayerId() const { return S3RE_CALL(0x00618250, Folded_GetMember4)(const_cast<DirkPlayer*>(this), nullptr); }
inline std::uint32_t DirkPlayer::PlayerId() const { return S3RE_CALL(0x0049f4d0, GetMemberDword10)(const_cast<DirkPlayer*>(this), nullptr); }
inline std::uint32_t DirkPlayer::Party() const { return S3RE_CALL(0x0049f590, GetMemberDword14)(const_cast<DirkPlayer*>(this), nullptr); }
inline std::uint32_t DirkPlayer::Type() const { return S3RE_CALL(0x0049f350, GetMemberDword5C)(const_cast<DirkPlayer*>(this), nullptr); }
inline std::uint32_t DirkPlayer::Race() const { return S3RE_CALL(0x0049f510, GetMemberDword64)(const_cast<DirkPlayer*>(this), nullptr); }
inline std::uint8_t DirkPlayer::RaceLocked() const { return S3RE_CALL(0x0049f580, GetMemberByte68)(const_cast<DirkPlayer*>(this), nullptr); }
inline std::uint32_t DirkPlayer::RequestedParty() const { return S3RE_CALL(0x0049dec0, GetMemberDword70)(const_cast<DirkPlayer*>(this), nullptr); }
inline msvc6::String* DirkPlayer::Name(msvc6::String* result) {
    return reinterpret_cast<msvc6::String*>(static_cast<std::uintptr_t>(
        S3RE_CALL(0x005db260, LobbyClient_CGroup_GetText)(
            reinterpret_cast<lobby::Group*>(this), nullptr,
            static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(result)))));
}
inline std::uint32_t GameSettings::PlayerCount() { return reinterpret_cast<DirkPlayer*>(this)->RequestedRace(); }

}  // namespace s3re::game

#include "game/ui/team_methods.h"

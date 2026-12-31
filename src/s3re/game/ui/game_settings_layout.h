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
#include "watcom/value_vector.h"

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

// One player's setup (0xcc bytes; the vector at GameSettings +0x58;
// filled by Dirk::CPlayer::Set 0x49f120). Members: constructor 0x49e8f0,
// copy constructor 0x49eaf0, operator= 0x49edf0, destructor 0x49ec80 (it
// owns std::strings at +0x18 and +0xbc, a 16-bit string at +0x28 and a
// Watcom vector at +0x38, which the copy functions don't copy).
struct DirkPlayer {
    static constexpr std::uint32_t kUnset = 0xffffffffu;
    static constexpr std::uint32_t kRandomRace = 0xff;

    DirkPlayer() = default;                                   // 0x49e8f0: an empty setup
    explicit DirkPlayer(std::uint32_t id) : value10(id) {}    // 0x49e9f0
    DirkPlayer(const DirkPlayer& from) { CopyFields(from); }  // 0x49eaf0; the typed keys aren't copied
    DirkPlayer& operator=(const DirkPlayer& from);            // 0x49edf0; the same

    // +0x00 the network player object (AttachNetPlayer 0x49f190; 0: none)
    s3re::game::framework::CPlayer* net_player = nullptr;
    std::uint32_t id04 = 0;          // +0x04 the second of the "SLOT: Ids: %i %x" (Dirk::CPlayer::LogSlot 0x4a01c0);
                                     //       AttachNetPlayer's second argument
    std::uint32_t version = 0;       // +0x08 "Version" in that log line (AttachNetPlayer: a size of the net player's
                                     //       data, or 0)
    std::uint8_t is_local = 0;       // +0x0c AttachNetPlayer's fourth argument; probably this computer's player
                                     //       (only it sends its setup and records typed keys; was attach_flag)
    std::uint32_t value10 = kUnset;  // +0x10 saved as a byte in chunk 0x14 (getter 0x49f4d0); the first of the
                                     //       "SLOT: Ids": the network id (SetupLocalPlayer passes the lowest free one)
    std::uint32_t party = kUnset;    // +0x14 Set's third argument (getter 0x49f590)
    msvc6::String text18;            // +0x18 the network player's name (AttachNetPlayer; "NET: Reading name %i %s")
    msvc6::WString wtext28;  // +0x28 a 16-bit string, reset to the text at 0x7a8248 by SetType / AttachNetPlayer
    watcom::WCValOrderedVector<unsigned short> keys;  // +0x38 the keys typed since they were last sent
    std::uint8_t flag54 = 0;                          // +0x54
    std::uint32_t value58 = 0;                        // +0x58
    std::uint32_t type = 0;   // +0x5c 0 human, 1 the local player (SetupLocalPlayer), 2 computer, 3 (unknown)
                              //       (Set's first argument; getter 0x49f350; SetType 0x49f360)
    std::uint8_t byte60 = 0;  // +0x60 Set's second argument
    // +0x64 0xff = random (Set's fourth argument; getter GetMemberDword64 0x49f510)
    std::uint32_t race = kRandomRace;
    std::uint8_t race_byte = 0;        // +0x68 Set's fifth argument (a byte; getter 0x49f580)
    std::uint32_t race6c = kUnset;     // +0x6c a copy of the race (Set when -1; SetType / AttachNetPlayer)
    std::uint32_t party70 = kUnset;    // +0x70 a copy of the party (the same); the requested party (-1: none;
                                       //       Dirk::CPlayer::RequestParty 0x49f5a0)
    std::uint32_t request74 = 0;       // +0x74 the request's stamp (GameSetup_sub_435e90), 0: none
    std::uint32_t ping_count = 0;      // +0x78 pings measured, at most 10 (AddPing 0x49fae0); cleared by SetType /
                                       //       AttachNetPlayer
    std::int32_t ping_times[10] = {};  // +0x7c ring of the last ping times in ms (AddPing)
    std::int32_t ping_next = 0;        // +0xa4 next ring slot; cleared by SetType / AttachNetPlayer
    // +0xa8 Set's arguments 6..8; chunk 0x14 +0xc..+0x14 (getter 0x49fed0)
    std::uint32_t saved_values[3] = {kUnset, kUnset, kUnset};
    // +0xb4 colour index: LoadMap copies it into g_playerColourIndex (getter 0x49fec0)
    std::uint32_t colour = kUnset;
    std::uint32_t clan = 0;  // +0xb8 "Clan" in the SLOT log line (0x4a01c0; getter Clan 0x4a01b0)
    msvc6::String textBC;    // +0xbc the text that log line ends with (probably the player's name)

    bool operator==(const DirkPlayer& other) const { return value10 == other.value10; }

    // The getters the linker folded with other classes' (GetMemberDwordNN,
    // framework/folded_getters.cpp), and the name's, folded with
    // LobbyClient::CGroup::GetText.
    std::uint32_t NetPlayerId() const;                 // id04 (0x618250)
    std::uint32_t PlayerId() const;                    // value10 (0x49f4d0)
    std::uint32_t Party() const;                       // (0x49f590)
    std::uint32_t Type() const;                        // (0x49f350)
    std::uint32_t Race() const;                        // (0x49f510)
    std::uint8_t RaceLocked() const;                   // race_byte, in AL (0x49f580)
    std::uint32_t RequestedParty() const;              // party70 (0x49dec0)
    msvc6::String* Name(msvc6::String* result) const;  // text18 (0x5db260)

    void AddPing(std::uint32_t sent);
    void AttachNetPlayer(std::uint32_t id, std::uint32_t b, framework::CPlayer* netPlayer, std::uint32_t flag);
    std::uint32_t Byte60();
    msvc6::WString* ChatLine(msvc6::WString* result);
    std::uint32_t Colour() const;
    std::uint32_t Flag54();
    std::uint32_t LogSlot() const;
    framework::CPlayer* NetPlayer();
    std::uint32_t PingBars();
    void ReadNetPlayerData();
    void RefreshSlots();
    void RequestParty(std::uint32_t party);
    std::uint32_t RequestedRace();
    std::uint32_t SavedValues(std::uint32_t* a, std::uint32_t* b, std::uint32_t* c);
    void SendSetup();
    void Set(std::uint32_t newType, std::uint32_t newByte60, std::uint32_t newParty, std::uint32_t newRace,
             std::uint32_t newRaceByte, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t newColour);
    void SetFlag54(std::uint32_t flag);
    void SetRace(std::uint32_t race);
    void SetRequestedRace(std::uint32_t race);
    void SetType(std::uint32_t type);
    void SetValue58(std::uint32_t value);
    void TakePlayer(DirkPlayer* other);
    watcom::WCValOrderedVector<unsigned short> TakeTypedKeys();
    void TypeChatKey(std::uint32_t ch);
    std::uint32_t Value58();

    // <generated methods: python tools/class_methods.py gen>
    std::uint8_t IsLocal() const;
    std::uint32_t GetRequestStamp() const;
    // </generated methods>

private:
    void CopyFields(const DirkPlayer& from);
};

// The player setups of the game settings (their element access is inlined into
// GameSettings::PlayerSetup 0x4351e0 and SaveSetup 0x433490,
// game_settings_players.cpp) and a team's waiting players.
using PlayerSetupVector = watcom::WCValOrderedVector<DirkPlayer>;

// Dirk::CTeam (RTTI name; 0x40 bytes): one team of the game setup, in a
// WCValSortedVector<Dirk::CTeam> of the game settings (members in
// game_teams.cpp and game_settings_vectors.cpp).
struct CTeam {
    explicit CTeam(std::int32_t teamId = -1) : id(teamId) {}  // 0x4a0200, 0x4a02d0

    std::int32_t id;                            // +0x00 the sort key
    watcom::WCValSortedVector<int> player_ids;  // +0x08 the numbers of the team's player setups
    PlayerSetupVector players;                  // +0x24 the players waiting for a slot (AddWaitingPlayer)

    bool operator==(const CTeam& other) const { return id == other.id; }
    bool operator<(const CTeam& other) const { return id < other.id; }

    void AddPlayerId(std::int32_t player);
    void AddWaitingPlayer(const DirkPlayer* player);
    std::uint32_t FirstClan();
    bool FitsPlayerCounts(std::int32_t minHumans, std::int32_t maxHumans, std::int32_t minComputers,
                          std::int32_t maxComputers);
    std::int32_t MissingFreeSlots();
    void PlaceWaitingPlayers();

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};
static_assert(offsetof(CTeam, player_ids) == 0x08);

using TeamVector = watcom::WCValSortedVector<CTeam>;  // sorted by id

struct GameSettings {
    GameSettings();  // 0x431780 (the destructor: 0x40cf10)

    framework::CCriticalSection lock;  // +0x00: PlayerSetup holds it
    msvc6::String string18;            // +0x18 a std::string handed out by address (GameSettings::String18
                                       //       0x431880) to CNetThread::OnStart / CNetBounceThread; destroyed by
                                       //       ~GameSettings 0x40cf10
    std::uint8_t is_savegame = 0;      // +0x28 1: a savegame is being loaded (LoadSaveGame); selects how
                                       //       SetupLocalPlayer 0x433e50 finds the local player
    std::uint8_t multiplayer = 0;      // +0x29 NewGame arg 1 / LoadSaveGame arg 2 (getter IsMultiplayer 0x4318d0;
                                       //       F12 fast-forward only when 0)
    std::uint8_t option2a = 0;         // +0x2a NewGame arg 2 (0 when a savegame is loaded)
    std::uint8_t by_clan = 0;          // +0x2b NewGame arg 3: SetupLocalPlayer picks the local player's team by
                                       //       clan (FindTeamForClan 0x433a90); 0 when a savegame is loaded
    msvc6::String map_name;            // +0x2c probably the map's name: GameSettings::MapName 0x436a60 returns a copy,
                                       //       CLogicThread::SaveGame writes it into the savegame header
    TeamVector teams;                  // +0x3c the teams (length +0x50)
    PlayerSetupVector player_setups;   // +0x58 one record per player; its length (+0x6c) is the player count
                                       //       GameSettings::SaveSetup 0x433490 saves
    // +0x74 NewGame arg 9: 0 the map's own, 1 low, 2 medium, 3 high (re/game_setup.md;
    std::uint32_t start_goods = 0;
    //       getter GameSettings::StartGoods 0x412300)
    std::uint32_t local_player_id = 0;  // +0x78 logged by SaveSetup ("CFG: Saving local player id %i"), chunk 0x1a
    std::uint8_t is_host = 0;           // +0x7c GameSettings::IsHost 0x4318a0; LoadSaveGame sets it to 1
    // +0x80 set by GameSettings::SetValue80 0x435a70 (from CConsoleThread::vf04)
    net::NetSession* value80 = nullptr;
    // +0x84 the map or savegame being started (a random map: a memory file
    fileformats::CMapFile* map_file = nullptr;
    //       with chunk 5, re/game_setup.md)
    std::uint16_t seed = 0;                   // +0x88 the game's random seed (CGameData::SeedRandom; re/globals.csv)
    std::uint8_t slot_infos_requested = 0;    // +0x8c set by GameSettings::RequestSlotInfos 0x437060 ("NET:
                                              //       SendSlotInfos requested")
    watcom::WCValOrderedVector<int> net_ids;  // +0x90 (length +0xa4): the network
    //       id of each player slot (LoadSaveGame fills it from chunk 0x14 +4 and
    //       logs "NET: Mapping %i to %i")
    std::uint32_t local_net_id = 0;      // +0xac the local player's network id: a savegame's chunk 0x1a +8 (the saved
                                         //       +0x78), -1 before, 0 for a savegame without chunk 0x1a ("CFG:
                                         //       Searching for NetId %i", SetupLocalPlayer)
    std::uint32_t game_guid[4] = {};     // +0xb0 the game's GUID (NewGame; GameSettings::GameGuid 0x437400 copies it,
                                         //       CLogicThread::SaveGameToSlot turns it into text with UuidToStringA)
    std::uint32_t saved_tick = 0;        // +0xc0 a savegame's tick (chunk 0x1a +0x1c, "CFG: Counter %i")
    std::uint16_t saved_seed = 0;        // +0xc4 a savegame's RNG word (chunk 0x1a +0x20)
    std::uint32_t valueC8 = 0;           // +0xc8 read by CNetThread::OnStart and CNetSession; chunk 0x1b
    std::uint8_t randomRaceAmazons = 0;  // +0xcc whether random races include the Amazons (random.cpp)
    std::uint8_t goods_objective = 0;    // +0xcd the "NGO" goods objective is on (re/game_setup.md); chunk 0x1e
    std::uint32_t ngo_timeout = 0;       // +0xd0 the new game objectives' time in minutes (GameSettings::NgoTimeout
                                         //       0x437470; CGameData::ChooseNewGameObjectives logs it)

    // The number of player setups (+0x6c), by a getter folded with
    // Dirk::CPlayer::RequestedRace (0x49f540).
    std::uint32_t PlayerCount();

    std::uint8_t ByClan() const;
    void ClearSlotInfosRequested();
    std::uint32_t ComputerPlayerCount();
    void DeleteMapFile();
    void DestroyPlayer(std::uint32_t id, std::uint32_t flag);
    std::uint32_t FindTeamForClan(std::uint32_t clan);
    std::uint32_t FirstSetupHasParty();
    void* GameGuid(std::uint32_t* out);
    std::uint16_t GetRandomSeed() const;
    std::uint8_t GoodsObjective() const;
    std::uint32_t HasPlayerId(std::uint32_t id);
    std::uint32_t HumanPlayerCount();
    std::uint8_t IsSavegame() const;
    std::uint32_t LocalNetId();
    std::uint32_t LocalPlayerId();
    std::uint32_t LowestFreeNetId();
    msvc6::String* MapName(msvc6::String* result) const;
    std::uint32_t NextRequestStamp();
    std::uint32_t NgoTimeout() const;
    std::uint8_t Option2A() const;
    DirkPlayer* PlayerSetup(std::int32_t index);
    DirkPlayer* PlayerSetupById(std::uint32_t id);
    void RandomMapParams(std::uint32_t* mapSize, std::uint32_t* field0c, std::uint32_t* symmetry,
                         std::uint32_t* mapSeed, std::uint32_t* settingsSeed) const;
    std::uint32_t RandomMapSize() const;
    std::uint32_t RandomMapSymmetry() const;
    std::uint8_t RandomRaceAmazons() const;
    std::uint8_t RemoteSetup(std::uint32_t playerCount, std::uint32_t option2a, std::uint32_t byClan,
                             const msvc6::String* mapName, std::uint32_t checksum, std::uint32_t startGoods,
                             std::uint32_t seed, std::uint32_t mapSize, std::uint32_t field0c, std::uint32_t symmetry,
                             std::uint32_t mapSeed, std::uint32_t savegame, const std::uint32_t* guid,
                             std::uint32_t counter, std::uint32_t savedSeed, std::uint32_t valueC8,
                             std::uint32_t amazons, std::uint32_t goodsObjective, std::uint32_t ngoTimeout);
    void RequestSlotInfos();
    void Reset();
    void ResolveTeamRequests();
    void SaveSetup(fileformats::CMapFile* file, std::uint32_t tick, std::uint32_t seed);
    void SavedTickAndSeed(std::uint32_t* tick, std::uint16_t* seed);
    void SetPlayerType(std::int32_t index, std::uint32_t type);
    void SetValue80(net::NetSession* value);
    void SetupLocalPlayer(framework::CPlayer* netPlayer, std::uint32_t clan);
    std::int32_t SetupIndexOf(std::uint32_t id);  // the setup with this network id, -1: none
    watcom::WCValSortedVector<int> SortedPlayerIdsOfType1();
    CTeam* TeamAt(std::int32_t index);
    std::uint32_t StartGoods() const;
    msvc6::String* String18();
    std::uint32_t TeamCount();
    std::uint32_t TeamLayoutKind();
    void UpdatePlayerFromNet(std::uint32_t id);
    std::uint32_t ValueC8();

    std::uint32_t IsHost();
    std::uint32_t IsMultiplayer();
    std::uint32_t LoadSaveGame(const msvc6::String* path, std::uint32_t multiplayer);
    void NewGame(std::uint32_t multiplayer, std::uint32_t option2a, std::uint32_t byClan,
                 watcom::VectorBase* playersPerParty, watcom::VectorBase* computersPerParty,
                 fileformats::CMapFile* mapFile, const msvc6::String* mapName, std::int32_t setupIndex,
                 std::uint32_t startGoods, std::uint32_t valueC8, std::uint32_t randomRaceAmazons,
                 std::uint32_t goodsObjective, std::uint32_t ngoTimeout);

    std::uint8_t AddNetPlayer(framework::CPlayer* player, std::uint32_t netId);
    void AttachNetPlayerToSlot(framework::CPlayer* player);
    std::uint32_t NetIdOfPlayer(std::uint32_t id);

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::fileformats::CMapFile* GetMapFile() const;
    std::uint8_t AreSlotInfosRequested() const;
    // </generated methods>
};

// The slot message's data as the caller copies it onto the stack: the
// by-value argument of GameSettings_ApplySlotInfo 0x437080
// (ui/game_settings_slot_info.cpp; called from net/net_session_sync_players.cpp).
struct SlotInfo {
    std::uint32_t netId;  // +0x00 AttachNetPlayer's second argument
    std::uint8_t id;      // +0x04 the player id (AttachNetPlayer's first; the local player id)
    std::uint8_t slot;    // +0x05 the player setup's index
    std::uint8_t party;   // +0x06 the team
    std::uint8_t type;    // +0x07 Set's type
    std::uint8_t race;    // +0x08
    std::uint8_t byte09;  // +0x09 Set's fifth argument is the dword at +0x09 (this byte and the next three)
    std::uint8_t colour;  // +0x0a
    std::uint8_t unk0b;
    std::uint32_t a;  // +0x0c Set's arguments 6..8
    std::uint32_t b;  // +0x10
    std::uint32_t c;  // +0x14
};
static_assert(sizeof(SlotInfo) == 24);
static_assert(offsetof(SlotInfo, slot) == 5 && offsetof(SlotInfo, colour) == 0xa && offsetof(SlotInfo, a) == 0xc);

}  // namespace s3re::game

#include "game/ui/game_settings_methods.h"

namespace s3re::game {}  // namespace s3re::game

#include "game/ui/dirk_player_methods.h"

namespace s3re::game {

// framework/folded_getters.cpp, net/lobby_group.cpp
std::uint32_t DirkPlayer_NetPlayerId(const DirkPlayer* self);  // the folded 0x618250
std::uint32_t GetMemberDword10(const DirkPlayer* self);
std::uint32_t GetMemberDword14(const DirkPlayer* self);
std::uint32_t GetMemberDword5C(const DirkPlayer* self);
std::uint32_t GetMemberDword64(const DirkPlayer* self);
std::uint8_t GetMemberByte68(const DirkPlayer* self);
std::uint32_t GetMemberDword70(const DirkPlayer* self);
msvc6::String* DirkPlayer_GetName(const DirkPlayer* self, msvc6::String* result);  // the folded 0x5db260

inline std::uint32_t DirkPlayer::NetPlayerId() const { return DirkPlayer_NetPlayerId(this); }
inline std::uint32_t DirkPlayer::PlayerId() const { return GetMemberDword10(this); }
inline std::uint32_t DirkPlayer::Party() const { return GetMemberDword14(this); }
inline std::uint32_t DirkPlayer::Type() const { return GetMemberDword5C(this); }
inline std::uint32_t DirkPlayer::Race() const { return GetMemberDword64(this); }
inline std::uint8_t DirkPlayer::RaceLocked() const { return GetMemberByte68(this); }
inline std::uint32_t DirkPlayer::RequestedParty() const { return GetMemberDword70(this); }
inline msvc6::String* DirkPlayer::Name(msvc6::String* result) const { return DirkPlayer_GetName(this, result); }
inline std::uint32_t GameSettings::PlayerCount() { return player_setups.length; }

}  // namespace s3re::game

#include "game/ui/team_methods.h"

#pragma once

// The game settings (g_gameSettings; the name is ours): the game being started or loaded, its map, seed and players.
// GameSettings::NewGame and LoadSaveGame fill them; CLogicThread::OnStart and the savegame code read them. Only the
// fields our code uses are named.

#include "containers/vector.h"
#include "game/class_types.h"
#include "game/framework/thread_layout.h"
#include "game/fileformats/map_file.h"

namespace s3re::game::framework {
struct CPlayer;
}

namespace s3re::game::fileformats {
struct CMapFile;
}

#include <cstddef>
#include <cstdint>
#include <string>
#include <memory>

namespace s3re::game::lobby {
struct Group;
}  // namespace s3re::game::lobby

namespace s3re::game {

// One player's setup (filled by DirkPlayer::Set). The copy functions don't copy the vector at +0x38.
struct DirkPlayer {
    static constexpr std::uint32_t kUnset = 0xffffffffu;
    static constexpr std::uint32_t kRandomRace = 0xff;

    DirkPlayer() = default;                                   // 0x49e8f0: an empty setup
    explicit DirkPlayer(std::uint32_t id) : player_id(id) {}  // 0x49e9f0
    DirkPlayer(const DirkPlayer& from) { CopyFields(from); }  // 0x49eaf0; the typed keys aren't copied
    DirkPlayer& operator=(const DirkPlayer& from);            // 0x49edf0; the same

    // +0x00 the network player object (AttachNetPlayer 0x49f190; 0: none)
    s3re::game::framework::CPlayer* net_player = nullptr;
    std::uint32_t id04 = 0;            // +0x04 the second of the "SLOT: Ids: %i %x" (Dirk::CPlayer::LogSlot 0x4a01c0);
                                       //       AttachNetPlayer's second argument
    std::uint32_t version = 0;         // +0x08 "Version" in that log line (AttachNetPlayer: a size of the net player's
                                       //       data, or 0)
    std::uint8_t is_local = 0;         // +0x0c AttachNetPlayer's fourth argument; probably this computer's player
                                       //       (only it sends its setup and records typed keys; was attach_flag)
    std::uint32_t player_id = kUnset;  // +0x10 saved as a byte in chunk 0x14 (getter 0x49f4d0); the first of the
    //       "SLOT: Ids": the network id (SetupLocalPlayer passes the lowest free one)
    std::uint32_t party = kUnset;  // +0x14 Set's third argument (getter 0x49f590)
    std::string name;              // +0x18 the network player's name (AttachNetPlayer; "NET: Reading name %i %s")
    std::u16string chat_line;      // +0x28 a 16-bit string, reset to the text at 0x7a8248 by SetType / AttachNetPlayer
    containers::Vector<unsigned short> keys;  // +0x38 the keys typed since they were last sent
    std::uint8_t ready = 0;                   // +0x54 the player pressed "Ready" (IsReady)
    std::uint32_t sync_flags = 0;             // +0x58 0: has the map and the same game (re/structs.md)
    std::uint32_t type = 0;  // +0x5c 0 human, 1 the local player (SetupLocalPlayer), 2 computer, 3 (unknown)
                             //       (Set's first argument; getter 0x49f350; SetType 0x49f360)
    std::uint8_t slot_locked =
        0;  // +0x60 Set's second argument: the host can't open the slot (a savegame's computer player)
    // +0x64 0xff = random (Set's fourth argument; getter DirkPlayer::Race 0x49f510)
    std::uint32_t race = kRandomRace;
    std::uint8_t race_locked = 0;            // +0x68 Set's fifth argument (a byte; getter 0x49f580)
    std::uint32_t requested_race = kUnset;   // +0x6c a copy of the race (Set when -1; SetType / AttachNetPlayer)
    std::uint32_t requested_party = kUnset;  // +0x70 a copy of the party (the same); the requested party (-1: none;
                                             //       Dirk::CPlayer::RequestParty 0x49f5a0)
    std::uint32_t request_stamp = 0;         // +0x74 the request's stamp (GameSetup_sub_435e90), 0: none
    std::uint32_t ping_count = 0;      // +0x78 pings measured, at most 10 (AddPing 0x49fae0); cleared by SetType /
                                       //       AttachNetPlayer
    std::int32_t ping_times[10] = {};  // +0x7c ring of the last ping times in ms (AddPing)
    std::int32_t ping_next = 0;        // +0xa4 next ring slot; cleared by SetType / AttachNetPlayer
    // +0xa8 Set's arguments 6..8; chunk 0x14 +0xc..+0x14 (getter 0x49fed0)
    std::uint32_t saved_values[3] = {kUnset, kUnset, kUnset};
    // +0xb4 colour index: LoadMap copies it into g_playerColourIndex (getter 0x49fec0)
    std::uint32_t colour = kUnset;
    std::uint32_t clan = 0;  // +0xb8 "Clan" in the SLOT log line (0x4a01c0; getter Clan 0x4a01b0)
    std::string clan_text;   // +0xbc the text that log line ends with, after "Clan" (CLMPlayerdata)

    bool operator==(const DirkPlayer& other) const { return player_id == other.player_id; }

    std::uint32_t NetPlayerId() const;     // id04 (0x618250)
    std::uint32_t PlayerId() const;        // player_id (0x49f4d0)
    std::uint32_t Party() const;           // (0x49f590)
    std::uint32_t Type() const;            // (0x49f350)
    std::uint32_t Race() const;            // (0x49f510)
    bool RaceLocked() const;               // race_locked (0x49f580)
    std::uint32_t RequestedParty() const;  // requested_party (0x49dec0)
    const std::string& Name() const;       // name (0x5db260)

    void AddPing(std::uint32_t sent);
    void AttachNetPlayer(std::uint32_t id, std::uint32_t b, framework::CPlayer* netPlayer, std::uint32_t flag);
    bool SlotLocked() const;
    std::u16string ChatLine();
    std::uint32_t Colour() const;
    bool IsReady() const;
    void LogSlot() const;
    framework::CPlayer* NetPlayer();
    std::uint32_t PingBars();
    void ReadNetPlayerData();
    void RefreshSlots();
    void RequestParty(std::uint32_t party);
    std::uint32_t RequestedRace();
    std::uint32_t SavedValues(std::uint32_t* a, std::uint32_t* b, std::uint32_t* c);
    void SendSetup();
    void Set(std::uint32_t newType, std::uint32_t newSlotLocked, std::uint32_t newParty, std::uint32_t newRace,
             std::uint32_t newRaceLocked, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t newColour);
    void SetReady(bool isReady);
    void SetRace(std::uint32_t race);
    void SetRequestedRace(std::uint32_t race);
    void SetType(std::uint32_t type);
    void SetSyncFlags(std::uint32_t value);
    void TakePlayer(DirkPlayer* other);
    containers::Vector<unsigned short> TakeTypedKeys();
    void TypeChatKey(std::uint32_t ch);
    std::uint32_t SyncFlags() const;

    std::uint8_t IsLocal() const;

    std::uint32_t GetRequestStamp() const;

private:
    void CopyFields(const DirkPlayer& from);
};

// The player setups of the game settings, and the players waiting for a team.
using PlayerSetupVector = containers::Vector<DirkPlayer>;

// Dirk::CTeam: one team of the game setup (game_teams.cpp).
struct CTeam {
    explicit CTeam(std::int32_t teamId = -1) : id(teamId) {}  // 0x4a0200, 0x4a02d0

    std::int32_t id;                           // +0x00 the sort key
    containers::SortedVector<int> player_ids;  // +0x08 the numbers of the team's player setups
    PlayerSetupVector players;                 // +0x24 the players waiting for a slot (AddWaitingPlayer)

    bool operator==(const CTeam& other) const { return id == other.id; }
    bool operator<(const CTeam& other) const { return id < other.id; }

    void AddPlayerId(std::int32_t player);
    void AddWaitingPlayer(const DirkPlayer* player);
    std::uint32_t FirstClan();
    bool FitsPlayerCounts(std::int32_t minHumans, std::int32_t maxHumans, std::int32_t minComputers,
                          std::int32_t maxComputers);
    std::int32_t MissingFreeSlots();
    void PlaceWaitingPlayers();
};
static_assert(offsetof(CTeam, player_ids) == 0x08);

using TeamVector = containers::SortedVector<CTeam>;  // sorted by id

// The data of a slot message (GameSettings_ApplySlotInfo).
struct SlotInfo {
    std::uint32_t netId;  // +0x00 AttachNetPlayer's second argument
    std::uint8_t id;      // +0x04 the player id (AttachNetPlayer's first; the local player id)
    std::uint8_t slot;    // +0x05 the player setup's index
    std::uint8_t party;   // +0x06 the team
    std::uint8_t type;    // +0x07 Set's type
    std::uint8_t race;    // +0x08
    std::uint8_t byte09;  // +0x09 the race; Set gets this byte and the next three
    std::uint8_t colour;  // +0x0a
    std::uint8_t unk0b;
    std::uint32_t a;  // +0x0c Set's arguments 6..8
    std::uint32_t b;  // +0x10
    std::uint32_t c;  // +0x14
};
static_assert(sizeof(SlotInfo) == 24);
static_assert(offsetof(SlotInfo, slot) == 5 && offsetof(SlotInfo, colour) == 0xa && offsetof(SlotInfo, a) == 0xc);

// A random map's parameters as the network session sends them (0 when the map is no random map).
struct RandomMapValues {
    std::uint32_t map_size;
    std::uint32_t field0c;
    std::uint32_t symmetry;
    std::uint32_t map_seed;
    std::uint32_t settings_seed;
};

struct GameSettings {
    GameSettings();  // 0x431780 (the destructor: 0x40cf10)

    framework::CCriticalSection lock;  // +0x00: PlayerSetup holds it
    std::string string18;              // +0x18 a std::string handed out by address (GameSettings::String18
                                       //       0x431880) to CNetThread::OnStart / CNetBounceThread; destroyed by
                                       //       ~GameSettings 0x40cf10
    std::uint8_t is_savegame = 0;      // +0x28 1: a savegame is being loaded (LoadSaveGame); selects how
                                       //       SetupLocalPlayer 0x433e50 finds the local player
    std::uint8_t multiplayer = 0;      // +0x29 NewGame arg 1 / LoadSaveGame arg 2 (getter IsMultiplayer 0x4318d0;
                                       //       F12 fast-forward only when 0)
    std::uint8_t option2a = 0;         // +0x2a NewGame arg 2 (0 when a savegame is loaded)
    std::uint8_t by_clan = 0;          // +0x2b NewGame arg 3: SetupLocalPlayer picks the local player's team by
                                       //       clan (FindTeamForClan 0x433a90); 0 when a savegame is loaded
    std::string map_name;              // +0x2c probably the map's name: GameSettings::MapName 0x436a60 returns a copy,
                                       //       CLogicThread::SaveGame writes it into the savegame header
    TeamVector teams;                  // +0x3c the teams (length +0x50)
    PlayerSetupVector player_setups;   // +0x58 one record per player; its length (+0x6c) is the player count
                                       //       GameSettings::SaveSetup 0x433490 saves
    // +0x74 NewGame arg 9: 0 the map's own, 1 low, 2 medium, 3 high (re/game_setup.md;
    std::uint32_t start_goods = 0;
    //       getter GameSettings::StartGoods 0x412300)
    std::uint32_t local_player_id = 0;  // +0x78 logged by SaveSetup ("CFG: Saving local player id %i"), chunk 0x1a
    std::uint8_t is_host = 0;           // +0x7c GameSettings::IsHost 0x4318a0; LoadSaveGame sets it to 1
    // +0x80
    net::NetSession* net_session = nullptr;
    // +0x84 the map or savegame being started (a random map: a memory file
    std::unique_ptr<fileformats::CMapFile> map_file;
    //       with chunk 5, re/game_setup.md)
    std::uint16_t seed = 0;                 // +0x88 the game's random seed (CGameData::SeedRandom; re/globals.csv)
    std::uint8_t slot_infos_requested = 0;  // +0x8c set by GameSettings::RequestSlotInfos 0x437060 ("NET:
                                            //       SendSlotInfos requested")
    containers::Vector<int> net_ids;        // +0x90 (length +0xa4): the network
    //       id of each player slot (LoadSaveGame fills it from chunk 0x14 +4 and
    //       logs "NET: Mapping %i to %i")
    std::uint32_t local_net_id = 0;      // +0xac the local player's network id: a savegame's chunk 0x1a +8 (the saved
                                         //       +0x78), -1 before, 0 for a savegame without chunk 0x1a ("CFG:
                                         //       Searching for NetId %i", SetupLocalPlayer)
    std::uint32_t game_guid[4] = {};     // +0xb0 the game's GUID (NewGame; GameSettings::GameGuid 0x437400 copies it,
                                         //       CLogicThread::SaveGameToSlot turns it into text with UuidToStringA)
    std::uint32_t saved_tick = 0;        // +0xc0 a savegame's tick (chunk 0x1a +0x1c, "CFG: Counter %i")
    std::uint16_t saved_seed = 0;        // +0xc4 a savegame's RNG word (chunk 0x1a +0x20)
    std::uint32_t silence_choice = 0;    // +0xc8 read by CNetThread::OnStart and CNetSession; chunk 0x1b
    std::uint8_t randomRaceAmazons = 0;  // +0xcc whether random races include the Amazons (random.cpp)
    std::uint8_t goods_objective = 0;    // +0xcd the "NGO" goods objective is on (re/game_setup.md); chunk 0x1e
    std::uint32_t ngo_timeout = 0;       // +0xd0 the new game objectives' time in minutes (GameSettings::NgoTimeout
                                         //       0x437470; CGameData::ChooseNewGameObjectives logs it)

    // The number of player setups (+0x6c).
    std::uint32_t PlayerCount();

    bool ByClan() const;
    void ClearSlotInfosRequested();
    std::uint32_t ComputerPlayerCount();
    void DeleteMapFile();
    void DestroyPlayer(std::uint32_t id, std::uint32_t flag);
    std::uint32_t FindTeamForClan(std::uint32_t clan);
    bool FirstSetupHasParty();
    const std::uint32_t* GameGuid() const;
    std::uint16_t GetRandomSeed() const;
    std::uint8_t GoodsObjective() const;
    bool HasPlayerId(std::uint32_t id);
    std::uint32_t HumanPlayerCount();
    bool IsSavegame() const;
    std::uint32_t LocalNetId();
    std::uint32_t LocalPlayerId();
    std::uint32_t LowestFreeNetId();
    const std::string& MapName() const;
    std::uint32_t NextRequestStamp();
    std::uint32_t NgoTimeout() const;
    bool Option2A() const;
    DirkPlayer* PlayerSetup(std::int32_t index);
    DirkPlayer* PlayerSetupById(std::uint32_t id);
    RandomMapValues RandomMapParams() const;
    std::uint32_t RandomMapSize() const;
    std::uint32_t RandomMapSymmetry() const;
    std::uint8_t RandomRaceAmazons() const;
    bool RemoteSetup(std::uint32_t playerCount, std::uint32_t option2a, std::uint32_t byClan,
                     const std::string* mapName, std::uint32_t checksum, std::uint32_t startGoods, std::uint32_t seed,
                     std::uint32_t mapSize, std::uint32_t field0c, std::uint32_t symmetry, std::uint32_t mapSeed,
                     std::uint32_t savegame, const std::uint32_t* guid, std::uint32_t counter, std::uint32_t savedSeed,
                     std::uint32_t silenceChoice, std::uint32_t amazons, std::uint32_t goodsObjective,
                     std::uint32_t ngoTimeout);
    void RequestSlotInfos();
    void Reset();
    void ResolveTeamRequests();
    void SaveSetup(fileformats::CMapFile* file, std::uint32_t tick, std::uint32_t seed);
    void SetPlayerType(std::int32_t index, std::uint32_t type);
    void SetNetSession(net::NetSession* value);
    void SetupLocalPlayer(framework::CPlayer* netPlayer, std::uint32_t clan);
    std::int32_t SetupIndexOf(std::uint32_t id);  // the setup with this network id, -1: none
    containers::SortedVector<int> SortedPlayerIdsOfType1();
    CTeam* TeamAt(std::int32_t index);
    std::uint32_t StartGoods() const;
    std::string* String18();
    std::uint32_t TeamCount();
    std::uint32_t TeamLayoutKind();
    void UpdatePlayerFromNet(std::uint32_t id);
    std::uint32_t SilenceChoice();

    bool IsHost();
    bool IsMultiplayer();
    std::uint32_t LoadSaveGame(const std::string& path, std::uint32_t multiplayer);
    void NewGame(std::uint32_t multiplayer, std::uint32_t option2a, std::uint32_t byClan,
                 const containers::Vector<int>& playersPerParty, const containers::Vector<int>& computersPerParty,
                 std::unique_ptr<fileformats::CMapFile> mapFile, const std::string* mapName, std::int32_t setupIndex,
                 std::uint32_t startGoods, std::uint32_t silenceChoice, std::uint32_t randomRaceAmazons,
                 std::uint32_t goodsObjective, std::uint32_t ngoTimeout);

    bool AddNetPlayer(framework::CPlayer* player, std::uint32_t netId);
    void AttachNetPlayerToSlot(framework::CPlayer* player);
    std::uint32_t NetIdOfPlayer(std::uint32_t id);

    fileformats::CMapFile* GetMapFile() const;

    bool AreSlotInfosRequested() const;
    void ApplySlotInfo(const SlotInfo& info, framework::CPlayer* netPlayer, std::uint32_t isLocal);
};

}  // namespace s3re::game

namespace s3re::game {

inline const std::string& DirkPlayer::Name() const { return name; }
inline std::uint32_t GameSettings::PlayerCount() { return player_setups.size(); }

}  // namespace s3re::game

// What the configuration keeps in the registry (the original's Dirk\ConsoleInit.cpp): the serial number, the campaign
// progress and the settings.
//
// The serial is stored four times over in one text, each byte coded with a keystream (start: the seed, then seed *
// 0xFED42531 per byte, wrapping); the seed is a number "Seed" under another key. The campaign progress is two binary
// values of 54 bytes, "Campaigns" (missions 0..47) and "CampaignsPlus" (48..95), coded with the same seed's keystream.
// Registry errors are ignored where the settings are read and passed on where they are written.

#include "containers/vector.h"
#include "game/framework/game_config_registry.h"
#include "msvc6/random.h"
#include "system/registry.h"

#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <memory>

namespace s3re::game {
using namespace config_registry;

namespace {

constexpr std::uint32_t kKeyAllAccess = 0xF003F;  // KEY_ALL_ACCESS (raw-ok: an access mask)
constexpr std::uint32_t kKeystreamMultiplier = 0xFED42531;
constexpr std::uint32_t kSerialCopies = 4;      // the stored text holds the serial four times
constexpr std::uint32_t kRegBinary = 3;         // REG_BINARY
constexpr std::int32_t kPlusMissionBase = 48;   // "CampaignsPlus" holds the missions from 48 on
constexpr std::int32_t kUnlockedMissions = 24;  // with HasMissionCD set, missions 0..23 count as done

bool ValueExists(framework::CRegistryKey* key, const std::string& name) {
    return (key->ValueExists(name.c_str()) & 0xFF) != 0;
}

void TryReadText(framework::CRegistryKey* key, std::string* raw) {
    try {
        key->Open(LocalMachineKey(), g_settingsKeyPath.c_str(), kKeyAllAccess);
        if (ValueExists(key, g_serialValueName)) {
            *raw = key->QueryString(&g_serialValueName);
        }
    } catch (framework::CHResult* caught) {
        const std::unique_ptr<framework::CHResult> owned(caught);
    }
}

// Reads the seed of the coding. `exists` also when reading it failed.
bool TryReadSeed(framework::CRegistryKey* key, std::uint32_t* seed, bool* exists = nullptr) {
    try {
        key->Open(ClassesRootKey(), g_clsidKeyPath.c_str(), kKeyAllAccess);
        if (ValueExists(key, g_seedValueName)) {
            if (exists != nullptr) {
                *exists = true;
            }
            *seed = key->QueryDword(&g_seedValueName);
            return true;
        }
    } catch (framework::CHResult* caught) {
        const std::unique_ptr<framework::CHResult> owned(caught);
    }
    return false;
}

}  // namespace

// At startup, reads the serial number the game stored; without a seed the serial is taken as it is and marked to be
// stored encoded later.
void GameConfig::ReadSerial() {
    framework::CRegistryKey key;
    std::string raw;
    auto seed = static_cast<std::uint32_t>(static_cast<std::int32_t>(msvc6::Rand()));
    TryReadText(&key, &raw);
    key.Close();
    bool found = false;
    TryReadSeed(&key, &seed, &found);
    key.Close();
    if (!found) {
        serial = raw;
        serial_unencoded = 1;
        return;
    }
    // S3.EXE goes through the text here without changing it: GOG took out the step that decodes a character
    // (CLAUDE.md), so the seed isn't used.
    serial = raw.substr(0, raw.size() / kSerialCopies);
}

S3RE_METHOD(0x0040fb40, GameConfig::ReadSerial);

// Stores the serial number, encoded under a new random seed, if it was read without one.
void GameConfig::WriteSerial() {
    if (serial_unencoded == 0) {
        return;
    }
    std::string text;
    for (std::uint32_t i = 0; i < kSerialCopies; ++i) {
        text += serial;
    }
    const auto seed = static_cast<std::uint32_t>(static_cast<std::int32_t>(msvc6::Rand()));
    std::uint32_t keystream = seed;
    for (char& character : text) {
        character = static_cast<char>(character ^ static_cast<std::uint8_t>(keystream));
        keystream *= kKeystreamMultiplier;
    }
    framework::CRegistryKey key;
    key.Create(LocalMachineKey(), g_settingsKeyPath.c_str(), nullptr, 0, kKeyAllAccess, nullptr, nullptr);
    key.SetString(&g_serialValueName, text);
    key.Close();
    key.Create(ClassesRootKey(), g_clsidKeyPath.c_str(), nullptr, 0, kKeyAllAccess, nullptr, nullptr);
    key.SetDword(&g_seedValueName, seed);
    key.Close();
    serial_unencoded = 0;
    campaign_ids_changed = 1;
}

S3RE_METHOD(0x0040ff70, GameConfig::WriteSerial);

namespace {

// One binary value of the campaign progress. A value that is missing keeps type 0 and is not read.
struct CampaignValue {
    std::uint32_t type;
    std::uint32_t size;
    std::uint8_t bytes[kCampaignBufferBytes];
};

CampaignValue EmptyCampaignValue() {
    CampaignValue value{};
    value.size = kCampaignBufferBytes;
    std::memcpy(value.bytes, texts::kCampaignBufferTemplate.c_str(), kCampaignBufferBytes);
    return value;
}

void TryReadCampaignValues(framework::CRegistryKey* key, CampaignValue* campaigns, CampaignValue* plus, bool* found) {
    try {
        key->Open(LocalMachineKey(), g_settingsKeyPath.c_str(), kKeyAllAccess);
        if (ValueExists(key, g_campaignsValueName)) {
            key->QueryValue(g_campaignsValueName.c_str(), &campaigns->type, campaigns->bytes, &campaigns->size);
            *found = true;
        }
        if (ValueExists(key, g_campaignsPlusValueName)) {
            key->QueryValue(g_campaignsPlusValueName.c_str(), &plus->type, plus->bytes, &plus->size);
            *found = true;
        }
    } catch (framework::CHResult* caught) {
        const std::unique_ptr<framework::CHResult> owned(caught);
    }
}

bool IsCampaignValue(const CampaignValue& value) {
    return value.type == kRegBinary && value.size == kCampaignBufferBytes;
}

// Codes or decodes with the keystream's second byte; returns the keystream after them, which goes on through the other
// value.
std::uint32_t DecodeCampaignValue(CampaignValue* value, std::uint32_t keystream) {
    for (std::uint32_t i = 0; i < kCampaignCodedBytes; ++i) {
        value->bytes[i] = static_cast<std::uint8_t>(value->bytes[i] ^ static_cast<std::uint8_t>(keystream >> 8));
        keystream *= kKeystreamMultiplier;
    }
    return keystream;
}

// Mission m is bit (m & 7) of byte (m * 7) % 53.
bool MissionDone(const CampaignValue& value, std::int32_t mission) {
    const std::int32_t byte = (mission * 7) % static_cast<std::int32_t>(kCampaignCodedBytes);
    return (value.bytes[byte] & (1 << (mission & 7))) != 0;
}

}  // namespace

// At startup, reads which campaign missions were won.
void GameConfig::ReadCampaigns() {
    framework::CRegistryKey key;
    CampaignValue campaigns = EmptyCampaignValue();
    CampaignValue plus = EmptyCampaignValue();
    bool found = false;
    auto seed = static_cast<std::uint32_t>(static_cast<std::int32_t>(msvc6::Rand()));
    campaign_ids.Clear();

    TryReadCampaignValues(&key, &campaigns, &plus, &found);
    key.Close();
    if (found) {
        TryReadSeed(&key, &seed);
        key.Close();

        const auto takeMissions = [this](const CampaignValue& value, std::int32_t base) {
            for (std::int32_t mission = 0; mission < static_cast<std::int32_t>(kMissionsPerValue); ++mission) {
                if (MissionDone(value, mission)) {
                    campaign_ids.Insert(mission + base);
                }
            }
            campaign_ids_changed = 0;
        };
        std::uint32_t keystream = seed;
        if (IsCampaignValue(campaigns)) {
            keystream = DecodeCampaignValue(&campaigns, keystream);
            takeMissions(campaigns, 0);
        }
        if (IsCampaignValue(plus)) {
            DecodeCampaignValue(&plus, keystream);
            takeMissions(plus, kPlusMissionBase);
        }
    }
    if ((HasMissionCD() & 0xFF) != 0) {
        for (std::int32_t id = 0; id < kUnlockedMissions; ++id) {
            SetCampaignId(id, 1);
        }
    }
}

S3RE_METHOD(0x00410370, GameConfig::ReadCampaigns);

namespace {

// Each mission's byte gets a random value in which one bit says whether the mission was won; one that comes out 0 is
// drawn again. (Several missions share a byte: the later ones change what the earlier ones drew, as in the original.)
void EncodeMissionBits(const containers::SortedVector<int>& ids, CampaignValue* value, std::int32_t base) {
    for (std::int32_t mission = 0; mission < static_cast<std::int32_t>(kMissionsPerValue); ++mission) {
        std::uint8_t& slot = value->bytes[(mission * 7) % static_cast<std::int32_t>(kCampaignCodedBytes)];
        const auto bit = static_cast<std::uint8_t>(1 << (mission & 7));
        const bool done = ids.Contains(mission + base);
        do {
            slot = static_cast<std::uint8_t>(static_cast<std::int32_t>(msvc6::Rand()));
            slot = static_cast<std::uint8_t>(done ? slot | bit : slot & ~bit);
        } while (slot == 0);
    }
}

void TryWriteCampaignValues(framework::CRegistryKey* key, CampaignValue* campaigns, CampaignValue* plus) {
    try {
        key->Open(LocalMachineKey(), g_settingsKeyPath.c_str(), kKeyAllAccess);
        key->SetValue(g_campaignsValueName.c_str(), kRegBinary, campaigns->bytes, kCampaignBufferBytes);
        key->SetValue(g_campaignsPlusValueName.c_str(), kRegBinary, plus->bytes, kCampaignBufferBytes);
    } catch (framework::CHResult* caught) {
        const std::unique_ptr<framework::CHResult> owned(caught);
    }
}

}  // namespace

// Stores which campaign missions were won, when the list changed and the seed of the coding is there.
void GameConfig::WriteCampaigns() {
    if (campaign_ids_changed == 0) {
        return;
    }
    framework::CRegistryKey key;
    CampaignValue campaigns = EmptyCampaignValue();
    CampaignValue plus = EmptyCampaignValue();
    std::uint32_t seed = 0;  // (only read when found)
    const bool found = TryReadSeed(&key, &seed);
    key.Close();
    if (found) {
        EncodeMissionBits(campaign_ids, &campaigns, 0);
        EncodeMissionBits(campaign_ids, &plus, kPlusMissionBase);
        // The same keystream as ReadCampaigns' decoding.
        const std::uint32_t keystream = DecodeCampaignValue(&campaigns, seed);
        DecodeCampaignValue(&plus, keystream);
        TryWriteCampaignValues(&key, &campaigns, &plus);
        key.Close();
    }
    campaign_ids_changed = 0;
}

S3RE_METHOD(0x00410910, GameConfig::WriteCampaigns);

namespace {}  // namespace

// Stores the settings (player name, display and mouse options, font, lobby banner, ...), with the serial number and the
// campaign progress; called when the program ends and when a serial was entered.
void GameConfig::WriteSettings() {
    framework::CRegistryKey key;
    key.Create(LocalMachineKey(), g_settingsKeyPath.c_str(), nullptr, 0, kKeyAllAccess, nullptr, nullptr);
    WriteSerial();
    key.SetString(&g_playerNameValueName, player_name);
    key.SetDword(&g_clanFlagValueName, clan_flag);
    key.SetDword(&g_waitVBlankValueName, bytes58[4]);
    key.SetDword(&g_resolutionValueName, screen_layout);
    key.SetDword(&g_introValueName, unk060[0]);
    key.SetDword(&g_gdiMouseValueName, bytes58[1]);
    key.SetDword(&g_gameZoneSelectionValueName, game_zone_selection);
    key.SetDword(&g_firstLogonValueName, first_logon);
    key.SetString(&g_fontValueName, font_name);
    key.SetDword(&g_fontSizeValueName, font_size);
    key.SetDword(&g_bannerIdValueName, banner_ids[0]);
    key.SetDword(&g_bannerSubIdValueName, banner_ids[1]);
    key.SetDword(&g_newbieValueName, unk189);
    key.Close();
    WriteCampaigns();
}

S3RE_METHOD(0x0040f4a0, GameConfig::WriteSettings);

}  // namespace s3re::game

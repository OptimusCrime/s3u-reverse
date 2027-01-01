// Members of the game's configuration, GameConfig (g_config; game/globals.h; the original's Dirk\DGlobals.cpp): what
// the lobby remembers, the add-ons installed, the start map and the folders of the files.

#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "game/call.h"
#include "game/strings.h"
#include "game/replacements.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::int32_t kFirstMissionCDMission = 24;   // missions 0..23: CD 3
constexpr std::int32_t kSecondMissionCDMission = 48;  // 24..47: CD 4, then 5

// The path slots for the file kinds 1..16, without and with the Gold edition's graphics.
constexpr std::int32_t kPathSlotDefault[16] = {0, -1, 1, 2, 3, -1, -1, -1, 3, -1, -2, 3, 3, -1, -2, 3};
constexpr std::int32_t kPathSlotGroup61[16] = {4, 4, 5, 5, 4, 4, -3, -3, 4, -3, -3, 4, 4, -3, 4, 4};
constexpr std::int32_t kAssertLineDefault = 0x652;
constexpr std::int32_t kAssertLineGroup61 = 0x67a;

}  // namespace

// Reads a configuration value the lobby dialogs use.
std::uint32_t GameConfig::LobbyValue68() const { return game_zone_selection; }

// Stores a configuration value the lobby dialogs use.
void GameConfig::SetLobbyValue68(std::uint32_t value) { game_zone_selection = value; }

// Gives two configuration values the lobby dialog shows (probably remembered between sessions).
std::uint32_t GameConfig::GetLobbyPair148(std::uint32_t* a, std::uint32_t* b) const {
    *a = banner_ids[0];
    const std::uint32_t second = banner_ids[1];
    *b = second;
    return second;
}

// Stores the two configuration values the lobby dialog keeps.
void GameConfig::SetLobbyPair148(std::uint32_t a, std::uint32_t b) {
    banner_ids[0] = a;
    banner_ids[1] = b;
}

// Whether the Mission CD is installed.
std::uint32_t GameConfig::HasMissionCD() const { return has_mission_cd; }

// Whether the Quest of the Amazons is installed.
std::uint32_t GameConfig::HasAmazons() const { return has_amazons; }

// Whether the Gold edition's graphics are installed (GFX group 61).
std::uint32_t GameConfig::GfxGroup61() const { return gfx_group61; }

// The CD the game asks for before a campaign mission.
std::uint32_t GameConfig::CampaignMissionCD(std::int32_t mission) {
    if (mission < kFirstMissionCDMission) {
        return 3;
    }
    return mission >= kSecondMissionCDMission ? 5 : 4;
}

// The map given on the command line, which the menu starts.
const std::string& GameConfig::StartMap() const { return start_map; }

// Forgets the start map name once the menu has used it.
void GameConfig::ClearStartMap() { start_map.clear(); }

// Which of the configured data paths holds the files of a kind (maps, savegames, ...); negative values are special
// slots.
std::int32_t GameConfig::PathIndexForFileKind(std::int32_t kind) const {
    const bool group61 = static_cast<std::uint8_t>(g_config->GfxGroup61()) != 0;
    const std::uint32_t index = static_cast<std::uint32_t>(kind - 1);
    if (index < 16) {
        return group61 ? kPathSlotGroup61[index] : kPathSlotDefault[index];
    }
    Win32_ThrowAssertmentFailed(texts::kUnknownFunction, texts::kDGlobalsFile,
                                group61 ? kAssertLineGroup61 : kAssertLineDefault);
    return 0;
}

const std::string& GameConfig::SerialNumber() const { return serial; }

// One of the folders of the game's files (the slot PathIndexForFileKind picks; 5 and anything else give the last one).
const std::string& GameConfig::PathString(std::uint32_t index) const {
    constexpr std::uint32_t kLastPath = 5;
    return paths[index < kLastPath ? index : kLastPath];
}

namespace {

// A dword of one of the serial tables at `index` (any index: the original
// reads past the tables).
std::int32_t SerialTable(const std::int32_t& table, std::int32_t index) { return (&table)[index]; }

constexpr std::int32_t kSerialPositions = 12;
constexpr std::int32_t kSerialRow = 10;

}  // namespace

// The check digit of a part of a serial number: a Verhoeff-like checksum over the digits; a non-digit starts a second
// sum, the second non-digit ends the text. Returns the digit as a character.
std::uint32_t GameConfig::SerialCheckDigit(const char* text) {
    std::int32_t first = 0;    // the sum before the separator
    std::int32_t second = -1;  // the sum after it (-1: no separator yet)
    std::int32_t separator = -1;
    for (std::int32_t i = 0; text[i] != 0; ++i) {
        const int c = static_cast<signed char>(text[i]);
        if (c >= '0' && c <= '9' && i != separator) {
            // The character code, not the digit, indexes the row (reads
            // past the position table; reproduced).
            const std::int32_t permuted = SerialTable(g_serialPermute.get(), (i % kSerialPositions) * kSerialRow + c);
            if (second >= 0) {
                second = SerialTable(g_serialMultiply.get(), second * kSerialRow + permuted);
            } else {
                first = SerialTable(g_serialMultiply.get(), first * kSerialRow + permuted);
            }
            continue;
        }
        if (separator >= 0 && i != separator) {
            break;
        }
        separator = i;
        second = 0;
    }
    const std::int32_t combined =
        SerialTable(g_serialInverse.get(), first) * kSerialRow + SerialTable(g_serialInverse.get(), second);
    const std::int32_t value = SerialTable(g_serialMultiply.get(), combined);
    return static_cast<std::uint32_t>(
        SerialTable(g_serialFinal.get(), (separator % kSerialPositions) * kSerialRow + value) + '0');
}

S3RE_METHOD(0x00413b60, GameConfig::LobbyValue68);
S3RE_METHOD(0x00413b70, GameConfig::SetLobbyValue68);
S3RE_METHOD(0x00413b80, GameConfig::GetLobbyPair148);
S3RE_METHOD(0x00413ba0, GameConfig::SetLobbyPair148);
S3RE_METHOD(0x00413bc0, GameConfig::HasMissionCD);
S3RE_METHOD(0x00413bd0, GameConfig::HasAmazons);
S3RE_METHOD(0x00413be0, GameConfig::GfxGroup61);
S3RE_METHOD(0x00413bf0, GameConfig::CampaignMissionCD);
S3RE_METHOD(0x00413c20, GameConfig::StartMap);
S3RE_METHOD(0x00413d50, GameConfig::ClearStartMap);
S3RE_METHOD(0x00414050, GameConfig::PathIndexForFileKind);
S3RE_METHOD(0x00411a90, GameConfig::SerialNumber);
S3RE_METHOD(0x00412b00, GameConfig::PathString);
S3RE_METHOD(0x00411fd0, GameConfig::SerialCheckDigit);

}  // namespace s3re::game

// What the save menu shows for a slot. A savegame counts when its version lies in 150..g_versionNumber.

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "msvc6/dates.h"
#include "registration.h"
#include "msvc6/format.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

using fileformats::CMapFile;
using fileformats::SaveHeaderChunk;

constexpr std::uint32_t kOpenForReading = 5;
constexpr std::int32_t kOldestLoadableVersion = 150;
constexpr std::uint32_t kTextBuffer = 0x800;
constexpr std::uint32_t kCurrentLanguage = 0xffffffffu;
constexpr std::uint32_t kSecondsCharacters = 3;  // ":SS" at the end of the "%c" text
constexpr std::int32_t kFreeGame = -1;
constexpr std::int32_t kTutorial = 98;  // mission 99 minus one

// The race names (game texts) of races 0..3.
constexpr std::uint32_t kRaceTexts[] = {0x9002d, 0x9002e, 0x9002f, 0x90155};
constexpr std::uint32_t kTutorialText = 0x900ef;  // a game text id (raw-ok)

// The campaigns: missions below `end` (counting from 0) belong to the one with text `text`, numbered from `first`.
struct Campaign {
    std::int32_t end;
    std::uint32_t text;
    std::int32_t first;
};
constexpr Campaign kCampaigns[] = {
    {8, 0x900d7, 0},   {16, 0x900d8, 8},  {24, 0x900d9, 16}, {32, 0x9011f, 24},
    {40, 0x90120, 32}, {48, 0x90121, 40}, {60, 0x9015b, 48}, {72, 0x9015c, 60},
};

const char* GameText(std::uint32_t id) { return g_gfxData.get()->TextAddress(id, kCurrentLanguage); }

// The date: the "%c" text without its last three characters, the seconds (0x50b8f0).
void ReadDate(char* buffer, const SaveHeaderChunk* header, std::string* date) {
    std::strcpy(buffer, msvc6::DateAndTime(header->save_time).c_str());
    const std::string text = buffer;
    *date = text.substr(0, text.size() - kSecondsCharacters);
}

// The race's name; another race leaves `race` alone (0x50bb2f).
void ReadRace(const SaveHeaderChunk* header, std::string* race) {
    const std::int32_t saved = header->local_race;
    if (saved < 0 || saved >= static_cast<std::int32_t>(sizeof(kRaceTexts) / sizeof(kRaceTexts[0]))) {
        return;
    }
    *race = OrEmpty(GameText(kRaceTexts[saved]));
}

// The map name, the tutorial or the campaign mission (0x50bcd8). Quirk kept: mission 72 or more gets what the buffer
// holds, the date's text.
void ReadLabel(char* buffer, const SaveHeaderChunk* header, std::string* label) {
    const std::int32_t mission = header->mission_minus_one;
    if (mission == kFreeGame) {
        *label = OrEmpty(header->map_name);
        return;
    }
    if (mission == kTutorial) {
        *label = OrEmpty(GameText(kTutorialText));
        return;
    }
    for (const Campaign& campaign : kCampaigns) {
        if (mission < campaign.end) {  // (signed: a negative mission counts as the first campaign's)
            const char* name = GameText(campaign.text);
            msvc6::Sprintf(buffer, texts::kMissionLabelFormat.c_str(), mission - campaign.first + 1, name);
            break;
        }
    }
    *label = buffer;  // (72 and above: still the date text)
}

}  // namespace

S3RE_METHOD(0x0050b670, CLogicThread::ReadSaveSlotInfo);

// Reads what the save/load menu shows for one savegame slot: the map or mission, the race and the date, and whether the
// slot can be loaded.
std::uint32_t CLogicThread::ReadSaveSlotInfo(std::int32_t slot, std::uint32_t /*unused*/, std::string* label,
                                             std::string* race, std::string* date) {
    CMapFile file(0);
    std::uint8_t valid = 0;

    char buffer[kTextBuffer];
    msvc6::Sprintf(buffer, texts::kSlotSaveName.c_str(), slot);
    const std::string path = g_gameFolder.get() + texts::kSaveFolderPrefix.c_str() + buffer;
    file.Open(&path, kOpenForReading);

    // Chunk 0 (0x50b8bc).
    const auto* header = static_cast<const SaveHeaderChunk*>(file.GetChunk(0, 0));
    if (header != nullptr && header->version >= kOldestLoadableVersion && header->version <= g_versionNumber) {
        valid = 1;
        ReadDate(buffer, header, date);
        ReadRace(header, race);
        ReadLabel(buffer, header, label);
    }

    file.Close();
    return valid;
}

}  // namespace s3re::game

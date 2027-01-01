// Opening the map chosen in the map selection dialog.

#include "game/ui/map_checksum_check.h"
#include "game/debug_log.h"
#include "game/ui/controls_layout.h"
#include "msvc6/dates.h"
#include "msvc6/random.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/fileformats/file_check.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::int32_t kTypeRandom = 0;
constexpr std::int32_t kTypeSavedMulti = 4;
constexpr std::uint32_t kChunkMapInfo = 1;
constexpr std::uint32_t kChunkPlayers = 2;
constexpr std::uint32_t kChunkRandomMap = 5;
constexpr std::uint32_t kRandomChunkSize = 0x94;  // more than RandomMapChunk: probably an older, longer record
constexpr std::uint32_t kKindRandomMap = 2;       // MapInfoChunk::kind
constexpr std::uint32_t kRandomMapSlots = 8;
constexpr std::uint32_t kChunkSaveMapName = 0;
constexpr std::uint32_t kChunkSavePlayerNames = 1;
constexpr std::uint32_t kChunkSavePlayers = 0x14;
constexpr std::uint32_t kChunkSaveTime = 0x1a;
constexpr std::uint32_t kChunkSaveAmazons = 0x1e;
constexpr std::uint32_t kChunkMapExtra = 0x41;
constexpr std::uint32_t kResultDone = 0;
constexpr std::uint32_t kResultUnreadable = 1;
constexpr std::uint32_t kResultNeedsAmazons = 2;
constexpr std::uint32_t kReadOnly = 1;
constexpr std::uint32_t kRaceAmazons = 3;
constexpr std::uint8_t kPlayerKindNone = 4;

template <typename T>
const T* Chunk(CMapSelectDialog* self, std::uint32_t id) {
    return static_cast<const T*>(self->map_file->GetChunk(id, 0u));
}
bool AmazonsInstalled() { return static_cast<std::uint8_t>(g_config.get().HasAmazons()) != 0; }

// The random map tab: a map in memory with the generator's settings.
void OpenRandom(CMapSelectDialog* self) {
    self->map_file->Close();
    self->map_file->SetMemoryOnly();
    self->map_info = {{kChunkMapInfo, sizeof(self->map_info)}, kKindRandomMap, kRandomMapSlots, 0, {}};
    self->random_chunk.key = kChunkRandomMap;
    self->random_chunk.size = kRandomChunkSize;
    self->random_chunk.map_size = 0x180;
    self->random_chunk.field0c = 0;
    self->random_chunk.symmetry = 0;
    self->random_chunk.seed = msvc6::Rand();
    self->opened_name = std::string();
}

// The saved multiplayer games' tab: opens the file and shows whose game it is.
std::uint32_t OpenSavedGame(CMapSelectDialog* self) {
    self->opened_name = self->map_name;
    self->map_file->Close();
    if (self->map_name.empty()) {
        return kResultDone;
    }
    const std::string path = g_gameFolder.get() + texts::kSaveMultiPath.c_str() + self->map_name;
    self->map_file->Open(&path, kReadOnly);

    const auto* const players = Chunk<fileformats::SaveSetupPlayersChunk>(self, kChunkSavePlayers);
    const auto* const setup = Chunk<fileformats::SaveSetup1AChunk>(self, kChunkSaveTime);
    const auto* const amazons = Chunk<fileformats::SaveSetup1EChunk>(self, kChunkSaveAmazons);
    const auto* const header = Chunk<fileformats::SaveHeaderChunk>(self, kChunkSaveMapName);
    const auto* const general = Chunk<fileformats::SaveGeneralChunk>(self, kChunkSavePlayerNames);
    std::uint32_t result = kResultDone;
    if (players == nullptr || setup == nullptr || header == nullptr || general == nullptr ||
        !fileformats::IsWholeSavegame(*self->map_file)) {
        result = kResultUnreadable;
    } else if (amazons != nullptr && amazons->random_race_amazons != 0 && !AmazonsInstalled()) {
        result = kResultNeedsAmazons;
    } else {
        self->saved_text1.SetText(header->map_name);
        self->saved_text2.SetText(msvc6::DateAndTime(header->save_time));
        self->player_list.Clear();
        for (std::int32_t i = 0; i < static_cast<std::int32_t>(players->count); ++i) {
            if (players->players[i].type != kPlayerKindNone) {
                const std::string name(general->players[i].name);
                self->player_list.AddItem(name, 0u);
            }
        }
    }
    if (players != nullptr) {
        self->map_file->ReleaseChunk(kChunkSavePlayers, 0u);
    }
    if (setup != nullptr) {
        self->map_file->ReleaseChunk(kChunkSaveTime, 0u);
    }
    if (amazons != nullptr) {
        self->map_file->ReleaseChunk(kChunkSaveAmazons, 0u);
    }
    if (header != nullptr) {
        self->map_file->ReleaseChunk(kChunkSaveMapName, 0u);
    }
    if (general != nullptr) {
        self->map_file->ReleaseChunk(kChunkSavePlayerNames, 0u);
    }
    return result;
}

// The other tabs: opens the map and checks that it can be played.
std::uint32_t OpenMap(CMapSelectDialog* self) {
    self->opened_name = self->map_name;
    self->map_file->Close();
    if (self->map_name.empty()) {
        return kResultDone;
    }
    const std::string name = self->directory + texts::kBackslash.c_str() + self->map_name;
    const std::string path = g_gameFolder.get() + texts::kMapFolder.c_str() + name;
    self->map_file->Open(&path, kReadOnly);
    const std::uint32_t checksum = self->map_file->GetChecksum();
    DebugLog(texts::kMapLogFormat.c_str(), name.c_str(), checksum);
    const bool accepted = game::ui::CheckMapChecksum(name, checksum, 0u);
    if (!accepted) {
        return kResultUnreadable;
    }
    // 0x484108
    const auto* const info = Chunk<fileformats::MapInfoChunk>(self, kChunkMapInfo);
    const auto* const players = Chunk<fileformats::MapSlotsChunk>(self, kChunkPlayers);
    const auto* const extra = Chunk<fileformats::ChunkHeader>(self, kChunkMapExtra);
    std::uint32_t result = kResultDone;
    if (info != nullptr && players != nullptr && extra == nullptr && fileformats::IsWholeMap(*self->map_file)) {
        for (std::uint32_t i = 0; i < info->slot_count; ++i) {
            if (players->slots[i].race == kRaceAmazons && !AmazonsInstalled()) {
                result = kResultNeedsAmazons;
            }
        }
        self->map_info = *info;
    } else {
        result = kResultUnreadable;
    }
    if (info != nullptr) {
        self->map_file->ReleaseChunk(kChunkMapInfo, 0u);
    }
    if (players != nullptr) {
        self->map_file->ReleaseChunk(kChunkPlayers, 0u);
    }
    if (extra != nullptr) {
        self->map_file->ReleaseChunk(kChunkMapExtra, 0u);
    }
    return result;
}

}  // namespace

S3RE_METHOD(0x00483760, CMapSelectDialog::OpenSelectedMap);

// Opens the map (or saved multiplayer game) chosen in the map selection dialog to show its details: its name, date and
// players, or the map's information; reports a map that can't be read or needs the Amazons. The random map gets default
// settings and a new seed.
std::uint32_t CMapSelectDialog::OpenSelectedMap() {
    if (map_file == nullptr || map_name == opened_name) {
        return kResultDone;
    }
    if (map_type == kTypeRandom) {
        OpenRandom(this);
        return kResultDone;
    }
    return map_type == kTypeSavedMulti ? OpenSavedGame(this) : OpenMap(this);
}

}  // namespace s3re::game

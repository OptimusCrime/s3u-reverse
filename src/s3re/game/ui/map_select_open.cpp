// Menus::priv::CMapSelectDialog::OpenSelectedMap (0x00483760;
// Dirk\netdialogs.cpp, r20-part4). thiscall (), no arguments; EAX = the
// result: 0 done (or nothing to do), 1 the map can't be read, 2 it needs
// the Amazons (not installed).
//
// The dialog: the map type +0x2618 (0 random, 4 saved multiplayer game,
// else a map folder), the folder +0x261c and name +0x262c, the name of the
// map opened last +0x2640, the map file +0x2650 (Dirk::CMapFile), the map
// information +0x2658 (8 dwords, chunk 1 of a map) and the random map's
// settings +0x2678..+0x268c; the static texts +0x2004 (map name) and
// +0x208c (date), the list box +0x2118 (players of a saved game).
//
//   two local WCValVector<int> (capacity 10, step 5; 0x4376b0, then the
//     WCValOrderedVector<int> vtable 0x656b58; EH states 0, 1), only
//     filled on the random path and destroyed at the end;
//   nothing more without a map file or when +0x262c equals +0x2640
//     (compare 0x40a140);
//   random (0): CMapFile::Close 0x4a5f40, SetMemoryOnly 0x4a60c0; the
//     vectors get {1, 1} and {0, 1} (insertAt 0x428d10); the random map
//     settings: words 1, 0, 0x20, 2, 8, four 0, words 5, 0, 0x94, 0x180,
//     0, 0, +0x268c = rand(); +0x2640 = "";
//   saved game (4): +0x2640 = name; Close; for a name: Open 0x4a5c80
//     (game folder + "Save\Multi\" + name, 1); chunks 0x14 (players),
//     0x1a, 0x1e (Amazons flag +8), 0 (the map name +0x20)
//     and 1 (player names, 0x134 apart from +0x40) (GetChunk 0x4a60f0;
//     0x1a is only required, the save time is chunk 0's +0x1c);
//     without 0x14, 0x1a, 0 or 1: result 1; Amazons needed but not
//     installed (GameConfig::HasAmazons 0x413bd0): 2; else the name
//     text = the map name, the date text = strftime("%c", localtime(save
//     time)) (each SetText 0x41c810 of a string by value), the list box
//     cleared and each player whose kind (byte +0x13, 0x18 apart) is not
//     4 added (AddItem 0x41f250); the chunks released (ReleaseChunk
//     0x4a6310);
//   other folders: +0x2640 = name; Close; for a name (compare_cstr
//     0x40a0e0): Open(game folder + "Map\" + folder + "\" + name, 1);
//     DebugLog "MAP: %s %u" (folder\name, GetChecksum 0x4a6a30);
//     CheckMapChecksum 0x45dff0 (folder\name, checksum, 0); when it
//     accepts: chunks 1 (map info), 2 (players, 0x2d apart from +8: kind
//     3 = Amazons) and 0x41: without 1 or 2, or with 0x41: result 1; an
//     Amazons player without the Amazons: 2; the map info copied to
//     +0x2658; the chunks released; not accepted: result 1.
//     Unwinding: funcinfo of 0x63dd31 (35 states, below).

#include "game/debug_log.h"
#include "game/ui/controls_layout.h"
#include "watcom/value_vectors.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// The functions called here.
namespace s3re::msvc6 {
struct Msvc6Tm;
s3re::msvc6::Msvc6Tm* HostCrt_Localtime(const std::int32_t* timer);  // 0x61f547
std::uint32_t Crt_strftime(char* buffer, std::uint32_t max, const char* format, const s3re::msvc6::Msvc6Tm* time);  // 0x62082c
}  // namespace s3re::msvc6

namespace s3re::game::ui {
// Our replacements called here.
// ui/map_checksum_check.cpp
std::uint32_t CheckMapChecksum(void*, const msvc6::String* mapName, std::uint32_t checksum,
                               std::uint32_t kind);
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/crt_heap.cpp
std::uint32_t Crt_OperatorDelete(void* block);
// msvc6/crt_random.cpp
std::uint32_t Crt_rand();
// msvc6/string.cpp
String* String_ConcatChars(String* self, const String* left, const char* right);
String* String_ConcatString(String* self, const String* left, const String* right);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here.
// watcom/list_iterators.cpp
void WCSkipNonTempBase_Destroy(::s3re::watcom::WCExcept* self);
// watcom/vectors_values.cpp
std::uint32_t VectorDestructor_437570(VectorBase* self);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here.
// ai/ai_constant_slots.cpp
void NoOp();
// debug_log.cpp
// fileformats/map_file.cpp
// framework/game_config.cpp
// ui/ui_group_members.cpp
// ui/ui_static_text.cpp
void CStaticText_SetText(ui::CStaticText* self, msvc6::String text);

namespace {

using msvc6::String;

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
constexpr std::uint32_t kDateBytes = 0x800;

template <typename T>
const T* Chunk(CMapSelectDialog* self, std::uint32_t id) {
    return static_cast<const T*>(self->map_file->GetChunk(id, 0u));
}
void Release(CMapSelectDialog* self, std::uint32_t id) { self->map_file->ReleaseChunk(id, 0u); }

bool AmazonsInstalled() {
    return static_cast<std::uint8_t>(g_config.get().HasAmazons()) != 0;
}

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
    self->random_chunk.seed = msvc6::Crt_rand();
    // 0x48391e: the opened name "" (through a temporary).
    self->opened_name = String();
}

// The saved multiplayer games' tab: opens the file and shows whose game it is.
std::uint32_t OpenSavedGame(CMapSelectDialog* self) {
    self->opened_name = self->map_name;
    self->map_file->Close();
    if (self->map_name.len == 0) {
        return kResultDone;
    }
    const String path = g_gameFolder.get() + texts::kSaveMultiPath.c_str() + self->map_name;
    self->map_file->Open(&path, kReadOnly);

    const auto* const players = Chunk<fileformats::SaveSetupPlayersChunk>(self, kChunkSavePlayers);
    const auto* const setup = Chunk<fileformats::SaveSetup1AChunk>(self, kChunkSaveTime);
    const auto* const amazons = Chunk<fileformats::SaveSetup1EChunk>(self, kChunkSaveAmazons);
    const auto* const header = Chunk<fileformats::SaveHeaderChunk>(self, kChunkSaveMapName);
    const auto* const general = Chunk<fileformats::SaveGeneralChunk>(self, kChunkSavePlayerNames);
    std::uint32_t result = kResultDone;
    if (players == nullptr || setup == nullptr || header == nullptr || general == nullptr) {
        result = kResultUnreadable;
    } else if (amazons != nullptr && amazons->random_race_amazons != 0 && !AmazonsInstalled()) {
        result = kResultNeedsAmazons;
    } else {
        CStaticText_SetText(&self->saved_text1, header->map_name);
        char date[kDateBytes];
        msvc6::Crt_strftime(date, kDateBytes, texts::kDateFormat.c_str(), msvc6::HostCrt_Localtime(&header->save_time));
        CStaticText_SetText(&self->saved_text2, date);
        self->player_list.Clear();
        for (std::int32_t i = 0; i < static_cast<std::int32_t>(players->count); ++i) {
            if (players->players[i].type != kPlayerKindNone) {
                const String name(general->players[i].name);
                self->player_list.AddItem(&name, 0u);
            }
        }
    }
    if (players != nullptr) Release(self, kChunkSavePlayers);
    if (setup != nullptr) Release(self, kChunkSaveTime);
    if (amazons != nullptr) Release(self, kChunkSaveAmazons);
    if (header != nullptr) Release(self, kChunkSaveMapName);
    if (general != nullptr) Release(self, kChunkSavePlayerNames);
    return result;
}

// The other tabs: opens the map and checks that it can be played.
std::uint32_t OpenMap(CMapSelectDialog* self) {
    self->opened_name = self->map_name;
    self->map_file->Close();
    if (self->map_name.len == 0) {
        return kResultDone;
    }
    const String name = self->directory + texts::kBackslash.c_str() + self->map_name;
    const String path = g_gameFolder.get() + texts::kMapFolder.c_str() + name;
    self->map_file->Open(&path, kReadOnly);
    const std::uint32_t checksum = self->map_file->GetChecksum();
    DebugLog(texts::kMapLogFormat.c_str(), name.CStr(), checksum);
    const bool accepted = static_cast<std::uint8_t>(game::ui::CheckMapChecksum(nullptr, &name, checksum, 0u)) != 0;
    if (!accepted) {
        return kResultUnreadable;
    }
    // 0x484108
    const auto* const info = Chunk<fileformats::MapInfoChunk>(self, kChunkMapInfo);
    const auto* const players = Chunk<fileformats::MapSlotsChunk>(self, kChunkPlayers);
    const auto* const extra = Chunk<fileformats::ChunkHeader>(self, kChunkMapExtra);
    std::uint32_t result = kResultDone;
    if (info != nullptr && players != nullptr && extra == nullptr) {
        for (std::uint32_t i = 0; i < info->slot_count; ++i) {
            if (players->slots[i].race == kRaceAmazons && !AmazonsInstalled()) {
                result = kResultNeedsAmazons;
            }
        }
        self->map_info = *info;
    } else {
        result = kResultUnreadable;
    }
    if (info != nullptr) Release(self, kChunkMapInfo);
    if (players != nullptr) Release(self, kChunkPlayers);
    if (extra != nullptr) Release(self, kChunkMapExtra);
    return result;
}

}  // namespace

S3RE_METHOD(0x00483760, CMapSelectDialog::OpenSelectedMap);

// Purpose: Opens the map (or saved multiplayer game) chosen in the map
// selection dialog to show its details: its name, date and players, or the
// map's information; reports a map that can't be read or needs the
// Amazons. The random map gets default settings and a new seed.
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

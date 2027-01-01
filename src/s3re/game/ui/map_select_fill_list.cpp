#include "game/ui/ui_dialog_setters.h"
#include "containers/vector.h"
#include "game/ui/controls_layout.h"
#include "msvc6/dates.h"
#include "system/c_library.h"
#include "system/program.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"

#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::int32_t kTypeRandom = 0;
constexpr std::int32_t kTypeSavedMulti = 4;
constexpr std::uint32_t kBusyCursor = 6;
constexpr std::uint32_t kNormalCursor = 0;
constexpr std::uint32_t kOpenMode = 5;
constexpr std::uint32_t kChunkSaveMapName = 0;  // version +8, save time +0x1c
constexpr std::uint32_t kChunkSaveGuid = 0x1a;  // the game's GUID at +0xc
constexpr std::int32_t kMinSaveVersion = 150;
constexpr std::uint32_t kExtensionLength = 4;  // ".map"

// Folder and pattern of the shown tab's files.
std::string FilePattern(const CMapSelectDialog* self) {
    if (self->map_type != kTypeSavedMulti) {
        return g_gameFolder.get() + texts::kMapFolder.c_str() + self->directory + texts::kMapFilePattern.c_str();
    }
    return g_gameFolder.get() + self->directory + texts::kSaveFilePattern.c_str();
}

containers::SortedVector<std::string> FindFiles(const std::string& pattern) {
    containers::SortedVector<std::string> found;
    FoundFile file;
    void* const search = FindFirst(pattern.c_str(), &file);
    if (search == NoFile()) {
        return found;
    }
    do {
        found.Insert(std::string(file.name));
    } while (FindNextFileLike(search, &file));
    FindEnd(search);
    return found;
}

// Maps are shown by their file name without ".map".
void AddMap(CMapSelectDialog* self, const std::string& file) {
    self->file_names.Append(file);
    std::string shown = file.substr(0, file.size() - kExtensionLength);
    self->shown_names.Append(shown);
}

// Whether the file is still called <game GUID>.mps, as the game named it.
bool NamedAfterItsGame(const std::string& file, const fileformats::SaveSetup1AChunk* setup) {
    char* text = nullptr;
    TextOfUniqueNumber(setup->game_guid, &text);
    const bool same = file == std::string(text) + texts::kMultiplayerSaveExtension.c_str();
    FreeUniqueNumberText(&text);
    return same;
}

// Saved games are shown by their date.
void AddSave(CMapSelectDialog* self, const std::string& file) {
    fileformats::CMapFile save(0u);
    const std::string path = g_gameFolder.get() + texts::kSaveMultiPath.c_str() + file;
    save.Open(&path, kOpenMode);
    const auto* const header = static_cast<const fileformats::SaveHeaderChunk*>(save.GetChunk(kChunkSaveMapName, 0u));
    const auto* const setup = static_cast<const fileformats::SaveSetup1AChunk*>(save.GetChunk(kChunkSaveGuid, 0u));
    if (header != nullptr && setup != nullptr && NamedAfterItsGame(file, setup) && header->version >= kMinSaveVersion &&
        header->version <= g_versionNumber.get()) {
        self->file_names.Append(file);
        self->shown_names.Append(msvc6::DateAndTime(header->save_time));
    }
    if (header != nullptr) {
        save.ReleaseChunk(kChunkSaveMapName, 0u);
    }
    if (setup != nullptr) {
        save.ReleaseChunk(kChunkSaveGuid, 0u);
    }
}

}  // namespace

S3RE_METHOD(0x004821a0, CMapSelectDialog::FillMapList);

// Fills the map selection dialog's list with the maps of the chosen folder (or the saved multiplayer games, shown by
// their save date).
void CMapSelectDialog::FillMapList() {
    owner->SetCursor(kBusyCursor);
    file_names.Clear();
    shown_names.Clear();
    if (map_type != kTypeRandom) {
        map_name = std::string();
        for (const std::string& file : FindFiles(FilePattern(this))) {
            if (map_type != kTypeSavedMulti) {
                AddMap(this, file);
            } else {
                AddSave(this, file);
            }
        }
    }
    map_list.Clear();
    for (const std::string& name : shown_names) {
        map_list.AddItem(&name, 0u);
    }
    CListBox_ScrollTo(&map_list, 0u);
    owner->SetCursor(kNormalCursor);
}

}  // namespace s3re::game

#include "game/framework/win32_errors.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"

#include <cstddef>
#include <utility>
#include <memory>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kChunkId = 5;
constexpr std::uint32_t kChunkABase = 0x180;
constexpr int kChunkAShift = 6;
constexpr std::uint32_t kInvalidDirectoryLine = 2140;

std::uint32_t MapType(const std::string& directory) {
    if (directory.empty()) {
        return 0;
    }
    const std::string* const types[] = {&g_mapDirSingle, &g_mapDirMulti, &g_mapDirUser, &g_mapDirSavedMulti};
    for (std::uint32_t i = 0; i < 4; ++i) {
        if (directory == *types[i]) {
            return i + 1;
        }
    }
    Win32_ThrowAssertmentFailed(texts::kInvalidDirectory, texts::kNetdialogsFile, kInvalidDirectoryLine);
    return 0;  // not reached
}

}  // namespace

S3RE_METHOD(0x00481ae0, CMapSelectDialog::SetCurrentMap);

// Opens the map selection screen on a given map: picks the tab of the map's directory, shows the map's stored settings
// (from its chunk 5) in the controls, fills the map list and selects the map in it.
void CMapSelectDialog::SetCurrentMap(const std::string* directory, const std::string* name,
                                     std::unique_ptr<fileformats::CMapFile> map) {
    unk263c = 1;
    map_type = MapType(*directory);
    this->directory = *directory;
    map_name = *name;
    map2654 = std::move(map);
    const auto* const chunk = static_cast<const fileformats::RandomMapChunk*>(map2654->GetChunk(kChunkId, 0));
    if (chunk != nullptr) {
        random_chunk = *chunk;
    }
    char number[16];
    std::snprintf(number, sizeof(number), "%u", random_chunk.seed);
    size_dropdown.SetSelection((random_chunk.map_size - kChunkABase) >> kChunkAShift);
    detail_dropdown.SetSelection(random_chunk.field0c);
    symmetry_dropdown.SetSelection(random_chunk.symmetry);

    const std::string seed(number);
    seed_edit.SetText(&seed);
    FillMapList();
    UpdateMapTypeTabs();
    map_list.SelectString(&map_name, 1);
    OpenSelectedMap();
    unk263c = 0;
}

}  // namespace s3re::game

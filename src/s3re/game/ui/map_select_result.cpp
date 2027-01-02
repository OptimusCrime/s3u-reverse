#include "game/ui/controls_layout.h"
#include "game/fileformats/map_file.h"
#include "game/ui/menu_dialogs_layout.h"
#include "msvc6/format.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <utility>
#include <memory>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr int kMapTypeTyped1 = 1;  // the type *isType1 reports
constexpr int kMapTypeRandom = 2;  // a random map: the random-map chunk is added
constexpr std::uint16_t kRandomMapChunk = 5;
constexpr int kRandomMapChunkSize = 0x18;
constexpr int kSetupChunk = 1;
constexpr int kSizeBase = 6;  // map size = (selection + 6) * 64
constexpr std::uint32_t kSizeShift = 6;
constexpr int kMinSize = 32;
constexpr std::uint32_t kAreaShift = 14;
constexpr int kMaxSlots = 20;

int Selection(CDropdown* combo) { return combo->GetSelection(); }

}  // namespace

// Hands the map chosen in the map selection dialog (directory, name, its type and the map file, with the random-map
// settings added for a random map) back to the game setup dialog.
std::unique_ptr<fileformats::CMapFile> CMapSelectDialog::GetSelectedMap(std::string& folder, std::string& name,
                                                                        std::uint8_t& isType1) {
    if (use_map2654 != 0) {
        return std::move(map2654);
    }
    folder = directory;
    name = map_name;
    if (map_info.kind == kMapTypeRandom) {
        fileformats::RandomMapChunk& chunk = random_chunk;
        chunk.key = kRandomMapChunk;  // index 0
        chunk.size = kRandomMapChunkSize;
        chunk.map_size = static_cast<std::uint32_t>(Selection(&size_dropdown) + kSizeBase) << kSizeShift;
        chunk.field0c = Selection(&detail_dropdown);
        chunk.symmetry = Selection(&symmetry_dropdown);
        std::string text = seed_edit.GetText();
        chunk.seed = msvc6::NumberOf(text.c_str());
        map_file->AddChunk(kRandomMapChunk, 0, &chunk);
        const int edge = chunk.map_size - kMinSize;
        const int value = ((edge * edge) >> kAreaShift) + 1;
        map_info.slot_count = value < kMaxSlots ? value : kMaxSlots;
        map_file->AddChunk(kSetupChunk, 0, &map_info);
    }
    isType1 = map_info.kind == kMapTypeTyped1 ? 1 : 0;
    return std::move(map_file);
}

S3RE_METHOD(0x00481e90, CMapSelectDialog::GetSelectedMap);

}  // namespace s3re::game

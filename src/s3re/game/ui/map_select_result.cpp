#include "game/ui/ui_dialog_setters.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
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

constexpr std::uint32_t kMapTypeTyped1 = 1;  // the type *isType1 reports
constexpr std::uint32_t kMapTypeRandom = 2;  // a random map: the random-map chunk is added
constexpr std::uint16_t kRandomMapChunk = 5;
constexpr std::uint32_t kRandomMapChunkSize = 0x18;
constexpr std::uint32_t kSetupChunk = 1;
constexpr std::int32_t kSizeBase = 6;  // map size = (selection + 6) * 64
constexpr std::uint32_t kSizeShift = 6;
constexpr std::uint32_t kMinSize = 32;
constexpr std::uint32_t kAreaShift = 14;
constexpr std::uint32_t kMaxSlots = 20;

std::int32_t Selection(CDropdown* combo) { return static_cast<std::int32_t>(CDropdown_GetSelection(combo)); }

}  // namespace

// Hands the map chosen in the map selection dialog (directory, name, its type and the map file, with the random-map
// settings added for a random map) back to the game setup dialog.
std::unique_ptr<fileformats::CMapFile> CMapSelectDialog::GetSelectedMap(std::string* directory, std::string* name,
                                                                        std::uint8_t* isType1) {
    auto* dialog = this;
    if (dialog->use_map2654 != 0) {
        return std::move(dialog->map2654);
    }
    *directory = dialog->directory;
    *name = dialog->map_name;
    if (dialog->map_info.kind == kMapTypeRandom) {
        fileformats::RandomMapChunk& chunk = dialog->random_chunk;
        chunk.key = kRandomMapChunk;  // index 0
        chunk.size = kRandomMapChunkSize;
        chunk.map_size = static_cast<std::uint32_t>(Selection(&dialog->size_dropdown) + kSizeBase) << kSizeShift;
        chunk.field0c = Selection(&dialog->detail_dropdown);
        chunk.symmetry = Selection(&dialog->symmetry_dropdown);
        std::string text = dialog->seed_edit.GetText();
        chunk.seed = msvc6::NumberOf(text.c_str());
        dialog->map_file->AddChunk(kRandomMapChunk, 0, &chunk);
        const std::uint32_t edge = chunk.map_size - kMinSize;
        const std::uint32_t value = ((edge * edge) >> kAreaShift) + 1;
        dialog->map_info.slot_count = value < kMaxSlots ? value : kMaxSlots;
        dialog->map_file->AddChunk(kSetupChunk, 0, &dialog->map_info);
    }
    *isType1 = dialog->map_info.kind == kMapTypeTyped1 ? 1 : 0;
    return std::move(dialog->map_file);
}

S3RE_METHOD(0x00481e90, CMapSelectDialog::GetSelectedMap);

}  // namespace s3re::game

// What the map selection dialog hands back (Dirk\netdialogs.cpp;
// netdialogs-r17).
//
// Menus::priv::CMapSelectDialog::GetSelectedMap (0x00481e90): (String*
//   directory, String* name, bool* isType1, CMapFile** map) ret 0x10,
//   thiscall; called by CGameSetupDialog::OnChooseMap 0x4878b0 after the
//   dialog closed.
//   - With +0x2690 set: *map = +0x2654, which is cleared; nothing else.
//   - Otherwise: directory = +0x261c (assign(x, 0, npos) 0x401d60); name =
//     +0x262c (the same assign inlined; its "name is the member" path calls
//     erase 0x407b10 twice, as the out-of-line one does). For the random
//     map type (+0x2660 == 2) the random-map chunk at +0x2678 is filled
//     (id 5, 0, size 0x18; map size (selection of the combo +0xa20 + 6)
//     << 6, the selections of +0x10f0 and +0x17c0, the seed atoi(text of
//     the edit control +0x1e90) with the text's temporary destroyed inline)
//     and added to the CMapFile +0x2650 (CMapFile::AddChunk 0x4a63f0 (5,
//     0, chunk)); then +0x2664 = min(((size - 32)^2 >> 14) + 1, 20) and
//     chunk 1 (+0x2658) is added. Then *isType1 = (+0x2660 == 1), *map =
//     +0x2650, which is cleared.
//   The combo selections come from 0x422110 (an adjustor thunk: +0x1c8,
//   then 0x41f3a0). No result: the callers (CGameSetupDialog 0x487988,
//   0x487cb9) write EAX before they read it.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/ui/menu_dialogs_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_misc.cpp
std::int32_t __cdecl Crt_atoi(const char* text);
// msvc6/thunks_adjustor.cpp
void __cdecl AdjustorThunk_422110();  // naked
}  // namespace s3re::msvc6

namespace s3re::game {
std::uint32_t __fastcall CDropdown_GetSelection(CDropdown* self, void*);  // ui/ui_dialog_setters.cpp

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
// ui/ui_text_getters.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kGetSelection = 0x00422110;  // adjustor thunk (+0x1c8) to 0x41f3a0: the combo's selection
constexpr std::uintptr_t kEditGetText = 0x00418a10;   // CEditControl::GetText (ours)
constexpr std::uintptr_t kAtoi = 0x0061f39d;          // atoi (CRT, ours)
constexpr std::uintptr_t kAddChunk = 0x004a63f0;      // Dirk::CMapFile::AddChunk (ours)
constexpr std::uint32_t kMapTypeTyped1 = 1;           // the type *isType1 reports
constexpr std::uint32_t kMapTypeRandom = 2;           // a random map: the random-map chunk is added
constexpr std::uint16_t kRandomMapChunk = 5;
constexpr std::uint32_t kRandomMapChunkSize = 0x18;
constexpr std::uint32_t kSetupChunk = 1;
constexpr std::int32_t kSizeBase = 6;  // map size = (selection + 6) * 64
constexpr std::uint32_t kSizeShift = 6;
constexpr std::uint32_t kMinSize = 32;
constexpr std::uint32_t kAreaShift = 14;
constexpr std::uint32_t kMaxSlots = 20;

std::int32_t Selection(CDropdown* combo) {
    return static_cast<std::int32_t>(S3RE_CALL(kGetSelection, CDropdown_GetSelection)(combo, nullptr));
}

}  // namespace

// Purpose: Hands the map chosen in the map selection dialog (directory,
// name, its type and the map file, with the random-map settings added for
// a random map) back to the game setup dialog.
void __fastcall CMapSelectDialog_GetSelectedMap(CMapSelectDialog* self, void*, String* directory, String* name,
                                                std::uint8_t* isType1, fileformats::CMapFile** map) {
    auto* dialog = self;
    if (dialog->use_map2654 != 0) {
        *map = dialog->map2654;
        dialog->map2654 = nullptr;
        return;
    }
    msvc6::String_AssignSubstr(directory, nullptr, &dialog->directory, 0, msvc6::detail::Npos());
    msvc6::String_AssignSubstr(name, nullptr, &dialog->map_name, 0, msvc6::detail::Npos());
    if (dialog->map_info.kind == kMapTypeRandom) {
        fileformats::RandomMapChunk& chunk = dialog->random_chunk;
        chunk.key = kRandomMapChunk;  // index 0
        chunk.size = kRandomMapChunkSize;
        chunk.map_size = static_cast<std::uint32_t>(Selection(&dialog->size_dropdown) + kSizeBase) << kSizeShift;
        chunk.field0c = Selection(&dialog->detail_dropdown);
        chunk.symmetry = Selection(&dialog->symmetry_dropdown);
        String text;
        dialog->seed_edit.GetText(&text);
        chunk.seed = S3RE_CALL(kAtoi, msvc6::Crt_atoi)(msvc6::detail::CStr(&text));
        msvc6::String_Destroy(&text, nullptr);
        dialog->map_file
            ->AddChunk(kRandomMapChunk, 0, &chunk);
        const std::uint32_t edge = chunk.map_size - kMinSize;
        const std::uint32_t value = ((edge * edge) >> kAreaShift) + 1;
        dialog->map_info.slot_count = value < kMaxSlots ? value : kMaxSlots;
        dialog->map_file
            ->AddChunk(kSetupChunk, 0, &dialog->map_info);
    }
    *isType1 = dialog->map_info.kind == kMapTypeTyped1 ? 1 : 0;
    *map = dialog->map_file;
    dialog->map_file = nullptr;
}

using GetSelectedMapFn = decltype(&CMapSelectDialog_GetSelectedMap);
S3RE_HOOK(0x00481e90, CMapSelectDialog_GetSelectedMap, decltype(&CMapSelectDialog_GetSelectedMap), Original_CMapSelectDialog_GetSelectedMap,
          CMapSelectDialog_GetSelectedMap);

}  // namespace s3re::game

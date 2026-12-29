// Menus::priv::CMapSelectDialog::SetCurrentMap (0x00481ae0;
// Dirk\netdialogs.cpp, wip/r19-part5). thiscall (const string* directory,
// const string* name, CMapFile* map) ret 0xc; EAX not used by the caller
// (CGameSetupDialog::OnChooseMap 0x4878b0; ours leaves 0).
//
//   +0x263c = 1 (busy) for the duration;
//   the map type +0x2618 from the directory: "" 0, "Single" 1, "Multi" 2,
//     "User" 3, "Save\Multi" 4 (the static strings 0x7a9688.. through
//     compare(0, length, chars, count) 0x40a140, a null buffer as the
//     shared empty buffer 0x6553a0), otherwise ASSERT "Invalid directory"
//     line 2140 (Win32::ThrowAssertmentFailed 0x6119b0);
//   +0x261c = directory, +0x262c = name (assign 0x401d60); +0x2654 = map;
//   the map's chunk 5 (CMapFile::GetChunk 0x4a60f0, 24 bytes) copied to
//     +0x2678 when present;
//   the three dropdowns (+0xa20, +0x10f0, +0x17c0) get
//     (+0x2680 - 0x180) >> 6 (unsigned), +0x2684, +0x2688 (SetSelection
//     0x422120); the edit control +0x1e90 the text of +0x268c ("%u",
//     sprintf, then string(string(string(text))) inlined; SetText 0x418b40,
//     then the temporary's inlined destructor);
//   FillMapList 0x4821a0, UpdateMapTypeTabs 0x482d00, the list box +0x4d8
//     SelectString(&name, 1) 0x41f4f0, OpenSelectedMap 0x483760;
//   +0x263c = 0.
// The temporaries' allocator bytes are an uninitialized byte of the
// original's frame; ours use 0 (docs/reimplementation_notes.md,
// "Uninitialized stack data in general"): the strings are locals and the
// byte is never read. Unwinding (funcinfo 0x678640): the temporaries
// (_Tidy_free 0x401d20; ~string 0x401b60 around SetText).

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/menu_dialogs_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
// fileformats/map_file.cpp
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
// ui/map_select_fill_list.cpp
// ui/map_select_open.cpp
// ui/map_select_type_tabs.cpp
// ui/ui_dropdown_text.cpp
// ui/ui_list_items.cpp
// ui/ui_list_selection.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kAssert = 0x006119b0;          // Win32::ThrowAssertmentFailed (ours)

constexpr std::uint32_t kChunkId = 5;
constexpr std::uint32_t kChunkABase = 0x180;
constexpr int kChunkAShift = 6;
constexpr std::uint32_t kInvalidDirectoryLine = 2140;
constexpr std::uint32_t kAll = 0xffffffffu;  // the literal -1 of the inlined copy

bool Equals(const String* directory, const char* chars, std::uint32_t count) {
    return directory->CompareChars(0, directory->len, chars, count) == 0;
}
bool EqualsStatic(const String* directory, const String& name) {
    const char* chars = name.ptr != nullptr ? name.ptr : g_stringNullBuffer.get();
    return Equals(directory, chars, name.len);
}

std::uint32_t MapType(const String* directory) {
    const char* empty = texts::kEmpty.c_str();
    if (Equals(directory, empty, msvc6::detail::Length(empty))) {
        return 0;
    }
    const String* types[] = {&g_mapDirSingle.get(), &g_mapDirMulti.get(), &g_mapDirUser.get(),
                             &g_mapDirSavedMulti.get()};
    for (std::uint32_t i = 0; i < 4; ++i) {
        if (EqualsStatic(directory, *types[i])) {
            return i + 1;
        }
    }
    S3RE_CALL(kAssert, Win32_ThrowAssertmentFailed)(texts::kInvalidDirectory, texts::kNetdialogsFile,
                                                    kInvalidDirectoryLine);
    return 0;  // not reached
}

struct Frame {
    String result;  // ebp-0x43c
    String copy;    // ebp-0x42c
    String text;    // ebp-0x41c
};

void Unwind(Frame& frame, int state) {
    switch (state) {
    case 2:
        frame.copy.TidyFree();
        [[fallthrough]];
    case 1:
        frame.text.TidyFree();
        [[fallthrough]];
    case 0:
    case 4:
        frame.result.TidyFree();
        break;
    case 3:
        msvc6::String_Destroy(&frame.result, nullptr);
        break;
    default:
        break;
    }
}

}  // namespace

void __fastcall CMapSelectDialog_SetCurrentMap(CMapSelectDialog* self, void* edx, const String* directory,
                                                        const String* name, s3re::game::fileformats::CMapFile* map);
using SetCurrentMapFn = decltype(&CMapSelectDialog_SetCurrentMap);

S3RE_HOOK(0x00481ae0, CMapSelectDialog_SetCurrentMap,decltype(&CMapSelectDialog_SetCurrentMap), Original_CMapSelectDialog_SetCurrentMap,
          CMapSelectDialog_SetCurrentMap);

// Purpose: Opens the map selection screen on a given map: picks the tab of
// the map's directory, shows the map's stored settings (from its chunk 5)
// in the controls, fills the map list and selects the map in it.
void __fastcall CMapSelectDialog_SetCurrentMap(CMapSelectDialog* self, void*, const String* directory,
                                                        const String* name, s3re::game::fileformats::CMapFile* map) {
    self->unk263c = 1;
    self->map_type = MapType(directory);
    msvc6::String_AssignSubstr(&self->directory, nullptr, directory, 0, msvc6::detail::Npos());
    msvc6::String_AssignSubstr(&self->map_name, nullptr, name, 0, msvc6::detail::Npos());
    self->map2654 = map;
    const auto* const chunk = static_cast<const fileformats::RandomMapChunk*>(
        map->GetChunk(kChunkId, 0));
    if (chunk != nullptr) {
        self->random_chunk = *chunk;
    }
    char number[16];
    std::snprintf(number, sizeof(number), "%u", self->random_chunk.seed);
    self->size_dropdown.SetSelection((self->random_chunk.map_size - kChunkABase) >> kChunkAShift);
    self->detail_dropdown.SetSelection(self->random_chunk.field0c);
    self->symmetry_dropdown.SetSelection(self->random_chunk.symmetry);

    Frame frame;
    const std::uint8_t allocator = 0;  // the original's uninitialized byte (see the header)
    volatile int state = -1;
    S3RE_TRY {
        frame.result.allocator = allocator;
        msvc6::String_Tidy(&frame.result, nullptr, 0);
        state = 0;
        frame.text.allocator = allocator;
        msvc6::String_Tidy(&frame.text, nullptr, 0);
        msvc6::String_AssignChars(&frame.text, nullptr, number, msvc6::detail::Length(number));
        frame.copy.allocator = allocator;
        state = 1;
        msvc6::String_Tidy(&frame.copy, nullptr, 0);
        msvc6::String_AssignSubstr(&frame.copy, nullptr, &frame.text, 0, kAll);
        state = 2;
        msvc6::String_AssignSubstr(&frame.result, nullptr, &frame.copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&frame.copy, nullptr, 1);
        msvc6::String_Tidy(&frame.text, nullptr, 1);
        state = 3;
        self->seed_edit.SetText(&frame.result);
        state = 4;
        msvc6::String_Destroy(&frame.result, nullptr);  // the inlined erase() and _Tidy(true)
        state = -1;
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Unwind(frame, state);
        }
    } S3RE_END;
    self->FillMapList();
    self->UpdateMapTypeTabs();
    self->map_list.SelectString(&self->map_name, 1);
    self->OpenSelectedMap();
    self->unk263c = 0;
}

}  // namespace s3re::game

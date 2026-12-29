// Menus::priv::CMapSelectDialog::FillMapList (0x004821a0;
// Dirk\netdialogs.cpp, b3-part9). thiscall, no arguments; EAX = the last
// destructor's (~string 0x401b60 of the pattern; callers ignore it).
//
// The dialog: the drawing thread +0xc0 (SetCursor 0x497d20), the map list
// box +0x4d8, the file names +0x257c and the shown names +0x2598 (two
// WCValOrderedVector<String>, count at +0x14), the map type +0x2618 (0
// random, 4 saved multiplayer game, else a map folder), the folder
// +0x261c, the selected name +0x262c.
//
//   locals: the pattern string P (default 0x407880; EH state 0), a
//     WCValSortedVector<String> V (0x4993f0 (10, 5), vtable 0x656d04;
//     state 1), a CMapFile M (0x4a5a70 (0); state 2), a
//     WCValOrderedVector<long> W (0x499580 (10, 5), vtable 0x65800c;
//     state 3); SetCursor(6) (busy);
//   P = game folder + "Map\" + folder + "\*.map", or for type 4 game
//     folder + folder + "\*.mps" (operator+ temporaries, assign_substr,
//     the temporaries erased and _Tidy(true)'d newest first);
//   both member vectors resize(0) (0x40a580) and count 0;
//   type 0 (random): straight to the list box;
//   the name +0x262c = "" (through a string(const char*) temporary; the
//     original's branch for a null "" is dead);
//   _findfirst(P or the shared empty buffer) / _findnext / _findclose:
//     each found name, through string(const char*) and substr(0, npos)
//     temporaries into a string E, is inserted into V at its sorted place
//     (V's slot 3 (&E, 3, &index), index 0 for an empty V; insertAt
//     0x4148a0), E erased and freed;
//   a map folder: every entry of V (IndexCheck 0x428c80 before each read)
//     appended to +0x257c, and its name without the last 4 characters
//     (substr 0x4078a0) appended to +0x2598;
//   saved games (4): each entry opened (Open 0x4a5c80 (game folder +
//     "Save\Multi\" + entry, 5)); chunks 0 and 0x1a (GetChunk 0x4a60f0);
//     with both: the GUID at chunk 0x1a +0xc as text (UuidToStringA) into
//     a string G, G + ".mps" compared with the entry (compare 0x441690);
//     the text freed (RpcStringFreeA); when they match and the version at
//     chunk 0 +8 is in 150 .. g_versionNumber (signed): W gets the save
//     time (chunk 0 +0x1c, insertAt 0x428d10), +0x257c the entry and
//     +0x2598 strftime("%c", localtime(time)) (a 2 KB buffer, through a
//     string D); the chunks that were found released (ReleaseChunk
//     0x4a6310), Close 0x4a5f40;
//   the list box: Clear 0x41f1e0, AddItem 0x41f250 (name, 0) for each
//     shown name, ScrollTo 0x420d60 (0); SetCursor(0);
//   the locals destroyed: ~W 0x4992f0, ~M 0x4a5b50, ~V 0x44c980, ~P.
// The temporaries' allocator bytes are unwritten frame bytes of the
// original; ours 0. Unwinding follows the EH map 0x6786b0 (handler
// 0x63db1e, 42 states): the four locals (states 0..3) and every string
// temporary, ~string while it is used, _Tidy_free while it is built or
// erased (t1: the temporaries were not unwound before; the in-process
// test's throwing cases found it).

#include "game/ui/controls_layout.h"
#include "system/program.h"
#include "watcom/value_vectors.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/host_crt_files.h"
#include "msvc6/string.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

// The functions called here.
namespace s3re::msvc6 {
struct Msvc6Tm;
s3re::msvc6::Msvc6Tm* HostCrt_Localtime(const std::int32_t* timer);  // 0x61f547
std::uint32_t Crt_strftime(char* buffer, std::uint32_t max, const char* format, const s3re::msvc6::Msvc6Tm* time);  // 0x62082c
}  // namespace s3re::msvc6

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/string.cpp
String* String_ConcatChars(String* self, const String* left, const char* right);
String* String_ConcatString(String* self, const String* left, const String* right);
// msvc6/string_search.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here.
// watcom/vectors_*.cpp
// watcom/string_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here.
// fileformats/map_file.cpp
// fileformats/map_file_io.cpp
// ui/menu_thread_members.cpp
// ui/ui_dialog_setters.cpp
std::uint32_t CListBox_ScrollTo(ui::CListBox* self, std::uint32_t line);
// ui/ui_group_members.cpp

namespace {

using msvc6::String;

constexpr std::int32_t kTypeRandom = 0;
constexpr std::int32_t kTypeSavedMulti = 4;
constexpr std::uint32_t kBusyCursor = 6;
constexpr std::uint32_t kNormalCursor = 0;
constexpr std::uint32_t kOpenMode = 5;
constexpr std::uint32_t kChunkSaveMapName = 0;  // version +8, save time +0x1c
constexpr std::uint32_t kChunkSaveGuid = 0x1a;  // the game's GUID at +0xc
constexpr std::int32_t kMinSaveVersion = 150;
constexpr std::uint32_t kExtensionLength = 4;  // ".map"
constexpr std::uint32_t kDateBytes = 0x800;
constexpr std::intptr_t kFindFailed = -1;

// Folder and pattern of the shown tab's files.
String FilePattern(const CMapSelectDialog* self) {
    if (self->map_type != kTypeSavedMulti) {
        return g_gameFolder.get() + texts::kMapFolder.c_str() + self->directory + texts::kMapFilePattern.c_str();
    }
    return g_gameFolder.get() + self->directory + texts::kSaveFilePattern.c_str();
}

watcom::WCValSortedVector<String> FindFiles(const String& pattern) {
    watcom::WCValSortedVector<String> found;
    msvc6::Msvc6FindData find;
    const std::intptr_t handle = msvc6::HostCrt_FindFirst(pattern.CStr(), &find);
    if (handle == kFindFailed) {
        return found;
    }
    do {
        found.Insert(String(find.name));
    } while (msvc6::HostCrt_FindNext(handle, &find) == 0);
    msvc6::HostCrt_FindClose(handle);
    return found;
}

// Maps are shown by their file name without ".map".
void AddMap(CMapSelectDialog* self, const String& file) {
    self->file_names.Append(file);
    String shown;
    shown.AssignSubstr(&file, 0u, file.len - kExtensionLength);
    self->shown_names.Append(shown);
}

// Whether the file is still called <game GUID>.mps, as the game named it.
bool NamedAfterItsGame(const String& file, const fileformats::SaveSetup1AChunk* setup) {
    char* text = nullptr;
    TextOfUniqueNumber(setup->game_guid, &text);
    const bool same = file == String(text) + texts::kMultiplayerSaveExtension.c_str();
    FreeUniqueNumberText(&text);
    return same;
}

// Saved games are shown by their date.
void AddSave(CMapSelectDialog* self, const String& file) {
    fileformats::CMapFile save(0u);
    const String path = g_gameFolder.get() + texts::kSaveMultiPath.c_str() + file;
    save.Open(&path, kOpenMode);
    const auto* const header = static_cast<const fileformats::SaveHeaderChunk*>(save.GetChunk(kChunkSaveMapName, 0u));
    const auto* const setup = static_cast<const fileformats::SaveSetup1AChunk*>(save.GetChunk(kChunkSaveGuid, 0u));
    if (header != nullptr && setup != nullptr && NamedAfterItsGame(file, setup) &&
        header->version >= kMinSaveVersion && header->version <= g_versionNumber.get()) {
        char date[kDateBytes];
        msvc6::Crt_strftime(date, kDateBytes, texts::kDateFormat.c_str(), msvc6::HostCrt_Localtime(&header->save_time));
        self->file_names.Append(file);
        self->shown_names.Append(String(date));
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

// Purpose: Fills the map selection dialog's list with the maps of the
// chosen folder (or the saved multiplayer games, shown by their save date).
void CMapSelectDialog::FillMapList() {
    owner->SetCursor(kBusyCursor);
    file_names.Clear();
    shown_names.Clear();
    if (map_type != kTypeRandom) {
        map_name = String();
        for (const String& file : FindFiles(FilePattern(this))) {
            if (map_type != kTypeSavedMulti) {
                AddMap(this, file);
            } else {
                AddSave(this, file);
            }
        }
    }
    map_list.Clear();
    for (const String& name : shown_names) {
        map_list.AddItem(&name, 0u);
    }
    CListBox_ScrollTo(&map_list, 0u);  // (folded with the text view's)
    owner->SetCursor(kNormalCursor);
}

}  // namespace s3re::game

// Menus::priv::CGameSetupDialog::OnChooseMap (0x004878b0;
// Dirk\netdialogs.cpp, b3-part9). thiscall (sender) ret 4: the functor of
// the map image button. EAX: UpdateControls'.
//
//   ReadControls 0x488ac0; a CMapSelectDialog (operator new 0x26bc;
//     constructor 0x47fea0 (+0xc8, the drawing thread +0xc0, +0x31b7 == 0,
//     1); operator delete when it throws, EH state 0); no dialog:
//     ThrowOutOfMemory("lpDialog", netdialogs.cpp, 3006);
//   SetCurrentMap 0x481ae0 (folder +0x3220, name +0x3230, the map file
//     +0x31b0); RunModalDialog 0x496cd0 on the drawing thread;
//   result 2 (OK): GetSelectedMap 0x481e90 (+0x3220, +0x3230, +0x31b4,
//     &+0x31b0);
//     - the folder equals "Save\Multi" (g_mapDirSavedMulti, the inlined
//       compare): OnOk 0x488300 (this's element);
//     - else: the player count +0x31c0 = chunk 1's +0xc (GetChunk 0x4a60f0
//       / ReleaseChunk 0x4a6310 on the map file); +0x31e1 = some of the
//       chunk 2 players (0x2d apart from +8) is an Amazon (3); the team
//       setup dictionary +0x3254 cleared (WCSkipNonTempBase::clear
//       0x60bd80); each chunk 3 (index 0, 1, ... until none) gives a pair
//       {index, its name (the text at +8)} inserted (base_insert 0x60bbe0;
//       the strings through the inlined string(const char*) and
//       substr_default 0x408cc0, their allocator bytes the chunk pointer's
//       low byte as in the original); +0x31b5 = +0x31b6 = +0x31b4 != 0;
//       +0x31b8 = 0 with team setups (+0x32c8), else 1; +0x31bc = 1 when
//       +0x31b8 is 1 and (+0x31b7 or not byte +0x15c of +0xc4's object),
//       else 0; ApplyTeamSetup 0x48a150;
//   otherwise: GetSelectedMap the same; when the sender is this's
//     element: PostCommand 0x416140 (1, 0) on it;
//   the map name text +0x2ec: SetText 0x41c810 of a copy of +0x3230 (by
//     value; its allocator byte is the low byte of its stack address in
//     the original, ours 0); the dialog deleted (its element's slot 0
//     with 1); UpdateControls 0x488dc0.
// The constructor's bool argument (+0x31b7 == 0) is pushed as the whole ECX
// in the original, its upper bytes whatever ReadControls left there; ours
// pushes 0 or 1. The constructor reads only the low byte (0x47fea0, ours
// map_select_dialog_construct.cpp), so the tests compare that byte only.
// Unwinding (funcinfo 0x679050, 8 states): the dialog's memory freed when
// its constructor throws (state 0); the strings of the chunk 3 loop (states
// 1..7) as the original's unwind map does (UnwindTeamSetup). The inlined
// erase of the name (state 7) is msvc6::detail::Erase (same effect).

#include "game/net/menu_shared_layout.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "watcom/skip_list.h"
#include "watcom/skip_list_nodes.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/map_select_dialog_construct.cpp
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/string.cpp
void __fastcall String_Destroy(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/skiplist_ops.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
// framework/string_members.cpp
void __fastcall DestroyStringMember04_499470(s3re::watcom::StringKeyVal* self, void*);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/game_setup_apply_teams.cpp
// ui/game_setup_ok.cpp
// ui/game_setup_read_controls.cpp
// ui/game_setup_update_controls.cpp
// ui/map_select_result.cpp
void __fastcall CMapSelectDialog_GetSelectedMap(CMapSelectDialog* self, void*, msvc6::String* directory,
                                                        msvc6::String* name, std::uint8_t* isType1,
                                                        fileformats::CMapFile** map);
// ui/map_select_set_current.cpp
// ui/menu_thread_members.cpp
// ui/ui_group_children.cpp
// ui/ui_static_text.cpp
void __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kGetSelectedMap = 0x00481e90;      // CMapSelectDialog::GetSelectedMap
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;    // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kDictClear = 0x0060bd80;           // WCSkipNonTempBase::clear
constexpr std::uintptr_t kDictInsert = 0x0060bbe0;          // WCSkipNonTempBase::base_insert(pair*)
constexpr std::uintptr_t kTeamSetupPairDestroy = 0x00499470;  // the {index, name} pair's destructor
constexpr std::uintptr_t kStaticSetText = 0x0041c810;       // CStaticText::SetText (string by value)

constexpr std::uint32_t kMapSelectBytes = sizeof(CMapSelectDialog);  // 0x26bc
constexpr std::int32_t kOutOfMemoryLine = 3006;
constexpr std::uint32_t kResultOk = 2;
constexpr std::uint32_t kChunkMapInfo = 1;
constexpr std::uint32_t kChunkPlayers = 2;
constexpr std::uint32_t kChunkTeamSetup = 3;
constexpr std::uint32_t kRaceAmazons = 3;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kCommandCancel = 1;

// The team setup dictionary's pair: the index and the name.
using TeamSetupPair = watcom::StringKeyVal;

// The inlined compare of the folder with "Save\Multi".
bool IsSavedMultiFolder(CGameSetupDialog* self) {
    const String* folder = &self->map_folder;
    const String& saved = g_mapDirSavedMulti.get();
    const char* savedText = saved.ptr != nullptr ? saved.ptr : g_stringNullBuffer.get();
    const std::uint32_t n = folder->len < saved.len ? folder->len : saved.len;
    if (n != 0 && std::memcmp(folder->ptr, savedText, n) != 0) {
        return false;
    }
    return folder->len == saved.len;
}

void ReadPlayers(CGameSetupDialog* self) {
    self->max_players =
        static_cast<const fileformats::MapInfoChunk*>(self->map_file->GetChunk(kChunkMapInfo, 0u))->slot_count;
    self->map_file->ReleaseChunk(kChunkMapInfo, 0u);
    self->map_needs_s3 = 0;
    const auto* const players =
        static_cast<const fileformats::MapSlotsChunk*>(self->map_file->GetChunk(kChunkPlayers, 0u));
    if (players == nullptr) {
        return;
    }
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(self->max_players); ++i) {
        if (players->slots[i].race == kRaceAmazons) {
            self->map_needs_s3 = 1;
        }
    }
    self->map_file->ReleaseChunk(kChunkPlayers, 0u);
}

// An empty string with the given allocator byte (_Tidy(false)).
void StartEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    s->Tidy(0u);
}

// The unwind actions of the chunk 3 loop's locals (funcinfo 0x679050,
// states 1..7; state 0 is the map select dialog's memory, below).
struct TeamSetupLocals {
    String name;        // esp+0x18 (ebp-0x50)
    String part;        // esp+0x28 (ebp-0x40)
    String whole;       // esp+0x38 (ebp-0x30)
    TeamSetupPair pair; // esp+0x48 (ebp-0x20); its name: the pointer at esp+0x14 (state 6)
};

void UnwindTeamSetup(TeamSetupLocals& locals, int state) {
    while (state >= 1) {
        switch (state) {
        case 7:  // 0x63e69b
            locals.name.TidyFree();
            state = -1;
            break;
        case 6:  // 0x63e693
            locals.pair.value.TidyFree();
            state = 4;
            break;
        case 5:  // 0x63e68b
            S3RE_CALL(kTeamSetupPairDestroy, DestroyStringMember04_499470)(&locals.pair, nullptr);
            state = 4;
            break;
        case 4:  // 0x63e683
            static_cast<msvc6::String*>(&locals.name)->Destroy();
            state = -1;
            break;
        case 3:  // 0x63e67b
            locals.part.TidyFree();
            state = 2;
            break;
        case 2:  // 0x63e673
            locals.whole.TidyFree();
            state = 1;
            break;
        default:  // 1: 0x63e66b
            locals.name.TidyFree();
            state = -1;
            break;
        }
    }
}

// One team setup chunk into the dictionary (0x487a8b), with the original's
// EH states: an exception (e.g. from base_insert) frees the strings built
// so far exactly as its unwind map does.
void AddTeamSetup(CGameSetupDialog* self, const fileformats::MapTeamSetupChunk* chunk, std::uint32_t index) {
    const char* const text = chunk->name;
    const std::uint8_t allocator = msvc6::AllocatorByteFrom(chunk);
    TeamSetupLocals locals;
    volatile int state = -1;
    S3RE_TRY {
        StartEmpty(&locals.name, allocator);
        state = 1;
        if (text != nullptr) {
            StartEmpty(&locals.whole, allocator);
            locals.whole.AssignChars(text,
                     msvc6::detail::Length(text));
            state = 2;
            StartEmpty(&locals.part, allocator);
            locals.part.AssignSubstr(&locals.whole, 0u, kAll);
            state = 3;
            locals.name.AssignSubstr(&locals.part, 0u,
                     msvc6::detail::Npos());
            locals.part.Tidy(1u);
            locals.whole.Tidy(1u);
        }
        state = 4;
        locals.pair.key = index;
        locals.pair.value.FromSubstrDefault(&locals.name, 0u, kAll);
        state = 5;
        watcom::SkipListOf(&self->team_setups)->BaseInsert(&locals.pair);
        state = 6;
        locals.pair.value.Erase(0u, msvc6::detail::Npos());
        locals.pair.value.Tidy(1u);
        state = 7;
        msvc6::detail::Erase(&locals.name, 0, msvc6::detail::Npos());
        state = -1;
        locals.name.Tidy(1u);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            UnwindTeamSetup(locals, state);
        }
    } S3RE_END;
}

void ReadTeamSetups(CGameSetupDialog* self) {
    watcom::SkipListOf(&self->team_setups)->Clear();
    std::uint32_t index = 0;
    const fileformats::MapTeamSetupChunk* chunk;
    do {
        chunk = static_cast<const fileformats::MapTeamSetupChunk*>(self->map_file->GetChunk(kChunkTeamSetup, index));
        if (chunk != nullptr) {
            AddTeamSetup(self, chunk, index);
            self->map_file->ReleaseChunk(kChunkTeamSetup, index);
        }
        ++index;
    } while (chunk != nullptr);
}

void ApplyChosenMap(CGameSetupDialog* self) {
    ReadPlayers(self);
    ReadTeamSetups(self);
    const std::uint8_t selected = self->teams_locked != 0 ? 1 : 0;
    self->computers_locked = selected;
    self->humans_locked = selected;
    self->team_setup = self->team_setups.count != 0 ? 0 : 1;
    self->team_variant = 0;
    const bool eligible = self->single_player != 0 || self->shared->online == 0;
    if (eligible && self->team_setup == 1) {
        self->team_variant = 1;
    }
    self->ApplyTeamSetup();
}

CMapSelectDialog* NewMapSelectDialog(CGameSetupDialog* self) {
    CMapSelectDialog* const memory = static_cast<CMapSelectDialog*>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kMapSelectBytes));
    if (memory == 0) {
        return 0;
    }
    const std::uint32_t singlePlayer = self->single_player == 0 ? 1u : 0u;
    bool built = false;
    CMapSelectDialog* dialog = 0;
    S3RE_TRY {
        dialog = memory->Construct(
                self->graphics, self->draw_thread, singlePlayer, 1u);
        built = true;
    } S3RE_FINALLY {
        if (!built) {
            msvc6::GameOperatorDelete(memory);
        }
    } S3RE_END;
    return dialog;
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_OnChooseMap(CGameSetupDialog* self, void* edx, const ui::CScreenElement* sender);
using OnChooseMapFn = decltype(&CGameSetupDialog_OnChooseMap);

S3RE_HOOK(0x004878b0, CGameSetupDialog_OnChooseMap, OnChooseMapFn, Original_CGameSetupDialog_OnChooseMap,
          CGameSetupDialog_OnChooseMap);

// Purpose: Opens the map selection dialog from the game setup screen and,
// when the player picks a map, takes over its players and team setups.
std::uint32_t __fastcall CGameSetupDialog_OnChooseMap(CGameSetupDialog* self, void*, const ui::CScreenElement* sender) {
    self->ReadControls();
    CMapSelectDialog* const dialog = NewMapSelectDialog(self);
    if (dialog == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpDialog.c_str(), texts::kNetdialogsFile.c_str(),
                                                             kOutOfMemoryLine);
    }
    dialog->SetCurrentMap(
        &self->map_folder, &self->map_name,
        self->map_file);
    const std::uint32_t result =
        self->draw_thread->RunModalDialog(dialog);
    dialog->GetSelectedMap(&self->map_folder, &self->map_name, &self->teams_locked, &self->map_file);
    if (result == kResultOk) {
        if (IsSavedMultiFolder(self)) {
            self->OnOk(self->Element());
        } else {
            ApplyChosenMap(self);
        }
    } else if (sender == self->Element()) {
        self->Element()->PostCommand(kCommandCancel, 0u);
    }
    String argument{};
    argument.AssignSubstr(&self->map_name, 0u, kAll);
    S3RE_CALL(kStaticSetText, CStaticText_SetText)(&self->map_folder_text, nullptr, argument);
    if (dialog != 0) {
        delete dialog->Element();
    }
    return self->UpdateControls();
}

}  // namespace s3re::game

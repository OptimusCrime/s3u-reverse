// CMapSelectDialog::OnTabButton (0x00482fb0; Dirk\netdialogs.cpp; a start
// Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall (sender)
// ret 4: the functor of the map select dialog's map type tabs.
//
// Guarded by the byte +0x263c (set: EAX's low byte = it, nothing else;
// otherwise set for the call and cleared at the end, not on unwinding:
// there is no EH frame). The sender is compared with the tab buttons'
// elements (null checks on the controls' addresses, vbptrs at +4):
// +0x15c "Single" (type 1), +0x1f0 "Multi" (2), +0x284 "User" (3), +0xc8
// none (0, the directory ""), +0x318 "Save\Multi" (4). The directory
// string +0x261c = that global (g_mapDir*; assign_substr 0x401d60(x, 0,
// npos), inlined but for "Single": the same steps), or assign_cstr_or_empty
// 0x413d70 ("") for type 0; the type +0x2618. Another sender changes
// neither. Then UpdateMapTypeTabs 0x482d00, FillMapList 0x4821a0,
// OpenSelectedMap 0x483760 (EAX = its).

#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/map_select_fill_list.cpp
// ui/map_select_open.cpp
// ui/map_select_type_tabs.cpp

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uint32_t kTypeNone = 0;
constexpr std::uint32_t kTypeSingle = 1;
constexpr std::uint32_t kTypeMulti = 2;
constexpr std::uint32_t kTypeUser = 3;
constexpr std::uint32_t kTypeSavedMulti = 4;

void SetDirectory(CMapSelectDialog* self, const String& name, std::uint32_t type) {
    msvc6::String_AssignSubstr(&self->directory, nullptr, &name, 0, g_stringNpos.get());
    self->map_type = static_cast<std::int32_t>(type);
}

bool Is(const ui::CScreenElement* sender, const ui::WithElement<ui::CTextButton>& tab) {
    return sender == tab.Element();
}

}  // namespace

std::uint32_t __fastcall CMapSelectDialog_OnTabButton(CMapSelectDialog* self, void* edx, s3re::game::ui::CScreenElement* sender);
using OnTabButtonFn = decltype(&CMapSelectDialog_OnTabButton);

S3RE_HOOK(0x00482fb0, CMapSelectDialog_OnTabButton, OnTabButtonFn, Original_CMapSelectDialog_OnTabButton,
          CMapSelectDialog_OnTabButton);

// Purpose: A map type tab of the map select dialog (single player, multi
// player, user maps, saved multi player games): switches the directory the
// map list shows, refills the list and opens the selected map.
std::uint32_t __fastcall CMapSelectDialog_OnTabButton(CMapSelectDialog* self, void*, s3re::game::ui::CScreenElement* sender) {
    if (self->unk263c != 0) {
        return self->unk263c;
    }
    self->unk263c = 1;
    if (Is(sender, self->tab_single)) {
        SetDirectory(self, g_mapDirSingle.get(), kTypeSingle);
    } else if (Is(sender, self->tab_multi)) {
        SetDirectory(self, g_mapDirMulti.get(), kTypeMulti);
    } else if (Is(sender, self->tab_user)) {
        SetDirectory(self, g_mapDirUser.get(), kTypeUser);
    } else if (Is(sender, self->tab_random)) {
        self->directory.AssignTextOrEmpty(texts::kEmpty.c_str());
        self->map_type = kTypeNone;
    } else if (Is(sender, self->tab_saved)) {
        SetDirectory(self, g_mapDirSavedMulti.get(), kTypeSavedMulti);
    }
    self->UpdateMapTypeTabs();
    self->FillMapList();
    const std::uint32_t result = self->OpenSelectedMap();
    self->unk263c = 0;
    return result;
}

}  // namespace s3re::game

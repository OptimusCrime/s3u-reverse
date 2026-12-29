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
#include "registration.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here.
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
    self->directory.String::AssignSubstr(&name, 0, g_stringNpos.get());
    self->map_type = static_cast<std::int32_t>(type);
}

bool Is(const ui::CScreenElement* sender, const ui::WithElement<ui::CTextButton>& tab) {
    return sender == tab.Element();
}

}  // namespace

S3RE_METHOD(0x00482fb0, CMapSelectDialog::OnTabButton);

// Purpose: A map type tab of the map select dialog (single player, multi
// player, user maps, saved multi player games): switches the directory the
// map list shows, refills the list and opens the selected map.
std::uint32_t CMapSelectDialog::OnTabButton(s3re::game::ui::CScreenElement* sender) {
    if (unk263c != 0) {
        return unk263c;
    }
    unk263c = 1;
    if (Is(sender, tab_single)) {
        SetDirectory(this, g_mapDirSingle.get(), kTypeSingle);
    } else if (Is(sender, tab_multi)) {
        SetDirectory(this, g_mapDirMulti.get(), kTypeMulti);
    } else if (Is(sender, tab_user)) {
        SetDirectory(this, g_mapDirUser.get(), kTypeUser);
    } else if (Is(sender, tab_random)) {
        directory.AssignTextOrEmpty(texts::kEmpty.c_str());
        map_type = kTypeNone;
    } else if (Is(sender, tab_saved)) {
        SetDirectory(this, g_mapDirSavedMulti.get(), kTypeSavedMulti);
    }
    UpdateMapTypeTabs();
    FillMapList();
    const std::uint32_t result = OpenSelectedMap();
    unk263c = 0;
    return result;
}

}  // namespace s3re::game

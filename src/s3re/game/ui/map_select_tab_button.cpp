#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr std::uint32_t kTypeNone = 0;
constexpr std::uint32_t kTypeSingle = 1;
constexpr std::uint32_t kTypeMulti = 2;
constexpr std::uint32_t kTypeUser = 3;
constexpr std::uint32_t kTypeSavedMulti = 4;

void SetDirectory(CMapSelectDialog* self, const std::string& name, std::uint32_t type) {
    self->directory = name;
    self->map_type = static_cast<std::int32_t>(type);
}

bool Is(const ui::CScreenElement* sender, const ui::WithElement<ui::CTextButton>& tab) {
    return sender == tab.Element();
}

}  // namespace

S3RE_METHOD(0x00482fb0, CMapSelectDialog::OnTabButton);

// A map type tab of the map select dialog (single player, multi player, user maps, saved multi player games): switches
// the directory the map list shows, refills the list and opens the selected map.
std::uint32_t CMapSelectDialog::OnTabButton(s3re::game::ui::CScreenElement* sender) {
    if (unk263c != 0) {
        return unk263c;
    }
    unk263c = 1;
    if (Is(sender, tab_single)) {
        SetDirectory(this, g_mapDirSingle, kTypeSingle);
    } else if (Is(sender, tab_multi)) {
        SetDirectory(this, g_mapDirMulti, kTypeMulti);
    } else if (Is(sender, tab_user)) {
        SetDirectory(this, g_mapDirUser, kTypeUser);
    } else if (Is(sender, tab_random)) {
        directory = texts::kEmpty.c_str();
        map_type = kTypeNone;
    } else if (Is(sender, tab_saved)) {
        SetDirectory(this, g_mapDirSavedMulti, kTypeSavedMulti);
    }
    UpdateMapTypeTabs();
    FillMapList();
    const std::uint32_t result = OpenSelectedMap();
    unk263c = 0;
    return result;
}

}  // namespace s3re::game

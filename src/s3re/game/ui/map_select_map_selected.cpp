#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr std::uint32_t kNoMap = 0xffffffffu;
constexpr std::uint32_t kOpenUnreadable = 1;
constexpr std::uint32_t kOpenRefused = 2;
constexpr std::uint32_t kTextUnreadable = 0x9009c;  // raw-ok: a text id
constexpr std::uint32_t kTextRefused = 0x90156;     // raw-ok: a text id

void ClearName(CMapSelectDialog* self) { self->map_name = texts::kEmpty.c_str(); }

void Refuse(CMapSelectDialog* self, std::uint32_t textId) {
    ui::message::ShowTextMessage(self->graphics, self->owner, textId);
    ClearName(self);
}

}  // namespace

S3RE_METHOD(0x004833a0, CMapSelectDialog::OnMapSelected);

// A map chosen in the map select dialog's list: remembers its name and opens it; when it can't be used a message says
// why and the choice is cleared.
void CMapSelectDialog::OnMapSelected(ui::CScreenElement*, std::uint32_t index) {
    if (index == kNoMap) {
        ClearName(this);
    } else {
        map_name = file_names.At(static_cast<std::int32_t>(index));
    }
    const std::uint32_t result = OpenSelectedMap();
    if (result == kOpenUnreadable) {
        Refuse(this, kTextUnreadable);
    } else if (result == kOpenRefused) {
        Refuse(this, kTextRefused);
    }
}

}  // namespace s3re::game

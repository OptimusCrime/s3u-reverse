#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/strings.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kMessageText = 0x90159;  // raw-ok: a text id (CGraphicsData::TextAddress)

}  // namespace

// The name or password field refused a character: says so in a message box.
void CLogonDialog::OnRejectedCharacter(ui::CScreenElement* /*sender*/) { draw_thread->ShowText(kMessageText); }

S3RE_METHOD(0x00439f40, CLogonDialog::OnRejectedCharacter);

}  // namespace s3re::game

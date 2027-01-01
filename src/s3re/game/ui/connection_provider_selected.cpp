// CConnectionDialog::OnProviderSelected (0x0047db90; Dirk\netdialogs.cpp;
// b3-part8): thiscall (sender, index) ret 8, the CSelectFunctor (+0x170)
// of the "Type of Network" list (+0x144).

#include "game/framework/critical_section.h"
#include "game/framework/running_session.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "system/program.h"
#include "system/threads.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr std::uint32_t kTextBusy = 0x900b3;  // raw-ok: a text id
constexpr std::int32_t kRequestedState = 1;   // probably "close / pick a connection"

// The part under the lock (0x47dcca..0x47df40).
void SelectConnection(CConnectionDialog* self) {
    self->ShowChild(1, self->address_edit == nullptr ? nullptr : self->address_edit->Element());
    self->ShowChild(1, self->address_label.get());
    MenuSharedData& shared = *self->shared;
    shared.address.reset();
    shared.requested_state = kRequestedState;
    shared.net_to_event->Pulse();
}

}  // namespace

// Purpose: The connection dialog's network type list: when a
// connection is picked, shows the IP address field and
// tells the menu's net thread to drop the current connection (refused while
// a network task runs).
void CConnectionDialog::OnProviderSelected(ui::CScreenElement* /*sender*/, std::int32_t /*index*/) {
    if (shared->busy != 0) {
        ui::message::ShowTextMessage(graphics, draw_thread, kTextBusy);
        return;
    }
    const GameLock locked(shared->GetLock());
    SelectConnection(this);
}

S3RE_METHOD(0x0047db90, CConnectionDialog::OnProviderSelected);

}  // namespace s3re::game

// A lobby dialog's message box member (Dirk\LobbyDialogs.cpp; r18-part2).
// Thiscall, ret 4 (the argument is unused). No direct callers (a handler
// slot).
//
//   0x00443340 CLobbyDialog::ShowLobbyMessage (unused):
//              - a CLock (0x60da00) on the menu shared data's lock
//                (+0xc8 -> CMenuSharedData::GetLock 0x4672d0), released at
//                the end (0x60da20; EAX is its);
//              - lobby manager = shared data +0x164; if its state
//                (0x601270, the dword +0xc) is 3: a copy of its group 0
//                (GetStateGroup 0x452390 into a local CGroup), the byte
//                result of 0x4373c0 on the returned group, the local
//                destroyed (0x5dac50); a zero result ends here;
//              - shared data +0x14 byte zero: PostCommand (0x416140)(12, 0)
//                on the dialog's element (virtual base through the vbptr
//                +4), end;
//              - otherwise the text 0x900b3 (CGraphicsData::TextAddress
//                0x5faaa0 on +0xc4, -1) into a local string (through two
//                temporaries when non-null), CDrawThread::ShowMessageBox
//                (0x496d50) on +0xc0 with (&text, 1), then the text split
//                (inlined: a shared buffer is released and copied), erased
//                (inlined erase(0, npos)) and freed (inlined).

#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "registration.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/crt_heap.cpp
std::uint32_t Crt_OperatorDelete(void* block);
// msvc6/crt_strings.cpp
void* Crt_memmove(void* to, const void* from, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::game {
using namespace ui;

namespace {

namespace mb {
constexpr std::uint32_t kStateCheckGroup = 3;
constexpr std::uint32_t kCommandClose = 12;
constexpr std::uint32_t kMessageText = 0x900b3;  // a text id (raw-ok: not a world offset)
constexpr std::uint32_t kAnyLanguage = 0xffffffffu;
}  // namespace mb

}  // namespace

// Purpose: Shows the lobby's message box (text 0x900b3) from a lobby
// dialog, unless the lobby manager's group check fails; offline the dialog
// is closed instead (probably).
void CLobbyDialog::ShowLobbyMessage(ui::CScreenElement*/*unused*/) {
    WithSharedLock(this->shared, [&] {
        CLobbyManager* const manager = this->shared->lobby_manager;
        // (the getter is shared with other classes: CMemoryBlock::Size)
        if (manager->GetState() == mb::kStateCheckGroup) {
            if (!manager->GetStateGroup(0).IsJoined()) {
                return;
            }
        }
        if (this->shared->busy == 0) {
            Element()->PostCommand(mb::kCommandClose, 0u);
            return;
        }
        const auto* source =
            graphics->TextAddress(mb::kMessageText, mb::kAnyLanguage);
        msvc6::String text;
        if (source != nullptr) {
            text.FromText(source);
        }
        menu_thread->ShowMessageBox(&text, 1u);
    });
}

S3RE_METHOD(0x00443340, CLobbyDialog::ShowLobbyMessage);

}  // namespace s3re::game

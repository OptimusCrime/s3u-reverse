// The lobby dialog's zone switch (Menus::priv::CLobbyDialog,
// Dirk\LobbyDialogs.cpp; r18-part2). Thiscall, ret 4. Called by
// CLobbyDialog::OnChatCommandButton 0x446270. EAX: no caller uses it.
//
//   0x00447f00 CLobbyDialog::SetZone (zone):
//              - whether the element of the panel +0x2ac (virtual base
//                through its vbptr +0x2b0) is in the dialog's element
//                container +0x44 (when its count +0x58 is nonzero: virtual
//                slot 3 (&element, 0, &found)); remembered;
//              - the zone group +0x38 (CScreenGroup::ShowChild 0x417090)
//                shows the elements of +0x16c (always), +0xcc (zone 1),
//                +0x20c (zone 2), +0x2ac (zone 3), +0x34c (zone 4), +0x3ec
//                (zone 6);
//              - zone != 3: the text view +0x2608 cleared (0x420730), the
//                edit control +0x2a5c set to an empty text (built from ""
//                through two temporaries; allocator bytes: the low byte of
//                `zone`; CEditControl::SetText 0x418b40), the text split
//                (0x4020a0), erased (inlined) and freed;
//              - the zone buttons pressed (Lobby_SetButtonPressed 0x447ec0:
//                (1, zone, +0xfb0), (4, zone, +0x10d8), (6, zone, +0x116c),
//                (2, zone 2 and 3 count as 2, +0x1044));
//              - the panel +0x2ac wasn't in the container: looked up again
//                the same way (the element kept in `zone`'s argument slot);
//                when found, virtual slot 3 (0) of the edit control's
//                element (+0x2a60's virtual base) (probably: focus it).

#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/ui/lobby_dialog_layout.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

// ui/lobby_manager_members.cpp
std::uint32_t __stdcall Lobby_SetButtonPressed(std::uint32_t value, std::uint32_t selected, CImageButton* button);

namespace {

namespace sz {
constexpr std::uint32_t kZoneChat = 3;
constexpr std::uint32_t kZoneGroups = 2;
S3RE_CODE_CONSTANT std::uintptr_t kSetButtonPressed = S3RE_CODE(0x00447ec0, Lobby_SetButtonPressed);  // Lobby_SetButtonPressed (stdcall)
constexpr std::uint32_t kMemmove = 0x0061e860;
}  // namespace sz

// Whether `element` is among the dialog's children.
bool Contains(CLobbyDialog* self, ui::CScreenElement* element) {
    std::uint32_t found = 0;
    watcom::PtrVector& children = *self->children->Plain();
    return children.length != 0 &&
           watcom::VectorAt(children).Find(&element, 0u, &found) != 0;
}

}  // namespace

// Purpose: Switches the lobby dialog to another zone (rooms, groups, chat,
// games, game setup): shows that zone's panel, resets the chat input
// outside the chat zone and presses the matching tab button.
void __fastcall CLobbyDialog_SetZone(CLobbyDialog* self, void*, std::uint32_t zone) {
    const bool chatShown = Contains(self, self->chat_page.Element());
    ui::CScreenGroup* const group = self;
    group->ShowChild(1u, self->menu_page.Element());
    group->ShowChild(zone == 1 ? 1u : 0u, self->status_page.Element());
    group->ShowChild(zone == sz::kZoneGroups ? 1u : 0u, self->room_page.Element());
    group->ShowChild(zone == sz::kZoneChat ? 1u : 0u, self->chat_page.Element());
    group->ShowChild(zone == 4 ? 1u : 0u, self->game_page.Element());
    group->ShowChild(zone == 6 ? 1u : 0u, self->private_page.Element());
    if (zone != sz::kZoneChat) {
        // 0x44808b..0x4481ea: the chat view cleared, the input emptied.
        self->chat_view.Clear();
        msvc6::String text;
        text.allocator = static_cast<std::uint8_t>(zone);
        msvc6::String_Tidy(&text, nullptr, 0);  // (from "" through two empty temporaries)
        self->chat_edit.SetText(&text);
        msvc6::String_Split(&text, nullptr);
        const std::uint32_t npos = g_stringNpos.get();
        const std::uint32_t n = text.len < npos ? text.len : npos;
        if (n != 0) {
            S3RE_CALL(sz::kMemmove, msvc6::Crt_memmove)(text.ptr, text.ptr + n, text.len - n);
            const std::uint32_t rest = text.len - n;
            if (msvc6::String_Grow(&text, nullptr, rest, 0)) {
                text.len = rest;
                text.ptr[rest] = 0;
            }
        }
        msvc6::String_Tidy(&text, nullptr, 1);
    }
    const auto pressed = S3RE_CALL(sz::kSetButtonPressed, Lobby_SetButtonPressed);
    pressed(1, zone, &self->zone_buttons[0]);
    pressed(4, zone, &self->zone_buttons[2]);
    pressed(6, zone, &self->zone_buttons[3]);
    pressed(2, zone == sz::kZoneGroups || zone == sz::kZoneChat ? sz::kZoneGroups : zone, &self->zone_buttons[1]);
    if (!chatShown) {
        // 0x448251..0x4482af: when the chat panel is (now) in the container,
        // the chat input's element gets slot 3 (0).
        if (Contains(self, self->chat_page.Element())) {
            self->chat_edit.Element()->SetFocus(nullptr);
        }
    }
}

using SetZoneFn = std::uint32_t(__fastcall*)(CLobbyDialog* self, void* edx, std::uint32_t zone);

S3RE_HOOK(0x00447f00, CLobbyDialog_SetZone,decltype(&CLobbyDialog_SetZone), Original_CLobbyDialog_SetZone, CLobbyDialog_SetZone);

}  // namespace s3re::game::ui

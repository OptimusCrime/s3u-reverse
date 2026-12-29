// The lobby dialog's game option check boxes (Dirk\LobbyDialogs.cpp;
// r18-part2). Thiscall, ret 4. No direct callers (a handler slot).
//
//   0x00444b40 CLobbyDialog_OnOptionBox (element):
//              - checked = CButton::IsChecked (0x41a9a0) of
//                __RTDynamicCast(element, 0, 0x6976a0, 0x697e48, 0)
//                (0x61f9f0; the result is used unchecked);
//              - the element of check box k (+0x4d28 + 0x80 k, k = 0..8;
//                virtual base through the vbptr at +4): Lobby_SetFlagBits
//                (0x444b00)(&mask +0x5e9c, 1 << k, checked);
//              - the "none" button (+0x51a8): mask = 0, the nine boxes
//                unchecked (CButton::SetCheck 0x41aa20 (0)); the "all"
//                button (+0x5228): mask = 0x1ff, the nine boxes checked;
//              - then (any element) under the menu shared data's CLock
//                (+0xc8): lobby manager (+0x164)->SetOptionMask(mask)
//                (0x457030), the game config (g_config) 0x413b70(mask).
//                EAX: ~CLock's.

#include "game/framework/framework_layout.h"
#include "msvc6/dynamic_cast.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/net/menu_shared_lock.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/vtables.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_members.cpp
std::uint32_t __stdcall Lobby_SetFlagBits(std::uint32_t* flags, std::uint32_t bits, std::uint32_t set);
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_rtti.cpp
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace ob {
constexpr std::int32_t kBoxCount = 9;
constexpr std::uint32_t kAllOptions = 0x1ff;
constexpr std::uint32_t kDynamicCast = 0x0061f9f0;    // __RTDynamicCast (cdecl)
const msvc6::rtti::TypeDescriptor* const& kSourceType = type_descriptor::kCScreenElement;  // the element's type
const msvc6::rtti::TypeDescriptor* const& kButtonType = type_descriptor::kCButton;
constexpr std::uint32_t kSetFlagBits = 0x00444b00;    // Lobby_SetFlagBits (stdcall)
}  // namespace ob

void CheckAll(CLobbyDialog* self, std::uint32_t check) {
    for (auto& box : self->filter_buttons) {
        box.SetChecked(check);
    }
}

}  // namespace

// Purpose: Reacts to the lobby dialog's game option check boxes (and the
// "none"/"all" buttons): updates the option mask and passes it to the
// lobby manager and the game configuration.
void __fastcall CLobbyDialog_OnOptionBox(CLobbyDialog* self, void*, s3re::game::ui::CScreenElement* element) {
    auto* const button = msvc6::DynamicCast<CButton>(element, ob::kSourceType, ob::kButtonType);
    const auto checked = button->IsChecked();
    bool done = false;
    for (std::int32_t k = 0; k < ob::kBoxCount && !done; ++k) {
        if (element == self->filter_buttons[k].Element()) {
            S3RE_CALL(ob::kSetFlagBits, Lobby_SetFlagBits)(&self->option_mask, 1u << k, checked);
            done = true;
        }
    }
    if (!done) {
        if (element == self->none_button.Element()) {
            self->option_mask = 0;
            CheckAll(self, 0);
        } else if (element == self->all_button.Element()) {
            self->option_mask = ob::kAllOptions;
            CheckAll(self, 1);
        }
    }
    WithSharedLock(self->shared, [&] {
        self->shared->lobby_manager->SetOptionMask(self->option_mask);
        g_config.get().SetLobbyValue68(self->option_mask);
    });
}

using OptionBoxFn = std::uint32_t(__fastcall*)(CLobbyDialog* self, void* edx, std::uint32_t element);

S3RE_HOOK(0x00444b40, CLobbyDialog_OnOptionBox, decltype(&CLobbyDialog_OnOptionBox), Original_LobbyDialog_OnOptionBox,
          CLobbyDialog_OnOptionBox);

}  // namespace s3re::game::ui

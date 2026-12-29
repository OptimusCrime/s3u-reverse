// The main menu's "Single Player" button (Dirk\netdialogs.cpp; r19-part4).
//
// Menus::priv::CMainMenu::OnSinglePlayerButton (0x00475e40; was
//   Unknown_sub_475e40; our name): (sender) ret 4, thiscall, the button
//   functor (re/ui_classes.md). CheckSerialNumber 0x476920; true:
//   PostCommand(6, 0) 0x416140 on the menu's CScreenElement virtual base
//   (vbptr +4). EAX: PostCommand's, or CheckSerialNumber's (AL 0).
//   (The Ghidra function list also gives this start 0x423 instructions:
//   those belong to the LAN button's functor 0x475e70, which follows.)

#include "game/call.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/main_menu_serial.cpp
std::uint32_t __fastcall CMainMenu_CheckSerialNumber(CMainMenu* self, void*);
// ui/ui_group_children.cpp

namespace {

constexpr std::uintptr_t kCheckSerialNumber = 0x00476920;  // CMainMenu::CheckSerialNumber
constexpr std::uintptr_t kPostCommand = 0x00416140;        // CScreenElement::PostCommand
constexpr std::uint32_t kCommandSinglePlayer = 6;          // probably the dialog result "single player"

using SerialFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);  // AL; EAX kept as is

}  // namespace

// Purpose: Opens the single player menu from the main menu once the serial
// number has been checked.
std::uint32_t __fastcall CMainMenu_OnSinglePlayerButton(CMainMenu* self, void* /*edx*/,
                                                      std::uintptr_t /*sender*/) {
    const std::uint32_t serial = self->CheckSerialNumber();
    if (static_cast<std::uint8_t>(serial) == 0) {
        return serial;
    }
    return self->Element()->PostCommand(kCommandSinglePlayer, 0);
}

using OnSinglePlayerButtonFn = std::uint32_t(__fastcall*)(CMainMenu* self, void* edx, std::uintptr_t sender);
S3RE_HOOK(0x00475e40, CMainMenu_OnSinglePlayerButton, decltype(&CMainMenu_OnSinglePlayerButton), Original_CMainMenu_OnSinglePlayerButton,
          CMainMenu_OnSinglePlayerButton);

}  // namespace s3re::game

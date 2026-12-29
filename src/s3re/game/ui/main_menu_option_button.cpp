// The main menu's check button at +0x318 (Dirk\netdialogs.cpp; r19-part4).
//
// Menus::priv::CMainMenu::OnOptionButton (0x00475640; was
//   Unknown_sub_475640; our name): (sender) ret 4, thiscall, the button's
//   functor (re/ui_classes.md "button +0x318"). GameConfig::SetByte189
//   0x414040 (g_config) = CButton::IsChecked 0x41a9a0 of the button; then
//   by the new value (GetMemberByte189 0x414030):
//   - set: message text 0x90172, label text 0x90170;
//   - clear: message text 0x90173, label text 0x90171.
//   Each text comes from CGraphicsData::TextAddress 0x5faaa0 ([this+0xc4];
//   (id, -1)) into a string: _Tidy(false) 0x402170, and for a non-null
//   text a temporary built from it (set branch's message: _Tidy(false) +
//   assign(text, strlen) 0x4021c0; the others: string(text) 0x407a50), a
//   second temporary substr(0, npos) 0x4078a0 of it, assign(x, 0, npos)
//   0x401d60, both temporaries _Tidy(true) (the second first). The message
//   goes to Menus::CDrawThread::ShowMessageBox 0x496d50 ([this+0xc0];
//   (&message, 1)), the label to CTextButton::SetText 0x41b810 of the
//   button; each string then erase(0, npos) 0x407b10 and _Tidy(true).
//   EAX: the last _Tidy's.
// The allocator bytes of the strings are two uninitialized stack bytes in
// the original (0 in ours); they never leave the function
// (docs/reimplementation_notes.md, "Uninitialized stack data in general").
// Unwinding: none of the string callees throws (S3.EXE's operator new
// returns null); an exception from ShowMessageBox or SetText would leave
// the current string to the original's unwinding (~string), ours too
// (__finally).

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config_fields.cpp
void __fastcall GameConfig_SetByte189(GameConfig* self, void*, std::uint32_t value);
// framework/folded_getters.cpp
// framework/game_config_fields.cpp
void __fastcall GameConfig_SetByte189(GameConfig* self, void*, std::uint32_t value);
// graphics/graphics_helpers.cpp
// ui/menu_thread_members.cpp
// ui/ui_dialog_setters.cpp
std::uint8_t __fastcall CButton_IsChecked(CButton* self, void*);
// ui/ui_text_button_text.cpp
std::uint32_t __fastcall CTextButton_SetText(ui::CTextButton* self, void*, const msvc6::String* text);

namespace {

using msvc6::String;

constexpr std::uintptr_t kIsChecked = 0x0041a9a0;       // CButton::IsChecked
constexpr std::uintptr_t kSetByte189 = 0x00414040;      // GameConfig::SetByte189
constexpr std::uintptr_t kGetByte189 = 0x00414030;      // GetMemberByte189
constexpr std::uintptr_t kTextAddress = 0x005faaa0;     // CGraphicsData::TextAddress
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;  // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kSetText = 0x0041b810;         // CTextButton::SetText

constexpr std::uint32_t kTextMessageSet = 0x90172;  // raw-ok: a text id
constexpr std::uint32_t kTextLabelSet = 0x90170;  // raw-ok: a text id
constexpr std::uint32_t kTextMessageClear = 0x90173;  // raw-ok: a text id
constexpr std::uint32_t kTextLabelClear = 0x90171;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;  // TextAddress's second argument
constexpr std::uint32_t kMessageBoxOk = 1;
constexpr std::uint32_t kWhole = 0xFFFFFFFFu;  // substr length (a literal, not the npos global)

enum class Build { Assign, Construct };

// target = string(text) through two temporaries (the original's inlined
// string(const char*) and copy), target empty for a null text.
void SetFromText(String* target, const char* text, Build build) {
    const std::uint8_t allocator = 0;  // uninitialized stack bytes in the original (header)
    target->allocator = allocator;
    target->Tidy(0);
    if (text == nullptr) {
        return;
    }
    String first;
    if (build == Build::Assign) {
        first.allocator = allocator;
        first.Tidy(0);
        first.AssignChars(text,
                                                           static_cast<std::uint32_t>(std::strlen(text)));
    } else {
        first.FromText(text, &allocator);
    }
    String second;
    const String* copy =
        second.FromSubstr(&first, 0, kWhole, &allocator);
    target->AssignSubstr(copy, 0, g_stringNpos.get());
    second.Tidy(1);
    first.Tidy(1);
}

void Free(String* s) {
    s->Erase(0, g_stringNpos.get());
    s->Tidy(1);
}

const char* Text(const CMainMenu* menu, std::uint32_t id) {
    return (menu->graphics)->TextAddress(id, kAnyRace);
}

}  // namespace

// Purpose: Toggles a configuration option (GameConfig byte +0x189) from a
// main menu check button and tells the player about it in a message box,
// relabelling the button.
void __fastcall CMainMenu_OnOptionButton(CMainMenu* self, void* /*edx*/, std::uintptr_t /*sender*/) {
    CMainMenu* const menu = self;
    ui::CTextButton* button = &self->option_button;
    GameConfig* config = &g_config.get();
    config->SetByte189(
        button->IsChecked());
    const bool set = config->GetByte189() != 0;
    String message;
    SetFromText(&message, Text(menu, set ? kTextMessageSet : kTextMessageClear),
                set ? Build::Assign : Build::Construct);
    S3RE_TRY {
        (menu->draw_thread)
            ->ShowMessageBox(&message,
                             kMessageBoxOk);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            message.Destroy();
        }
    } S3RE_END;
    Free(&message);
    String label;
    SetFromText(&label, Text(menu, set ? kTextLabelSet : kTextLabelClear), Build::Construct);
    S3RE_TRY {
        button->SetText(&label);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            label.Destroy();
        }
    } S3RE_END;
    Free(&label);
}

using OnOptionButtonFn = std::uint32_t(__fastcall*)(CMainMenu* self, void* edx, std::uintptr_t sender);
S3RE_HOOK(0x00475640, CMainMenu_OnOptionButton,decltype(&CMainMenu_OnOptionButton), Original_CMainMenu_OnOptionButton,
          CMainMenu_OnOptionButton);

}  // namespace s3re::game

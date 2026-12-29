// Menus::priv::CLogonDialog::LogOn (0x0043a130, Dirk\LobbyDialogs.cpp; was
// Lobby_sub_43a130): thiscall (std::uint32_t arg) ret 4, void. Called by
// the logon dialog's members 0x439c20 / 0x439ec0 when the player logs on
// to the internet lobby.
//
//   serial = "" (allocator: arg's low byte);
//   name (+0xd0) = the name edit's text (+0x1bc, CEditControl::GetText
//     0x418a10; the temporary erased 0x407b10 and freed);
//   password (+0xe0) = the password edit's text (+0x24c; inline destroy);
//   serial = Lobby_AskSerial(this) (0x439540; inline destroy);
//   remember = the check box (+0x498) IsChecked (0x41a9a0);
//   if serial.compare(0, len, "", 0) (0x40a140) != 0:
//     if arg == the address of the virtual base at +0x2e0:
//       arg's low byte = 1; a CCreatePlayerDialog (operator new 0x4ac,
//       0x43bf90 (+0xc4, +0xc8, 1); null: ThrowOutOfMemory("lpDialog",
//       LobbyDialogs.cpp, 304)); its SetNameText(name) (0x43c440); unless
//       the menu thread's (+0xc8) RunModalDialog (0x496cd0) answers 2:
//       done (the dialog is not deleted); else its GetTexts(name,
//       password) (0x43c460);
//     else arg's low byte = 0;
//     g_config.SetString14(name) (0x412130), SetByte24(remember)
//     (0x412280); a CLogonStatusDialog (operator new 0x244, 0x43a5a0
//     (+0xc4, +0xc8, +0xc0, &name, &password, arg, remember, 1); null:
//     ThrowOutOfMemory("lpStatusDialog", LobbyDialogs.cpp, 323));
//     result = RunModalDialog of it; it is deleted (through its virtual
//     base: slot 0 with 1); result 2: g_config.SetLobbyLogin(1, name,
//     password, remember) (0x412380); result 1: done; otherwise (and
//     after 2) the dialog's own virtual base posts the result
//     (CScreenElement::PostCommand 0x416140 (result, 0)).
//   serial destroyed (inline).
//
// Known difference (uninitialized stack data): `remember` is IsChecked's AL
// stored into the low byte of an uninitialized frame dword (0x43a2e5) and
// passed on as that whole dword; ours has 0 in the upper bytes (the callees
// store / test the low byte only).
//
// Not mirrored: the original's unwind actions for the string temporaries
// (states 1..6; GetText / Lobby_AskSerial / the assignments do not throw
// game exceptions). Mirrored: the serial's destruction and the operator
// delete of a dialog whose constructor throws.

#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/controls_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/throw.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/leftover_register.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_dialog_members.cpp
// ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config_fields.cpp
// framework/game_config_lobby.cpp
// framework/string_members.cpp
void __fastcall SetStringMember14_412130(s3re::game::GameConfig* self, void*, const msvc6::String* x);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/lobby_serial_prompt.cpp
msvc6::String* __fastcall Lobby_AskSerial(s3re::game::CLogonDialog* self, void*, msvc6::String* result);
// ui/menu_thread_members.cpp
// ui/ui_dialog_setters.cpp
std::uint8_t __fastcall CButton_IsChecked(CButton* self, void*);
// ui/ui_group_children.cpp
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(ui::CEditControl* self, void*, msvc6::String* result);

namespace {

using msvc6::String;

constexpr std::uintptr_t kAskSerial = 0x00439540;            // Lobby_AskSerial (string by value)
constexpr std::uintptr_t kEditGetText = 0x00418a10;          // CEditControl::GetText (string by value)
constexpr std::uintptr_t kIsChecked = 0x0041a9a0;            // CButton::IsChecked
constexpr std::uintptr_t kCompare = 0x0040a140;              // std::string::compare(pos, n, s, n2)
S3RE_CODE_CONSTANT std::uintptr_t kCreatePlayerDialog = S3RE_CODE(0x0043bf90, CCreatePlayerDialog_Construct);   // CCreatePlayerDialog::CCreatePlayerDialog
constexpr std::uintptr_t kSetNameText = 0x0043c440;          // CCreatePlayerDialog::SetNameText
constexpr std::uintptr_t kGetTexts = 0x0043c460;             // CCreatePlayerDialog::GetTexts
constexpr std::uintptr_t kRunModalDialog = 0x00496cd0;       // Menus::CDrawThread::RunModalDialog
constexpr std::uintptr_t kSetString14 = 0x00412130;          // SetStringMember14_412130 (the config's login name)
constexpr std::uintptr_t kSetByte24 = 0x00412280;            // GameConfig::SetByte24
constexpr std::uintptr_t kSetLobbyLogin = 0x00412380;        // GameConfig::SetLobbyLogin
S3RE_CODE_CONSTANT std::uintptr_t kLogonStatusDialog = S3RE_CODE(0x0043a5a0, CLogonStatusDialog_Construct);    // CLogonStatusDialog::CLogonStatusDialog
constexpr std::uintptr_t kPostCommand = 0x00416140;          // CScreenElement::PostCommand
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory (fastcall name, file; line)

constexpr std::uint32_t kCreatePlayerDialogBytes = 0x4ac;
constexpr std::uint32_t kLogonStatusDialogBytes = 0x244;
constexpr std::uint32_t kCreatePlayerLine = 304;
constexpr std::uint32_t kStatusDialogLine = 323;
constexpr std::uint32_t kModalOk = 2;
constexpr std::uint32_t kModalCancel = 1;

void ThrowOutOfMemory(const char* name, std::uint32_t line) {
    S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(name, texts::kLobbyDialogsFile.c_str(), line);
}

template <typename Dialog, typename... Args>
Dialog* ConstructDialog(void* memory, Args... args) {
    Dialog* dialog = nullptr;
    S3RE_TRY {
        dialog = static_cast<Dialog*>(memory)->Construct(args...);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::GameOperatorDelete(memory);
        }
    } S3RE_END;
    return dialog;
}

// operator new (the dialog with its virtual base) and the constructor; the
// memory is freed again when the constructor throws (the original's unwind
// states 7 / 8).
template <typename Dialog, typename... Args>
Dialog* NewDialog(Args... args) {
    void* memory = msvc6::GameOperatorNew(sizeof(ui::WithElement<Dialog>));
    if (memory == nullptr) {
        return nullptr;
    }
    return ConstructDialog<Dialog>(memory, args...);
}
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CCreatePlayerDialog>) == kCreatePlayerDialogBytes);
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CLogonStatusDialog>) == kLogonStatusDialogBytes);

// target = edit's text (0x418a10), the temporary freed with `erase`
// (the name: erase 0x407b10 and _Tidy) or destroyed inline.
void CopyEditText(ui::CEditControl* edit, String* target, bool eraseOutOfLine) {
    String temp{};
    const String* text = edit->GetText(&temp);
    msvc6::String_AssignSubstr(target, nullptr, text, 0, g_stringNpos.get());
    if (eraseOutOfLine) {
        framework::CallEraseAndFree(&temp);
    } else {
        msvc6::String_Destroy(&temp, nullptr);
    }
}

void LogOn(CLogonDialog* d, String* serial, const ui::CScreenElement* sender) {
    CopyEditText(&d->name_edit, &d->name, true);
    CopyEditText(&d->password_edit, &d->password, false);
    {
        String temp{};
        const auto* text = S3RE_CALL(kAskSerial, Lobby_AskSerial)(d, nullptr, &temp);
        msvc6::String_AssignSubstr(serial, nullptr, text, 0, g_stringNpos.get());
        msvc6::String_Destroy(&temp, nullptr);
    }
    const std::uint32_t remember = d->remember_box.IsChecked();
    if (static_cast<std::uint32_t>(serial->CompareChars(0, serial->len, texts::kEmpty.c_str(), 0)) == 0) {
        return;
    }
    // The original keeps "a new player" in the low byte of the argument's
    // stack slot.
    const bool newPlayer = sender == d->log_on_button.Element();
    if (newPlayer) {
        auto* const dialog = NewDialog<CCreatePlayerDialog>(d->graphics, d->draw_thread, 1u);
        if (dialog == nullptr) {
            ThrowOutOfMemory(texts::kLpDialog.c_str(), kCreatePlayerLine);
        }
        dialog->SetNameText(&d->name);
        if (d->draw_thread->RunModalDialog(dialog) != kModalOk) {
            return;
        }
        dialog->GetTexts(&d->name, &d->password);
    }
    g_config->SetPlayerName(&d->name);
    g_config.get().SetByte24(remember);
    auto* const dialog = NewDialog<CLogonStatusDialog>(d->graphics, d->draw_thread, d->shared, &d->name, &d->password,
                                                       msvc6::ByteOverLeftover(sender, newPlayer ? 1 : 0), remember, 1u);
    if (dialog == nullptr) {
        ThrowOutOfMemory(texts::kLpStatusDialog.c_str(), kStatusDialogLine);
    }
    const std::uint32_t result = d->draw_thread->RunModalDialog(dialog);
    if (dialog != nullptr) {
        delete dialog->Element();
    }
    if (result == kModalOk) {
        g_config.get().SetLobbyLogin(1, &d->name, &d->password, remember);
    } else if (result == kModalCancel) {
        return;
    }
    d->Element()->PostCommand(result, 0);
}

}  // namespace

// Purpose: Logs on to the internet lobby with the name and password typed
// into the logon dialog: asks for the serial, maybe creates a new player
// first, then shows the logon status dialog and remembers the login.
void __fastcall CLogonDialog_LogOn(CLogonDialog* self, void*, ui::CScreenElement* sender) {
    String serial{};
    framework::MakeEmpty(&serial, msvc6::AllocatorByteFrom(sender));
    S3RE_TRY {
        LogOn(self, &serial, sender);
    } S3RE_FINALLY {
        msvc6::String_Destroy(&serial, nullptr);
    } S3RE_END;
}

using LogOnFn = decltype(&CLogonDialog_LogOn);
S3RE_HOOK(0x0043a130, CLogonDialog_LogOn, decltype(&CLogonDialog_LogOn), Original_CLogonDialog_LogOn, CLogonDialog_LogOn);

}  // namespace s3re::game

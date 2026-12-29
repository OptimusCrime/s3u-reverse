// The confirm functors of the lobby's create-group and create-player dialogs
// (Dirk\LobbyDialogs.cpp; r18-part1).
//
// CCreateGroupDialog_OnConfirm (0x0043e510, was Lobby_sub_43e510): (sender)
//   ret 4, thiscall; registered as a functor by the constructor
//   (0x43e0be). The group name (the edit control at +0xc8,
//   CEditControl::GetText 0x418a10 into a local) is compared with ""
//   (compare(0, length, "", 0) 0x40a140 on the string GetText returned:
//   equal only when the name is empty); the local is destroyed inline
//   (_Split 0x4020a0, erase(0, npos) with memmove/_Grow/_Eos, _Tidy(true)
//   0x402170).
//   - Empty name: the text 0x90020 (CGraphicsData::TextAddress 0x5faaa0 on
//     +0xc4, all variants) is copied into a local String through two
//     temporaries (assign(s, n) 0x4021c0; assign(x, 0, -1) 0x401d60; the
//     local assign(x, 0, npos); the second and then the first temporary
//     freed with _Tidy(true)), no text: the local stays empty; the menu
//     thread (+0xc0) shows it (Menus::CDrawThread::ShowMessageBox 0x496d50
//     (&text, 1)), then erase(0, npos) 0x407b10 and _Tidy(true).
//   - Otherwise: PostCommand(2, 0) (0x416140) to the dialog's element (the
//     virtual base: this + 4 + vbtable[1]).
//   EAX: what the last call left (_Tidy's, or PostCommand's).
//   The allocator bytes of the locals are uninitialized stack bytes in the
//   original (0 in ours); they never leave the function
//   (docs/reimplementation_notes.md, "Uninitialized stack data in general").
//
// CCreatePlayerDialog_OnConfirm (0x0043c670, was Lobby_sub_43c670): (sender)
//   ret 4, thiscall; the same for the player account dialog. The name edit
//   (+0xc8) and then the password edit (+0x158) are read (GetText into a
//   local) and compared with "" (compare(const char*) 0x40a0e0); the local
//   destroyed with erase(0, npos) 0x407b10 and _Tidy(true). Empty name:
//   message 0x90070, empty password: message 0x90071 (built as above, but
//   the temporaries constructed: string(const char*, alloc) 0x407a50 and
//   string(x, 0, -1, alloc) 0x4078a0; shown, erase, _Tidy(true)).
//   Otherwise the repetition (+0x1e8) and the password are read again (in
//   that order) and compared (compare(const string&) 0x441690 on the
//   password); both locals destroyed (password first). Equal: PostCommand
//   (2, 0) to the virtual base; different: message 0x90072 into a local
//   made by string(alloc) 0x407880, shown, destroyed (~string 0x401b60).
//   The allocator arguments are uninitialized stack bytes in the original
//   (a 0 byte in ours), copied only into locals that never leave.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
// msvc6/string_search.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/graphics_helpers.cpp
// ui/menu_thread_members.cpp
// ui/ui_group_children.cpp
// ui/ui_text_getters.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kEditGetText = 0x00418a10;    // CEditControl::GetText(result) (ours)
constexpr std::uintptr_t kTextAddress = 0x005faaa0;    // CGraphicsData::TextAddress (ours)
constexpr std::uintptr_t kShowMessageBox = 0x00496d50; // Menus::CDrawThread::ShowMessageBox (ours)
constexpr std::uintptr_t kPostCommand = 0x00416140;    // CScreenElement::PostCommand (ours)
constexpr std::uint32_t kEmptyNameText = 0x90020;  // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::int32_t kAllVariants = -1;
constexpr std::uint32_t kAll = 0xffffffffu;  // the literal -1 the original pushes as n
constexpr std::uint32_t kShowFlag = 1;       // ShowMessageBox's second argument
constexpr std::uint32_t kConfirmCommand = 2;  // PostCommand(2, 0): the dialog's OK result
constexpr std::uint8_t kAllocator = 0;        // uninitialized stack bytes in the original

void Tidy(String* s, bool built) {
    s->Tidy(static_cast<std::uint32_t>(built ? 1 : 0));
}

void Empty(String* s) {
    s->allocator = kAllocator;
    Tidy(s, false);
}

// Whether the name typed into the edit control is empty (the local copy
// destroyed inline: erase(0, npos), _Tidy(true)).
bool NameIsEmpty(CCreateGroupDialog* dialog) {
    String name;
    String* text = dialog->name_edit.GetText(&name);
    const char* empty = texts::kEmpty.c_str();
    const bool isEmpty = text->CompareChars(0, text->len, empty, msvc6::detail::Length(empty)) == 0;
    msvc6::detail::Erase(&name, 0, msvc6::detail::Npos());
    Tidy(&name, true);
    return isEmpty;
}

}  // namespace

// Purpose: The OK button of the dialog that creates a lobby group: with no
// group name typed it shows a message (probably "enter a name"), otherwise
// it closes the dialog with the OK result.
void __fastcall CCreateGroupDialog_OnConfirm(CCreateGroupDialog* self, void*, std::uintptr_t) {
    CCreateGroupDialog* const dialog = self;
    if (!NameIsEmpty(dialog)) {
        dialog->Element()->PostCommand(kConfirmCommand, 0);
        return;
    }
    const char* text =
        (dialog->graphics)
                                          ->TextAddress(kEmptyNameText, static_cast<std::uint32_t>(kAllVariants));
    String message;
    Empty(&message);
    if (text != nullptr) {
        String first;
        Empty(&first);
        first.AssignChars(text, msvc6::detail::Length(text));
        String second;
        Empty(&second);
        second.AssignSubstr(&first, 0, kAll);
        message.AssignSubstr(&second, 0, msvc6::detail::Npos());
        Tidy(&second, true);
        Tidy(&first, true);
    }
    (dialog->owner)
        ->ShowMessageBox(&message,
                         kShowFlag);
    message.Erase(0, msvc6::detail::Npos());
    Tidy(&message, true);
}

namespace {

constexpr std::uint32_t kEmptyPlayerNameText = 0x90070;  // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::uint32_t kEmptyPasswordText = 0x90071;    // raw-ok: a text id
constexpr std::uint32_t kPasswordMismatchText = 0x90072; // raw-ok: a text id

const std::uint8_t kAllocatorByte = kAllocator;  // the allocator argument (an uninitialized stack byte)

// Whether the edit control's text is empty (compare(""); the local
// destroyed with erase(0, npos) and _Tidy(true)).
bool EditIsEmpty(ui::CEditControl* edit) {
    String local;
    String* text =
        edit->GetText(&local);
    const bool isEmpty = text->CompareText(texts::kEmpty.c_str()) == 0;
    local.Erase(0, msvc6::detail::Npos());
    Tidy(&local, true);
    return isEmpty;
}

// `text` copied into `message` through two constructed temporaries.
void CopyTextInto(String* message, const char* text) {
    String first;
    first.FromText(text, &kAllocatorByte);
    String second;
    second.FromSubstr(&first, 0, kAll, &kAllocatorByte);
    message->AssignSubstr(&second, 0, msvc6::detail::Npos());
    Tidy(&second, true);
    Tidy(&first, true);
}

const char* PlayerText(CCreatePlayerDialog* dialog, std::uint32_t id) {
    return (dialog->graphics)
                                             ->TextAddress(id, static_cast<std::uint32_t>(kAllVariants));
}

// The empty-name and empty-password messages: the local emptied by
// _Tidy(false), shown, erase(0, npos), _Tidy(true).
void ShowEmptyFieldMessage(CCreatePlayerDialog* dialog, std::uint32_t id) {
    const char* text = PlayerText(dialog, id);
    String message;
    Empty(&message);
    if (text != nullptr) {
        CopyTextInto(&message, text);
    }
    (dialog->owner)
        ->ShowMessageBox(&message,
                         kShowFlag);
    message.Erase(0, msvc6::detail::Npos());
    Tidy(&message, true);
}

// Whether the password and its repetition differ (repetition read first).
bool PasswordsDiffer(CCreatePlayerDialog* dialog) {
    String repeat;
    String* repeatText = dialog->repeat_edit.GetText(&repeat);
    String password;
    String* passwordText = dialog->password_edit.GetText(&password);
    const bool differ = passwordText->Compare(repeatText) != 0;
    password.Erase(0, msvc6::detail::Npos());
    Tidy(&password, true);
    repeat.Erase(0, msvc6::detail::Npos());
    Tidy(&repeat, true);
    return differ;
}

}  // namespace

// Purpose: The OK button of the dialog that creates a lobby player account:
// complains about an empty name, an empty password or a mistyped password
// repetition, otherwise closes the dialog with the OK result.
void __fastcall CCreatePlayerDialog_OnConfirm(CCreatePlayerDialog* self, void*, std::uintptr_t) {
    CCreatePlayerDialog* const dialog = self;
    if (EditIsEmpty(&dialog->name_edit)) {
        ShowEmptyFieldMessage(dialog, kEmptyPlayerNameText);
        return;
    }
    if (EditIsEmpty(&dialog->password_edit)) {
        ShowEmptyFieldMessage(dialog, kEmptyPasswordText);
        return;
    }
    if (!PasswordsDiffer(dialog)) {
        dialog->Element()->PostCommand(kConfirmCommand, 0);
        return;
    }
    const char* text = PlayerText(dialog, kPasswordMismatchText);
    String message;
    message.Default(&kAllocatorByte);
    if (text != nullptr) {
        CopyTextInto(&message, text);
    }
    (dialog->owner)
        ->ShowMessageBox(&message,
                         kShowFlag);
    message.Destroy();
}

using FunctorFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t sender);
S3RE_HOOK(0x0043e510, CCreateGroupDialog_OnConfirm,decltype(&CCreateGroupDialog_OnConfirm), Original_CCreateGroupDialog_OnConfirm,
          CCreateGroupDialog_OnConfirm);
S3RE_HOOK(0x0043c670, CCreatePlayerDialog_OnConfirm,decltype(&CCreatePlayerDialog_OnConfirm), Original_CCreatePlayerDialog_OnConfirm,
          CCreatePlayerDialog_OnConfirm);

}  // namespace s3re::game

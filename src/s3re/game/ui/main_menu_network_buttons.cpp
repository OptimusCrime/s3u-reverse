// The main menu's network buttons (Dirk\netdialogs.cpp; wip/b1-part3; the
// starts Ghidra missed, re/extra_functions.tsv). thiscall, (sender) ret 4,
// the functors of the LAN and Internet buttons (CMainMenu's constructor
// 0x475170).
//
// CMainMenu::OnLanButton (0x00475e70): with DirectPlay (GameConfig::
//   HasDirectPlay 0x4120e0 on g_config): CheckSerialNumber 0x476920 and,
//   when it passes, PostCommand(7, 0) 0x416140 on the menu's CScreenElement
//   virtual base (vbptr +4); EAX = PostCommand's, or the check's when it
//   fails. Without: the text 0x90016 (CGraphicsData::TextAddress 0x5faaa0
//   on +0xc4, (id, -1)) shown in a message box:
//   - a string `message` (_Tidy(false) 0x402170); for a non-null text a
//     string s1 = text (_Tidy(false), assign(text, strlen) 0x4021c0), a
//     copy s2 (_Tidy(false), assign(s1, 0, -1) 0x401d60), message =
//     assign(s2, 0, npos), s2 _Tidy(true), s1 released inline (the
//     reference count byte before the characters: 0 or 0xff -> operator
//     delete 0x61e4ef, otherwise decremented; then its fields 0: the same
//     as _Tidy(true));
//   - Menus::CDrawThread::ShowMessageBox 0x496d50 on +0xc0 (&message, 1);
//   - message erased inline (erase(0, npos) with _Split inlined: a shared
//     buffer (count not 0 or 0xff) _Tidy(true) and assign(old, strlen);
//     n = min(npos, length); n > 0: memmove 0x61e860, _Grow(length - n,
//     false) 0x401f80, true: length set, terminated), then its buffer released
//     inline without clearing the fields. EAX: 0 without a buffer,
//     operator delete's, or the buffer address with its low byte replaced
//     by the decremented count.
// CMainMenu::OnInternetButton (0x004760b0): without GameConfig::Byte39
//   0x412100 (probably "Internet play available"): the text 0x900db the
//   same way, but its copy made by string(s1, 0, -1, &allocator) 0x4078a0,
//   message erased (inline, as in OnLanButton, but through _Split 0x4020a0
//   and _Eos 0x401f60) and _Tidy(true); EAX _Tidy's.
//   With it: as OnLanButton with command 8, the text 0x90016 (s1 and s2
//   both _Tidy(true), s2 first) and, after the message box, erase and
//   _Tidy(true) as before.
// Unwinding: only the stubbed-out callees could throw (S3.EXE's operator
// new returns null); ours destroys the live strings like the original's
// states (~string 0x401b60).

#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "msvc6/string.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/crt_heap.cpp
std::uint32_t Crt_OperatorDelete(void* block);
// msvc6/crt_strings.cpp
void* Crt_memmove(void* to, const void* from, std::size_t n);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here.
// framework/game_config_fields.cpp
// graphics/graphics_helpers.cpp
// ui/main_menu_serial.cpp
// ui/menu_thread_members.cpp
// ui/ui_group_children.cpp

namespace {

using msvc6::String;

constexpr std::uint32_t kCommandLan = 7;       // PostCommand's command (the main menu's result)
constexpr std::uint32_t kCommandInternet = 8;
constexpr std::uint32_t kTextNoDirectPlay = 0x90016;  // raw-ok: a text id (probably "DirectPlay is missing")
constexpr std::uint32_t kTextNoInternet = 0x900db;    // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;  // TextAddress's second argument
constexpr std::uint32_t kMessageBoxOk = 1;

// The text in a message box.
void ShowText(const CMainMenu* menu, std::uint32_t textId) {
    String message;
    if (const char* const text = menu->graphics->TextAddress(textId, kAnyRace)) {
        message.FromText(text);
    }
    menu->draw_thread->ShowMessageBox(&message, kMessageBoxOk);
}

// With DirectPlay: the serial number check, then the menu's command.
std::uint32_t StartNetwork(CMainMenu* self, std::uint32_t command) {
    const std::uint32_t serial =
        self->CheckSerialNumber();
    if ((serial & 0xff) == 0) {
        return serial;
    }
    return self->Element()->PostCommand(command, 0);
}

// A configuration getter's flag (AL).
bool ConfigFlag(std::uint32_t value) {
    return (value & 0xff) != 0;
}

}  // namespace

// Purpose: The main menu's LAN button: opens the network game screens when
// DirectPlay is installed and the serial number is accepted, otherwise
// says (probably) that DirectPlay is missing.
std::uint32_t CMainMenu::OnLanButton(ui::CScreenElement*/*sender*/) {
    if (ConfigFlag(g_config.get().HasDirectPlay())) {
        return StartNetwork(this, kCommandLan);
    }
    ShowText(this, kTextNoDirectPlay);
    return 0;
}

// Purpose: The main menu's Internet button: as the LAN button, but only
// when Internet play is enabled in the configuration (otherwise a message).
void CMainMenu::OnInternetButton(ui::CScreenElement*/*sender*/) {
    if (!ConfigFlag(g_config.get().Byte39())) {
        ShowText(this, kTextNoInternet);
    } else if (ConfigFlag(g_config.get().HasDirectPlay())) {
        StartNetwork(this, kCommandInternet);
    } else {
        ShowText(this, kTextNoDirectPlay);
    }
}

S3RE_METHOD(0x00475e70, CMainMenu::OnLanButton);
S3RE_METHOD(0x004760b0, CMainMenu::OnInternetButton);

}  // namespace s3re::game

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
// The allocator bytes of message, s1 and s2 are uninitialized frame bytes
// in the original (0 in ours); they never leave the function
// (docs/reimplementation_notes.md, "Uninitialized stack data in general").
// Unwinding: only the stubbed-out callees could throw (S3.EXE's operator
// new returns null); ours destroys the live strings like the original's
// states (~string 0x401b60).

#include "game/call.h"
#include "msvc6/leftover_register.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
// msvc6/string.cpp
bool __fastcall String_Grow(String* self, void*, std::uint32_t n, std::uint32_t trim);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_Byte39(const GameConfig* self, void*);
std::uint32_t __fastcall GameConfig_HasDirectPlay(const GameConfig* self, void*);
// graphics/graphics_helpers.cpp
// ui/main_menu_serial.cpp
// ui/menu_thread_members.cpp
// ui/ui_group_children.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kHasDirectPlay = 0x004120e0;      // GameConfig::HasDirectPlay
constexpr std::uintptr_t kInternetAllowed = 0x00412100;    // GameConfig::Byte39
constexpr std::uintptr_t kCheckSerialNumber = 0x00476920;  // CMainMenu::CheckSerialNumber
constexpr std::uintptr_t kTextAddress = 0x005faaa0;        // CGraphicsData::TextAddress
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;     // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kPostCommand = 0x00416140;        // CScreenElement::PostCommand
constexpr std::uintptr_t kMemmove = 0x0061e860;            // the CRT's memmove

constexpr std::uint32_t kCommandLan = 7;       // PostCommand's command (the main menu's result)
constexpr std::uint32_t kCommandInternet = 8;
constexpr std::uint32_t kTextNoDirectPlay = 0x90016;  // raw-ok: a text id (probably "DirectPlay is missing")
constexpr std::uint32_t kTextNoInternet = 0x900db;    // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;  // TextAddress's second argument
constexpr std::uint32_t kWhole = 0xFFFFFFFFu;    // a literal length, not npos
constexpr std::uint32_t kMessageBoxOk = 1;
constexpr std::uint8_t kSharedCount = 0;     // reference count byte: not shared
constexpr std::uint8_t kFrozenCount = 0xff;  // reference count byte: frozen

void Tidy(String* s, std::uint32_t built) {
    s->Tidy(built);
}

// An empty string (its allocator byte an uninitialized frame byte in the original).
void MakeEmpty(String* s) {
    s->allocator = 0;
    Tidy(s, 0);
}

// How the text's copy into `message` is made.
enum class CopyKind { kAssign, kConstructor };

// message = the text (through s1 = text and its copy s2).
void FillMessage(String* message, const char* text, CopyKind kind) {
    String first;
    MakeEmpty(&first);
    S3RE_TRY {
        first.AssignChars(text,
                                                           static_cast<std::uint32_t>(std::strlen(text)));
        String second;
        const std::uint8_t allocator = 0;  // an uninitialized frame byte in the original
        if (kind == CopyKind::kAssign) {
            MakeEmpty(&second);
        }
        S3RE_TRY {
            if (kind == CopyKind::kAssign) {
                second.AssignSubstr(&first, 0, kWhole);
            } else {
                second.FromSubstr(&first, 0, kWhole, &allocator);
            }
            message->AssignSubstr(&second, 0, g_stringNpos.get());
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                second.Destroy();
            }
        } S3RE_END;
        Tidy(&second, 1);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            first.Destroy();
        }
    } S3RE_END;
    Tidy(&first, 1);  // OnLanButton's inline release does the same
}

// How the message's erase(0, npos) is inlined: OnLanButton inlines _Split
// and _Eos too, OnInternetButton calls them.
enum class EraseKind { kAllInline, kCalls };

// message.erase(0, npos), inlined (0x475fcf..0x476059, 0x476203..0x47625c).
void EraseMessage(String* message, EraseKind kind) {
    if (kind == EraseKind::kCalls) {
        message->Split();
    } else if (message->ptr != nullptr) {
        char* const old = message->ptr;
        const auto count = static_cast<std::uint8_t>(old[-1]);
        if (count != kSharedCount && count != kFrozenCount) {
            Tidy(message, 1);
            message->AssignChars(old, static_cast<std::uint32_t>(std::strlen(old)));
        }
    }
    const std::uint32_t npos = g_stringNpos.get();
    const std::uint32_t n = message->len < npos ? message->len : npos;
    if (n == 0) {
        return;
    }
    S3RE_CALL(kMemmove, msvc6::Crt_memmove)(message->ptr, message->ptr + n, message->len - n);
    const std::uint32_t length = message->len - n;
    if (message->Grow(length, 0)) {
        if (kind == EraseKind::kCalls) {
            message->Eos(length);
        } else {
            message->len = length;
            message->ptr[length] = 0;
        }
    }
}

// The text in a message box; `message` is left erased.
void ShowText(const CMainMenu* menu, String* message, std::uint32_t textId, CopyKind kind, EraseKind erase) {
    const char* text = (menu->graphics)->TextAddress(textId, kAnyRace);
    MakeEmpty(message);
    S3RE_TRY {
        if (text != nullptr) {
            FillMessage(message, text, kind);
        }
        (menu->draw_thread)
            ->ShowMessageBox(message,
                             kMessageBoxOk);
        EraseMessage(message, erase);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            message->Destroy();
        }
    } S3RE_END;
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

// OnLanButton's end: the erased message's buffer released inline.
std::uint32_t ReleaseMessage(String* message) {
    if (message->ptr == nullptr) {
        return 0;
    }
    auto* count = &message->ReferenceCount();
    if (*count == kSharedCount || *count == kFrozenCount) {
        return msvc6::GameOperatorDelete(count);
    }
    *count = static_cast<std::uint8_t>(*count - 1);
    return msvc6::ByteOverLeftover(message->ptr, *count);
}

}  // namespace

// Purpose: The main menu's LAN button: opens the network game screens when
// DirectPlay is installed and the serial number is accepted, otherwise
// says (probably) that DirectPlay is missing.
std::uint32_t __fastcall CMainMenu_OnLanButton(CMainMenu* self, void* /*edx*/, std::uintptr_t /*sender*/) {
    if (ConfigFlag(g_config.get().HasDirectPlay())) {
        return StartNetwork(self, kCommandLan);
    }
    String message;
    ShowText(self, &message, kTextNoDirectPlay, CopyKind::kAssign,
             EraseKind::kAllInline);
    return ReleaseMessage(&message);
}

// Purpose: The main menu's Internet button: as the LAN button, but only
// when Internet play is enabled in the configuration (otherwise a message).
void __fastcall CMainMenu_OnInternetButton(CMainMenu* self, void* /*edx*/, std::uintptr_t /*sender*/) {
    const CMainMenu* menu = self;
    String message;
    if (!ConfigFlag(g_config.get().Byte39())) {
        ShowText(menu, &message, kTextNoInternet, CopyKind::kConstructor, EraseKind::kCalls);
    } else if (ConfigFlag(g_config.get().HasDirectPlay())) {
        StartNetwork(self, kCommandInternet);
        return;
    } else {
        ShowText(menu, &message, kTextNoDirectPlay, CopyKind::kAssign, EraseKind::kCalls);
    }
    Tidy(&message, 1);
}

using OnButtonFn = std::uint32_t(__fastcall*)(CMainMenu* self, void* edx, std::uint32_t sender);
S3RE_HOOK(0x00475e70, CMainMenu_OnLanButton, decltype(&CMainMenu_OnLanButton), Original_CMainMenu_OnLanButton, CMainMenu_OnLanButton);
S3RE_HOOK(0x004760b0, CMainMenu_OnInternetButton,decltype(&CMainMenu_OnInternetButton), Original_CMainMenu_OnInternetButton,
          CMainMenu_OnInternetButton);

}  // namespace s3re::game

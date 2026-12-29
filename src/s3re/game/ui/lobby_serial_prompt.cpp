// The lobby log-on's serial number prompt (between Dirk\GameParams.cpp and
// Dirk\LobbyDialogs.cpp; r18-part1).
//
// Lobby_AskSerial (0x00439540, was Lobby_sub_439540): (String* result)
//   ret 4 -> result, thiscall on a lobby dialog (vbptr +4, CGraphicsData
//   +0xc4, the menu thread +0xc8); called by 0x43a130.
//   The serial = g_config's (GameConfig::SerialNumber 0x411a90 into a
//   temporary, assign(x, 0, npos) 0x401d60, the temporary destroyed with
//   erase(0, npos) 0x407b10 and _Tidy(true) 0x402170). When it is empty
//   (compare("") 0x40a0e0), a loop: the prompt text 0x90004 (TextAddress
//   0x5faaa0, all variants; copied through string(const char*, alloc)
//   0x407a50 and string(x, 0, -1, alloc) 0x4078a0 into a local emptied by
//   _Tidy(false); no text: empty) is shown with an input field for the
//   serial (Menus::CDrawThread::ShowMessageBox3 0x496f20 (&text, &serial,
//   15)) and destroyed (erase, _Tidy(true)).
//   - Result 1 and a valid serial (GameConfig::IsValidSerial 0x411d10):
//     GameConfig::SetSerial 0x411bc0 stores it; done.
//   - Result 1, invalid: the message 0x90017 (built the same way) is shown
//     (ShowMessageBox 0x496d50 (&text, 1)), destroyed; ask again.
//   - Another result: PostCommand(1, 0) 0x416140 to the virtual base
//     (this + 4 + vbtable[1]); then the stored serial is cleared
//     (SetSerial with a local made by string(alloc) 0x407880 and assigned
//     a copy of "" through two constructed temporaries; erase, _Tidy) and
//     the serial set to "" (a temporary string(""), assign(x, 0, npos),
//     _Tidy(true)).
//   Finally the result is constructed as a copy (string(x, 0, -1) 0x408cc0)
//   and the serial destroyed (~string 0x401b60).
//   The allocator bytes of the locals and the allocator arguments are
//   uninitialized stack bytes in the original (0 in ours); they reach only
//   locals (the result's allocator byte is the low byte of the serial
//   local's stack address, as 0x408cc0 makes it; frame-dependent in both)
//   (docs/reimplementation_notes.md, "Uninitialized stack data in general").
//
// Lobby_ForgetLogin (0x004399d0, was Lobby_sub_4399d0): (bool close) ret 4,
//   thiscall on the same dialog; called with 0 by 0x4394fb and with 1 by
//   the stub 0x439f30 (which returns its EAX). Nothing when `close` is 0.
//   Otherwise PostCommand(1, 0) to the virtual base, then two empty
//   strings, each a copy of "" through two temporaries (assign(s, n)
//   0x4021c0, assign(x, 0, -1) 0x401d60, the local assign(x, 0, npos); the
//   temporaries freed with _Tidy(true)), the second built first, are
//   stored as the lobby login (GameConfig::SetLobbyLogin 0x412380 (0,
//   &first, &second, 0)). The first is destroyed with erase(0, npos)
//   0x407b10 and the inlined release, the second with erase and _Tidy(true)
//   (its EAX is the function's). EAX with `close` 0: the upper bytes of
//   the SEH chain pointer with the low byte 0 (ours 0; the only such caller
//   ignores it).

#include "game/call.h"
#include "game/globals.h"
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
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config.cpp
// framework/game_config_lobby.cpp
void __fastcall GameConfig_SetSerial(GameConfig* self, void*, const msvc6::String* serial);
void __fastcall GameConfig_SetLobbyLogin(GameConfig* self, void*, std::uint32_t flag, const msvc6::String* a,
                                         const msvc6::String* b, std::uint32_t c);
// framework/game_config_serial.cpp
std::uint32_t __fastcall GameConfig_IsValidSerial(GameConfig* self, void*, const msvc6::String* serial);
// graphics/graphics_helpers.cpp
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, const msvc6::String* a, std::uint32_t c);
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox3(menus::CDrawThread* self, void*, const msvc6::String* a, msvc6::String* b,
                                                        std::uint32_t c);
// ui/ui_group_children.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kSerialNumber = 0x00411a90;    // GameConfig::SerialNumber(out) (ours)
constexpr std::uintptr_t kIsValidSerial = 0x00411d10;   // GameConfig::IsValidSerial (ours)
constexpr std::uintptr_t kSetSerial = 0x00411bc0;       // GameConfig::SetSerial (ours)
constexpr std::uintptr_t kTextAddress = 0x005faaa0;     // CGraphicsData::TextAddress (ours)
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;  // Menus::CDrawThread::ShowMessageBox (ours)
constexpr std::uintptr_t kShowInputBox = 0x00496f20;    // Menus::CDrawThread::ShowMessageBox3 (ours)
constexpr std::uintptr_t kPostCommand = 0x00416140;     // CScreenElement::PostCommand (ours)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;    // assign(x, pos, n) (ours)
constexpr std::uintptr_t kConstructCopy = 0x00408cc0;   // string(x, pos, n) (ours)
constexpr std::uintptr_t kErase = 0x00407b10;           // erase(pos, n) (ours)
constexpr std::uintptr_t kTidy = 0x00402170;            // _Tidy(built) (ours)
constexpr std::uintptr_t kDestroy = 0x00401b60;         // ~string (ours)
constexpr std::uint32_t kPromptText = 0x90004;   // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::uint32_t kInvalidText = 0x90017;  // raw-ok: a text id
constexpr std::int32_t kAllVariants = -1;
constexpr std::uint32_t kAll = 0xffffffffu;  // the literal -1 the original pushes as n
constexpr std::uint32_t kInputFlags = 15;    // ShowMessageBox3's third argument
constexpr std::uint32_t kInputOk = 1;        // ShowMessageBox3's result for OK
constexpr std::uint32_t kShowFlag = 1;       // ShowMessageBox's second argument
constexpr std::uint32_t kCancelCommand = 1;  // PostCommand(1, 0)
constexpr std::uint8_t kAllocator = 0;       // uninitialized stack bytes in the original
const std::uint8_t kAllocatorByte = kAllocator;

GameConfig* Config() { return &g_config.get(); }

void Tidy(String* s, std::uint32_t built) { s->Tidy(built); }

void Empty(String* s) {
    s->allocator = kAllocator;
    Tidy(s, 0);
}

// erase(0, npos), then _Tidy(true): how the function destroys its locals.
void EraseAndTidy(String* s) {
    s->Erase(0u, msvc6::detail::Npos());
    Tidy(s, 1);
}

// `text` copied into `out` through two constructed temporaries.
void CopyTextInto(String* out, const char* text) {
    String first;
    first.FromText(text, &kAllocatorByte);
    String second;
    second.FromSubstr(static_cast<const String*>(&first), 0u, kAll, &kAllocatorByte);
    out->AssignSubstr(static_cast<const String*>(&second), 0u, msvc6::detail::Npos());
    Tidy(&second, 1);
    Tidy(&first, 1);
}

// The text `id` in a local emptied first (no text: empty).
void LoadText(const CLogonDialog* owner, std::uint32_t id, String* out) {
    const char* text = owner->graphics->TextAddress(id, kAllVariants);
    Empty(out);
    if (text != nullptr) {
        CopyTextInto(out, text);
    }
}

// Asks for the serial until a valid one is entered (stored) or the prompt
// is cancelled (the stored serial cleared, `serial` set to "").
void PromptForSerial(CLogonDialog* owner, String* serial) {
    GameConfig* const config = Config();
    menus::CDrawThread* const drawThread = owner->draw_thread;
    for (;;) {
        String prompt;
        LoadText(owner, kPromptText, &prompt);
        const bool ok = drawThread->ShowMessageBox3(&prompt, serial, kInputFlags) == kInputOk;
        EraseAndTidy(&prompt);
        if (!ok) {
            break;
        }
        if (static_cast<std::uint8_t>(config->IsValidSerial(serial)) != 0) {
            config->SetSerial(serial);
            return;
        }
        String message;
        LoadText(owner, kInvalidText, &message);
        drawThread->ShowMessageBox(&message, kShowFlag);
        EraseAndTidy(&message);
    }
    owner->Element()->PostCommand(kCancelCommand, 0u);
    String cleared;
    cleared.Default(&kAllocatorByte);
    CopyTextInto(&cleared, texts::kEmpty.c_str());
    config->SetSerial(&cleared);
    EraseAndTidy(&cleared);
    String empty;
    empty.FromText(texts::kEmpty.c_str(),
                      &kAllocatorByte);
    serial->AssignSubstr(static_cast<const String*>(&empty), 0u, msvc6::detail::Npos());
    Tidy(&empty, 1);
}

}  // namespace

// Purpose: Returns the CD-key serial for logging on to the lobby: the
// stored one, or one the player is asked for (an invalid entry is refused
// and asked again; cancelling closes the dialog and leaves it empty).
String* __fastcall Lobby_AskSerial(CLogonDialog* self, void*, String* result) {
    String serial;
    Empty(&serial);
    {
        String stored;
        String* text = Config()->SerialNumber(&stored);
        serial.AssignSubstr(static_cast<const String*>(text), 0u, msvc6::detail::Npos());
        EraseAndTidy(&stored);
    }
    if (serial.CompareText(texts::kEmpty.c_str()) ==
        0) {
        PromptForSerial(self, &serial);
    }
    result->FromSubstrDefault(static_cast<const String*>(&serial), 0u, kAll);
    serial.Destroy();
    return result;
}

namespace {

constexpr std::uintptr_t kSetLobbyLogin = 0x00412380; // GameConfig::SetLobbyLogin (ours)
constexpr std::uint32_t kCloseCommand = 1;            // PostCommand(1, 0)

// A copy of "" in `out` (emptied first) through two temporaries.
void CopyEmptyText(String* out) {
    Empty(out);
    const char* empty = texts::kEmpty.c_str();
    String first;
    Empty(&first);
    first.AssignChars(empty, msvc6::detail::Length(empty));
    String second;
    Empty(&second);
    second.AssignSubstr(static_cast<const String*>(&first),
                      0u, kAll);
    out->AssignSubstr(static_cast<const String*>(&second), 0u, msvc6::detail::Npos());
    Tidy(&second, 1);
    Tidy(&first, 1);
}

}  // namespace

// Purpose: Probably closes the lobby log-on dialog and forgets the stored
// lobby login (name and password set to empty).
void __fastcall Lobby_ForgetLogin(CLogonDialog* self, void*, std::uint32_t close) {
    if (static_cast<std::uint8_t>(close) == 0) {
        return;  // the original: the SEH chain pointer's upper bytes (unused)
    }
    self->Element()->PostCommand(kCloseCommand, 0u);
    String second;
    CopyEmptyText(&second);
    String first;
    CopyEmptyText(&first);
    Config()->SetLobbyLogin(0u, &first, &second, 0u);
    first.Erase(0u, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(&first);
    second.Erase(0u, msvc6::detail::Npos());
    S3RE_CALL(kTidy, msvc6::String_Tidy)(&second, nullptr, 1u);
}

using ForgetLoginFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t close);
using AskSerialFn = decltype(&Lobby_AskSerial);
S3RE_HOOK(0x00439540, Lobby_AskSerial, AskSerialFn, Original_Lobby_AskSerial, Lobby_AskSerial);
S3RE_HOOK(0x004399d0, Lobby_ForgetLogin, decltype(&Lobby_ForgetLogin), Original_Lobby_ForgetLogin, Lobby_ForgetLogin);

}  // namespace s3re::game

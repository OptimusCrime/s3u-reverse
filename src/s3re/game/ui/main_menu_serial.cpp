// The main menu's serial number check (Dirk\netdialogs.cpp; r19-part4).
//
// Menus::priv::CMainMenu::CheckSerialNumber (0x00476920): thiscall, no
//   arguments, returns AL (true: a valid serial number is stored). A local
//   string `serial` = the configured serial number (GameConfig 0x411a90 on
//   g_config into a temporary; assign(x, 0, npos) 0x401d60; the temporary
//   erased 0x407b10 and _Tidy(true) 0x402170). Not empty (compare(0, len,
//   "", 0) 0x40a140) and valid (GameConfig 0x411d10, which also rejects the
//   serial numbers listed at 0x697108): true. Otherwise a loop:
//   - result = false; the prompt text 0x90004 (CGraphicsData::TextAddress
//     0x5faaa0 on [this+0xc4]) into a string (string(text) 0x407a50, a copy
//     substr(0, -1) 0x4078a0, assign, both temporaries _Tidy(true));
//     Menus::CDrawThread input box 0x496f20 ([this+0xc0]; (&prompt, &serial,
//     15)); the prompt erased and freed;
//   - the box returned 1 (OK): serial valid -> stored (GameConfig 0x411bc0),
//     result = true, end; not valid -> text 0x90017 the same way into a
//     message, ShowMessageBox 0x496d50 (&message, 1), erased and freed, loop;
//   - otherwise (cancel): an empty serial number stored (a default string
//     0x407880 assigned from string("") through a copy, 0x411bc0, erased and
//     freed); end with false.
//   End: serial erased and _Tidy(true); EAX: that _Tidy's EAX with AL the
//   result.
// The strings' allocator bytes are uninitialized stack bytes in the
// original (0 in ours, except the prompt's, which is the result byte as in
// the original); they never leave the function
// (docs/reimplementation_notes.md, "Uninitialized stack data in general").
// Unwinding: none of the string callees throws (S3.EXE's operator new
// returns null); an exception from the stubbed UI or config callees would
// leave the live strings to the original's unwinding (~string), ours too
// (__finally around the outer string; the temporaries of a step are not
// destroyed by ours: known difference, unreachable in the game).

#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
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
// framework/game_config.cpp
// framework/game_config_lobby.cpp
// framework/game_config_serial.cpp
// graphics/graphics_helpers.cpp
// ui/menu_thread_members.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kGetSerial = 0x00411a90;        // GameConfig: the serial number (into a string)
constexpr std::uintptr_t kSerialValid = 0x00411d10;      // GameConfig: serial number valid
constexpr std::uintptr_t kStoreSerial = 0x00411bc0;      // GameConfig: store the serial number
constexpr std::uintptr_t kTextAddress = 0x005faaa0;      // CGraphicsData::TextAddress
constexpr std::uintptr_t kInputBox = 0x00496f20;         // Menus::CDrawThread input box
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;   // Menus::CDrawThread::ShowMessageBox

constexpr std::uint32_t kTextPrompt = 0x90004;   // raw-ok: a text id ("Please enter your ... serial number")
constexpr std::uint32_t kTextInvalid = 0x90017;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;  // TextAddress's second argument
constexpr std::uint32_t kWhole = 0xFFFFFFFFu;    // substr length (a literal)
constexpr std::uint32_t kSerialLength = 15;      // the input box's maximum length
constexpr std::uint32_t kBoxOk = 1;
constexpr std::uint32_t kMessageBoxOk = 1;

game::GameConfig* Config() { return &g_config.get(); }

void Free(String* s) {
    s->Erase(0, g_stringNpos.get());
    s->Tidy(1);
}

// target = text through string(text) and a copy (target already empty).
void AssignThroughCopies(String* target, const char* text) {
    const std::uint8_t allocator = 0;  // uninitialized stack bytes in the original (header)
    String first;
    const String* made = first.FromText(text, &allocator);
    String second;
    const String* copy =
        second.FromSubstr(made, 0, kWhole, &allocator);
    target->AssignSubstr(copy, 0, g_stringNpos.get());
    second.Tidy(1);
    first.Tidy(1);
}

// A text into an empty string (allocator byte as given), null text: empty.
void FromTextId(String* target, const CMainMenu* menu, std::uint32_t id, std::uint8_t allocator) {
    const char* text = (menu->graphics)->TextAddress(id, kAnyRace);
    target->allocator = allocator;
    target->Tidy(0);
    if (text != nullptr) {
        AssignThroughCopies(target, text);
    }
}

bool Valid(const String* serial) {
    return static_cast<std::uint8_t>(Config()->IsValidSerial(serial)) != 0;
}

// The loop: asks until a valid serial number is entered (true) or the
// box is cancelled (false; an empty serial number is stored).
bool AskForSerial(const CMainMenu* menu, String* serial) {
    for (;;) {
        const std::uint8_t result = 0;
        String prompt;
        FromTextId(&prompt, menu, kTextPrompt, result);
        const bool ok = (menu->draw_thread)
                            ->ShowMessageBox3(
                                &prompt,
                                serial,
                                kSerialLength) == kBoxOk;
        Free(&prompt);
        if (!ok) {
            const std::uint8_t allocator = 0;  // an uninitialized stack byte in the original
            String empty;
            empty.Default(&allocator);
            AssignThroughCopies(&empty, texts::kEmpty.c_str());
            Config()->SetSerial(&empty);
            Free(&empty);
            return false;
        }
        if (Valid(serial)) {
            Config()->SetSerial(serial);
            return true;
        }
        String message;
        FromTextId(&message, menu, kTextInvalid, 0);
        (menu->draw_thread)
            ->ShowMessageBox(&message,
                             kMessageBoxOk);
        Free(&message);
    }
}

bool CheckSerial(const CMainMenu* menu, String* serial) {
    String configured;
    const String* got = Config()->SerialNumber(&configured);
    serial->AssignSubstr(got, 0, g_stringNpos.get());
    Free(&configured);
    const char* empty = texts::kEmpty.c_str();
    const bool isEmpty =
        serial->CompareChars(0, serial->len, empty, static_cast<std::uint32_t>(std::strlen(empty))) == 0;
    if (!isEmpty && Valid(serial)) {
        return true;
    }
    return AskForSerial(menu, serial);
}

}  // namespace

// Purpose: Makes sure a valid serial number is configured, asking the player
// for one (again and again until it is valid or cancelled); multiplayer and
// the campaigns need it.
std::uint32_t __fastcall CMainMenu_CheckSerialNumber(CMainMenu* self, void* /*edx*/) {
    const CMainMenu* menu = self;
    String serial;
    serial.allocator = 0;  // an uninitialized stack byte in the original (header)
    serial.Tidy(0);
    bool result = false;
    S3RE_TRY {
        result = CheckSerial(menu, &serial);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            serial.Destroy();
        }
    } S3RE_END;
    Free(&serial);
    return result ? 1 : 0;
}

using CheckSerialNumberFn = std::uint32_t(__fastcall*)(CMainMenu* self, void* edx);
S3RE_HOOK(0x00476920, CMainMenu_CheckSerialNumber, decltype(&CMainMenu_CheckSerialNumber), Original_CMainMenu_CheckSerialNumber,
          CMainMenu_CheckSerialNumber);

}  // namespace s3re::game

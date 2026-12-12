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

#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_AssignChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_SetByte189(GameConfig* self, void*, std::uint32_t value);

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberByte189(void* self, void*);
// framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_SetByte189(GameConfig* self, void*, std::uint32_t value);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t c);
// ui/ui_dialog_setters.cpp
std::uint8_t __fastcall CButton_IsChecked(std::uintptr_t self, void*);
// ui/ui_text_button_text.cpp
std::uint32_t __fastcall CTextButton_SetText(std::uintptr_t self, void*, const msvc6::String* text);

namespace {

using msvc6::String;

constexpr std::uintptr_t kIsChecked = 0x0041a9a0;       // CButton::IsChecked
constexpr std::uintptr_t kSetByte189 = 0x00414040;      // GameConfig::SetByte189
constexpr std::uintptr_t kGetByte189 = 0x00414030;      // GetMemberByte189
constexpr std::uintptr_t kTextAddress = 0x005faaa0;     // CGraphicsData::TextAddress
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;  // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kSetText = 0x0041b810;         // CTextButton::SetText
constexpr std::uintptr_t kTidy = 0x00402170;            // string::_Tidy(built)
constexpr std::uintptr_t kAssignChars = 0x004021c0;     // string::assign(text, n)
constexpr std::uintptr_t kFromChars = 0x00407a50;       // string(text, allocator)
constexpr std::uintptr_t kFromSubstr = 0x004078a0;      // string(x, pos, n, allocator)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;    // string::assign(x, pos, n)
constexpr std::uintptr_t kErase = 0x00407b10;           // string::erase(pos, n)
constexpr std::uintptr_t kDestroy = 0x00401b60;         // ~string

constexpr std::uint32_t kTextMessageSet = 0x90172;  // raw-ok: a text id
constexpr std::uint32_t kTextLabelSet = 0x90170;  // raw-ok: a text id
constexpr std::uint32_t kTextMessageClear = 0x90173;  // raw-ok: a text id
constexpr std::uint32_t kTextLabelClear = 0x90171;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;  // TextAddress's second argument
constexpr std::uint32_t kMessageBoxOk = 1;
constexpr std::uint32_t kWhole = 0xFFFFFFFFu;  // substr length (a literal, not the npos global)

#pragma pack(push, 1)
struct MainMenuOption {
    std::uint8_t unk000[0xc0];
    std::uint32_t drawThread;    // 0xc0: ShowMessageBox's this
    std::uint32_t graphicsData;  // 0xc4: TextAddress's this
    std::uint8_t unk0c8[0x318 - 0xc8];
    std::uint8_t optionButton[4];  // 0x318: the check button (a CTextButton)
};
#pragma pack(pop)
static_assert(offsetof(MainMenuOption, graphicsData) == 0xc4);
static_assert(offsetof(MainMenuOption, optionButton) == 0x318);

using ByteFn = std::uint8_t(__fastcall*)(void* self, void* edx);
using IsCheckedFn = std::uint32_t(__fastcall*)(void* self, void* edx);  // AL; all of EAX is passed on
using SetByteFn = void(__fastcall*)(void* self, void* edx, std::uint32_t value);
using ShowFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, const String* text, std::uint32_t mode);
using SetTextFn = std::uint32_t(__fastcall*)(void* self, void* edx, const String* text);
using TidyFn = std::uint32_t(__fastcall*)(String* self, void* edx, std::uint32_t built);

enum class Build { Assign, Construct };

// target = string(text) through two temporaries (the original's inlined
// string(const char*) and copy), target empty for a null text.
void SetFromText(String* target, const char* text, Build build) {
    const std::uint8_t allocator = 0;  // uninitialized stack bytes in the original (header)
    target->allocator = allocator;
    S3RE_CALL(kTidy, msvc6::String_Tidy)(target, nullptr, 0);
    if (text == nullptr) {
        return;
    }
    String first;
    if (build == Build::Assign) {
        first.allocator = allocator;
        S3RE_CALL(kTidy, msvc6::String_Tidy)(&first, nullptr, 0);
        S3RE_CALL(kAssignChars, msvc6::String_AssignChars)(&first, nullptr, text,
                                                           static_cast<std::uint32_t>(std::strlen(text)));
    } else {
        S3RE_CALL(kFromChars, msvc6::String_FromText)(&first, nullptr, text, &allocator);
    }
    String second;
    const String* copy =
        S3RE_CALL(kFromSubstr, msvc6::String_FromSubstr)(&second, nullptr, &first, 0, kWhole, &allocator);
    S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(target, nullptr, copy, 0, g_stringNpos.get());
    S3RE_CALL(kTidy, msvc6::String_Tidy)(&second, nullptr, 1);
    S3RE_CALL(kTidy, msvc6::String_Tidy)(&first, nullptr, 1);
}

std::uint32_t Free(String* s) {
    S3RE_CALL(kErase, msvc6::String_Erase)(s, nullptr, 0, g_stringNpos.get());
    return S3RE_CALL_AS(kTidy, msvc6::String_Tidy, TidyFn)(s, nullptr, 1);
}

const char* Text(const MainMenuOption* menu, std::uint32_t id) {
    return reinterpret_cast<const char*>(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress)(
        reinterpret_cast<void*>(menu->graphicsData), nullptr, id, kAnyRace));
}

}  // namespace

// Purpose: Toggles a configuration option (GameConfig byte +0x189) from a
// main menu check button and tells the player about it in a message box,
// relabelling the button.
std::uint32_t __fastcall MainMenu_OnOptionButton(std::uintptr_t self, void* /*edx*/, std::uintptr_t /*sender*/) {
    auto* menu = reinterpret_cast<MainMenuOption*>(self);
    void* button = menu->optionButton;
    void* config = &g_config.get();
    S3RE_CALL(kSetByte189, GameConfig_SetByte189)(
        reinterpret_cast<game::GameConfig*>(config), nullptr,
        S3RE_CALL_AS(kIsChecked, CButton_IsChecked, IsCheckedFn)(button, nullptr));
    const bool set = S3RE_CALL_AS(kGetByte189, GetMemberByte189, ByteFn)(config, nullptr) != 0;
    String message;
    SetFromText(&message, Text(menu, set ? kTextMessageSet : kTextMessageClear),
                set ? Build::Assign : Build::Construct);
    __try {
        S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox)(
            menu->drawThread, nullptr, reinterpret_cast<std::uint32_t>(&message), kMessageBoxOk);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kDestroy, msvc6::String_Destroy)(&message, nullptr);
        }
    }
    Free(&message);
    String label;
    SetFromText(&label, Text(menu, set ? kTextLabelSet : kTextLabelClear), Build::Construct);
    __try {
        S3RE_CALL(kSetText, CTextButton_SetText)(reinterpret_cast<std::uintptr_t>(button), nullptr, &label);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kDestroy, msvc6::String_Destroy)(&label, nullptr);
        }
    }
    return Free(&label);
}

using OnOptionButtonFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t sender);
S3RE_HOOK(0x00475640, MainMenu_OnOptionButton, OnOptionButtonFn, Original_MainMenu_OnOptionButton,
          MainMenu_OnOptionButton);

// ---------------------------------------------------------------------------
// Tests (test/scene.h): the menu in the scene; recording stubs for
// IsChecked / GetMemberByte189 (random), SetByte189, TextAddress (a random
// text in the scene, empty or not, or null), ShowMessageBox and SetText
// (which log the string's characters). The string functions are the real
// ones over the scene's heap. Compared: EAX, the scene, the heap and all
// calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kTexts = 0x100;
constexpr std::size_t kTextSlot = 0x80;

std::uint32_t LogString(const std::uint32_t* args) {
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[0]));
    scene::Log({0x5751u, s->len, scene::Norm(scene::Address(s->ptr))});
    for (std::uint32_t i = 0; s->ptr != nullptr && i <= s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
    return scene::Current().rng.Next32();
}

void Compare(test::Context& ctx, OnOptionButtonFn ours, int cases) {
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        for (int t = 0; t < 4; ++t) {
            const std::size_t at = kTexts + kTextSlot * static_cast<std::size_t>(t);
            const std::uint32_t length = fill.Chance(1, 5) ? 0 : 1 + fill.Below(kTextSlot - 2);
            for (std::uint32_t k = 0; k < length; ++k) {
                s[at + k] = static_cast<std::uint8_t>(0x20 + fill.Below(0x5f));
            }
            s[at + length] = 0;
        }
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        auto run = [&](OnOptionButtonFn f) {
            test::CalleeStubs stubs;
            auto byte = [](game::CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return scene::Current().rng.Chance(1, 2) ? 0x501u : 0x500u;
            };
            auto text = [](game::CGameData* world, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                test::Rng& rng = scene::Current().rng;
                if (rng.Chance(1, 6)) {
                    return 0;
                }
                return scene::Address(world) + static_cast<std::uint32_t>(kTexts + kTextSlot * rng.Below(4));
            };
            auto log = [](game::CGameData*, std::uint32_t, const std::uint32_t* args) -> std::uint32_t {
                return LogString(args);
            };
            stubs.Install<0, kIsChecked>(byte);
            stubs.Install<1, kSetByte189>();
            stubs.Install<0, kGetByte189>(byte);
            stubs.Install<2, kTextAddress>(text);
            stubs.Install<2, kShowMessageBox>(log);
            stubs.Install<1, kSetText>(log);
            return scene::Run(
                initial, options, [&] { return scene::Norm(f(self, nullptr, sender)); }, &stubs);
        };
        const scene::Result a = run(Original_MainMenu_OnOptionButton);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "MainMenu_OnOptionButton", i)) {
            break;
        }
    }
}

// Wrong: the set branch's label text for both values.
std::uint32_t __fastcall WrongOnOptionButton(std::uintptr_t self, void*, std::uintptr_t) {
    auto* menu = reinterpret_cast<MainMenuOption*>(self);
    void* button = menu->optionButton;
    void* config = &g_config.get();
    reinterpret_cast<SetByteFn>(kSetByte189)(config, nullptr, reinterpret_cast<IsCheckedFn>(kIsChecked)(button, nullptr));
    const bool set = reinterpret_cast<ByteFn>(kGetByte189)(config, nullptr) != 0;
    String message;
    SetFromText(&message, Text(menu, set ? kTextMessageSet : kTextMessageClear),
                set ? Build::Assign : Build::Construct);
    reinterpret_cast<ShowFn>(kShowMessageBox)(menu->drawThread, nullptr, &message, kMessageBoxOk);
    Free(&message);
    String label;
    SetFromText(&label, Text(menu, kTextLabelSet), Build::Construct);
    reinterpret_cast<SetTextFn>(kSetText)(button, nullptr, &label);
    return Free(&label);
}

}  // namespace

S3RE_TEST(MainMenuOption_MatchOriginal) {
    Compare(ctx, &MainMenu_OnOptionButton, 1500);
}

S3RE_TEST(MainMenuOption_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnOptionButton, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game

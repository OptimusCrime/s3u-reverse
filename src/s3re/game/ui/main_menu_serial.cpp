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
#include "game/tables.h"
#include "game/texts.h"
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
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_Default(String* self, void*, const std::uint8_t* allocator);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
std::int32_t __fastcall String_CompareChars(const String* self, void*, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config.cpp
msvc6::String* __fastcall GameConfig_SerialNumber(const GameConfig* self, void*, msvc6::String* out);
// framework/game_config_lobby.cpp
std::uint32_t __fastcall GameConfig_SetSerial(GameConfig* self, void*, const msvc6::String* serial);
// framework/game_config_serial.cpp
std::uint32_t __fastcall GameConfig_IsValidSerial(const void* self, void*, const msvc6::String* serial);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t c);
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox3(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t b,
                                                        std::uint32_t c);

namespace {

using msvc6::String;

constexpr std::uintptr_t kGetSerial = 0x00411a90;        // GameConfig: the serial number (into a string)
constexpr std::uintptr_t kSerialValid = 0x00411d10;      // GameConfig: serial number valid
constexpr std::uintptr_t kStoreSerial = 0x00411bc0;      // GameConfig: store the serial number
constexpr std::uintptr_t kTextAddress = 0x005faaa0;      // CGraphicsData::TextAddress
constexpr std::uintptr_t kInputBox = 0x00496f20;         // Menus::CDrawThread input box
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;   // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kCompareRange = 0x0040a140;     // string::compare(pos, n, text, textLength)
constexpr std::uintptr_t kTidy = 0x00402170;             // string::_Tidy(built)
constexpr std::uintptr_t kDefault = 0x00407880;          // string(allocator)
constexpr std::uintptr_t kFromChars = 0x00407a50;        // string(text, allocator)
constexpr std::uintptr_t kFromSubstr = 0x004078a0;       // string(x, pos, n, allocator)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;     // string::assign(x, pos, n)
constexpr std::uintptr_t kErase = 0x00407b10;            // string::erase(pos, n)
constexpr std::uintptr_t kDestroy = 0x00401b60;          // ~string

constexpr std::uint32_t kTextPrompt = 0x90004;   // raw-ok: a text id ("Please enter your ... serial number")
constexpr std::uint32_t kTextInvalid = 0x90017;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;  // TextAddress's second argument
constexpr std::uint32_t kWhole = 0xFFFFFFFFu;    // substr length (a literal)
constexpr std::uint32_t kSerialLength = 15;      // the input box's maximum length
constexpr std::uint32_t kBoxOk = 1;
constexpr std::uint32_t kMessageBoxOk = 1;

#pragma pack(push, 1)
struct MainMenuSerial {
    std::uint8_t unk000[0xc0];
    std::uint32_t drawThread;    // 0xc0
    std::uint32_t graphicsData;  // 0xc4
};
#pragma pack(pop)
static_assert(offsetof(MainMenuSerial, graphicsData) == 0xc4);

using StringOutFn = String*(__fastcall*)(void* self, void* edx, String* result);
using ByteStringFn = std::uint8_t(__fastcall*)(void* self, void* edx, const String* s);
using TidyFn = std::uint32_t(__fastcall*)(String* self, void* edx, std::uint32_t built);
using AssignSubstrFn = String*(__fastcall*)(String* self, void* edx, const String* x, std::uint32_t pos,
                                            std::uint32_t n);

void* Config() { return &g_config.get(); }

std::uint32_t Free(String* s) {
    S3RE_CALL(kErase, msvc6::String_Erase)(s, nullptr, 0, g_stringNpos.get());
    return S3RE_CALL_AS(kTidy, msvc6::String_Tidy, TidyFn)(s, nullptr, 1);
}

// target = text through string(text) and a copy (target already empty).
void AssignThroughCopies(String* target, const char* text) {
    const std::uint8_t allocator = 0;  // uninitialized stack bytes in the original (header)
    String first;
    const String* made = S3RE_CALL(kFromChars, msvc6::String_FromText)(&first, nullptr, text, &allocator);
    String second;
    const String* copy =
        S3RE_CALL(kFromSubstr, msvc6::String_FromSubstr)(&second, nullptr, made, 0, kWhole, &allocator);
    S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(target, nullptr, copy, 0, g_stringNpos.get());
    S3RE_CALL(kTidy, msvc6::String_Tidy)(&second, nullptr, 1);
    S3RE_CALL(kTidy, msvc6::String_Tidy)(&first, nullptr, 1);
}

// A text into an empty string (allocator byte as given), null text: empty.
void FromTextId(String* target, const MainMenuSerial* menu, std::uint32_t id, std::uint8_t allocator) {
    const char* text = reinterpret_cast<const char*>(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress)(
        reinterpret_cast<void*>(menu->graphicsData), nullptr, id, kAnyRace));
    target->allocator = allocator;
    S3RE_CALL(kTidy, msvc6::String_Tidy)(target, nullptr, 0);
    if (text != nullptr) {
        AssignThroughCopies(target, text);
    }
}

bool Valid(const String* serial) {
    return S3RE_CALL_AS(kSerialValid, GameConfig_IsValidSerial, ByteStringFn)(Config(), nullptr, serial) != 0;
}

// The loop: asks until a valid serial number is entered (true) or the
// box is cancelled (false; an empty serial number is stored).
bool AskForSerial(const MainMenuSerial* menu, String* serial) {
    for (;;) {
        const std::uint8_t result = 0;
        String prompt;
        FromTextId(&prompt, menu, kTextPrompt, result);
        const bool ok = S3RE_CALL(kInputBox, MenuDrawThread_ShowMessageBox3)(
                            menu->drawThread, nullptr, reinterpret_cast<std::uint32_t>(&prompt),
                            reinterpret_cast<std::uint32_t>(serial), kSerialLength) == kBoxOk;
        Free(&prompt);
        if (!ok) {
            const std::uint8_t allocator = 0;  // an uninitialized stack byte in the original
            String empty;
            S3RE_CALL(kDefault, msvc6::String_Default)(&empty, nullptr, &allocator);
            AssignThroughCopies(&empty, texts::kEmpty.c_str());
            S3RE_CALL(kStoreSerial, GameConfig_SetSerial)(reinterpret_cast<game::GameConfig*>(Config()), nullptr,
                                                          &empty);
            Free(&empty);
            return false;
        }
        if (Valid(serial)) {
            S3RE_CALL(kStoreSerial, GameConfig_SetSerial)(reinterpret_cast<game::GameConfig*>(Config()), nullptr,
                                                          serial);
            return true;
        }
        String message;
        FromTextId(&message, menu, kTextInvalid, 0);
        S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox)(
            menu->drawThread, nullptr, reinterpret_cast<std::uint32_t>(&message), kMessageBoxOk);
        Free(&message);
    }
}

bool CheckSerial(const MainMenuSerial* menu, String* serial) {
    String configured;
    const String* got = S3RE_CALL(kGetSerial, GameConfig_SerialNumber)(
        reinterpret_cast<const game::GameConfig*>(Config()), nullptr, &configured);
    S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(serial, nullptr, got, 0, g_stringNpos.get());
    Free(&configured);
    const char* empty = texts::kEmpty.c_str();
    const bool isEmpty =
        S3RE_CALL(kCompareRange, msvc6::String_CompareChars)(serial, nullptr, 0, serial->len, empty,
                                                             static_cast<std::uint32_t>(std::strlen(empty))) == 0;
    if (!isEmpty && Valid(serial)) {
        return true;
    }
    return AskForSerial(menu, serial);
}

}  // namespace

// Purpose: Makes sure a valid serial number is configured, asking the player
// for one (again and again until it is valid or cancelled); multiplayer and
// the campaigns need it.
std::uint32_t __fastcall MainMenu_CheckSerialNumber(std::uintptr_t self, void* /*edx*/) {
    const auto* menu = reinterpret_cast<const MainMenuSerial*>(self);
    String serial;
    serial.allocator = 0;  // an uninitialized stack byte in the original (header)
    S3RE_CALL(kTidy, msvc6::String_Tidy)(&serial, nullptr, 0);
    bool result = false;
    __try {
        result = CheckSerial(menu, &serial);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kDestroy, msvc6::String_Destroy)(&serial, nullptr);
        }
    }
    const std::uint32_t eax = Free(&serial);
    return (eax & 0xFFFFFF00u) | (result ? 1u : 0u);
}

using CheckSerialNumberFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
S3RE_HOOK(0x00476920, MainMenu_CheckSerialNumber, CheckSerialNumberFn, Original_MainMenu_CheckSerialNumber,
          MainMenu_CheckSerialNumber);

// ---------------------------------------------------------------------------
// Tests (test/scene.h): the menu in the scene. Recording stubs: the
// configured serial number (a random text, empty in a quarter of the runs,
// built with our string code), the validity check (random), the input box
// (logs the prompt and the current serial number, replaces the latter with
// a random text, returns OK in two runs of three), TextAddress (a scene
// text or null), ShowMessageBox and the store (log the string). The string
// functions are the real ones over the scene's heap. Compared: EAX, the
// scene, the heap and all calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kTexts = 0x100;

void LogString(const String* s) {
    scene::Log({0x5751u, s->len, scene::Norm(scene::Address(s->ptr))});
    for (std::uint32_t i = 0; s->ptr != nullptr && i <= s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
}

void RandomText(String* target, std::uint32_t emptyOneIn) {
    test::Rng& rng = scene::Current().rng;
    char text[24] = {};
    const std::uint32_t length = rng.Chance(1, emptyOneIn) ? 0 : 1 + rng.Below(20);
    for (std::uint32_t i = 0; i < length; ++i) {
        text[i] = static_cast<char>('0' + rng.Below(43));
    }
    msvc6::String_AssignChars(target, nullptr, text, length);
}

void Compare(test::Context& ctx, CheckSerialNumberFn ours, int cases) {
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        const std::uint32_t length = fill.Below(40);
        for (std::uint32_t k = 0; k < length; ++k) {
            s[kTexts + k] = static_cast<std::uint8_t>(0x20 + fill.Below(0x5f));
        }
        s[kTexts + length] = 0;
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        auto run = [&](CheckSerialNumberFn f) {
            test::CalleeStubs stubs;
            auto get = [](game::CGameData*, std::uint32_t, const std::uint32_t* args) -> std::uint32_t {
                auto* result = reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[0]));
                result->allocator = 0;
                msvc6::String_Tidy(result, nullptr, 0);
                RandomText(result, 4);
                return args[0];
            };
            auto valid = [](game::CGameData*, std::uint32_t, const std::uint32_t* args) -> std::uint32_t {
                LogString(reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[0])));
                return scene::Current().rng.Chance(1, 3) ? 0x301u : 0x300u;
            };
            auto input = [](game::CGameData*, std::uint32_t, const std::uint32_t* args) -> std::uint32_t {
                LogString(reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[0])));
                auto* value = reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[1]));
                LogString(value);
                RandomText(value, 5);
                test::Rng& rng = scene::Current().rng;
                return rng.Chance(2, 3) ? kBoxOk : rng.Below(3) * 2;
            };
            auto text = [](game::CGameData* world, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return scene::Current().rng.Chance(1, 5) ? 0u
                                                         : scene::Address(world) + static_cast<std::uint32_t>(kTexts);
            };
            auto log = [](game::CGameData*, std::uint32_t, const std::uint32_t* args) -> std::uint32_t {
                LogString(reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[0])));
                return scene::Current().rng.Next32();
            };
            stubs.Install<1, kGetSerial>(get);
            stubs.Install<1, kSerialValid>(valid);
            stubs.Install<3, kInputBox>(input);
            stubs.Install<2, kTextAddress>(text);
            stubs.Install<2, kShowMessageBox>(log);
            stubs.Install<1, kStoreSerial>(log);
            return scene::Run(
                initial, options, [&] { return scene::Norm(f(self, nullptr)); }, &stubs);
        };
        const scene::Result a = run(Original_MainMenu_CheckSerialNumber);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "MainMenu_CheckSerialNumber", i)) {
            break;
        }
    }
}

// Wrong: a valid configured serial number still asks.
std::uint32_t __fastcall WrongCheckSerialNumber(std::uintptr_t self, void*) {
    const auto* menu = reinterpret_cast<const MainMenuSerial*>(self);
    String serial;
    serial.allocator = 0;
    reinterpret_cast<TidyFn>(kTidy)(&serial, nullptr, 0);
    String configured;
    reinterpret_cast<StringOutFn>(kGetSerial)(Config(), nullptr, &configured);
    reinterpret_cast<AssignSubstrFn>(kAssignSubstr)(&serial, nullptr, &configured, 0, g_stringNpos.get());
    Free(&configured);
    const bool result = AskForSerial(menu, &serial);
    const std::uint32_t eax = Free(&serial);
    return (eax & 0xFFFFFF00u) | (result ? 1u : 0u);
}

}  // namespace

S3RE_TEST(MainMenuSerial_MatchOriginal) {
    Compare(ctx, &MainMenu_CheckSerialNumber, 1500);
}

S3RE_TEST(MainMenuSerial_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongCheckSerialNumber, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game

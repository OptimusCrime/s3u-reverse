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

#include "game/globals.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uintptr_t kHasDirectPlay = 0x004120e0;      // GameConfig::HasDirectPlay
constexpr std::uintptr_t kInternetAllowed = 0x00412100;    // GameConfig::Byte39
constexpr std::uintptr_t kCheckSerialNumber = 0x00476920;  // CMainMenu::CheckSerialNumber
constexpr std::uintptr_t kTextAddress = 0x005faaa0;        // CGraphicsData::TextAddress
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;     // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kPostCommand = 0x00416140;        // CScreenElement::PostCommand
constexpr std::uintptr_t kTidy = 0x00402170;               // string::_Tidy(built)
constexpr std::uintptr_t kDestroy = 0x00401b60;            // ~string (unwinding)
constexpr std::uintptr_t kAssignChars = 0x004021c0;        // string::assign(text, n)
constexpr std::uintptr_t kFromSubstr = 0x004078a0;         // string(x, pos, n, allocator)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;       // string::assign(x, pos, n)
constexpr std::uintptr_t kSplit = 0x004020a0;              // string::_Split
constexpr std::uintptr_t kGrow = 0x00401f80;               // string::_Grow(n, trim)
constexpr std::uintptr_t kEos = 0x00401f60;                // string::_Eos(n)
constexpr std::uintptr_t kMemmove = 0x0061e860;            // the CRT's memmove
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;

constexpr std::uint32_t kCommandLan = 7;       // PostCommand's command (the main menu's result)
constexpr std::uint32_t kCommandInternet = 8;
constexpr std::uint32_t kTextNoDirectPlay = 0x90016;  // raw-ok: a text id (probably "DirectPlay is missing")
constexpr std::uint32_t kTextNoInternet = 0x900db;    // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;  // TextAddress's second argument
constexpr std::uint32_t kWhole = 0xFFFFFFFFu;    // a literal length, not npos
constexpr std::uint32_t kMessageBoxOk = 1;
constexpr std::uint8_t kSharedCount = 0;     // reference count byte: not shared
constexpr std::uint8_t kFrozenCount = 0xff;  // reference count byte: frozen

#pragma pack(push, 1)
struct MainMenuNetwork {
    std::uint8_t unk000[4];
    const std::int32_t* vbptr;  // 0x04: the menu's CScreenElement virtual base
    std::uint8_t unk008[0xc0 - 8];
    std::uint32_t drawThread;    // 0xc0
    std::uint32_t graphicsData;  // 0xc4
};
#pragma pack(pop)
static_assert(offsetof(MainMenuNetwork, drawThread) == 0xc0);

using FlagFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using TextFn = const char*(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t id, std::uint32_t race);
using ShowFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, const String* text, std::uint32_t mode);
using PostFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t command, std::uint32_t arg);
using TidyFn = std::uint32_t(__fastcall*)(String* self, void* edx, std::uint32_t built);
using VoidThisFn = std::uint32_t(__fastcall*)(String* self, void* edx);
using AssignCharsFn = String*(__fastcall*)(String* self, void* edx, const char* text, std::uint32_t n);
using FromSubstrFn = String*(__fastcall*)(String* self, void* edx, const String* x, std::uint32_t pos,
                                          std::uint32_t n, const std::uint8_t* allocator);
using AssignSubstrFn = String*(__fastcall*)(String* self, void* edx, const String* x, std::uint32_t pos,
                                            std::uint32_t n);
using GrowFn = std::uint8_t(__fastcall*)(String* self, void* edx, std::uint32_t n, std::uint32_t trim);
using EosFn = std::uint32_t(__fastcall*)(String* self, void* edx, std::uint32_t n);
using MemmoveFn = void*(__cdecl*)(void* to, const void* from, std::size_t n);
using DeleteFn = std::uint32_t(__cdecl*)(void* block);

std::uint32_t Tidy(String* s, std::uint32_t built) { return reinterpret_cast<TidyFn>(kTidy)(s, nullptr, built); }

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
    __try {
        reinterpret_cast<AssignCharsFn>(kAssignChars)(&first, nullptr, text,
                                                      static_cast<std::uint32_t>(std::strlen(text)));
        String second;
        const std::uint8_t allocator = 0;  // an uninitialized frame byte in the original
        if (kind == CopyKind::kAssign) {
            MakeEmpty(&second);
        }
        __try {
            if (kind == CopyKind::kAssign) {
                reinterpret_cast<AssignSubstrFn>(kAssignSubstr)(&second, nullptr, &first, 0, kWhole);
            } else {
                reinterpret_cast<FromSubstrFn>(kFromSubstr)(&second, nullptr, &first, 0, kWhole, &allocator);
            }
            reinterpret_cast<AssignSubstrFn>(kAssignSubstr)(message, nullptr, &second, 0, g_stringNpos.get());
        } __finally {
            if (AbnormalTermination()) {
                reinterpret_cast<VoidThisFn>(kDestroy)(&second, nullptr);
            }
        }
        Tidy(&second, 1);
    } __finally {
        if (AbnormalTermination()) {
            reinterpret_cast<VoidThisFn>(kDestroy)(&first, nullptr);
        }
    }
    Tidy(&first, 1);  // OnLanButton's inline release does the same
}

// How the message's erase(0, npos) is inlined: OnLanButton inlines _Split
// and _Eos too, OnInternetButton calls them.
enum class EraseKind { kAllInline, kCalls };

// message.erase(0, npos), inlined (0x475fcf..0x476059, 0x476203..0x47625c).
void EraseMessage(String* message, EraseKind kind) {
    if (kind == EraseKind::kCalls) {
        reinterpret_cast<VoidThisFn>(kSplit)(message, nullptr);
    } else if (message->ptr != nullptr) {
        char* const old = message->ptr;
        const auto count = static_cast<std::uint8_t>(old[-1]);
        if (count != kSharedCount && count != kFrozenCount) {
            Tidy(message, 1);
            reinterpret_cast<AssignCharsFn>(kAssignChars)(message, nullptr, old,
                                                          static_cast<std::uint32_t>(std::strlen(old)));
        }
    }
    const std::uint32_t npos = g_stringNpos.get();
    const std::uint32_t n = message->len < npos ? message->len : npos;
    if (n == 0) {
        return;
    }
    reinterpret_cast<MemmoveFn>(kMemmove)(message->ptr, message->ptr + n, message->len - n);
    const std::uint32_t length = message->len - n;
    if (reinterpret_cast<GrowFn>(kGrow)(message, nullptr, length, 0) != 0) {
        if (kind == EraseKind::kCalls) {
            reinterpret_cast<EosFn>(kEos)(message, nullptr, length);
        } else {
            message->len = length;
            message->ptr[length] = 0;
        }
    }
}

// The text in a message box; `message` is left erased.
void ShowText(const MainMenuNetwork* menu, String* message, std::uint32_t textId, CopyKind kind, EraseKind erase) {
    const char* text = reinterpret_cast<TextFn>(kTextAddress)(menu->graphicsData, nullptr, textId, kAnyRace);
    MakeEmpty(message);
    __try {
        if (text != nullptr) {
            FillMessage(message, text, kind);
        }
        reinterpret_cast<ShowFn>(kShowMessageBox)(menu->drawThread, nullptr, message, kMessageBoxOk);
        EraseMessage(message, erase);
    } __finally {
        if (AbnormalTermination()) {
            reinterpret_cast<VoidThisFn>(kDestroy)(message, nullptr);
        }
    }
}

// With DirectPlay: the serial number check, then the menu's command.
std::uint32_t StartNetwork(std::uintptr_t self, std::uint32_t command) {
    const auto* menu = reinterpret_cast<const MainMenuNetwork*>(self);
    const std::uint32_t serial = reinterpret_cast<FlagFn>(kCheckSerialNumber)(self, nullptr);
    if ((serial & 0xff) == 0) {
        return serial;
    }
    const std::uintptr_t element = reinterpret_cast<std::uintptr_t>(&menu->vbptr) + menu->vbptr[1];
    return reinterpret_cast<PostFn>(kPostCommand)(element, nullptr, command, 0);
}

bool ConfigFlag(std::uintptr_t getter) {
    return (reinterpret_cast<FlagFn>(getter)(reinterpret_cast<std::uintptr_t>(&g_config.get()), nullptr) & 0xff) != 0;
}

// OnLanButton's end: the erased message's buffer released inline.
std::uint32_t ReleaseMessage(String* message) {
    if (message->ptr == nullptr) {
        return 0;
    }
    auto* count = reinterpret_cast<std::uint8_t*>(message->ptr) - 1;
    if (*count == kSharedCount || *count == kFrozenCount) {
        return reinterpret_cast<DeleteFn>(kOperatorDelete)(count);
    }
    *count = static_cast<std::uint8_t>(*count - 1);
    return (static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(message->ptr)) & 0xFFFFFF00u) | *count;
}

}  // namespace

// Purpose: The main menu's LAN button: opens the network game screens when
// DirectPlay is installed and the serial number is accepted, otherwise
// says (probably) that DirectPlay is missing.
std::uint32_t __fastcall MainMenu_OnLanButton(std::uintptr_t self, void* /*edx*/, std::uint32_t /*sender*/) {
    if (ConfigFlag(kHasDirectPlay)) {
        return StartNetwork(self, kCommandLan);
    }
    String message;
    ShowText(reinterpret_cast<const MainMenuNetwork*>(self), &message, kTextNoDirectPlay, CopyKind::kAssign,
             EraseKind::kAllInline);
    return ReleaseMessage(&message);
}

// Purpose: The main menu's Internet button: as the LAN button, but only
// when Internet play is enabled in the configuration (otherwise a message).
std::uint32_t __fastcall MainMenu_OnInternetButton(std::uintptr_t self, void* /*edx*/, std::uint32_t /*sender*/) {
    const auto* menu = reinterpret_cast<const MainMenuNetwork*>(self);
    String message;
    if (!ConfigFlag(kInternetAllowed)) {
        ShowText(menu, &message, kTextNoInternet, CopyKind::kConstructor, EraseKind::kCalls);
    } else if (ConfigFlag(kHasDirectPlay)) {
        return StartNetwork(self, kCommandInternet);
    } else {
        ShowText(menu, &message, kTextNoDirectPlay, CopyKind::kAssign, EraseKind::kCalls);
    }
    return Tidy(&message, 1);
}

using OnButtonFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t sender);
S3RE_HOOK(0x00475e70, MainMenu_OnLanButton, OnButtonFn, Original_MainMenu_OnLanButton, MainMenu_OnLanButton);
S3RE_HOOK(0x004760b0, MainMenu_OnInternetButton, OnButtonFn, Original_MainMenu_OnInternetButton,
          MainMenu_OnInternetButton);

// ---------------------------------------------------------------------------
// Tests (test/scene.h): the menu in the scene with its vbptr (to a table in
// the scene); the sender random. Recording stubs: HasDirectPlay, Byte39 and
// CheckSerialNumber (random), TextAddress (a scene text or null),
// ShowMessageBox (logs the string, and sometimes marks its buffer shared
// (count 1..3) or frozen, so that the erase splits it and the release
// takes its other branches), PostCommand. The string functions are the
// real ones over the scene's heap. Compared: EAX, the scene, the heap and
// all calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kVbTable = 0x40;
constexpr std::size_t kTexts = 0x100;

std::uint32_t ShowStub(const std::uint32_t* args) {
    auto* s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[0]));
    scene::Log({0x5751u, s->len, scene::Norm(scene::Address(s->ptr)), args[1]});
    for (std::uint32_t i = 0; s->ptr != nullptr && i <= s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
    test::Rng& rng = scene::Current().rng;
    if (s->ptr != nullptr && rng.Chance(1, 3)) {
        s->ptr[-1] = rng.Chance(1, 4) ? static_cast<char>(kFrozenCount) : static_cast<char>(1 + rng.Below(3));
    }
    return rng.Next32();
}

void Compare(test::Context& ctx, const char* name, OnButtonFn original, OnButtonFn ours, int cases) {
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + 4, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, 0x100 + 4 * fill.Below(32));
        const std::uint32_t length = fill.Below(40);
        for (std::uint32_t k = 0; k < length; ++k) {
            s[kTexts + k] = static_cast<std::uint8_t>(0x20 + fill.Below(0x5f));
        }
        s[kTexts + length] = 0;
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        auto run = [&](OnButtonFn f) {
            test::CalleeStubs stubs;
            auto coin = [](game::CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return scene::Current().rng.Chance(1, 3) ? 0x700u : 0x701u;
            };
            auto text = [](game::CGameData* world, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return scene::Current().rng.Chance(1, 5) ? 0u
                                                         : scene::Address(world) + static_cast<std::uint32_t>(kTexts);
            };
            auto show = [](game::CGameData*, std::uint32_t, const std::uint32_t* args) -> std::uint32_t {
                return ShowStub(args);
            };
            stubs.Install<0, kHasDirectPlay>(coin);
            stubs.Install<0, kInternetAllowed>(coin);
            stubs.Install<0, kCheckSerialNumber>(coin);
            stubs.Install<2, kTextAddress>(text);
            stubs.Install<2, kShowMessageBox>(show);
            stubs.Install<2, kPostCommand>();
            return scene::Run(
                initial, options, [&] { return scene::Norm(f(self, nullptr, sender)); }, &stubs);
        };
        const scene::Result a = run(original);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, name, i)) {
            break;
        }
    }
}

// Wrong: the Internet button posts the LAN command.
std::uint32_t __fastcall WrongOnInternetButton(std::uintptr_t self, void*, std::uint32_t sender) {
    if (ConfigFlag(kInternetAllowed) && ConfigFlag(kHasDirectPlay)) {
        return StartNetwork(self, kCommandLan);
    }
    return MainMenu_OnInternetButton(self, nullptr, sender);
}

// Wrong: the LAN button shows the Internet text.
std::uint32_t __fastcall WrongOnLanButton(std::uintptr_t self, void*, std::uint32_t) {
    if (ConfigFlag(kHasDirectPlay)) {
        return StartNetwork(self, kCommandLan);
    }
    String message;
    ShowText(reinterpret_cast<const MainMenuNetwork*>(self), &message, kTextNoInternet, CopyKind::kAssign,
             EraseKind::kAllInline);
    return ReleaseMessage(&message);
}

}  // namespace

S3RE_TEST(MainMenuNetwork_MatchOriginal) {
    Compare(ctx, "MainMenu_OnLanButton", Original_MainMenu_OnLanButton, &MainMenu_OnLanButton, 1500);
    Compare(ctx, "MainMenu_OnInternetButton", Original_MainMenu_OnInternetButton, &MainMenu_OnInternetButton, 1500);
}

S3RE_TEST(MainMenuNetwork_ComparisonDetectsWrongImplementation) {
    test::Context lan(ctx.name(), 1, /*quiet=*/true);
    Compare(lan, "MainMenu_OnLanButton", Original_MainMenu_OnLanButton, &WrongOnLanButton, 300);
    S3RE_EXPECT(lan.failures() > 0);
    test::Context internet(ctx.name(), 1, /*quiet=*/true);
    Compare(internet, "MainMenu_OnInternetButton", Original_MainMenu_OnInternetButton, &WrongOnInternetButton, 300);
    S3RE_EXPECT(internet.failures() > 0);
}

}  // namespace s3re::game

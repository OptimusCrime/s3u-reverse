// The main menu's campaign buttons (Dirk\netdialogs.cpp; r19-part4).
//
// Menus::priv::CMainMenu::OnCampaignButton (0x00475a20; was
//   Unknown_sub_475a20; our name): (sender) ret 4, thiscall, the functor
//   of the Campaign, Mission CD and Amazon campaign buttons
//   (re/ui_classes.md). A local string `cd` (allocator byte: the sender's
//   low byte, the original's argument slot; _Tidy(false) 0x402170). The
//   sender is compared with the CScreenElement virtual bases of three
//   buttons (member +0x15c / vbptr +0x160, +0x1f0 / +0x1f4, +0x284 /
//   +0x288; a null member address gives 0):
//   - first: cd = PromptForCD 0x497040 ([this+0xc0]; (3, 1), into a
//     temporary; assign(x, 0, npos) 0x401d60, the temporary erased 0x407b10
//     and _Tidy(true)); the CD is there when cd != "" (compare 0x40a0e0);
//     then CheckSerialNumber 0x476920; both true: PostCommand(3, 0) 0x416140
//     on the menu's CScreenElement virtual base (vbptr +4).
//   - second: GameConfig::HasMissionCD 0x413bc0 set: as the first with (4, 1),
//     compared by compare(0, len, "", 0) 0x40a140, command 4. Not set: the
//     text 0x9016e (CGraphicsData::TextAddress 0x5faaa0 on [this+0xc4],
//     (id, -1)) into a string (allocator the sender's low byte, _Tidy(false);
//     for a non-null text string(text, &sender) 0x407a50, a copy
//     substr(0, -1) 0x4078a0, assign(x, 0, npos), both temporaries
//     _Tidy(true), the copy first), shown by ShowMessageBox 0x496d50
//     ([this+0xc0]; (&text, 1)), then erased and _Tidy(true).
//   - third: as the second's CD path with (5, 1), command 5.
//   End: cd erased (0x407b10) and its buffer released inline (the
//   reference count byte before the characters: 0 or 0xff -> operator
//   delete 0x61e4ef, otherwise decremented; the fields are not cleared).
//   EAX: delete's result, or erase's (this, its low byte replaced by the
//   decremented count), or erase's for an empty string.
// The allocator byte of the substr copies is an uninitialized stack byte
// in the original (0 in ours); it never leaves the function
// (docs/reimplementation_notes.md, "Uninitialized stack data in general").
// Unwinding: only the stubbed-out callees could throw (S3.EXE's operator
// new returns null); ours destroys the live strings like the original's
// states (~string 0x401b60 / _Tidy_free 0x401d20 while erasing).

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
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/string.cpp
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
std::int32_t __fastcall String_CompareChars(const String* self, void*, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
std::int32_t __fastcall String_CompareText(const String* self, void*, const char* s);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config.cpp
std::uint32_t __fastcall GameConfig_HasMissionCD(const GameConfig* self, void*);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/main_menu_serial.cpp
std::uint32_t __fastcall MainMenu_CheckSerialNumber(std::uintptr_t self, void*);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t c);
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall CDrawThread_PromptForCD(std::uintptr_t self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t b);

namespace {

using msvc6::String;

constexpr std::uintptr_t kPromptForCd = 0x00497040;         // Menus::CDrawThread::PromptForCD
constexpr std::uintptr_t kCompareChars = 0x0040a0e0;        // string::compare(const char*)
constexpr std::uintptr_t kCompareRange = 0x0040a140;        // string::compare(pos, n, text, textLength)
constexpr std::uintptr_t kCheckSerialNumber = 0x00476920;   // CMainMenu::CheckSerialNumber
constexpr std::uintptr_t kHasMissionCD = 0x00413bc0;             // GameConfig::HasMissionCD
constexpr std::uintptr_t kTextAddress = 0x005faaa0;         // CGraphicsData::TextAddress
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;      // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kPostCommand = 0x00416140;         // CScreenElement::PostCommand
constexpr std::uintptr_t kTidy = 0x00402170;                // string::_Tidy(built)
constexpr std::uintptr_t kTidyFree = 0x00401d20;            // string::_Tidy_free (unwinding)
constexpr std::uintptr_t kDestroy = 0x00401b60;             // ~string (unwinding)
constexpr std::uintptr_t kFromChars = 0x00407a50;           // string(text, allocator)
constexpr std::uintptr_t kFromSubstr = 0x004078a0;          // string(x, pos, n, allocator)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;        // string::assign(x, pos, n)
constexpr std::uintptr_t kErase = 0x00407b10;               // string::erase(pos, n)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;

constexpr std::uint32_t kCdCampaign = 3;     // PromptForCD's CD argument per button
constexpr std::uint32_t kCdMissionCd = 4;
constexpr std::uint32_t kCdAmazons = 5;
constexpr std::uint32_t kCdPromptFlag = 1;
constexpr std::uint32_t kCommandCampaign = 3;  // PostCommand's command per button (probably the dialog result)
constexpr std::uint32_t kCommandMissionCd = 4;
constexpr std::uint32_t kCommandAmazons = 5;
constexpr std::uint32_t kTextNeedsMissionCd = 0x9016e;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;  // TextAddress's second argument
constexpr std::uint32_t kWhole = 0xFFFFFFFFu;    // substr length (a literal)
constexpr std::uint32_t kMessageBoxOk = 1;
constexpr std::uint8_t kSharedCount = 0;    // reference count byte: not shared
constexpr std::uint8_t kFrozenCount = 0xff;  // reference count byte: frozen

#pragma pack(push, 1)
struct MainMenuCampaign {
    std::uint8_t unk000[4];
    const std::int32_t* vbptr;  // 0x04: the menu's CScreenElement virtual base
    std::uint8_t unk008[0xc0 - 8];
    std::uint32_t drawThread;    // 0xc0
    std::uint32_t graphicsData;  // 0xc4
    std::uint8_t unk0c8[0x15c - 0xc8];
    std::uint8_t campaignButton[4];      // 0x15c
    const std::int32_t* campaignVbptr;   // 0x160
    std::uint8_t unk164[0x1f0 - 0x164];
    std::uint8_t missionCdButton[4];     // 0x1f0
    const std::int32_t* missionCdVbptr;  // 0x1f4
    std::uint8_t unk1f8[0x284 - 0x1f8];
    std::uint8_t amazonsButton[4];       // 0x284
    const std::int32_t* amazonsVbptr;    // 0x288
};
#pragma pack(pop)
static_assert(offsetof(MainMenuCampaign, campaignVbptr) == 0x160);
static_assert(offsetof(MainMenuCampaign, missionCdVbptr) == 0x1f4);
static_assert(offsetof(MainMenuCampaign, amazonsVbptr) == 0x288);

using ByteFn = std::uint8_t(__fastcall*)(std::uintptr_t self, void* edx);
using TidyFn = std::uint32_t(__fastcall*)(String* self, void* edx, std::uint32_t built);
using DeleteFn = std::uint32_t(__cdecl*)(void* block);

// The CScreenElement virtual base of a member (0 for a null member).
std::uintptr_t ElementOf(const std::uint8_t* member, const std::int32_t* const* vbptr) {
    if (member == nullptr) {
        return 0;
    }
    return reinterpret_cast<std::uintptr_t>(vbptr) + (*vbptr)[1];
}

// cd = PromptForCD(which, 1), through a temporary.
void PromptInto(const MainMenuCampaign* menu, String* cd, std::uint32_t which) {
    String temporary;
    const String* got = nullptr;
    __try {
        got = S3RE_CALL(kPromptForCd, CDrawThread_PromptForCD)(menu->drawThread, nullptr, &temporary, which,
                                                               kCdPromptFlag);
        S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(cd, nullptr, got, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kDestroy, msvc6::String_Destroy)(&temporary, nullptr);
        }
    }
    __try {
        S3RE_CALL(kErase, msvc6::String_Erase)(&temporary, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kTidyFree, msvc6::String_TidyFree)(&temporary, nullptr);
        }
    }
    S3RE_CALL(kTidy, msvc6::String_Tidy)(&temporary, nullptr, 1);
}

bool SerialOk(std::uintptr_t self) {
    return S3RE_CALL_AS(kCheckSerialNumber, MainMenu_CheckSerialNumber, ByteFn)(self, nullptr) != 0;
}

void Post(const MainMenuCampaign* menu, std::uint32_t command) {
    const std::uintptr_t element = reinterpret_cast<std::uintptr_t>(&menu->vbptr) + menu->vbptr[1];
    S3RE_CALL(kPostCommand, CScreenElement_PostCommand)(element, nullptr, command, 0);
}

// The second and third buttons' CD path.
void StartWithCd(std::uintptr_t self, String* cd, std::uint32_t which, std::uint32_t command) {
    const auto* menu = reinterpret_cast<const MainMenuCampaign*>(self);
    PromptInto(menu, cd, which);
    const char* empty = texts::kEmpty.c_str();
    const bool present = S3RE_CALL(kCompareRange, msvc6::String_CompareChars)(
                             cd, nullptr, 0, cd->len, empty, static_cast<std::uint32_t>(std::strlen(empty))) != 0;
    if (present && SerialOk(self)) {
        Post(menu, command);
    }
}

// "The mission CD is needed" (probably), in a message box.
void ShowNeedsMissionCd(const MainMenuCampaign* menu, std::uint8_t allocatorByte, const std::uint32_t* senderSlot) {
    const char* text = reinterpret_cast<const char*>(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress)(
        reinterpret_cast<void*>(menu->graphicsData), nullptr, kTextNeedsMissionCd, kAnyRace));
    String message;
    message.allocator = allocatorByte;
    S3RE_CALL(kTidy, msvc6::String_Tidy)(&message, nullptr, 0);
    __try {
        if (text != nullptr) {
            String first;
            const String* made = S3RE_CALL(kFromChars, msvc6::String_FromText)(
                &first, nullptr, text, reinterpret_cast<const std::uint8_t*>(senderSlot));
            __try {
                const std::uint8_t copyAllocator = 0;  // an uninitialized stack byte in the original (header)
                String second;
                const String* copy =
                    S3RE_CALL(kFromSubstr, msvc6::String_FromSubstr)(&second, nullptr, made, 0, kWhole, &copyAllocator);
                __try {
                    S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(&message, nullptr, copy, 0,
                                                                         g_stringNpos.get());
                } __finally {
                    if (AbnormalTermination()) {
                        S3RE_CALL(kDestroy, msvc6::String_Destroy)(&second, nullptr);
                    }
                }
                S3RE_CALL(kTidy, msvc6::String_Tidy)(&second, nullptr, 1);
            } __finally {
                if (AbnormalTermination()) {
                    S3RE_CALL(kDestroy, msvc6::String_Destroy)(&first, nullptr);
                }
            }
            S3RE_CALL(kTidy, msvc6::String_Tidy)(&first, nullptr, 1);
        }
        S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox)(
            menu->drawThread, nullptr, reinterpret_cast<std::uint32_t>(&message), kMessageBoxOk);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kDestroy, msvc6::String_Destroy)(&message, nullptr);
        }
    }
    __try {
        S3RE_CALL(kErase, msvc6::String_Erase)(&message, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kTidyFree, msvc6::String_TidyFree)(&message, nullptr);
        }
    }
    S3RE_CALL(kTidy, msvc6::String_Tidy)(&message, nullptr, 1);
}

void HandleButton(std::uintptr_t self, std::uintptr_t sender, String* cd, const std::uint32_t* senderSlot) {
    const auto* menu = reinterpret_cast<const MainMenuCampaign*>(self);
    if (sender == ElementOf(menu->campaignButton, &menu->campaignVbptr)) {
        PromptInto(menu, cd, kCdCampaign);
        const bool present =
            S3RE_CALL(kCompareChars, msvc6::String_CompareText)(cd, nullptr, texts::kEmpty.c_str()) != 0;
        if (present && SerialOk(self)) {
            Post(menu, kCommandCampaign);
        }
    } else if (sender == ElementOf(menu->missionCdButton, &menu->missionCdVbptr)) {
        if (S3RE_CALL_AS(kHasMissionCD, GameConfig_HasMissionCD, ByteFn)(
                reinterpret_cast<std::uintptr_t>(&g_config.get()), nullptr) != 0) {
            StartWithCd(self, cd, kCdMissionCd, kCommandMissionCd);
        } else {
            ShowNeedsMissionCd(menu, static_cast<std::uint8_t>(sender), senderSlot);
        }
    } else if (sender == ElementOf(menu->amazonsButton, &menu->amazonsVbptr)) {
        StartWithCd(self, cd, kCdAmazons, kCommandAmazons);
    }
}

// The end of `cd`: erase, then the inlined release of its buffer.
std::uint32_t ReleaseCd(String* cd) {
    const String* erased = S3RE_CALL(kErase, msvc6::String_Erase)(cd, nullptr, 0, g_stringNpos.get());
    if (cd->ptr == nullptr) {
        return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(erased));
    }
    auto* count = reinterpret_cast<std::uint8_t*>(cd->ptr) - 1;
    if (*count == kSharedCount || *count == kFrozenCount) {
        return S3RE_CALL_AS(kOperatorDelete, msvc6::Crt_OperatorDelete, DeleteFn)(count);
    }
    *count = static_cast<std::uint8_t>(*count - 1);
    return (static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(erased)) & 0xFFFFFF00u) | *count;
}

}  // namespace

// Purpose: Starts a campaign (the original, the mission CD's or the
// Amazons') from the main menu after the CD and serial number checks, or
// says that the mission CD is needed.
std::uint32_t __fastcall MainMenu_OnCampaignButton(std::uintptr_t self, void* /*edx*/, std::uintptr_t sender) {
    String cd;
    cd.allocator = static_cast<std::uint8_t>(sender);  // the original's allocator byte is the argument slot's
    S3RE_CALL(kTidy, msvc6::String_Tidy)(&cd, nullptr, 0);
    const std::uint32_t senderSlot = static_cast<std::uint32_t>(sender);
    __try {
        HandleButton(self, sender, &cd, &senderSlot);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kDestroy, msvc6::String_Destroy)(&cd, nullptr);
        }
    }
    return ReleaseCd(&cd);
}

using OnCampaignButtonFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t sender);
S3RE_HOOK(0x00475a20, MainMenu_OnCampaignButton, OnCampaignButtonFn, Original_MainMenu_OnCampaignButton,
          MainMenu_OnCampaignButton);

// ---------------------------------------------------------------------------
// Tests (test/scene.h): the menu in the scene with the four vbptrs (to
// tables in the scene); the sender one of the three buttons' elements or
// random. Recording stubs: PromptForCD (builds its result with our string
// code from a random text, empty in a third of the runs), CheckSerialNumber
// and HasMissionCD (random), TextAddress (a scene text or null), ShowMessageBox
// (logs the string), PostCommand. The string functions are the real ones
// over the scene's heap. Compared: EAX, the scene, the heap and all calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kVbTables = 0x40;
constexpr std::size_t kTexts = 0x100;

std::uint32_t LogString(const std::uint32_t* args) {
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[0]));
    scene::Log({0x5751u, s->len, scene::Norm(scene::Address(s->ptr))});
    for (std::uint32_t i = 0; s->ptr != nullptr && i <= s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
    return scene::Current().rng.Next32();
}

std::uint32_t PromptStub(const std::uint32_t* args) {
    auto* result = reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[0]));
    test::Rng& rng = scene::Current().rng;
    result->allocator = 0;
    msvc6::String_Tidy(result, nullptr, 0);
    char text[24] = {};
    const std::uint32_t length = rng.Chance(1, 3) ? 0 : 1 + rng.Below(20);
    for (std::uint32_t i = 0; i < length; ++i) {
        text[i] = static_cast<char>('A' + rng.Below(26));
    }
    msvc6::String_AssignChars(result, nullptr, text, length);
    return args[0];
}

void Compare(test::Context& ctx, OnCampaignButtonFn ours, int cases) {
    static std::uint8_t initial[scene::kSceneBytes];
    const std::size_t vbptrs[] = {4, 0x160, 0x1f4, 0x288};
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        std::int32_t displacement[4];
        for (int v = 0; v < 4; ++v) {
            displacement[v] = 0x100 + 4 * static_cast<std::int32_t>(fill.Below(32));
            scene::Put32(kThis + vbptrs[v], scene::SceneAt(kVbTables + 8 * static_cast<std::size_t>(v)));
            scene::Put32(kVbTables + 8 * static_cast<std::size_t>(v) + 4, static_cast<std::uint32_t>(displacement[v]));
        }
        const std::uint32_t length = fill.Below(40);
        for (std::uint32_t k = 0; k < length; ++k) {
            s[kTexts + k] = static_cast<std::uint8_t>(0x20 + fill.Below(0x5f));
        }
        s[kTexts + length] = 0;
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t pick = fill.Below(4);
        std::uint32_t sender = fill.Next32();
        if (pick < 3) {
            const std::size_t vbptr = vbptrs[pick + 1];
            sender = scene::SceneAt(kThis + vbptr) + static_cast<std::uint32_t>(displacement[pick + 1]);
        }
        scene::RunOptions options;
        options.seed = fill.Next64();
        auto run = [&](OnCampaignButtonFn f) {
            test::CalleeStubs stubs;
            auto coin = [](game::CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return scene::Current().rng.Chance(1, 3) ? 0x700u : 0x701u;
            };
            auto text = [](game::CGameData* world, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return scene::Current().rng.Chance(1, 5) ? 0u
                                                         : scene::Address(world) + static_cast<std::uint32_t>(kTexts);
            };
            auto prompt = [](game::CGameData*, std::uint32_t, const std::uint32_t* args) -> std::uint32_t {
                return PromptStub(args);
            };
            auto log = [](game::CGameData*, std::uint32_t, const std::uint32_t* args) -> std::uint32_t {
                return LogString(args);
            };
            stubs.Install<3, kPromptForCd>(prompt);
            stubs.Install<0, kCheckSerialNumber>(coin);
            stubs.Install<0, kHasMissionCD>(coin);
            stubs.Install<2, kTextAddress>(text);
            stubs.Install<2, kShowMessageBox>(log);
            stubs.Install<2, kPostCommand>();
            return scene::Run(
                initial, options, [&] { return scene::Norm(f(self, nullptr, sender)); }, &stubs);
        };
        const scene::Result a = run(Original_MainMenu_OnCampaignButton);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "MainMenu_OnCampaignButton", i)) {
            break;
        }
    }
}

// Wrong: the Amazon campaign posts the mission CD's command.
std::uint32_t __fastcall WrongOnCampaignButton(std::uintptr_t self, void*, std::uintptr_t sender) {
    const auto* menu = reinterpret_cast<const MainMenuCampaign*>(self);
    if (sender != ElementOf(menu->amazonsButton, &menu->amazonsVbptr)) {
        return MainMenu_OnCampaignButton(self, nullptr, sender);
    }
    String cd;
    cd.allocator = static_cast<std::uint8_t>(sender);
    reinterpret_cast<TidyFn>(kTidy)(&cd, nullptr, 0);
    StartWithCd(self, &cd, kCdAmazons, kCommandMissionCd);
    return ReleaseCd(&cd);
}

}  // namespace

S3RE_TEST(MainMenuCampaign_MatchOriginal) {
    Compare(ctx, &MainMenu_OnCampaignButton, 1500);
}

S3RE_TEST(MainMenuCampaign_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnCampaignButton, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game

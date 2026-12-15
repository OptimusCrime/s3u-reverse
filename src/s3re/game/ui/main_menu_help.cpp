// The main menu's "Online Help" and "Tips & Tricks" buttons
// (Dirk\netdialogs.cpp; netdialogs-r17).
//
// Menus::priv::CMainMenu::OnHelpButton (0x004763c0): (sender) ret 4,
//   thiscall, the functor both buttons share. Three local Strings
//   (default-constructed 0x407880 with uninitialized allocator bytes):
//   folder, page, viewer. Sender the Online Help button (+0x568, compared
//   as its CScreenElement virtual base through the vbptr +0x56c): each is
//   g_gameFolder + "Manual" / "Manual\main.htm" / "Manual\iviewp32.exe"
//   (0x401c70 into a temporary, assign(x, 0, npos) 0x401d60, the temporary
//   erased 0x407b10 and freed 0x402170); the Tips & Tricks button (+0x5fc,
//   vbptr +0x600): "Tips" / "Tips\main.htm" / "Tips\iviewp32.exe" (the last
//   temporary destroyed by ~string 0x401b60); another sender: all three
//   stay empty. Then ShellExecuteExA with a zeroed SHELLEXECUTEINFO (size
//   0x3c, SEE_MASK_FLAG_NO_UI, verb "open", file = page, directory =
//   folder, SW_SHOWDEFAULT; an empty string as the static empty text
//   0x6553a0); when it fails with ERROR_NO_ASSOCIATION (GetLastError):
//   _spawnl(P_NOWAIT, viewer, viewer, page, null) 0x620814. The three are
//   destroyed (~string 0x401b60) viewer, page, folder. EAX: the last
//   ~string's.
//   The allocator bytes of the locals are uninitialized stack bytes in the
//   original (0 in ours); they never leave the function
//   (docs/reimplementation_notes.md, "Uninitialized stack data in
//   general").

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
// msvc6/host_crt_files.cpp
std::intptr_t __cdecl HostCrt_Spawnl(std::int32_t mode, const char* path, const char* arg0, ...);
// msvc6/string.cpp
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_Default(String* self, void*, const std::uint8_t* allocator);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;
using DestroyFn = std::uint32_t(__fastcall*)(String* self, void* edx);
using SpawnlFn = std::int32_t(__cdecl*)(std::int32_t mode, const char* path, const char* arg0, const char* arg1,
                                        const char* end);

constexpr std::uintptr_t kDefault = 0x00407880;       // string(const allocator&) (ours)
constexpr std::uintptr_t kConcatChars = 0x00401c70;   // string = string + text (ours)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;  // assign(x, pos, n) (ours)
constexpr std::uintptr_t kErase = 0x00407b10;         // erase(pos, n) (ours)
constexpr std::uintptr_t kTidy = 0x00402170;          // _Tidy(built) (ours)
constexpr std::uintptr_t kDestroy = 0x00401b60;       // ~string (ours)
constexpr std::uintptr_t kSpawnl = 0x00620814;        // _spawnl (CRT)
constexpr std::uint32_t kInfoBytes = 0x3c;            // sizeof(SHELLEXECUTEINFOA)
constexpr std::uint32_t kErrorNoAssociation = 0x483;  // ERROR_NO_ASSOCIATION
constexpr std::int32_t kSpawnNoWait = 1;              // _P_NOWAIT
constexpr std::uint32_t kMaskNoUi = 0x400;            // SEE_MASK_FLAG_NO_UI (shellapi.h)

#pragma pack(push, 1)
struct MainMenuButtons {
    std::uint8_t unk000[0x568];
    std::uint8_t helpButton[4];         // 0x568: CButton "Online Help"
    const std::int32_t* helpVbptr;      // 0x56c
    std::uint8_t unk570[0x5fc - 0x570];
    std::uint8_t tipsButton[4];         // 0x5fc: CButton "Tips & Tricks"
    const std::int32_t* tipsVbptr;      // 0x600
};

struct ShellInfo {  // SHELLEXECUTEINFOA as the original fills it
    std::uint32_t size;
    std::uint32_t mask;
    std::uint32_t window;
    const char* verb;
    const char* file;
    const char* parameters;
    const char* directory;
    std::int32_t show;
    std::uint32_t rest[7];
};
#pragma pack(pop)
static_assert(offsetof(MainMenuButtons, helpVbptr) == 0x56c);
static_assert(offsetof(MainMenuButtons, tipsVbptr) == 0x600);
static_assert(sizeof(ShellInfo) == kInfoBytes);

// The CScreenElement virtual base of a button (0 for a null member, which
// cannot happen: the original's check of the member address).
std::uintptr_t ElementOf(std::uint8_t* button, const std::int32_t* const* vbptr) {
    if (button == nullptr) {
        return 0;
    }
    return reinterpret_cast<std::uintptr_t>(vbptr) + (*vbptr)[1];
}

// to = g_gameFolder + text, through a temporary.
String* Concat(String* temporary, const char* text) {
    return S3RE_CALL(kConcatChars, msvc6::String_ConcatChars)(temporary, &g_gameFolder.get(), text);
}

void Take(String* to, const String* from) {
    S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(to, nullptr, from, 0, msvc6::detail::Npos());
}

void FreeTemporary(String* temporary) {
    S3RE_CALL(kErase, msvc6::String_Erase)(temporary, nullptr, 0, msvc6::detail::Npos());
    S3RE_CALL(kTidy, msvc6::String_Tidy)(temporary, nullptr, 1);
}

void SetFromFolder(String* to, const char* text) {
    String temporary;
    Take(to, Concat(&temporary, text));
    FreeTemporary(&temporary);
}

}  // namespace

// Purpose: Opens the online manual or the tips (HTML pages in the game
// folder) when one of the two main menu buttons is pressed.
std::uint32_t __fastcall MainMenu_OnHelpButton(std::uintptr_t self, void*, std::uintptr_t sender) {
    auto* menu = reinterpret_cast<MainMenuButtons*>(self);
    const std::uint8_t allocator = 0;  // uninitialized stack bytes in the original (header)
    String folder;
    S3RE_CALL(kDefault, msvc6::String_Default)(&folder, nullptr, &allocator);
    String page;
    S3RE_CALL(kDefault, msvc6::String_Default)(&page, nullptr, &allocator);
    String viewer;
    S3RE_CALL(kDefault, msvc6::String_Default)(&viewer, nullptr, &allocator);
    if (sender == ElementOf(menu->helpButton, &menu->helpVbptr)) {
        SetFromFolder(&folder, texts::kManualFolder.c_str());
        SetFromFolder(&page, texts::kManualPage.c_str());
        SetFromFolder(&viewer, texts::kManualViewer.c_str());
    } else if (sender == ElementOf(menu->tipsButton, &menu->tipsVbptr)) {
        SetFromFolder(&folder, texts::kTipsFolder.c_str());
        SetFromFolder(&page, texts::kTipsPage.c_str());
        String temporary;
        Take(&viewer, Concat(&temporary, texts::kTipsViewer.c_str()));
        S3RE_CALL(kDestroy, msvc6::String_Destroy)(&temporary, nullptr);
    }
    ShellInfo info{};
    info.size = kInfoBytes;
    info.mask = kMaskNoUi;
    info.window = 0;
    info.verb = texts::kVerbOpen.c_str();
    info.file = msvc6::detail::CStr(&page);
    info.parameters = nullptr;
    info.directory = msvc6::detail::CStr(&folder);
    info.show = SW_SHOWDEFAULT;
    if (g_importShellExecuteExA.get()(&info) == 0 && g_importGetLastError.get()() == kErrorNoAssociation) {
        const char* program = msvc6::detail::CStr(&viewer);
        S3RE_CALL_AS(kSpawnl, msvc6::HostCrt_Spawnl, SpawnlFn)(kSpawnNoWait, program, program,
                                                               msvc6::detail::CStr(&page), nullptr);
    }
    S3RE_CALL(kDestroy, msvc6::String_Destroy)(&viewer, nullptr);
    S3RE_CALL(kDestroy, msvc6::String_Destroy)(&page, nullptr);
    return S3RE_CALL_AS(kDestroy, msvc6::String_Destroy, DestroyFn)(&folder, nullptr);
}

using OnHelpButtonFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t sender);
S3RE_HOOK(0x004763c0, MainMenu_OnHelpButton, OnHelpButtonFn, Original_MainMenu_OnHelpButton, MainMenu_OnHelpButton);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the menu in the scene with the two buttons' vbptrs;
// the sender either button's element or random. ShellExecuteExA and
// GetLastError recording stubs in the import table (the info by contents;
// failing at random, ERROR_NO_ASSOCIATION or not), _spawnl a recording
// stub. g_gameFolder as the game has it. Compared: EAX, the scene, the heap
// and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kVbTables = 0x40;

void LogText(const char* text) {
    if (text == nullptr) {
        scene::Log({0xffffffffu});
        return;
    }
    const std::uint32_t length = static_cast<std::uint32_t>(std::strlen(text));
    scene::Log({length, text == g_stringNullBuffer.get() ? 1u : 0u});
    for (std::uint32_t i = 0; i < length; ++i) {
        scene::Log({static_cast<std::uint8_t>(text[i])});
    }
}

int __stdcall ShellStub(const ShellInfo* info) {
    scene::Log({0x6552a4u, info->size, info->mask, info->window, static_cast<std::uint32_t>(info->show), info->rest[0],
                info->rest[6]});
    LogText(info->verb);
    LogText(info->file);
    LogText(info->parameters);
    LogText(info->directory);
    return scene::Current().rng.Chance(1, 2) ? 1 : 0;
}

std::uint32_t __stdcall LastErrorStub() {
    scene::Log({0x6550e8u});
    return scene::Current().rng.Chance(2, 3) ? kErrorNoAssociation : 2;
}

std::int32_t __cdecl SpawnStub(std::int32_t mode, const char* path, const char* arg0, const char* arg1,
                               const char* end) {
    scene::Log({static_cast<std::uint32_t>(kSpawnl), static_cast<std::uint32_t>(mode)});
    LogText(path);
    LogText(arg0);
    LogText(arg1);
    LogText(end);
    return 7;
}

void PatchImport(std::uintptr_t slot, const void* stub) {
    const auto value = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(stub));
    test::PatchBytes(slot, &value, 4);
}

void Compare(test::Context& ctx, OnHelpButtonFn ours, int cases) {
    PatchImport(g_importShellExecuteExA.address(), reinterpret_cast<const void*>(&ShellStub));
    PatchImport(g_importGetLastError.address(), reinterpret_cast<const void*>(&LastErrorStub));
    test::ScopedJump spawn(kSpawnl, reinterpret_cast<const void*>(&SpawnStub));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + 0x56c, scene::SceneAt(kVbTables));
        scene::Put32(kVbTables + 4, static_cast<std::uint32_t>(-0x200 + 4 * static_cast<std::int32_t>(fill.Below(32))));
        scene::Put32(kThis + 0x600, scene::SceneAt(kVbTables + 8));
        scene::Put32(kVbTables + 12, static_cast<std::uint32_t>(-0x300 + 4 * static_cast<std::int32_t>(fill.Below(32))));
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t pick = fill.Below(3);
        std::uint32_t sender = fill.Next32();
        if (pick < 2) {
            const std::size_t vbptr = pick == 0 ? 0x56c : 0x600;
            std::int32_t displacement;
            std::memcpy(&displacement, initial + kVbTables + 8 * pick + 4, 4);
            sender = scene::SceneAt(kThis + vbptr) + static_cast<std::uint32_t>(displacement);
        }
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(initial, options, [&] {
            return scene::Norm(Original_MainMenu_OnHelpButton(self, nullptr, sender));
        });
        const scene::Result b =
            scene::Run(initial, options, [&] { return scene::Norm(ours(self, nullptr, sender)); });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "MainMenu_OnHelpButton", i)) {
            break;
        }
    }
    test::UnpatchBytes(g_importGetLastError.address());
    test::UnpatchBytes(g_importShellExecuteExA.address());
}

// Wrong: the manual's page opened for both buttons.
std::uint32_t __fastcall WrongOnHelpButton(std::uintptr_t self, void*, std::uintptr_t sender) {
    auto* menu = reinterpret_cast<MainMenuButtons*>(self);
    if (sender == ElementOf(menu->tipsButton, &menu->tipsVbptr)) {
        sender = ElementOf(menu->helpButton, &menu->helpVbptr);
    }
    return MainMenu_OnHelpButton(self, nullptr, sender);
}

}  // namespace

S3RE_TEST(MainMenuHelp_MatchOriginal) {
    Compare(ctx, &MainMenu_OnHelpButton, 600);
}

S3RE_TEST(MainMenuHelp_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnHelpButton, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

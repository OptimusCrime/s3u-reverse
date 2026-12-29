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
#include "game/ui/screen_dialogs_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "system/program.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/host_crt_files.cpp
std::intptr_t __cdecl HostCrt_Spawnl(std::int32_t mode, const char* path, const char* arg0, ...);
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
void __fastcall String_Destroy(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uintptr_t kSpawnl = 0x00620814;        // _spawnl (CRT)
constexpr std::uint32_t kErrorNoAssociation = 0x483;  // ERROR_NO_ASSOCIATION
constexpr std::int32_t kSpawnNoWait = 1;              // _P_NOWAIT
constexpr std::uint32_t kMaskNoUi = 0x400;            // SEE_MASK_FLAG_NO_UI (shellapi.h)

struct ShellInfo {  // Windows' SHELLEXECUTEINFOA as the original fills it
    std::uint32_t size;
    std::uint32_t mask;
    std::uintptr_t window;  // HWND
    const char* verb;
    const char* file;
    const char* parameters;
    const char* directory;
    std::int32_t show;
    std::uintptr_t rest[7];  // hInstApp ... hProcess (dwHotKey is a dword in its own slot)
};
constexpr std::uint32_t kInfoBytes = sizeof(ShellInfo);  // 0x3c
static_assert(sizeof(ShellInfo) == (sizeof(void*) == 4 ? 0x3c : 0x70));
constexpr std::int32_t kShowDefault = 10;  // SW_SHOWDEFAULT

// to = g_gameFolder + text, through a temporary.
String* Concat(String* temporary, const char* text) {
    return msvc6::Join(temporary, &g_gameFolder.get(), text);
}

void Take(String* to, const String* from) {
    to->AssignSubstr(from, 0, msvc6::detail::Npos());
}

void FreeTemporary(String* temporary) {
    temporary->Erase(0, msvc6::detail::Npos());
    temporary->Tidy(1);
}

void SetFromFolder(String* to, const char* text) {
    String temporary;
    Take(to, Concat(&temporary, text));
    FreeTemporary(&temporary);
}

}  // namespace

// Purpose: Opens the online manual or the tips (HTML pages in the game
// folder) when one of the two main menu buttons is pressed.
void __fastcall CMainMenu_OnHelpButton(CMainMenu* self, void*, s3re::game::ui::CScreenElement* sender) {
    const std::uint8_t allocator = 0;  // uninitialized stack bytes in the original (header)
    String folder;
    folder.Default(&allocator);
    String page;
    page.Default(&allocator);
    String viewer;
    viewer.Default(&allocator);
    if (sender == ui::ElementOrNull(&self->help_button)) {
        SetFromFolder(&folder, texts::kManualFolder.c_str());
        SetFromFolder(&page, texts::kManualPage.c_str());
        SetFromFolder(&viewer, texts::kManualViewer.c_str());
    } else if (sender == ui::ElementOrNull(&self->tips_button)) {
        SetFromFolder(&folder, texts::kTipsFolder.c_str());
        SetFromFolder(&page, texts::kTipsPage.c_str());
        String temporary;
        Take(&viewer, Concat(&temporary, texts::kTipsViewer.c_str()));
        temporary.Destroy();
    }
    ShellInfo info{};
    info.size = kInfoBytes;
    info.mask = kMaskNoUi;
    info.window = 0;
    info.verb = texts::kVerbOpen.c_str();
    info.file = msvc6::detail::CStr(&page);
    info.parameters = nullptr;
    info.directory = msvc6::detail::CStr(&folder);
    info.show = kShowDefault;
    if (OpenForUser(&info) == 0 && LastSystemError() == kErrorNoAssociation) {
        const char* program = msvc6::detail::CStr(&viewer);
        S3RE_CALL(kSpawnl, msvc6::HostCrt_Spawnl)(kSpawnNoWait, program, program, msvc6::detail::CStr(&page), nullptr);
    }
    viewer.Destroy();
    page.Destroy();
    folder.Destroy();
}

using OnHelpButtonFn = std::uint32_t(__fastcall*)(CMainMenu* self, void* edx, ui::CScreenElement* sender);
S3RE_HOOK(0x004763c0, CMainMenu_OnHelpButton,decltype(&CMainMenu_OnHelpButton), Original_CMainMenu_OnHelpButton, CMainMenu_OnHelpButton);

}  // namespace s3re::game

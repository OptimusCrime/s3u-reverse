#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/screen_dialogs_layout.h"
#include "msvc6/start_program.h"
#include "registration.h"
#include "system/program.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kErrorNoAssociation = 0x483;  // ERROR_NO_ASSOCIATION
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
    std::uintptr_t rest[7];  // hInstApp ... hProcess
};
constexpr std::uint32_t kInfoBytes = sizeof(ShellInfo);  // 0x3c
static_assert(sizeof(ShellInfo) == 0x70);
constexpr std::int32_t kShowDefault = 10;  // SW_SHOWDEFAULT

std::string InGameFolder(const GameText& text) { return g_gameFolder.get() + text.c_str(); }

}  // namespace

// Opens the online manual or the tips (HTML pages in the game folder) when one of the two main menu buttons is pressed.
void CMainMenu::OnHelpButton(s3re::game::ui::CScreenElement* sender) {
    std::string folder;
    std::string page;
    std::string viewer;
    if (sender == ui::ElementOrNull(&help_button)) {
        folder = InGameFolder(texts::kManualFolder);
        page = InGameFolder(texts::kManualPage);
        viewer = InGameFolder(texts::kManualViewer);
    } else if (sender == ui::ElementOrNull(&tips_button)) {
        folder = InGameFolder(texts::kTipsFolder);
        page = InGameFolder(texts::kTipsPage);
        viewer = InGameFolder(texts::kTipsViewer);
    }
    ShellInfo info{};
    info.size = kInfoBytes;
    info.mask = kMaskNoUi;
    info.window = 0;
    info.verb = texts::kVerbOpen.c_str();
    info.file = page.c_str();
    info.parameters = nullptr;
    info.directory = folder.c_str();
    info.show = kShowDefault;
    if (OpenForUser(&info) == 0 && LastSystemError() == kErrorNoAssociation) {
        const char* program = viewer.c_str();
        msvc6::StartProgram(program, {program, page.c_str()});
    }
}

S3RE_METHOD(0x004763c0, CMainMenu::OnHelpButton);

}  // namespace s3re::game

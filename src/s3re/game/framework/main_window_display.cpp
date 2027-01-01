// The main window's Windows cursor: when the screen mode changes, and when the game chooses another shape.

#include "game/framework/win32_throwers.h"
#include "game/strings.h"
#include "game/framework/main_window_layout.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/program.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/debug_log.h"

#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

using Self = CSiedlerMainWindow;

constexpr std::uint32_t kArrowCursor = 0x7f00;  // IDC_ARROW
constexpr std::uint32_t kNoCursorResource = 0xFFFFFFFFu;
constexpr std::uint32_t kLineArrow = 138;  // Dirk\mainwindow.cpp
constexpr std::uint32_t kLineGameCursor = 144;
constexpr std::uint32_t kLineSetArrow = 730;  // SetGameCursor's VERIFYs
constexpr std::uint32_t kLineCachedCursor = 743;

void ThrowCursorVerify(std::uint32_t line, const std::string* location,
                       const char* expression = texts::kVerifyCursorNotNull.c_str()) {
    const std::uint32_t error = LastSystemError();
    Win32_ThrowWin32Error(expression, texts::kMainWindowFile.c_str(), line, error, location);
}

}  // namespace

S3RE_METHOD(0x0045b0d0, CSiedlerMainWindow::OnDisplayChange);

S3RE_METHOD(0x0045c3a0, CSiedlerMainWindow::SetGameCursor);

// The screen mode changed (e.g. the game switched to full screen): loads the Windows cursor again and sets it, unless
// the game draws its own.
void* CSiedlerMainWindow::OnDisplayChange(SystemWindow*, std::uint32_t bits, std::uint32_t width,
                                          std::uint32_t height) {
    DebugLog(texts::kDisplayChangeLog, width, height, bits);
    if (mouse_surface == nullptr) {
        cursor = LoadPointerPicture(nullptr, ResourceName(kArrowCursor));
        if (cursor == nullptr) {
            std::string location = texts::kEmpty.c_str();
            ThrowCursorVerify(kLineArrow, &location);
        }
        SetPointerPicture(cursor);
        if (unk28 != kNoCursorResource) {
            void* const instance = g_app.get()->instance;
            const char* const resource = ResourceName(unk28);
            cursor = LoadPointerPicture(instance, resource);
            if (cursor == nullptr) {
                const std::string location;
                ThrowCursorVerify(kLineGameCursor, &location);
            }
        }
    }
    return SetPointerPicture(cursor);
}

// Switches the mouse pointer to one of the game's cursor shapes (loaded once and cached), or hides it; with the game's
// own drawn cursor it only remembers the shape.
void CSiedlerMainWindow::SetGameCursor(SystemWindow*, std::uint32_t id) {
    if (mouse_surface != nullptr) {
        unk28 = id;
        return;
    }
    cursor = LoadPointerPicture(nullptr, ResourceName(kArrowCursor));
    if (cursor == nullptr) {
        std::string location = texts::kEmpty.c_str();
        ThrowCursorVerify(kLineSetArrow, &location);
    }
    SetPointerPicture(cursor);
    if (unk28 == kNoCursorResource) {
        CountPointerShown(1);
    }
    if (id == kNoCursorResource) {
        CountPointerShown(0);
        unk28 = id;
        return;
    }
    const auto key = static_cast<std::int32_t>(id);
    if (!cursor_cache.Contains(key)) {
        // Load the cursor and cache it.
        void* const instance = g_app.get()->instance;
        const char* const resource = ResourceName(id);
        cursor_cache.Insert(key, LoadPointerPicture(instance, resource));
        if (cursor_cache.ValueOf(key) == nullptr) {
            const std::string location;
            ThrowCursorVerify(kLineCachedCursor, &location, texts::kVerifyLoadedCursor.c_str());
        }
    }
    cursor = cursor_cache.ValueOf(key);
    SetPointerPicture(cursor);
    unk28 = id;
}

}  // namespace s3re::game

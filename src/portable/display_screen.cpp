// The screen under our own DirectDraw (host/display_screen.h) in the platform's window.

#include "host/display_screen.h"

#include "objects.h"
#include "platform/platform.h"

namespace s3re::host::screen {
namespace {

bool g_hasMode = false;

}  // namespace

std::recursive_mutex& Lock() {
    static auto* const lock = new std::recursive_mutex;
    return *lock;
}

void Prepare() {}

Size DesktopSize() {
    const platform::Size size = platform::ScreenSize();
    return {static_cast<std::uint32_t>(size.width), static_cast<std::uint32_t>(size.height)};
}

std::vector<Size> Sizes() { return {DesktopSize()}; }

Size GameSize() {
    if (!g_hasMode) {
        return DesktopSize();
    }
    const SIZE size = portable::GameScreen();
    return {static_cast<std::uint32_t>(size.cx), static_cast<std::uint32_t>(size.cy)};
}

bool HasMode() { return g_hasMode; }

void UseWindow(void*) {}  // (there is only one)

void EnterMode(Size size) {
    g_hasMode = true;
    portable::SetGameScreen(static_cast<int>(size.width), static_cast<int>(size.height));
}

void LeaveMode() { g_hasMode = false; }

void Show(const std::uint8_t* pixels, Size size) {
    platform::Show(reinterpret_cast<const std::uint16_t*>(pixels),
                   {static_cast<int>(size.width), static_cast<int>(size.height)});
}

void WaitForRefresh() { platform::WaitForRefresh(); }

}  // namespace s3re::host::screen

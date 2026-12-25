// Scripted mouse and key input (tooling/input_inject.h) for the portable program: given
// to the game's window procedure on its thread. With a script the real input is dropped.

#include "tooling/input_inject.h"

#include "objects.h"
#include "system/environment.h"

#include <atomic>

namespace s3re::tooling {
namespace {

std::atomic<LONG> g_pointX{0};
std::atomic<LONG> g_pointY{0};

}  // namespace

void InstallInputInjection() {
    for (const char* const name : {"S3RE_INPUT_SCRIPT", "S3RE_MENU_SCRIPT"}) {
        if (HasLauncherOption(name)) {
            portable::DropRealInput();
        }
    }
}

bool InjectMessage(unsigned message, std::uintptr_t wParam, std::intptr_t lParam) {
    return portable::GiveToWindow(message, wParam, lParam, {g_pointX, g_pointY});
}

bool InjectMouse(unsigned message, std::uint32_t keys, int x, int y) {
    g_pointX = x;
    g_pointY = y;
    return InjectMessage(message, keys, static_cast<LONG>((y & 0xffff) << 16 | (x & 0xffff)));
}

bool InjectKey(unsigned vk, bool down) {
    return InjectMessage(down ? WM_KEYDOWN : WM_KEYUP, vk, static_cast<LONG>(down ? 1 : 0xc0000001));
}

void LastInjectedPoint(int* x, int* y) {
    *x = g_pointX;
    *y = g_pointY;
}

}  // namespace s3re::tooling

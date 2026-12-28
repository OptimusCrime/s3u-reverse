// S3RE_MOUSE_DRAG (tooling/mouse_drag.h): scrolling with the right button, by a mouse that isn't
// there. Counted in steps of the logic thread; the events are taken by the window's thread.

#include "tooling/mouse_drag.h"

#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "log.h"
#include "platform/platform.h"

#include <cstdlib>

namespace s3re::tooling {
namespace {

constexpr int kRightButton = 1;
constexpr int kMoves = 20;     // one a step
constexpr int kAcross = 16;    // pixels of each move
constexpr int kDown = 8;
constexpr int kStart = 40;     // the game's first steps come before its window is ready
constexpr int kPause = 20;     // steps until everything sent has been handled
constexpr int kPart = kMoves + 3 * kPause;

void Tell(const game::CLogicThread* self, const char* when) {
    S3RE_LOG("mouse-drag: %s: camera %d,%d", when, self->world->camera_x, self->world->camera_y);
}

void Button(bool down) {
    platform::Event event{platform::EventKind::MouseButton};
    event.x = (game::g_sidebarWidth + game::g_displayWidth) / 2;
    event.y = game::g_displayHeight / 2;
    event.code = kRightButton;
    event.down = down;
    platform::PretendMouse(event);
}

void Move(int x, int y) {
    platform::Event event{platform::EventKind::MouseDelta};
    event.x = x;
    event.y = y;
    platform::PretendMouse(event);
}

// One part: the button (if it is to be held), the moves, the button again, each after a pause.
void Part(const game::CLogicThread* self, int step, bool held, int direction, const char* name) {
    if (step == 0 && held) {
        Button(true);
    } else if (step >= kPause && step < kPause + kMoves) {
        Move(direction * kAcross, direction * kDown);
    } else if (step == 2 * kPause + kMoves && held) {
        Button(false);
    } else if (step == kPart - 1) {
        Tell(self, name);
    }
}

}  // namespace

void DragMouseIfDue(game::CLogicThread* self) {
    static const bool wanted = std::getenv("S3RE_MOUSE_DRAG") != nullptr;
    static int steps = 0;
    if (!wanted || self->world == nullptr) {
        return;
    }
    const int step = steps++ - kStart;
    if (step == -1) {
        Tell(self, "start");
    } else if (step >= 0) {
        switch (step / kPart) {
            case 0: Part(self, step % kPart, false, 1, "moved without the button"); break;
            case 1: Part(self, step % kPart, true, 1, "dragged"); break;
            case 2: Part(self, step % kPart, true, -1, "dragged back"); break;
            default: break;
        }
    }
}

}  // namespace s3re::tooling

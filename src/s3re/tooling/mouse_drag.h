#pragma once

namespace s3re::game {
struct CLogicThread;
}

namespace s3re::tooling {

// S3RE_MOUSE_DRAG (tools/check_portable_use.py): the right button held and the mouse moved, as
// events of the platform (platform::PretendMouse), so that they take the whole way of a real
// mouse through the window and the game's mouse device; the messages of an input script leave
// that out. Logs where the camera is. Portable program only (src/portable/mouse_drag.cpp);
// called before each step, on the logic thread.
void DragMouseIfDue(game::CLogicThread* self);

}  // namespace s3re::tooling

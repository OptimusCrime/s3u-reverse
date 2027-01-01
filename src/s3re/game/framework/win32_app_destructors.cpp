// Destructors of the application and messaged-thread classes.

#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {}  // namespace

namespace framework {

CMessagedThread::~CMessagedThread() noexcept(false) {}

CWindowedApp::~CWindowedApp() noexcept(false) = default;

// (The thread bag deletes the threads still in it.)
CGameApp::~CGameApp() noexcept(false) = default;

CGameAppDraw::~CGameAppDraw() noexcept(false) = default;

}  // namespace framework

}  // namespace s3re::game

#include "game/framework/directdraw_device_layout.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {}  // namespace

S3RE_METHOD(0x005b6d70, framework::CGameDrawer::~CGameDrawer);

// Shuts DirectDraw down if it is still connected and unregisters the drawer.
framework::CGameDrawer::~CGameDrawer() noexcept(false) {
    if (directDraw != nullptr) {
        Shutdown();
    }
    g_drawer = nullptr;
}

}  // namespace s3re::game

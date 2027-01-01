// DirectX::CGameDrawer's constructor and shutdown (the original's DirectX\Gamebase.cpp).

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "registration.h"
#include "game/framework/directx_draw.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

S3RE_METHOD(0x005b6c80, framework::CGameDrawer::CGameDrawer);

// Registers the drawer as g_drawer.
framework::CGameDrawer::CGameDrawer(const CDirectDraw* other) : CDirectDraw(other), window(nullptr) {
    primary = nullptr;
    surfacesMade = 0;
    g_drawer = this;
}

void framework::CGameDrawer::Shutdown() {
    Disconnect();
    containers::DeleteAll(palettes);
    devices.Clear();
}

}  // namespace s3re::game

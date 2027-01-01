// DirectX::CGameDrawer's constructor and shutdown (the original's DirectX\Gamebase.cpp).

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "registration.h"
#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {}  // namespace

S3RE_METHOD(0x005b69c0, framework::DirectDrawDevice::operator==);
S3RE_METHOD(0x005b6c80, framework::CGameDrawer::CGameDrawer);

// Whether two DirectDraw devices are the same (by their GUID).
bool framework::DirectDrawDevice::operator==(const DirectDrawDevice& other) const {
    return std::memcmp(guid, other.guid, sizeof(guid)) == 0;
}

// Registers the drawer as g_drawer.
framework::CGameDrawer::CGameDrawer(const CDirectDraw* other) : CDirectDraw(other), window(nullptr) {
    primary = nullptr;
    surfacesMade = 0;
    g_drawer = this;
}

std::uint32_t framework::CGameDrawer::Shutdown() {
    Disconnect();
    containers::DeleteAll(palettes);
    devices.Clear();
    return 0;
}

}  // namespace s3re::game

// Small members that copy or set texts.

#include "game/framework/string_members.h"
#include "game/strings.h"
#include "game/framework/directdraw_device_layout.h"
#include "game/framework/framework_layout.h"
#include "game/framework/running_session.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "game/raw.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

void CopyDwords(void* to, const void* from, std::uint32_t count) {
    auto* t = static_cast<std::uint32_t*>(to);
    const auto* f = static_cast<const std::uint32_t*>(from);
    for (std::uint32_t i = 0; i < count; ++i) {
        t[i] = f[i];
    }
}

void AssignMember(std::string* member, const std::string* x) { *member = *x; }

}  // namespace

void SetStringMember10_4181f0(s3re::game::ui::CControl* self, const std::string* x);

// --- Setters

S3RE_METHOD(0x00412130, GameConfig::SetPlayerName);

// Sets the configuration's player name.
void GameConfig::SetPlayerName(const std::string* x) { player_name = *x; }

S3RE_FUNCTION(0x004181f0, SetStringMember10_4181f0);

// Sets a control's tooltip text.
void SetStringMember10_4181f0(s3re::game::ui::CControl* self, const std::string* x) { self->tooltip_text = *x; }

// --- Assignment operators

S3RE_METHOD(0x005ed590, lobby::SocketAddress::Assign);

// Copies a lobby socket address (Dirk/Lobby.cpp).
s3re::game::lobby::SocketAddress* lobby::SocketAddress::Assign(const s3re::game::lobby::SocketAddress* x) {
    if (this != x) {
        CopyDwords(&family, &x->family, 4);
        AssignMember(&host, &x->host);
    }
    return this;
}

// --- Constructors

S3RE_METHOD(0x005b6790, framework::DirectDrawDevice::DirectDrawDevice);

// A DirectDraw device of the list the game makes of the display devices; no GUID means the default device, null names
// stay empty.
framework::DirectDrawDevice::DirectDrawDevice(const void* guid, const char* description, const char* name)
    : description(OrEmpty(description)), name(OrEmpty(name)) {
    if (guid != nullptr) {
        std::memcpy(this->guid, guid, sizeof(this->guid));
    }
}

framework::CRegistryValueInfo::CRegistryValueInfo(const std::string& valueName, std::uint32_t valueType)
    : name(valueName), value(valueType) {}

S3RE_METHOD(0x006161e0, framework::CRegistryValueInfo::CRegistryValueInfo);

}  // namespace s3re::game

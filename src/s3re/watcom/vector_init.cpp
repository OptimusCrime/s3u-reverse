// WCBareVectorBase<T>::base_init_upto(n) instantiations (vtable slot 1;
// layout in vector_base.h): when filled <= n (signed), the elements
// filled..n of the block are constructed in place (each address
// null-checked, as placement new does) and filled = n + 1. thiscall,
// ret 4. The library declares the function void; the Watcom vector code
// calls it through the vtable and doesn't read EAX (which is left over
// from the last constructor, or the exception-frame setup), so ours
// returns nothing.
//   0x00428e50 trivially constructible T (shared by 33 vtables): only filled
//   0x0040a1d0 String (16 bytes, inline): allocator byte = the low byte of
//              n (it shares n's stack slot), ptr = len = res = 0
//   0x00429040 CListView::CColumn (0x20 bytes), default constructor 0x4274a0
//   0x004293d0 CListView::CLine (0x14 bytes), default constructor 0x4276b0
//   0x00414650 Dirk::CPlayer (0xcc bytes), DirkPlayer 0x49e8f0
//   0x00414b10 Dirk::CTeam (0x40 bytes), Dirk::CTeam::CTeam 0x4a0200
//   0x00463350 DirectX::CRunningSession (0x60 bytes), constructor 0x5bb040
// and (wip/watcom-r6) the lobby's, the network's and the display code's,
// with their element constructors ("(0)": the constructor takes a 0, "(0, 0)" two):
//   0x00462d70 DirectX::CConnectionShortcut (0x40 bytes), 0x5ba300
//   0x0044dee0 LobbyClient::CStatusMessage (0xc bytes), 0x5dc810
//   0x0044dc90 LobbyClient::CChatMessage (0x20 bytes), 0x5dc1e0
//   0x0044d960 LobbyClient::CPrivateChat (0x17c bytes), 0x5dc4e0
//   0x0044d460 LobbyClient::CGroup (0x11c bytes), 0x5da750
//   0x0044d050 LobbyClient::CPlayer (0x54 bytes), 0x5d9e20
//   0x005deae0 Lobby::CSocketAddress (0x24 bytes), 0x5ec9f0 (0, 0)
//   0x005de4f0 Lobby::CImageDescription (0x18 bytes), 0x5ebfb0
//   0x0060ad90 Lobby::CLMMessageBlock (0x24 bytes), 0x601370 (0, 0)
//   0x00541710 Lobby::CGamePlayerStatus (0x18 bytes), 0x5ec1e0
//   0x0060a0f0 Lobby::CLMGeneric (0x14 bytes), 0x601e40
//   0x005dff30 LobbyClient::priv::CLobbyServer (0x20 bytes), 0x5c46b0
//   0x005bdc70 DirectX::CGameNetSession::CPlayerIndex (0x8 bytes), 0x5bd200 (0, 0)
//   0x005b82f0 DirectX::CDisplayMode (0x6c bytes), 0x5b6c30 (0)
//   0x005b8040 DirectX::CDirectDrawDevice (0x30 bytes), 0x5b6740
//   0x0060a7e0 Lobby::priv::CPlayerIndex (0xc bytes), 0x6065f0 (0)
//   0x005df410 Lobby::CLMLobbyServerList::CServerData (0x20 bytes, inline): two
//              empty strings at +0 and +0x10, both with n's low byte as allocator
// The elements are counted with 32-bit wrap-around like the originals' loops
// (callers pass small n).

#include "watcom/vector_base.h"
#include "game/framework/running_session.h"
#include "game/net/lobby_client_layout.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/ui/game_settings_layout.h"
#include "game/framework/directdraw_device_layout.h"
#include "game/graphics/direct_draw.h"
#include "game/net/protocol_layout.h"

#include "registration.h"
#include "msvc6/string.h"
#include "watcom/value_vector.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

namespace {

// The template's function on a vector of T, called directly (the original's
// slot 1 of every class above WCBareVectorBase<T>).
template <typename T>
void InitUpTo(VectorBase* self, std::int32_t n) {
    VectorOf<WCBareVectorBase<T>>(self)->WCBareVectorBase<T>::InitUpTo(n);
}

// The element sizes of the original's copies of the template.
static_assert(sizeof(void*) != 4 || (sizeof(game::ListColumn) == 0x20 && sizeof(game::ListLine) == 0x14));
static_assert(sizeof(void*) != 4 || (sizeof(game::DirkPlayer) == 0xcc && sizeof(game::CTeam) == 0x40));
static_assert(sizeof(void*) != 4 || (sizeof(game::framework::CRunningSession) == 0x60 &&
                                     sizeof(game::framework::CConnectionShortcut) == 0x40));
static_assert(sizeof(void*) != 4 ||
              (sizeof(game::lobby::StatusMessage) == 0xc && sizeof(game::lobby::ChatMessage) == 0x20));
static_assert(sizeof(void*) != 4 || (sizeof(game::lobby::PrivateChat) == 0x17c && sizeof(game::lobby::Group) == 0x11c));
static_assert(sizeof(void*) != 4 ||
              (sizeof(game::lobby::Player) == 0x54 && sizeof(game::lobby::SocketAddress) == 0x24));
static_assert(sizeof(void*) != 4 ||
              (sizeof(game::lobby::ImageDescription) == 0x18 && sizeof(game::framework::CLMMessageBlock) == 0x24));
static_assert(sizeof(void*) != 4 ||
              (sizeof(game::lobby::GamePlayerStatus) == 0x18 && sizeof(game::framework::CLMGeneric) == 0x14));
static_assert(sizeof(void*) != 4 ||
              (sizeof(game::framework::CLobbyServer) == 0x20 && sizeof(game::framework::SessionPlayerIndex) == 0x8));
static_assert(sizeof(void*) != 4 ||
              (sizeof(game::ddraw::SurfaceDesc) == 0x6c && sizeof(game::framework::DirectDrawDevice) == 0x30));
static_assert(sizeof(void*) != 4 ||
              (sizeof(game::lobby_protocol::PlayerIndex) == 0xc && sizeof(game::lobby::ServerData) == 0x20));
static_assert(sizeof(void*) != 4 || sizeof(msvc6::String) == 0x10);

}  // namespace

}  // namespace s3re::watcom

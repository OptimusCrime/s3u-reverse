// Constructors and destructors of the lobby's vectors: players, groups, chat
// and status messages, private chats, servers, socket addresses, image
// descriptions, game player status. What they do: watcom/vector_lifetime.h.
//
// Destructors of vectors with trivially destructible elements (their
// WCBareVectorBase<T>, and the class where another one is known):
//   0x0044cca0 kWCBareVectorBase_CStatusMessage         WCValOrderedVector<LobbyClient::CStatusMessage>
//   0x0044e240 kWCBareVectorBase_CStatusMessage         WCBareVectorBase<LobbyClient::CStatusMessage>
//   0x00541690 kWCBareVectorBase_CGamePlayerStatus          (wip/watcom-r6)
//   0x005f3de0 kWCBareVectorBase_voidp              WCPtrSortedVector<Lobby::CSocketAddress>
// Destructors, each element through its scalar deleting destructor (vtable
// slot 0) with flags 0; element size, T, class:
//   0x0044c4e0 0x54  LobbyClient::CPlayer           WCValSortedVector<LobbyClient::CPlayer>
//   0x0044d290 0x54  LobbyClient::CPlayer           WCBareVectorBase<LobbyClient::CPlayer>
//   0x005de3b0 0x54  LobbyClient::CPlayer           WCBareVectorBase<LobbyClient::CPlayer>
//   0x005de450 0x54  LobbyClient::CPlayer           WCBareVectorBase<LobbyClient::CPlayer>
//   0x0044c580 0x11c  LobbyClient::CGroup            WCValSortedVector<LobbyClient::CGroup>
//   0x0044d690 0x11c  LobbyClient::CGroup            WCBareVectorBase<LobbyClient::CGroup>
//   0x00458770 0x11c  LobbyClient::CGroup            WCBareVectorBase<LobbyClient::CGroup>
//   0x00458980 0x11c  LobbyClient::CGroup            WCBareVectorBase<LobbyClient::CGroup>
//   0x0044cbe0 0x20  LobbyClient::CChatMessage      WCValOrderedVector<LobbyClient::CChatMessage>
//   0x0044dd10 0x20  LobbyClient::CChatMessage      WCBareVectorBase<LobbyClient::CChatMessage>
//   0x0044de40 0x20  LobbyClient::CChatMessage      WCBareVectorBase<LobbyClient::CChatMessage>
//   0x00458d80 0x20  LobbyClient::CChatMessage      WCBareVectorBase<LobbyClient::CChatMessage>
//   0x0044cb20 0x17c  LobbyClient::CPrivateChat      WCValOrderedVector<LobbyClient::CPrivateChat>
//   0x0044db90 0x17c  LobbyClient::CPrivateChat      WCBareVectorBase<LobbyClient::CPrivateChat>
//   0x005dfd90 0x17c  LobbyClient::CPrivateChat      WCBareVectorBase<LobbyClient::CPrivateChat>
// Destructors, each element's string members destroyed inline (~string:
// erase(0, npos), then the buffer released, as 0x401b60 does) in the order
// given; element size, strings, class:
//   0x005dd760 0x18  strings at +0x8           WCValOrderedVector<Lobby::CImageDescription>
//   0x005dd8a0 0x24  strings at +0x14          WCValOrderedVector<Lobby::CSocketAddress>
//   0x005dd9c0 0x20  strings at +0x10, +0x0    WCValOrderedVector<Lobby::CLMLobbyServerList::CServerData>
//   0x005df7a0 0x20  strings at +0x10, +0x0    WCBareVectorBase<Lobby::CLMLobbyServerList::CServerData>
//   0x005ddba0 0x20  strings at +0x10, +0x0    WCValSortedVector<LobbyClient::priv::CLobbyServer>
//   0x005e0390 0x20  strings at +0x10, +0x0    WCBareVectorBase<LobbyClient::priv::CLobbyServer>
//   0x005de5e0 0x18  strings at +0x8           WCBareVectorBase<Lobby::CImageDescription>
//   0x005deb60 0x24  strings at +0x14          WCBareVectorBase<Lobby::CSocketAddress>
//   0x005dff70 0x20  strings at +0x10, +0x0    WCBareVectorBase<LobbyClient::priv::CLobbyServer>
//   0x005de9d0 0x18  strings at +0x8           WCBareVectorBase<Lobby::CImageDescription> (libs-r7)
//   0x005df1a0 0x24  strings at +0x14          WCBareVectorBase<Lobby::CSocketAddress> (libs-r7)
//   0x005e0170 0x20  strings at +0x10, +0x0    WCBareVectorBase<LobbyClient::priv::CLobbyServer> (libs-r7)
// (capacity, grow) constructors; element size, T, class:
//   0x0044ce90 32  CChatMessage          WCVectorBase_CChatMessage
//   0x00457fb0 32  CChatMessage          WCOrderedVectorBase_CChatMessage
//   0x00457f20 284  CGroup                WCSortedVectorBase_CGroup
//   0x00458500 284  CGroup                WCVectorBase_CGroup
//   0x005dde00 32  CLobbyServer          WCSortedVectorBase_CLobbyServer
//   0x005de010 32  CServerData           WCVectorBase_CServerData
//   0x005de090 32  CLobbyServer          WCVectorBase_CLobbyServer
//   0x005f3f40 32  CServerData           WCOrderedVectorBase_CServerData
//   0x005dde80 84  LobbyPlayer           WCVectorBase_LobbyPlayer
//   0x005ddf90 36  CSocketAddress        WCVectorBase_CSocketAddress
//   0x005ddf10 24  CImageDescription     WCVectorBase_CImageDescription
// (capacity) constructors, the bare part only; element size, T:
//   0x00458a60 32  CChatMessage
//   0x004586f0 284  CGroup
//   0x005de330 84  LobbyPlayer
//   0x005df8d0 380  CPrivateChat
//   0x005de570 24  CImageDescription

#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "registration.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>

namespace s3re::watcom {

using game::framework::CLobbyServer;
using game::lobby::ChatMessage;
using game::lobby::GamePlayerStatus;
using game::lobby::Group;
using game::lobby::ImageDescription;
using game::lobby::Player;
using game::lobby::PrivateChat;
using game::lobby::ServerData;
using game::lobby::SocketAddress;
using game::lobby::StatusMessage;

std::uint32_t VectorDestructor_5f3de0(VectorBase* self) {
    return DestroyVectorOf<WCPtrSortedVector<SocketAddress>>(self);
}

S3RE_FUNCTION(0x005f3de0, VectorDestructor_5f3de0);

}  // namespace s3re::watcom

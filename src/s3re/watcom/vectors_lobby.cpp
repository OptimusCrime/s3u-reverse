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
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/vector_lifetime.h"
#include "watcom/vector_lifetime_test_support.h"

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

// Purpose: Destructors of the lobby's vectors of plain records and of
// pointers to socket addresses: free the element block.
std::uint32_t __fastcall VectorDestructor_44cca0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<StatusMessage>>(self);
}
std::uint32_t __fastcall VectorDestructor_44e240(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<StatusMessage>>(self);
}
std::uint32_t __fastcall VectorDestructor_541690(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<GamePlayerStatus>>(self);
}
std::uint32_t __fastcall VectorDestructor_5f3de0(VectorBase* self, void*) {
    return DestroyVectorOf<WCPtrSortedVector<SocketAddress>>(self);
}

// Purpose: Destructors of the lobby's vectors of players, groups, chat
// messages and private chats: destroy each element, then free the block.
std::uint32_t __fastcall ElementVectorDestructor_44c4e0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<Player>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_44d290(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<Player>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_5de3b0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<Player>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_5de450(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<Player>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_44c580(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<Group>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_44d690(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<Group>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_458770(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<Group>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_458980(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<Group>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_44cbe0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<ChatMessage>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_44dd10(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<ChatMessage>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_44de40(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<ChatMessage>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_458d80(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<ChatMessage>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_44cb20(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<PrivateChat>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_44db90(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<PrivateChat>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_5dfd90(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<PrivateChat>>(self);
}

// Purpose: Destructors of the lobby's image descriptions, socket addresses
// and server lists: destroy each element's strings, then free the block.
std::uint32_t __fastcall ElementVectorDestructor_5dd760(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<ImageDescription>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_5dd8a0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<SocketAddress>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_5dd9c0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<ServerData>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_5df7a0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<ServerData>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_5ddba0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<CLobbyServer>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_5e0390(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<CLobbyServer>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_5de5e0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<ImageDescription>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_5deb60(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<SocketAddress>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_5dff70(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<CLobbyServer>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_5de9d0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<ImageDescription>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_5df1a0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<SocketAddress>>(self);
}
std::uint32_t __fastcall ElementVectorDestructor_5e0170(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<CLobbyServer>>(self);
}

// Purpose: Constructors of the lobby's vectors, with room for `capacity`
// elements and a growth step (the elements are constructed later, as they are
// added). They are constructors of the abstract bases, whose vtable they leave.
VectorBase* __fastcall VectorConstructor_44ce90(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<ChatMessage>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CChatMessage);
    return self;
}
VectorBase* __fastcall VectorConstructor_457fb0(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<ChatMessage>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_CChatMessage);
    return self;
}
VectorBase* __fastcall VectorConstructor_457f20(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValSortedVector<Group>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_CGroup);
    return self;
}
VectorBase* __fastcall VectorConstructor_458500(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValSortedVector<Group>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CGroup);
    return self;
}
VectorBase* __fastcall VectorConstructor_5dde00(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValSortedVector<CLobbyServer>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_CLobbyServer);
    return self;
}
VectorBase* __fastcall VectorConstructor_5de010(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<ServerData>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CServerData);
    return self;
}
VectorBase* __fastcall VectorConstructor_5de090(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValSortedVector<CLobbyServer>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CLobbyServer);
    return self;
}
VectorBase* __fastcall VectorConstructor_5f3f40(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<ServerData>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_CServerData);
    return self;
}
VectorBase* __fastcall VectorConstructor_5dde80(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValSortedVector<Player>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_LobbyPlayer);
    return self;
}
VectorBase* __fastcall VectorConstructor_5ddf90(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<SocketAddress>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CSocketAddress);
    return self;
}
VectorBase* __fastcall VectorConstructor_5ddf10(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<ImageDescription>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CImageDescription);
    return self;
}

// Purpose: Constructors of the bare part of the lobby's vectors; the derived
// constructors inlined around them set the rest.
VectorBase* __fastcall BareVectorConstructor_458a60(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVectorOf<ChatMessage>(self, capacity);
}
VectorBase* __fastcall BareVectorConstructor_4586f0(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVectorOf<Group>(self, capacity);
}
VectorBase* __fastcall BareVectorConstructor_5de330(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVectorOf<Player>(self, capacity);
}
VectorBase* __fastcall BareVectorConstructor_5df8d0(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVectorOf<PrivateChat>(self, capacity);
}
VectorBase* __fastcall BareVectorConstructor_5de570(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVectorOf<ImageDescription>(self, capacity);
}

S3RE_HOOK(0x0044cca0, VectorDestructor_44cca0, decltype(&VectorDestructor_44cca0), Original_VectorDestructor_44cca0,
          VectorDestructor_44cca0);
S3RE_HOOK(0x0044e240, VectorDestructor_44e240, decltype(&VectorDestructor_44e240), Original_VectorDestructor_44e240,
          VectorDestructor_44e240);
S3RE_HOOK(0x00541690, VectorDestructor_541690, decltype(&VectorDestructor_541690), Original_VectorDestructor_541690,
          VectorDestructor_541690);
S3RE_HOOK(0x005f3de0, VectorDestructor_5f3de0, decltype(&VectorDestructor_5f3de0), Original_VectorDestructor_5f3de0,
          VectorDestructor_5f3de0);
S3RE_HOOK(0x0044c4e0, ElementVectorDestructor_44c4e0, decltype(&ElementVectorDestructor_44c4e0),
          Original_ElementVectorDestructor_44c4e0, ElementVectorDestructor_44c4e0);
S3RE_HOOK(0x0044d290, ElementVectorDestructor_44d290, decltype(&ElementVectorDestructor_44d290),
          Original_ElementVectorDestructor_44d290, ElementVectorDestructor_44d290);
S3RE_HOOK(0x005de3b0, ElementVectorDestructor_5de3b0, decltype(&ElementVectorDestructor_5de3b0),
          Original_ElementVectorDestructor_5de3b0, ElementVectorDestructor_5de3b0);
S3RE_HOOK(0x005de450, ElementVectorDestructor_5de450, decltype(&ElementVectorDestructor_5de450),
          Original_ElementVectorDestructor_5de450, ElementVectorDestructor_5de450);
S3RE_HOOK(0x0044c580, ElementVectorDestructor_44c580, decltype(&ElementVectorDestructor_44c580),
          Original_ElementVectorDestructor_44c580, ElementVectorDestructor_44c580);
S3RE_HOOK(0x0044d690, ElementVectorDestructor_44d690, decltype(&ElementVectorDestructor_44d690),
          Original_ElementVectorDestructor_44d690, ElementVectorDestructor_44d690);
S3RE_HOOK(0x00458770, ElementVectorDestructor_458770, decltype(&ElementVectorDestructor_458770),
          Original_ElementVectorDestructor_458770, ElementVectorDestructor_458770);
S3RE_HOOK(0x00458980, ElementVectorDestructor_458980, decltype(&ElementVectorDestructor_458980),
          Original_ElementVectorDestructor_458980, ElementVectorDestructor_458980);
S3RE_HOOK(0x0044cbe0, ElementVectorDestructor_44cbe0, decltype(&ElementVectorDestructor_44cbe0),
          Original_ElementVectorDestructor_44cbe0, ElementVectorDestructor_44cbe0);
S3RE_HOOK(0x0044dd10, ElementVectorDestructor_44dd10, decltype(&ElementVectorDestructor_44dd10),
          Original_ElementVectorDestructor_44dd10, ElementVectorDestructor_44dd10);
S3RE_HOOK(0x0044de40, ElementVectorDestructor_44de40, decltype(&ElementVectorDestructor_44de40),
          Original_ElementVectorDestructor_44de40, ElementVectorDestructor_44de40);
S3RE_HOOK(0x00458d80, ElementVectorDestructor_458d80, decltype(&ElementVectorDestructor_458d80),
          Original_ElementVectorDestructor_458d80, ElementVectorDestructor_458d80);
S3RE_HOOK(0x0044cb20, ElementVectorDestructor_44cb20, decltype(&ElementVectorDestructor_44cb20),
          Original_ElementVectorDestructor_44cb20, ElementVectorDestructor_44cb20);
S3RE_HOOK(0x0044db90, ElementVectorDestructor_44db90, decltype(&ElementVectorDestructor_44db90),
          Original_ElementVectorDestructor_44db90, ElementVectorDestructor_44db90);
S3RE_HOOK(0x005dfd90, ElementVectorDestructor_5dfd90, decltype(&ElementVectorDestructor_5dfd90),
          Original_ElementVectorDestructor_5dfd90, ElementVectorDestructor_5dfd90);
S3RE_HOOK(0x005dd760, ElementVectorDestructor_5dd760, decltype(&ElementVectorDestructor_5dd760),
          Original_ElementVectorDestructor_5dd760, ElementVectorDestructor_5dd760);
S3RE_HOOK(0x005dd8a0, ElementVectorDestructor_5dd8a0, decltype(&ElementVectorDestructor_5dd8a0),
          Original_ElementVectorDestructor_5dd8a0, ElementVectorDestructor_5dd8a0);
S3RE_HOOK(0x005dd9c0, ElementVectorDestructor_5dd9c0, decltype(&ElementVectorDestructor_5dd9c0),
          Original_ElementVectorDestructor_5dd9c0, ElementVectorDestructor_5dd9c0);
S3RE_HOOK(0x005df7a0, ElementVectorDestructor_5df7a0, decltype(&ElementVectorDestructor_5df7a0),
          Original_ElementVectorDestructor_5df7a0, ElementVectorDestructor_5df7a0);
S3RE_HOOK(0x005ddba0, ElementVectorDestructor_5ddba0, decltype(&ElementVectorDestructor_5ddba0),
          Original_ElementVectorDestructor_5ddba0, ElementVectorDestructor_5ddba0);
S3RE_HOOK(0x005e0390, ElementVectorDestructor_5e0390, decltype(&ElementVectorDestructor_5e0390),
          Original_ElementVectorDestructor_5e0390, ElementVectorDestructor_5e0390);
S3RE_HOOK(0x005de5e0, ElementVectorDestructor_5de5e0, decltype(&ElementVectorDestructor_5de5e0),
          Original_ElementVectorDestructor_5de5e0, ElementVectorDestructor_5de5e0);
S3RE_HOOK(0x005deb60, ElementVectorDestructor_5deb60, decltype(&ElementVectorDestructor_5deb60),
          Original_ElementVectorDestructor_5deb60, ElementVectorDestructor_5deb60);
S3RE_HOOK(0x005dff70, ElementVectorDestructor_5dff70, decltype(&ElementVectorDestructor_5dff70),
          Original_ElementVectorDestructor_5dff70, ElementVectorDestructor_5dff70);
S3RE_HOOK(0x005de9d0, ElementVectorDestructor_5de9d0, decltype(&ElementVectorDestructor_5de9d0),
          Original_ElementVectorDestructor_5de9d0, ElementVectorDestructor_5de9d0);
S3RE_HOOK(0x005df1a0, ElementVectorDestructor_5df1a0, decltype(&ElementVectorDestructor_5df1a0),
          Original_ElementVectorDestructor_5df1a0, ElementVectorDestructor_5df1a0);
S3RE_HOOK(0x005e0170, ElementVectorDestructor_5e0170, decltype(&ElementVectorDestructor_5e0170),
          Original_ElementVectorDestructor_5e0170, ElementVectorDestructor_5e0170);
S3RE_HOOK(0x0044ce90, VectorConstructor_44ce90, decltype(&VectorConstructor_44ce90), Original_VectorConstructor_44ce90,
          VectorConstructor_44ce90);
S3RE_HOOK(0x00457fb0, VectorConstructor_457fb0, decltype(&VectorConstructor_457fb0), Original_VectorConstructor_457fb0,
          VectorConstructor_457fb0);
S3RE_HOOK(0x00457f20, VectorConstructor_457f20, decltype(&VectorConstructor_457f20), Original_VectorConstructor_457f20,
          VectorConstructor_457f20);
S3RE_HOOK(0x00458500, VectorConstructor_458500, decltype(&VectorConstructor_458500), Original_VectorConstructor_458500,
          VectorConstructor_458500);
S3RE_HOOK(0x005dde00, VectorConstructor_5dde00, decltype(&VectorConstructor_5dde00), Original_VectorConstructor_5dde00,
          VectorConstructor_5dde00);
S3RE_HOOK(0x005de010, VectorConstructor_5de010, decltype(&VectorConstructor_5de010), Original_VectorConstructor_5de010,
          VectorConstructor_5de010);
S3RE_HOOK(0x005de090, VectorConstructor_5de090, decltype(&VectorConstructor_5de090), Original_VectorConstructor_5de090,
          VectorConstructor_5de090);
S3RE_HOOK(0x005f3f40, VectorConstructor_5f3f40, decltype(&VectorConstructor_5f3f40), Original_VectorConstructor_5f3f40,
          VectorConstructor_5f3f40);
S3RE_HOOK(0x005dde80, VectorConstructor_5dde80, decltype(&VectorConstructor_5dde80), Original_VectorConstructor_5dde80,
          VectorConstructor_5dde80);
S3RE_HOOK(0x005ddf90, VectorConstructor_5ddf90, decltype(&VectorConstructor_5ddf90), Original_VectorConstructor_5ddf90,
          VectorConstructor_5ddf90);
S3RE_HOOK(0x005ddf10, VectorConstructor_5ddf10, decltype(&VectorConstructor_5ddf10), Original_VectorConstructor_5ddf10,
          VectorConstructor_5ddf10);
S3RE_HOOK(0x00458a60, BareVectorConstructor_458a60, decltype(&BareVectorConstructor_458a60),
          Original_BareVectorConstructor_458a60,
          BareVectorConstructor_458a60);
S3RE_HOOK(0x004586f0, BareVectorConstructor_4586f0, decltype(&BareVectorConstructor_4586f0),
          Original_BareVectorConstructor_4586f0,
          BareVectorConstructor_4586f0);
S3RE_HOOK(0x005de330, BareVectorConstructor_5de330, decltype(&BareVectorConstructor_5de330),
          Original_BareVectorConstructor_5de330,
          BareVectorConstructor_5de330);
S3RE_HOOK(0x005df8d0, BareVectorConstructor_5df8d0, decltype(&BareVectorConstructor_5df8d0),
          Original_BareVectorConstructor_5df8d0,
          BareVectorConstructor_5df8d0);
S3RE_HOOK(0x005de570, BareVectorConstructor_5de570, decltype(&BareVectorConstructor_5de570),
          Original_BareVectorConstructor_5de570,
          BareVectorConstructor_5de570);

#if S3RE_WITH_TESTS
namespace {

VectorBase* __fastcall WrongConstructor(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<ChatMessage>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_CChatMessage);  // 0x457fb0's class, not 0x44ce90's
    return self;
}

// A wrong element destructor: `destroy` for each element, then the rest of
// the vector's destructor.
template <typename Vector, typename Destroy>
std::uint32_t DestroyVectorWith(VectorBase* self, Destroy destroy) {
    const std::int32_t filled = self->filled;
    if (self->data != nullptr) {
        for (std::int32_t i = 0; i < filled; ++i) {
            destroy(VectorOf<Vector>(self)->data + i);
        }
    }
    self->filled = 0;
    const std::uint32_t eax = DestroyVectorOf<Vector>(self);
    self->filled = filled;
    return eax;
}

// Wrong: the elements destroyed with flags 1 (as if deleted).
std::uint32_t __fastcall WrongElementDestructor(VectorBase* self, void*) {
    return DestroyVectorWith<WCValSortedVector<Group>>(
        self, [](Group* element) { game::framework::DestructorOf(element).DeletingDestructor(1); });
}

// Wrong: only the first string of each element.
std::uint32_t __fastcall WrongStringElements(VectorBase* self, void*) {
    return DestroyVectorWith<WCValOrderedVector<ServerData>>(
        self, [](ServerData* element) { msvc6::String_Destroy(&element->address, nullptr); });
}

}  // namespace

S3RE_TEST(WatcomVectorsLobby_MatchOriginal) {
    for (const DestructorPair& pair : std::initializer_list<DestructorPair>{
             {Original_VectorDestructor_44cca0, &VectorDestructor_44cca0, 0x44cca0},
             {Original_VectorDestructor_44e240, &VectorDestructor_44e240, 0x44e240},
             {Original_VectorDestructor_541690, &VectorDestructor_541690, 0x541690},
             {Original_VectorDestructor_5f3de0, &VectorDestructor_5f3de0, 0x5f3de0},
         }) {
        if (!CompareDestructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const ConstructorPair& pair : std::initializer_list<ConstructorPair>{
             {Original_VectorConstructor_44ce90, &VectorConstructor_44ce90, 0x44ce90},
             {Original_VectorConstructor_457fb0, &VectorConstructor_457fb0, 0x457fb0},
             {Original_VectorConstructor_457f20, &VectorConstructor_457f20, 0x457f20},
             {Original_VectorConstructor_458500, &VectorConstructor_458500, 0x458500},
             {Original_VectorConstructor_5dde00, &VectorConstructor_5dde00, 0x5dde00},
             {Original_VectorConstructor_5de010, &VectorConstructor_5de010, 0x5de010},
             {Original_VectorConstructor_5de090, &VectorConstructor_5de090, 0x5de090},
             {Original_VectorConstructor_5f3f40, &VectorConstructor_5f3f40, 0x5f3f40},
             {Original_VectorConstructor_5dde80, &VectorConstructor_5dde80, 0x5dde80},
             {Original_VectorConstructor_5ddf90, &VectorConstructor_5ddf90, 0x5ddf90},
             {Original_VectorConstructor_5ddf10, &VectorConstructor_5ddf10, 0x5ddf10},
         }) {
        if (!CompareConstructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const BareConstructorPair& pair : std::initializer_list<BareConstructorPair>{
             {Original_BareVectorConstructor_458a60, &BareVectorConstructor_458a60, 0x458a60},
             {Original_BareVectorConstructor_4586f0, &BareVectorConstructor_4586f0, 0x4586f0},
             {Original_BareVectorConstructor_5de330, &BareVectorConstructor_5de330, 0x5de330},
             {Original_BareVectorConstructor_5df8d0, &BareVectorConstructor_5df8d0, 0x5df8d0},
             {Original_BareVectorConstructor_5de570, &BareVectorConstructor_5de570, 0x5de570},
         }) {
        if (!CompareBareConstructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const ElementPair& pair : std::initializer_list<ElementPair>{
             {Original_ElementVectorDestructor_44c4e0, &ElementVectorDestructor_44c4e0, 0x44c4e0, sizeof(Player)},
             {Original_ElementVectorDestructor_44d290, &ElementVectorDestructor_44d290, 0x44d290, sizeof(Player)},
             {Original_ElementVectorDestructor_5de3b0, &ElementVectorDestructor_5de3b0, 0x5de3b0, sizeof(Player)},
             {Original_ElementVectorDestructor_5de450, &ElementVectorDestructor_5de450, 0x5de450, sizeof(Player)},
             {Original_ElementVectorDestructor_44c580, &ElementVectorDestructor_44c580, 0x44c580, sizeof(Group)},
             {Original_ElementVectorDestructor_44d690, &ElementVectorDestructor_44d690, 0x44d690, sizeof(Group)},
             {Original_ElementVectorDestructor_458770, &ElementVectorDestructor_458770, 0x458770, sizeof(Group)},
             {Original_ElementVectorDestructor_458980, &ElementVectorDestructor_458980, 0x458980, sizeof(Group)},
             {Original_ElementVectorDestructor_44cbe0, &ElementVectorDestructor_44cbe0, 0x44cbe0, sizeof(ChatMessage)},
             {Original_ElementVectorDestructor_44dd10, &ElementVectorDestructor_44dd10, 0x44dd10, sizeof(ChatMessage)},
             {Original_ElementVectorDestructor_44de40, &ElementVectorDestructor_44de40, 0x44de40, sizeof(ChatMessage)},
             {Original_ElementVectorDestructor_458d80, &ElementVectorDestructor_458d80, 0x458d80, sizeof(ChatMessage)},
             {Original_ElementVectorDestructor_44cb20, &ElementVectorDestructor_44cb20, 0x44cb20, sizeof(PrivateChat)},
             {Original_ElementVectorDestructor_44db90, &ElementVectorDestructor_44db90, 0x44db90, sizeof(PrivateChat)},
             {Original_ElementVectorDestructor_5dfd90, &ElementVectorDestructor_5dfd90, 0x5dfd90, sizeof(PrivateChat)},
         }) {
        if (!CompareElementDestructor(ctx, pair, 300)) {
            return;
        }
    }
    for (const StringElementPair& pair : std::initializer_list<StringElementPair>{
             {Original_ElementVectorDestructor_5dd760, &ElementVectorDestructor_5dd760, 0x5dd760,
              sizeof(ImageDescription), {0x8}, 1},
             {Original_ElementVectorDestructor_5dd8a0, &ElementVectorDestructor_5dd8a0, 0x5dd8a0,
              sizeof(SocketAddress), {0x14}, 1},
             {Original_ElementVectorDestructor_5dd9c0, &ElementVectorDestructor_5dd9c0, 0x5dd9c0, sizeof(ServerData),
              {0x10, 0x0}, 2},
             {Original_ElementVectorDestructor_5df7a0, &ElementVectorDestructor_5df7a0, 0x5df7a0, sizeof(ServerData),
              {0x10, 0x0}, 2},
             {Original_ElementVectorDestructor_5ddba0, &ElementVectorDestructor_5ddba0, 0x5ddba0,
              sizeof(CLobbyServer), {0x10, 0x0}, 2},
             {Original_ElementVectorDestructor_5e0390, &ElementVectorDestructor_5e0390, 0x5e0390,
              sizeof(CLobbyServer), {0x10, 0x0}, 2},
             {Original_ElementVectorDestructor_5de5e0, &ElementVectorDestructor_5de5e0, 0x5de5e0,
              sizeof(ImageDescription), {0x8}, 1},
             {Original_ElementVectorDestructor_5deb60, &ElementVectorDestructor_5deb60, 0x5deb60,
              sizeof(SocketAddress), {0x14}, 1},
             {Original_ElementVectorDestructor_5dff70, &ElementVectorDestructor_5dff70, 0x5dff70,
              sizeof(CLobbyServer), {0x10, 0x0}, 2},
             {Original_ElementVectorDestructor_5de9d0, &ElementVectorDestructor_5de9d0, 0x5de9d0,
              sizeof(ImageDescription), {0x8}, 1},
             {Original_ElementVectorDestructor_5df1a0, &ElementVectorDestructor_5df1a0, 0x5df1a0,
              sizeof(SocketAddress), {0x14}, 1},
             {Original_ElementVectorDestructor_5e0170, &ElementVectorDestructor_5e0170, 0x5e0170,
              sizeof(CLobbyServer), {0x10, 0x0}, 2},
         }) {
        if (!CompareStringElements(ctx, pair, 300)) {
            return;
        }
    }
}
S3RE_TEST(WatcomVectorsLobby_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareConstructors(probe, {Original_VectorConstructor_44ce90, &WrongConstructor, 0x44ce90}, 50);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareElementDestructor(probe, {Original_ElementVectorDestructor_44c580, &WrongElementDestructor, 0x44c580,
                                         sizeof(Group)}, 50);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareStringElements(probe, {Original_ElementVectorDestructor_5dd9c0, &WrongStringElements, 0x5dd9c0,
                                      sizeof(ServerData), {0x10, 0}, 2}, 50);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom

#pragma once

// The original's vtable of every instance of the vector templates
// (watcom/value_vector.h, which includes this file): one specialization of
// StoreOriginalVtable (watcom/except.h) each. An instance whose vtable
// S3.EXE doesn't have (the original's compiler dropped the store: a
// derived class's or a base's follows at once) stores nothing.

#include "common/word_size.h"
#include "game/vtables.h"
#include "msvc6/virtual_class.h"
#include "watcom/value_vector.h"

#if !S3RE_64BIT()  // (nothing to store there: watcom/except.h)
namespace s3re::watcom {

// HFONT__*
template <>
inline void StoreOriginalVtable(WCBareVectorBase<SystemFont*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_HFONT);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<SystemFont*>*) {}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<SystemFont*>*) {}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<SystemFont*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_HFONT);
}

// game::CTeam
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::CTeam>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CTeam);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::CTeam>*) {}
template <>
inline void StoreOriginalVtable(WCSortedVectorBase<game::CTeam>*) {}
template <>
inline void StoreOriginalVtable(WCValSortedVector<game::CTeam>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSortedVector_CTeam);
}

// game::DirkPlayer
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::DirkPlayer>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CPlayer);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::DirkPlayer>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CPlayer);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::DirkPlayer>*) {}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::DirkPlayer>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CPlayer);
}

// game::ListColumn
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::ListColumn>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CColumn);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::ListColumn>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CColumn);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::ListColumn>*) {}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::ListColumn>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CColumn);
}

// game::ListLine
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::ListLine>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CLine);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::ListLine>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CLine);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::ListLine>*) {}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::ListLine>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CLine);
}

// game::ddraw::SurfaceDesc
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::ddraw::SurfaceDesc>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CDisplayMode);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::ddraw::SurfaceDesc>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CDisplayMode);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::ddraw::SurfaceDesc>*) {}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::ddraw::SurfaceDesc>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CDisplayMode);
}

// game::fileformats::SaveHeaderChunk
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::fileformats::SaveHeaderChunk>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_GameChunkDescription);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::fileformats::SaveHeaderChunk>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_GameChunkDescription);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::fileformats::SaveHeaderChunk>*) {}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::fileformats::SaveHeaderChunk>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_GameChunkDescription);
}

// game::framework::CConnectionShortcut
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::framework::CConnectionShortcut>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CConnectionShortcut);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::framework::CConnectionShortcut>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CConnectionShortcut);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::framework::CConnectionShortcut>*) {}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::framework::CConnectionShortcut>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CConnectionShortcut);
}

// game::framework::CLMGeneric
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::framework::CLMGeneric>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CLMGeneric);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::framework::CLMGeneric>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CLMGeneric);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::framework::CLMGeneric>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_CLMGeneric);
}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::framework::CLMGeneric>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CLMGeneric);
}

// game::framework::CLMMessageBlock
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::framework::CLMMessageBlock>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CLMMessageBlock);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::framework::CLMMessageBlock>*) {}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::framework::CLMMessageBlock>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_CLMMessageBlock);
}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::framework::CLMMessageBlock>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CLMMessageBlock);
}

// game::framework::CLobbyServer
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::framework::CLobbyServer>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CLobbyServer);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::framework::CLobbyServer>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CLobbyServer);
}
template <>
inline void StoreOriginalVtable(WCSortedVectorBase<game::framework::CLobbyServer>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_CLobbyServer);
}
template <>
inline void StoreOriginalVtable(WCValSortedVector<game::framework::CLobbyServer>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSortedVector_CLobbyServer);
}

// game::framework::CPlayer*, in the pointer vectors
template <>
inline void StoreOriginalVtable(WCPtrVectorBase<game::framework::CPlayer, WCSortedVectorBase<void*>>*) {}
template <>
inline void StoreOriginalVtable(WCPtrSortedVector<game::framework::CPlayer>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrSortedVector_CPlayer);
}

// game::framework::CRunningSession
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::framework::CRunningSession>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CRunningSession);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::framework::CRunningSession>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CRunningSession);
}
template <>
inline void StoreOriginalVtable(WCSortedVectorBase<game::framework::CRunningSession>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_CRunningSession);
}
template <>
inline void StoreOriginalVtable(WCValSortedVector<game::framework::CRunningSession>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSortedVector_CRunningSession);
}

// game::framework::DirectDrawDevice
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::framework::DirectDrawDevice>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CDirectDrawDevice);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::framework::DirectDrawDevice>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CDirectDrawDevice);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::framework::DirectDrawDevice>*) {}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::framework::DirectDrawDevice>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CDirectDrawDevice);
}

// game::framework::SessionPlayerIndex
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::framework::SessionPlayerIndex>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_NetPlayerIndex);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::framework::SessionPlayerIndex>*) {}
template <>
inline void StoreOriginalVtable(WCSortedVectorBase<game::framework::SessionPlayerIndex>*) {}
template <>
inline void StoreOriginalVtable(WCValSortedVector<game::framework::SessionPlayerIndex>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSortedVector_NetPlayerIndex);
}

// game::lobby::ChatMessage
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::lobby::ChatMessage>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CChatMessage);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::lobby::ChatMessage>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CChatMessage);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::lobby::ChatMessage>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_CChatMessage);
}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::lobby::ChatMessage>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CChatMessage);
}

// game::lobby::GamePlayerStatus
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::lobby::GamePlayerStatus>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CGamePlayerStatus);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::lobby::GamePlayerStatus>*) {}
template <>
inline void StoreOriginalVtable(WCSortedVectorBase<game::lobby::GamePlayerStatus>*) {}
template <>
inline void StoreOriginalVtable(WCValSortedVector<game::lobby::GamePlayerStatus>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSortedVector_CGamePlayerStatus);
}

// game::lobby::Group
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::lobby::Group>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CGroup);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::lobby::Group>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CGroup);
}
template <>
inline void StoreOriginalVtable(WCSortedVectorBase<game::lobby::Group>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_CGroup);
}
template <>
inline void StoreOriginalVtable(WCValSortedVector<game::lobby::Group>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSortedVector_CGroup);
}

// game::lobby::ImageDescription
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::lobby::ImageDescription>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CImageDescription);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::lobby::ImageDescription>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CImageDescription);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::lobby::ImageDescription>*) {}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::lobby::ImageDescription>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CImageDescription);
}

// game::lobby::Player
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::lobby::Player>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_LobbyPlayer);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::lobby::Player>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_LobbyPlayer);
}
template <>
inline void StoreOriginalVtable(WCSortedVectorBase<game::lobby::Player>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_LobbyPlayer);
}
template <>
inline void StoreOriginalVtable(WCValSortedVector<game::lobby::Player>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSortedVector_LobbyPlayer);
}

// game::lobby::PrivateChat
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::lobby::PrivateChat>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CPrivateChat);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::lobby::PrivateChat>*) {}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::lobby::PrivateChat>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_CPrivateChat);
}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::lobby::PrivateChat>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CPrivateChat);
}

// game::lobby::ServerData
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::lobby::ServerData>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CServerData);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::lobby::ServerData>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CServerData);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::lobby::ServerData>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_CServerData);
}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::lobby::ServerData>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CServerData);
}

// game::lobby::SocketAddress
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::lobby::SocketAddress>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CSocketAddress);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::lobby::SocketAddress>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CSocketAddress);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::lobby::SocketAddress>*) {}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::lobby::SocketAddress>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CSocketAddress);
}

// game::lobby::SocketAddress*, in the pointer vectors
template <>
inline void StoreOriginalVtable(WCPtrVectorBase<game::lobby::SocketAddress, WCSortedVectorBase<void*>>*) {}
template <>
inline void StoreOriginalVtable(WCPtrSortedVector<game::lobby::SocketAddress>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrSortedVector_CSocketAddress);
}

// game::lobby::StatusMessage
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::lobby::StatusMessage>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CStatusMessage);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::lobby::StatusMessage>*) {}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::lobby::StatusMessage>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_CStatusMessage);
}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::lobby::StatusMessage>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CStatusMessage);
}

// game::lobby_protocol::PlayerIndex
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::lobby_protocol::PlayerIndex>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_LobbyPlayerIndex);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::lobby_protocol::PlayerIndex>*) {}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::lobby_protocol::PlayerIndex>*) {}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::lobby_protocol::PlayerIndex>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_LobbyPlayerIndex);
}

// game::net::CAcknowledgeType*, in the pointer vectors
template <>
inline void StoreOriginalVtable(WCPtrVectorBase<game::net::CAcknowledgeType, WCOrderedVectorBase<void*>>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrVectorBase_CAcknowledgeType);
}
template <>
inline void StoreOriginalVtable(WCPtrOrderedVector<game::net::CAcknowledgeType>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrOrderedVector_CAcknowledgeType);
}

// game::net::CAnnounceType*, in the pointer vectors
template <>
inline void StoreOriginalVtable(WCPtrVectorBase<game::net::CAnnounceType, WCSortedVectorBase<void*>>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrVectorBase_CAnnounceType);
}
template <>
inline void StoreOriginalVtable(WCPtrSortedVector<game::net::CAnnounceType>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrSortedVector_CAnnounceType);
}

// game::net::CExecuteType*, in the pointer vectors
template <>
inline void StoreOriginalVtable(WCPtrVectorBase<game::net::CExecuteType, WCSortedVectorBase<void*>>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrVectorBase_CExecuteType);
}
template <>
inline void StoreOriginalVtable(WCPtrSortedVector<game::net::CExecuteType>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrSortedVector_CExecuteType);
}

// game::net::CRequestType*, in the pointer vectors
template <>
inline void StoreOriginalVtable(WCPtrVectorBase<game::net::CRequestType, WCOrderedVectorBase<void*>>*) {}
template <>
inline void StoreOriginalVtable(WCPtrOrderedVector<game::net::CRequestType>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrOrderedVector_CRequestType);
}

// game::ui::CScreenElement*
template <>
inline void StoreOriginalVtable(WCBareVectorBase<game::ui::CScreenElement*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_CScreenElementP);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<game::ui::CScreenElement*>*) {}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<game::ui::CScreenElement*>*) {}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<game::ui::CScreenElement*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_CScreenElementP);
}

// int
template <>
inline void StoreOriginalVtable(WCBareVectorBase<int>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_int);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<int>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_int);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<int>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_int);
}
template <>
inline void StoreOriginalVtable(WCSortedVectorBase<int>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_int);
}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<int>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_int);
}
template <>
inline void StoreOriginalVtable(WCValSortedVector<int>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSortedVector_int);
}

// long
template <>
inline void StoreOriginalVtable(WCBareVectorBase<Long>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_long);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<Long>*) {}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<Long>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_long);
}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<Long>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_long);
}

// msvc6::String
template <>
inline void StoreOriginalVtable(WCBareVectorBase<msvc6::String>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_String);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<msvc6::String>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_String);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<msvc6::String>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_String);
}
template <>
inline void StoreOriginalVtable(WCSortedVectorBase<msvc6::String>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_String);
}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<msvc6::String>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_String);
}
template <>
inline void StoreOriginalVtable(WCValSortedVector<msvc6::String>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSortedVector_String);
}

// unsigned
template <>
inline void StoreOriginalVtable(WCBareVectorBase<unsigned>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_uint);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<unsigned>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_uint);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<unsigned>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_uint);
}
template <>
inline void StoreOriginalVtable(WCSortedVectorBase<unsigned>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_uint);
}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<unsigned>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_uint);
}
template <>
inline void StoreOriginalVtable(WCValSortedVector<unsigned>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSortedVector_uint);
}

// unsigned long
template <>
inline void StoreOriginalVtable(WCBareVectorBase<UnsignedLong>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_ulong);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<UnsignedLong>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_ulong);
}
template <>
inline void StoreOriginalVtable(WCSortedVectorBase<UnsignedLong>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_ulong);
}
template <>
inline void StoreOriginalVtable(WCValSortedVector<UnsignedLong>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSortedVector_ulong);
}

// unsigned short
template <>
inline void StoreOriginalVtable(WCBareVectorBase<unsigned short>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_ushort);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<unsigned short>*) {}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<unsigned short>*) {}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<unsigned short>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_ushort);
}

// void*
template <>
inline void StoreOriginalVtable(WCBareVectorBase<void*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCBareVectorBase_voidp);
}
template <>
inline void StoreOriginalVtable(WCVectorBase<void*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_voidp);
}
template <>
inline void StoreOriginalVtable(WCOrderedVectorBase<void*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_voidp);
}
template <>
inline void StoreOriginalVtable(WCSortedVectorBase<void*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_voidp);
}
template <>
inline void StoreOriginalVtable(WCValOrderedVector<void*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValOrderedVector_voidp);
}

}  // namespace s3re::watcom
#endif

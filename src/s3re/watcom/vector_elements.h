#pragma once

// What Watcom's vector templates (watcom/value_vector.h) do with their
// elements: VectorElement<T> for the values in a vector, PointedElement<T>
// for the objects behind a WCPtr...Vector's pointers. Every class the game
// has in a vector has its specialization declared here, so that no file can
// miss it; the functions are in watcom/vector_elements.cpp.

#include "watcom/element_classes.h"

#include <cstdint>
#include <string>
#include <type_traits>

namespace s3re::watcom {

// Numbers and pointers.
template <typename T>
struct VectorElement {
    static constexpr bool kTrivialConstructor = true;
    static constexpr bool kTrivialDestructor = true;
    static void Copy(T* to, const T& from) {
        static_assert(std::is_trivially_copyable_v<T>);  // `to` isn't built yet
        *to = from;
    }
    static std::uint32_t Equal(const T* a, const T* b) { return *a == *b ? 1 : 0; }
    static std::uint32_t Less(const T* a, const T* b) { return *a < *b ? 1 : 0; }
};

// The classes. A trivial constructor or destructor isn't called at all.
template <typename T>
struct ClassElement {
    static constexpr bool kTrivialConstructor = false;
    static constexpr bool kTrivialDestructor = false;
    // The default constructor in place. (`last`: InitUpTo's argument, whose
    // stack slot the original's inlined string constructors read as their
    // allocator byte.)
    static void Construct(T* element, std::int32_t last);
    static void Destroy(T* element);
    // The vector's copy constructor; defined only for classes in a vector
    // that is copied.
    static void Copy(T* to, const T& from);
    // Not 0 for true. Without a Less there is no sorted vector of them.
    static std::uint32_t Equal(const T* a, const T* b);
    static std::uint32_t Less(const T* a, const T* b);
};

template <>
struct VectorElement<game::DirkPlayer> : ClassElement<game::DirkPlayer> {};  // Dirk::CPlayer
template <>
struct VectorElement<game::CTeam> : ClassElement<game::CTeam> {};
template <>
struct VectorElement<game::ListColumn> : ClassElement<game::ListColumn> {};  // CListView::CColumn
template <>
struct VectorElement<game::ListLine> : ClassElement<game::ListLine> {};  // CListView::CLine
// GameChunkDescription
template <>
struct VectorElement<game::fileformats::SaveHeaderChunk> : ClassElement<game::fileformats::SaveHeaderChunk> {
    static constexpr bool kTrivialConstructor = true;
    static constexpr bool kTrivialDestructor = true;
};
// DirectX::CDirectDrawDevice
template <>
struct VectorElement<game::framework::DirectDrawDevice> : ClassElement<game::framework::DirectDrawDevice> {};
// DirectX::CDisplayMode (a DDSURFACEDESC)
template <>
struct VectorElement<game::ddraw::SurfaceDesc> : ClassElement<game::ddraw::SurfaceDesc> {
    static constexpr bool kTrivialDestructor = true;
};
template <>
struct VectorElement<game::framework::CRunningSession> : ClassElement<game::framework::CRunningSession> {};
template <>
struct VectorElement<game::framework::CConnectionShortcut> : ClassElement<game::framework::CConnectionShortcut> {};
// DirectX::CGameNetSession::CPlayerIndex
template <>
struct VectorElement<game::framework::SessionPlayerIndex> : ClassElement<game::framework::SessionPlayerIndex> {
    static constexpr bool kTrivialDestructor = true;
};
template <>
struct VectorElement<game::lobby::Player> : ClassElement<game::lobby::Player> {};  // LobbyClient::CPlayer
template <>
struct VectorElement<game::lobby::Group> : ClassElement<game::lobby::Group> {};  // LobbyClient::CGroup
// LobbyClient::CChatMessage
template <>
struct VectorElement<game::lobby::ChatMessage> : ClassElement<game::lobby::ChatMessage> {};
// LobbyClient::CPrivateChat
template <>
struct VectorElement<game::lobby::PrivateChat> : ClassElement<game::lobby::PrivateChat> {};
// LobbyClient::CStatusMessage
template <>
struct VectorElement<game::lobby::StatusMessage> : ClassElement<game::lobby::StatusMessage> {
    static constexpr bool kTrivialDestructor = true;
};
template <>
struct VectorElement<game::framework::CLobbyServer> : ClassElement<game::framework::CLobbyServer> {};
// Lobby::CLMLobbyServerList::CServerData
template <>
struct VectorElement<game::lobby::ServerData> : ClassElement<game::lobby::ServerData> {};
// Lobby::CSocketAddress
template <>
struct VectorElement<game::lobby::SocketAddress> : ClassElement<game::lobby::SocketAddress> {};
// Lobby::CImageDescription
template <>
struct VectorElement<game::lobby::ImageDescription> : ClassElement<game::lobby::ImageDescription> {};
// Lobby::CGamePlayerStatus
template <>
struct VectorElement<game::lobby::GamePlayerStatus> : ClassElement<game::lobby::GamePlayerStatus> {
    static constexpr bool kTrivialDestructor = true;
};
template <>
struct VectorElement<game::framework::CLMGeneric> : ClassElement<game::framework::CLMGeneric> {};
template <>
struct VectorElement<game::framework::CLMMessageBlock> : ClassElement<game::framework::CLMMessageBlock> {};
// Lobby::priv::CPlayerIndex
template <>
struct VectorElement<game::lobby_protocol::PlayerIndex> : ClassElement<game::lobby_protocol::PlayerIndex> {};
template <>
struct VectorElement<std::string> : ClassElement<std::string> {};

// The objects behind the pointers of a WCPtrOrderedVector or
// WCPtrSortedVector: their own operator== and operator< (no Less: never
// sorted).
template <typename T>
struct PointedElement {
    static std::uint32_t Equal(T* a, T* b);
    static std::uint32_t Less(T* a, T* b);
};

}  // namespace s3re::watcom

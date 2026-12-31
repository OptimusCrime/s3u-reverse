// The elements of the game's Watcom vectors (watcom/vector_elements.h): each
// class's own default constructor, destructor and comparisons.
// The comparisons are the original's slot functions (Equivalent,
// LessThan), some of them shared by several classes: an id or key in the
// first dword (0x427fc0), or at +4 (0x44c4a0, 0x44c4c0).

#include "watcom/vector_elements.h"

#include "game/call.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/framework/directdraw_device_layout.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/framework/running_session.h"
#include "game/framework/virtuals.h"
#include "game/graphics/direct_draw.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/protocol_layout.h"
#include "game/net/socket_address.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/ui_control_fields.h"
#include "msvc6/string.h"

#include <cstdint>
#include <cstring>
#include <type_traits>

// The comparisons the original compiled per element type.
namespace s3re::game {
// game/framework/console_thread_small.cpp
std::uint32_t WCValOrderedVector_String_Equals(const s3re::msvc6::String* a, const s3re::msvc6::String* b);
// game/ui/ui_control_members.cpp
std::uint32_t CColumnVector_BaseEquivalent(const ListColumn* a, const ListColumn* b);
// game/net/lobby_client.cpp
std::uint32_t Lobby_CallCompare_5ddb60(const lobby::ServerData* a, const lobby::ServerData* b);
}  // namespace s3re::game

namespace s3re::watcom {
// watcom/vector_callbacks.cpp
std::uint32_t StringVectorLessThan(const s3re::msvc6::String* left, const s3re::msvc6::String* right);
// watcom/lobby_record_vectors.cpp
std::uint32_t LobbyStatusMessageEquivalent(s3re::game::lobby::StatusMessage* a,
                                           const s3re::game::lobby::StatusMessage* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_44cb00(s3re::game::lobby::PrivateChat* a, const s3re::game::lobby::PrivateChat* b);
// watcom/lobby_record_vectors.cpp
std::uint32_t LobbyGroupLess(s3re::game::lobby::Group* a, s3re::game::lobby::Group* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_44cbc0(s3re::game::lobby::ChatMessage* a, const s3re::game::lobby::ChatMessage* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_462960(s3re::game::framework::CRunningSession* a,
                                    const s3re::game::framework::CRunningSession* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_462980(s3re::game::framework::CRunningSession* a,
                                    const s3re::game::framework::CRunningSession* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_462ac0(s3re::game::framework::CPlayer* const* a, s3re::game::framework::CPlayer* const* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_462ae0(s3re::game::framework::CPlayer* const* a, s3re::game::framework::CPlayer* const* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_4682f0(s3re::game::framework::CConnectionShortcut* a,
                                    const s3re::game::framework::CConnectionShortcut* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_472340(s3re::game::net::CAcknowledgeType* const* a,
                                    s3re::game::net::CAcknowledgeType* const* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_4722a0(s3re::game::net::CAnnounceType* const* a, s3re::game::net::CAnnounceType* const* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_4722c0(s3re::game::net::CAnnounceType* const* a, s3re::game::net::CAnnounceType* const* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_472220(s3re::game::net::CRequestType* const* a, s3re::game::net::CRequestType* const* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_472180(s3re::game::net::CExecuteType* const* a, s3re::game::net::CExecuteType* const* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_4721a0(s3re::game::net::CExecuteType* const* a, s3re::game::net::CExecuteType* const* b);
// watcom/vector_callbacks.cpp
std::uint32_t ChunkDescriptionEquivalent(const s3re::game::fileformats::SaveHeaderChunk* left,
                                         const s3re::game::fileformats::SaveHeaderChunk* right);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_541650(const s3re::game::lobby::GamePlayerStatus* a,
                                    const s3re::game::lobby::GamePlayerStatus* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_541670(const s3re::game::lobby::GamePlayerStatus* a,
                                    const s3re::game::lobby::GamePlayerStatus* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_5b7bf0(const s3re::game::ddraw::SurfaceDesc* a, const s3re::game::ddraw::SurfaceDesc* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_5b7aa0(const s3re::game::framework::DirectDrawDevice* a,
                                    const s3re::game::framework::DirectDrawDevice* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_5bdbb0(s3re::game::framework::SessionPlayerIndex* a,
                                    const s3re::game::framework::SessionPlayerIndex* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_5dd880(s3re::game::lobby::SocketAddress* a, const s3re::game::lobby::SocketAddress* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_5ddb80(s3re::game::framework::CLobbyServer* a,
                                    const s3re::game::framework::CLobbyServer* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_5dd740(const s3re::game::lobby::ImageDescription* a,
                                    const s3re::game::lobby::ImageDescription* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_5f3da0(s3re::game::lobby::SocketAddress* const* a,
                                    s3re::game::lobby::SocketAddress* const* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_5f3dc0(s3re::game::lobby::SocketAddress* const* a,
                                    s3re::game::lobby::SocketAddress* const* b);
// watcom/vector_callbacks.cpp
std::uint32_t VectorCallback_609920(s3re::game::framework::CLMGeneric* a, const s3re::game::framework::CLMGeneric* b);
// watcom/vector_callbacks.cpp
std::uint32_t MessageBlockVectorEquivalent(s3re::game::framework::CLMMessageBlock* a,
                                           s3re::game::framework::CLMMessageBlock* b);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here: the element
// constructors.
// framework/directx_drawer.cpp
ddraw::SurfaceDesc* DirectX_CDisplayMode_Construct(ddraw::SurfaceDesc* self, const void* desc);
// net/protocol_messages.cpp
// framework/framework_helpers.cpp
::s3re::game::lobby::ImageDescription* Lobby_CImageDescription_Construct(::s3re::game::lobby::ImageDescription* self);
std::uint32_t* Lobby_CGamePlayerStatus_Construct(std::uint32_t* self);  // framework/framework_helpers.cpp
// framework/framework_helpers.cpp
::s3re::game::lobby::StatusMessage* LobbyClient_CStatusMessage_ConstructEmpty(::s3re::game::lobby::StatusMessage* self);
}  // namespace s3re::game

namespace s3re::watcom {

namespace {

// The original's comparison function of the element type (some take the left
// one as not const). Where the linker gave a class the equal code of another
// one's (0x427fc0, 0x44c4a0, 0x44c4c0: the first field, or the one after the
// vtable pointer), the comparison is written out: in 64-bit that field is
// somewhere else, or 8 bytes long.
template <typename A, typename B, typename Element>
std::uint32_t Compare(std::uint32_t (*slot)(A, B), const Element* a, const Element* b) {
    return slot(const_cast<Element*>(a), const_cast<Element*>(b));
}

// Through the element's own vtable (slot 0, the scalar deleting destructor),
// flags 0: destroy, don't free.
void DestroyThroughVtable(void* element) { game::framework::DestructorOf(element).DeletingDestructor(0); }

void DestroyStrings(msvc6::String& first, msvc6::String& second) {
    first.Destroy();
    second.Destroy();
}

void EmptyString(msvc6::String& string) {
    string.ptr = nullptr;
    string.len = 0;
    string.res = 0;
}

}  // namespace

// Dirk::CPlayer
template <>
void ClassElement<game::DirkPlayer>::Construct(game::DirkPlayer* element, std::int32_t) {
    ::new (element) game::DirkPlayer();
}
template <>
void ClassElement<game::DirkPlayer>::Copy(game::DirkPlayer* to, const game::DirkPlayer& from) {
    ::new (to) game::DirkPlayer(from);
}
template <>
void ClassElement<game::DirkPlayer>::Destroy(game::DirkPlayer* element) {
    element->~DirkPlayer();
}
template <>
std::uint32_t ClassElement<game::DirkPlayer>::Equal(const game::DirkPlayer* a, const game::DirkPlayer* b) {
    return a->value10 == b->value10 ? 1 : 0;
}

// Dirk::CTeam
template <>
void ClassElement<game::CTeam>::Construct(game::CTeam* element, std::int32_t) {
    ::new (element) game::CTeam();
}
template <>
void ClassElement<game::CTeam>::Copy(game::CTeam* to, const game::CTeam& from) {
    ::new (to) game::CTeam(from);
}
template <>
void ClassElement<game::CTeam>::Destroy(game::CTeam* element) {
    element->~CTeam();
}
template <>
std::uint32_t ClassElement<game::CTeam>::Equal(const game::CTeam* a, const game::CTeam* b) {
    return a->id == b->id ? 1 : 0;
}
template <>
std::uint32_t ClassElement<game::CTeam>::Less(const game::CTeam* a, const game::CTeam* b) {
    return a->id < b->id ? 1 : 0;
}

// CListView::CColumn
template <>
void ClassElement<game::ListColumn>::Construct(game::ListColumn* element, std::int32_t) {
    element->ConstructDefault();
}
template <>
void ClassElement<game::ListColumn>::Destroy(game::ListColumn* element) {
    element->Destroy();
}
template <>
std::uint32_t ClassElement<game::ListColumn>::Equal(const game::ListColumn* a, const game::ListColumn* b) {
    return Compare(&game::CColumnVector_BaseEquivalent, a, b);
}

// CListView::CLine
template <>
void ClassElement<game::ListLine>::Construct(game::ListLine* element, std::int32_t) {
    element->ConstructDefault();
}
template <>
void ClassElement<game::ListLine>::Destroy(game::ListLine* element) {
    element->Destroy();
}
template <>
std::uint32_t ClassElement<game::ListLine>::Equal(const game::ListLine* a, const game::ListLine* b) {
    return a->index == b->index ? 1 : 0;
}

// GameChunkDescription
template <>
void ClassElement<game::fileformats::SaveHeaderChunk>::Copy(game::fileformats::SaveHeaderChunk* to,
                                                            const game::fileformats::SaveHeaderChunk& from) {
    if (to != nullptr) {
        std::memcpy(to, &from, sizeof *to);
    }
}
template <>
std::uint32_t ClassElement<game::fileformats::SaveHeaderChunk>::Equal(const game::fileformats::SaveHeaderChunk* a,
                                                                      const game::fileformats::SaveHeaderChunk* b) {
    return Compare(&ChunkDescriptionEquivalent, a, b);
}

// DirectX::CDirectDrawDevice
template <>
void ClassElement<game::framework::DirectDrawDevice>::Construct(game::framework::DirectDrawDevice* element,
                                                                std::int32_t) {
    ::new (element) game::framework::DirectDrawDevice();
}
template <>
void ClassElement<game::framework::DirectDrawDevice>::Destroy(game::framework::DirectDrawDevice* element) {
    element->~DirectDrawDevice();
}
template <>
void ClassElement<game::framework::DirectDrawDevice>::Copy(game::framework::DirectDrawDevice* to,
                                                           const game::framework::DirectDrawDevice& from) {
    ::new (to) game::framework::DirectDrawDevice(from);
}
template <>
std::uint32_t ClassElement<game::framework::DirectDrawDevice>::Equal(const game::framework::DirectDrawDevice* a,
                                                                     const game::framework::DirectDrawDevice* b) {
    return Compare(&VectorCallback_5b7aa0, a, b);
}

// DirectX::CDisplayMode
template <>
void ClassElement<game::ddraw::SurfaceDesc>::Construct(game::ddraw::SurfaceDesc* element, std::int32_t) {
    game::DirectX_CDisplayMode_Construct(element, nullptr);
}
template <>
void ClassElement<game::ddraw::SurfaceDesc>::Copy(game::ddraw::SurfaceDesc* to, const game::ddraw::SurfaceDesc& from) {
    if (to != nullptr) {
        *to = from;
    }
}
template <>
std::uint32_t ClassElement<game::ddraw::SurfaceDesc>::Equal(const game::ddraw::SurfaceDesc* a,
                                                            const game::ddraw::SurfaceDesc* b) {
    return Compare(&VectorCallback_5b7bf0, a, b);
}

// DirectX::CRunningSession
template <>
void ClassElement<game::framework::CRunningSession>::Construct(game::framework::CRunningSession* element,
                                                               std::int32_t) {
    ::new (element) game::framework::CRunningSession();
}
template <>
void ClassElement<game::framework::CRunningSession>::Destroy(game::framework::CRunningSession* element) {
    element->~CRunningSession();
}
template <>
std::uint32_t ClassElement<game::framework::CRunningSession>::Equal(const game::framework::CRunningSession* a,
                                                                    const game::framework::CRunningSession* b) {
    return Compare(&VectorCallback_462960, a, b);
}
template <>
std::uint32_t ClassElement<game::framework::CRunningSession>::Less(const game::framework::CRunningSession* a,
                                                                   const game::framework::CRunningSession* b) {
    return Compare(&VectorCallback_462980, a, b);
}

template <>
void ClassElement<game::framework::CRunningSession>::Copy(game::framework::CRunningSession* to,
                                                          const game::framework::CRunningSession& from) {
    ::new (to) game::framework::CRunningSession(from);
}

// DirectX::CConnectionShortcut
template <>
void ClassElement<game::framework::CConnectionShortcut>::Construct(game::framework::CConnectionShortcut* element,
                                                                   std::int32_t) {
    ::new (element) game::framework::CConnectionShortcut();
}
template <>
void ClassElement<game::framework::CConnectionShortcut>::Copy(game::framework::CConnectionShortcut* to,
                                                              const game::framework::CConnectionShortcut& from) {
    ::new (to) game::framework::CConnectionShortcut(from);
}
template <>
void ClassElement<game::framework::CConnectionShortcut>::Destroy(game::framework::CConnectionShortcut* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::framework::CConnectionShortcut>::Equal(const game::framework::CConnectionShortcut* a,
                                                                        const game::framework::CConnectionShortcut* b) {
    return Compare(&VectorCallback_4682f0, a, b);
}

// DirectX::CGameNetSession::CPlayerIndex
template <>
void ClassElement<game::framework::SessionPlayerIndex>::Construct(game::framework::SessionPlayerIndex* element,
                                                                  std::int32_t) {
    ::new (element) game::framework::SessionPlayerIndex{};
}
template <>
void ClassElement<game::framework::SessionPlayerIndex>::Copy(game::framework::SessionPlayerIndex* to,
                                                             const game::framework::SessionPlayerIndex& from) {
    if (to != nullptr) {
        *to = from;
    }
}
template <>
std::uint32_t ClassElement<game::framework::SessionPlayerIndex>::Equal(const game::framework::SessionPlayerIndex* a,
                                                                       const game::framework::SessionPlayerIndex* b) {
    return a->id == b->id ? 1 : 0;
}
template <>
std::uint32_t ClassElement<game::framework::SessionPlayerIndex>::Less(const game::framework::SessionPlayerIndex* a,
                                                                      const game::framework::SessionPlayerIndex* b) {
    return Compare(&VectorCallback_5bdbb0, a, b);
}

// LobbyClient::CPlayer
template <>
void ClassElement<game::lobby::Player>::Construct(game::lobby::Player* element, std::int32_t) {
    ::new (element) game::lobby::Player();
}
template <>
void ClassElement<game::lobby::Player>::Destroy(game::lobby::Player* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::lobby::Player>::Equal(const game::lobby::Player* a, const game::lobby::Player* b) {
    return a->id == b->id ? 1 : 0;
}
template <>
std::uint32_t ClassElement<game::lobby::Player>::Less(const game::lobby::Player* a, const game::lobby::Player* b) {
    return a->id < b->id ? 1 : 0;
}

// LobbyClient::CGroup
template <>
void ClassElement<game::lobby::Group>::Construct(game::lobby::Group* element, std::int32_t) {
    ::new (element) game::lobby::Group();
}
template <>
void ClassElement<game::lobby::Group>::Destroy(game::lobby::Group* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::lobby::Group>::Equal(const game::lobby::Group* a, const game::lobby::Group* b) {
    return a->id == b->id ? 1 : 0;
}
template <>
std::uint32_t ClassElement<game::lobby::Group>::Less(const game::lobby::Group* a, const game::lobby::Group* b) {
    return Compare(&LobbyGroupLess, a, b);
}

// LobbyClient::CChatMessage
template <>
void ClassElement<game::lobby::ChatMessage>::Construct(game::lobby::ChatMessage* element, std::int32_t) {
    ::new (element) game::lobby::ChatMessage();
}
template <>
void ClassElement<game::lobby::ChatMessage>::Destroy(game::lobby::ChatMessage* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::lobby::ChatMessage>::Equal(const game::lobby::ChatMessage* a,
                                                            const game::lobby::ChatMessage* b) {
    return Compare(&VectorCallback_44cbc0, a, b);
}

// LobbyClient::CPrivateChat
template <>
void ClassElement<game::lobby::PrivateChat>::Construct(game::lobby::PrivateChat* element, std::int32_t) {
    ::new (element) game::lobby::PrivateChat();
}
template <>
void ClassElement<game::lobby::PrivateChat>::Destroy(game::lobby::PrivateChat* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::lobby::PrivateChat>::Equal(const game::lobby::PrivateChat* a,
                                                            const game::lobby::PrivateChat* b) {
    return Compare(&VectorCallback_44cb00, a, b);
}

// LobbyClient::CStatusMessage
template <>
void ClassElement<game::lobby::StatusMessage>::Construct(game::lobby::StatusMessage* element, std::int32_t) {
    game::LobbyClient_CStatusMessage_ConstructEmpty(element);
}
template <>
void ClassElement<game::lobby::StatusMessage>::Copy(game::lobby::StatusMessage* to,
                                                    const game::lobby::StatusMessage& from) {
    if (to != nullptr) {
        *to = from;
    }
}
template <>
std::uint32_t ClassElement<game::lobby::StatusMessage>::Equal(const game::lobby::StatusMessage* a,
                                                              const game::lobby::StatusMessage* b) {
    return Compare(&LobbyStatusMessageEquivalent, a, b);
}

// LobbyClient::priv::CLobbyServer
template <>
void ClassElement<game::framework::CLobbyServer>::Construct(game::framework::CLobbyServer* element, std::int32_t) {
    ::new (element) game::framework::CLobbyServer();
}
template <>
void ClassElement<game::framework::CLobbyServer>::Destroy(game::framework::CLobbyServer* element) {
    DestroyStrings(element->address, element->name);
}
template <>
std::uint32_t ClassElement<game::framework::CLobbyServer>::Equal(const game::framework::CLobbyServer* a,
                                                                 const game::framework::CLobbyServer* b) {
    return Compare(&game::Lobby_CallCompare_5ddb60, a, b);
}
template <>
std::uint32_t ClassElement<game::framework::CLobbyServer>::Less(const game::framework::CLobbyServer* a,
                                                                const game::framework::CLobbyServer* b) {
    return Compare(&VectorCallback_5ddb80, a, b);
}

// Lobby::CLMLobbyServerList::CServerData
template <>
void ClassElement<game::lobby::ServerData>::Construct(game::lobby::ServerData* element, std::int32_t /*last*/) {
    EmptyString(element->name);
    EmptyString(element->address);
}
template <>
void ClassElement<game::lobby::ServerData>::Destroy(game::lobby::ServerData* element) {
    DestroyStrings(element->address, element->name);
}
template <>
std::uint32_t ClassElement<game::lobby::ServerData>::Equal(const game::lobby::ServerData* a,
                                                           const game::lobby::ServerData* b) {
    return Compare(&game::Lobby_CallCompare_5ddb60, a, b);
}

// Lobby::CSocketAddress
template <>
void ClassElement<game::lobby::SocketAddress>::Construct(game::lobby::SocketAddress* element, std::int32_t) {
    ::new (element) game::lobby::SocketAddress(0, 0);
}
template <>
void ClassElement<game::lobby::SocketAddress>::Destroy(game::lobby::SocketAddress* element) {
    element->host.Destroy();
}
template <>
std::uint32_t ClassElement<game::lobby::SocketAddress>::Equal(const game::lobby::SocketAddress* a,
                                                              const game::lobby::SocketAddress* b) {
    return Compare(&VectorCallback_5dd880, a, b);
}

// Lobby::CImageDescription
template <>
void ClassElement<game::lobby::ImageDescription>::Construct(game::lobby::ImageDescription* element, std::int32_t) {
    game::Lobby_CImageDescription_Construct(element);
}
template <>
void ClassElement<game::lobby::ImageDescription>::Destroy(game::lobby::ImageDescription* element) {
    element->name.Destroy();
}
template <>
std::uint32_t ClassElement<game::lobby::ImageDescription>::Equal(const game::lobby::ImageDescription* a,
                                                                 const game::lobby::ImageDescription* b) {
    return Compare(&VectorCallback_5dd740, a, b);
}

// Lobby::CGamePlayerStatus
template <>
void ClassElement<game::lobby::GamePlayerStatus>::Construct(game::lobby::GamePlayerStatus* element, std::int32_t) {
    game::Lobby_CGamePlayerStatus_Construct(&element->player);
}
template <>
void ClassElement<game::lobby::GamePlayerStatus>::Copy(game::lobby::GamePlayerStatus* to,
                                                       const game::lobby::GamePlayerStatus& from) {
    if (to != nullptr) {
        *to = from;
    }
}
template <>
std::uint32_t ClassElement<game::lobby::GamePlayerStatus>::Equal(const game::lobby::GamePlayerStatus* a,
                                                                 const game::lobby::GamePlayerStatus* b) {
    return Compare(&VectorCallback_541650, a, b);
}
template <>
std::uint32_t ClassElement<game::lobby::GamePlayerStatus>::Less(const game::lobby::GamePlayerStatus* a,
                                                                const game::lobby::GamePlayerStatus* b) {
    return Compare(&VectorCallback_541670, a, b);
}

// Lobby::CLMGeneric
template <>
void ClassElement<game::framework::CLMGeneric>::Construct(game::framework::CLMGeneric* element, std::int32_t) {
    ::new (element) game::framework::CLMGeneric();
}
template <>
void ClassElement<game::framework::CLMGeneric>::Destroy(game::framework::CLMGeneric* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::framework::CLMGeneric>::Equal(const game::framework::CLMGeneric* a,
                                                               const game::framework::CLMGeneric* b) {
    return Compare(&VectorCallback_609920, a, b);
}

// Lobby::CLMMessageBlock
template <>
void ClassElement<game::framework::CLMMessageBlock>::Construct(game::framework::CLMMessageBlock* element,
                                                               std::int32_t) {
    ::new (element) game::framework::CLMMessageBlock(nullptr, 0);
}
template <>
void ClassElement<game::framework::CLMMessageBlock>::Destroy(game::framework::CLMMessageBlock* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::framework::CLMMessageBlock>::Equal(const game::framework::CLMMessageBlock* a,
                                                                    const game::framework::CLMMessageBlock* b) {
    return Compare(&MessageBlockVectorEquivalent, a, b);
}

// Lobby::priv::CPlayerIndex
template <>
void ClassElement<game::lobby_protocol::PlayerIndex>::Construct(game::lobby_protocol::PlayerIndex* element,
                                                                std::int32_t) {
    ::new (element) game::lobby_protocol::PlayerIndex(nullptr);
}
template <>
void ClassElement<game::lobby_protocol::PlayerIndex>::Destroy(game::lobby_protocol::PlayerIndex* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::lobby_protocol::PlayerIndex>::Equal(const game::lobby_protocol::PlayerIndex* a,
                                                                     const game::lobby_protocol::PlayerIndex* b) {
    return a->key == b->key ? 1 : 0;
}

// String
template <>
void ClassElement<msvc6::String>::Construct(msvc6::String* element, std::int32_t /*last*/) {
    EmptyString(*element);
}
//
template <>
void ClassElement<msvc6::String>::Copy(msvc6::String* to, const msvc6::String& from) {
    to->Tidy(0);
    *to = from;
}
template <>
void ClassElement<msvc6::String>::Destroy(msvc6::String* element) {
    element->Destroy();
}
template <>
std::uint32_t ClassElement<msvc6::String>::Equal(const msvc6::String* a, const msvc6::String* b) {
    return Compare(&game::WCValOrderedVector_String_Equals, a, b);
}
template <>
std::uint32_t ClassElement<msvc6::String>::Less(const msvc6::String* a, const msvc6::String* b) {
    return Compare(&StringVectorLessThan, a, b);
}

// The slot functions of the pointer vectors take the addresses of the pointers.
template <>
std::uint32_t PointedElement<game::net::CRequestType>::Equal(game::net::CRequestType* a, game::net::CRequestType* b) {
    return VectorCallback_472220(&a, &b);
}
template <>
std::uint32_t PointedElement<game::net::CAnnounceType>::Equal(game::net::CAnnounceType* a,
                                                              game::net::CAnnounceType* b) {
    return VectorCallback_4722a0(&a, &b);
}
template <>
std::uint32_t PointedElement<game::net::CAnnounceType>::Less(game::net::CAnnounceType* a, game::net::CAnnounceType* b) {
    return VectorCallback_4722c0(&a, &b);
}
template <>
std::uint32_t PointedElement<game::net::CAcknowledgeType>::Equal(game::net::CAcknowledgeType* a,
                                                                 game::net::CAcknowledgeType* b) {
    return VectorCallback_472340(&a, &b);
}
template <>
std::uint32_t PointedElement<game::net::CExecuteType>::Equal(game::net::CExecuteType* a, game::net::CExecuteType* b) {
    return VectorCallback_472180(&a, &b);
}
template <>
std::uint32_t PointedElement<game::net::CExecuteType>::Less(game::net::CExecuteType* a, game::net::CExecuteType* b) {
    return VectorCallback_4721a0(&a, &b);
}
template <>
std::uint32_t PointedElement<game::framework::CPlayer>::Equal(game::framework::CPlayer* a,
                                                              game::framework::CPlayer* b) {
    return VectorCallback_462ac0(&a, &b);
}
template <>
std::uint32_t PointedElement<game::framework::CPlayer>::Less(game::framework::CPlayer* a, game::framework::CPlayer* b) {
    return VectorCallback_462ae0(&a, &b);
}
template <>
std::uint32_t PointedElement<game::lobby::SocketAddress>::Equal(game::lobby::SocketAddress* a,
                                                                game::lobby::SocketAddress* b) {
    return VectorCallback_5f3da0(&a, &b);
}
template <>
std::uint32_t PointedElement<game::lobby::SocketAddress>::Less(game::lobby::SocketAddress* a,
                                                               game::lobby::SocketAddress* b) {
    return VectorCallback_5f3dc0(&a, &b);
}

// The copies: the classes' own copy constructors.
template <>
void ClassElement<game::lobby::Player>::Copy(game::lobby::Player* to, const game::lobby::Player& from) {
    ::new (to) game::lobby::Player(from);
}
template <>
void ClassElement<game::lobby::Group>::Copy(game::lobby::Group* to, const game::lobby::Group& from) {
    ::new (to) game::lobby::Group(from);
}
template <>
void ClassElement<game::lobby::ChatMessage>::Copy(game::lobby::ChatMessage* to, const game::lobby::ChatMessage& from) {
    ::new (to) game::lobby::ChatMessage(from);
}
template <>
void ClassElement<game::lobby::PrivateChat>::Copy(game::lobby::PrivateChat* to, const game::lobby::PrivateChat& from) {
    ::new (to) game::lobby::PrivateChat(from);
}
template <>
void ClassElement<game::lobby::SocketAddress>::Copy(game::lobby::SocketAddress* to,
                                                    const game::lobby::SocketAddress& from) {
    ::new (to) game::lobby::SocketAddress(from);
}
template <>
void ClassElement<game::lobby::ImageDescription>::Copy(game::lobby::ImageDescription* to,
                                                       const game::lobby::ImageDescription& from) {
    ::new (to) game::lobby::ImageDescription(from);
}
template <>
void ClassElement<game::framework::CLobbyServer>::Copy(game::framework::CLobbyServer* to,
                                                       const game::framework::CLobbyServer& from) {
    ::new (to) game::framework::CLobbyServer(from);
}
template <>
void ClassElement<game::lobby::ServerData>::Copy(game::lobby::ServerData* to, const game::lobby::ServerData& from) {
    ::new (to) game::lobby::ServerData(from);
}
template <>
void ClassElement<game::framework::CLMMessageBlock>::Copy(game::framework::CLMMessageBlock* to,
                                                          const game::framework::CLMMessageBlock& from) {
    ::new (to) game::framework::CLMMessageBlock(from);
}
template <>
void ClassElement<game::framework::CLMGeneric>::Copy(game::framework::CLMGeneric* to,
                                                     const game::framework::CLMGeneric& from) {
    ::new (to) game::framework::CLMGeneric(from);
}

}  // namespace s3re::watcom

// The elements of the game's Watcom vectors (watcom/vector_elements.h): each
// class's own default constructor, destructor and comparisons, named through
// S3RE_CALL. The comparisons are the original's slot functions (Equivalent,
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
#include "msvc6/vtable_callees.h"

#include <cstdint>
#include <cstring>
#include <type_traits>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h): the element
// constructors.
// ui/ui_group_members.cpp
ListColumn* __fastcall CColumn_ConstructDefault(ListColumn* self, void*);
// ui/ui_group_members.cpp
ListLine* __fastcall CLine_ConstructDefault(ListLine* self, void*);
CTeam* __fastcall CTeam_Construct(CTeam* self, void*);                           // ui/game_teams.cpp
DirkPlayer* __fastcall DirkPlayer_Construct(DirkPlayer* self, void*);            // ui/game_settings_players.cpp
// framework/directx_netsession.cpp
const framework::CConnectionShortcut* __fastcall DirectX_CConnectionShortcut_ConstructEmpty(
    framework::CConnectionShortcut* self, void*);
framework::DirectDrawDevice* __fastcall DirectX_CDirectDrawDevice_DefaultConstruct(framework::DirectDrawDevice* self,
                                                                    void*);            // framework/directx_devices.cpp
// framework/directx_drawer.cpp
ddraw::SurfaceDesc* __fastcall DirectX_CDisplayMode_Construct(ddraw::SurfaceDesc* self, void*, const void* desc);
// net/lobby_client_records.cpp
lobby::ChatMessage* __fastcall LobbyClient_CChatMessage_Construct(lobby::ChatMessage* self, void*);
// net/lobby_group.cpp
lobby::Group* __fastcall LobbyClient_CGroup_Construct(lobby::Group* self, void*);
// net/lobby_server.cpp
void* __fastcall LobbyClient_CLobbyServer_Construct(framework::CLobbyServer* self, void*);
// net/lobby_client_objects.cpp
lobby::Player* __fastcall LobbyClient_CPlayer_Construct(lobby::Player* self, void*);
// net/lobby_private_chat.cpp
lobby::PrivateChat* __fastcall LobbyClient_CPrivateChat_Construct(lobby::PrivateChat* self, void*);
// net/protocol_messages.cpp
framework::CLMGeneric* __fastcall Lobby_CLMGeneric_ConstructEmpty(framework::CLMGeneric* self, void*);
framework::CLMMessageBlock* __fastcall Lobby_CLMMessageBlock_Construct(framework::CLMMessageBlock* self, void*,
                                                            lobby::SocketAddress* key,
                                                         std::uint32_t messageId);  // net/protocol_messages.cpp
void* __fastcall Lobby_CSocketAddress_Construct(lobby::SocketAddress* self, void*, std::uint32_t address,
                                                std::uint32_t port);  // net/lobby_socket_address.cpp
lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_Construct(lobby_protocol::PlayerIndex* self, void*,
                                                      // framework/framework_helpers.cpp
                                                      lobby::SocketAddress* key);
::s3re::game::lobby::ImageDescription* __fastcall Lobby_CImageDescription_Construct(::s3re::game::lobby::ImageDescription* self, void*);             // framework/framework_helpers.cpp
std::uint32_t* __fastcall Lobby_CGamePlayerStatus_Construct(std::uint32_t* self, void*);    // framework/framework_helpers.cpp
::s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_ConstructEmpty(::s3re::game::lobby::StatusMessage* self, void*);  // framework/framework_helpers.cpp
// framework/framework_helpers.cpp
framework::CRunningSession* __fastcall DirectX_CRunningSession_ConstructEmpty(framework::CRunningSession* self, void*);
::s3re::game::framework::SessionPlayerIndex* __fastcall DirectX_CPlayerIndex_ConstructFromId(::s3re::game::framework::SessionPlayerIndex* self, void*, std::uint32_t id,
        ::s3re::game::framework::CPlayer* player);  // framework/framework_helpers.cpp
void __fastcall CTeam_Destroy(CTeam* self, void* edx);                           // ui/game_teams.cpp
}  // namespace s3re::game

namespace s3re::msvc6 {
s3re::game::framework::DirectDrawDevice* __fastcall ScalarDeletingDestructor_5b8540(
    s3re::game::framework::DirectDrawDevice* self, void*, std::uint32_t flags);  // msvc6/deleting_destructors.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {

namespace {

// A slot function's argument: an element's address, for some of them as a
// pointer to another class with the same first fields.
template <typename Argument>
Argument AddressAs(const void* element) {
    return static_cast<Argument>(const_cast<void*>(element));
}

template <typename A, typename B>
std::uint32_t Compare(std::uint32_t(__stdcall* slot)(A, B), const void* a, const void* b) {
    return slot(AddressAs<A>(a), AddressAs<B>(b));
}

// Through the element's own vtable (slot 0, the scalar deleting destructor),
// flags 0: destroy, don't free.
void DestroyThroughVtable(void* element) { game::framework::DestructorOf(element).DeletingDestructor(0); }

void DestroyStrings(msvc6::String& first, msvc6::String& second) {
    msvc6::String_Destroy(&first, nullptr);
    msvc6::String_Destroy(&second, nullptr);
}

// The inlined constructor of an empty string; its allocator byte is the low
// byte of InitUpTo's argument (they share the stack slot).
void EmptyString(msvc6::String& string, std::int32_t last) {
    string.allocator = static_cast<std::uint8_t>(last);
    string.ptr = nullptr;
    string.len = 0;
    string.res = 0;
}

}  // namespace

// Dirk::CPlayer
template <>
void ClassElement<game::DirkPlayer>::Construct(game::DirkPlayer* element, std::int32_t) {
    S3RE_CALL(0x0049e8f0, game::DirkPlayer_Construct)(element, nullptr);
}
template <>
void ClassElement<game::DirkPlayer>::Destroy(game::DirkPlayer* element) {
    element->Destruct();
}
template <>
std::uint32_t ClassElement<game::DirkPlayer>::Equal(const game::DirkPlayer* a, const game::DirkPlayer* b) {
    return Compare(S3RE_CALL(0x00437530, PlayerVectorEquivalent), a, b);
}

// Dirk::CTeam
template <>
void ClassElement<game::CTeam>::Construct(game::CTeam* element, std::int32_t) {
    S3RE_CALL(0x004a0200, game::CTeam_Construct)(element, nullptr);
}
template <>
void ClassElement<game::CTeam>::Destroy(game::CTeam* element) {
    S3RE_CALL(0x004a04d0, game::CTeam_Destroy)(element, nullptr);
}
template <>
std::uint32_t ClassElement<game::CTeam>::Equal(const game::CTeam* a, const game::CTeam* b) {
    return Compare(S3RE_CALL(0x00427fc0, game::CColumnVector_BaseEquivalent), a, b);
}
template <>
std::uint32_t ClassElement<game::CTeam>::Less(const game::CTeam* a, const game::CTeam* b) {
    return Compare(S3RE_CALL(0x00437550, TeamVectorLessThan), a, b);
}

// CListView::CColumn
template <>
void ClassElement<game::ListColumn>::Construct(game::ListColumn* element, std::int32_t) {
    S3RE_CALL(0x004274a0, game::CColumn_ConstructDefault)(element, nullptr);
}
template <>
void ClassElement<game::ListColumn>::Destroy(game::ListColumn* element) {
    element->Destroy();
}
template <>
std::uint32_t ClassElement<game::ListColumn>::Equal(const game::ListColumn* a, const game::ListColumn* b) {
    return Compare(S3RE_CALL(0x00427fc0, game::CColumnVector_BaseEquivalent), a, b);
}

// CListView::CLine
template <>
void ClassElement<game::ListLine>::Construct(game::ListLine* element, std::int32_t) {
    S3RE_CALL(0x004276b0, game::CLine_ConstructDefault)(element, nullptr);
}
template <>
void ClassElement<game::ListLine>::Destroy(game::ListLine* element) {
    element->Destroy();
}
template <>
std::uint32_t ClassElement<game::ListLine>::Equal(const game::ListLine* a, const game::ListLine* b) {
    return Compare(S3RE_CALL(0x00427fc0, game::CColumnVector_BaseEquivalent), a, b);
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
    return Compare(S3RE_CALL(0x00499050, ChunkDescriptionEquivalent), a, b);
}

// DirectX::CDirectDrawDevice
template <>
void ClassElement<game::framework::DirectDrawDevice>::Construct(game::framework::DirectDrawDevice* element,
                                                                std::int32_t) {
    S3RE_CALL(0x005b6740, game::DirectX_CDirectDrawDevice_DefaultConstruct)(element, nullptr);
}
template <>
void ClassElement<game::framework::DirectDrawDevice>::Destroy(game::framework::DirectDrawDevice* element) {
    S3RE_CALL(0x005b8540, msvc6::ScalarDeletingDestructor_5b8540)(element, nullptr, 0);
}
template <>
std::uint32_t ClassElement<game::framework::DirectDrawDevice>::Equal(const game::framework::DirectDrawDevice* a,
                                                                     const game::framework::DirectDrawDevice* b) {
    return Compare(S3RE_CALL(0x005b7aa0, VectorCallback_5b7aa0), a, b);
}

// DirectX::CDisplayMode
template <>
void ClassElement<game::ddraw::SurfaceDesc>::Construct(game::ddraw::SurfaceDesc* element, std::int32_t) {
    S3RE_CALL(0x005b6c30, game::DirectX_CDisplayMode_Construct)(element, nullptr, nullptr);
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
    return Compare(S3RE_CALL(0x005b7bf0, VectorCallback_5b7bf0), a, b);
}

// DirectX::CRunningSession
template <>
void ClassElement<game::framework::CRunningSession>::Construct(game::framework::CRunningSession* element,
                                                               std::int32_t) {
    S3RE_CALL(0x005bb040, game::DirectX_CRunningSession_ConstructEmpty)(element, nullptr);
}
template <>
void ClassElement<game::framework::CRunningSession>::Destroy(game::framework::CRunningSession* element) {
    element->name.Destroy();
}
template <>
std::uint32_t ClassElement<game::framework::CRunningSession>::Equal(const game::framework::CRunningSession* a,
                                                                    const game::framework::CRunningSession* b) {
    return Compare(S3RE_CALL(0x00462960, VectorCallback_462960), a, b);
}
template <>
std::uint32_t ClassElement<game::framework::CRunningSession>::Less(const game::framework::CRunningSession* a,
                                                                   const game::framework::CRunningSession* b) {
    return Compare(S3RE_CALL(0x00462980, VectorCallback_462980), a, b);
}

// DirectX::CConnectionShortcut
template <>
void ClassElement<game::framework::CConnectionShortcut>::Construct(game::framework::CConnectionShortcut* element,
                                                                   std::int32_t) {
    S3RE_CALL(0x005ba300, game::DirectX_CConnectionShortcut_ConstructEmpty)(element, nullptr);
}
template <>
void ClassElement<game::framework::CConnectionShortcut>::Destroy(game::framework::CConnectionShortcut* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::framework::CConnectionShortcut>::Equal(
    const game::framework::CConnectionShortcut* a, const game::framework::CConnectionShortcut* b) {
    return Compare(S3RE_CALL(0x004682f0, VectorCallback_4682f0), a, b);
}

// DirectX::CGameNetSession::CPlayerIndex
template <>
void ClassElement<game::framework::SessionPlayerIndex>::Construct(game::framework::SessionPlayerIndex* element,
                                                                  std::int32_t) {
    S3RE_CALL(0x005bd200, game::DirectX_CPlayerIndex_ConstructFromId)(element, nullptr, 0, nullptr);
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
    return Compare(S3RE_CALL(0x00427fc0, game::CColumnVector_BaseEquivalent), a, b);
}
template <>
std::uint32_t ClassElement<game::framework::SessionPlayerIndex>::Less(const game::framework::SessionPlayerIndex* a,
    const game::framework::SessionPlayerIndex* b) {
    return Compare(S3RE_CALL(0x005bdbb0, VectorCallback_5bdbb0), a, b);
}

// LobbyClient::CPlayer
template <>
void ClassElement<game::lobby::Player>::Construct(game::lobby::Player* element, std::int32_t) {
    S3RE_CALL(0x005d9e20, game::LobbyClient_CPlayer_Construct)(element, nullptr);
}
template <>
void ClassElement<game::lobby::Player>::Destroy(game::lobby::Player* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::lobby::Player>::Equal(const game::lobby::Player* a, const game::lobby::Player* b) {
    return Compare(S3RE_CALL(0x0044c4a0, LobbyVectorEquivalent), a, b);
}
template <>
std::uint32_t ClassElement<game::lobby::Player>::Less(const game::lobby::Player* a, const game::lobby::Player* b) {
    return Compare(S3RE_CALL(0x0044c4c0, LobbyGroupLess), a, b);
}

// LobbyClient::CGroup
template <>
void ClassElement<game::lobby::Group>::Construct(game::lobby::Group* element, std::int32_t) {
    S3RE_CALL(0x005da750, game::LobbyClient_CGroup_Construct)(element, nullptr);
}
template <>
void ClassElement<game::lobby::Group>::Destroy(game::lobby::Group* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::lobby::Group>::Equal(const game::lobby::Group* a, const game::lobby::Group* b) {
    return Compare(S3RE_CALL(0x0044c4a0, LobbyVectorEquivalent), a, b);
}
template <>
std::uint32_t ClassElement<game::lobby::Group>::Less(const game::lobby::Group* a, const game::lobby::Group* b) {
    return Compare(S3RE_CALL(0x0044c4c0, LobbyGroupLess), a, b);
}

// LobbyClient::CChatMessage
template <>
void ClassElement<game::lobby::ChatMessage>::Construct(game::lobby::ChatMessage* element, std::int32_t) {
    S3RE_CALL(0x005dc1e0, game::LobbyClient_CChatMessage_Construct)(element, nullptr);
}
template <>
void ClassElement<game::lobby::ChatMessage>::Destroy(game::lobby::ChatMessage* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::lobby::ChatMessage>::Equal(const game::lobby::ChatMessage* a,
                                                            const game::lobby::ChatMessage* b) {
    return Compare(S3RE_CALL(0x0044cbc0, VectorCallback_44cbc0), a, b);
}

// LobbyClient::CPrivateChat
template <>
void ClassElement<game::lobby::PrivateChat>::Construct(game::lobby::PrivateChat* element, std::int32_t) {
    S3RE_CALL(0x005dc4e0, game::LobbyClient_CPrivateChat_Construct)(element, nullptr);
}
template <>
void ClassElement<game::lobby::PrivateChat>::Destroy(game::lobby::PrivateChat* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::lobby::PrivateChat>::Equal(const game::lobby::PrivateChat* a,
                                                            const game::lobby::PrivateChat* b) {
    return Compare(S3RE_CALL(0x0044cb00, VectorCallback_44cb00), a, b);
}

// LobbyClient::CStatusMessage
template <>
void ClassElement<game::lobby::StatusMessage>::Construct(game::lobby::StatusMessage* element, std::int32_t) {
    S3RE_CALL(0x005dc810, game::LobbyClient_CStatusMessage_ConstructEmpty)(element, nullptr);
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
    return Compare(S3RE_CALL(0x0044cc80, LobbyStatusMessageEquivalent), a, b);
}

// LobbyClient::priv::CLobbyServer
template <>
void ClassElement<game::framework::CLobbyServer>::Construct(game::framework::CLobbyServer* element, std::int32_t) {
    S3RE_CALL(0x005c46b0, game::LobbyClient_CLobbyServer_Construct)(element, nullptr);
}
template <>
void ClassElement<game::framework::CLobbyServer>::Destroy(game::framework::CLobbyServer* element) {
    DestroyStrings(element->second, element->first);
}
template <>
std::uint32_t ClassElement<game::framework::CLobbyServer>::Equal(const game::framework::CLobbyServer* a,
                                                                 const game::framework::CLobbyServer* b) {
    return Compare(S3RE_CALL(0x005ddb60, game::Lobby_CallCompare_5ddb60), a, b);
}
template <>
std::uint32_t ClassElement<game::framework::CLobbyServer>::Less(const game::framework::CLobbyServer* a,
                                                                const game::framework::CLobbyServer* b) {
    return Compare(S3RE_CALL(0x005ddb80, VectorCallback_5ddb80), a, b);
}

// Lobby::CLMLobbyServerList::CServerData
template <>
void ClassElement<game::lobby::ServerData>::Construct(game::lobby::ServerData* element, std::int32_t last) {
    EmptyString(element->name, last);
    EmptyString(element->address, last);
}
template <>
void ClassElement<game::lobby::ServerData>::Destroy(game::lobby::ServerData* element) {
    DestroyStrings(element->address, element->name);
}
template <>
std::uint32_t ClassElement<game::lobby::ServerData>::Equal(const game::lobby::ServerData* a,
                                                           const game::lobby::ServerData* b) {
    return Compare(S3RE_CALL(0x005ddb60, game::Lobby_CallCompare_5ddb60), a, b);
}

// Lobby::CSocketAddress
template <>
void ClassElement<game::lobby::SocketAddress>::Construct(game::lobby::SocketAddress* element, std::int32_t) {
    S3RE_CALL(0x005ec9f0, game::Lobby_CSocketAddress_Construct)(element, nullptr, 0, 0);
}
template <>
void ClassElement<game::lobby::SocketAddress>::Destroy(game::lobby::SocketAddress* element) {
    msvc6::String_Destroy(&element->host, nullptr);
}
template <>
std::uint32_t ClassElement<game::lobby::SocketAddress>::Equal(const game::lobby::SocketAddress* a,
                                                              const game::lobby::SocketAddress* b) {
    return Compare(S3RE_CALL(0x005dd880, VectorCallback_5dd880), a, b);
}

// Lobby::CImageDescription
template <>
void ClassElement<game::lobby::ImageDescription>::Construct(game::lobby::ImageDescription* element, std::int32_t) {
    S3RE_CALL(0x005ebfb0, game::Lobby_CImageDescription_Construct)(element, nullptr);
}
template <>
void ClassElement<game::lobby::ImageDescription>::Destroy(game::lobby::ImageDescription* element) {
    msvc6::String_Destroy(&element->name, nullptr);
}
template <>
std::uint32_t ClassElement<game::lobby::ImageDescription>::Equal(const game::lobby::ImageDescription* a,
                                                                 const game::lobby::ImageDescription* b) {
    return Compare(S3RE_CALL(0x005dd740, VectorCallback_5dd740), a, b);
}

// Lobby::CGamePlayerStatus
template <>
void ClassElement<game::lobby::GamePlayerStatus>::Construct(game::lobby::GamePlayerStatus* element, std::int32_t) {
    S3RE_CALL(0x005ec1e0, game::Lobby_CGamePlayerStatus_Construct)(&element->player, nullptr);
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
    return Compare(S3RE_CALL(0x00541650, VectorCallback_541650), a, b);
}
template <>
std::uint32_t ClassElement<game::lobby::GamePlayerStatus>::Less(const game::lobby::GamePlayerStatus* a,
                                                                const game::lobby::GamePlayerStatus* b) {
    return Compare(S3RE_CALL(0x00541670, VectorCallback_541670), a, b);
}

// Lobby::CLMGeneric
template <>
void ClassElement<game::framework::CLMGeneric>::Construct(game::framework::CLMGeneric* element, std::int32_t) {
    S3RE_CALL(0x00601e40, game::Lobby_CLMGeneric_ConstructEmpty)(element, nullptr);
}
template <>
void ClassElement<game::framework::CLMGeneric>::Destroy(game::framework::CLMGeneric* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::framework::CLMGeneric>::Equal(const game::framework::CLMGeneric* a,
                                                               const game::framework::CLMGeneric* b) {
    return Compare(S3RE_CALL(0x00609920, VectorCallback_609920), a, b);
}

// Lobby::CLMMessageBlock
template <>
void ClassElement<game::framework::CLMMessageBlock>::Construct(game::framework::CLMMessageBlock* element,
                                                               std::int32_t) {
    S3RE_CALL(0x00601370, game::Lobby_CLMMessageBlock_Construct)(element, nullptr, nullptr, 0);
}
template <>
void ClassElement<game::framework::CLMMessageBlock>::Destroy(game::framework::CLMMessageBlock* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::framework::CLMMessageBlock>::Equal(const game::framework::CLMMessageBlock* a,
                                                                    const game::framework::CLMMessageBlock* b) {
    return Compare(S3RE_CALL(0x00609ce0, MessageBlockVectorEquivalent), a, b);
}

// Lobby::priv::CPlayerIndex
template <>
void ClassElement<game::lobby_protocol::PlayerIndex>::Construct(game::lobby_protocol::PlayerIndex* element,
                                                                std::int32_t) {
    S3RE_CALL(0x006065f0, game::Lobby_CPlayerIndex_Construct)(element, nullptr, nullptr);
}
template <>
void ClassElement<game::lobby_protocol::PlayerIndex>::Destroy(game::lobby_protocol::PlayerIndex* element) {
    DestroyThroughVtable(element);
}
template <>
std::uint32_t ClassElement<game::lobby_protocol::PlayerIndex>::Equal(const game::lobby_protocol::PlayerIndex* a,
                                                                     const game::lobby_protocol::PlayerIndex* b) {
    return Compare(S3RE_CALL(0x0044c4a0, LobbyVectorEquivalent), a, b);
}

// String
template <>
void ClassElement<msvc6::String>::Construct(msvc6::String* element, std::int32_t last) {
    EmptyString(*element, last);
}
// (The allocator byte 0: the original's is whatever its stack slot held.)
template <>
void ClassElement<msvc6::String>::Copy(msvc6::String* to, const msvc6::String& from) {
    to->allocator = 0;
    msvc6::String_Tidy(to, nullptr, 0);
    msvc6::String_AssignSubstr(to, nullptr, &from, 0, 0xFFFFFFFFu);
}
template <>
void ClassElement<msvc6::String>::Destroy(msvc6::String* element) {
    msvc6::String_Destroy(element, nullptr);
}
template <>
std::uint32_t ClassElement<msvc6::String>::Equal(const msvc6::String* a, const msvc6::String* b) {
    return Compare(S3RE_CALL(0x00409bd0, game::WCValOrderedVector_String_Equals), a, b);
}
template <>
std::uint32_t ClassElement<msvc6::String>::Less(const msvc6::String* a, const msvc6::String* b) {
    return Compare(S3RE_CALL(0x0044c910, StringVectorLessThan), a, b);
}

// The slot functions of the pointer vectors take the addresses of the pointers.
template <>
std::uint32_t PointedElement<game::net::CRequestType>::Equal(game::net::CRequestType* a, game::net::CRequestType* b) {
    return S3RE_CALL(0x00472220, VectorCallback_472220)(&a, &b);
}
template <>
std::uint32_t PointedElement<game::net::CAnnounceType>::Equal(game::net::CAnnounceType* a,
                                                              game::net::CAnnounceType* b) {
    return S3RE_CALL(0x004722a0, VectorCallback_4722a0)(&a, &b);
}
template <>
std::uint32_t PointedElement<game::net::CAnnounceType>::Less(game::net::CAnnounceType* a, game::net::CAnnounceType* b) {
    return S3RE_CALL(0x004722c0, VectorCallback_4722c0)(&a, &b);
}
template <>
std::uint32_t PointedElement<game::net::CAcknowledgeType>::Equal(game::net::CAcknowledgeType* a,
                                                                 game::net::CAcknowledgeType* b) {
    return S3RE_CALL(0x00472340, VectorCallback_472340)(&a, &b);
}
template <>
std::uint32_t PointedElement<game::net::CExecuteType>::Equal(game::net::CExecuteType* a, game::net::CExecuteType* b) {
    return S3RE_CALL(0x00472180, VectorCallback_472180)(&a, &b);
}
template <>
std::uint32_t PointedElement<game::net::CExecuteType>::Less(game::net::CExecuteType* a, game::net::CExecuteType* b) {
    return S3RE_CALL(0x004721a0, VectorCallback_4721a0)(&a, &b);
}
template <>
std::uint32_t PointedElement<game::framework::CPlayer>::Equal(game::framework::CPlayer* a,
                                                              game::framework::CPlayer* b) {
    return S3RE_CALL(0x00462ac0, VectorCallback_462ac0)(&a, &b);
}
template <>
std::uint32_t PointedElement<game::framework::CPlayer>::Less(game::framework::CPlayer* a, game::framework::CPlayer* b) {
    return S3RE_CALL(0x00462ae0, VectorCallback_462ae0)(&a, &b);
}
template <>
std::uint32_t PointedElement<game::lobby::SocketAddress>::Equal(game::lobby::SocketAddress* a,
                                                                game::lobby::SocketAddress* b) {
    return S3RE_CALL(0x005f3da0, VectorCallback_5f3da0)(&a, &b);
}
template <>
std::uint32_t PointedElement<game::lobby::SocketAddress>::Less(game::lobby::SocketAddress* a,
                                                               game::lobby::SocketAddress* b) {
    return S3RE_CALL(0x005f3dc0, VectorCallback_5f3dc0)(&a, &b);
}

}  // namespace s3re::watcom

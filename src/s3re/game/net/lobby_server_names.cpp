// LobbyClient::CLobbyClient::GetLobbyServerNames (0x005dccb0; r18-part7):
// (hidden result WCValSortedVector<String>*, an unused dword) ret 8, on the lobby client
// (+4 its session, +0x24 the lobby servers, a vector of 32-byte
// CLobbyServer records, length +0x38).
//
// A local WCValSortedVector<String> (0x414510(10, 5), vtable 0x656d04). The
// servers are refreshed: a temporary vector from the session's
// GetLobbyServer (0x5c5730); unless it is the member itself, the member is
// resized to 0 (0x5e1140) and assigned from it (0x5e00a0); the temporary
// destroyed (vtable 0x65d1d8, 0x5dff70). Then for each server i: its name
// (CLobbyServer::GetSecond 0x5c4820 on the entry at the checked index
// 0x5e00e0(i)) is skipped when the local vector is not empty and its slot 3
// (find (name, 0, &at)) finds it; otherwise the name is fetched again the
// same way, at = 0, slot 3 (name, 3, &at) when not empty, and insertAt(at,
// name) 0x4148a0. The result: WCBareVectorBase<String>(0) 0x428c10, length
// and grow 0, vtable 0x656d04, base copy 0x40a380, grow = the local's,
// length = the local's when the result has a block, else 0; the local
// destroyed (vtable 0x655a24, ~WCBareVectorBase<String> 0x414770). EAX =
// result. The base copy gives each copied string the low byte of the local
// vector's address as allocator byte; the original's local lies 0x44 below
// its return address slot, so ours sets that byte afterwards.
// Unwinding (handler 0x64bb9f, EH map 0x6872a0; the callees are container
// members that throw only on an allocation failure): the local vector
// (state 1, ~WCValSortedVector<String> 0x44c980), the temporary (state 2,
// 0x5ddba0), the result while it is copied (state 3, 0x5df310) and, while
// the local is destroyed, the finished result (state 0, 0x44c980); ours:
// framework::UndoOnUnwind per state (c5).

#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/vtables.h"
#include "msvc6/allocator_byte.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "system/compiler.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall LobbyVector_CheckIndex_5e00e0(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t index);  // watcom/lobby_vector_members.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_414510(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_values.cpp
std::uint32_t __fastcall VectorResize_5e1140(VectorBase* self, void*, std::uint32_t n);  // watcom/lobby_containers.cpp
void* __fastcall VectorAssign_5e00a0(s3re::watcom::VectorBase* self, void*,
                                             const s3re::watcom::VectorBase* other);  // watcom/lobby_containers.cpp
std::uint32_t __fastcall ElementVectorDestructor_5ddba0(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/vectors_lobby.cpp
std::uint32_t __fastcall ElementVectorDestructor_5dff70(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/vectors_lobby.cpp
std::uint32_t __fastcall StringVector_InsertAt(::s3re::watcom::PtrVector* self, void*, std::int32_t index,
                                               const ::s3re::msvc6::String* value);  // watcom/string_vector.cpp
::s3re::watcom::VectorBase* __fastcall BareVectorConstructor_428c10(
    ::s3re::watcom::VectorBase* self, void*, std::uint32_t capacity);  // watcom/vectors_values.cpp
void __fastcall StringVector_BaseCopy(::s3re::watcom::VectorBase* self, void*,
                                      const s3re::watcom::VectorBase* from);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_5df310(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_44c980(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_414770(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
}  // namespace s3re::watcom
namespace s3re::game {
lobby::LobbyServerVector* __fastcall LobbyClient_CLobbySession_GetLobbyServer(lobby::LobbySession* self, void* edx,
                                                                       lobby::LobbyServerVector* result);  // game/net/lobby_get_lobby_server.cpp (naked)
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kStringVectorCopy = 0x0040a380;       // its base copy
constexpr std::uintptr_t kStringVectorInsertAt = 0x004148a0;   // insertAt(index, &value)
constexpr std::uintptr_t kGetLobbyServer = 0x005c5730;         // CLobbySession::GetLobbyServer(result)
constexpr std::uintptr_t kServersResize = 0x005e1140;
constexpr std::uintptr_t kServersAssign = 0x005e00a0;
constexpr std::uintptr_t kServersIndex = 0x005e00e0;           // the checked index
constexpr std::uintptr_t kServerName = 0x005c4820;             // CLobbyServer::GetSecond

constexpr std::uint32_t kServerSize = 32;
constexpr std::uintptr_t kListBelowReturnSlot = 0x44;

using lobby::LobbyServerVector;
using NameVector = watcom::WCValSortedVector<String>;

const String* ServerName(LobbyServerVector* servers, std::uint32_t i) {
    const std::uint32_t index =
        S3RE_CALL(kServersIndex, watcom::LobbyVector_CheckIndex_5e00e0)(servers->Plain(), nullptr, i);
    return (*servers)[index].GetSecond();
}

}  // namespace

// Purpose: The sorted list of the lobby servers' names (refreshed from the
// session first), probably for the server selection list.
VectorBase* __fastcall LobbyClient_GetLobbyServerNames(void* selfPtr, void* /*edx*/, VectorBase* result,
                                                     std::uint32_t /*unused*/) {
    auto* const self = static_cast<lobby::LobbyClient*>(selfPtr);
    NameVector* const names = watcom::VectorOf<NameVector>(result);
    msvc6::ObjectBytes<NameVector> list;  // destroyed while the result is still undone (state 0)
    ::new (list.get()) NameVector();
    framework::UndoOnUnwind(  // state 1
        [&] {
            msvc6::ObjectBytes<LobbyServerVector> temp;  // built by GetLobbyServer
            const LobbyServerVector* fresh = S3RE_CALL(kGetLobbyServer, LobbyClient_CLobbySession_GetLobbyServer)(
                self->session, nullptr, temp.get());
            LobbyServerVector* const servers = &self->servers;
            framework::UndoOnUnwind(  // state 2
                [&] {
                    if (servers != fresh) {
                        S3RE_CALL(kServersResize, watcom::VectorResize_5e1140)(servers->Plain(), nullptr, 0);
                        S3RE_CALL(kServersAssign, watcom::VectorAssign_5e00a0)(servers->Plain(), nullptr,
                                                                               fresh->Plain());
                    }
                },
                [&] { watcom::DestroyInPlace(temp.get()); });
            watcom::DestroyInPlace(temp.get());
            for (std::uint32_t i = 0; i < servers->length; ++i) {
                std::int32_t found = 0;
                const String* const name = ServerName(servers, i);
                if (list->length != 0 && list->Find(name, watcom::FindMode::First, &found) != 0) {
                    continue;
                }
                const String* const again = ServerName(servers, i);
                std::int32_t at = 0;
                if (list->length != 0) {
                    list->Find(again, watcom::FindMode::AfterLast, &at);
                }
                S3RE_CALL(kStringVectorInsertAt, watcom::StringVector_InsertAt)(list->Plain(), nullptr, at, again);
            }
            ::new (names) NameVector(0, 0);
            framework::UndoOnUnwind(  // state 3
                [&] {
                    S3RE_CALL(kStringVectorCopy, watcom::StringVector_BaseCopy)(result, nullptr, list->Plain());
                },
                [&] { watcom::DestroyInPlace(names); });
            names->grow = list->grow;
            names->length = names->data != nullptr ? list->length : 0;
        },
        [&] { watcom::DestroyInPlace(list.get()); });
    const auto allocator =
        msvc6::AllocatorByteFrom(static_cast<const char*>(S3RE_RETURN_ADDRESS_SLOT()) - kListBelowReturnSlot);
    for (std::int32_t k = 0; names->data != nullptr && k < names->filled; ++k) {
        (*names)[k].allocator = allocator;
    }
    framework::UndoOnUnwind(  // state 0 (the result built)
        [&] { watcom::DestroyInPlace(list.get()); }, [&] { watcom::DestroyInPlace(names); });
    return result;
}

using GetNamesFn = decltype(&LobbyClient_GetLobbyServerNames);
S3RE_HOOK(0x005dccb0, LobbyClient_CLobbyClient_GetLobbyServerNames, GetNamesFn,
          Original_LobbyClient_CLobbyClient_GetLobbyServerNames, LobbyClient_GetLobbyServerNames);

}  // namespace s3re::game

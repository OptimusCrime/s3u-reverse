// Lobby::CLMLobbyServerList::GetServers (0x005e1710, Dirk\Lobby.cpp;
// r20-part5): (hidden result WCValOrderedVector<CServerData>*) ret 4 on the
// lobby server list message; EAX = result. Called by
// CLobbySession::vf22_sub48 (0x5cd310), which stores the list at +0xdc.
//
// A local CServerData (two strings: the first default-constructed
// 0x407880, the second by string_empty 0x523540), a local vector (0x5f3f40 (10, 5),
// vtable 0x65d0e0, +4 = 0x6a). From offset 4 while it is below GetSize ()
// (signed; nothing for a size up to 4): the first text (the address
// CheckedAt gives; null: assign("", 0)) into the first string through one
// temporary from the text (0x407a50) and assign(temp, 0, npos), the offset
// advanced by its length + 1; ASSERT(i < length) (line 99; both strings by
// _Tidy(false) + two temporaries) unless the offset is still below the
// size; the second text likewise into the second string; the pair appended
// (insertAt 0x5f40f0 (length, &pair)). The result: 0x5f3f40 (0, 0), vtable
// 0x65d0e0, assigned from the local (0x5f40b0); the local (vtable 0x65d0e0)
// destroyed by 0x5df7a0, then the second and the first string (~string).
// Unwinding (EH map 0x687be0): the pair's strings (~CServerData 0x5e1b10
// once both exist), the local vector (0x5dd9c0), the result while it is
// assigned (0x5df7a0) and, once it is finished, by 0x5dd9c0; the assertion's
// strings by stage.
// Known
// difference (uninitialized stack data): the assertion strings and the
// temporaries take 0 (only ThrowDataError's copies see the former).

#include "common/word_size.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "registration.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here.
// The destructors pushed on the unwind stack here.
namespace s3re::game {
void DestroyStringMembers10And00_5e1b10(s3re::game::lobby::ServerData* self);  // 0x5e1b10
}  // namespace s3re::game
namespace s3re::game::lobby {
struct ServerData;
}  // namespace s3re::game::lobby
namespace s3re::watcom {
struct VectorBase;
std::uint32_t ElementVectorDestructor_5dd9c0(s3re::watcom::VectorBase* self);  // 0x5dd9c0
}  // namespace s3re::watcom

namespace s3re::game {
msvc6::String* String_ConstructEmpty(msvc6::String* self);  // game/logic/draw_data.cpp
}  // namespace s3re::game
namespace s3re::watcom {
::s3re::watcom::VectorBase* VectorConstructor_5f3f40(::s3re::watcom::VectorBase* self,
                                                     std::uint32_t capacity,
                                                     std::uint32_t grow);  // watcom/vectors_lobby.cpp
std::uint32_t ServerDataVector_InsertAt(::s3re::watcom::VectorBase* self, std::int32_t index,
                                        const ::s3re::game::lobby::ServerData* value);  // watcom/server_data_vector.cpp
void* ServerDataVector_Assign(
    ::s3re::watcom::VectorBase* self, const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t ElementVectorDestructor_5df7a0(::s3re::watcom::VectorBase* self);  // watcom/vectors_lobby.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using namespace lobby_frames;
using watcom::VectorBase;

using lobby::ServerData;  // Lobby::CLMLobbyServerList::CServerData
using lobby::ServerDataVector;

constexpr std::int32_t kListExceptions = 0x6a;  // the errors the local vector would report (WCExcept; unused)
constexpr std::uint32_t kFirstText = 4;
constexpr std::int32_t kInsideLine = 99;     // ASSERT(i < length)

constexpr StringRecipe kTidyTemps{Make::TidyThenTemps, FirstTemp::FromText};

void ReadText(Cleanups& c, String* target, const char* text) {
    if (text == nullptr) {
        const char* const empty = texts::kEmpty.c_str();
        target->AssignChars(empty, static_cast<std::uint32_t>(std::strlen(empty)));
        return;
    }
    String temp{};
    temp.FromText(text);
    c.Push(&msvc6::String::TidyFree, &temp);
    target->AssignSubstr(&temp, 0, Npos());
    c.Pop();
    temp.Tidy(1);
}

// The locals.
struct GetServersLocals {
    ServerData pair;
    msvc6::ObjectBytes<ServerDataVector> list;
};

}  // namespace

// Purpose: reads the lobby server list (pairs of texts, probably name and
// address of each server) out of the lobby server's answer to the logon.
VectorBase* Lobby_CLMLobbyServerList_GetServers(s3re::game::framework::CLMGeneric* message,
                                                VectorBase* result) {
    msvc6::ObjectBytes<GetServersLocals> storage{};
    GetServersLocals* const locals = storage.get();
    ServerDataVector* const servers = watcom::VectorOf<ServerDataVector>(result);
    ServerData& pair = locals->pair;
    ServerDataVector& list = *locals->list.get();
    Cleanups c;
    volatile std::uint32_t resultConstructed = 0;
    Guarded(c, [&] {
        c.PushIf(&watcom::ElementVectorDestructor_5dd9c0, servers->Plain(),
                 &resultConstructed);
        pair.name.Default();
        c.Push(&msvc6::String::Destroy, &pair.name);
        String_ConstructEmpty(&pair.address);
        c.Retarget(&DestroyStringMembers10And00_5e1b10);
        ::new (&list) ServerDataVector();
        c.Push(&watcom::ElementVectorDestructor_5dd9c0, list.Plain());
        list.exceptions = kListExceptions;
        std::uint32_t offset = kFirstText;
        const auto size = static_cast<std::int32_t>(MessageSize(message));
        if (size > static_cast<std::int32_t>(offset)) {
            do {
                ReadText(c, &pair.name, MessageText(message, offset));
                offset += pair.name.len + 1;
                if (!(static_cast<std::int32_t>(offset) < size)) {
                    AssertFailed({texts::kLobbyFile.c_str(), kTidyTemps, texts::kIBelowLength.c_str(), kTidyTemps,
                                  &Lobby_ThrowDataError, kInsideLine});
                }
                ReadText(c, &pair.address, MessageText(message, offset));
                offset += pair.address.len + 1;
                watcom::ServerDataVector_InsertAt(list.Plain(), list.length, &pair);
            } while (static_cast<std::int32_t>(offset) < size);
        }
        ::new (servers) ServerDataVector(0, 0);
        c.Push(&watcom::ElementVectorDestructor_5df7a0, servers->Plain());
        watcom::ServerDataVector_Assign(servers->Plain(), list.Plain());
        c.Pop();
        resultConstructed = 1;
        c.Pop();
        watcom::DestroyInPlace(&list);
        c.Retarget(&msvc6::String::Destroy);  // the name is left
        pair.address.Destroy();
        c.Pop();
        pair.name.Destroy();
    });
    return servers->Plain();
}
S3RE_FUNCTION(0x005e1710, Lobby_CLMLobbyServerList_GetServers);

}  // namespace s3re::game

#pragma once

// Shared parts of the CLobbySession message handlers (the vfNN_sub48
// members on the Lobby::CLMMessageHandler base at +0x48; Dirk\lobbyclient.cpp;
// r20-part5), in the style of lobby_frames.h. Each handler is
// (sender, message) ret 8 with ECX = the session + 0x48.
//
// - ASSERT(lpFrom == lpServer): the sender must be the session's server
//   connection (+0x58). The file string is made by _Tidy(false) + two
//   temporaries; the condition string by the default constructor or by
//   _Tidy(false) (per handler) + two temporaries; ThrowDataError.
// - FindGroup: the inlined search of the session's groups (+0x11c,
//   WCValSortedVector<CGroup>) for the group with the id a message reader
//   gives: two strings default-constructed and assigned "" through two
//   temporaries each, a local Lobby::CGroupEntry (0x5e3aa0), a local CGroup
//   (CGroup_full 0x5da8a0 (id, 0, &second, &first, 0, &entry, 0, 0); the id
//   read after the entry is made); with groups, the vector's slot 3 (&group,
//   1, &index) gives the index when non-zero, else -1; the CGroup destroyed
//   (0x5dac50), the entry's address host string (+0x14, ~string), then both
//   strings (erase + _Tidy(true)). Unwinding by stage (the entry by
//   ~CGroupEntry 0x450ae0).
// - ASSERT(index != -1): the file string default-constructed + two
//   temporaries, the condition by string(text, -1); ThrowSyncError.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/texts.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

// Our replacements called here (S3RE_CALL, game/call.h).
// The destructors pushed on the unwind stack here.
namespace s3re::game {
void __fastcall DestroyStringMember14_450ae0(s3re::game::lobby::GroupRecord* self, void*);  // 0x450ae0
}  // namespace s3re::game
namespace s3re::game::lobby {
struct GroupRecord;
}  // namespace s3re::game::lobby

namespace s3re::watcom {
std::uint32_t __fastcall LobbyGroupVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                   std::uint32_t index);  // watcom/lobby_record_vectors.cpp
}  // namespace s3re::watcom
namespace s3re::game {
s3re::game::lobby::GroupRecord* __fastcall Lobby_CGroupEntry_Construct(s3re::game::lobby::GroupRecord* self, void*);  // game/net/lobby_socket_address.cpp
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_ConstructFull(s3re::game::lobby::Group* self, void*, std::uint32_t id, std::uint32_t unk28,
                                                          const s3re::msvc6::String* name, const s3re::msvc6::String* text,
                                                          std::uint32_t unk2c, const s3re::game::lobby::GroupRecord* entry,
                                                          const void* data,
                                                          std::uint32_t size);  // game/net/lobby_group.cpp
void __fastcall LobbyClient_CGroup_Destroy(s3re::game::lobby::Group* self, void*);         // game/net/lobby_group.cpp
}  // namespace s3re::game

namespace s3re::game::lobby_handlers {

using namespace lobby_frames;
using lobby::LobbySession;
using watcom::VectorBase;

inline S3RE_CODE_CONSTANT std::uintptr_t kEntryConstruct = S3RE_CODE(0x005e3aa0, Lobby_CGroupEntry_Construct);  // Lobby::CGroupEntry::CGroupEntry
inline S3RE_CODE_CONSTANT std::uintptr_t kEntryDestroy = S3RE_CODE(0x00450ae0, DestroyStringMember14_450ae0);    // ~CGroupEntry (the EH maps')
inline S3RE_CODE_CONSTANT std::uintptr_t kGroupConstruct = S3RE_CODE(0x005da8a0, LobbyClient_CGroup_ConstructFull);  // LobbyClient::CGroup::CGroup_full (8 arguments)
inline S3RE_CODE_CONSTANT std::uintptr_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);    // LobbyClient::CGroup::~CGroup
inline S3RE_CODE_CONSTANT std::uintptr_t kGroupIndexCheck = S3RE_CODE(0x0044d600, LobbyGroupVector_FixIndex);  // WCValOrderedVector<CGroup>::base_index_check
inline S3RE_CODE_CONSTANT std::uintptr_t kPlayerDefault = S3RE_CODE(0x005d9e20, LobbyClient_CPlayer_Construct);   // LobbyClient::CPlayer::CPlayer
inline constexpr std::uintptr_t kPlayerFull = 0x005d9f40;      // LobbyClient::CPlayer::CPlayer_full (ret 0x38)
inline S3RE_CODE_CONSTANT std::uintptr_t kPlayerDestroy = S3RE_CODE(0x005da200, LobbyClient_CPlayer_Destroy);   // LobbyClient::CPlayer::~CPlayer
inline S3RE_CODE_CONSTANT std::uintptr_t kAddressDestroy = S3RE_CODE(0x00411980, DestroyStringMember14_411980);  // ~Lobby::CSocketAddress

// Lobby::CSocketAddress passed by value (0x24 bytes).
using AddressByValue = lobby::SocketAddress;
static_assert(sizeof(AddressByValue) == 0x24);

using PlayerFullFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t dword8, std::uint32_t count,
                                                std::uint32_t textA, std::uint32_t textB, AddressByValue address,
                                                std::uint32_t last);

inline constexpr std::uint32_t kEntryHostOffset = 0x14;  // the entry's address host string
inline constexpr std::uint32_t kGroupBytes = 0x11c;
inline constexpr std::uint32_t kFindGroupMode = 1;  // the groups' slot 3 mode that finds a group
inline constexpr std::uint32_t kNotFound = 0xFFFFFFFFu;

inline constexpr StringRecipe kTidyTemps{Make::TidyThenTemps, FirstTemp::FromText};
inline constexpr StringRecipe kDefaultTemps{Make::DefaultThenTemps, FirstTemp::FromText};
inline constexpr StringRecipe kFromChars{Make::FromChars};

inline LobbySession* SessionOf(s3re::game::lobby::MessageHandler* handler) {
    return handler->Session();
}

inline lobby::GroupVector* GroupsOf(LobbySession* session) {
    return &session->groups;
}

// The address of group `index` after the vector's index check (0x44d600).
inline lobby::Group* GroupAt(LobbySession* session, std::uint32_t index) {
    lobby::GroupVector* const groups = GroupsOf(session);
    const std::uint32_t at = S3RE_CALL(kGroupIndexCheck, watcom::LobbyGroupVector_FixIndex)(groups, nullptr, index);
    return &(*groups)[at];
}

inline void AssertFromServer(const StringRecipe& conditionRecipe, std::int32_t line) {
    AssertFailed({texts::kLobbyClientSourceFile.c_str(), kTidyTemps, texts::kLpFromIsServer.c_str(), conditionRecipe,
                  S3RE_CALL(kThrowDataError, Lobby_ThrowDataError), line});
}

inline void AssertIndexFound(std::int32_t line) {
    AssertFailed({texts::kLobbyClientSourceFile.c_str(), kDefaultTemps, texts::kIndexFound.c_str(), kFromChars,
                  S3RE_CALL(kThrowSyncError, Lobby_ThrowSyncError), line});
}


// The inlined search (see above). `readId`: the message's reader of the
// group id. Returns the index or -1. Its objects go on `c` while they live.
inline std::uint32_t FindGroup(Cleanups& c, LobbySession* session, s3re::game::framework::CLMGeneric* message, std::uintptr_t readId) {
    String first{};
    String second{};
    lobby::GroupRecord entry{};
    lobby::Group group{};
    const char* const empty = texts::kEmpty.c_str();
    BuildString(c, &first, empty, kDefaultTemps);
    BuildString(c, &second, empty, kDefaultTemps);
    const lobby::GroupRecord* const entryAddress = entry.ConstructEntry();
    c.Push(S3RE_CALL(kEntryDestroy, DestroyStringMember14_450ae0), &entry);
    const std::uint32_t id = Call(readId, message);
    group.ConstructFull(id, 0, &second, &first, 0, entryAddress, 0, 0);
    c.Push(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), &group);
    VectorBase* const groups = GroupsOf(session);
    std::uint32_t found = 0;
    std::uint32_t index = kNotFound;
    if (groups->length != 0) {
        if (groups->Find(&group, kFindGroupMode, &found) != 0) {
            index = found;
        }
    }
    c.Pop();
    group.Destroy();
    c.Pop();
    entry.address.host.Destroy();
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    second.Erase(0, Npos());
    c.Pop();
    second.Tidy(1);
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    first.Erase(0, Npos());
    c.Pop();
    first.Tidy(1);
    return index;
}

}  // namespace s3re::game::lobby_handlers

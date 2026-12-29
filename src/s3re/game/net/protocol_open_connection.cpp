// Lobby::CLobbyProtocol::OnOpenConnection (0x00609600; was Lobby_sub_609600;
// r19-part7; our name): (key, const CLMGeneric* message, bool accept) ret
// 0Ch, on a Lobby::CLobbyProtocol (its player index, a
// WCValOrderedVector<CPlayerIndex> of 12-byte entries {vtable, key,
// CPlayerProtocol*}, at +0x20, length +0x34; the three open arguments at
// +0x3c). Called by the receive code 0x6081b0 for a CLMOpenConnection.
//
// - The player is not in the index (HasPlayer 0x608ee0, AL 0) and accept:
//   a CPlayerIndex(key) 0x6065f0 is inserted at the end (insertAt(length,
//   &probe) 0x60a9d0), the probe destroyed (0x606950); the player is looked
//   up (a second probe, index 0, the vector's slot 3 (&probe, 1, &index)
//   unless empty; not found: -1; destroyed); the entry at the inlined
//   checked index (watcom::CheckedIndex with bare_resize(1) 0x60a820):
//   Answer(+0x3c, +0x40, +0x44, 1, ReadMessageDword(message) 0x5e9b60)
//   0x606a10.
// - Otherwise: the player looked up the same way; the entry at the inlined
//   checked index, whose empty-vector resize is inlined here: with capacity
//   0, a block of one entry (operator new(12); null: index 0 at once), the
//   min(filled, 1) entries copied (0x606630), the old `filled` destroyed
//   (slot 0 with 0), the old block freed, filled = that count, capacity 1,
//   a length above 1 clamped to 1; then the vector's slot 1 (0), length 1,
//   index 0. Its protocol's ReceivedOpenConnection(ReadMessageDword(message),
//   accept) 0x605e90.
// The original's unwinding (FuncInfo 0x68d5a8) destroys a live probe
// (0x606950); ours does the same in __finally blocks. (Its state 3, a copy
// constructor of the inlined resize throwing, cannot happen: 0x606630 does
// not throw.) The library's empty error-hook calls (0x59f200) are left out.

#include "game/framework/virtuals.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
s3re::game::lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_Construct(s3re::game::lobby_protocol::PlayerIndex* self, void*,
                                                      s3re::game::lobby::SocketAddress* key);  // game/framework/framework_helpers.cpp
void __fastcall Lobby_CPlayerIndex_Destroy(lobby_protocol::PlayerIndex* self, void*);  // game/net/protocol_players.cpp
lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_Copy(lobby_protocol::PlayerIndex* selfPtr, void*,
                                         const s3re::game::lobby_protocol::PlayerIndex* otherPtr);  // game/net/protocol_player_index_copy.cpp
std::uint32_t __fastcall Lobby_ReadMessageDword(s3re::game::framework::CLMGeneric* self, void*);          // game/net/lobby_socket_address.cpp
void __fastcall Lobby_CPlayerIndex_Answer(s3re::game::lobby_protocol::PlayerIndex* self, void* edx, lobby::CLMMessageHandler* a, lobby::SocketAddress* b,
                                                   std::uint32_t c, std::uint32_t accept,
                                                   std::uint32_t value);  // game/net/protocol_lifetime.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerIndexVector_InsertAt(::s3re::watcom::VectorBase* self, void*,
                                                         std::int32_t index,
                                                         const ::s3re::game::lobby_protocol::PlayerIndex* value);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall LobbyPlayerIndexVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using lobby_protocol::PlayerIndexVector;

using lobby_protocol::PlayerIndex;
using lobby_protocol::LobbyProtocol;

constexpr std::uintptr_t kPlayerIndexAnswer = 0x00606a10;    // CPlayerIndex::Answer(a, b, c, accept, value)
constexpr std::uintptr_t kPlayerIndexInsertAt = 0x0060a9d0;  // insertAt(index, const CPlayerIndex*)
constexpr std::uintptr_t kPlayerIndexResize = 0x0060a820;    // bare_resize
constexpr std::uintptr_t kReceivedOpenConnection = 0x00605e90;  // CPlayerProtocol member (value, bool)
constexpr auto kFindMode = static_cast<watcom::FindMode>(1);
constexpr std::uint32_t kAnswerAccept = 1;

using Fn1 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Fn3 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);

// The index of the player `key` (-1: none), through a probe CPlayerIndex.
std::int32_t FindPlayer(PlayerIndexVector* players, lobby::SocketAddress* key) {
    msvc6::ObjectBytes<PlayerIndex> probe;
    std::int32_t found = -1;
    probe->Construct(key);
    S3RE_TRY {
        std::int32_t index = 0;
        if (players->length != 0) {
            if (players->Find(probe.get(), kFindMode, &index) != 0) {
                found = index;
            }
        }
    } S3RE_FINALLY {
        probe->Destroy();
    } S3RE_END;
    return found;
}

// The second branch's inlined checked index, with its own copy of the
// bare resize to one entry.
std::uint32_t CheckedIndexInlineResize(PlayerIndexVector* players, std::int32_t index) {
    const auto last = static_cast<std::int32_t>(players->length - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (players->length != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (players->capacity == 0) {
        const std::int32_t keep = players->filled < 1 ? players->filled : 1;
        auto* const block = static_cast<PlayerIndex*>(msvc6::GameOperatorNew(sizeof(PlayerIndex)));
        if (block == nullptr) {
            return 0;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            block[i].Copy(players->data + i);
        }
        for (std::int32_t i = 0; i < players->filled; ++i) {
            players->data[i].~PlayerIndex();
        }
        msvc6::GameOperatorDelete(players->data);
        players->filled = keep;
        players->data = block;
        players->capacity = 1;
        if (players->length > 1) {
            players->length = 1;
        }
    }
    players->Plain()->LengthChanged();
    players->length = 1;
    return 0;
}

}  // namespace

using OnOpenConnectionFn = std::uint32_t(__fastcall*)(lobby_protocol::LobbyProtocol* self, void* edx, lobby::SocketAddress* key,
                                                        framework::CLMGeneric* message, std::uint32_t accept);

// Purpose: Handles a lobby player's request to open a connection: a new
// player (when accepted) is added to the index and answered; a known one's
// protocol takes the request.
void __fastcall Lobby_CLobbyProtocol_OnOpenConnection(lobby_protocol::LobbyProtocol* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key,
                                                               framework::CLMGeneric* message, std::uint32_t accept) {
    auto* const p = self;
    PlayerIndexVector* const players = &p->players;
    const bool known =
        static_cast<std::uint8_t>(self->HasPlayer(key)) != 0;
    if (!known && static_cast<std::uint8_t>(accept) != 0) {
        msvc6::ObjectBytes<PlayerIndex> probe;
        probe->Construct(key);
        S3RE_TRY {
            S3RE_CALL(kPlayerIndexInsertAt, watcom::LobbyPlayerIndexVector_InsertAt)(
                players->Plain(), nullptr, players->length, probe.get());
        } S3RE_FINALLY {
            probe->Destroy();
        } S3RE_END;
        const std::int32_t found = FindPlayer(players, key);
        const std::uint32_t index = watcom::CheckedIndex(players->Plain(), found, [players] {
            return S3RE_CALL(kPlayerIndexResize, watcom::LobbyPlayerIndexVector_BareResize)(
                players->Plain(), nullptr, 1);
        });
        PlayerIndex* const entry = &(*players)[index];
        const std::uint32_t value = message->FirstDword();
        S3RE_CALL(kPlayerIndexAnswer, Lobby_CPlayerIndex_Answer)(entry, nullptr,
                                                                        p->listener, p->localAddress,
                                                                        p->unk44, kAnswerAccept, value);
        return;
    }
    const std::int32_t found = FindPlayer(players, key);
    const std::uint32_t index = CheckedIndexInlineResize(players, found);
    const PlayerIndex* const entry = &(*players)[index];
    const std::uint32_t value = message->FirstDword();
    entry->protocol
        ->ReceivedOpenConnection(value, accept);
}

S3RE_HOOK(0x00609600, Lobby_CLobbyProtocol_OnOpenConnection,decltype(&Lobby_CLobbyProtocol_OnOpenConnection),
          Original_Lobby_CLobbyProtocol_OnOpenConnection, Lobby_CLobbyProtocol_OnOpenConnection);

}  // namespace s3re::game

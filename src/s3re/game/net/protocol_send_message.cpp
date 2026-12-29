// Lobby::CLobbyProtocol::SendProtocolMessage (0x00606ff0, Dirk\protocol.cpp; was
// Lobby_sub_606ff0; r19-part7; our name): (key, const CLMGeneric* message,
// bool direct) ret 0Ch, on a Lobby::CLobbyProtocol (its player index, a
// WCValOrderedVector<CPlayerIndex> of 12-byte entries {vtable, key,
// CPlayerProtocol*}, at +0x20, length +0x34; the listener at +0x3c; the
// statistics below). 19 callers; EAX: callers ignore it.
//
// A local CLMMessageBlock(key, 0) 0x601370. Then:
// - key not 0: the statistics: bytes[GetId] (+0x4c + 4 * id) += GetSize,
//   count[GetId] (+0x450 + 4 * id) += 1 (GetId 0x6021a0, GetSize 0x6021b0).
//   - direct: the message is appended to the block (0x6017f0); +0x48 +=
//     block size (0x601550), +0x44c += block size (again), +0x850 += 1; the
//     listener's slot 0 (&block).
//   - otherwise: +0x48 += GetSize; the player is looked up: a
//     CPlayerIndex(key) 0x6065f0, index = 0, the vector's slot 3 (+0xc;
//     (&probe, 1, &index)) unless the vector is empty; not found (or empty):
//     -1; the probe destroyed (0x606950). The entry at the inlined checked
//     index (watcom::CheckedIndex with bare_resize(1) 0x60a820): its
//     protocol's Send(message) 0x6051a0.
// - key 0 (to every player): for i = 0 while i < length (unsigned): the
//   same statistics, +0x48 += GetSize, entry i's protocol's Send(message)
//   (the inlined checked index cannot leave the range inside the loop; its
//   out-of-range code, with an inlined resize of its own, is left out).
// The block destroyed (0x6014b0). The original's unwinding (FuncInfo
// 0x68ccd8) destroys the probe (0x606950) and the block (0x6014b0); ours
// does the same in __finally blocks. The library's empty error-hook calls
// (0x59f200) are left out.

#include "game/framework/virtuals.h"
#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol.h"
#include "game/vtables.h"
#include "hooks.h"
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
std::uint32_t __fastcall Lobby_CLMMessageBlock_GetSize(framework::CLMMessageBlock* self, void* edx);  // game/net/protocol_lifetime.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerIndexVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

using lobby_protocol::PlayerIndex;
using lobby_protocol::LobbyProtocol;

constexpr std::uintptr_t kMessageBlockSize = 0x00601550;       // CLMMessageBlock::GetSize
constexpr std::uintptr_t kPlayerIndexResize = 0x0060a820;      // bare_resize
constexpr std::uintptr_t kPlayerSend = 0x006051a0;             // CPlayerProtocol::Send(message)
constexpr auto kFindMode = static_cast<watcom::FindMode>(1);
constexpr std::uint32_t kSlotListenerSend = 0;                 // the listener's +0: (CLMMessageBlock*)

// The per-id statistics of one message sent. The original calls GetId
// before GetSize (0x607031, 0x607041); the order is spelled out, as the
// compiler may evaluate `bytes[GetId()] += GetSize()` either way.
void CountMessage(LobbyProtocol* self, framework::CLMGeneric* message) {
    const std::uint32_t id = message->GetId() & 0xff;
    self->bytesById[id] += message->GetSize();
    self->countById[message->GetId() & 0xff] += 1;
}

void SendToEntry(LobbyProtocol* self, std::uint32_t index, const framework::CLMGeneric* message) {
    self->players[index].protocol->Send(message);
}

// The index of the player `key` in the index (-1: none).
std::int32_t FindPlayer(LobbyProtocol* self, lobby::SocketAddress* key) {
    msvc6::ObjectBytes<PlayerIndex> probe;
    std::int32_t found = -1;
    probe->Construct(key);
    S3RE_TRY {
        std::int32_t index = 0;
        lobby_protocol::PlayerIndexVector* const players = &self->players;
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

void SendProtocolMessage(LobbyProtocol* self, lobby::SocketAddress* key, framework::CLMGeneric* message, bool direct,
                 framework::CLMMessageBlock* block) {
    if (key != nullptr) {
        CountMessage(self, message);
        if (direct) {
            block->AppendMessage(message);
            self->bytesSent += S3RE_CALL(kMessageBlockSize, Lobby_CLMMessageBlock_GetSize)(block, nullptr);
            self->directBytes += S3RE_CALL(kMessageBlockSize, Lobby_CLMMessageBlock_GetSize)(block, nullptr);
            self->directCount += 1;
            self->listener
                ->Send(block);
            return;
        }
        self->bytesSent += message->GetSize();
        const std::int32_t found = FindPlayer(self, key);
        VectorBase* const players = self->players.Plain();
        const std::uint32_t index = watcom::CheckedIndex(players, found, [players] {
            return S3RE_CALL(kPlayerIndexResize, watcom::LobbyPlayerIndexVector_BareResize)(
                players, nullptr, 1);
        });
        SendToEntry(self, index, message);
        return;
    }
    for (std::uint32_t i = 0; i < self->players.length; ++i) {
        CountMessage(self, message);
        self->bytesSent += message->GetSize();
        SendToEntry(self, i, message);
    }
}

}  // namespace

using SendMessageFn = std::uint32_t(__fastcall*)(lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key, framework::CLMGeneric* message,
                                                 std::uint32_t direct);

// Purpose: Sends a lobby protocol message to one player (queued in its
// protocol, or directly as a block through the listener) or to every
// player (key 0), counting the bytes and messages sent per message id.
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendProtocolMessage(lobby_protocol::LobbyProtocol* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key, s3re::game::framework::CLMGeneric* message,
                                                          std::uint32_t direct) {
    msvc6::ObjectBytes<framework::CLMMessageBlock> block;
    block->Construct(key, 0);
    S3RE_TRY {
        SendProtocolMessage(self, key, message, static_cast<std::uint8_t>(direct) != 0,
                    block.get());
    } S3RE_FINALLY {
        block->Destroy();
    } S3RE_END;
    return 0;
}

S3RE_HOOK(0x00606ff0, Lobby_CLobbyProtocol_SendProtocolMessage, decltype(&Lobby_CLobbyProtocol_SendProtocolMessage), Original_Lobby_CLobbyProtocol_SendProtocolMessage,
          Lobby_CLobbyProtocol_SendProtocolMessage);

}  // namespace s3re::game

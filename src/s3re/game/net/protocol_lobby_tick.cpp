// CLobbyProtocol::UpdatePlayers (0x00607390, Dirk\protocol.cpp; was
// Lobby_sub_607390; r18-part7; our name): () on a Lobby::CLobbyProtocol
// (its player index, a WCValOrderedVector<CPlayerIndex> of 12-byte entries
// {vtable, key, CPlayerProtocol*}, at +0x20, length +0x34; the listener at
// +0x3c). EAX: callers ignore it.
//
// now = timeGetTime(). For i = 0 while i < length:
//   the entry at IndexCheck(i) (0x60a940): its protocol's 0x6049c0(now);
//   the entry at the inlined checked index (i) (as watcom::CheckedIndex, an
//   empty vector resized with 0x60b280 and no length clamp): when its
//   protocol is not IsClosedOrIdle (0x604980, AL): i + 1, next.
//   Otherwise p = that index again, q = the index once more (this time the
//   resize is 0x60a820 with the clamp); the listener's slot 5 (+0x14)
//   (entry q's key, 1, CloseKind(entry p's protocol) 0x6049a0); then the
//   entry i is removed: an empty vector only calls the error hook, else
//   RemoveAt(the clamped i) 0x60b220 (i stays).
// The library's empty error-hook calls (0x59f200) are left out.

#include "game/framework/virtuals.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/net/protocol_layout.h"
#include "hooks.h"
#include "system/clock.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_PlayerIndexVector_Resize_60b280(s3re::watcom::VectorBase* self, void*,
                                                               std::uint32_t x);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_PlayerIndexVector_RemoveAt_60b220(
    s3re::watcom::VectorBase* self, void*, std::uint32_t index);  // game/net/protocol_lists.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerIndexVector_IndexCheck(::s3re::watcom::VectorBase* self, void*,
                                                           std::int32_t index);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall LobbyPlayerIndexVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

using lobby_protocol::PlayerIndex;
using lobby_protocol::LobbyProtocol;

constexpr std::uintptr_t kIndexCheck = 0x0060a940;     // WCValOrderedVector<CPlayerIndex>::IndexCheck
constexpr std::uintptr_t kUpdatePlayer = 0x006049c0;   // CPlayerProtocol member (now)
constexpr std::uintptr_t kIsClosedOrIdle = 0x00604980;
constexpr std::uintptr_t kCloseKind = 0x006049a0;
constexpr std::uintptr_t kRemoveAt = 0x0060b220;       // Lobby_PlayerIndexVector_RemoveAt_60b220
constexpr std::uintptr_t kResizeNoClamp = 0x0060b280;  // Lobby_PlayerIndexVector_Resize_60b280
constexpr std::uintptr_t kResizeOne = 0x0060a820;      // bare_resize
constexpr std::uint32_t kSlotPlayerClosed = 5;         // the listener's +0x14: (key, 1, kind)

using Fn3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c);

// The inlined checked index whose empty-vector case resizes with 0x60b280
// and does not clamp the length.
std::uint32_t IndexNoClamp(VectorBase* v, std::int32_t index) {
    const auto last = static_cast<std::int32_t>(v->length - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (v->length != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (v->capacity == 0 &&
        S3RE_CALL(kResizeNoClamp, Lobby_PlayerIndexVector_Resize_60b280)(
            v, nullptr, 1) == 0) {
        return 0;
    }
    v->LengthChanged();
    v->length = 1;
    return 0;
}

}  // namespace

using UpdatePlayersFn = std::uint32_t(__fastcall*)(lobby_protocol::LobbyProtocol* self, void* edx);

// Purpose: The lobby protocol's periodic step over its players: updates
// each player's connection with the current time and drops the players
// whose connection closed (telling the listener how it closed).
void __fastcall Lobby_CLobbyProtocol_UpdatePlayers(lobby_protocol::LobbyProtocol* self, void* /*edx*/) {
    lobby_protocol::PlayerIndexVector& players = self->players;
    const std::uint32_t now = Milliseconds();
    std::uint32_t i = 0;
    while (i < players.length) {
        const std::uint32_t at = S3RE_CALL(kIndexCheck, watcom::LobbyPlayerIndexVector_IndexCheck)(
            players.Plain(), nullptr, i);
        players[at].protocol->Update(now);
        const std::uint32_t idle = IndexNoClamp(players.Plain(), static_cast<std::int32_t>(i));
        if ((players[idle].protocol
                 ->IsClosedOrIdle() &
             0xFF) == 0) {
            ++i;
            continue;
        }
        const std::uint32_t p = IndexNoClamp(players.Plain(), static_cast<std::int32_t>(i));
        const std::uint32_t q = watcom::CheckedIndex(players.Plain(), static_cast<std::int32_t>(i), [&players] {
            return S3RE_CALL(kResizeOne, watcom::LobbyPlayerIndexVector_BareResize)(
                players.Plain(), nullptr, 1);
        });
        const PlayerIndex* const closed = &players[q];
        auto* const listener =
            self->listener;
        const std::uint32_t kind = players[p].protocol
                                       ->CloseKind();
        listener->OnConnectionClosed(closed->key, 1, kind);
        if (players.length != 0) {
            const auto last = static_cast<std::int32_t>(players.length - 1);
            const auto index = static_cast<std::int32_t>(i);
            const std::int32_t clamped = index < 0 ? 0 : (index > last ? last : index);
            S3RE_CALL(kRemoveAt, Lobby_PlayerIndexVector_RemoveAt_60b220)(
                players.Plain(), nullptr,
                static_cast<std::uint32_t>(clamped));
        }
    }
}

S3RE_HOOK(0x00607390, Lobby_CLobbyProtocol_UpdatePlayers, decltype(&Lobby_CLobbyProtocol_UpdatePlayers),
          Original_Lobby_CLobbyProtocol_UpdatePlayers, Lobby_CLobbyProtocol_UpdatePlayers);

}  // namespace s3re::game

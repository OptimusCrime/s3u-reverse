// The CLobbySession handlers that create the session's own player record
// (Dirk\lobbyclient.cpp; r20-part5): vf32_sub48 (0x005d7300, CLMMessage14)
// and vf33_sub48 (0x005d7830, CLMMessage36, "CLAN-logon"), each
// (sender, message) ret 8 on the CLMMessageHandler base (+0x48). Shared
// parts: lobby_session_handlers.h.
//
// - ASSERT(lpFrom == lpServer) (lines 2017 / 2027; both strings by
//   _Tidy(false) + temporaries), then ASSERT(lpPlayer == NULL) on the
//   session's own player (+0x5c) (lines 2019 / 2029; the condition string
//   default-constructed), both ThrowDataError.
// - vf33 only: DebugLog "CLAN-logon: %i %s" with ReadMessageDword4 and the
//   message's text (CLMMessage36::GetText 0x5e8250 into a local, "" 0x6553a0
//   without a buffer; the local erased and _Tidy(true) inline).
// - new 0x54 bytes (freed if the construction throws); if the block is
//   there, a CPlayer built in it by CPlayer_full (0x5d9f40):
//     vf32: (CLMMessage14::GetDword4 0x5e8000, 0, "" (string(text, -1)),
//       "" (default constructor + temporaries; made first), the session's
//       socket address (+4) copied by value (0x5ecd50), 0);
//     vf33: (ReadMessageDword 0x5e9b60, ReadMessageDword4 0x5eb160,
//       "" (string(text, -1)), the message's text (GetText, read after the
//       address copy), the address, 0).
//   The two strings are destroyed by flag bits (1: the first, 2: the
//   second), as the original's; the second of vf33 by erase + _Tidy(true).
// - The result (0 without a block) stored as the own player; if it is 0,
//   Win32::ThrowOutOfMemory ("lpPlayer", lines 2022 / 2033). EAX: the own
//   player.
// Unwinding (EH maps 0x6864c8, 0x6865d0) by stage: in vf32 the address
// copy is never unwound by the caller (no state for it is ever entered);
// in vf33 it is while GetText runs.
//
// Known difference (uninitialized stack data): the assertion strings' and
// the default-constructed "" string's allocator bytes are uninitialized
// frame bytes in the original, 0 in ours; the latter can be copied into
// the new CPlayer's string by CPlayer_full (no behavioural effect: the
// allocator is empty).

#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/socket_address.h"
#include "game/tables.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <vector>

// Our replacements called here.
// The functions called here.
// The destructors pushed on the unwind stack here.
namespace s3re::game {
void DestroyStringMember14_411980(s3re::game::lobby::SocketAddress* self);  // 0x411980
}  // namespace s3re::game
namespace s3re::game::lobby {
struct SocketAddress;
}  // namespace s3re::game::lobby

namespace s3re::game {
std::uint32_t Lobby_CLMMessage14_GetDword4(s3re::game::framework::CLMGeneric* self);  // 0x5e8000
s3re::msvc6::String* Lobby_CLMMessage36_GetText(s3re::game::framework::CLMGeneric* self, s3re::msvc6::String* result);  // 0x5e8250
}  // namespace s3re::game
namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6

namespace s3re::game {
}  // namespace s3re::game
namespace s3re::game {
void Win32_ThrowOutOfMemory(const char* text, const char* file,
                            std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using namespace lobby_handlers;

enum class Kind { Message14, ClanLogon };

struct OwnPlayerHandler {
    Kind kind;
    std::int32_t fromServerLine;
    std::int32_t noPlayerLine;
    std::int32_t outOfMemoryLine;
};

constexpr OwnPlayerHandler kMessage14{Kind::Message14, 2017, 2019, 2022};
constexpr OwnPlayerHandler kClanLogon{Kind::ClanLogon, 2027, 2029, 2033};

void AssertNoPlayer(std::int32_t line) {
    AssertFailed({texts::kLobbyClientSourceFile.c_str(), kTidyTemps, texts::kLpPlayerIsNull.c_str(), kDefaultTemps,
                  &Lobby_ThrowDataError, line});
}

void HandleOwnPlayer(s3re::game::lobby::CLMMessageHandler* self, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message, const OwnPlayerHandler& h) {
    LobbySession* const session = self->Session();
    if (sender != session->server) {
        AssertFromServer(kTidyTemps, h.fromServerLine);
    }
    if (session->ownPlayer != nullptr) {
        AssertNoPlayer(h.noPlayerLine);
    }
    const String name;
    if (h.kind == Kind::Message14) {
        const std::uint32_t id = Lobby_CLMMessage14_GetDword4(message);
        session->ownPlayer = new lobby::Player(id, 0, &name, &name, session->local, 0);
    } else {
        String text;
        Lobby_CLMMessage36_GetText(message, &text);
        const std::uint32_t clan = message->DwordAt4();
        DebugLog(texts::kLogClanLogon, clan, msvc6::detail::CStr(&text));
        session->ownPlayer = new lobby::Player(message->FirstDword(), clan, &name, &text, session->local, 0);
    }
    if (session->ownPlayer == nullptr) {
        Win32_ThrowOutOfMemory(
            texts::kLpPlayer.c_str(), texts::kLobbyClientSourceFile.c_str(), h.outOfMemoryLine);
    }
}

}  // namespace

void LobbyClient_CLobbySession_OnMessage14(s3re::game::lobby::CLMMessageHandler* self, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnClanLogon(s3re::game::lobby::CLMMessageHandler* self, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message);

S3RE_FUNCTION(0x005d7300, LobbyClient_CLobbySession_OnMessage14);
S3RE_FUNCTION(0x005d7830, LobbyClient_CLobbySession_OnClanLogon);

// Purpose: probably the lobby server's logon answer with the own player's
// id: the session creates its own player record.
void LobbyClient_CLobbySession_OnMessage14(s3re::game::lobby::CLMMessageHandler* self, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message) {
    HandleOwnPlayer(self, sender, message, kMessage14);
}

// Purpose: the clan server's logon answer: logged, and the session creates
// its own player record with the id and name from the message.
void LobbyClient_CLobbySession_OnClanLogon(s3re::game::lobby::CLMMessageHandler* self, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message) {
    HandleOwnPlayer(self, sender, message, kClanLogon);
}

}  // namespace s3re::game

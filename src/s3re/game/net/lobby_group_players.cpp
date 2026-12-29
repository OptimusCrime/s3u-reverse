// The CLobbySession handlers that add a player to a group (Dirk\lobbyclient.cpp;
// r20-part5): vf09_sub48 (0x005d5990, CLMAddPlayerToGroup), vf10_sub48
// (0x005d5f60, CLMMessage37) and vf11_sub48 (0x005d6520, CLMMessage38), each
// (sender, message) ret 8 on the CLMMessageHandler base (+0x48). Shared
// parts: lobby_session_handlers.h.
//
// - An unused local CPlayer (0x5d9e20), destroyed last (0x5da200; EAX is
//   that destructor's).
// - ASSERT(lpFrom == lpServer) (lines 1936 / 1950 / 1964; the condition
//   string default-constructed in vf09 / vf10, by _Tidy(false) in vf11).
// - The group the message names (GetDword4: 0x5e4ed0 / 0x5e5940 / 0x5e6920)
//   found inline; ASSERT(index != -1) (lines 1939 / 1953 / 1967).
// - A CPlayer made by CPlayer_full (0x5d9f40; ret 0x38) from the message:
//   (GetDword8, a count, text A, text B, the CSocketAddress by value (built
//   by GetAddress right in the argument area), a last dword):
//     vf09: (0x5e5120, 0, GetText 0x5e55f0's text, "" (a string(text, -1)
//       made first), 0x5e5370, 0);
//     vf10: (0x5e5b90, GetCount 0x5e6550, GetText1 0x5e6060, GetText3
//       0x5e6740, 0x5e5de0, 0);
//     vf11: (0x5e6b70, GetCount 0x5e7530, GetText1 0x5e7040, GetText3
//       0x5e7720, 0x5e6dc0, GetCount2 0x5e7900 (read first)).
//   The readers run in the order the original pushes: the last dword, the
//   address, text B (vf09: text A), text A, the count, GetDword8.
// - The player inserted into the group (CGroup::InsertVector9c 0x5db790 on
//   the element at base_index_check 0x44d600 (index)); the player and the
//   texts destroyed.
// Unwinding (EH maps 0x686010, 0x686138, 0x686268) by stage, as the
// original's (the address object while the texts are read, by 0x411980).
//
// Known difference (uninitialized stack data): the assertion strings',
// the search strings' and the temporaries' allocator bytes are
// uninitialized frame bytes in the original, 0 in ours; only
// ThrowDataError's / ThrowSyncError's copies and CGroup_full's copies (in
// the local CGroup, destroyed right away) see them.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_session_handlers.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The destructors pushed on the unwind stack here.
namespace s3re::game {
void __fastcall DestroyStringMember14_411980(s3re::game::lobby::SocketAddress* self, void*);  // 0x411980
}  // namespace s3re::game
namespace s3re::game::lobby {
struct SocketAddress;
}  // namespace s3re::game::lobby

namespace s3re::game {
}  // namespace s3re::game
namespace s3re::game {
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_ConstructFull(
    s3re::game::lobby::Player* self, void* edx, std::uint32_t id, std::uint32_t unk08, const msvc6::String* name,
    const msvc6::String* text, msvc6::ObjectBytes<lobby::SocketAddress> address,
    std::uint32_t unk50);  // game/net/lobby_player_records.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using namespace lobby_handlers;

constexpr std::uintptr_t kGroupInsertPlayer = 0x005db790;  // LobbyClient::CGroup::InsertVector9c(&player)

enum class Shape { AddPlayer, Message37, Message38 };

struct PlayerHandler {
    Shape shape;
    std::int32_t fromServerLine;
    StringRecipe conditionRecipe;
    std::int32_t foundLine;
    ReadMessageDwordFn readGroupId;
    ReadMessageDwordFn readPlayerId;   // GetDword8
    ReadMessageAddressFn readAddress;  // GetAddress (result in place)
    ReadMessageTextFn readTextA;       // GetText / GetText1 (result string)
    ReadMessageTextFn readTextB;       // GetText3 (vf10, vf11)
    ReadMessageDwordFn readCount;      // GetCount (vf10, vf11)
    ReadMessageDwordFn readLast;       // GetCount2 (vf11)
};

PlayerHandler AddPlayerReaders() {
    return {Shape::AddPlayer, 1936, kDefaultTemps, 1939, S3RE_CALL(0x005e4ed0, Lobby_CLMAddPlayerToGroup_GetDword4),
            S3RE_CALL(0x005e5120, Lobby_CLMAddPlayerToGroup_GetDword8), S3RE_CALL(0x005e5370, Lobby_CLMAddPlayerToGroup_GetAddress),
            S3RE_CALL(0x005e55f0, Lobby_CLMAddPlayerToGroup_GetText), nullptr, nullptr, nullptr};
}
PlayerHandler Message37Readers() {
    return {Shape::Message37, 1950, kDefaultTemps, 1953, S3RE_CALL(0x005e5940, Lobby_CLMMessage37_GetDword4),
            S3RE_CALL(0x005e5b90, Lobby_CLMMessage37_GetDword8), S3RE_CALL(0x005e5de0, Lobby_CLMMessage37_GetAddress),
            S3RE_CALL(0x005e6060, Lobby_CLMMessage37_GetText1), S3RE_CALL(0x005e6740, Lobby_CLMMessage37_GetText3),
            S3RE_CALL(0x005e6550, Lobby_CLMMessage37_GetCount), nullptr};
}
PlayerHandler Message38Readers() {
    return {Shape::Message38, 1964, kTidyTemps, 1967, S3RE_CALL(0x005e6920, Lobby_CLMMessage38_GetDword4),
            S3RE_CALL(0x005e6b70, Lobby_CLMMessage38_GetDword8), S3RE_CALL(0x005e6dc0, Lobby_CLMMessage38_GetAddress),
            S3RE_CALL(0x005e7040, Lobby_CLMMessage38_GetText1), S3RE_CALL(0x005e7720, Lobby_CLMMessage38_GetText3),
            S3RE_CALL(0x005e7530, Lobby_CLMMessage38_GetCount), S3RE_CALL(0x005e7900, Lobby_CLMMessage38_GetCount2)};
}

// The player made from the message and inserted into group `index`.
std::uint32_t AddPlayer(Cleanups& c, LobbySession* session, s3re::game::framework::CLMGeneric* message, std::uint32_t index,
                        const PlayerHandler& h) {
    const int base = c.Depth();
    String empty{};
    String textA{};
    String textB{};
    AddressByValue address{};
    msvc6::ObjectBytes<lobby::Player> player{};
    std::uint32_t last = 0;
    const String* textARead = nullptr;
    const String* textBRead = nullptr;
    std::uint32_t count = 0;
    if (h.shape == Shape::AddPlayer) {
        empty.FromChars(texts::kEmpty.c_str(), 0xFFFFFFFFu);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &empty);
        h.readAddress(message, nullptr, address.get());
        c.Push(S3RE_CALL(kAddressDestroy, DestroyStringMember14_411980), address.get());
        textARead = h.readTextA(message, nullptr, &textA);
        c.Pop();  // the address now belongs to the call
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &textA);
        textBRead = &empty;
    } else {
        if (h.shape == Shape::Message38) {
            last = h.readLast(message, nullptr);
        }
        h.readAddress(message, nullptr, address.get());
        c.Push(S3RE_CALL(kAddressDestroy, DestroyStringMember14_411980), address.get());
        textBRead = h.readTextB(message, nullptr, &textB);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &textB);
        textARead = h.readTextA(message, nullptr, &textA);
        c.PopTo(base);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &textA);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &textB);
        count = h.readCount(message, nullptr);
    }
    const std::uint32_t id = h.readPlayerId(message, nullptr);
    lobby::Player* const made = S3RE_CALL(kPlayerFull, LobbyClient_CPlayer_ConstructFull)(
        player.get(), nullptr, id, count, textARead, textBRead, address, last);
    c.Push(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), player.get());
    GroupAt(session, index)->InsertVector9c(made);
    c.Pop();
    player->Destroy();
    if (h.shape == Shape::AddPlayer) {
        c.Pop();
        textA.Destroy();
        c.Pop();
        empty.Destroy();
    } else {
        // As the original's states: the second text's entry goes first, then
        // the first text is destroyed while it is still listed.
        c.Pop();
        textA.Destroy();
        c.Pop();
        textB.Destroy();
    }
    return 0;
}

void HandlePlayerToGroup(s3re::game::lobby::CLMMessageHandler* self, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message, const PlayerHandler& h) {
    LobbySession* const session = self->Session();
    Cleanups c;
    msvc6::ObjectBytes<lobby::Player> unused{};
    Guarded(c, [&] {
        unused->Construct();
        c.Push(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), unused.get());
        if (sender != session->server) {
            AssertFromServer(h.conditionRecipe, h.fromServerLine);
        }
        const std::uint32_t index = FindGroup(c, session, message, h.readGroupId);
        if (index == kNotFound) {
            AssertIndexFound(h.foundLine);
        }
        AddPlayer(c, session, message, index, h);
        c.Pop();
        unused->Destroy();
    });
}

}  // namespace

using HandlerFn = std::uint32_t(__fastcall*)(s3re::game::lobby::CLMMessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message);

void __fastcall LobbyClient_CLobbySession_OnAddPlayerToGroup(s3re::game::lobby::CLMMessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender,
                                                                      s3re::game::framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnMessage37(s3re::game::lobby::CLMMessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnMessage38(s3re::game::lobby::CLMMessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message);

S3RE_HOOK(0x005d5990, LobbyClient_CLobbySession_OnAddPlayerToGroup, decltype(&LobbyClient_CLobbySession_OnAddPlayerToGroup),
          Original_LobbyClient_CLobbySession_OnAddPlayerToGroup, LobbyClient_CLobbySession_OnAddPlayerToGroup);
S3RE_HOOK(0x005d5f60, LobbyClient_CLobbySession_OnMessage37, decltype(&LobbyClient_CLobbySession_OnMessage37), Original_LobbyClient_CLobbySession_OnMessage37,
          LobbyClient_CLobbySession_OnMessage37);
S3RE_HOOK(0x005d6520, LobbyClient_CLobbySession_OnMessage38, decltype(&LobbyClient_CLobbySession_OnMessage38), Original_LobbyClient_CLobbySession_OnMessage38,
          LobbyClient_CLobbySession_OnMessage38);

// Purpose: the lobby server added a player to a group: the session's copy
// of the group gets the player.
void __fastcall LobbyClient_CLobbySession_OnAddPlayerToGroup(s3re::game::lobby::CLMMessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender,
                                                                      s3re::game::framework::CLMGeneric* message) {
    HandlePlayerToGroup(self, sender, message, AddPlayerReaders());
}

// Purpose: probably the lobby server's full player record for a group
// (message 37: a player with two texts and a count) added to the session's
// copy of the group.
void __fastcall LobbyClient_CLobbySession_OnMessage37(s3re::game::lobby::CLMMessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message) {
    HandlePlayerToGroup(self, sender, message, Message37Readers());
}

// Purpose: as message 37 with one more count (message 38).
void __fastcall LobbyClient_CLobbySession_OnMessage38(s3re::game::lobby::CLMMessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message) {
    HandlePlayerToGroup(self, sender, message, Message38Readers());
}

}  // namespace s3re::game

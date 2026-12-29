// LobbyClient::priv::CLobbySession::GetPrivateChatPartner (0x005cb7e0, was
// Lobby_sub_5cb7e0) (Dirk\lobbyclient.cpp; r19-part6): thiscall (result,
// id) ret 8, EAX = result. Called by the private-chat handler vf05_sub48
// (0x5cc840): the partner (a LobbyClient::CPlayer) of the private chat
// whose id (CPrivateChat +0x178, GetAddress 0x5dc770) is `id`.
//
// - A local CPlayer (0x54 bytes; CPlayer() 0x5d9e20).
// - For i = 0 while i < the private chats' length (+0x138, re-read each
//   round): the element i (the inlined WCValOrderedVector operator[]: an
//   index outside 0..length-1, signed, is clamped and the error hook
//   0x59f200 called; its length-0 branch (resize to 1) can't be reached
//   because i < length), the block read after the check; its id compared.
// - Found (i < length again): the local assigned the chat's partner
//   (CPlayer::operator= 0x5da500 with GetPartner 0x5dc760, +0x120), through
//   a second inlined operator[] (its length-0 branch, an inlined bare
//   resize, can't be reached either).
// - The result copy-constructed from the local (0x5da0a0), the local
//   destroyed (~CPlayer 0x5da200).
// Unwinding (EH map 0x684670): state 1 (after the local's constructor up to
// the result's copy) destroys the local; state 0 destroys the result once
// it was built (the flag at [esp+14]).

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {
void NoOp();                                                                // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game

namespace s3re::game {

using lobby::LobbySession;

using ChatPartnerFn = std::uint32_t(__fastcall*)(lobby::LobbySession* self, void* edx, std::uint32_t result, std::uint32_t id);

s3re::game::lobby::Player* __fastcall LobbyClient_CLobbySession_GetPrivateChatPartner(lobby::LobbySession* self, void* edx, s3re::game::lobby::Player* result,
                                                                         const s3re::game::lobby::SocketAddress* id);

namespace {

constexpr std::uintptr_t kPlayerConstruct = 0x005d9e20;  // LobbyClient::CPlayer::CPlayer()
constexpr std::uintptr_t kPlayerCopy = 0x005da0a0;       // CPlayer(const CPlayer&)
constexpr std::uintptr_t kPlayerDestroy = 0x005da200;    // ~CPlayer
constexpr std::uintptr_t kPlayerAssign = 0x005da500;     // CPlayer::operator=
constexpr std::uintptr_t kChatPartner = 0x005dc760;      // CPrivateChat::GetPartner (+0x120)
constexpr std::uintptr_t kChatId = 0x005dc770;           // CPrivateChat::GetAddress (+0x178)
constexpr std::uintptr_t kErrorHook = 0x0059f200;        // the Watcom containers' (empty) error hook
constexpr std::uint32_t kPrivateChatBytes = 0x17c;
constexpr std::uint32_t kPlayerBytes = 0x54;

// The inlined operator[] for an index below the length (the only case the
// function reaches): an index outside 0..length-1 (signed; only for a
// length above 0x80000001) is clamped and reported to the error hook.
lobby::PrivateChat* PrivateChatAt(lobby::PrivateChatVector* chats, std::uint32_t i) {
    const std::int32_t last = static_cast<std::int32_t>(chats->length - 1);
    std::int32_t index = static_cast<std::int32_t>(i);
    if (index < 0 || index > last) {
        index = index < 0 ? 0 : last;
        watcom::ErrorHook(chats);
    }
    return &(*chats)[static_cast<std::uint32_t>(index)];
}

}  // namespace

S3RE_HOOK(0x005cb7e0, LobbyClient_CLobbySession_GetPrivateChatPartner, decltype(&LobbyClient_CLobbySession_GetPrivateChatPartner),
          Original_LobbyClient_CLobbySession_GetPrivateChatPartner, LobbyClient_CLobbySession_GetPrivateChatPartner);

// Purpose: the lobby's private-chat handling: who the other side of the
// private chat with a given id is (an empty player when there is none).
s3re::game::lobby::Player* __fastcall LobbyClient_CLobbySession_GetPrivateChatPartner(lobby::LobbySession* self, void* /*edx*/,
                                                                         s3re::game::lobby::Player* result, const s3re::game::lobby::SocketAddress* id) {
    auto* const session = self;
    auto* const chats = &session->privateChats;
    msvc6::ObjectBytes<lobby::Player> local;
    volatile int stage = -1;
    volatile bool resultBuilt = false;
    local->Construct();
    S3RE_TRY {
        stage = 1;
        std::uint32_t i = 0;
        while (i < chats->length) {
            if (*PrivateChatAt(chats, i)->GetAddress() == id) {
                break;
            }
            ++i;
        }
        if (i < chats->length) {
            local->Assign(PrivateChatAt(chats, i)->GetPartner());
        }
        result->Copy(local.get());
        resultBuilt = true;
        stage = 0;
        local->Destroy();
        stage = -1;
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            if (stage == 1) {
                local->Destroy();
            }
            if (resultBuilt) {
                result->Destroy();
            }
        }
    } S3RE_END;
    return result;
}

}  // namespace s3re::game

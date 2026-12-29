// Small members of LobbyClient::priv::CLobbySession (Dirk\lobbyclient.cpp
// and the code before it; layout lobby::LobbySession in
// lobby_client_layout.h). All thiscall; names are ours.
//
// ReportConnectionError (0x005c4fe0, was Unknown_sub_5c4fe0) (error) ret 4:
//   byte +0x7c = 1 (IsConnectionLost); a status message (6, 5, the error's
//   code: GetMemberDword18 0x613900 on `error`, a Win32 exception) built on
//   the stack (CStatusMessage(a, b, c) 0x5dc820) and appended to the status
//   list at +0x18c (WCValSList<CStatusMessage>::append inlined: its
//   base_new_link 0x5e0c80, then WCIsvList::insert 0x60b430 and last (+8) =
//   the link; without a link the library's error hook 0x59f200). EAX:
//   insert's, or 0 without a link (the
//   hook is a bare `ret` and leaves the null link in EAX).
// GetOwnPlayer (0x005c6110) (result) ret 4: the own player (+0x5c) copied
//   into result (CPlayer(const CPlayer&) 0x5da0a0), or an empty CPlayer
//   (0x5d9e20) when there is none. EAX = result.
// TakeStatusMessage (0x005cbc70) (message) ret 4: when the status list
//   (+0x18c) has entries (count +0x198): its first link taken off
//   (WCIsvSListBase::get(0) 0x60b500), its value copied to `message` and
//   the link destroyed (the list's virtual slot 1); a null link gives an
//   empty message (CStatusMessage() 0x5dc810 on a temporary). AL = 1, the
//   upper EAX bytes those of `message`. With no entries: an empty message,
//   EAX = 0.

#include "watcom/isv_slist.h"
#include "msvc6/leftover_register.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "hooks.h"
#include "game/framework/framework_layout.h"
#include "watcom/error_hook.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_Construct(
    s3re::game::lobby::StatusMessage* self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c);  // game/net/lobby_client_records.cpp
void NoOp();                                                                // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall WCIsvList_Insert(s3re::watcom::IsvSList* self, void*,
                                          s3re::watcom::SLink* node);  // game/framework/framework_small.cpp
::s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_ConstructEmpty(::s3re::game::lobby::StatusMessage* self, void*);   // game/framework/framework_helpers.cpp
}  // namespace s3re::game
namespace s3re::watcom {
SLink* __fastcall StatusList_NewLink(WCValSList<s3re::game::lobby::StatusMessage>* self, void*,
                                            const s3re::game::lobby::StatusMessage* value);                 // watcom/lobby_containers.cpp
}  // namespace s3re::watcom

namespace s3re::game {

using lobby::LobbySession;
using lobby::StatusMessage;

using Session1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

void __fastcall LobbyClient_CLobbySession_ReportConnectionError(lobby::LobbySession* self, void* edx, framework::CException* error);
s3re::game::lobby::Player* __fastcall LobbyClient_CLobbySession_GetOwnPlayer(lobby::LobbySession* self, void* edx, s3re::game::lobby::Player* result);
std::uint32_t __fastcall LobbyClient_CLobbySession_TakeStatusMessage(lobby::LobbySession* self, void* edx, s3re::game::lobby::StatusMessage* message);

namespace {

constexpr std::uintptr_t kGetErrorCode = 0x00613900;       // GetMemberDword18 (the exception's +0x18)
constexpr std::uintptr_t kStatusMessageConstruct = 0x005dc820;  // CStatusMessage(a, b, c)
constexpr std::uintptr_t kStatusMessageEmpty = 0x005dc810;      // CStatusMessage() (three zeros)
constexpr std::uintptr_t kStatusListNewLink = 0x005e0c80;  // WCValSList<CStatusMessage>::base_new_link
constexpr std::uintptr_t kIsvListInsert = 0x0060b430;      // WCIsvList::insert(link)
constexpr std::uintptr_t kListErrorHook = 0x0059f200;      // the Watcom library's error hook (empty)
constexpr std::uintptr_t kIsvListGet = 0x0060b500;         // WCIsvSListBase::get(index)
constexpr std::uintptr_t kPlayerConstruct = 0x005d9e20;    // CPlayer::CPlayer()
constexpr std::uintptr_t kPlayerCopy = 0x005da0a0;         // CPlayer::CPlayer(const CPlayer&)

constexpr std::uint32_t kStatusConnectionError = 6;  // the status message's first value ...
constexpr std::uint32_t kStatusDetailError = 5;      // ... and second, for a lost connection

}  // namespace

S3RE_HOOK(0x005c4fe0, LobbyClient_CLobbySession_ReportConnectionError,decltype(&LobbyClient_CLobbySession_ReportConnectionError),
          Original_LobbyClient_CLobbySession_ReportConnectionError, LobbyClient_CLobbySession_ReportConnectionError);

// Purpose: marks the session's connection as lost and queues a status
// message with the error's code for the lobby screens.
void __fastcall LobbyClient_CLobbySession_ReportConnectionError(lobby::LobbySession* self, void* /*edx*/,
                                                                        framework::CException* error) {
    LobbySession* const session = self;
    session->connectionLost = 1;
    const std::uint32_t code = error->GetCode();
    StatusMessage message;
    S3RE_CALL(kStatusMessageConstruct, LobbyClient_CStatusMessage_Construct)(
        &message, nullptr, kStatusConnectionError, kStatusDetailError, code);
    lobby::StatusMessageQueue* const list = session->statusList.get();
    watcom::SLink* const link =
        S3RE_CALL(kStatusListNewLink, watcom::StatusList_NewLink)(list, nullptr, &message);
    if (link == nullptr) {
        watcom::ErrorHook(list);
        return;  // the null link (the hook is a bare `ret`)
    }
    list->Insert(link);
    list->last = link;
}

S3RE_HOOK(0x005c6110, LobbyClient_CLobbySession_GetOwnPlayer, decltype(&LobbyClient_CLobbySession_GetOwnPlayer),
          Original_LobbyClient_CLobbySession_GetOwnPlayer, LobbyClient_CLobbySession_GetOwnPlayer);

// Purpose: a copy of the own player's record (an empty one before the
// login has made it).
s3re::game::lobby::Player* __fastcall LobbyClient_CLobbySession_GetOwnPlayer(lobby::LobbySession* self, void* /*edx*/, s3re::game::lobby::Player* result) {
    const lobby::Player* const own = self->ownPlayer;
    if (own != 0) {
        result->Copy(own);
    } else {
        result->Construct();
    }
    return result;
}

S3RE_HOOK(0x005cbc70, LobbyClient_CLobbySession_TakeStatusMessage, decltype(&LobbyClient_CLobbySession_TakeStatusMessage),
          Original_LobbyClient_CLobbySession_TakeStatusMessage, LobbyClient_CLobbySession_TakeStatusMessage);

// Purpose: takes the oldest queued status message (connection errors,
// server notices) for the lobby screens; false when there is none.
std::uint32_t __fastcall LobbyClient_CLobbySession_TakeStatusMessage(lobby::LobbySession* self, void* /*edx*/,
                                                                    s3re::game::lobby::StatusMessage* message) {
    LobbySession* const session = self;
    StatusMessage* const out = message;
    StatusMessage value;
    if (session->statusList->count == 0) {
        S3RE_CALL(kStatusMessageEmpty, LobbyClient_CStatusMessage_ConstructEmpty)(&value, nullptr);
        *out = value;
        return 0;
    }
    lobby::StatusMessageQueue* const list = session->statusList.get();
    watcom::SLink* const link = list->Get(0);
    if (link == nullptr) {
        S3RE_CALL(kStatusMessageEmpty, LobbyClient_CStatusMessage_ConstructEmpty)(&value, nullptr);
    } else {
        value = list->ValueOf(link);
        list->DestroyLink(link);
    }
    *out = value;
    return msvc6::ByteOverLeftover(message, 1);  // AL = 1; the upper bytes: the original's EAX held `message`
}

}  // namespace s3re::game

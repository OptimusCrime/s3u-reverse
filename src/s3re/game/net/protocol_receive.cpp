// The receive side of the lobby protocol (Dirk\protocol.cpp, r21-part4; our
// names): members of Lobby::CLobbyProtocol that take a block of messages a
// player sent, check it with the protocol's message handler (the listener
// at +0x3c, a Lobby::CLMMessageHandler) and hand its messages out.
//
// Lobby::CLobbyProtocol::FilterReceivedBlock (0x006081b0; was
// Lobby_sub_6081b0): (key lpFrom, const CLMMessageBlock* msg,
// WCValOrderedVector<CLMGeneric>* vMsgs) ret 0Ch.
// - If the player is known (HasPlayer 0x608ee0) its protocol must not be
//   closed: CheckFailed("! GetPlayerProtocol (lpFrom).ConnectionClosed ()",
//   1979) when GetPlayer 0x609010 -> IsClosedOrIdle 0x604980 says so.
// - CheckFailed("MsgHandler.FilterMessageBegin (msg)", 1983) unless the
//   listener's slot 1 (msg) returns AL != 0.
// - vMsgs = msg->GetMessages() (0x601810 into a temporary vector,
//   operator= 0x60a2f0, the temporary destroyed: vtable 0x65d518,
//   ~WCBareVectorBase 0x60a630).
// - For i = 0 while i < vMsgs length (unsigned, re-read): unless the player
//   is known (HasPlayer per message), a message of id 0 (acknowledgements)
//   or 3 (close connection) is refused: for id 0 its id list is read first
//   (a local WCValSortedVector<unsigned int>(10, 5) 0x609f50, vtable
//   0x6571b8, assigned (0x5de1a0) from ReadDwordList 0x603580's result,
//   both destroyed: vtable 0x6571b8 + 0x5de2d0, vtable 0x65d1b0 + 0x5de270;
//   only a malformed list throws there), then
//   CheckFailedFormatted("false", 2010, "Message type requires existing
//   protocol %i", id). Then CheckFailed("MsgHandler.FilterMessage (msg,
//   vMsgs [i])", 2013) unless the listener's slot 2 (msg, &vMsgs[i])
//   returns AL != 0. Each element access goes through the index check
//   0x60a390 and each id through GetId 0x6021a0, as often as the original
//   calls them.
// - CheckFailed("MsgHandler.FilterMessageEnd (msg)", 2017) unless the
//   listener's slot 3 (msg) returns AL != 0. EAX = slot 3's result (the
//   one caller ignores it).
// The original's unwinding (FuncInfo 0x68d648) destroys the temporary
// vector (0x609940) while operator= runs, and the id lists (0x457a10)
// while they are read and assigned; ours does the same in __finally
// blocks. The failed checks' strings are freed by protocol::CheckFailed.
//
// Lobby::CLobbyProtocol::HandleBlockMessages (0x006079d0; was
// Lobby_sub_6079d0): (key lpFrom, const CLMMessageBlock* msg,
// WCValOrderedVector<CLMGeneric>* vMsgs, bool haveMessages, bool
// updatePlayer, unsigned int* i, bool deliver) ret 1Ch.
// - Unless haveMessages: vMsgs = msg->GetMessages() (into a temporary;
//   unless it is vMsgs itself: resize(0) 0x60b1c0, copy 0x60a350; the
//   temporary destroyed: vtable 0x65d504, ~WCBareVectorBase 0x60a590).
// - iMsgId = msg->FirstMessageId() 0x601d70 (0: the block is unguaranteed).
// - For *i = 0 while *i < vMsgs length (unsigned, re-read), by the id
//   (GetId 0x6021a0) of vMsgs[*i] (index check 0x60a390 per access):
//   1 (CLMMinMissingAcknowledge): OnMinMissingAcknowledge(key, msg) and the
//     message's dword (GetDwordPayload 0x6038f0) is kept for the end;
//   0 (CLMAcknowledgeMessages): AcknowledgeMessageIds(key, msg) 0x609420;
//   3 (CLMCloseConnection), only when delivering: OnCloseConnection(key, msg);
//   254 (CLMAdjustConnectionTimeout), only when delivering: the listener's
//     slot 6 (key, ReadMessageDword(msg) 0x5e9b60);
//   255 (CLMOpenConnection): CheckFailed("iMsgId != iMsgIdUnguaranteed",
//     1910) for iMsgId 0, CheckFailedFormatted("iMsgId == 1", 1911, "PROT:
//     OpenConnection can only be delivered in message with id 1, got id
//     %i", iMsgId) for others than 1; then OnOpenConnection(key, msg,
//     deliver) 0x609600 (deliver passed as the whole dword);
//   any other id, only when delivering: the listener's slot 4 (Dispatch:
//     the block, the message; the handler takes the sender's key from the
//     block's +0x14); this access is the inlined checked index
//     (watcom::CheckedIndex with bare_resize 0x60a1d0; never out of range
//     inside the loop).
// - Then, if updatePlayer and the player is known (HasPlayer): with
//   iMsgId != 0 its protocol's TakeInSequence(iMsgId) 0x605a40, and after
//   an id 1 message its AcknowledgeUpTo(the kept dword) 0x605d90 (each
//   through GetPlayer).
// EAX: whatever the last call left; the one caller ignores it (ours 0).
// The original's unwinding (FuncInfo 0x68d580) destroys the temporary
// vector (0x609940) while it is copied; ours does the same.
//
// Lobby::CLobbyProtocol::ReceiveData (0x006075b0; was Lobby_sub_6075b0):
// (Lobby::CAddress* lpFrom, const void* data, size) ret 0Ch; called by the
// lobby client's helper thread for each datagram (0x5c4633).
// - Locals: a WCValOrderedVector<CLMGeneric> vMsgs (the inlined (10, 5)
//   constructor: operator new(200), vtables 0x65d5e0 / 0x65d518), the
//   received block CLMMessageBlock(lpFrom, data, size) 0x601400, a block
//   for the held-back ones CLMMessageBlock(0, 0) 0x601370, the message index
//   i = 0 and a flag "the protocol took the block" = 0.
// - A loop, run again while its catch(CReparseError*) asks for it; its try
//   block: FilterReceivedBlock(lpFrom, &block, &vMsgs); onlyAcks =
//   MessagesHaveOnlyIds0And1(&vMsgs) 0x608080; takeSequence = the player is
//   unknown and not onlyAcks. A known player: deliver =
//   GetPlayer->ReceiveBlock(&block, onlyAcks) 0x605970, the flag set; while
//   GetPlayer->TakeNextBlock(&held) 0x605840: HandleBlockMessages(lpFrom,
//   &held, &vMsgs, false, false, &i, true); then i = 0 and the flag
//   cleared. An unknown one: deliver = 1. Then HandleBlockMessages(lpFrom,
//   &block, &vMsgs, true, takeSequence, &i, deliver).
// - catch (CDataError*): DebugLog("Got an data error from %s. Message
//   parsed to %u", dynamic_cast<CSocketAddress*>(lpFrom)->GetText(true)
//   0x5ecee0 (the empty text 0x6553a0 for a null buffer), i), the string
//   destroyed (the inlined ~string: erase, _Tidy); for a known player
//   DebugLog("%i", its GetState() 0x606570), and unless its state is 1 its
//   SetClosed() 0x604780. The exception deleted (slot 0 with 1).
// - catch (CSyncError*): a known player: unless the flag is set or it is
//   idle (0x606550), HoldBackMessagesFrom(&block, i) 0x605600; otherwise,
//   unless its state is 1, SetClosed(). The exception deleted.
// - catch (CReparseError*): the exception deleted, the loop runs again.
// - At the end the two blocks (~CLMMessageBlock 0x6014b0) and vMsgs (the
//   inlined ~WCBareVectorBase: vtable 0x65d5e0, each `filled` element's
//   slot 0 with 0, operator delete) are destroyed. EAX: operator delete's
//   or the block pointer; the caller ignores it (ours 0).
// Every player access calls HasPlayer 0x608ee0 / GetPlayer 0x609010 again,
// as the original does. Uninitialized stack data (the 2026-12-04 rule):
// the original stores onlyAcks, takeSequence and deliver as bytes and
// passes them as dwords whose upper three bytes are leftovers of its frame;
// ours passes them zero-extended. Every receiver reads the low byte only
// (ReceiveBlock's flag, HandleBlockMessages' updatePlayer and deliver, and
// deliver on through OnOpenConnection, ReceivedOpenConnection and Answer).
// Exceptions of other types pass; the original's unwinding (FuncInfo
// 0x68d4d0) then destroys the blocks (0x6014b0) and vMsgs (0x609940), as
// ours does in __finally blocks. A null exception pointer is not deleted.

#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "game/net/protocol.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/net/socket_address.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/dynamic_cast.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
namespace rtti {
struct TypeDescriptor;
}  // namespace rtti
}  // namespace s3re::msvc6
namespace s3re::game {
void* __fastcall Lobby_MessageVector_Assign_60a2f0(s3re::watcom::VectorBase* self, void*,
                                                           const s3re::watcom::VectorBase* other);  // game/net/protocol_lists.cpp
std::uint32_t __fastcall Lobby_MessageVector_Resize_60b1c0(s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t x);  // game/net/protocol_players.cpp
void* __fastcall Lobby_MessageVector_CopyContents_60a350(
    s3re::watcom::VectorBase* self, void*, const s3re::watcom::VectorBase* other);  // game/net/protocol_lists.cpp
void __fastcall Lobby_CLobbyProtocol_AcknowledgeMessageIds(
    lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key, s3re::game::framework::CLMGeneric* message);  // game/net/protocol_lifetime.cpp
std::uint32_t __fastcall Lobby_ReadMessageDword(s3re::game::framework::CLMGeneric* self, void*);  // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_MessagesHaveOnlyIds0And1(
    void*, void*, s3re::game::lobby_protocol::MessageVector* messages);  // game/net/protocol_player_state.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyMessageVector_IndexCheck(::s3re::watcom::VectorBase* self, void*,
                                                       std::int32_t index);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_609940(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/vectors_protocol.cpp
std::uint32_t __fastcall ElementVectorDestructor_60a630(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/vectors_protocol.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_609f50(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_values.cpp
std::uint32_t __fastcall DwordVector_AssignFull_5de1a0(::s3re::watcom::VectorBase* self, void*,
                                                       const s3re::watcom::VectorBase* other);  // watcom/lobby_vector_members.cpp
std::uint32_t __fastcall VectorDestructor_457a10(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/vectors_values.cpp
std::uint32_t __fastcall VectorDestructor_5de2d0(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/vectors_values.cpp
std::uint32_t __fastcall VectorDestructor_5de270(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/vectors_values.cpp
std::uint32_t __fastcall ElementVectorDestructor_60a590(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/vectors_protocol.cpp
std::uint32_t __fastcall LobbyMessageVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t n);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;
using lobby_protocol::IdVector;
using lobby_protocol::MessageVector;

using lobby_protocol::LobbyProtocol;

constexpr std::uintptr_t kHasPlayer = 0x00608ee0;          // CLobbyProtocol::HasPlayer(key) -> AL
constexpr std::uintptr_t kGetPlayer = 0x00609010;          // CLobbyProtocol::GetPlayer(key) -> CPlayerProtocol*
constexpr std::uintptr_t kIsClosedOrIdle = 0x00604980;     // CPlayerProtocol::IsClosedOrIdle() -> AL
constexpr std::uintptr_t kMessagesAssign = 0x0060a2f0;     // WCValOrderedVector<CLMGeneric>::operator=
constexpr std::uintptr_t kMessagesBareDestroy = 0x0060a630;  // ~WCBareVectorBase<CLMGeneric>
constexpr std::uintptr_t kMessagesUnwind = 0x00609940;     // ~WCValOrderedVector<CLMGeneric> (unwinding)
constexpr std::uintptr_t kIndexCheck = 0x0060a390;         // WCValOrderedVector<CLMGeneric>::IndexCheck(i)
constexpr std::uintptr_t kIdsAssign = 0x005de1a0;          // DwordVector_AssignFull
constexpr std::uintptr_t kIdsBareDestroy = 0x005de2d0;     // ~WCBareVectorBase<unsigned int>
constexpr std::uintptr_t kIdsSortedDestroy = 0x005de270;   // ~WCBareVectorBase<unsigned int> (sorted base)
constexpr std::uintptr_t kIdsUnwind = 0x00457a10;          // ~WCValSortedVector<unsigned int> (unwinding)
constexpr std::uintptr_t kMessagesResize = 0x0060b1c0;     // WCValOrderedVector<CLMGeneric>::resize(n)
constexpr std::uintptr_t kMessagesCopy = 0x0060a350;       // copy the contents of another vector
constexpr std::uintptr_t kMessagesBareResize = 0x0060a1d0; // bare_resize(n)
constexpr std::uintptr_t kOrderedBareDestroy = 0x0060a590; // ~WCBareVectorBase<CLMGeneric> (ordered base)
constexpr std::uintptr_t kReceiveMinMissing = 0x006095b0;  // CLobbyProtocol::OnMinMissingAcknowledge(key, msg)
constexpr std::uintptr_t kAcknowledgeIds = 0x00609420;     // CLobbyProtocol::AcknowledgeMessageIds(key, msg)
constexpr std::uintptr_t kReceiveClose = 0x006095e0;       // CLobbyProtocol::OnCloseConnection(key, msg)
constexpr std::uintptr_t kOnOpenConnection = 0x00609600;   // CLobbyProtocol::OnOpenConnection(key, msg, accept)
constexpr std::uintptr_t kTakeInSequence = 0x00605a40;     // CPlayerProtocol::TakeInSequence(id)
constexpr std::uintptr_t kAcknowledgeUpTo = 0x00605d90;    // CPlayerProtocol::AcknowledgeUpTo(id)

// The listener's (Lobby::CLMMessageHandler) slots.
constexpr std::uint32_t kSlotFilterBegin = 1;  // FilterMessageBegin(msg)
constexpr std::uint32_t kSlotFilter = 2;       // FilterMessage(msg, const CLMGeneric*)
constexpr std::uint32_t kSlotFilterEnd = 3;    // FilterMessageEnd(msg)

// Message ids (the first header byte).
constexpr std::uint8_t kIdAcknowledge = 0;        // CLMAcknowledgeMessages
constexpr std::uint8_t kIdMinMissing = 1;         // CLMMinMissingAcknowledge
constexpr std::uint8_t kIdCloseConnection = 3;    // CLMCloseConnection
constexpr std::uint8_t kIdAdjustTimeout = 254;    // CLMAdjustConnectionTimeout
constexpr std::uint8_t kIdOpenConnection = 255;   // CLMOpenConnection
constexpr std::uint32_t kGuaranteedFirstId = 1;   // the message id an open connection must come with

constexpr std::uint32_t kIdListCapacity = 10;
constexpr std::uint32_t kIdListGrow = 5;

constexpr std::int32_t kLineNotClosed = 1979;
constexpr std::int32_t kLineFilterBegin = 1983;
constexpr std::int32_t kLineNeedsProtocol = 2010;
constexpr std::int32_t kLineFilter = 2013;
constexpr std::int32_t kLineFilterEnd = 2017;
constexpr std::int32_t kLineGuaranteed = 1910;
constexpr std::int32_t kLineFirstIdIs1 = 1911;

using Fn1 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Fn2 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);

bool Low(std::uint32_t al) {
    return static_cast<std::uint8_t>(al) != 0;
}

bool HasPlayer(lobby_protocol::LobbyProtocol* self, lobby::SocketAddress* key) {
    return Low(self->HasPlayer(key));
}

lobby_protocol::PlayerProtocol* GetPlayer(lobby_protocol::LobbyProtocol* self, lobby::SocketAddress* key) {
    return self->GetPlayer(key);
}

// &vMsgs[i]: the index check, then the element (the block re-read).
framework::CLMGeneric* MessageAt(MessageVector* messages, std::uint32_t i) {
    const std::uint32_t index = S3RE_CALL(kIndexCheck, watcom::LobbyMessageVector_IndexCheck)(
        messages->Plain(), nullptr, i);
    return &(*messages)[index];
}

std::uint8_t IdAt(MessageVector* messages, std::uint32_t i) {
    return static_cast<std::uint8_t>((MessageAt(messages, i))->GetId());
}

// vMsgs = msg->GetMessages(), through a temporary vector.
void TakeMessages(framework::CLMMessageBlock* msg, MessageVector* messages) {
    msvc6::ObjectBytes<MessageVector> temporary;
    const auto* result =
        msg->GetMessages(temporary->Plain());
    S3RE_TRY {
        S3RE_CALL(kMessagesAssign, Lobby_MessageVector_Assign_60a2f0)(messages->Plain(), nullptr, result);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            S3RE_CALL(kMessagesUnwind, watcom::ElementVectorDestructor_609940)(
                temporary->Plain(), nullptr);
        }
    } S3RE_END;
    S3RE_CALL(kMessagesBareDestroy, watcom::ElementVectorDestructor_60a630)(
        temporary->Plain(), nullptr);
}

// 0x608627..0x6086b3: an acknowledgement's id list, read and dropped.
void ReadIdList(framework::CLMGeneric* message) {
    msvc6::ObjectBytes<IdVector> ids;
    ::new (ids.get()) IdVector(kIdListCapacity, kIdListGrow);
    S3RE_TRY {
        msvc6::ObjectBytes<IdVector> read;
        const VectorBase* const result = message->ReadDwordList(read->Plain());
        S3RE_TRY {
            S3RE_CALL(kIdsAssign, watcom::DwordVector_AssignFull_5de1a0)(
                ids->Plain(), nullptr, result);
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                S3RE_CALL(kIdsUnwind, watcom::VectorDestructor_457a10)(
                    read->Plain(), nullptr);
            }
        } S3RE_END;
        S3RE_CALL(kIdsBareDestroy, watcom::VectorDestructor_5de2d0)(read->Plain(), nullptr);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            S3RE_CALL(kIdsUnwind, watcom::VectorDestructor_457a10)(ids->Plain(), nullptr);
        }
    } S3RE_END;
    S3RE_CALL(kIdsSortedDestroy, watcom::VectorDestructor_5de270)(ids->Plain(), nullptr);
}

}  // namespace

using FilterReceivedBlockFn = std::uint32_t(__fastcall*)(lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key, void* msg,
                                                         MessageVector* messages);

// Purpose: Checks a block of messages a lobby player sent before it is
// processed: the player's connection must be open, the message handler must
// accept the block and each message, and a player without a protocol may
// not send acknowledgements or a close; the block's messages are stored in
// `messages`.
void __fastcall Lobby_CLobbyProtocol_FilterReceivedBlock(lobby_protocol::LobbyProtocol* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key,
                                                                  framework::CLMMessageBlock* msg, s3re::game::lobby_protocol::MessageVector* messages) {
    const auto* const p = self;
    if (HasPlayer(self, key) &&
        Low(GetPlayer(self, key)->IsClosedOrIdle())) {
        protocol::CheckFailed(texts::kProtocolNotClosed, kLineNotClosed);
    }
    if (!Low(p->listener->FilterMessageBegin(msg))) {
        protocol::CheckFailed(texts::kFilterMessageBegin, kLineFilterBegin);
    }
    TakeMessages(msg, messages);
    for (std::uint32_t i = 0; i < messages->length; ++i) {
        if (!HasPlayer(self, key)) {
            // 0x6085c9..0x608882: ids 0 and 3 need the player's protocol
            // (the id is fetched again for every test, as the original does).
            const bool refused = IdAt(messages, i) == kIdAcknowledge || IdAt(messages, i) == kIdCloseConnection;
            if (refused) {
                if (IdAt(messages, i) == kIdAcknowledge) {
                    ReadIdList(MessageAt(messages, i));
                }
                protocol::CheckFailedFormatted(texts::kFalse, kLineNeedsProtocol, texts::kNeedsExistingProtocol,
                                               IdAt(messages, i));
            }
        }
        if (!Low(p->listener->FilterMessage(msg, MessageAt(messages, i)))) {
            protocol::CheckFailed(texts::kFilterMessage, kLineFilter);
        }
    }
    const std::uint32_t ended = p->listener->FilterMessageEnd(msg);
    if (!Low(ended)) {
        protocol::CheckFailed(texts::kFilterMessageEnd, kLineFilterEnd);
    }
}

S3RE_HOOK(0x006081b0, Lobby_CLobbyProtocol_FilterReceivedBlock,decltype(&Lobby_CLobbyProtocol_FilterReceivedBlock),
          Original_Lobby_CLobbyProtocol_FilterReceivedBlock, Lobby_CLobbyProtocol_FilterReceivedBlock);

namespace {

// 0x607a07..0x607a51: vMsgs = msg->GetMessages().
void CopyMessages(framework::CLMMessageBlock* msg, MessageVector* messages) {
    msvc6::ObjectBytes<MessageVector> temporary;
    auto* const result =
        msg->GetMessages(temporary->Plain());
    S3RE_TRY {
        if (messages->Plain() != result) {
            S3RE_CALL(kMessagesResize, Lobby_MessageVector_Resize_60b1c0)(messages->Plain(), nullptr, 0);
            S3RE_CALL(kMessagesCopy, Lobby_MessageVector_CopyContents_60a350)(messages->Plain(), nullptr, result);
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            S3RE_CALL(kMessagesUnwind, watcom::ElementVectorDestructor_609940)(
                temporary->Plain(), nullptr);
        }
    } S3RE_END;
    S3RE_CALL(kOrderedBareDestroy, watcom::ElementVectorDestructor_60a590)(
        temporary->Plain(), nullptr);
}

// 0x607b88..0x607c03: the dispatch's own checked index of vMsgs[*i].
framework::CLMGeneric* DispatchedMessage(MessageVector* messages, std::uint32_t i) {
    const std::uint32_t index = watcom::CheckedIndex(messages->Plain(), static_cast<std::int32_t>(i), [messages] {
        return S3RE_CALL(kMessagesBareResize, watcom::LobbyMessageVector_BareResize)(
            messages->Plain(), nullptr, 1);
    });
    return &(*messages)[index];
}

}  // namespace

using HandleBlockMessagesFn = std::uint32_t(__fastcall*)(lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key, void* msg,
                                                         MessageVector* messages, std::uint32_t haveMessages,
                                                         std::uint32_t updatePlayer, std::uint32_t* index,
                                                         std::uint32_t deliver);

// Purpose: Hands the messages of a block received from a lobby player to
// the protocol (acknowledgements, close and open requests) or, when
// delivering, to the message handler; afterwards the player's protocol
// learns the block's sequence number and acknowledgement.
void __fastcall Lobby_CLobbyProtocol_HandleBlockMessages(lobby_protocol::LobbyProtocol* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key,
                                                                  s3re::game::framework::CLMMessageBlock* msg, s3re::game::lobby_protocol::MessageVector* messages,
                                                                  std::uint32_t haveMessages,
                                                                  std::uint32_t updatePlayer, std::uint32_t* index,
                                                                  std::uint32_t deliver) {
    const auto* const p = self;
    const bool delivering = Low(deliver);
    bool minMissingSeen = false;
    std::uint32_t minMissing = 0;  // (read only after an id 1 message set it)
    if (!Low(haveMessages)) {
        CopyMessages(msg, messages);
    }
    const std::uint32_t firstId = msg->FirstMessageId();
    for (*index = 0; *index < messages->length; ++*index) {
        switch (IdAt(messages, *index)) {
        case kIdMinMissing:
            self->OnMinMissingAcknowledge(key,
                                          MessageAt(messages, *index));
            minMissing = (MessageAt(messages, *index))->GetDwordPayload();
            minMissingSeen = true;
            break;
        case kIdAcknowledge:
            S3RE_CALL(kAcknowledgeIds, Lobby_CLobbyProtocol_AcknowledgeMessageIds)(
                self, nullptr, key, MessageAt(messages, *index));
            break;
        case kIdCloseConnection:
            if (delivering) {
                self->OnCloseConnection(key, MessageAt(messages, *index));
            }
            break;
        case kIdAdjustTimeout:
            if (delivering) {
                framework::CLMGeneric* const message = MessageAt(messages, *index);
                const std::uint32_t value = message->FirstDword();
                p->listener->AdjustTimeout(key, value);
            }
            break;
        case kIdOpenConnection:
            if (firstId == 0) {
                protocol::CheckFailed(texts::kMsgIdGuaranteed, kLineGuaranteed);
            }
            if (firstId != kGuaranteedFirstId) {
                protocol::CheckFailedFormatted(texts::kMsgIdIs1, kLineFirstIdIs1, texts::kOpenConnectionNeedsId1,
                                               firstId);
            }
            self->OnOpenConnection(key, MessageAt(messages, *index), deliver);
            break;
        default:
            if (delivering) {
                p->listener->Dispatch(msg, DispatchedMessage(messages, *index));
            }
            break;
        }
    }
    if (Low(updatePlayer) && HasPlayer(self, key)) {
        if (firstId != 0) {
            GetPlayer(self, key)->TakeInSequence(firstId);
        }
        if (minMissingSeen) {
            GetPlayer(self, key)->AcknowledgeUpTo(minMissing);
        }
    }
}

S3RE_HOOK(0x006079d0, Lobby_CLobbyProtocol_HandleBlockMessages,decltype(&Lobby_CLobbyProtocol_HandleBlockMessages),
          Original_Lobby_CLobbyProtocol_HandleBlockMessages, Lobby_CLobbyProtocol_HandleBlockMessages);

namespace {

using msvc6::String;

constexpr std::uintptr_t kFilterReceivedBlock = 0x006081b0;  // CLobbyProtocol::FilterReceivedBlock
constexpr std::uintptr_t kHandleBlockMessages = 0x006079d0;  // CLobbyProtocol::HandleBlockMessages
constexpr std::uintptr_t kOnlyIds0And1 = 0x00608080;        // Lobby_MessagesHaveOnlyIds0And1(&vMsgs) -> AL
constexpr std::uintptr_t kReceiveBlock = 0x00605970;        // CPlayerProtocol::ReceiveBlock(block, flag) -> AL
constexpr std::uintptr_t kTakeNextBlock = 0x00605840;       // CPlayerProtocol::TakeNextBlock(out) -> AL
constexpr std::uintptr_t kGetState = 0x00606570;            // CPlayerProtocol::GetState()
constexpr std::uintptr_t kSetClosed = 0x00604780;           // CPlayerProtocol::SetClosed()
constexpr std::uintptr_t kIsIdle = 0x00606550;              // CPlayerProtocol::IsIdle_606550() -> AL
constexpr std::uintptr_t kHoldBackFrom = 0x00605600;        // CPlayerProtocol::HoldBackMessagesFrom(block, index)
constexpr std::uintptr_t kAddressText = 0x005ecee0;         // Lobby::CSocketAddress::GetText(result, withPort)

constexpr std::uint32_t kMessagesCapacity = 10;      // vMsgs' inlined constructor
constexpr std::uint32_t kMessagesGrow = 5;
constexpr std::int32_t kStateOpening = 1;            // CPlayerProtocol::GetState(): still opening, not closed on errors
constexpr std::uint32_t kWithPort = 1;

constexpr char kCDataErrorPointerName[] = ".PAVCDataError@priv@Lobby@@";
constexpr char kCSyncErrorPointerName[] = ".PAVCSyncError@priv@Lobby@@";
constexpr char kCReparseErrorPointerName[] = ".PAVCReparseError@priv@Lobby@@";

enum class CaughtKind { None, DataError, SyncError, Reparse };

struct Caught {
    CaughtKind kind = CaughtKind::None;
    framework::CException* object = nullptr;
};

// The try block's catch clauses, in the original's order (FuncInfo 0x68d4d0).
int CatchProtocolError(msvc6::Thrown record, Caught* caught) {
    struct Clause {
        const msvc6::rtti::TypeDescriptor* descriptor;
        const char* name;
        CaughtKind kind;
    };
    const Clause clauses[] = {
        {type_descriptor::kCDataErrorPointer, kCDataErrorPointerName, CaughtKind::DataError},
        {type_descriptor::kCSyncErrorPointer, kCSyncErrorPointerName, CaughtKind::SyncError},
        {type_descriptor::kCReparseErrorPointer, kCReparseErrorPointerName, CaughtKind::Reparse},
    };
    for (const Clause& clause : clauses) {
        const msvc6::CatchMatch match = msvc6::MatchPointerCatch(record, clause.descriptor, clause.name);
        if (match.matched) {
            caught->kind = clause.kind;
            caught->object = match.object;
            return msvc6::kCaught;
        }
    }
    return msvc6::kNotCaught;
}

// The receive loop's state (the original's frame).
struct ReceiveFrame {
    lobby_protocol::LobbyProtocol* self;
    lobby::SocketAddress* key;
    MessageVector* messages;
    framework::CLMMessageBlock* block;  // the received block
    framework::CLMMessageBlock* held;   // a held-back block taken from the player's protocol
    std::uint32_t index; // the message being handled (HandleBlockMessages' *i)
    bool tookBlock;      // the player's protocol took the block (0x6076bd)
};

std::uint32_t PlayerState(lobby_protocol::LobbyProtocol* self, lobby::SocketAddress* key) {
    return GetPlayer(self, key)->GetState();
}

// 0x607862..0x60788c / 0x6078e9..0x607907: unless the player is still opening (state 1),
// its protocol is closed.
void CloseUnlessOpening(lobby_protocol::LobbyProtocol* self, lobby::SocketAddress* key) {
    if (static_cast<std::int32_t>(PlayerState(self, key)) != kStateOpening) {
        GetPlayer(self, key)->SetClosed();
    }
}

// HandleBlockMessages through its address (the flags zero-extended, see
// the header).
void HandleMessages(ReceiveFrame* f, framework::CLMMessageBlock* block, bool haveMessages, bool updatePlayer,
                    std::uint8_t deliver) {
    f->self->HandleBlockMessages(f->key, block, f->messages, haveMessages ? 1u : 0u, updatePlayer ? 1u : 0u, &f->index,
                                 deliver);
}

// 0x607657..0x607729: the try block.
void ReceiveOnce(ReceiveFrame* f) {
    f->self
        ->FilterReceivedBlock(f->key, f->block, f->messages);
    const auto onlyAcks = static_cast<std::uint8_t>(
        S3RE_CALL(kOnlyIds0And1, Lobby_MessagesHaveOnlyIds0And1)(f->self, nullptr, f->messages));
    const bool takeSequence = !HasPlayer(f->self, f->key) && onlyAcks == 0;
    std::uint8_t deliver = 1;
    if (HasPlayer(f->self, f->key)) {
        deliver = static_cast<std::uint8_t>(
            GetPlayer(f->self, f->key)
                ->ReceiveBlock(f->block, onlyAcks));
        f->tookBlock = true;
        while (Low(GetPlayer(f->self, f->key)
                       ->TakeNextBlock(f->held))) {
            HandleMessages(f, f->held, false, false, 1);
        }
        f->index = 0;
        f->tookBlock = false;
    }
    HandleMessages(f, f->block, true, takeSequence, deliver);
}

// 0x60773a..0x60789e: catch (CDataError*).
void OnDataError(ReceiveFrame* f) {
    lobby::SocketAddress* const address = msvc6::DynamicCast<lobby::SocketAddress>(
        f->key, type_descriptor::kLobbyCAddress,
        type_descriptor::kLobbyCSocketAddress);
    String text;
    const auto* const result = address->GetText(&text, kWithPort);
    const char* const chars = result->ptr != nullptr ? result->ptr : g_stringNullBuffer.get();
    GameDebugLog(texts::kGotDataError, chars, f->index);
    text.Destroy();
    if (HasPlayer(f->self, f->key)) {
        GameDebugLog(texts::kIntFormat, PlayerState(f->self, f->key));
    }
    if (HasPlayer(f->self, f->key)) {
        CloseUnlessOpening(f->self, f->key);
    }
}

// 0x6078a4..0x607919: catch (CSyncError*).
void OnSyncError(ReceiveFrame* f) {
    if (!HasPlayer(f->self, f->key)) {
        return;
    }
    if (!f->tookBlock &&
        !Low(GetPlayer(f->self, f->key)->IsIdle_606550())) {
        GetPlayer(f->self, f->key)
            ->HoldBackMessagesFrom(f->block, f->index);
        return;
    }
    CloseUnlessOpening(f->self, f->key);
}

// One pass of the loop: the try block and its catches; true when a
// CReparseError asks for another pass.
bool ReceivePass(ReceiveFrame* f) {
    Caught caught;
    S3RE_TRY_CATCH {
        ReceiveOnce(f);
    } S3RE_CATCH(CatchProtocolError(S3RE_THROWN, &caught)) {
        switch (caught.kind) {
        case CaughtKind::DataError: OnDataError(f); break;
        case CaughtKind::SyncError: OnSyncError(f); break;
        default: break;
        }
        msvc6::DeleteCaughtException(caught.object);
        return caught.kind == CaughtKind::Reparse;
    } S3RE_CATCH_END
    return false;
}

// 0x60794d..0x6079b0: the two blocks and vMsgs destroyed.
void DestroyLocals(ReceiveFrame* f) {
    f->held->Destroy();
    f->block->Destroy();
    watcom::DestroyInPlace(f->messages);
}

void RunReceive(ReceiveFrame* f) {
    bool completed = false;
    S3RE_TRY {
        while (ReceivePass(f)) {
        }
        completed = true;
    } S3RE_FINALLY {
        if (!completed) {
            // The original's unwinding: the blocks, then vMsgs (0x609940).
            f->held->Destroy();
            f->block->Destroy();
            S3RE_CALL(kMessagesUnwind, watcom::ElementVectorDestructor_609940)(f->messages->Plain(), nullptr);
        }
    } S3RE_END;
    DestroyLocals(f);
}

}  // namespace

using ReceiveDataFn = std::uint32_t(__fastcall*)(lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key, const void* data,
                                                 std::uint32_t size);

// Purpose: Takes a datagram a lobby player sent: the block of messages is
// checked and handed out (held-back blocks first when the player's protocol
// has them); a data error closes the player's protocol, a sync error holds
// the block back or closes it, and a reparse request runs it again.
void __fastcall Lobby_CLobbyProtocol_ReceiveData(lobby_protocol::LobbyProtocol* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key,
                                                          const void* data, std::uint32_t size) {
    msvc6::ObjectBytes<MessageVector> messages;
    ::new (messages.get()) MessageVector(kMessagesCapacity, kMessagesGrow);
    msvc6::ObjectBytes<framework::CLMMessageBlock> block;
    msvc6::ObjectBytes<framework::CLMMessageBlock> held;
    ReceiveFrame frame{self, key, messages.get(), block.get(), held.get(), 0, false};
    S3RE_TRY {
        block->ConstructFromBytes(key, data, size);
        S3RE_TRY {
            held->Construct(0, 0);
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                block->Destroy();
            }
        } S3RE_END;
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            S3RE_CALL(kMessagesUnwind, watcom::ElementVectorDestructor_609940)(messages->Plain(), nullptr);
        }
    } S3RE_END;
    RunReceive(&frame);
}

S3RE_HOOK(0x006075b0, Lobby_CLobbyProtocol_ReceiveData,decltype(&Lobby_CLobbyProtocol_ReceiveData), Original_Lobby_CLobbyProtocol_ReceiveData,
          Lobby_CLobbyProtocol_ReceiveData);

}  // namespace s3re::game

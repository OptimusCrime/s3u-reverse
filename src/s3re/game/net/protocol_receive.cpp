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

#include "game/call.h"
#include "game/net/protocol.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "game/debug_log.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
namespace rtti {
struct TypeDescriptor;
}  // namespace rtti
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const rtti::TypeDescriptor* srcType,
                               const rtti::TypeDescriptor* targetType,
                               std::int32_t isReference);  // msvc6/crt_rtti.cpp
}  // namespace s3re::msvc6
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
std::uint32_t __fastcall Lobby_CLobbyProtocol_HasPlayer(void* self, void*,
                                                        std::uint32_t key);  // game/net/protocol_index.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_GetPlayer(void* self, void*,
                                                        std::uint32_t key);  // game/net/protocol_index.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_GetId(void* self, void*);          // game/net/protocol_messages.cpp
::s3re::watcom::VectorBase* __fastcall Lobby_CLMMessageBlock_GetMessages(
    void* self, void*, ::s3re::watcom::VectorBase* result);  // game/net/protocol_block_messages.cpp
std::uint32_t __fastcall Lobby_MessageVector_Assign_60a2f0(void* self, void*,
                                                           std::uint32_t other);  // game/net/protocol_lists.cpp
::s3re::watcom::VectorBase* __fastcall Lobby_CLMGeneric_ReadDwordList(
    void* self, void*, ::s3re::watcom::VectorBase* result);  // game/net/lobby_read_dword_list.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_IsClosedOrIdle(void* self, void*);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_MessageVector_Resize_60b1c0(void* self, void*,
                                                           std::uint32_t x);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_MessageVector_CopyContents_60a350(
    void* self, void*, std::uint32_t other);  // game/net/protocol_lists.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_FirstMessageId(void* self,
                                                              void*);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_OnMinMissingAcknowledge(
    void* self, void*, std::uint32_t index, std::uint32_t message);            // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_GetDwordPayload(void* self, void*);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_AcknowledgeMessageIds(
    void* self, void* edx, std::uint32_t key, std::uint32_t message);  // game/net/protocol_lifetime.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_OnCloseConnection(void* self, void*, std::uint32_t index,
                                                                std::uint32_t);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_ReadMessageDword(void* self, void*);  // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_OnOpenConnection(
    void* self, void*, std::uint32_t key, void* message,
    std::uint32_t accept);  // game/net/protocol_open_connection.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_TakeInSequence(
    void* selfPtr, void*, std::uint32_t msgid);  // game/net/protocol_take_in_sequence.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_AcknowledgeUpTo(
    void* self, void*, std::uint32_t value);                                  // game/net/protocol_index.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_GetState(void* self, void*);   // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_SetClosed(void* self, void*);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_MessagesHaveOnlyIds0And1(
    void*, void*, std::uint32_t messages);  // game/net/protocol_player_state.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_ReceiveBlock(
    void* self, void*, std::uint32_t block, std::uint32_t flag);  // game/net/protocol_player_state.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_TakeNextBlock(
    void* self, void*, std::uint32_t out);  // game/net/protocol_player_state.cpp
::s3re::msvc6::String* __fastcall Lobby_CSocketAddress_GetText(
    void* self, void*, ::s3re::msvc6::String* result, std::uint32_t withPort);  // game/net/lobby_address_text.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_IsIdle_606550(void* self, void*);  // game/net/protocol_players.cpp
void __fastcall Lobby_CPlayerProtocol_HoldBackMessagesFrom(
    void* self, void*, void* block, std::uint32_t index);                   // game/net/protocol_block_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Destroy(void* self, void*);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Construct(void* self, void*, std::uint32_t key,
                                                         std::uint32_t messageId);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_ConstructFromBytes(void* self, void* edx, std::uint32_t key,
                                                                  const void* p,
                                                                  std::uint32_t n);  // game/net/protocol_messages.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyMessageVector_IndexCheck(::s3re::watcom::VectorBase* self, void*,
                                                       std::int32_t index);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_609940(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_60a630(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_609f50(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall DwordVector_AssignFull_5de1a0(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t other);  // watcom/lobby_vector_members.cpp
std::uint32_t __fastcall VectorDestructor_457a10(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_5de2d0(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_5de270(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_60a590(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall LobbyMessageVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t n);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

#pragma pack(push, 1)
// Lobby::CLobbyProtocol: the field these members use.
struct LobbyProtocolReceive {
    std::uint8_t unk00[0x3c];
    std::uint32_t listener;  // +0x3c the message handler (Lobby::CLMMessageHandler)
};
#pragma pack(pop)
static_assert(offsetof(LobbyProtocolReceive, listener) == 0x3c);

constexpr std::uint32_t kGenericBytes = 20;  // sizeof (Lobby::CLMGeneric)

constexpr std::uintptr_t kHasPlayer = 0x00608ee0;          // CLobbyProtocol::HasPlayer(key) -> AL
constexpr std::uintptr_t kGetPlayer = 0x00609010;          // CLobbyProtocol::GetPlayer(key) -> CPlayerProtocol*
constexpr std::uintptr_t kIsClosedOrIdle = 0x00604980;     // CPlayerProtocol::IsClosedOrIdle() -> AL
constexpr std::uintptr_t kGetMessages = 0x00601810;        // CLMMessageBlock::GetMessages(result)
constexpr std::uintptr_t kMessagesAssign = 0x0060a2f0;     // WCValOrderedVector<CLMGeneric>::operator=
constexpr std::uintptr_t kMessagesBareDestroy = 0x0060a630;  // ~WCBareVectorBase<CLMGeneric>
constexpr std::uintptr_t kMessagesUnwind = 0x00609940;     // ~WCValOrderedVector<CLMGeneric> (unwinding)
constexpr std::uintptr_t kIndexCheck = 0x0060a390;         // WCValOrderedVector<CLMGeneric>::IndexCheck(i)
constexpr std::uintptr_t kGetId = 0x006021a0;              // CLMGeneric::GetId() -> AL
constexpr std::uintptr_t kReadDwordList = 0x00603580;      // CLMGeneric::ReadDwordList(result)
constexpr std::uintptr_t kIdsConstruct = 0x00609f50;       // WCSortedVectorBase<unsigned int>(capacity, grow)
constexpr std::uintptr_t kIdsAssign = 0x005de1a0;          // DwordVector_AssignFull
constexpr std::uintptr_t kIdsBareDestroy = 0x005de2d0;     // ~WCBareVectorBase<unsigned int>
constexpr std::uintptr_t kIdsSortedDestroy = 0x005de270;   // ~WCBareVectorBase<unsigned int> (sorted base)
constexpr std::uintptr_t kIdsUnwind = 0x00457a10;          // ~WCValSortedVector<unsigned int> (unwinding)
constexpr std::uintptr_t kMessagesResize = 0x0060b1c0;     // WCValOrderedVector<CLMGeneric>::resize(n)
constexpr std::uintptr_t kMessagesCopy = 0x0060a350;       // copy the contents of another vector
constexpr std::uintptr_t kMessagesBareResize = 0x0060a1d0; // bare_resize(n)
constexpr std::uintptr_t kOrderedBareDestroy = 0x0060a590; // ~WCBareVectorBase<CLMGeneric> (ordered base)
constexpr std::uintptr_t kFirstMessageId = 0x00601d70;     // CLMMessageBlock::FirstMessageId()
constexpr std::uintptr_t kReceiveMinMissing = 0x006095b0;  // CLobbyProtocol::OnMinMissingAcknowledge(key, msg)
constexpr std::uintptr_t kGetDwordPayload = 0x006038f0;    // CLMGeneric::GetDwordPayload()
constexpr std::uintptr_t kAcknowledgeIds = 0x00609420;     // CLobbyProtocol::AcknowledgeMessageIds(key, msg)
constexpr std::uintptr_t kReceiveClose = 0x006095e0;       // CLobbyProtocol::OnCloseConnection(key, msg)
constexpr std::uintptr_t kReadMessageDword = 0x005e9b60;   // Lobby::ReadMessageDword (ECX = the message)
constexpr std::uintptr_t kOnOpenConnection = 0x00609600;   // CLobbyProtocol::OnOpenConnection(key, msg, accept)
constexpr std::uintptr_t kTakeInSequence = 0x00605a40;     // CPlayerProtocol::TakeInSequence(id)
constexpr std::uintptr_t kAcknowledgeUpTo = 0x00605d90;    // CPlayerProtocol::AcknowledgeUpTo(id)

// The listener's (Lobby::CLMMessageHandler) slots.
constexpr std::uint32_t kSlotFilterBegin = 1;  // FilterMessageBegin(msg)
constexpr std::uint32_t kSlotFilter = 2;       // FilterMessage(msg, const CLMGeneric*)
constexpr std::uint32_t kSlotFilterEnd = 3;    // FilterMessageEnd(msg)
constexpr std::uint32_t kSlotDispatch = 4;     // Dispatch(const CLMMessageBlock*, const CLMGeneric*)
constexpr std::uint32_t kSlotTimeout = 6;      // the connection timeout a player asks for (key, value)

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

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

void* Ptr(std::uint32_t p) {
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(p));
}

bool Low(std::uint32_t al) {
    return static_cast<std::uint8_t>(al) != 0;
}

bool HasPlayer(void* self, std::uint32_t key) {
    return Low(S3RE_CALL(kHasPlayer, Lobby_CLobbyProtocol_HasPlayer)(self, nullptr, key));
}

void* GetPlayer(void* self, std::uint32_t key) {
    return Ptr(S3RE_CALL(kGetPlayer, Lobby_CLobbyProtocol_GetPlayer)(self, nullptr, key));
}

// &vMsgs[i]: the index check, then the element (the block re-read).
void* MessageAt(VectorBase* messages, std::uint32_t i) {
    const std::uint32_t index = S3RE_CALL(kIndexCheck, watcom::LobbyMessageVector_IndexCheck)(
        reinterpret_cast<watcom::VectorBase*>(messages), nullptr, i);
    return Ptr(messages->data + index * kGenericBytes);
}

std::uint8_t IdAt(VectorBase* messages, std::uint32_t i) {
    return static_cast<std::uint8_t>(S3RE_CALL(kGetId, Lobby_CLMGeneric_GetId)(MessageAt(messages, i), nullptr));
}

// The listener's slot `slot` (the listener re-read from +0x3c per call).
const std::uint32_t* ListenerSlots(const LobbyProtocolReceive* p) {
    return static_cast<const std::uint32_t*>(Ptr(*static_cast<const std::uint32_t*>(Ptr(p->listener))));
}

std::uint32_t CallListener1(const LobbyProtocolReceive* p, std::uint32_t slot, std::uint32_t a) {
    return reinterpret_cast<Fn1>(ListenerSlots(p)[slot])(Ptr(p->listener), nullptr, a);
}

std::uint32_t CallListener2(const LobbyProtocolReceive* p, std::uint32_t slot, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Fn2>(ListenerSlots(p)[slot])(Ptr(p->listener), nullptr, a, b);
}

// vMsgs = msg->GetMessages(), through a temporary vector.
void TakeMessages(void* msg, VectorBase* messages) {
    VectorBase temporary;
    const auto* result =
        static_cast<VectorBase*>(Ptr(Word(S3RE_CALL(kGetMessages, Lobby_CLMMessageBlock_GetMessages)(
            msg, nullptr, reinterpret_cast<watcom::VectorBase*>(&temporary)))));
    __try {
        S3RE_CALL(kMessagesAssign, Lobby_MessageVector_Assign_60a2f0)(messages, nullptr, Word(result));
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kMessagesUnwind, watcom::ElementVectorDestructor_609940)(
                reinterpret_cast<watcom::VectorBase*>(&temporary), nullptr);
        }
    }
    temporary.vtable = vtables::kWCValOrderedVector_CLMGeneric;
    S3RE_CALL(kMessagesBareDestroy, watcom::ElementVectorDestructor_60a630)(
        reinterpret_cast<watcom::VectorBase*>(&temporary), nullptr);
}

// 0x608627..0x6086b3: an acknowledgement's id list, read and dropped.
void ReadIdList(void* message) {
    VectorBase ids;
    S3RE_CALL(kIdsConstruct, watcom::VectorConstructor_609f50)(reinterpret_cast<watcom::VectorBase*>(&ids),
                                                               nullptr, kIdListCapacity, kIdListGrow);
    ids.vtable = vtables::kWCValSortedVector_uint;
    __try {
        VectorBase read;
        const std::uint32_t result = Word(S3RE_CALL(kReadDwordList, Lobby_CLMGeneric_ReadDwordList)(
            message, nullptr, reinterpret_cast<watcom::VectorBase*>(&read)));
        __try {
            S3RE_CALL(kIdsAssign, watcom::DwordVector_AssignFull_5de1a0)(
                reinterpret_cast<watcom::VectorBase*>(&ids), nullptr, result);
        } __finally {
            if (AbnormalTermination()) {
                S3RE_CALL(kIdsUnwind, watcom::VectorDestructor_457a10)(
                    reinterpret_cast<watcom::VectorBase*>(&read), nullptr);
            }
        }
        read.vtable = vtables::kWCValSortedVector_uint;
        S3RE_CALL(kIdsBareDestroy, watcom::VectorDestructor_5de2d0)(reinterpret_cast<watcom::VectorBase*>(&read),
                                                                    nullptr);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kIdsUnwind, watcom::VectorDestructor_457a10)(reinterpret_cast<watcom::VectorBase*>(&ids),
                                                                   nullptr);
        }
    }
    ids.vtable = vtables::kWCSortedVectorBase_uint;
    S3RE_CALL(kIdsSortedDestroy, watcom::VectorDestructor_5de270)(reinterpret_cast<watcom::VectorBase*>(&ids),
                                                                  nullptr);
}

}  // namespace

using FilterReceivedBlockFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t key, void* msg,
                                                         VectorBase* messages);

// Purpose: Checks a block of messages a lobby player sent before it is
// processed: the player's connection must be open, the message handler must
// accept the block and each message, and a player without a protocol may
// not send acknowledgements or a close; the block's messages are stored in
// `messages`.
std::uint32_t __fastcall Lobby_CLobbyProtocol_FilterReceivedBlock(void* self, void* /*edx*/, std::uint32_t key,
                                                                  void* msg, VectorBase* messages) {
    const auto* const p = static_cast<const LobbyProtocolReceive*>(self);
    if (HasPlayer(self, key) &&
        Low(S3RE_CALL(kIsClosedOrIdle, Lobby_CPlayerProtocol_IsClosedOrIdle)(GetPlayer(self, key), nullptr))) {
        protocol::CheckFailed(texts::kProtocolNotClosed, kLineNotClosed);
    }
    if (!Low(CallListener1(p, kSlotFilterBegin, Word(msg)))) {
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
        if (!Low(CallListener2(p, kSlotFilter, Word(msg), Word(MessageAt(messages, i))))) {
            protocol::CheckFailed(texts::kFilterMessage, kLineFilter);
        }
    }
    const std::uint32_t ended = CallListener1(p, kSlotFilterEnd, Word(msg));
    if (!Low(ended)) {
        protocol::CheckFailed(texts::kFilterMessageEnd, kLineFilterEnd);
    }
    return ended;
}

S3RE_HOOK(0x006081b0, Lobby_CLobbyProtocol_FilterReceivedBlock, FilterReceivedBlockFn,
          Original_Lobby_CLobbyProtocol_FilterReceivedBlock, Lobby_CLobbyProtocol_FilterReceivedBlock);

namespace {

// 0x607a07..0x607a51: vMsgs = msg->GetMessages().
void CopyMessages(void* msg, VectorBase* messages) {
    VectorBase temporary;
    auto* const result =
        static_cast<VectorBase*>(Ptr(Word(S3RE_CALL(kGetMessages, Lobby_CLMMessageBlock_GetMessages)(
            msg, nullptr, reinterpret_cast<watcom::VectorBase*>(&temporary)))));
    __try {
        if (messages != result) {
            S3RE_CALL(kMessagesResize, Lobby_MessageVector_Resize_60b1c0)(messages, nullptr, 0);
            S3RE_CALL(kMessagesCopy, Lobby_MessageVector_CopyContents_60a350)(messages, nullptr, Word(result));
        }
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kMessagesUnwind, watcom::ElementVectorDestructor_609940)(
                reinterpret_cast<watcom::VectorBase*>(&temporary), nullptr);
        }
    }
    temporary.vtable = vtables::kWCOrderedVectorBase_CLMGeneric;
    S3RE_CALL(kOrderedBareDestroy, watcom::ElementVectorDestructor_60a590)(
        reinterpret_cast<watcom::VectorBase*>(&temporary), nullptr);
}

// 0x607b88..0x607c03: the dispatch's own checked index of vMsgs[*i].
void* DispatchedMessage(VectorBase* messages, std::uint32_t i) {
    const std::uint32_t index = watcom::CheckedIndex(messages, static_cast<std::int32_t>(i), [messages] {
        return S3RE_CALL(kMessagesBareResize, watcom::LobbyMessageVector_BareResize)(
            reinterpret_cast<watcom::VectorBase*>(messages), nullptr, 1);
    });
    return Ptr(messages->data + index * kGenericBytes);
}

}  // namespace

using HandleBlockMessagesFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t key, void* msg,
                                                         VectorBase* messages, std::uint32_t haveMessages,
                                                         std::uint32_t updatePlayer, std::uint32_t* index,
                                                         std::uint32_t deliver);

// Purpose: Hands the messages of a block received from a lobby player to
// the protocol (acknowledgements, close and open requests) or, when
// delivering, to the message handler; afterwards the player's protocol
// learns the block's sequence number and acknowledgement.
std::uint32_t __fastcall Lobby_CLobbyProtocol_HandleBlockMessages(void* self, void* /*edx*/, std::uint32_t key,
                                                                  void* msg, VectorBase* messages,
                                                                  std::uint32_t haveMessages,
                                                                  std::uint32_t updatePlayer, std::uint32_t* index,
                                                                  std::uint32_t deliver) {
    const auto* const p = static_cast<const LobbyProtocolReceive*>(self);
    const bool delivering = Low(deliver);
    bool minMissingSeen = false;
    std::uint32_t minMissing = 0;  // (read only after an id 1 message set it)
    if (!Low(haveMessages)) {
        CopyMessages(msg, messages);
    }
    const std::uint32_t firstId = S3RE_CALL(kFirstMessageId, Lobby_CLMMessageBlock_FirstMessageId)(msg, nullptr);
    for (*index = 0; *index < messages->length; ++*index) {
        switch (IdAt(messages, *index)) {
        case kIdMinMissing:
            S3RE_CALL(kReceiveMinMissing, Lobby_CLobbyProtocol_OnMinMissingAcknowledge)(
                self, nullptr, key, Word(MessageAt(messages, *index)));
            minMissing = S3RE_CALL(kGetDwordPayload, Lobby_CLMGeneric_GetDwordPayload)(MessageAt(messages, *index),
                                                                                       nullptr);
            minMissingSeen = true;
            break;
        case kIdAcknowledge:
            S3RE_CALL(kAcknowledgeIds, Lobby_CLobbyProtocol_AcknowledgeMessageIds)(
                self, nullptr, key, Word(MessageAt(messages, *index)));
            break;
        case kIdCloseConnection:
            if (delivering) {
                S3RE_CALL(kReceiveClose, Lobby_CLobbyProtocol_OnCloseConnection)(
                    self, nullptr, key, Word(MessageAt(messages, *index)));
            }
            break;
        case kIdAdjustTimeout:
            if (delivering) {
                void* const message = MessageAt(messages, *index);
                const std::uint32_t value = S3RE_CALL(kReadMessageDword, Lobby_ReadMessageDword)(message, nullptr);
                CallListener2(p, kSlotTimeout, key, value);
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
            S3RE_CALL(kOnOpenConnection, Lobby_CLobbyProtocol_OnOpenConnection)(
                self, nullptr, key, MessageAt(messages, *index), deliver);
            break;
        default:
            if (delivering) {
                CallListener2(p, kSlotDispatch, Word(msg), Word(DispatchedMessage(messages, *index)));
            }
            break;
        }
    }
    if (Low(updatePlayer) && HasPlayer(self, key)) {
        if (firstId != 0) {
            S3RE_CALL(kTakeInSequence, Lobby_CPlayerProtocol_TakeInSequence)(GetPlayer(self, key), nullptr,
                                                                             firstId);
        }
        if (minMissingSeen) {
            S3RE_CALL(kAcknowledgeUpTo, Lobby_CPlayerProtocol_AcknowledgeUpTo)(GetPlayer(self, key), nullptr,
                                                                               minMissing);
        }
    }
    return 0;
}

S3RE_HOOK(0x006079d0, Lobby_CLobbyProtocol_HandleBlockMessages, HandleBlockMessagesFn,
          Original_Lobby_CLobbyProtocol_HandleBlockMessages, Lobby_CLobbyProtocol_HandleBlockMessages);

namespace {

using msvc6::String;

constexpr std::uintptr_t kFilterReceivedBlock = 0x006081b0;  // CLobbyProtocol::FilterReceivedBlock
constexpr std::uintptr_t kHandleBlockMessages = 0x006079d0;  // CLobbyProtocol::HandleBlockMessages
constexpr std::uintptr_t kBlockConstructData = 0x00601400;  // CLMMessageBlock(key, data, size)
constexpr std::uintptr_t kBlockConstruct = 0x00601370;      // CLMMessageBlock(key, messageId)
constexpr std::uintptr_t kBlockDestroy = 0x006014b0;        // ~CLMMessageBlock
constexpr std::uintptr_t kOnlyIds0And1 = 0x00608080;        // Lobby_MessagesHaveOnlyIds0And1(&vMsgs) -> AL
constexpr std::uintptr_t kReceiveBlock = 0x00605970;        // CPlayerProtocol::ReceiveBlock(block, flag) -> AL
constexpr std::uintptr_t kTakeNextBlock = 0x00605840;       // CPlayerProtocol::TakeNextBlock(out) -> AL
constexpr std::uintptr_t kGetState = 0x00606570;            // CPlayerProtocol::GetState()
constexpr std::uintptr_t kSetClosed = 0x00604780;           // CPlayerProtocol::SetClosed()
constexpr std::uintptr_t kIsIdle = 0x00606550;              // CPlayerProtocol::IsIdle_606550() -> AL
constexpr std::uintptr_t kHoldBackFrom = 0x00605600;        // CPlayerProtocol::HoldBackMessagesFrom(block, index)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;         // __RTDynamicCast
constexpr std::uintptr_t kAddressText = 0x005ecee0;         // Lobby::CSocketAddress::GetText(result, withPort)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;       // std::string::~string

constexpr std::uint32_t kBlockBytes = 0x24;          // sizeof (Lobby::CLMMessageBlock)
constexpr std::uint32_t kMessagesCapacity = 10;      // vMsgs' inlined constructor
constexpr std::uint32_t kMessagesGrow = 5;
constexpr std::int32_t kStateOpening = 1;            // CPlayerProtocol::GetState(): still opening, not closed on errors
constexpr std::uint32_t kWithPort = 1;
constexpr std::uint32_t kDeleteFlag = 1;             // scalar deleting destructor: free the block

constexpr char kCDataErrorPointerName[] = ".PAVCDataError@priv@Lobby@@";
constexpr char kCSyncErrorPointerName[] = ".PAVCSyncError@priv@Lobby@@";
constexpr char kCReparseErrorPointerName[] = ".PAVCReparseError@priv@Lobby@@";

enum class CaughtKind { None, DataError, SyncError, Reparse };

struct Caught {
    CaughtKind kind = CaughtKind::None;
    void* object = nullptr;
};

// The try block's catch clauses, in the original's order (FuncInfo 0x68d4d0).
int CatchProtocolError(const EXCEPTION_RECORD* record, Caught* caught) {
    struct Clause {
        std::uintptr_t descriptor;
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
            return EXCEPTION_EXECUTE_HANDLER;
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

// The receive loop's state (the original's frame).
struct ReceiveFrame {
    void* self;
    std::uint32_t key;
    VectorBase* messages;
    void* block;         // the received block
    void* held;          // a held-back block taken from the player's protocol
    std::uint32_t index; // the message being handled (HandleBlockMessages' *i)
    bool tookBlock;      // the player's protocol took the block (0x6076bd)
};

std::uint32_t PlayerState(void* self, std::uint32_t key) {
    return S3RE_CALL(kGetState, Lobby_CPlayerProtocol_GetState)(GetPlayer(self, key), nullptr);
}

// 0x607862..0x60788c / 0x6078e9..0x607907: unless the player is still opening (state 1),
// its protocol is closed.
void CloseUnlessOpening(void* self, std::uint32_t key) {
    if (static_cast<std::int32_t>(PlayerState(self, key)) != kStateOpening) {
        S3RE_CALL(kSetClosed, Lobby_CPlayerProtocol_SetClosed)(GetPlayer(self, key), nullptr);
    }
}

// HandleBlockMessages through its address (the flags zero-extended, see
// the header).
void HandleMessages(ReceiveFrame* f, void* block, bool haveMessages, bool updatePlayer, std::uint8_t deliver) {
    S3RE_CALL(kHandleBlockMessages, Lobby_CLobbyProtocol_HandleBlockMessages)(
        f->self, nullptr, f->key, block, reinterpret_cast<watcom::VectorBase*>(f->messages),
        haveMessages ? 1u : 0u, updatePlayer ? 1u : 0u, reinterpret_cast<std::uint32_t*>(&f->index), deliver);
}

// 0x607657..0x607729: the try block.
void ReceiveOnce(ReceiveFrame* f) {
    S3RE_CALL(kFilterReceivedBlock, Lobby_CLobbyProtocol_FilterReceivedBlock)(
        f->self, nullptr, f->key, f->block, reinterpret_cast<watcom::VectorBase*>(f->messages));
    const auto onlyAcks = static_cast<std::uint8_t>(
        S3RE_CALL(kOnlyIds0And1, Lobby_MessagesHaveOnlyIds0And1)(f->self, nullptr, Word(f->messages)));
    const bool takeSequence = !HasPlayer(f->self, f->key) && onlyAcks == 0;
    std::uint8_t deliver = 1;
    if (HasPlayer(f->self, f->key)) {
        deliver = static_cast<std::uint8_t>(S3RE_CALL(kReceiveBlock, Lobby_CPlayerProtocol_ReceiveBlock)(
            GetPlayer(f->self, f->key), nullptr, Word(f->block), onlyAcks));
        f->tookBlock = true;
        while (Low(S3RE_CALL(kTakeNextBlock, Lobby_CPlayerProtocol_TakeNextBlock)(GetPlayer(f->self, f->key),
                                                                                  nullptr, Word(f->held)))) {
            HandleMessages(f, f->held, false, false, 1);
        }
        f->index = 0;
        f->tookBlock = false;
    }
    HandleMessages(f, f->block, true, takeSequence, deliver);
}

// 0x60773a..0x60789e: catch (CDataError*).
void OnDataError(ReceiveFrame* f) {
    using DynamicCastFn = void*(__cdecl*)(void* object, std::int32_t vfDelta, std::uintptr_t source,
                                          std::uintptr_t target, std::int32_t isReference);
    void* const address = S3RE_CALL_AS(kDynamicCast, msvc6::Rtti_DynamicCast, DynamicCastFn)(
        Ptr(f->key), 0, type_descriptor::kLobbyCAddress, type_descriptor::kLobbyCSocketAddress, 0);
    String text;
    const auto* const result =
        static_cast<const String*>(Ptr(Word(S3RE_CALL(kAddressText, Lobby_CSocketAddress_GetText)(
            address, nullptr, reinterpret_cast<msvc6::String*>(&text), kWithPort))));
    const char* const chars = result->ptr != nullptr ? result->ptr : g_stringNullBuffer.get();
    GameDebugLog(texts::kGotDataError, chars, f->index);
    S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&text), nullptr);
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
        !Low(S3RE_CALL(kIsIdle, Lobby_CPlayerProtocol_IsIdle_606550)(GetPlayer(f->self, f->key), nullptr))) {
        S3RE_CALL(kHoldBackFrom, Lobby_CPlayerProtocol_HoldBackMessagesFrom)(GetPlayer(f->self, f->key), nullptr,
                                                                             f->block, f->index);
        return;
    }
    CloseUnlessOpening(f->self, f->key);
}

// One pass of the loop: the try block and its catches; true when a
// CReparseError asks for another pass.
bool ReceivePass(ReceiveFrame* f) {
    Caught caught;
    __try {
        ReceiveOnce(f);
    } __except (CatchProtocolError(GetExceptionInformation()->ExceptionRecord, &caught)) {
        switch (caught.kind) {
        case CaughtKind::DataError: OnDataError(f); break;
        case CaughtKind::SyncError: OnSyncError(f); break;
        default: break;
        }
        msvc6::DeleteCaughtException(caught.object);
        return caught.kind == CaughtKind::Reparse;
    }
    return false;
}

// 0x60794d..0x6079b0: the two blocks and vMsgs destroyed (vMsgs as the
// inlined ~WCBareVectorBase<CLMGeneric>).
void DestroyLocals(ReceiveFrame* f) {
    S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy)(f->held, nullptr);
    S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy)(f->block, nullptr);
    VectorBase* const messages = f->messages;
    messages->vtable = vtables::kWCBareVectorBase_CLMGeneric;
    if (messages->data == 0) {
        return;
    }
    for (std::int32_t i = 0; i < messages->filled; ++i) {
        void* const element = Ptr(messages->data + static_cast<std::uint32_t>(i) * kGenericBytes);
        const auto* const slots = static_cast<const std::uint32_t*>(Ptr(*static_cast<const std::uint32_t*>(element)));
        reinterpret_cast<Fn1>(slots[0])(element, nullptr, 0);
    }
    msvc6::GameOperatorDelete(Ptr(messages->data));
}

void RunReceive(ReceiveFrame* f) {
    bool completed = false;
    __try {
        while (ReceivePass(f)) {
        }
        completed = true;
    } __finally {
        if (!completed) {
            // The original's unwinding: the blocks, then vMsgs (0x609940).
            S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy)(f->held, nullptr);
            S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy)(f->block, nullptr);
            S3RE_CALL(kMessagesUnwind, watcom::ElementVectorDestructor_609940)(f->messages, nullptr);
        }
    }
    DestroyLocals(f);
}

}  // namespace

using ReceiveDataFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t key, std::uint32_t data,
                                                 std::uint32_t size);

// Purpose: Takes a datagram a lobby player sent: the block of messages is
// checked and handed out (held-back blocks first when the player's protocol
// has them); a data error closes the player's protocol, a sync error holds
// the block back or closes it, and a reparse request runs it again.
std::uint32_t __fastcall Lobby_CLobbyProtocol_ReceiveData(void* self, void* /*edx*/, std::uint32_t key,
                                                          std::uint32_t data, std::uint32_t size) {
    VectorBase messages;
    watcom::ConstructVector(&messages, kMessagesCapacity, kMessagesGrow, kGenericBytes,
                            vtables::kWCBareVectorBase_CLMGeneric, vtables::kWCValOrderedVector_CLMGeneric);
    alignas(4) std::uint8_t block[kBlockBytes];
    alignas(4) std::uint8_t held[kBlockBytes];
    ReceiveFrame frame{self, key, &messages, block, held, 0, false};
    __try {
        S3RE_CALL(kBlockConstructData, Lobby_CLMMessageBlock_ConstructFromBytes)(block, nullptr, key, Ptr(data),
                                                                                  size);
        __try {
            S3RE_CALL(kBlockConstruct, Lobby_CLMMessageBlock_Construct)(held, nullptr, 0, 0);
        } __finally {
            if (AbnormalTermination()) {
                S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy)(block, nullptr);
            }
        }
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kMessagesUnwind, watcom::ElementVectorDestructor_609940)(&messages, nullptr);
        }
    }
    RunReceive(&frame);
    return 0;
}

S3RE_HOOK(0x006075b0, Lobby_CLobbyProtocol_ReceiveData, ReceiveDataFn, Original_Lobby_CLobbyProtocol_ReceiveData,
          Lobby_CLobbyProtocol_ReceiveData);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h heap). A CLobbyProtocol at scene 0x100 whose listener
// (+0x3c) is an object at 0x180 with the recording thiscall vtable (slots 1
// and 3: one argument, slot 2: two; AL 0 now and then, so each check
// fails sometimes); a CLMMessageBlock at 0x200 whose bytes are a buffer at
// 0x800 holding 0..5 messages (ids 0, 1, 2, 3, 254, 255 or random; an id 0
// payload is a dword list, now and then of a broken length); vMsgs at 0x300
// (empty, real WCValOrderedVector<CLMGeneric> vtable). The real
// GetMessages, operator=, GetId, ReadDwordList and vector code run;
// HasPlayer (by a per-case bit pattern over its calls), GetPlayer and
// IsClosedOrIdle are recording stubs. Compared: EAX, a thrown exception,
// the scene, the heap and all logs.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kProtocol = 0x100;
constexpr std::size_t kListener = 0x180;
constexpr std::size_t kBlock = 0x200;
constexpr std::size_t kMessages = 0x300;
constexpr std::size_t kBuffer = 0x800;

struct StubState {
    std::uint32_t hasPlayerBits = 0;  // bit n: HasPlayer's n-th answer
    std::uint32_t hasPlayerCalls = 0;
    std::uint32_t closed = 0;         // IsClosedOrIdle's EAX
    std::uint32_t failOdds = 0;       // a listener slot answers AL 0 in one call of failOdds (0: never)
};
StubState g_stub;

std::vector<std::uint8_t> RandomBlockBytes(test::Rng& rng) {
    static constexpr std::uint8_t kIds[] = {0, 0, 1, 2, 3, 3, 4, 254, 255};
    std::vector<std::uint8_t> bytes;
    const std::uint32_t count = rng.Below(6);
    for (std::uint32_t m = 0; m < count; ++m) {
        const std::uint8_t id =
            rng.Chance(1, 5) ? static_cast<std::uint8_t>(rng.Next32()) : kIds[rng.Below(sizeof(kIds))];
        std::uint32_t payload = id == 0 ? 4 * rng.Below(4) : rng.Below(9);
        if (id == 0 && rng.Chance(1, 10)) {
            payload += 1 + rng.Below(3);  // a broken id list: ReadDwordList's check throws
        }
        const std::uint32_t size = 4 + payload;
        bytes.push_back(id);
        bytes.push_back(0);
        bytes.push_back(static_cast<std::uint8_t>(size));
        bytes.push_back(static_cast<std::uint8_t>(size >> 8));
        for (std::uint32_t i = 0; i < payload; ++i) {
            bytes.push_back(static_cast<std::uint8_t>(rng.Next32()));
        }
    }
    return bytes;
}

void PutEmptyMessages(std::size_t at, std::uint32_t grow) {
    auto* v = reinterpret_cast<VectorBase*>(test::scene::ScenePtr(at));
    *v = VectorBase{vtables::kWCValOrderedVector_CLMGeneric, 0, 0, 0, 0, 0, grow};
}

void PutBlock(std::size_t at, std::size_t buffer, std::uint32_t used) {
    test::scene::Put32(at + 8, test::scene::SceneAt(buffer));
    test::scene::Put32(at + 0xc, used);
    test::scene::Put32(at + 0x10, used);
}

void InstallProtocolStubs(test::CalleeStubs& stubs) {
    stubs.Install<1, kHasPlayer>([](CGameData*, std::uint32_t, const std::uint32_t*) {
        const std::uint32_t n = g_stub.hasPlayerCalls++;
        return (g_stub.hasPlayerBits >> (n & 31)) & 1u ? 0x1234501u : 0x1234500u;
    });
    stubs.Install<1, kGetPlayer>(
        [](CGameData*, std::uint32_t, const std::uint32_t* args) { return 0x7000u + (args[0] & 0xff); });
    stubs.Install<0, kIsClosedOrIdle>([](CGameData*, std::uint32_t, const std::uint32_t*) { return g_stub.closed; });
}

void UseListenerSlots() {
    test::scene::ThisSlot(4 * kSlotFilterBegin, 1);
    test::scene::ThisSlot(4 * kSlotFilter, 2);
    test::scene::ThisSlot(4 * kSlotFilterEnd, 1);
    test::scene::ThisSlot(4 * 4, 2);  // Dispatch(block, message)
    test::scene::ThisSlot(4 * 6, 2);  // the connection timeout (key, value)
    test::scene::Current().thisResult = [](int, std::uint32_t, std::uint32_t*) -> std::uint32_t {
        test::Rng& rng = test::scene::Current().rng;
        const std::uint32_t upper = rng.Next32() & 0xffffff00u;
        const bool fail = g_stub.failOdds != 0 && rng.Below(g_stub.failOdds) == 0;
        return upper | (fail ? 0u : 1u + rng.Below(255));
    };
}

std::uint32_t RandomHasPlayerBits(test::Rng& rng) {
    switch (rng.Below(4)) {
    case 0: return 0;
    case 1: return 0xffffffffu;
    default: return rng.Next32();
    }
}

void CompareFilter(test::Context& ctx, FilterReceivedBlockFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        std::memset(initial.data(), 0, initial.size());
        rng.Fill(initial.data() + kProtocol, 0x3c);
        const std::vector<std::uint8_t> bytes = RandomBlockBytes(rng);
        if (!bytes.empty()) {
            std::memcpy(initial.data() + kBuffer, bytes.data(), bytes.size());
        }
        const auto used = static_cast<std::uint32_t>(bytes.size());
        const std::uint32_t key = rng.Next32();
        const std::uint32_t grow = rng.Below(6);
        const StubState stub{RandomHasPlayerBits(rng), 0, rng.Chance(1, 6) ? 0xabcd01u : 0xabcd00u,
                             rng.Chance(1, 3) ? 0u : 4 + rng.Below(20)};
        const std::uint64_t seed = rng.Next32();
        auto run = [&](FilterReceivedBlockFn f) {
            g_stub = stub;
            test::CalleeStubs stubs;
            InstallProtocolStubs(stubs);
            test::scene::RunOptions options;
            options.seed = seed;
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    UseListenerSlots();
                    test::scene::Put32(kProtocol + 0x3c, test::scene::SceneAt(kListener));
                    test::scene::Put32(kListener, test::scene::ThisVtableAddress());
                    PutBlock(kBlock, kBuffer, used);
                    PutEmptyMessages(kMessages, grow);
                    return f(test::scene::ScenePtr(kProtocol), nullptr, key, test::scene::ScenePtr(kBlock),
                             reinterpret_cast<VectorBase*>(test::scene::ScenePtr(kMessages)));
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_Lobby_CLobbyProtocol_FilterReceivedBlock);
        const test::scene::Result b = run(ours);
        test::scene::Current().thisResult = nullptr;
        if (!test::scene::Same(ctx, a, b, a.caught.threw ? 0 : 0xffffffffu, "FilterReceivedBlock", n)) {
            return;
        }
    }
}

// Wrong: vMsgs' grow field changed after a successful run.
std::uint32_t __fastcall WrongFilterReceivedBlock(void* self, void* edx, std::uint32_t key, void* msg,
                                                  VectorBase* messages) {
    const std::uint32_t r = Lobby_CLobbyProtocol_FilterReceivedBlock(self, edx, key, msg, messages);
    messages->grow ^= 0x40;
    return r;
}

}  // namespace

S3RE_TEST(LobbyFilterReceivedBlock_MatchOriginal) {
    CompareFilter(ctx, &Lobby_CLobbyProtocol_FilterReceivedBlock, 2000);
}

S3RE_TEST(LobbyFilterReceivedBlock_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareFilter(probe, &WrongFilterReceivedBlock, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

// ---------------------------------------------------------------------------
// HandleBlockMessages tests: the protocol and listener as above; a block at
// 0x200 (bytes at 0x800) whose first message is often a CLMMessageId (2)
// with id 0, 1 or another (FirstMessageId), then 0..5 messages of ids 0, 1,
// 3, 254, 255 or random (an id 1 / 254 payload a dword, now and then of a
// broken length: GetDwordPayload's check throws; ReadMessageDword reads
// whatever is there). vMsgs at 0x300: either filled from the block in the
// setup (haveMessages) or left empty / filled from a second block at 0x240
// (bytes at 0xc00), so the copy's resize(0) has something to drop; the
// index at 0x3f0. Stubs: HasPlayer (bit pattern), GetPlayer,
// OnMinMissingAcknowledge, AcknowledgeMessageIds, OnCloseConnection, OnOpenConnection,
// TakeInSequence, AcknowledgeUpTo. The flags with junk in the upper bytes.
// Compared: a thrown exception, the scene, the heap and all logs (EAX not:
// the caller ignores it).
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kSecondBlock = 0x240;
constexpr std::size_t kSecondBuffer = 0xc00;
constexpr std::size_t kIndex = 0x3f0;

std::vector<std::uint8_t> RandomHandledBytes(test::Rng& rng) {
    static constexpr std::uint8_t kIds[] = {0, 1, 1, 3, 254, 254, 255, 255, 4, 40};
    std::vector<std::uint8_t> bytes;
    const auto put = [&bytes](std::uint8_t id, std::uint32_t payload, test::Rng& r) {
        const std::uint32_t size = 4 + payload;
        bytes.push_back(id);
        bytes.push_back(0);
        bytes.push_back(static_cast<std::uint8_t>(size));
        bytes.push_back(static_cast<std::uint8_t>(size >> 8));
        for (std::uint32_t i = 0; i < payload; ++i) {
            bytes.push_back(static_cast<std::uint8_t>(r.Next32()));
        }
    };
    if (rng.Chance(2, 3)) {
        const std::uint32_t first = rng.Chance(1, 3) ? 0u : rng.Chance(1, 2) ? 1u : rng.Next32();
        put(2, 0, rng);
        bytes[2] = 8;
        for (int b = 0; b < 4; ++b) {
            bytes.push_back(static_cast<std::uint8_t>(first >> (8 * b)));
        }
    }
    const std::uint32_t count = rng.Below(6);
    for (std::uint32_t m = 0; m < count; ++m) {
        const std::uint8_t id =
            rng.Chance(1, 6) ? static_cast<std::uint8_t>(rng.Next32()) : kIds[rng.Below(sizeof(kIds))];
        std::uint32_t payload = id == 1 || id == 254 ? 4 : rng.Below(9);
        if (id == 1 && rng.Chance(1, 10)) {
            payload = rng.Below(9);  // GetDwordPayload's size check may fail
        }
        put(id, payload, rng);
    }
    return bytes;
}

void InstallHandleStubs(test::CalleeStubs& stubs) {
    InstallProtocolStubs(stubs);
    stubs.Install<2, kReceiveMinMissing>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x11u; });
    stubs.Install<2, kAcknowledgeIds>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x22u; });
    stubs.Install<2, kReceiveClose>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x33u; });
    stubs.Install<3, kOnOpenConnection>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x44u; });
    stubs.Install<1, kTakeInSequence>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x55u; });
    stubs.Install<1, kAcknowledgeUpTo>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x66u; });
}

std::uint32_t RandomFlag(test::Rng& rng) {
    return (rng.Chance(1, 2) ? rng.Next32() & 0xffffff00u : 0u) | (rng.Chance(1, 2) ? 1u : 0u);
}

void CompareHandle(test::Context& ctx, HandleBlockMessagesFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        std::memset(initial.data(), 0, initial.size());
        rng.Fill(initial.data() + kProtocol, 0x3c);
        rng.Fill(initial.data() + kIndex, 4);
        const std::vector<std::uint8_t> bytes = RandomHandledBytes(rng);
        const std::vector<std::uint8_t> second = RandomHandledBytes(rng);
        if (!bytes.empty()) {
            std::memcpy(initial.data() + kBuffer, bytes.data(), bytes.size());
        }
        if (!second.empty()) {
            std::memcpy(initial.data() + kSecondBuffer, second.data(), second.size());
        }
        const auto used = static_cast<std::uint32_t>(bytes.size());
        const auto usedSecond = static_cast<std::uint32_t>(second.size());
        const std::uint32_t key = rng.Next32();
        const std::uint32_t haveMessages = RandomFlag(rng);
        const std::uint32_t updatePlayer = RandomFlag(rng);
        const std::uint32_t deliver = RandomFlag(rng);
        const bool prefill = rng.Chance(1, 2);
        const StubState stub{RandomHasPlayerBits(rng), 0, 0, 0};
        const std::uint64_t seed = rng.Next32();
        auto run = [&](HandleBlockMessagesFn f) {
            g_stub = stub;
            test::CalleeStubs stubs;
            InstallHandleStubs(stubs);
            test::scene::RunOptions options;
            options.seed = seed;
            return test::scene::Run(
                initial.data(), options,
                [&]() -> std::uint32_t {
                    UseListenerSlots();
                    test::scene::Put32(kProtocol + 0x3c, test::scene::SceneAt(kListener));
                    test::scene::Put32(kListener, test::scene::ThisVtableAddress());
                    PutBlock(kBlock, kBuffer, used);
                    PutBlock(kSecondBlock, kSecondBuffer, usedSecond);
                    auto* messages = reinterpret_cast<VectorBase*>(test::scene::ScenePtr(kMessages));
                    PutEmptyMessages(kMessages, 5);
                    // The setup's vector (the same in both runs; a malformed
                    // block may throw here already).
                    if (Low(haveMessages) || prefill) {
                        const std::size_t from = Low(haveMessages) ? kBlock : kSecondBlock;
                        S3RE_CALL(kGetMessages, Lobby_CLMMessageBlock_GetMessages)(test::scene::ScenePtr(from),
                                                                                    nullptr, messages);
                    }
                    return f(test::scene::ScenePtr(kProtocol), nullptr, key, test::scene::ScenePtr(kBlock),
                             messages, haveMessages, updatePlayer,
                             reinterpret_cast<std::uint32_t*>(test::scene::ScenePtr(kIndex)), deliver);
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_Lobby_CLobbyProtocol_HandleBlockMessages);
        const test::scene::Result b = run(ours);
        test::scene::Current().thisResult = nullptr;
        if (!test::scene::Same(ctx, a, b, 0, "HandleBlockMessages", n)) {
            return;
        }
    }
}

// Wrong: the index is left one past the end.
std::uint32_t __fastcall WrongHandleBlockMessages(void* self, void* edx, std::uint32_t key, void* msg,
                                                  VectorBase* messages, std::uint32_t haveMessages,
                                                  std::uint32_t updatePlayer, std::uint32_t* index,
                                                  std::uint32_t deliver) {
    const std::uint32_t r = Lobby_CLobbyProtocol_HandleBlockMessages(self, edx, key, msg, messages, haveMessages,
                                                                     updatePlayer, index, deliver);
    ++*index;
    return r;
}

}  // namespace

S3RE_TEST(LobbyHandleBlockMessages_MatchOriginal) {
    CompareHandle(ctx, &Lobby_CLobbyProtocol_HandleBlockMessages, 2000);
}

S3RE_TEST(LobbyHandleBlockMessages_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareHandle(probe, &WrongHandleBlockMessages, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

// ---------------------------------------------------------------------------
// ReceiveData tests: the protocol at 0x100 (random), lpFrom a
// Lobby::CSocketAddress at 0x500 (its real vtable, so the real
// __RTDynamicCast finds it), 0..40 random data bytes at 0x800 (the real
// CLMMessageBlock constructors and destructor run). Every protocol member
// it calls is a recording stub (FilterReceivedBlock, the ids check,
// HasPlayer by bit pattern, GetPlayer, ReceiveBlock, TakeNextBlock (AL 1
// for the first 0..2 calls), HandleBlockMessages, GetState, SetClosed,
// IsIdle, HoldBackMessagesFrom, CSocketAddress::GetText (a heap string, or
// an empty one)); answers from the scene's Rng. Up to three stub calls
// throw (by number): a CDataError*, CSyncError*, CReparseError* (fake
// objects whose deleting destructor is logged; sometimes a null pointer)
// or a CHResult* that no clause catches. The upper bytes of the flags the
// original passes from its frame (ReceiveBlock's second argument,
// HandleBlockMessages' fifth and seventh) are masked in the recorded
// calls. Compared: a thrown exception, the scene, the heap and all logs
// (EAX not: the caller ignores it).
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kAddress = 0x500;
constexpr std::size_t kData = 0x800;

enum class ThrowKind : std::uint8_t { DataError, SyncError, Reparse, NullDataError, Other };

struct ReceiveTestState {
    std::uint32_t calls = 0;
    std::uint32_t throwAt[3] = {};
    ThrowKind throwKind[3] = {};
    std::uint32_t nextBlocks = 0;  // TakeNextBlock's AL 1 answers
    std::uint32_t takeCalls = 0;
};
ReceiveTestState g_receive;

void* __fastcall LoggedDelete(void* self, void*, std::uint32_t flags) {
    test::scene::Log({0xdead0000u, test::scene::Norm(test::scene::Address(self)), flags});
    return self;
}

void ThrowFake(ThrowKind kind) {
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[4] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&LoggedDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = kind == ThrowKind::NullDataError ? nullptr : object;
    std::uintptr_t info = throw_info::kCDataError;
    switch (kind) {
    case ThrowKind::SyncError: info = throw_info::kCSyncError; break;
    case ThrowKind::Reparse: info = throw_info::kCReparseErrorPointer; break;
    case ThrowKind::Other: info = throw_info::kCHResultPointer; break;
    default: break;
    }
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(&thrown, reinterpret_cast<const void*>(info));
}

// Every stub call counts; the listed ones throw.
void MaybeThrowAtCall() {
    const std::uint32_t n = ++g_receive.calls;
    for (int i = 0; i < 3; ++i) {
        if (g_receive.throwAt[i] == n) {
            ThrowFake(g_receive.throwKind[i]);
        }
    }
}

std::uint32_t SceneRandom() {
    return test::scene::Current().rng.Next32();
}

void InstallReceiveStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto random = [](CGameData*, std::uint32_t, A) {
        MaybeThrowAtCall();
        return SceneRandom();
    };
    stubs.Install<3, kFilterReceivedBlock>(random);
    stubs.Install<1, kOnlyIds0And1>(random);
    stubs.Install<1, kHasPlayer>([](CGameData*, std::uint32_t, A) {
        MaybeThrowAtCall();
        const std::uint32_t n = g_stub.hasPlayerCalls++;
        return (g_stub.hasPlayerBits >> (n & 31)) & 1u ? 0x1234501u : 0x1234500u;
    });
    stubs.Install<1, kGetPlayer>([](CGameData*, std::uint32_t, A args) {
        MaybeThrowAtCall();
        return 0x7000u + (args[0] & 0xff);
    });
    stubs.Install<2, kReceiveBlock>([](CGameData*, std::uint32_t, A args) {
        test::scene::Log({0x5e7u, args[1] & 0xff});
        MaybeThrowAtCall();
        return SceneRandom();
    });
    stubs.Install<1, kTakeNextBlock>([](CGameData*, std::uint32_t, A) {
        MaybeThrowAtCall();
        const std::uint32_t upper = SceneRandom() & 0xffffff00u;
        return upper | (g_receive.takeCalls++ < g_receive.nextBlocks ? 1u : 0u);
    });
    stubs.Install<7, kHandleBlockMessages>([](CGameData*, std::uint32_t, A args) {
        test::scene::Log({0x7d0u, args[4] & 0xff, args[6] & 0xff});
        MaybeThrowAtCall();
        return SceneRandom();
    });
    stubs.Install<0, kGetState>([](CGameData*, std::uint32_t, A) {
        MaybeThrowAtCall();
        return SceneRandom() % 3 == 0 ? 1u : SceneRandom() % 9;
    });
    stubs.Install<0, kSetClosed>(random);
    stubs.Install<0, kIsIdle>(random);
    stubs.Install<2, kHoldBackFrom>(random);
    stubs.Install<2, kAddressText>([](CGameData*, std::uint32_t, A args) {
        MaybeThrowAtCall();
        auto* out = static_cast<String*>(Ptr(args[0]));
        *out = String{};
        if (SceneRandom() % 4 != 0) {
            static constexpr char kText[] = "192.168.1.5:2300";
            msvc6::String_AssignChars(out, nullptr, kText, static_cast<std::uint32_t>(SceneRandom() % sizeof(kText)));
        }
        return args[0];
    });
}

// The flags the original passes with leftovers of its frame in the upper
// bytes: their low bytes are logged by the stubs (the recorded dwords are
// already normalized, and a leftover may look like a stack address), the
// recorded arguments are cleared.
void MaskFrameFlags(std::vector<test::StubCall>& calls) {
    for (test::StubCall& call : calls) {
        if (call.callee == kReceiveBlock) {
            call.args[1] = 0;
        } else if (call.callee == kHandleBlockMessages) {
            call.args[4] = 0;
            call.args[6] = 0;
        }
    }
}

void CompareReceive(test::Context& ctx, ReceiveDataFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        std::memset(initial.data(), 0, initial.size());
        rng.Fill(initial.data() + kProtocol, 0x40);
        const std::uint32_t size = rng.Below(41);
        rng.Fill(initial.data() + kData, size);
        ReceiveTestState state;
        const int throws = rng.Chance(1, 4) ? 0 : 1 + static_cast<int>(rng.Below(3));
        for (int i = 0; i < throws; ++i) {
            state.throwAt[i] = 1 + rng.Below(12);
            const std::uint32_t kind = rng.Below(10);
            state.throwKind[i] = kind < 3   ? ThrowKind::DataError
                                 : kind < 6 ? ThrowKind::SyncError
                                 : kind < 8 ? ThrowKind::Reparse
                                 : kind < 9 ? ThrowKind::NullDataError
                                            : ThrowKind::Other;
        }
        state.nextBlocks = rng.Below(3);
        const StubState stub{RandomHasPlayerBits(rng), 0, 0, 0};
        const std::uint64_t seed = rng.Next32();
        auto run = [&](ReceiveDataFn f) {
            g_stub = stub;
            g_receive = state;
            test::CalleeStubs stubs;
            InstallReceiveStubs(stubs);
            test::scene::RunOptions options;
            options.seed = seed;
            test::scene::Result result = test::scene::Run(
                initial.data(), options,
                [&] {
                    test::scene::Put32(kAddress, vtables::kCSocketAddress);
                    return f(test::scene::ScenePtr(kProtocol), nullptr, test::scene::SceneAt(kAddress),
                             test::scene::SceneAt(kData), size);
                },
                &stubs);
            MaskFrameFlags(result.stubs);
            return result;
        };
        const test::scene::Result a = run(Original_Lobby_CLobbyProtocol_ReceiveData);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0, "ReceiveData", n)) {
            return;
        }
    }
}

// Wrong: the protocol's first byte changed afterwards.
std::uint32_t __fastcall WrongReceiveData(void* self, void* edx, std::uint32_t key, std::uint32_t data,
                                          std::uint32_t size) {
    const std::uint32_t r = Lobby_CLobbyProtocol_ReceiveData(self, edx, key, data, size);
    test::scene::Put32(kProtocol, test::scene::Get32(kProtocol) ^ 1);
    return r;
}

}  // namespace

S3RE_TEST(LobbyReceiveData_MatchOriginal) {
    CompareReceive(ctx, &Lobby_CLobbyProtocol_ReceiveData, 2000);
}

S3RE_TEST(LobbyReceiveData_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareReceive(probe, &WrongReceiveData, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

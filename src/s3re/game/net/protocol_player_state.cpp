// Members of the lobby protocol's per-player state Lobby::priv::CPlayerProtocol
// (Dirk\protocol.cpp; session-r16): its reset, taking a received message
// block and handing out the next block in sequence, and a check over a
// message list. All thiscall; names are ours. Callees go through their
// S3.EXE addresses (most are ours).
//
// CPlayerProtocol::Reset (0x006042e0): () the message vector at +4 resized
//   to 0 (0x60a1d0) and its length (+0x18) 0; the skip lists +0x20 and +0xc0
//   cleared (0x60bd80); the dword vectors +0x140, +0x15c, +0x178 resized to
//   0 (0x429a00) and their lengths 0; +0x194, +0x198, +0x19c = 0, byte
//   +0x1a0 = 0; the dictionary +0x1a4 cleared; +0x244 = 0; +0x248 = the time
//   since +0x250 (a stamp of now (0x604410), Since (0x609910) of a stack
//   copy of +0x250 (0x609900), Set (0x609c30)); +0x24c = 0; +0x254 =
//   timeGetTime(); +0x258..+0x273 and +0x274, +0x278 (the state), +0x288,
//   +0x290, +0x294, +0x298, +0x28c, byte +0x29c, +0x2a4 = 0; +0x2a8 = 60000
//   (the connection timeout); +0x2a0 = rand() % 255 + 1 (the CRT's rand
//   0x61f802). EAX = rand() / 255 (the division's quotient).
// CPlayerProtocol::ReceiveBlock (0x00605970): (const CLMMessageBlock* block,
//   bool flag) ret 8 -> AL: id = the block's first message id (0x601d70);
//   the timer (SetTimer_6062f0 0x6062f0) set to timeGetTime(). id 0: 1.
//   Closed or idle (0x604980): 0. flag: byte +0x1a0 = 1, 1. In state 1 a
//   block whose id is not 1: 0. Otherwise, with blocks pending (+0x244):
//   0x605a40(id) (takes the id in sequence); when that returns AL != 0 the
//   block is inserted under id into the dictionary +0x1a4 (0x609b10) and
//   +0x244 = max(+0x244, id); AL 0. Without: 0x605a40(id)'s EAX.
// CPlayerProtocol::TakeNextBlock (0x00605840): (CLMMessageBlock* out) ret 4
//   -> AL: with blocks pending (+0x244): a WCValSkipListDictIter over the
//   dictionary +0x1a4 moved to its first node (the key at node - 0x28; none:
//   0). When that key is not above +0x194 (unsigned): out = the iterator's
//   value (0x60acf0 into a temporary, operator= 0x601510, the temporary
//   destroyed 0x6014b0), AL = 1, and the out block's first message id
//   (0x601d70) is removed from the dictionary (the key stored at dict+0x78,
//   base_remove 0x60be20). Then +0x244 = 0 when +0x194 >= +0x244 and +0x218
//   (dict+0x74, probably its entry count) is 0. Without pending blocks: AL 0. (Callers read AL only.)
// CPlayerProtocol::Open (0x00604420): () Reset (0x6042e0), byte +0x29c = 1, a
//   local CLMOpenConnection(+0x2a0) (0x603b60) appended to the message
//   vector at +4 (its insertAt(length, message) inlined: a negative index
//   0; a full vector grows by its step +0x1c (0: nothing appended) through
//   the resize 0x60a1d0, the length clamped; at the end the CLMGeneric copy
//   constructor 0x6045a0 (the address null-checked); else the last element
//   copied one up, the ones from length - 2 down to the index assigned one
//   up (their CMemoryBlocks, 0x600e80) and the message's block assigned at
//   the index; length and filled + 1), the local destroyed (0x602190),
//   state (+0x278) = 1. EAX: the destructor's.
// CPlayerProtocol::Answer (0x006045c0): (bool accept, dword value) ret 8: only
//   in state 0 (else EAX = the state, nothing done): Reset, byte +0x29c =
//   accept; accepting: +0x2a4 = value, a CLMOpenConnection(+0x2a0) appended
//   as in Open, state = 2, EAX: the message's destructor's; refusing: state
//   = 3, EAX = Reset's with AL = accept (0).
// CPlayerProtocol::SendAcknowledgements (0x00604e70): () a local
//   CLMMessageBlock(+0x280, 0) (0x601370), a CLMAcknowledgeMessages
//   (0x603560) and a CLMMinMissingAcknowledge(0) (0x603880); the block's
//   message id +0x274 appended (0x601d10). With ids waiting (+0x18c, re-read
//   per id): each id of the vector +0x178 (checked index, resize 0x429a00)
//   written into the acknowledgement (0x6038e0), which is appended to the
//   block (0x6017f0). Then +0x198 + 1 written into the other message, which
//   is appended too; the block sent through the connection +0x284's slot 0;
//   the three locals destroyed (0x602190, 0x602190, 0x6014b0). EAX: the
//   block destructor's.
// CPlayerProtocol::SendQueuedMessages (0x00604ff0): (value) ret 4: a local
//   CLMMessageBlock(+0x280, 0); +0x274 + 1 stored and appended as its id
//   (0x601d10); SetSent(value) (0x6017b0). For each queued message (+4,
//   length re-read): its id read through IndexCheck 0x60a390 and GetId
//   0x6021a0 (the result unused), then the message (the checked index
//   inlined with the resize 0x60b1c0) appended to the block (0x6017f0).
//   The queue resized to 0 (0x60a1d0) and its length 0; {+0x274, a copy of
//   the block (0x601470)} inserted into the skip list +0x20 (0x60bbe0) and
//   the copy destroyed; {+0x274, 0} inserted into the skip list +0xc0;
//   +0x298 += 0x601550 of the block; the block destroyed (0x6014b0). EAX:
//   the destructor's (the caller ignores it).
// Lobby_MessagesHaveOnlyIds0And1 (0x00608080): (const WCValOrderedVector<
//   CLMGeneric>* messages) ret 4 -> AL (`this` is not used): 1 unless a
//   message's id (0x6021a0, read twice through the checked index
//   0x60a390's inlined code) is neither 1 nor 0. (Callers read AL only.)

#include "game/call.h"
#include "game/globals.h"
#include "game/net/protocol.h"
#include "game/net/protocol_player.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall LobbyMessageVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t n);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall WCSkipNonTempBase_Clear(void* self, void*);      // watcom/skiplist_ops.cpp
std::uint32_t __fastcall LobbyMessageVector_IndexCheck(::s3re::watcom::VectorBase* self, void*,
                                                       std::int32_t index);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void*,
                                                      std::uint32_t key);  // watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseRemove(void* self, void*,
                                                      std::uint32_t key);  // watcom/skiplist_ops.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall GfxDword_Construct_609900(void* self, void*,
                                                   std::uint32_t value);  // game/graphics/gfx_images.cpp
std::uint32_t __fastcall Lobby_CTimeStamp_Now(void* self, void*);         // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CTimeStamp_Since(void* self, void*,
                                                std::uint32_t t);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CTimeStamp_Set(void* self, void*,
                                              std::uint32_t t);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_CopyConstruct(void* self, void*,
                                                        std::uint32_t other);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_MemoryBlock_Assign(void* self, void*,
                                                  std::uint32_t other);  // game/framework/framework_small.cpp
std::uint32_t __fastcall Lobby_CLMOpenConnection_Construct(void* self, void*,
                                                           std::uint32_t value);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);            // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall Lobby_CLMCloseConnection_Construct(void* self, void*);  // game/net/protocol_messages.cpp
void* __fastcall Lobby_CReparseError_Construct(void* self, void*, const ::s3re::msvc6::String* msg,
                                               std::uint32_t mostDerived);  // game/framework/win32_exceptions.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_CheckIdle(void* self, void* edx);  // game/net/protocol_lifetime.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Construct(
    void* self, void*, std::uint32_t key, std::uint32_t messageId);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMAcknowledgeMessages_Construct(void* self,
                                                                void*);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMinMissingAcknowledge_Construct(
    void* self, void*, std::uint32_t value);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_AppendMessageId(
    void* self, void*, std::uint32_t id);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_WriteDword(void* self, void*,
                                                     std::uint32_t value);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_AppendMessage(
    void* self, void*, const void* message);                                // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Destroy(void* self, void*);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_SetSent(void* self, void*,
                                                       std::uint32_t time);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_GetId(void* self, void*);          // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_MessageVector_Resize_60b1c0(void* self, void*,
                                                           std::uint32_t x);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Copy(void* self, void*,
                                                    std::uint32_t other);  // game/framework/framework_small.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_GetSize(void* self, void* edx);  // game/net/protocol_lifetime.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_FirstMessageId(void* self,
                                                              void*);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_SetTimer_6062f0(
    void* self, void*, std::uint32_t value);                                       // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_IsClosedOrIdle(void* self, void*);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_TakeInSequence(
    void* selfPtr, void*, std::uint32_t msgid);  // game/net/protocol_take_in_sequence.cpp
std::uint32_t __fastcall Lobby_MessageBlockDict_Insert(void* self, void*, std::uint32_t key,
                                                       std::uint32_t value);  // game/net/protocol_index.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Assign(void* self, void*,
                                                      const void* other);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_MessageBlockIterator_Value(void* self, void*,
                                                          std::uint32_t result);  // game/net/protocol_index.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
std::uint32_t __cdecl Crt_rand();                                           // msvc6/crt_random.cpp
void __cdecl Crt_srand(std::uint32_t seed);                                 // msvc6/crt_random.cpp
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using lobby_protocol::BlockIterator;
using lobby_protocol::PlayerState;
using lobby_protocol::SkipListHead;

constexpr std::uintptr_t kMessageVectorResize = 0x0060a1d0;
constexpr std::uintptr_t kSkipListClear = 0x0060bd80;
constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;
constexpr std::uintptr_t kStampConstruct = 0x00609900;  // GfxDword::Construct (a dword copy)
constexpr std::uintptr_t kStampNow = 0x00604410;
constexpr std::uintptr_t kStampSince = 0x00609910;
constexpr std::uintptr_t kStampSet = 0x00609c30;
constexpr std::uintptr_t kCrtRand = 0x0061f802;
constexpr std::uintptr_t kFirstMessageId = 0x00601d70;
constexpr std::uintptr_t kSetTimer = 0x006062f0;
constexpr std::uintptr_t kIsClosedOrIdle = 0x00604980;
constexpr std::uintptr_t kTakeInSequence = 0x00605a40;
constexpr std::uintptr_t kDictInsert = 0x00609b10;
constexpr std::uintptr_t kIteratorValue = 0x0060acf0;
constexpr std::uintptr_t kBlockAssign = 0x00601510;
constexpr std::uintptr_t kBlockDestroy = 0x006014b0;
constexpr std::uintptr_t kMessageBlockConstruct = 0x00601370;  // CLMMessageBlock(a, b)
constexpr std::uintptr_t kSkipListRemove = 0x0060be20;
constexpr std::uintptr_t kGetId = 0x006021a0;
constexpr std::uintptr_t kReset = 0x006042e0;
constexpr std::uintptr_t kOpenConnectionConstruct = 0x00603b60;
constexpr std::uintptr_t kGenericCopy = 0x006045a0;
constexpr std::uintptr_t kMemoryBlockAssign = 0x00600e80;
constexpr std::uintptr_t kGenericDestroy = 0x00602190;
constexpr std::uintptr_t kCloseConnectionConstruct = 0x00603b40;  // Lobby::CLMCloseConnection()
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;     // Win32::ThrowAssertmentFailed
// The protocol states (+0x278; wip/b1-part3, named from the writes and the
// check texts "(state == iStateOpen) || (state == iStateCloseMe)"):
// 0 idle, 1 opening (our CLMOpenConnection sent), 2 answered (an incoming
// open answered, its acknowledgement awaited), 3 open (iStateOpen; also
// after a refusing Answer), 4 closed by the peer (its CLMCloseConnection
// arrived while open), 5 close me (iStateCloseMe: our Close sent while
// open), 6 closed (both sides), 7 timed out, 8 SetClosed.
constexpr std::int32_t kStateOpen = 3;          // iStateOpen; Close: 3 -> 5
constexpr std::int32_t kStateClosedByPeer = 4;  // Close: 4 -> 6
constexpr std::int32_t kStateCloseMe = 5;       // iStateCloseMe
constexpr std::int32_t kStateClosed = 6;
constexpr std::int32_t kInvalidStateLine = 1010;   // protocol.cpp
constexpr std::uintptr_t kAnswer = 0x006045c0;                 // CPlayerProtocol::Answer (ours)
constexpr std::uintptr_t kReparseErrorConstruct = 0x00600a90;  // Lobby::priv::CReparseError(const string&, bool)
constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
constexpr std::uint32_t kReparseErrorSize = 0x18;
constexpr std::uint32_t kConnectionNotifySlot = 5;    // the connection's slot 5 (key, 1, 2)
constexpr std::uint32_t kConnectionNotifyArg2 = 1;
constexpr std::uint32_t kConnectionNotifyArg3 = 2;
constexpr std::uintptr_t kCheckIdle = 0x00606310;               // CPlayerProtocol::CheckIdle (ours)
constexpr std::int32_t kStateOpenCheckLine = 1508;              // protocol.cpp
constexpr std::uint32_t kGenericBlockOffset = 4;  // CLMGeneric's CMemoryBlock
constexpr std::uintptr_t kAcknowledgeConstruct = 0x00603560;  // CLMAcknowledgeMessages()
constexpr std::uintptr_t kMinMissingConstruct = 0x00603880;   // CLMMinMissingAcknowledge(value)
constexpr std::uintptr_t kAppendMessageId = 0x00601d10;       // CLMMessageBlock::AppendMessageId
constexpr std::uintptr_t kWriteDword = 0x006038e0;            // CLMGeneric::WriteDword
constexpr std::uintptr_t kAppendMessage = 0x006017f0;         // CLMMessageBlock::AppendMessage
constexpr std::uintptr_t kMessageBlockCopy = 0x00601470;      // CLMMessageBlock copy constructor
constexpr std::uintptr_t kSetSent = 0x006017b0;               // CLMMessageBlock::SetSent
constexpr std::uintptr_t kMessageIndexCheck = 0x0060a390;     // WCValOrderedVector<CLMGeneric>::IndexCheck
constexpr std::uintptr_t kMessageVectorClampResize = 0x0060b1c0;  // its resize (the length clamped)
constexpr std::uintptr_t kSkipListInsert = 0x0060bbe0;        // WCSkipNonTempBase::base_insert
constexpr std::uintptr_t kBlockSize601550 = 0x00601550;       // Lobby_sub_601550 (a size of the block)

constexpr std::uint32_t kDefaultTimeout = 60000;  // ms
constexpr int kRandomIdRange = 255;
constexpr std::int32_t kStateIdle = 0;
constexpr std::int32_t kStateOpening = 1;          // only the opening message is taken
constexpr std::int32_t kStateAnswered = 2;         // (Answer: accepted; the acknowledgement awaited)
constexpr std::uint32_t kOpeningId = 1;
constexpr std::uint32_t kNodeKeyOffset = 0x28;     // a dictionary node's key lies before it
constexpr std::size_t kDictHeadOffset = 0x70;
constexpr std::size_t kDictRemoveKeyOffset = 0x78;
constexpr std::uint32_t kGenericSize = 0x14;

using Fn0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Fn2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

std::uint32_t Now() {
    const TimeGetTimeImport timeGetTimeImport = g_importTimeGetTime;
    return timeGetTimeImport();
}

std::uint8_t Al(std::uint32_t eax) { return static_cast<std::uint8_t>(eax & 0xFF); }

}  // namespace

std::uint32_t __fastcall Lobby_CPlayerProtocol_Reset(void* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_ReceiveBlock(void* self, void* edx, std::uint32_t block,
                                                            std::uint32_t flag);
std::uint32_t __fastcall Lobby_CPlayerProtocol_TakeNextBlock(void* self, void* edx, std::uint32_t out);
std::uint32_t __fastcall Lobby_MessagesHaveOnlyIds0And1(void* self, void* edx, std::uint32_t messages);
std::uint32_t __fastcall Lobby_CPlayerProtocol_Open(void* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_SendAcknowledgements(void* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_SendQueuedMessages(void* self, void* edx, std::uint32_t value);
std::uint32_t __fastcall Lobby_CPlayerProtocol_Answer(void* self, void* edx, std::uint32_t accept, std::uint32_t value);
std::uint32_t __fastcall Lobby_CPlayerProtocol_Close(void* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_ReceivedCloseConnection(void* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_ReceivedOpenConnection(void* self, void* edx, std::uint32_t value,
                                                                     std::uint32_t flag);

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using This1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using This2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);

S3RE_HOOK(0x006042e0, Lobby_CPlayerProtocol_Reset, ThisFn, Original_Lobby_CPlayerProtocol_Reset,
          Lobby_CPlayerProtocol_Reset);
S3RE_HOOK(0x00605970, Lobby_CPlayerProtocol_ReceiveBlock, This2Fn, Original_Lobby_CPlayerProtocol_ReceiveBlock,
          Lobby_CPlayerProtocol_ReceiveBlock);
S3RE_HOOK(0x00605840, Lobby_CPlayerProtocol_TakeNextBlock, This1Fn, Original_Lobby_CPlayerProtocol_TakeNextBlock,
          Lobby_CPlayerProtocol_TakeNextBlock);
S3RE_HOOK(0x00604420, Lobby_CPlayerProtocol_Open, ThisFn, Original_Lobby_CPlayerProtocol_Open,
          Lobby_CPlayerProtocol_Open);
S3RE_HOOK(0x006045c0, Lobby_CPlayerProtocol_Answer, This2Fn, Original_Lobby_CPlayerProtocol_Answer,
          Lobby_CPlayerProtocol_Answer);
S3RE_HOOK(0x00604e70, Lobby_CPlayerProtocol_SendAcknowledgements, ThisFn,
          Original_Lobby_CPlayerProtocol_SendAcknowledgements, Lobby_CPlayerProtocol_SendAcknowledgements);
S3RE_HOOK(0x00604ff0, Lobby_CPlayerProtocol_SendQueuedMessages, This1Fn,
          Original_Lobby_CPlayerProtocol_SendQueuedMessages, Lobby_CPlayerProtocol_SendQueuedMessages);
S3RE_HOOK(0x00604790, Lobby_CPlayerProtocol_Close, ThisFn, Original_Lobby_CPlayerProtocol_Close,
          Lobby_CPlayerProtocol_Close);
S3RE_HOOK(0x00605e90, Lobby_CPlayerProtocol_ReceivedOpenConnection, This2Fn,
          Original_Lobby_CPlayerProtocol_ReceivedOpenConnection, Lobby_CPlayerProtocol_ReceivedOpenConnection);
S3RE_HOOK(0x00606050, Lobby_CPlayerProtocol_ReceivedCloseConnection, ThisFn,
          Original_Lobby_CPlayerProtocol_ReceivedCloseConnection, Lobby_CPlayerProtocol_ReceivedCloseConnection);
S3RE_HOOK(0x00608080, Lobby_MessagesHaveOnlyIds0And1, This1Fn, Original_Lobby_MessagesHaveOnlyIds0And1,
          Lobby_MessagesHaveOnlyIds0And1);

// Purpose: Resets a player's protocol state for a new connection: empties
// its message lists, restarts its timers, picks a new random id and the
// default timeout.
std::uint32_t __fastcall Lobby_CPlayerProtocol_Reset(void* self, void* /*edx*/) {
    PlayerState* const p = static_cast<PlayerState*>(self);
    S3RE_CALL(kMessageVectorResize, watcom::LobbyMessageVector_BareResize)(
        reinterpret_cast<watcom::VectorBase*>(&p->sendQueue), nullptr, 0);
    p->sendQueue.length = 0;
    S3RE_CALL(kSkipListClear, watcom::WCSkipNonTempBase_Clear)(&p->sendConnection, nullptr);
    S3RE_CALL(kSkipListClear, watcom::WCSkipNonTempBase_Clear)(p->skipList0c0, nullptr);
    for (watcom::VectorBase* ids : {&p->ids140, &p->ids15c, &p->pending}) {
        S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(reinterpret_cast<watcom::PtrVector*>(ids), nullptr,
                                                              0);
        ids->length = 0;
    }
    p->nextReceived = 0;
    p->unk198 = 0;
    p->acknowledged = 0;
    p->closeRequested = 0;
    S3RE_CALL(kSkipListClear, watcom::WCSkipNonTempBase_Clear)(p->blocks, nullptr);
    p->pendingBlocks = 0;
    std::uint32_t then;
    S3RE_CALL(kStampConstruct, GfxDword_Construct_609900)(&then, nullptr, p->stamp250);
    std::uint32_t now;
    S3RE_CALL(kStampNow, Lobby_CTimeStamp_Now)(&now, nullptr);
    const std::uint32_t since = S3RE_CALL(kStampSince, Lobby_CTimeStamp_Since)(&now, nullptr, then);
    S3RE_CALL(kStampSet, Lobby_CTimeStamp_Set)(&p->sinceStamp, nullptr, since);
    p->unk24c = 0;
    p->timer = Now();
    std::memset(p->cleared258, 0, sizeof(p->cleared258));
    p->unk274 = 0;
    p->state = 0;
    p->unk288 = 0;
    p->unk290 = 0;
    p->unk294 = 0;
    p->unk298 = 0;
    p->unk28c = 0;
    p->unk29c = 0;
    p->unk2a4 = 0;
    const auto random = static_cast<std::int32_t>(S3RE_CALL(kCrtRand, msvc6::Crt_rand)());
    p->timeout = kDefaultTimeout;
    p->randomId = static_cast<std::uint32_t>(random % kRandomIdRange + 1);
    return static_cast<std::uint32_t>(random / kRandomIdRange);
}

namespace {

// The inlined WCValOrderedVector<CLMGeneric>::insertAt(index, message).
void InsertMessage(watcom::VectorBase* queue, std::int32_t index, std::uint32_t message) {
    if (index < 0) {
        index = 0;
    }
    if (queue->length == queue->capacity) {
        if (queue->grow == 0) {
            return;
        }
        const std::uint32_t n = queue->capacity + queue->grow;
        if (S3RE_CALL(kMessageVectorResize, watcom::LobbyMessageVector_BareResize)(
                reinterpret_cast<watcom::VectorBase*>(queue), nullptr, n) == 0) {
            return;
        }
        if (queue->length > n) {
            queue->length = n;
        }
    }
    const auto element = [queue](std::uint32_t i) { return queue->data + i * kGenericSize; };
    if (static_cast<std::uint32_t>(index) == queue->length) {
        if (element(index) != 0) {
            S3RE_CALL(kGenericCopy, Lobby_CLMGeneric_CopyConstruct)(
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(element(index))), nullptr, message);
        }
    } else {
        const std::uint32_t end = element(queue->length);
        if (end != 0) {
            S3RE_CALL(kGenericCopy, Lobby_CLMGeneric_CopyConstruct)(
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(end)), nullptr, end - kGenericSize);
        }
        for (std::int32_t k = static_cast<std::int32_t>(queue->length) - 2; k >= index; --k) {
            S3RE_CALL(kMemoryBlockAssign, Lobby_MemoryBlock_Assign)(
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(element(k + 1) + kGenericBlockOffset)),
                nullptr, element(k) + kGenericBlockOffset);
        }
        S3RE_CALL(kMemoryBlockAssign, Lobby_MemoryBlock_Assign)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(element(index) + kGenericBlockOffset)), nullptr,
            message + kGenericBlockOffset);
    }
    ++queue->length;
    ++queue->filled;
}

}  // namespace

// Purpose: Opens the connection to a player: resets the state and queues
// the "open connection" message with the player's random id.
std::uint32_t __fastcall Lobby_CPlayerProtocol_Open(void* self, void* /*edx*/) {
    PlayerState* const p = static_cast<PlayerState*>(self);
    S3RE_CALL(kReset, Lobby_CPlayerProtocol_Reset)(self, nullptr);
    p->unk29c = 1;
    std::uint32_t message[5];  // Lobby::CLMOpenConnection (a CLMGeneric)
    const std::uint32_t built =
        S3RE_CALL(kOpenConnectionConstruct, Lobby_CLMOpenConnection_Construct)(message, nullptr, p->randomId);
    InsertMessage(&p->sendQueue, static_cast<std::int32_t>(p->sendQueue.length), built);
    const std::uint32_t result = S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(message, nullptr);
    p->state = kStateOpening;
    return result;
}

// CPlayerProtocol::Close (0x00604790, session-r17): () only in state 3 or
// 4: a local CLMCloseConnection (0x603b40) appended to the message vector
// at +4 (insertAt(length) inlined as in Open), the local destroyed
// (0x602190); then state 3 -> 5, or 4 -> 6 with the byte +0x1a0 = 0;
// another state there (not reachable): Win32::ThrowAssertmentFailed
// ("Invalid state", protocol.cpp, 1010). EAX: the state read last.
// Purpose: Closes the connection to a player (probably): queues the "close
// connection" message and moves to the matching closed state.
std::uint32_t __fastcall Lobby_CPlayerProtocol_Close(void* self, void* /*edx*/) {
    PlayerState* const p = static_cast<PlayerState*>(self);
    if (p->state != kStateOpen && p->state != kStateClosedByPeer) {
        return static_cast<std::uint32_t>(p->state);
    }
    std::uint32_t message[5];  // Lobby::CLMCloseConnection (a CLMGeneric)
    const std::uint32_t built =
        S3RE_CALL(kCloseConnectionConstruct, Lobby_CLMCloseConnection_Construct)(message, nullptr);
    InsertMessage(&p->sendQueue, static_cast<std::int32_t>(p->sendQueue.length), built);
    S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(message, nullptr);
    const std::int32_t state = p->state;
    if (state == kStateOpen) {
        p->state = kStateCloseMe;
    } else if (state == kStateClosedByPeer) {
        p->state = kStateClosed;
        p->closeRequested = 0;
    } else {
        using ThrowFn = std::uint32_t(__fastcall*)(const char* expression, const char* file, std::int32_t line);
        return S3RE_CALL_AS(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed, ThrowFn)(
            texts::kInvalidProtocolState, texts::kProtocolFile, kInvalidStateLine);
    }
    return static_cast<std::uint32_t>(state);
}

// CPlayerProtocol::ReceivedOpenConnection (0x00605e90, session-r17):
// (value, bool flag) ret 8. In state 1 (opening): with the flag set, state
// 3 and +0x2a4 = value (EAX = value); without, nothing (AL = 0, the upper
// bytes of EAX are the original's leftover SEH frame pointer: ours 0).
// Otherwise, a value equal to +0x2a4: nothing (EAX = +0x2a4). Else the
// connection's (+0x284) slot 5 (key +0x280, 1, 2), Reset (0x6042e0),
// Answer(1, value) (0x6045c0), and a Lobby::priv::CReparseError is thrown
// by pointer (ThrowInfo 0x68d148): operator new(0x18) (null: a null
// pointer thrown), its message the string "CPlayerProtocol::
// ReceivedOpenConnection" built through two temporaries (the strings'
// allocator bytes are the flag's byte: the original reuses its argument
// slot), CReparseError(message, true) 0x600a90. The message string is
// destroyed (~string 0x401b60: erase, then _Tidy) by the original's unwinding after the throw, by ours just
// before it (nothing else happens between). Known difference: a throwing
// CReparseError constructor leaks the block and the string (the original's
// EH frame frees them).
// Purpose: The player's side of the connection reported an "open
// connection" (probably): accepts it while opening, otherwise restarts the
// connection and throws a reparse error so the caller starts over.
std::uint32_t __fastcall Lobby_CPlayerProtocol_ReceivedOpenConnection(void* self, void* /*edx*/, std::uint32_t value,
                                                                     std::uint32_t flag) {
    PlayerState* const p = static_cast<PlayerState*>(self);
    const auto flagByte = static_cast<std::uint8_t>(flag);
    if (p->state == kStateOpening) {
        if (flagByte == 0) {
            return 0;
        }
        p->state = kStateOpen;
        p->unk2a4 = value;
        return value;
    }
    if (value == p->unk2a4) {
        return value;
    }
    using NotifyFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                                std::uint32_t c);
    const auto* vtable = reinterpret_cast<const NotifyFn*>(static_cast<std::uintptr_t>(
        *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(p->connection))));
    vtable[kConnectionNotifySlot](p->connection, nullptr, p->blockArg280, kConnectionNotifyArg2,
                                  kConnectionNotifyArg3);
    S3RE_CALL(kReset, Lobby_CPlayerProtocol_Reset)(self, nullptr);
    S3RE_CALL(kAnswer, Lobby_CPlayerProtocol_Answer)(self, nullptr, 1, value);
    void* const block = msvc6::GameOperatorNew(kReparseErrorSize);
    std::uint32_t error = 0;
    msvc6::String message{};
    if (block != nullptr) {
        message.allocator = flagByte;
        msvc6::String_Tidy(&message, nullptr, 0);
        msvc6::String text{};
        text.allocator = flagByte;
        msvc6::String_Tidy(&text, nullptr, 0);
        const char* const name = texts::kReceivedOpenConnection.c_str();
        msvc6::String_AssignChars(&text, nullptr, name, static_cast<std::uint32_t>(std::strlen(name)));
        msvc6::String copy{};
        copy.allocator = flagByte;
        msvc6::String_Tidy(&copy, nullptr, 0);
        msvc6::String_AssignSubstr(&copy, nullptr, &text, 0, 0xFFFFFFFFu);
        msvc6::String_AssignSubstr(&message, nullptr, &copy, 0, g_stringNpos);
        msvc6::String_Tidy(&copy, nullptr, 1);
        msvc6::String_Tidy(&text, nullptr, 1);
        error = Address(S3RE_CALL(kReparseErrorConstruct, Lobby_CReparseError_Construct)(
            block, nullptr, reinterpret_cast<const msvc6::String*>(&message), 1));
        msvc6::String_Destroy(&message, nullptr);  // ~string 0x401b60, as the original's unwinding
    }
    using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t throwInfo);
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(
        &error, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(throw_info::kCReparseErrorPointer)));
    return 0;  // not reached
}

// CPlayerProtocol::ReceivedCloseConnection (0x00606050, session-r17, our
// name): () the state must be 3 or 5 ("(state == iStateOpen) || (state ==
// iStateCloseMe)", line 1508: CheckFailed, never returns; so 3 is the open
// state and 5 "close me"). State 3: CheckIdle (0x606310), state 4, the
// connection's slot 5 (key, 0, 0) (EAX: its). State 5: the byte +0x1a0 =
// 0, state 6 (EAX 5).
// Purpose: The player closed the connection (probably): an open
// connection waits for the idle check and tells the connection; one this
// side asked to close is finished.
std::uint32_t __fastcall Lobby_CPlayerProtocol_ReceivedCloseConnection(void* self, void* /*edx*/) {
    PlayerState* const p = static_cast<PlayerState*>(self);
    if (p->state != kStateOpen && p->state != kStateCloseMe) {
        protocol::CheckFailed(texts::kStateOpenOrCloseMe, kStateOpenCheckLine);
    }
    if (p->state == kStateOpen) {
        S3RE_CALL(kCheckIdle, Lobby_CPlayerProtocol_CheckIdle)(self, nullptr);
        p->state = kStateClosedByPeer;
        using NotifyFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                                    std::uint32_t c);
        const auto* vtable = reinterpret_cast<const NotifyFn*>(static_cast<std::uintptr_t>(
            *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(p->connection))));
        return vtable[kConnectionNotifySlot](p->connection, nullptr, p->blockArg280, 0, 0);
    }
    const std::int32_t state = p->state;
    if (state == kStateCloseMe) {
        p->closeRequested = 0;
        p->state = kStateClosed;
    }
    return static_cast<std::uint32_t>(state);
}

// Purpose: Answers a player's request to open a connection (probably):
// accepting queues the "open connection" message, refusing only records it.
std::uint32_t __fastcall Lobby_CPlayerProtocol_Answer(void* self, void* /*edx*/, std::uint32_t accept,
                                                      std::uint32_t value) {
    PlayerState* const p = static_cast<PlayerState*>(self);
    if (p->state != kStateIdle) {
        return static_cast<std::uint32_t>(p->state);
    }
    const std::uint32_t reset = S3RE_CALL(kReset, Lobby_CPlayerProtocol_Reset)(self, nullptr);
    const auto accepted = static_cast<std::uint8_t>(accept);
    p->unk29c = accepted;
    if (accepted == 0) {
        p->state = kStateOpen;
        return reset & ~0xFFu;
    }
    p->unk2a4 = value;
    std::uint32_t message[5];  // Lobby::CLMOpenConnection (a CLMGeneric)
    const std::uint32_t built =
        S3RE_CALL(kOpenConnectionConstruct, Lobby_CLMOpenConnection_Construct)(message, nullptr, p->randomId);
    InsertMessage(&p->sendQueue, static_cast<std::int32_t>(p->sendQueue.length), built);
    const std::uint32_t result = S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(message, nullptr);
    p->state = kStateAnswered;
    return result;
}

// Purpose: Sends the player a block acknowledging the ids received
// (probably) and naming the next id expected.
std::uint32_t __fastcall Lobby_CPlayerProtocol_SendAcknowledgements(void* self, void* /*edx*/) {
    PlayerState* const p = static_cast<PlayerState*>(self);
    std::uint8_t block[0x24];        // Lobby::CLMMessageBlock
    std::uint32_t acknowledge[5];    // Lobby::CLMAcknowledgeMessages
    std::uint32_t minMissing[5];     // Lobby::CLMMinMissingAcknowledge
    S3RE_CALL(kMessageBlockConstruct, Lobby_CLMMessageBlock_Construct)(block, nullptr, p->blockArg280, 0);
    S3RE_CALL(kAcknowledgeConstruct, Lobby_CLMAcknowledgeMessages_Construct)(acknowledge, nullptr);
    S3RE_CALL(kMinMissingConstruct, Lobby_CLMMinMissingAcknowledge_Construct)(minMissing, nullptr, 0);
    S3RE_CALL(kAppendMessageId, Lobby_CLMMessageBlock_AppendMessageId)(block, nullptr, p->unk274);
    watcom::VectorBase* const pending = &p->pending;
    if (pending->length != 0) {
        for (std::uint32_t i = 0; i < pending->length; ++i) {
            const std::uint32_t at = watcom::CheckedIndex(pending, static_cast<std::int32_t>(i), [pending] {
                return S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(
                    reinterpret_cast<watcom::PtrVector*>(pending), nullptr, 1);
            });
            S3RE_CALL(kWriteDword, Lobby_CLMGeneric_WriteDword)(
                acknowledge, nullptr,
                reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(pending->data))[at]);
        }
        S3RE_CALL(kAppendMessage, Lobby_CLMMessageBlock_AppendMessage)(block, nullptr, acknowledge);
    }
    S3RE_CALL(kWriteDword, Lobby_CLMGeneric_WriteDword)(minMissing, nullptr, p->unk198 + 1);
    S3RE_CALL(kAppendMessage, Lobby_CLMMessageBlock_AppendMessage)(block, nullptr, minMissing);
    const auto* connectionVtable =
        *reinterpret_cast<const std::uint32_t* const*>(static_cast<std::uintptr_t>(p->connection));
    reinterpret_cast<Fn1>(static_cast<std::uintptr_t>(connectionVtable[0]))(p->connection, nullptr, Address(block));
    S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(minMissing, nullptr);
    S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(acknowledge, nullptr);
    return S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy)(block, nullptr);
}

// Purpose: Packs the queued messages into one numbered block, keeps the
// block until it is acknowledged (probably) and empties the queue.
std::uint32_t __fastcall Lobby_CPlayerProtocol_SendQueuedMessages(void* self, void* /*edx*/, std::uint32_t value) {
    PlayerState* const p = static_cast<PlayerState*>(self);
    std::uint8_t block[0x24];  // Lobby::CLMMessageBlock
    S3RE_CALL(kMessageBlockConstruct, Lobby_CLMMessageBlock_Construct)(block, nullptr, p->blockArg280, 0);
    ++p->unk274;
    S3RE_CALL(kAppendMessageId, Lobby_CLMMessageBlock_AppendMessageId)(block, nullptr, p->unk274);
    S3RE_CALL(kSetSent, Lobby_CLMMessageBlock_SetSent)(block, nullptr, value);
    watcom::VectorBase* const queue = &p->sendQueue;
    if (queue->length != 0) {
        for (std::uint32_t i = 0; i < queue->length; ++i) {
            const std::uint32_t checked = S3RE_CALL(kMessageIndexCheck, watcom::LobbyMessageVector_IndexCheck)(
                reinterpret_cast<watcom::VectorBase*>(queue), nullptr, i);
            S3RE_CALL(kGetId, Lobby_CLMGeneric_GetId)(
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(queue->data + checked * kGenericSize)),
                nullptr);
            const std::uint32_t at = watcom::CheckedIndex(queue, static_cast<std::int32_t>(i), [queue] {
                return S3RE_CALL(kMessageVectorClampResize, Lobby_MessageVector_Resize_60b1c0)(queue, nullptr, 1);
            });
            S3RE_CALL(kAppendMessage, Lobby_CLMMessageBlock_AppendMessage)(
                block, nullptr,
                reinterpret_cast<const void*>(static_cast<std::uintptr_t>(queue->data + at * kGenericSize)));
        }
    }
    S3RE_CALL(kMessageVectorResize, watcom::LobbyMessageVector_BareResize)(
        reinterpret_cast<watcom::VectorBase*>(queue), nullptr, 0);
    queue->length = 0;
    struct {
        std::uint32_t key;
        std::uint8_t block[0x24];
    } sent;
    sent.key = p->unk274;
    S3RE_CALL(kMessageBlockCopy, Lobby_CLMMessageBlock_Copy)(sent.block, nullptr, Address(block));
    S3RE_CALL(kSkipListInsert, watcom::WCSkipNonTempBase_BaseInsert)(&p->sendConnection, nullptr, Address(&sent));
    S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy)(sent.block, nullptr);
    const std::uint32_t pending[2] = {p->unk274, 0};
    S3RE_CALL(kSkipListInsert, watcom::WCSkipNonTempBase_BaseInsert)(p->skipList0c0, nullptr, Address(pending));
    p->unk298 += S3RE_CALL(kBlockSize601550, Lobby_CLMMessageBlock_GetSize)(block, nullptr);
    return S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy)(block, nullptr);
}

// Purpose: Takes a message block received from a player: answers whether
// the caller may handle it now; blocks that arrive ahead of their turn are
// kept in the player's dictionary.
std::uint32_t __fastcall Lobby_CPlayerProtocol_ReceiveBlock(void* self, void* /*edx*/, std::uint32_t block,
                                                            std::uint32_t flag) {
    PlayerState* const p = static_cast<PlayerState*>(self);
    std::uint32_t id = S3RE_CALL(kFirstMessageId, Lobby_CLMMessageBlock_FirstMessageId)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(block)), nullptr);
    S3RE_CALL(kSetTimer, Lobby_CPlayerProtocol_SetTimer_6062f0)(self, nullptr, Now());
    if (id == 0) {
        return 1;
    }
    if (Al(S3RE_CALL(kIsClosedOrIdle, Lobby_CPlayerProtocol_IsClosedOrIdle)(self, nullptr)) != 0) {
        return 0;
    }
    if (static_cast<std::uint8_t>(flag) != 0) {
        p->closeRequested = 1;
        return 1;
    }
    if (p->state == kStateOpening && id != kOpeningId) {
        return 0;
    }
    if (p->pendingBlocks == 0) {
        return S3RE_CALL(kTakeInSequence, Lobby_CPlayerProtocol_TakeInSequence)(self, nullptr, id);
    }
    if (Al(S3RE_CALL(kTakeInSequence, Lobby_CPlayerProtocol_TakeInSequence)(self, nullptr, id)) != 0) {
        S3RE_CALL(kDictInsert, Lobby_MessageBlockDict_Insert)(p->blocks, nullptr, Address(&id), block);
        if (p->pendingBlocks <= id) {
            p->pendingBlocks = id;
        }
    }
    return 0;
}

// Purpose: Hands out the next held-back message block when it is the one
// in sequence (and forgets the held-back state when none is left).
std::uint32_t __fastcall Lobby_CPlayerProtocol_TakeNextBlock(void* self, void* /*edx*/, std::uint32_t out) {
    PlayerState* const p = static_cast<PlayerState*>(self);
    BlockIterator it{vtables::kWCValSkipListDictIter_MessageBlock, 0, Address(p->blocks), 0, 0};
    std::uint8_t taken = 0;
    if (p->pendingBlocks == 0) {
        return taken;
    }
    // ++it from the start (the dictionary is never null here).
    it.node = reinterpret_cast<const SkipListHead*>(
                  static_cast<std::uintptr_t>(*reinterpret_cast<const std::uint32_t*>(p->blocks + kDictHeadOffset)))
                  ->first;
    std::uint32_t key = 0;
    if (it.node == 0) {
        it.atEnd = 1;
    } else {
        key = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(it.node - kNodeKeyOffset));
    }
    if (p->nextReceived >= key) {
        std::uint8_t value[0x24];
        S3RE_CALL(kBlockAssign, Lobby_CLMMessageBlock_Assign)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(out)), nullptr,
            reinterpret_cast<const void*>(static_cast<std::uintptr_t>(
                S3RE_CALL(kIteratorValue, Lobby_MessageBlockIterator_Value)(&it, nullptr, Address(value)))));
        S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy)(value, nullptr);
        taken = 1;
        std::uint32_t* const removeKey = reinterpret_cast<std::uint32_t*>(p->blocks + kDictRemoveKeyOffset);
        *removeKey = S3RE_CALL(kFirstMessageId, Lobby_CLMMessageBlock_FirstMessageId)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(out)), nullptr);
        S3RE_CALL(kSkipListRemove, watcom::WCSkipNonTempBase_BaseRemove)(p->blocks, nullptr, Address(removeKey));
    }
    if (p->nextReceived >= p->pendingBlocks && p->blockCount == 0) {
        p->pendingBlocks = 0;
    }
    return taken;
}

// Purpose: Whether every message of a list has the id 0 or 1 (probably:
// only connection messages).
std::uint32_t __fastcall Lobby_MessagesHaveOnlyIds0And1(void* /*self*/, void* /*edx*/, std::uint32_t messages) {
    auto* const list = reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(messages));
    std::uint8_t result = 1;
    const auto resizeOne = [list] {
        return S3RE_CALL(kMessageVectorResize, watcom::LobbyMessageVector_BareResize)(
            reinterpret_cast<watcom::VectorBase*>(list), nullptr, 1);
    };
    const auto idAt = [list, &resizeOne](std::uint32_t i) {
        const std::uint32_t at = watcom::CheckedIndex(list, static_cast<std::int32_t>(i), resizeOne);
        return Al(S3RE_CALL(kGetId, Lobby_CLMGeneric_GetId)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(list->data + at * kGenericSize)), nullptr));
    };
    for (std::uint32_t i = 0; i < list->length; ++i) {
        if (idAt(i) != 1 && idAt(i) != 0) {
            result = 0;
        }
    }
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): a CPlayerProtocol at scene 0x100 with random bytes
// (state 0..8, +0x244 / +0x194 small, the dictionary's head and first node
// in the scene); the callees are recording stubs with random results, the
// CRT's rand seeded the same for both runs, timeGetTime a counter. The
// message list of 0x608080 at 0x800 with its block at 0xa00 (the fake
// vtable; the length small or 0). Compared: AL (callers read only AL; Reset
// the whole EAX), the scene, the heap and all calls.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kSelf = 0x100;
constexpr std::size_t kList = 0x800;
constexpr std::size_t kListBlock = 0xa00;
constexpr std::size_t kHead = 0xc00;
constexpr std::size_t kNode = 0xc40;
constexpr std::uintptr_t kCrtSrand = 0x0061f7f5;

std::uint32_t g_clock = 0;
std::uint32_t __stdcall FakeTimeGetTime() { return g_clock += 7; }

struct Op {
    const char* name;
    std::uintptr_t original;
    std::uintptr_t ours;
    int args;
    std::uint32_t eaxMask;
};

template <typename Fn>
std::uintptr_t Raw(Fn fn) {
    return reinterpret_cast<std::uintptr_t>(fn);
}

// Wrong versions: Reset forgets the timeout; TakeNextBlock compares the key
// with > instead of >=.
std::uint32_t __fastcall WrongReset(void* self, void* edx) {
    const std::uint32_t timeout = static_cast<PlayerState*>(self)->timeout;
    const std::uint32_t result = Lobby_CPlayerProtocol_Reset(self, edx);
    static_cast<PlayerState*>(self)->timeout = timeout;
    return result;
}

std::uint32_t __fastcall WrongTake(void* self, void* edx, std::uint32_t out) {
    PlayerState* const p = static_cast<PlayerState*>(self);
    --p->nextReceived;
    const std::uint32_t result = Lobby_CPlayerProtocol_TakeNextBlock(self, edx, out);
    ++p->nextReceived;
    return result;
}

std::vector<Op> Ops(bool wrong) {
    return {
        {"Reset", Raw(Original_Lobby_CPlayerProtocol_Reset),
         wrong ? Raw(&WrongReset) : Raw(&Lobby_CPlayerProtocol_Reset), 0, 0xFFFFFFFFu},
        {"ReceiveBlock", Raw(Original_Lobby_CPlayerProtocol_ReceiveBlock), Raw(&Lobby_CPlayerProtocol_ReceiveBlock), 2,
         0xFFu},
        {"TakeNextBlock", Raw(Original_Lobby_CPlayerProtocol_TakeNextBlock),
         wrong ? Raw(&WrongTake) : Raw(&Lobby_CPlayerProtocol_TakeNextBlock), 1, 0xFFu},
        {"OnlyIds0And1", Raw(Original_Lobby_MessagesHaveOnlyIds0And1), Raw(&Lobby_MessagesHaveOnlyIds0And1), 1, 0xFFu},
        {"Open", Raw(Original_Lobby_CPlayerProtocol_Open), Raw(&Lobby_CPlayerProtocol_Open), 0, 0xFFFFFFFFu},
        {"SendAcks", Raw(Original_Lobby_CPlayerProtocol_SendAcknowledgements),
         Raw(&Lobby_CPlayerProtocol_SendAcknowledgements), 0, 0xFFFFFFFFu},
        {"SendQueued", Raw(Original_Lobby_CPlayerProtocol_SendQueuedMessages),
         Raw(&Lobby_CPlayerProtocol_SendQueuedMessages), 1, 0xFFFFFFFFu},
        {"Answer", Raw(Original_Lobby_CPlayerProtocol_Answer), Raw(&Lobby_CPlayerProtocol_Answer), 2, 0xFFFFFFFFu},
        {"Close", Raw(Original_Lobby_CPlayerProtocol_Close), Raw(&Lobby_CPlayerProtocol_Close), 0, 0xFFFFFFFFu},
        {"ReceivedClose", Raw(Original_Lobby_CPlayerProtocol_ReceivedCloseConnection),
         Raw(&Lobby_CPlayerProtocol_ReceivedCloseConnection), 0, 0xFFFFFFFFu},
        // ReceivedOpenConnection: AL only (the state-1 path without the
        // flag leaves the original's SEH frame pointer in the upper bytes).
        {"ReceivedOpen", Raw(Original_Lobby_CPlayerProtocol_ReceivedOpenConnection),
         Raw(&Lobby_CPlayerProtocol_ReceivedOpenConnection), 2, 0xFFu},
    };
}

std::uint32_t g_args[2];
std::uint32_t g_srand = 0;

void Setup(test::Rng& rng, const Op& op) {
    using test::scene::Put32;
    using test::scene::SceneAt;
    PlayerState* const p = reinterpret_cast<PlayerState*>(test::scene::ScenePtr(kSelf));
    p->state = static_cast<std::int32_t>(rng.Below(9));
    p->pendingBlocks = rng.Chance(1, 3) ? 0 : rng.Below(8);
    p->nextReceived = rng.Below(8);
    if (rng.Chance(1, 2)) {
        p->blockCount = 0;
    }
    const std::uint32_t head = SceneAt(kHead);
    std::memcpy(p->blocks + kDictHeadOffset, &head, 4);
    Put32(kHead, rng.Chance(1, 4) ? 0 : SceneAt(kNode + kNodeKeyOffset));
    Put32(kNode, rng.Chance(1, 8) ? rng.Next32() : rng.Below(10));  // the first node's key
    g_args[0] = op.args == 2 ? SceneAt(0x900) : SceneAt(0x980);
    g_args[1] = rng.Chance(1, 2) ? rng.Next32() : (rng.Chance(1, 4) ? 1u : 0u);
    if (std::strcmp(op.name, "OnlyIds0And1") == 0) {
        g_args[0] = SceneAt(kList);
        const std::uint32_t capacity = rng.Chance(1, 4) ? 0 : rng.Below(6);
        Put32(kList, test::scene::ThisVtableAddress());
        Put32(kList + 8, SceneAt(kListBlock));
        Put32(kList + 0xc, capacity);
        Put32(kList + 0x10, rng.Below(capacity + 1));
        Put32(kList + 0x14, rng.Chance(1, 4) ? 0 : rng.Below(6));
        for (std::uint32_t k = 0; k < 8; ++k) {
            Put32(kListBlock + k * kGenericSize, test::scene::ThisVtableAddress());
        }
    }
    if (std::strcmp(op.name, "SendQueued") == 0) {
        const std::uint32_t capacity = rng.Below(6);
        p->sendQueue.vtable = test::scene::ThisVtableAddress();
        p->sendQueue.data = SceneAt(kListBlock);
        p->sendQueue.capacity = capacity;
        p->sendQueue.length = rng.Chance(1, 3) ? 0 : rng.Below(7);
        g_args[0] = rng.Next32();
    }
    if (std::strcmp(op.name, "SendAcks") == 0) {
        const std::uint32_t capacity = rng.Below(6);
        p->pending.vtable = test::scene::ThisVtableAddress();
        p->pending.data = SceneAt(kListBlock);
        p->pending.capacity = capacity;
        p->pending.length = rng.Chance(1, 3) ? 0 : rng.Below(7);
        p->connection = SceneAt(0xe00);
        Put32(0xe00, test::scene::ThisVtableAddress());
    }
    if (std::strcmp(op.name, "Answer") == 0) {
        g_args[0] = rng.Chance(1, 2) ? 0x100u * rng.Below(4) : rng.Next32();
        if (rng.Chance(2, 3)) {
            p->state = 0;
        }
    }
    if (std::strcmp(op.name, "ReceivedOpen") == 0) {
        g_args[0] = rng.Next32();
        if (rng.Chance(1, 3)) {
            p->state = kStateOpening;
        } else if (rng.Chance(1, 3)) {
            p->unk2a4 = g_args[0];
        }
        p->connection = SceneAt(0xe00);
        Put32(0xe00, test::scene::ThisVtableAddress());
    }
    if (std::strcmp(op.name, "ReceivedClose") == 0) {
        if (rng.Chance(5, 6)) {
            p->state = rng.Chance(1, 2) ? kStateOpen : kStateCloseMe;
        }
        p->connection = SceneAt(0xe00);
        Put32(0xe00, test::scene::ThisVtableAddress());
    }
    if (std::strcmp(op.name, "Close") == 0 && rng.Chance(3, 4)) {
        p->state = rng.Chance(1, 2) ? kStateOpen : kStateClosedByPeer;
    }
    if (std::strcmp(op.name, "Open") == 0 || std::strcmp(op.name, "Answer") == 0 ||
        std::strcmp(op.name, "Close") == 0) {
        const std::uint32_t capacity = rng.Below(6);
        p->sendQueue.data = SceneAt(kListBlock);
        p->sendQueue.capacity = capacity;
        p->sendQueue.filled = static_cast<std::int32_t>(rng.Below(capacity + 1));
        p->sendQueue.length = rng.Chance(1, 3) ? capacity : rng.Below(capacity + 1);
        p->sendQueue.grow = rng.Chance(1, 3) ? 0 : (rng.Chance(1, 4) ? 0xFFFFFFFFu : rng.Below(4));
    }
    g_srand = rng.Next32();
}

int Compare(test::Context& ctx, bool wrong, int cases) {
    const std::vector<Op> ops = Ops(wrong);
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(0x00, 1);
    test::scene::ThisSlot(0x04, 1);
    test::scene::ThisSlot(0x14, 3);
    state.thisResult = [](int, std::uint32_t, std::uint32_t*) { return test::scene::Current().rng.Next32(); };
    const auto random = [](CGameData*, std::uint32_t, const std::uint32_t*) {
        test::Rng& r = test::scene::Current().rng;
        return r.Chance(1, 3) ? 0u : (r.Chance(1, 2) ? 1u : r.Next32());
    };
    const auto smallId = [](CGameData*, std::uint32_t, const std::uint32_t*) {
        test::Rng& r = test::scene::Current().rng;
        return r.Chance(1, 8) ? r.Next32() : r.Below(9);
    };
    const auto self = [](CGameData* world, std::uint32_t ecx, const std::uint32_t*) {
        return ecx + static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world));
    };
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        const Op& op = ops[rng.Below(static_cast<std::uint32_t>(ops.size()))];
        rng.Fill(state.scene, test::scene::kSceneBytes);
        Setup(rng, op);
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        const auto run = [&](std::uintptr_t fn) {
            test::CalleeStubs stubs;
            stubs.Install<1, kMessageVectorResize>(random);
            stubs.Install<0, kSkipListClear>(random);
            stubs.Install<1, kPtrVectorResize>(random);
            stubs.Install<0, kFirstMessageId>(smallId);
            stubs.Install<1, kSetTimer>(random);
            stubs.Install<0, kIsClosedOrIdle>(random);
            stubs.Install<1, kTakeInSequence>(random);
            stubs.Install<2, kDictInsert>(random);
            stubs.Install<1, kIteratorValue>(
                [](CGameData*, std::uint32_t, const std::uint32_t* args) { return args[0]; });
            stubs.Install<1, kBlockAssign>(self);
            stubs.Install<0, kBlockDestroy>(random);
            stubs.Install<1, kSkipListRemove>(random);
            stubs.Install<0, kGetId>(smallId);
            if (std::strcmp(op.name, "Open") == 0 || std::strcmp(op.name, "Answer") == 0) {
                stubs.Install<0, kReset>(random);
            }
            stubs.Install<1, kOpenConnectionConstruct>(self);
            stubs.Install<0, kCloseConnectionConstruct>(self);
            stubs.Install<2, kReparseErrorConstruct>(self);
            stubs.Install<0, kCheckIdle>(random);
            if (std::strcmp(op.name, "ReceivedOpen") == 0) {
                stubs.Install<0, kReset>(random);
                stubs.Install<2, kAnswer>(random);
            }
            stubs.Install<1, kGenericCopy>(self);
            stubs.Install<1, kMemoryBlockAssign>(self);
            stubs.Install<0, kGenericDestroy>(random);
            stubs.Install<2, kMessageBlockConstruct>(self);
            stubs.Install<0, kAcknowledgeConstruct>(self);
            stubs.Install<1, kMinMissingConstruct>(self);
            stubs.Install<1, kAppendMessageId>(random);
            stubs.Install<1, kWriteDword>(random);
            stubs.Install<1, kAppendMessage>(random);
            stubs.Install<1, kSetSent>(random);
            stubs.Install<1, kMessageBlockCopy>(self);
            stubs.Install<1, kMessageIndexCheck>([](CGameData*, std::uint32_t, const std::uint32_t* args) {
                return args[0] < 6 ? args[0] : 0u;
            });
            stubs.Install<1, kMessageVectorClampResize>(random);
            stubs.Install<1, kSkipListInsert>(random);
            stubs.Install<0, kBlockSize601550>(random);
            const auto patch = reinterpret_cast<std::uintptr_t>(&FakeTimeGetTime);
            test::PatchBytes(g_importTimeGetTime.address(), &patch, 4);
            g_clock = 1000;
            const test::scene::Result result = test::scene::Run(
                initial.data(), options,
                [&] {
                    S3RE_CALL(kCrtSrand, msvc6::Crt_srand)(g_srand);
                    void* const object = test::scene::ScenePtr(kSelf);
                    switch (op.args) {
                        case 0:
                            return reinterpret_cast<ThisFn>(fn)(object, nullptr);
                        case 1:
                            return reinterpret_cast<This1Fn>(fn)(object, nullptr, g_args[0]);
                        default:
                            return reinterpret_cast<This2Fn>(fn)(object, nullptr, g_args[0], g_args[1]);
                    }
                },
                &stubs);
            test::UnpatchBytes(g_importTimeGetTime.address());
            return result;
        };
        test::scene::Result a = run(op.original);
        test::scene::Result b = run(op.ours);
        if (std::strcmp(op.name, "ReceivedClose") == 0 && a.caught.threw && b.caught.threw) {
            // The failed check: the original's unwinding frees the two
            // message strings, ours leaves them (known-differences.md,
            // "Lobby protocol checks"): the heap and its log not compared.
            a.log.clear();
            b.log.clear();
            b.heap = a.heap;
        }
        if (!test::scene::Same(ctx, a, b, op.eaxMask, op.name, i)) {
            ++failures;
        }
    }
    state.thisResult = nullptr;
    return failures;
}

}  // namespace

S3RE_TEST(LobbyProtocolPlayerState_MatchOriginal) {
    Compare(ctx, false, 6000);
}

S3RE_TEST(LobbyProtocolPlayerState_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, true, 600) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

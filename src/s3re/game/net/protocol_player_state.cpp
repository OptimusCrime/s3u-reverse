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

#include "game/net/lobby_errors_layout.h"
#include "game/framework/game_new.h"
#include "game/framework/virtuals.h"
#include "game/graphics/gfx_records.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/protocol.h"
#include "game/net/protocol_layout.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/clock.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/skip_list.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall LobbyMessageVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t n);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall LobbyMessageVector_IndexCheck(::s3re::watcom::VectorBase* self, void*,
                                                       std::int32_t index);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom
namespace s3re::game {
lobby_protocol::TimeStamp* __fastcall Lobby_CTimeStamp_Construct(lobby_protocol::TimeStamp* self, void*,
                                                                 std::uint32_t t);  // game/net/protocol_players.cpp
lobby_protocol::TimeStamp* __fastcall Lobby_CTimeStamp_Now(lobby_protocol::TimeStamp* self, void*);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CTimeStamp_Since(const lobby_protocol::TimeStamp* self, void*,
                                                std::uint32_t t);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CTimeStamp_Set(lobby_protocol::TimeStamp* self, void*,
                                              std::uint32_t t);  // game/net/protocol_players.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMOpenConnection_Construct(s3re::game::framework::CLMGeneric* self, void*,
                                                           std::uint32_t value);  // game/net/protocol_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMCloseConnection_Construct(s3re::game::framework::CLMGeneric* self, void*);  // game/net/protocol_messages.cpp
s3re::game::lobby::CReparseError* __fastcall Lobby_CReparseError_Construct(s3re::game::lobby::CReparseError* self, void*, const ::s3re::msvc6::String* msg,
                                               std::uint32_t mostDerived);  // game/framework/win32_exceptions.cpp
void __fastcall Lobby_CPlayerProtocol_CheckIdle(lobby_protocol::PlayerProtocol* self, void* edx);  // game/net/protocol_lifetime.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMAcknowledgeMessages_Construct(s3re::game::framework::CLMGeneric* self,
                                                                void*);  // game/net/protocol_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMMinMissingAcknowledge_Construct(
    s3re::game::framework::CLMGeneric* self, void*, std::uint32_t value);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_MessageVector_Resize_60b1c0(s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t x);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_GetSize(framework::CLMMessageBlock* self, void* edx);  // game/net/protocol_lifetime.cpp
std::uint32_t __fastcall Lobby_MessageBlockDict_Insert(lobby_protocol::MessageBlockDict* self, void*, const std::uint32_t* key,
                                                       s3re::game::framework::CLMMessageBlock* value);  // game/net/protocol_index.cpp
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_MessageBlockIterator_Value(const s3re::watcom::SkipListIterBase* self, void*,
                                                          s3re::game::framework::CLMMessageBlock* result);  // game/net/protocol_index.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
std::uint32_t __cdecl Crt_rand();                                           // msvc6/crt_random.cpp
void __cdecl Crt_srand(std::uint32_t seed);                                 // msvc6/crt_random.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using lobby_protocol::BlockIterator;
using lobby_protocol::PlayerProtocol;

constexpr std::uintptr_t kMessageVectorResize = 0x0060a1d0;
constexpr std::uintptr_t kSkipListClear = 0x0060bd80;
constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;
constexpr std::uintptr_t kStampConstruct = 0x00609900;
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
constexpr std::uint32_t kReparseErrorSize = sizeof(lobby::CReparseError);  // 0x18
constexpr std::uint32_t kConnectionNotifyArg2 = 1;
constexpr std::uint32_t kConnectionNotifyArg3 = 2;
constexpr std::uintptr_t kCheckIdle = 0x00606310;               // CPlayerProtocol::CheckIdle (ours)
constexpr std::int32_t kStateOpenCheckLine = 1508;              // protocol.cpp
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
constexpr std::uint32_t kGenericSize = 0x14;

std::uint32_t Now() {
    return Milliseconds();
}

std::uint8_t Al(std::uint32_t eax) { return static_cast<std::uint8_t>(eax & 0xFF); }

}  // namespace

void __fastcall Lobby_CPlayerProtocol_Reset(lobby_protocol::PlayerProtocol* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_ReceiveBlock(lobby_protocol::PlayerProtocol* self, void* edx, s3re::game::framework::CLMMessageBlock* block,
                                                            std::uint32_t flag);
std::uint32_t __fastcall Lobby_CPlayerProtocol_TakeNextBlock(lobby_protocol::PlayerProtocol* self, void* edx, s3re::game::framework::CLMMessageBlock* out);
std::uint32_t __fastcall Lobby_MessagesHaveOnlyIds0And1(void* self, void* edx, s3re::game::lobby_protocol::MessageVector* messages);
void __fastcall Lobby_CPlayerProtocol_Open(lobby_protocol::PlayerProtocol* self, void* edx);
void __fastcall Lobby_CPlayerProtocol_SendAcknowledgements(lobby_protocol::PlayerProtocol* self, void* edx);
void __fastcall Lobby_CPlayerProtocol_SendQueuedMessages(lobby_protocol::PlayerProtocol* self, void* edx, std::uint32_t value);
void __fastcall Lobby_CPlayerProtocol_Answer(lobby_protocol::PlayerProtocol* self, void* edx, std::uint32_t accept, std::uint32_t value);
std::uint32_t __fastcall Lobby_CPlayerProtocol_Close(lobby_protocol::PlayerProtocol* self, void* edx);
void __fastcall Lobby_CPlayerProtocol_ReceivedCloseConnection(lobby_protocol::PlayerProtocol* self, void* edx);
void __fastcall Lobby_CPlayerProtocol_ReceivedOpenConnection(lobby_protocol::PlayerProtocol* self, void* edx, std::uint32_t value,
                                                                     std::uint32_t flag);

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using This1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using This2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);

S3RE_HOOK(0x006042e0, Lobby_CPlayerProtocol_Reset,decltype(&Lobby_CPlayerProtocol_Reset), Original_Lobby_CPlayerProtocol_Reset,
          Lobby_CPlayerProtocol_Reset);
S3RE_HOOK(0x00605970, Lobby_CPlayerProtocol_ReceiveBlock, decltype(&Lobby_CPlayerProtocol_ReceiveBlock), Original_Lobby_CPlayerProtocol_ReceiveBlock,
          Lobby_CPlayerProtocol_ReceiveBlock);
S3RE_HOOK(0x00605840, Lobby_CPlayerProtocol_TakeNextBlock, decltype(&Lobby_CPlayerProtocol_TakeNextBlock), Original_Lobby_CPlayerProtocol_TakeNextBlock,
          Lobby_CPlayerProtocol_TakeNextBlock);
S3RE_HOOK(0x00604420, Lobby_CPlayerProtocol_Open,decltype(&Lobby_CPlayerProtocol_Open), Original_Lobby_CPlayerProtocol_Open,
          Lobby_CPlayerProtocol_Open);
S3RE_HOOK(0x006045c0, Lobby_CPlayerProtocol_Answer,decltype(&Lobby_CPlayerProtocol_Answer), Original_Lobby_CPlayerProtocol_Answer,
          Lobby_CPlayerProtocol_Answer);
S3RE_HOOK(0x00604e70, Lobby_CPlayerProtocol_SendAcknowledgements,decltype(&Lobby_CPlayerProtocol_SendAcknowledgements),
          Original_Lobby_CPlayerProtocol_SendAcknowledgements, Lobby_CPlayerProtocol_SendAcknowledgements);
S3RE_HOOK(0x00604ff0, Lobby_CPlayerProtocol_SendQueuedMessages,decltype(&Lobby_CPlayerProtocol_SendQueuedMessages),
          Original_Lobby_CPlayerProtocol_SendQueuedMessages, Lobby_CPlayerProtocol_SendQueuedMessages);
S3RE_HOOK(0x00604790, Lobby_CPlayerProtocol_Close, decltype(&Lobby_CPlayerProtocol_Close), Original_Lobby_CPlayerProtocol_Close,
          Lobby_CPlayerProtocol_Close);
S3RE_HOOK(0x00605e90, Lobby_CPlayerProtocol_ReceivedOpenConnection,decltype(&Lobby_CPlayerProtocol_ReceivedOpenConnection),
          Original_Lobby_CPlayerProtocol_ReceivedOpenConnection, Lobby_CPlayerProtocol_ReceivedOpenConnection);
S3RE_HOOK(0x00606050, Lobby_CPlayerProtocol_ReceivedCloseConnection,decltype(&Lobby_CPlayerProtocol_ReceivedCloseConnection),
          Original_Lobby_CPlayerProtocol_ReceivedCloseConnection, Lobby_CPlayerProtocol_ReceivedCloseConnection);
S3RE_HOOK(0x00608080, Lobby_MessagesHaveOnlyIds0And1, decltype(&Lobby_MessagesHaveOnlyIds0And1), Original_Lobby_MessagesHaveOnlyIds0And1,
          Lobby_MessagesHaveOnlyIds0And1);

// Purpose: Resets a player's protocol state for a new connection: empties
// its message lists, restarts its timers, picks a new random id and the
// default timeout.
void __fastcall Lobby_CPlayerProtocol_Reset(lobby_protocol::PlayerProtocol* self, void* /*edx*/) {
    PlayerProtocol* const p = self;
    S3RE_CALL(kMessageVectorResize, watcom::LobbyMessageVector_BareResize)(
        p->sendQueue.Plain(), nullptr, 0);
    p->sendQueue.length = 0;
    p->sentBlocks.Clear();
    p->sends.Clear();
    for (lobby_protocol::IdVector* ids : {&p->acknowledgedAhead, &p->receivedAhead, &p->pending}) {
        ids->Plain()->Resize(0);
        ids->length = 0;
    }
    p->nextReceived = 0;
    p->acknowledgedInOrder = 0;
    p->acknowledged = 0;
    p->closeRequested = 0;
    p->blocks.Clear();
    p->pendingBlocks = 0;
    lobby_protocol::TimeStamp then;
    S3RE_CALL(kStampConstruct, Lobby_CTimeStamp_Construct)(&then, nullptr, p->stamp250);
    lobby_protocol::TimeStamp now;
    S3RE_CALL(kStampNow, Lobby_CTimeStamp_Now)(&now, nullptr);
    const std::uint32_t since = S3RE_CALL(kStampSince, Lobby_CTimeStamp_Since)(&now, nullptr, then.ms);
    S3RE_CALL(kStampSet, Lobby_CTimeStamp_Set)(&p->sinceStamp, nullptr, since);
    p->unk24c = 0;
    p->timer = Now();
    std::memset(p->record258.unk00, 0, sizeof(p->record258.unk00));
    p->record258.maxReceivedAhead = 0;
    p->unk274 = 0;
    p->state = 0;
    p->ackedSends = 0;
    p->maxSends = 0;
    p->ackedBytes = 0;
    p->sentBytes = 0;
    p->ackedBlocks = 0;
    p->unk29c = 0;
    p->unk2a4 = 0;
    const auto random = static_cast<std::int32_t>(S3RE_CALL(kCrtRand, msvc6::Crt_rand)());
    p->timeout = kDefaultTimeout;
    p->randomId = static_cast<std::uint32_t>(random % kRandomIdRange + 1);
}

namespace {

// The inlined WCValOrderedVector<CLMGeneric>::insertAt(index, message).
void InsertMessage(lobby_protocol::MessageVector* queue, std::int32_t index,
                   const framework::CLMGeneric* message) {
    if (index < 0) {
        index = 0;
    }
    if (queue->length == queue->capacity) {
        if (queue->grow == 0) {
            return;
        }
        const std::uint32_t n = queue->capacity + queue->grow;
        if (S3RE_CALL(kMessageVectorResize, watcom::LobbyMessageVector_BareResize)(
                queue->Plain(), nullptr, n) == 0) {
            return;
        }
        if (queue->length > n) {
            queue->length = n;
        }
    }
    const auto element = [queue](std::uint32_t i) { return queue->Elements() + i; };
    if (static_cast<std::uint32_t>(index) == queue->length) {
        if (element(index) != nullptr) {
            element(index)->CopyConstruct(message);
        }
    } else {
        framework::CLMGeneric* const end = element(queue->length);
        if (end != nullptr) {
            end->CopyConstruct(end - 1);
        }
        for (std::int32_t k = static_cast<std::int32_t>(queue->length) - 2; k >= index; --k) {
            element(k + 1)->block->Assign(element(k)->block.get());
        }
        element(index)->block->Assign(message->block.get());
    }
    ++queue->length;
    ++queue->filled;
}

}  // namespace

// Purpose: Opens the connection to a player: resets the state and queues
// the "open connection" message with the player's random id.
void __fastcall Lobby_CPlayerProtocol_Open(lobby_protocol::PlayerProtocol* self, void* /*edx*/) {
    PlayerProtocol* const p = self;
    self->Reset();
    p->unk29c = 1;
    msvc6::ObjectBytes<framework::CLMGeneric> message;  // Lobby::CLMOpenConnection (a CLMGeneric)
    framework::CLMGeneric* const built = S3RE_CALL(kOpenConnectionConstruct, Lobby_CLMOpenConnection_Construct)(
        message.get(), nullptr, p->randomId);
    InsertMessage(&p->sendQueue, static_cast<std::int32_t>(p->sendQueue.length), built);
    message->Destroy();
    p->state = kStateOpening;
}

// CPlayerProtocol::Close (0x00604790, session-r17): () only in state 3 or
// 4: a local CLMCloseConnection (0x603b40) appended to the message vector
// at +4 (insertAt(length) inlined as in Open), the local destroyed
// (0x602190); then state 3 -> 5, or 4 -> 6 with the byte +0x1a0 = 0;
// another state there (not reachable): Win32::ThrowAssertmentFailed
// ("Invalid state", protocol.cpp, 1010). EAX: the state read last.
// Purpose: Closes the connection to a player (probably): queues the "close
// connection" message and moves to the matching closed state.
std::uint32_t __fastcall Lobby_CPlayerProtocol_Close(lobby_protocol::PlayerProtocol* self, void* /*edx*/) {
    PlayerProtocol* const p = self;
    if (p->state != kStateOpen && p->state != kStateClosedByPeer) {
        return static_cast<std::uint32_t>(p->state);
    }
    msvc6::ObjectBytes<framework::CLMGeneric> message;  // Lobby::CLMCloseConnection (a CLMGeneric)
    framework::CLMGeneric* const built =
        S3RE_CALL(kCloseConnectionConstruct, Lobby_CLMCloseConnection_Construct)(message.get(), nullptr);
    InsertMessage(&p->sendQueue, static_cast<std::int32_t>(p->sendQueue.length), built);
    message->Destroy();
    const std::int32_t state = p->state;
    if (state == kStateOpen) {
        p->state = kStateCloseMe;
    } else if (state == kStateClosedByPeer) {
        p->state = kStateClosed;
        p->closeRequested = 0;
    } else {
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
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
void __fastcall Lobby_CPlayerProtocol_ReceivedOpenConnection(lobby_protocol::PlayerProtocol* self, void* /*edx*/, std::uint32_t value,
                                                                     std::uint32_t flag) {
    PlayerProtocol* const p = self;
    const auto flagByte = static_cast<std::uint8_t>(flag);
    if (p->state == kStateOpening) {
        if (flagByte == 0) {
            return;
        }
        p->state = kStateOpen;
        p->unk2a4 = value;
        return;
    }
    if (value == p->unk2a4) {
        return;
    }
    p->connection
        ->OnConnectionClosed(p->key, kConnectionNotifyArg2, kConnectionNotifyArg3);
    static_cast<lobby_protocol::PlayerProtocol*>(self)->Reset();
    self->Answer(1, value);
    lobby::CReparseError* const block = framework::AllocateObject<lobby::CReparseError>(kReparseErrorSize);
    lobby::CReparseError* error = nullptr;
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
        error = S3RE_CALL(kReparseErrorConstruct, Lobby_CReparseError_Construct)(block, nullptr, &message, 1);
        msvc6::String_Destroy(&message, nullptr);  // ~string 0x401b60, as the original's unwinding
    }
    msvc6::ThrowObject(&error, throw_info::kCReparseErrorPointer);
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
void __fastcall Lobby_CPlayerProtocol_ReceivedCloseConnection(lobby_protocol::PlayerProtocol* self, void* /*edx*/) {
    PlayerProtocol* const p = self;
    if (p->state != kStateOpen && p->state != kStateCloseMe) {
        protocol::CheckFailed(texts::kStateOpenOrCloseMe, kStateOpenCheckLine);
    }
    if (p->state == kStateOpen) {
        S3RE_CALL(kCheckIdle, Lobby_CPlayerProtocol_CheckIdle)(self, nullptr);
        p->state = kStateClosedByPeer;
        p->connection
            ->OnConnectionClosed(p->key, 0, 0);
        return;
    }
    const std::int32_t state = p->state;
    if (state == kStateCloseMe) {
        p->closeRequested = 0;
        p->state = kStateClosed;
    }
}

// Purpose: Answers a player's request to open a connection (probably):
// accepting queues the "open connection" message, refusing only records it.
void __fastcall Lobby_CPlayerProtocol_Answer(lobby_protocol::PlayerProtocol* self, void* /*edx*/, std::uint32_t accept,
                                                      std::uint32_t value) {
    PlayerProtocol* const p = self;
    if (p->state != kStateIdle) {
        return;
    }
    self->Reset();
    const auto accepted = static_cast<std::uint8_t>(accept);
    p->unk29c = accepted;
    if (accepted == 0) {
        p->state = kStateOpen;
        return;
    }
    p->unk2a4 = value;
    msvc6::ObjectBytes<framework::CLMGeneric> message;  // Lobby::CLMOpenConnection (a CLMGeneric)
    framework::CLMGeneric* const built = S3RE_CALL(kOpenConnectionConstruct, Lobby_CLMOpenConnection_Construct)(
        message.get(), nullptr, p->randomId);
    InsertMessage(&p->sendQueue, static_cast<std::int32_t>(p->sendQueue.length), built);
    message->Destroy();
    p->state = kStateAnswered;
}

// Purpose: Sends the player a block acknowledging the ids received
// (probably) and naming the next id expected.
void __fastcall Lobby_CPlayerProtocol_SendAcknowledgements(lobby_protocol::PlayerProtocol* self, void* /*edx*/) {
    PlayerProtocol* const p = self;
    msvc6::ObjectBytes<framework::CLMMessageBlock> block;        // Lobby::CLMMessageBlock
    msvc6::ObjectBytes<framework::CLMGeneric> acknowledge;    // Lobby::CLMAcknowledgeMessages
    msvc6::ObjectBytes<framework::CLMGeneric> minMissing;     // Lobby::CLMMinMissingAcknowledge
    block->Construct(p->key, 0);
    S3RE_CALL(kAcknowledgeConstruct, Lobby_CLMAcknowledgeMessages_Construct)(acknowledge.get(), nullptr);
    S3RE_CALL(kMinMissingConstruct, Lobby_CLMMinMissingAcknowledge_Construct)(minMissing.get(), nullptr, 0);
    block->AppendMessageId(p->unk274);
    lobby_protocol::IdVector* const pending = &p->pending;
    if (pending->length != 0) {
        for (std::uint32_t i = 0; i < pending->length; ++i) {
            const std::uint32_t at = watcom::CheckedIndex(pending->Plain(), static_cast<std::int32_t>(i),
                                                          [pending] { return pending->Plain()->Resize(1); });
            acknowledge->WriteDword((*pending)[at]);
        }
        block->AppendMessage(acknowledge.get());
    }
    minMissing->WriteDword(p->acknowledgedInOrder + 1);
    block->AppendMessage(minMissing.get());
    p->connection->Send(block.get());
    minMissing->Destroy();
    acknowledge->Destroy();
    block->Destroy();
}

// Purpose: Packs the queued messages into one numbered block, keeps the
// block until it is acknowledged (probably) and empties the queue.
void __fastcall Lobby_CPlayerProtocol_SendQueuedMessages(lobby_protocol::PlayerProtocol* self, void* /*edx*/, std::uint32_t value) {
    PlayerProtocol* const p = self;
    msvc6::ObjectBytes<framework::CLMMessageBlock> block;
    block->Construct(p->key, 0);
    ++p->unk274;
    block->AppendMessageId(p->unk274);
    block->SetSent(value);
    lobby_protocol::MessageVector* const queue = &p->sendQueue;
    if (queue->length != 0) {
        for (std::uint32_t i = 0; i < queue->length; ++i) {
            const std::uint32_t checked = S3RE_CALL(kMessageIndexCheck, watcom::LobbyMessageVector_IndexCheck)(
                queue->Plain(), nullptr, i);
            (*queue)[checked].GetId();
            const std::uint32_t at = watcom::CheckedIndex(queue->Plain(), static_cast<std::int32_t>(i), [queue] {
                return S3RE_CALL(kMessageVectorClampResize, Lobby_MessageVector_Resize_60b1c0)(queue->Plain(), nullptr,
                                                                                               1);
            });
            block->AppendMessage(&(*queue)[at]);
        }
    }
    S3RE_CALL(kMessageVectorResize, watcom::LobbyMessageVector_BareResize)(
        queue->Plain(), nullptr, 0);
    queue->length = 0;
    lobby_protocol::MessageBlockPair sent;
    sent.key = p->unk274;
    sent.value->Copy(block.get());
    p->sentBlocks.Plain()->BaseInsert(&sent);
    sent.value->Destroy();
    const lobby_protocol::CountDict::Pair sendsOfBlock{p->unk274, 0};
    p->sends.Plain()->BaseInsert(&sendsOfBlock);
    p->sentBytes += S3RE_CALL(kBlockSize601550, Lobby_CLMMessageBlock_GetSize)(block.get(), nullptr);
    block->Destroy();
}

// Purpose: Takes a message block received from a player: answers whether
// the caller may handle it now; blocks that arrive ahead of their turn are
// kept in the player's dictionary.
std::uint32_t __fastcall Lobby_CPlayerProtocol_ReceiveBlock(lobby_protocol::PlayerProtocol* self, void* /*edx*/, s3re::game::framework::CLMMessageBlock* block,
                                                            std::uint32_t flag) {
    PlayerProtocol* const p = self;
    std::uint32_t id = block->FirstMessageId();
    self->SetTimer_6062f0(Now());
    if (id == 0) {
        return 1;
    }
    if (Al(self->IsClosedOrIdle()) != 0) {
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
        return self->TakeInSequence(id);
    }
    if (Al(self->TakeInSequence(id)) != 0) {
        S3RE_CALL(kDictInsert, Lobby_MessageBlockDict_Insert)(
            &p->blocks, nullptr, &id, block);
        if (p->pendingBlocks <= id) {
            p->pendingBlocks = id;
        }
    }
    return 0;
}

// Purpose: Hands out the next held-back message block when it is the one
// in sequence (and forgets the held-back state when none is left).
std::uint32_t __fastcall Lobby_CPlayerProtocol_TakeNextBlock(lobby_protocol::PlayerProtocol* self, void* /*edx*/, s3re::game::framework::CLMMessageBlock* out) {
    PlayerProtocol* const p = self;
    BlockIterator it(p->blocks);
    std::uint8_t taken = 0;
    if (p->pendingBlocks == 0) {
        return taken;
    }
    // ++it from the start (the dictionary is never null here).
    it.current = p->blocks.header->next[0];
    std::uint32_t key = 0;
    if (it.current == nullptr) {
        it.at_end = 1;
    } else {
        key = it.Entry().key;
    }
    if (p->nextReceived >= key) {
        msvc6::ObjectBytes<framework::CLMMessageBlock> value;
        out->Assign(S3RE_CALL(kIteratorValue, Lobby_MessageBlockIterator_Value)(it.Plain(), nullptr, value.get()));
        value->Destroy();
        taken = 1;
        std::uint32_t* const removeKey = &p->blocks.last.key;
        *removeKey = out->FirstMessageId();
        p->blocks.Plain()->BaseRemove(removeKey);
    }
    if (p->nextReceived >= p->pendingBlocks && p->blocks.count == 0) {
        p->pendingBlocks = 0;
    }
    return taken;
}

// Purpose: Whether every message of a list has the id 0 or 1 (probably:
// only connection messages).
std::uint32_t __fastcall Lobby_MessagesHaveOnlyIds0And1(void* /*self*/, void* /*edx*/, s3re::game::lobby_protocol::MessageVector* messages) {
    auto* const list = messages;
    std::uint8_t result = 1;
    const auto resizeOne = [list] {
        return S3RE_CALL(kMessageVectorResize, watcom::LobbyMessageVector_BareResize)(
            list->Plain(), nullptr, 1);
    };
    const auto idAt = [list, &resizeOne](std::uint32_t i) {
        const std::uint32_t at = watcom::CheckedIndex(list->Plain(), static_cast<std::int32_t>(i), resizeOne);
        return Al((*list)[at].GetId());
    };
    for (std::uint32_t i = 0; i < list->length; ++i) {
        if (idAt(i) != 1 && idAt(i) != 0) {
            result = 0;
        }
    }
    return result;
}

}  // namespace s3re::game

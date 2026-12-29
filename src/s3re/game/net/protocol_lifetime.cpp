// Lobby protocol objects coming and going (Dirk\protocol.cpp; session-r17):
// the constructors of Lobby::priv::CPlayerProtocol and Lobby::CLobbyProtocol,
// CLobbyProtocol's destructor, and CPlayerIndex's open / answer, which
// create the player's CPlayerProtocol on first use. All thiscall; names are
// ours. Callees are called through their S3.EXE addresses (most are ours).
//
// CPlayerProtocol::CPlayerProtocol (0x00603f20): (connection, localAddress, key,
//   arg250) ret 0x10, EAX = this. The members in order: +0x004
//   WCValOrderedVector<CLMGeneric>(10, 5) (0x60a070, then its vtable
//   0x65d518); +0x020 the message block skip list dict (0x609ed0(3, 8, 0),
//   its CLMMessageBlock at +0x09c (0x601370(0, 0)), vtable 0x65d56c);
//   +0x0c0 the <uint, int> skip list (0x609f20(3, 8, 0), vtable 0x658778);
//   +0x140, +0x15c, +0x178 three WCValSortedVector<uint>(10, 5) (0x609f50,
//   vtable 0x6571b8); +0x194/+0x198/+0x19c = 0 and the byte +0x1a0 = 0
//   (stored before the next member); +0x1a4 a second message block skip
//   list dict (0x609ed0(3, 8, 0), its node at +0x21c 0x609f00, vtable
//   0x65d56c). Then +0x244 = 0, +0x248 = timeGetTime (called twice, the
//   first result unused), +0x24c = 0, +0x250 = arg250, +0x254 = timeGetTime
//   (twice again), 0x603ef0 on +0x258, the fields +0x284 = connection,
//   +0x274 = +0x278 = 0, +0x27c = localAddress, +0x280 = key, +0x288..+0x298 = 0,
//   the byte +0x29c = 0, +0x2a4 = 0, +0x2a8 = 60000, the vtable 0x65d564,
//   0x6f into +0x024, +0x17c, +0x160, +0x144 and +0x008 (the +4 field of
//   the first five members), and last the seven dwords at +0x258 cleared.
//   +0x29d..+0x2a3 are not written.
// CPlayerProtocol::~CPlayerProtocol (0x00604120): () the vtable 0x65d564;
//   the members' clears: +0x004 bare_resize(0) (0x60a1d0) and its length
//   (+0x14 of it) 0, the skip lists +0x020 and +0x0c0 clear (0x60bd80), the
//   three uint vectors +0x140, +0x15c, +0x178 resize(0) (0x429a00) and
//   length 0 each; then the members' destructors in reverse order: +0x1a4
//   (vtable 0x65d56c, its block at +0x220 destroyed 0x6014b0, vtable
//   0x65d588, the library's empty error hook 0x59f200 when its count +0x74
//   is set (left out), clear, vtable WCExcept 0x655438); the uint vectors
//   +0x178, +0x15c, +0x140 (vtable 0x657170, ~WCBareVectorBase 0x458590);
//   +0x0c0 (vtable 0x6587cc, (hook), clear, ~WCSkipNonTempBase 0x423a10);
//   +0x020 (vtable 0x65d56c, its block +0x09c destroyed, vtable 0x65d588,
//   (hook), clear, 0x423a10); +0x004 (vtable 0x65d5a4,
//   ~WCBareVectorBase<CLMGeneric> 0x60a130). EAX: the last call's.
// CPlayerIndex::Open (0x00606970): (a, b, c) ret 0xc: without a
//   CPlayerProtocol (+8 null) one is made: operator new(0x2ac), the
//   constructor above with (a, b, key +4, c) (skipped when new returned
//   null), its EAX stored at +8; null there: Win32::ThrowOutOfMemory
//   ("lpProtocol", protocol.cpp, 1589). Then CPlayerProtocol::Open
//   (0x604420) on +8; EAX: its.
// CPlayerIndex::Answer (0x00606a10): (a, b, c, accept, value) ret 0x14: the
//   same (line 1602), then CPlayerProtocol::Answer (0x6045c0)(accept,
//   value).
// CLobbyProtocol::CLobbyProtocol (0x00606e00): (a, b, c) ret 0xc, EAX =
//   this: Win32::CObject (0x610320), 0x603ef0 on +4, the player index
//   WCValOrderedVector<CPlayerIndex> at +0x20 (+4 = 0, the bare vtable
//   0x65d610, capacity 10, filled 0, a block of 0x78 bytes (capacity 0
//   when new returns null), length 0, grow 5, vtable 0x65d5fc), +0x3c..+0x44
//   = a, b, c, the vtable 0x65d5f4, +0x24 = 0x7f, then the dwords
//   +0x04c..+0x44f and +0x450..+0x853 cleared.
// CLobbyProtocol::~CLobbyProtocol (0x00606ef0): the vtable 0x65d5f4, the
//   index vector's clear inlined: each filled entry's slot 0 (flags 0),
//   operator delete of the block, data 0, filled = (filled < 0 ? filled :
//   0), capacity and length 0; then the bare base's destructor (vtable
//   0x65d610, with a block: the library's empty error hook 0x59f200 (left
//   out), the entries' slot 0, delete; never taken: the block is null by
//   then), the WCExcept vtable 0x655438, and Win32::CObject's destructor
//   (0x610330). EAX: that destructor's.
//
// CLMMessageBlock::GetSize (0x00601550): () the size of the block's
//   CMemoryBlock (+4, CMemoryBlock::Size 0x601270); above 0xffff:
//   CheckFailed("data.Length () <= USHRT_MAX", 265) (ThrowDataError, never
//   returns); else the size again (a second call). EAX: it.
// CLobbyProtocol::AdjustPlayerTimeout (0x006091c0, our name): (key, value)
//   ret 8: without a player of that key (HasPlayer 0x608ee0, AL):
//   CheckFailed("IsPlayerContained (lpPlayer)", 2135) (never returns);
//   then GetPlayer(key) (0x609010)->AdjustConnectionTimeout(value)
//   (0x606580). EAX: its. (The check's strings take their allocator bytes
//   from the key's argument slot in the original; ours 0, as the other
//   protocol checks: the strings only feed the thrown CDataError.)
// CLobbyProtocol::AcknowledgeMessageIds (0x00609420, our name): (key,
//   message) ret 8: a local WCValSortedVector<uint> (0x5de130(10), grow 5,
//   length 0, vtable 0x6571b8); the message's ids as a uint vector
//   (0x603580(message; &temporary)); unless that returned the local itself:
//   the local resize(0) (0x429a00; when it succeeds a nonzero length is
//   set to 0) and the local = the result (0x463ab0); the temporary
//   destroyed (vtable 0x657170, 0x458590). Then for each id (i below the
//   re-read length; the checked index inlined): GetPlayer(key)
//   (0x609010)->0x6051d0(id). The local's destructor inlined (vtable
//   0x657158; a block: (hook) and operator delete). EAX: the delete's, or 0
//   without a block. Unwinding (EH map 0x68d8f0, handler 0x651dc8): the
//   local (state 0, ~WCValSortedVector<uint> 0x457a10), the temporary
//   while the local is assigned (1, the same), the local's base part while
//   it is destroyed inline (2, 0x423a10); ours: framework::UndoOnUnwind per
//   state (c5).
// CPlayerProtocol::CheckIdle (0x00606310, our name): () IsIdle (0x606550)
//   (ECX passed on); AL 0: Lobby::ThrowSyncError (0x600170) with the
//   strings "false" and protocol.cpp (built as the other protocol checks
//   build theirs), line 1536 (never returns). EAX: IsIdle's.
//
// A failed check (GetSize, AdjustPlayerTimeout, CheckIdle) frees its two
// message strings while the exception unwinds, message first, as the
// original's unwind maps do (protocol::CheckFailed / CheckFailedThrowing).
// When the CPlayerProtocol constructor throws in Open / Answer, the 0x2ac-
// byte block is freed while the exception unwinds, as the originals' EH
// frames do (ConstructProtocol).

#include "game/framework/virtuals.h"
#include "game/framework/thread_layout.h"
#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/global_access.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "game/net/protocol.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"
#include "system/clock.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/skip_list.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall LobbyMessageVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t n);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom
namespace s3re::game {
s3re::game::lobby_protocol::PlayerProtocol* __fastcall Lobby_CPlayerProtocol_Construct(s3re::game::lobby_protocol::PlayerProtocol* self, void* edx, lobby::CLMMessageHandler* connection,
                                                         s3re::game::lobby::SocketAddress* localAddress, s3re::game::lobby::SocketAddress* key,
                                                         std::uint32_t arg250);  // game/net/protocol_lifetime.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
lobby_protocol::ProtocolRecord* __fastcall Lobby_ResetRecord_603ef0(lobby_protocol::ProtocolRecord* self, void*);          // game/net/protocol_messages.cpp
void __fastcall Lobby_ThrowSyncError(const msvc6::String* text, const msvc6::String* file, std::int32_t line);  // game/framework/win32_exceptions.cpp
std::uint32_t __fastcall WCUIntVector_Destroy(watcom::VectorBase* self, void*);        // game/framework/framework_small.cpp
s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void*);                 // game/framework/win32_classes.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall VectorDestructor_457a10(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/vectors_values.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using lobby_protocol::PlayerProtocol;

using lobby_protocol::PlayerIndex;

using lobby_protocol::LobbyProtocol;

constexpr std::uintptr_t kMessageBlockConstruct = 0x00601370;    // CLMMessageBlock(a, b)
constexpr std::uintptr_t kResetRecord = 0x00603ef0;              // Lobby_ResetRecord_603ef0
constexpr std::uintptr_t kPlayerProtocolConstruct = 0x00603f20;
constexpr std::uintptr_t kPlayerProtocolOpen = 0x00604420;
constexpr std::uintptr_t kPlayerProtocolAnswer = 0x006045c0;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;         // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kGenericVectorBareResize = 0x0060a1d0;  // WCValOrderedVector<CLMGeneric>::bare_resize
constexpr std::uintptr_t kSkipListClear = 0x0060bd80;            // WCSkipNonTempBase::clear
constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;          // watcom::PtrVector::resize
constexpr std::uintptr_t kUIntVectorDestroy = 0x00458590;        // ~WCBareVectorBase<unsigned int>
constexpr std::uintptr_t kUIntSortedDestroy = 0x00457a10;        // ~WCValSortedVector<unsigned int> (unwinding)
constexpr std::uintptr_t kMessageBlockDestroy = 0x006014b0;      // ~CLMMessageBlock
constexpr std::uintptr_t kHasPlayer = 0x00608ee0;                // CLobbyProtocol::HasPlayer(key)
constexpr std::uintptr_t kGetPlayer = 0x00609010;                // CLobbyProtocol::GetPlayer(key)
constexpr std::uintptr_t kAdjustConnectionTimeout = 0x00606580;  // CPlayerProtocol::AdjustConnectionTimeout(v)
constexpr std::int32_t kPlayerContainedLine = 2135;
constexpr std::uintptr_t kIsIdle = 0x00606550;                   // CPlayerProtocol::IsIdle
constexpr std::uintptr_t kThrowSyncError = 0x00600170;           // Lobby::ThrowSyncError(text, file; line)
constexpr std::int32_t kIdleCheckLine = 1536;
constexpr std::uintptr_t kMessageIds = 0x00603580;               // the message's ids (hidden result vector)
constexpr std::uintptr_t kAcknowledgeId = 0x006051d0;            // CPlayerProtocol: (id)
constexpr std::uint32_t kMaxBlockSize = 0xFFFF;                  // USHRT_MAX
constexpr std::int32_t kBlockSizeCheckLine = 265;

constexpr std::uint32_t kListCapacity = 10;
constexpr std::uint32_t kListGrow = 5;
constexpr std::uint32_t kDictProbability = 3;
constexpr std::uint32_t kDictLevels = 8;
constexpr std::uint32_t kMemberMark = 0x6f;        // written into the +4 field of the first five members
constexpr std::uint32_t kDefaultTimeout = 60000;   // ms
constexpr std::uint32_t kPlayerProtocolSize = sizeof(lobby_protocol::PlayerProtocol);  // 0x2ac
constexpr std::uint32_t kPlayerIndexSize = sizeof(lobby_protocol::PlayerIndex);  // 12
constexpr std::uint32_t kIndexMark = 0x7f;         // CLobbyProtocol's +0x24
constexpr std::int32_t kOpenCheckLine = 1589;      // protocol.cpp
constexpr std::int32_t kAnswerCheckLine = 1602;

std::uint32_t Now() {
    return Milliseconds();
}

// The two timeGetTime calls of the constructor's timestamps (the first
// result is unused).
std::uint32_t StampTwice() {
    Now();
    return Now();
}

// The CPlayerProtocol constructor on the new block; if it throws, the block
// is freed while the exception unwinds (the originals' EH state 0, unwind
// funclets 0x651800 / 0x651820: operator delete), after the constructor's
// own frames.
lobby_protocol::PlayerProtocol* ConstructProtocol(lobby_protocol::PlayerProtocol* block, lobby::CLMMessageHandler* a, lobby::SocketAddress* b, lobby::SocketAddress* key, std::uint32_t c) {
    lobby_protocol::PlayerProtocol* protocol = 0;
    bool constructed = false;
    S3RE_TRY {
        protocol =
            S3RE_CALL(kPlayerProtocolConstruct, Lobby_CPlayerProtocol_Construct)(block, nullptr, a, b, key, c);
        constructed = true;
    } S3RE_FINALLY {
        if (!constructed) {
            msvc6::GameOperatorDelete(block);
        }
    } S3RE_END;
    return protocol;
}

// The block of a player's CPlayerProtocol, made on first use (CPlayerIndex
// open / answer).
void EnsureProtocol(PlayerIndex* self, lobby::CLMMessageHandler* a, lobby::SocketAddress* b, std::uint32_t c,
                    std::int32_t checkLine) {
    if (self->protocol != 0) {
        return;
    }
    void* const block = msvc6::GameOperatorNew(kPlayerProtocolSize);
    lobby_protocol::PlayerProtocol* protocol = 0;
    if (block != nullptr) {
        protocol = ConstructProtocol(static_cast<PlayerProtocol*>(block), a, b, self->key, c);
    }
    self->protocol = protocol;
    if (protocol == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpProtocol.c_str(),
                                                             texts::kProtocolFile.c_str(), checkLine);
    }
}

}  // namespace

// Purpose: builds a lobby player's protocol state (the message queues,
// acknowledgement lists and timers of one connection).
s3re::game::lobby_protocol::PlayerProtocol* __fastcall Lobby_CPlayerProtocol_Construct(PlayerProtocol* p, void* edx, lobby::CLMMessageHandler* connection,
                                                         s3re::game::lobby::SocketAddress* localAddress, s3re::game::lobby::SocketAddress* key,
                                                         std::uint32_t arg250) {
    static_cast<void>(edx);
    msvc6::ConstructKeepingVtableWordOnThrow(p, [&] { ::new (p) PlayerProtocol(connection, localAddress, key, arg250); });
    return p;
}

lobby_protocol::ProtocolRecord::ProtocolRecord() {
    S3RE_CALL(kResetRecord, Lobby_ResetRecord_603ef0)(this, nullptr);
}

lobby_protocol::PlayerProtocol::PlayerProtocol(lobby::CLMMessageHandler* connection_, lobby::SocketAddress* localAddress_,
                                               lobby::SocketAddress* key_, std::uint32_t arg250)
    : sendQueue(kListCapacity, kListGrow),
      sentBlocks(kDictProbability, kDictLevels),
      sends(kDictProbability, kDictLevels),
      acknowledgedAhead(kListCapacity, kListGrow),
      receivedAhead(kListCapacity, kListGrow),
      pending(kListCapacity, kListGrow),
      nextReceived(0),
      acknowledgedInOrder(0),
      acknowledged(0),
      closeRequested(0),
      blocks(kDictProbability, kDictLevels),
      pendingBlocks(0),
      sinceStamp{StampTwice()},
      unk24c(0),
      stamp250(arg250),
      timer(StampTwice()) {
    S3RE_ORIGINAL_VTABLE(this, kCPlayerProtocol);  // the original stores it after the containers
    connection = connection_;
    unk274 = 0;
    state = 0;
    localAddress = localAddress_;
    key = key_;
    ackedSends = 0;
    ackedBlocks = 0;
    maxSends = 0;
    ackedBytes = 0;
    sentBytes = 0;
    unk29c = 0;
    unk2a4 = 0;
    timeout = kDefaultTimeout;
    sentBlocks.exceptions = kMemberMark;
    pending.exceptions = kMemberMark;
    receivedAhead.exceptions = kMemberMark;
    acknowledgedAhead.exceptions = kMemberMark;
    sendQueue.exceptions = kMemberMark;
    for (std::uint32_t& field : record258.unk00) {
        field = 0;
    }
    record258.maxReceivedAhead = 0;
}

// Purpose: destroys a lobby player's protocol state (its queues and
// lists).
void __fastcall Lobby_CPlayerProtocol_Destroy(PlayerProtocol* p, void* edx) {
    static_cast<void>(edx);
    p->PlayerProtocol::~PlayerProtocol();
}

lobby_protocol::PlayerProtocol::~PlayerProtocol() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCPlayerProtocol);
    S3RE_CALL(kGenericVectorBareResize, watcom::LobbyMessageVector_BareResize)(sendQueue.Plain(), nullptr, 0);
    sendQueue.length = 0;
    sentBlocks.Clear();
    sends.Clear();
    for (lobby_protocol::IdVector* ids : {&acknowledgedAhead, &receivedAhead, &pending}) {
        ids->Plain()->Resize(0);
        ids->length = 0;
    }
}

// Purpose: opens the connection to a lobby player, creating the player's
// protocol state on first use.
void __fastcall Lobby_CPlayerIndex_Open(PlayerIndex* entry, void* edx, lobby::CLMMessageHandler* a, lobby::SocketAddress* b,
                                                 std::uint32_t c) {
    static_cast<void>(edx);
    EnsureProtocol(entry, a, b, c, kOpenCheckLine);
    entry->protocol
        ->Open();
}

// Purpose: answers a lobby player's connection request (accept or refuse),
// creating the player's protocol state on first use.
void __fastcall Lobby_CPlayerIndex_Answer(PlayerIndex* entry, void* edx, lobby::CLMMessageHandler* a, lobby::SocketAddress* b,
                                                   std::uint32_t c, std::uint32_t accept, std::uint32_t value) {
    static_cast<void>(edx);
    EnsureProtocol(entry, a, b, c, kAnswerCheckLine);
    entry->protocol
        ->Answer(accept, value);
}

lobby_protocol::LobbyProtocol::LobbyProtocol(lobby::CLMMessageHandler* handler, lobby::SocketAddress* local,
                                             std::uint32_t c)
    : players(kListCapacity, kListGrow), listener(handler), localAddress(local), unk44(c) {
    S3RE_ORIGINAL_VTABLE(this, kCLobbyProtocol);
    players.exceptions = kIndexMark;
    // Each table with the total that follows it.
    std::uint32_t* const bytes = bytesById;
    std::uint32_t* const counts = countById;
    for (std::size_t i = 0; i < lobby_protocol::kMessageIds + 1; ++i) {
        bytes[i] = 0;
        counts[i] = 0;
    }
}

// Purpose: builds the lobby protocol object (the player index and its
// tables).
s3re::game::lobby_protocol::LobbyProtocol* __fastcall Lobby_CLobbyProtocol_Construct(LobbyProtocol* p, void* /*edx*/, lobby::CLMMessageHandler* a, lobby::SocketAddress* b,
                                                        std::uint32_t c) {
    return ::new (p) LobbyProtocol(a, b, c);
}

lobby_protocol::LobbyProtocol::~LobbyProtocol() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCLobbyProtocol);
    // WCValOrderedVector<CPlayerIndex>::clear, inlined.
    for (std::int32_t i = 0; i < players.filled; ++i) {
        players.data[i].~PlayerIndex();
    }
    msvc6::GameOperatorDelete(players.data);
    players.data = nullptr;
    players.filled = players.filled < 0 ? players.filled : 0;
    players.capacity = 0;
    players.length = 0;
}

// Purpose: destroys the lobby protocol object and every player's entry.
void __fastcall Lobby_CLobbyProtocol_Destroy(LobbyProtocol* p, void* /*edx*/) {
    p->LobbyProtocol::~LobbyProtocol();
}

// Purpose: the size of a lobby message block's data, checked to fit the
// 16-bit size field of the protocol.
std::uint32_t __fastcall Lobby_CLMMessageBlock_GetSize(framework::CLMMessageBlock* self, void* edx) {
    static_cast<void>(edx);
    if (self->block->Size() > kMaxBlockSize) {
        protocol::CheckFailed(texts::kDataLengthAtMostUshrtMax, kBlockSizeCheckLine);
    }
    return self->block->Size();
}

// Purpose: changes the connection timeout of a lobby player (probably),
// checking that the player is known.
void __fastcall Lobby_CLobbyProtocol_AdjustPlayerTimeout(lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key,
                                                                  std::uint32_t timeout) {
    static_cast<void>(edx);
    if ((self->HasPlayer(key) & 0xFF) == 0) {
        protocol::CheckFailed(texts::kIsPlayerContained, kPlayerContainedLine);
    }
    auto* player = self->GetPlayer(key);
    player->AdjustConnectionTimeout(timeout);
}

// Purpose: applies the message ids of a lobby message to a player's
// protocol state (probably the acknowledgements it carries).
void __fastcall Lobby_CLobbyProtocol_AcknowledgeMessageIds(lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key,
                                                                    s3re::game::framework::CLMGeneric* message) {
    static_cast<void>(edx);
    lobby_protocol::IdVector local(kListCapacity, kListGrow);
    msvc6::ObjectBytes<lobby_protocol::IdVector> temporary;
    const watcom::VectorBase* const result = message->ReadDwordList(temporary->Plain());
    framework::UndoOnUnwind(
        [&] {
            if (result != local.Plain()) {
                if (local.Plain()->Resize(0) != 0 && local.length != 0) {
                    local.length = 0;
                }
                watcom::IntVectorOf(local.Plain())->Assign(result);
            }
        },
        [&] { S3RE_CALL(kUIntSortedDestroy, watcom::VectorDestructor_457a10)(temporary->Plain(), nullptr); });
    S3RE_CALL(kUIntVectorDestroy, WCUIntVector_Destroy)(temporary->Plain(), nullptr);
    for (std::uint32_t i = 0; i < local.length; ++i) {
        const std::uint32_t at = watcom::CheckedIndex(local.Plain(), static_cast<std::int32_t>(i), [&] {
            return local.Plain()->Resize(1);
        });
        const std::uint32_t id = local[at];
        self->GetPlayer(key)->ReceivedAcknowledge(id);
    }
}

// Purpose: asserts that a lobby player's connection is idle (throws the
// lobby's sync error otherwise).
void __fastcall Lobby_CPlayerProtocol_CheckIdle(lobby_protocol::PlayerProtocol* self, void* edx) {
    static_cast<void>(edx);
    const std::uint32_t idle = self->IsIdle_606550();
    if ((idle & 0xFF) == 0) {
        protocol::CheckFailedThrowing(S3RE_CALL(kThrowSyncError, Lobby_ThrowSyncError), texts::kFalse, kIdleCheckLine);
    }
}

using Open3Fn = std::uint32_t(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t, std::uint32_t);
using Answer5Fn = std::uint32_t(__fastcall*)(s3re::game::lobby_protocol::PlayerIndex*, void*, std::uint32_t, std::uint32_t, std::uint32_t,
                                             std::uint32_t, std::uint32_t);
using DtorFn = std::uint32_t(__fastcall*)(void*, void*);
using Fn2Hook = std::uint32_t(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t);

using Ctor4Fn = decltype(&Lobby_CPlayerProtocol_Construct);
S3RE_HOOK(0x00603f20, Lobby_CPlayerProtocol_Construct, Ctor4Fn, Original_Lobby_CPlayerProtocol_Construct,
          Lobby_CPlayerProtocol_Construct);
S3RE_HOOK(0x00606970, Lobby_CPlayerIndex_Open,decltype(&Lobby_CPlayerIndex_Open), Original_Lobby_CPlayerIndex_Open, Lobby_CPlayerIndex_Open);
S3RE_HOOK(0x00606a10, Lobby_CPlayerIndex_Answer, decltype(&Lobby_CPlayerIndex_Answer), Original_Lobby_CPlayerIndex_Answer,
          Lobby_CPlayerIndex_Answer);
S3RE_HOOK(0x00606e00, Lobby_CLobbyProtocol_Construct, decltype(&Lobby_CLobbyProtocol_Construct), Original_Lobby_CLobbyProtocol_Construct,
          Lobby_CLobbyProtocol_Construct);
S3RE_HOOK(0x00606ef0, Lobby_CLobbyProtocol_Destroy, decltype(&Lobby_CLobbyProtocol_Destroy), Original_Lobby_CLobbyProtocol_Destroy,
          Lobby_CLobbyProtocol_Destroy);
S3RE_HOOK(0x00604120, Lobby_CPlayerProtocol_Destroy,decltype(&Lobby_CPlayerProtocol_Destroy), Original_Lobby_CPlayerProtocol_Destroy,
          Lobby_CPlayerProtocol_Destroy);
S3RE_HOOK(0x006091c0, Lobby_CLobbyProtocol_AdjustPlayerTimeout,decltype(&Lobby_CLobbyProtocol_AdjustPlayerTimeout),
          Original_Lobby_CLobbyProtocol_AdjustPlayerTimeout, Lobby_CLobbyProtocol_AdjustPlayerTimeout);
S3RE_HOOK(0x00609420, Lobby_CLobbyProtocol_AcknowledgeMessageIds,decltype(&Lobby_CLobbyProtocol_AcknowledgeMessageIds),
          Original_Lobby_CLobbyProtocol_AcknowledgeMessageIds, Lobby_CLobbyProtocol_AcknowledgeMessageIds);
S3RE_HOOK(0x00606310, Lobby_CPlayerProtocol_CheckIdle,decltype(&Lobby_CPlayerProtocol_CheckIdle), Original_Lobby_CPlayerProtocol_CheckIdle,
          Lobby_CPlayerProtocol_CheckIdle);
S3RE_HOOK(0x00601550, Lobby_CLMMessageBlock_GetSize, decltype(&Lobby_CLMMessageBlock_GetSize), Original_Lobby_CLMMessageBlock_GetSize,
          Lobby_CLMMessageBlock_GetSize);

}  // namespace s3re::game

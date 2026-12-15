// Lobby protocol objects coming and going (Dirk\protocol.cpp; session-r17):
// the constructors of Lobby::priv::CPlayerProtocol and Lobby::CLobbyProtocol,
// CLobbyProtocol's destructor, and CPlayerIndex's open / answer, which
// create the player's CPlayerProtocol on first use. All thiscall; names are
// ours. Callees are called through their S3.EXE addresses (most are ours).
//
// CPlayerProtocol::CPlayerProtocol (0x00603f20): (connection, arg27c, key,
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
//   +0x274 = +0x278 = 0, +0x27c = arg27c, +0x280 = key, +0x288..+0x298 = 0,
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
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall LobbyMessageVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t n);  // watcom/protocol_vectors.cpp
::s3re::watcom::VectorBase* __fastcall BareVectorConstructor_5de130(
    ::s3re::watcom::VectorBase* self, void*, std::uint32_t capacity);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall DwordVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                            const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall Lobby_CPlayerProtocol_Construct(void* self, void* edx, std::uint32_t connection,
                                                         std::uint32_t arg27c, std::uint32_t key,
                                                         std::uint32_t arg250);  // game/net/protocol_lifetime.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
std::uint32_t __fastcall Lobby_MessageBlockNode_Construct(void* self, void*);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_ResetRecord_603ef0(void* self, void*);          // game/net/protocol_messages.cpp
std::uint32_t __fastcall WCUIntVector_Destroy(void* self, void*);        // game/framework/framework_small.cpp
void* __fastcall Win32_CObject_Construct(void* self, void*);                 // game/framework/win32_classes.cpp
void __fastcall Win32_CObject_Destroy(void* self, void*);                    // game/framework/win32_classes.cpp
}  // namespace s3re::game
namespace s3re::watcom {
struct SkipNonTempBase;
::s3re::watcom::VectorBase* __fastcall VectorConstructor_60a070(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
SkipNonTempBase* __fastcall SkipListConstructor_609ed0(SkipNonTempBase* self, void*, std::uint32_t a,
                                                       std::uint32_t b,
                                                       std::uint32_t c);  // watcom/skiplist_base.cpp
SkipNonTempBase* __fastcall SkipListConstructor_609f20(SkipNonTempBase* self, void*, std::uint32_t a,
                                                       std::uint32_t b,
                                                       std::uint32_t c);  // watcom/skiplist_base.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_609f50(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall WCSkipNonTempBase_Clear(void* self, void*);                  // watcom/skiplist_ops.cpp
void __fastcall WCSkipNonTempBase_Destroy(std::uint32_t* self, void*);                // watcom/list_iterators.cpp
std::uint32_t __fastcall ElementVectorDestructor_60a130(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall VectorDestructor_457a10(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

#pragma pack(push, 1)
using lobby_protocol::PlayerProtocol;

using lobby_protocol::PlayerIndex;

using lobby_protocol::LobbyProtocol;
#pragma pack(pop)

constexpr std::uintptr_t kGenericVectorConstruct = 0x0060a070;   // WCVectorBase<CLMGeneric>(capacity, grow)
constexpr std::uintptr_t kBlockDictConstruct = 0x00609ed0;       // WCSkipListBase<uint, CLMMessageBlock>(a, b, c)
constexpr std::uintptr_t kMessageBlockConstruct = 0x00601370;    // CLMMessageBlock(a, b)
constexpr std::uintptr_t kReferenceDictConstruct = 0x00609f20;   // WCSkipListBase<uint, int>(a, b, c)
constexpr std::uintptr_t kSortedVectorConstruct = 0x00609f50;    // WCSortedVectorBase<uint>(capacity, grow)
constexpr std::uintptr_t kBlockNodeConstruct = 0x00609f00;       // Lobby_MessageBlockNode_Construct
constexpr std::uintptr_t kResetRecord = 0x00603ef0;              // Lobby_ResetRecord_603ef0
constexpr std::uintptr_t kPlayerProtocolConstruct = 0x00603f20;
constexpr std::uintptr_t kPlayerProtocolOpen = 0x00604420;
constexpr std::uintptr_t kPlayerProtocolAnswer = 0x006045c0;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;         // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kObjectConstruct = 0x00610320;          // Win32::CObject::CObject
constexpr std::uintptr_t kObjectDestroy = 0x00610330;            // Win32::CObject::~CObject
constexpr std::uintptr_t kGenericVectorBareResize = 0x0060a1d0;  // WCValOrderedVector<CLMGeneric>::bare_resize
constexpr std::uintptr_t kSkipListClear = 0x0060bd80;            // WCSkipNonTempBase::clear
constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;          // watcom::PtrVector::resize
constexpr std::uintptr_t kUIntVectorDestroy = 0x00458590;        // ~WCBareVectorBase<unsigned int>
constexpr std::uintptr_t kUIntSortedDestroy = 0x00457a10;        // ~WCValSortedVector<unsigned int> (unwinding)
constexpr std::uintptr_t kVectorBaseDestroy = 0x00423a10;        // the vectors' empty base destructor (unwinding)
constexpr std::uintptr_t kSkipListBaseDestroy = 0x00423a10;      // ~WCSkipNonTempBase
constexpr std::uintptr_t kMessageBlockDestroy = 0x006014b0;      // ~CLMMessageBlock
constexpr std::uintptr_t kGenericVectorDestroy = 0x0060a130;     // ~WCBareVectorBase<CLMGeneric>
constexpr std::uintptr_t kHasPlayer = 0x00608ee0;                // CLobbyProtocol::HasPlayer(key)
constexpr std::uintptr_t kGetPlayer = 0x00609010;                // CLobbyProtocol::GetPlayer(key)
constexpr std::uintptr_t kAdjustConnectionTimeout = 0x00606580;  // CPlayerProtocol::AdjustConnectionTimeout(v)
constexpr std::int32_t kPlayerContainedLine = 2135;
constexpr std::uintptr_t kIsIdle = 0x00606550;                   // CPlayerProtocol::IsIdle
S3RE_CODE_CONSTANT std::uintptr_t kThrowSyncError = S3RE_CODE(0x00600170, Lobby_ThrowSyncError);           // Lobby::ThrowSyncError(text, file; line)
constexpr std::int32_t kIdleCheckLine = 1536;
constexpr std::uintptr_t kUIntBareVectorConstruct = 0x005de130;  // WCBareVectorBase<uint>(capacity)
constexpr std::uintptr_t kMessageIds = 0x00603580;               // the message's ids (hidden result vector)
constexpr std::uintptr_t kDwordVectorAssign = 0x00463ab0;        // DwordVector_Assign
constexpr std::uintptr_t kAcknowledgeId = 0x006051d0;            // CPlayerProtocol: (id)
constexpr std::uint32_t kMaxBlockSize = 0xFFFF;                  // USHRT_MAX
constexpr std::int32_t kBlockSizeCheckLine = 265;
constexpr std::size_t kMessageBlockMemory = 4;                   // CLMMessageBlock's CMemoryBlock

constexpr std::uint32_t kListCapacity = 10;
constexpr std::uint32_t kListGrow = 5;
constexpr std::uint32_t kSkipListArgA = 3;
constexpr std::uint32_t kSkipListArgB = 8;
constexpr std::uint32_t kMemberMark = 0x6f;        // written into the +4 field of the first five members
constexpr std::uint32_t kDefaultTimeout = 60000;   // ms
constexpr std::uint32_t kPlayerProtocolSize = 0x2ac;
constexpr std::uint32_t kPlayerIndexSize = 12;
constexpr std::uint32_t kIndexMark = 0x7f;         // CLobbyProtocol's +0x24
constexpr std::int32_t kOpenCheckLine = 1589;      // protocol.cpp
constexpr std::int32_t kAnswerCheckLine = 1602;

using Fn0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Fn2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Fn3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c);
using Fn4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c, std::uint32_t d);

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

std::uint32_t Now() {
    const TimeGetTimeImport timeGetTimeImport = g_importTimeGetTime;
    return timeGetTimeImport();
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
std::uint32_t ConstructProtocol(void* block, std::uint32_t a, std::uint32_t b, std::uint32_t key, std::uint32_t c) {
    std::uint32_t protocol = 0;
    bool constructed = false;
    __try {
        protocol =
            S3RE_CALL(kPlayerProtocolConstruct, Lobby_CPlayerProtocol_Construct)(block, nullptr, a, b, key, c);
        constructed = true;
    } __finally {
        if (!constructed) {
            msvc6::GameOperatorDelete(block);
        }
    }
    return protocol;
}

// The block of a player's CPlayerProtocol, made on first use (CPlayerIndex
// open / answer).
void EnsureProtocol(PlayerIndex* self, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                    std::int32_t checkLine) {
    if (self->protocol != 0) {
        return;
    }
    void* const block = msvc6::GameOperatorNew(kPlayerProtocolSize);
    std::uint32_t protocol = 0;
    if (block != nullptr) {
        protocol = ConstructProtocol(block, a, b, self->key, c);
    }
    self->protocol = protocol;
    if (protocol == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpProtocol.c_str(),
                                                             texts::kProtocolFile.c_str(), checkLine);
    }
}

// The inlined clear of a WCValOrderedVector<CPlayerIndex>: the filled
// entries' scalar deleting destructors (flags 0), then the block.
void DestroyEntries(watcom::VectorBase* index) {
    for (std::int32_t i = 0; i < index->filled; ++i) {
        const std::uint32_t entry = index->data + static_cast<std::uint32_t>(i) * kPlayerIndexSize;
        using SlotFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t flags);
        const auto* vtable = reinterpret_cast<const SlotFn*>(static_cast<std::uintptr_t>(
            *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(entry))));
        vtable[0](entry, nullptr, 0);
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(index->data)));
}

}  // namespace

// Purpose: builds a lobby player's protocol state (the message queues,
// acknowledgement lists and timers of one connection).
std::uint32_t __fastcall Lobby_CPlayerProtocol_Construct(void* self, void* edx, std::uint32_t connection,
                                                         std::uint32_t arg27c, std::uint32_t key,
                                                         std::uint32_t arg250) {
    static_cast<void>(edx);
    auto* const p = static_cast<PlayerProtocol*>(self);
    S3RE_CALL(kGenericVectorConstruct, watcom::VectorConstructor_60a070)(
        &p->sendQueue, nullptr, kListCapacity, kListGrow);
    std::uint32_t vtable = vtables::kWCValOrderedVector_CLMGeneric;
    p->sendQueue.vtable = vtable;
    S3RE_CALL(kBlockDictConstruct, watcom::SkipListConstructor_609ed0)(
        reinterpret_cast<watcom::SkipNonTempBase*>(p->sentBlocks.list), nullptr, kSkipListArgA, kSkipListArgB, 0);
    reinterpret_cast<framework::CLMMessageBlock*>(p->sentLookup)->Construct(0, 0);
    vtable = vtables::kWCValSkipListDict_UIntMessageBlock;
    std::memcpy(p->sentBlocks.list, &vtable, 4);
    S3RE_CALL(kReferenceDictConstruct, watcom::SkipListConstructor_609f20)(
        reinterpret_cast<watcom::SkipNonTempBase*>(p->sends.list), nullptr, kSkipListArgA, kSkipListArgB, 0);
    vtable = vtables::kReferenceDict;
    std::memcpy(p->sends.list, &vtable, 4);
    vtable = vtables::kWCValSortedVector_uint;
    S3RE_CALL(kSortedVectorConstruct, watcom::VectorConstructor_609f50)(
        &p->acknowledgedAhead, nullptr, kListCapacity, kListGrow);
    p->acknowledgedAhead.vtable = vtable;
    S3RE_CALL(kSortedVectorConstruct, watcom::VectorConstructor_609f50)(
        &p->receivedAhead, nullptr, kListCapacity, kListGrow);
    p->receivedAhead.vtable = vtable;
    S3RE_CALL(kSortedVectorConstruct, watcom::VectorConstructor_609f50)(
        &p->pending, nullptr, kListCapacity, kListGrow);
    p->pending.vtable = vtable;
    p->nextReceived = 0;
    p->acknowledgedInOrder = 0;
    p->acknowledged = 0;
    p->closeRequested = 0;
    S3RE_CALL(kBlockDictConstruct, watcom::SkipListConstructor_609ed0)(
        reinterpret_cast<watcom::SkipNonTempBase*>(p->blocks), nullptr, kSkipListArgA, kSkipListArgB, 0);
    S3RE_CALL(kBlockNodeConstruct, Lobby_MessageBlockNode_Construct)(p->blocksNode, nullptr);
    vtable = vtables::kWCValSkipListDict_UIntMessageBlock;
    std::memcpy(p->blocks, &vtable, 4);
    p->pendingBlocks = 0;
    p->sinceStamp = StampTwice();
    p->unk24c = 0;
    p->stamp250 = arg250;
    p->timer = StampTwice();
    S3RE_CALL(kResetRecord, Lobby_ResetRecord_603ef0)(p->cleared258, nullptr);
    p->connection = connection;
    p->unk274 = 0;
    p->state = 0;
    p->arg27c = arg27c;
    p->key = key;
    p->ackedSends = 0;
    p->ackedBlocks = 0;
    p->maxSends = 0;
    p->ackedBytes = 0;
    p->sentBytes = 0;
    p->unk29c = 0;
    p->unk2a4 = 0;
    p->timeout = kDefaultTimeout;
    p->vtable = vtables::kCPlayerProtocol;
    // The +4 field of the first five members.
    std::memcpy(p->sentBlocks.list + 4, &kMemberMark, 4);
    p->pending.unk04 = kMemberMark;
    p->receivedAhead.unk04 = kMemberMark;
    p->acknowledgedAhead.unk04 = kMemberMark;
    p->sendQueue.unk04 = kMemberMark;
    for (std::uint32_t& field : p->cleared258) {
        field = 0;
    }
    p->maxReceivedAhead = 0;
    return Address(self);
}

namespace {

void SetVtable(std::uint8_t* member, std::uint32_t vtable) { std::memcpy(member, &vtable, 4); }

// The destructor of a WCValSkipListDict<uint, CLMMessageBlock> member
// (its block at +0x7c); the empty error hook is left out.
void DestroyBlockDict(std::uint8_t* dict, bool destroyBase) {
    constexpr std::size_t kDictBlock = 0x7c;
    SetVtable(dict, vtables::kWCValSkipListDict_UIntMessageBlock);
    reinterpret_cast<framework::CLMMessageBlock*>(dict + kDictBlock)->Destroy();
    SetVtable(dict, vtables::kWCSkipListBase_UIntMessageBlock);
    S3RE_CALL(kSkipListClear, watcom::WCSkipNonTempBase_Clear)(dict, nullptr);
    if (destroyBase) {
        S3RE_CALL(kSkipListBaseDestroy, watcom::WCSkipNonTempBase_Destroy)(reinterpret_cast<std::uint32_t*>(dict),
                                                                           nullptr);
    } else {
        SetVtable(dict, vtables::kWCExcept);
    }
}

}  // namespace

// Purpose: destroys a lobby player's protocol state (its queues and
// lists).
std::uint32_t __fastcall Lobby_CPlayerProtocol_Destroy(void* self, void* edx) {
    static_cast<void>(edx);
    auto* const p = static_cast<PlayerProtocol*>(self);
    p->vtable = vtables::kCPlayerProtocol;
    S3RE_CALL(kGenericVectorBareResize, watcom::LobbyMessageVector_BareResize)(
        &p->sendQueue, nullptr, 0);
    p->sendQueue.length = 0;
    S3RE_CALL(kSkipListClear, watcom::WCSkipNonTempBase_Clear)(p->sentBlocks.list, nullptr);
    S3RE_CALL(kSkipListClear, watcom::WCSkipNonTempBase_Clear)(p->sends.list, nullptr);
    for (watcom::VectorBase* vector : {&p->acknowledgedAhead, &p->receivedAhead, &p->pending}) {
        reinterpret_cast<watcom::PtrVector*>(vector)->Resize(0);
        vector->length = 0;
    }
    DestroyBlockDict(p->blocks, false);
    for (watcom::VectorBase* vector : {&p->pending, &p->receivedAhead, &p->acknowledgedAhead}) {
        vector->vtable = vtables::kWCVectorBase_uint;
        S3RE_CALL(kUIntVectorDestroy, WCUIntVector_Destroy)(vector, nullptr);
    }
    SetVtable(p->sends.list, vtables::kReferenceSkipListBase);
    S3RE_CALL(kSkipListClear, watcom::WCSkipNonTempBase_Clear)(p->sends.list, nullptr);
    S3RE_CALL(kSkipListBaseDestroy, watcom::WCSkipNonTempBase_Destroy)(
        reinterpret_cast<std::uint32_t*>(p->sends.list), nullptr);
    DestroyBlockDict(p->sentBlocks.list, true);
    p->sendQueue.vtable = vtables::kWCVectorBase_CLMGeneric;
    return S3RE_CALL(kGenericVectorDestroy, watcom::ElementVectorDestructor_60a130)(
        &p->sendQueue, nullptr);
}

// Purpose: opens the connection to a lobby player, creating the player's
// protocol state on first use.
std::uint32_t __fastcall Lobby_CPlayerIndex_Open(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                 std::uint32_t c) {
    static_cast<void>(edx);
    auto* const entry = static_cast<PlayerIndex*>(self);
    EnsureProtocol(entry, a, b, c, kOpenCheckLine);
    return reinterpret_cast<lobby_protocol::PlayerProtocol*>(
               reinterpret_cast<lobby_protocol::PlayerProtocol*>(entry->protocol))
        ->Open();
}

// Purpose: answers a lobby player's connection request (accept or refuse),
// creating the player's protocol state on first use.
std::uint32_t __fastcall Lobby_CPlayerIndex_Answer(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                   std::uint32_t c, std::uint32_t accept, std::uint32_t value) {
    static_cast<void>(edx);
    auto* const entry = static_cast<PlayerIndex*>(self);
    EnsureProtocol(entry, a, b, c, kAnswerCheckLine);
    return reinterpret_cast<lobby_protocol::PlayerProtocol*>(
               reinterpret_cast<lobby_protocol::PlayerProtocol*>(entry->protocol))
        ->Answer(accept, value);
}

// Purpose: builds the lobby protocol object (the player index and its
// tables).
std::uint32_t __fastcall Lobby_CLobbyProtocol_Construct(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                        std::uint32_t c) {
    static_cast<void>(edx);
    auto* const p = static_cast<LobbyProtocol*>(self);
    S3RE_CALL(kObjectConstruct, Win32_CObject_Construct)(self, nullptr);
    S3RE_CALL(kResetRecord, Lobby_ResetRecord_603ef0)(p->record, nullptr);
    watcom::VectorBase& index = p->players;
    index.unk04 = 0;
    index.vtable = vtables::kWCBareVectorBase_LobbyPlayerIndex;
    index.capacity = kListCapacity;
    index.filled = 0;
    index.data = Address(msvc6::GameOperatorNew(kListCapacity * kPlayerIndexSize));
    if (index.data == 0) {
        index.capacity = 0;
    }
    index.length = 0;
    index.grow = kListGrow;
    index.vtable = vtables::kWCValOrderedVector_LobbyPlayerIndex;
    p->listener = a;
    p->unk40 = b;
    p->unk44 = c;
    p->vtable = vtables::kCLobbyProtocol;
    index.unk04 = kIndexMark;
    // Each table with the total that follows it.
    std::uint32_t* const bytes = p->bytesById;
    std::uint32_t* const counts = p->countById;
    for (std::size_t i = 0; i < lobby_protocol::kMessageIds + 1; ++i) {
        bytes[i] = 0;
        counts[i] = 0;
    }
    return Address(self);
}

// Purpose: destroys the lobby protocol object and every player's entry.
std::uint32_t __fastcall Lobby_CLobbyProtocol_Destroy(void* self, void* edx) {
    static_cast<void>(edx);
    auto* const p = static_cast<LobbyProtocol*>(self);
    p->vtable = vtables::kCLobbyProtocol;
    watcom::VectorBase& index = p->players;
    // WCValOrderedVector<CPlayerIndex>::clear, inlined.
    const std::int32_t keptFilled = index.filled < 0 ? index.filled : 0;
    DestroyEntries(&index);
    index.data = 0;
    index.filled = keptFilled;
    index.capacity = 0;
    index.length = 0;
    // The bare base's destructor (its block is always null here).
    index.vtable = vtables::kWCBareVectorBase_LobbyPlayerIndex;
    if (index.data != 0) {
        DestroyEntries(&index);
    }
    index.vtable = vtables::kWCExcept;
    return S3RE_CALL_AS(kObjectDestroy, Win32_CObject_Destroy, Fn0)(Address(self), nullptr);
}

// Purpose: the size of a lobby message block's data, checked to fit the
// 16-bit size field of the protocol.
std::uint32_t __fastcall Lobby_CLMMessageBlock_GetSize(framework::CLMMessageBlock* self, void* edx) {
    static_cast<void>(edx);
    auto* memory = reinterpret_cast<framework::CMemoryBlock*>(Address(self) + kMessageBlockMemory);
    if ((memory)->Size() > kMaxBlockSize) {
        protocol::CheckFailed(texts::kDataLengthAtMostUshrtMax, kBlockSizeCheckLine);
    }
    return (memory)->Size();
}

// Purpose: changes the connection timeout of a lobby player (probably),
// checking that the player is known.
std::uint32_t __fastcall Lobby_CLobbyProtocol_AdjustPlayerTimeout(lobby_protocol::LobbyProtocol* self, void* edx, std::uint32_t key,
                                                                  std::uint32_t value) {
    static_cast<void>(edx);
    if ((self->HasPlayer(key) & 0xFF) == 0) {
        protocol::CheckFailed(texts::kIsPlayerContained, kPlayerContainedLine);
    }
    auto* player = reinterpret_cast<lobby_protocol::PlayerProtocol*>(self->GetPlayer(key));
    return reinterpret_cast<lobby_protocol::PlayerProtocol*>(player)->AdjustConnectionTimeout(value);
}

// Purpose: applies the message ids of a lobby message to a player's
// protocol state (probably the acknowledgements it carries).
std::uint32_t __fastcall Lobby_CLobbyProtocol_AcknowledgeMessageIds(lobby_protocol::LobbyProtocol* self, void* edx, std::uint32_t key,
                                                                    std::uint32_t message) {
    static_cast<void>(edx);
    watcom::VectorBase local{};
    S3RE_CALL(kUIntBareVectorConstruct, watcom::BareVectorConstructor_5de130)(
        reinterpret_cast<watcom::VectorBase*>(&local), nullptr, kListCapacity);
    local.grow = kListGrow;
    local.length = 0;
    local.vtable = vtables::kWCValSortedVector_uint;
    framework::UndoOnUnwind(  // state 0
        [&] {
            watcom::VectorBase temporary;
            const std::uint32_t result =
                Address((reinterpret_cast<framework::CLMGeneric*>(message))
                            ->ReadDwordList(reinterpret_cast<watcom::VectorBase*>(&temporary)));
            framework::UndoOnUnwind(  // state 1
                [&] {
                    if (result != Address(&local)) {
                        if (reinterpret_cast<watcom::PtrVector*>(&local)->Resize(0) != 0 && local.length != 0) {
                            local.length = 0;
                        }
                        S3RE_CALL(kDwordVectorAssign, watcom::DwordVector_Assign)(
                            reinterpret_cast<watcom::VectorBase*>(&local), nullptr,
                            reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(result)));
                    }
                },
                [&] {
                    S3RE_CALL(kUIntSortedDestroy, watcom::VectorDestructor_457a10)(
                        reinterpret_cast<watcom::VectorBase*>(&temporary), nullptr);
                });
            temporary.vtable = vtables::kWCVectorBase_uint;
            S3RE_CALL(kUIntVectorDestroy, WCUIntVector_Destroy)(&temporary, nullptr);
            for (std::uint32_t i = 0; i < local.length; ++i) {
                const std::uint32_t at = watcom::CheckedIndex(&local, static_cast<std::int32_t>(i), [&] {
                    return reinterpret_cast<watcom::PtrVector*>(&local)->Resize(1);
                });
                const std::uint32_t id =
                    reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(local.data))[at];
                auto* player = reinterpret_cast<lobby_protocol::PlayerProtocol*>(self->GetPlayer(key));
                reinterpret_cast<lobby_protocol::PlayerProtocol*>(player)->ReceivedAcknowledge(id);
            }
        },
        [&] {
            S3RE_CALL(kUIntSortedDestroy, watcom::VectorDestructor_457a10)(
                reinterpret_cast<watcom::VectorBase*>(&local), nullptr);
        });
    std::uint32_t eax = 0;
    framework::UndoOnUnwind(  // state 2
        [&] {
            local.vtable = vtables::kWCBareVectorBase_uint;
            if (local.data != 0) {
                eax = msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(local.data)));
            }
        },
        [&] {
            S3RE_CALL(kVectorBaseDestroy, watcom::WCSkipNonTempBase_Destroy)(
                reinterpret_cast<std::uint32_t*>(&local), nullptr);
        });
    return eax;
}

// Purpose: asserts that a lobby player's connection is idle (throws the
// lobby's sync error otherwise).
std::uint32_t __fastcall Lobby_CPlayerProtocol_CheckIdle(lobby_protocol::PlayerProtocol* self, void* edx) {
    static_cast<void>(edx);
    const std::uint32_t idle = self->IsIdle_606550();
    if ((idle & 0xFF) == 0) {
        protocol::CheckFailedThrowing(kThrowSyncError, texts::kFalse, kIdleCheckLine);
    }
    return idle;
}

using Ctor4Fn = std::uint32_t(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t);
using Open3Fn = std::uint32_t(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t, std::uint32_t);
using Answer5Fn = std::uint32_t(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t, std::uint32_t,
                                             std::uint32_t, std::uint32_t);
using DtorFn = std::uint32_t(__fastcall*)(void*, void*);
using Fn2Hook = std::uint32_t(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t);

S3RE_HOOK(0x00603f20, Lobby_CPlayerProtocol_Construct, Ctor4Fn, Original_Lobby_CPlayerProtocol_Construct,
          Lobby_CPlayerProtocol_Construct);
S3RE_HOOK(0x00606970, Lobby_CPlayerIndex_Open, Open3Fn, Original_Lobby_CPlayerIndex_Open, Lobby_CPlayerIndex_Open);
S3RE_HOOK(0x00606a10, Lobby_CPlayerIndex_Answer, Answer5Fn, Original_Lobby_CPlayerIndex_Answer,
          Lobby_CPlayerIndex_Answer);
S3RE_HOOK(0x00606e00, Lobby_CLobbyProtocol_Construct, Open3Fn, Original_Lobby_CLobbyProtocol_Construct,
          Lobby_CLobbyProtocol_Construct);
S3RE_HOOK(0x00606ef0, Lobby_CLobbyProtocol_Destroy, DtorFn, Original_Lobby_CLobbyProtocol_Destroy,
          Lobby_CLobbyProtocol_Destroy);
S3RE_HOOK(0x00604120, Lobby_CPlayerProtocol_Destroy, DtorFn, Original_Lobby_CPlayerProtocol_Destroy,
          Lobby_CPlayerProtocol_Destroy);
S3RE_HOOK(0x006091c0, Lobby_CLobbyProtocol_AdjustPlayerTimeout, decltype(&Lobby_CLobbyProtocol_AdjustPlayerTimeout),
          Original_Lobby_CLobbyProtocol_AdjustPlayerTimeout, Lobby_CLobbyProtocol_AdjustPlayerTimeout);
S3RE_HOOK(0x00609420, Lobby_CLobbyProtocol_AcknowledgeMessageIds, decltype(&Lobby_CLobbyProtocol_AcknowledgeMessageIds),
          Original_Lobby_CLobbyProtocol_AcknowledgeMessageIds, Lobby_CLobbyProtocol_AcknowledgeMessageIds);
S3RE_HOOK(0x00606310, Lobby_CPlayerProtocol_CheckIdle, decltype(&Lobby_CPlayerProtocol_CheckIdle), Original_Lobby_CPlayerProtocol_CheckIdle,
          Lobby_CPlayerProtocol_CheckIdle);
S3RE_HOOK(0x00601550, Lobby_CLMMessageBlock_GetSize, decltype(&Lobby_CLMMessageBlock_GetSize), Original_Lobby_CLMMessageBlock_GetSize,
          Lobby_CLMMessageBlock_GetSize);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: both versions run on the scene kit (test/scene.h: its heap is the
// operator new / delete) with every callee a recording stub (the member
// constructors, CObject, the CPlayerProtocol constructor / Open / Answer,
// ThrowOutOfMemory, which then returns as a stub does) and timeGetTime
// faked. The index entries' slot 0 is the scene's fake vtable. Compared:
// EAX, the scene, the heap and all calls.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kSelf = 0x100;
constexpr std::size_t kEntries = 0xc00;
constexpr std::size_t kIdBlock = 0xd00;

std::uint32_t g_clock = 0;
std::uint32_t __stdcall FakeTimeGetTime() { return g_clock += 7; }

enum class Kind { PlayerProtocolCtor, Open, Answer, LobbyCtor, LobbyDtor, BlockSize, PlayerProtocolDtor, AdjustTimeout, AckIds, CheckIdle };

struct Op {
    const char* name;
    std::uintptr_t original;
    std::uintptr_t ours;
    Kind kind;
};

template <typename Fn>
std::uintptr_t Raw(Fn fn) {
    return reinterpret_cast<std::uintptr_t>(fn);
}

// Wrong version: the index mark one off.
std::uint32_t __fastcall WrongLobbyCtor(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    const std::uint32_t result = Lobby_CLobbyProtocol_Construct(self, edx, a, b, c);
    static_cast<LobbyProtocol*>(self)->players.unk04 = kIndexMark - 1;
    return result;
}

std::vector<Op> Ops(bool wrong) {
    return {
        {"PlayerProtocolCtor", Raw(Original_Lobby_CPlayerProtocol_Construct), Raw(&Lobby_CPlayerProtocol_Construct),
         Kind::PlayerProtocolCtor},
        {"Open", Raw(Original_Lobby_CPlayerIndex_Open), Raw(&Lobby_CPlayerIndex_Open), Kind::Open},
        {"Answer", Raw(Original_Lobby_CPlayerIndex_Answer), Raw(&Lobby_CPlayerIndex_Answer), Kind::Answer},
        {"LobbyCtor", Raw(Original_Lobby_CLobbyProtocol_Construct),
         wrong ? Raw(&WrongLobbyCtor) : Raw(&Lobby_CLobbyProtocol_Construct), Kind::LobbyCtor},
        {"LobbyDtor", Raw(Original_Lobby_CLobbyProtocol_Destroy), Raw(&Lobby_CLobbyProtocol_Destroy), Kind::LobbyDtor},
        {"PlayerProtocolDtor", Raw(Original_Lobby_CPlayerProtocol_Destroy), Raw(&Lobby_CPlayerProtocol_Destroy),
         Kind::PlayerProtocolDtor},
        {"AdjustTimeout", Raw(Original_Lobby_CLobbyProtocol_AdjustPlayerTimeout),
         Raw(&Lobby_CLobbyProtocol_AdjustPlayerTimeout), Kind::AdjustTimeout},
        {"AckIds", Raw(Original_Lobby_CLobbyProtocol_AcknowledgeMessageIds),
         Raw(&Lobby_CLobbyProtocol_AcknowledgeMessageIds), Kind::AckIds},
        {"CheckIdle", Raw(Original_Lobby_CPlayerProtocol_CheckIdle), Raw(&Lobby_CPlayerProtocol_CheckIdle),
         Kind::CheckIdle},
        {"BlockSize", Raw(Original_Lobby_CLMMessageBlock_GetSize), Raw(&Lobby_CLMMessageBlock_GetSize),
         Kind::BlockSize},
    };
}

std::uint32_t g_args[5];

void Setup(test::Rng& rng, const Op& op) {
    for (std::uint32_t& arg : g_args) {
        arg = rng.Next32();
    }
    void* const self = test::scene::ScenePtr(kSelf);
    if (op.kind == Kind::Open || op.kind == Kind::Answer) {
        auto* const entry = static_cast<PlayerIndex*>(self);
        entry->protocol = rng.Chance(1, 2) ? 0u : test::scene::SceneAt(0x2000);
    }
    if (op.kind == Kind::BlockSize) {
        // The CMemoryBlock's used size (+0xc of it).
        test::scene::Put32(kSelf + kMessageBlockMemory + 0xc,
                           rng.Chance(1, 2) ? rng.Below(0x10010) : (rng.Chance(1, 2) ? 0xFFFFu + rng.Below(3)
                                                                                     : rng.Next32()));
    }
    if (op.kind == Kind::LobbyDtor) {
        auto* const p = static_cast<LobbyProtocol*>(self);
        p->players.data = rng.Chance(1, 6) ? 0u : test::scene::SceneAt(kEntries);
        p->players.filled = rng.Chance(1, 6) ? static_cast<std::int32_t>(rng.Next32()) | INT32_MIN
                                           : static_cast<std::int32_t>(rng.Below(7));
        if (p->players.data == 0) {
            p->players.filled = rng.Chance(1, 2) ? 0 : -static_cast<std::int32_t>(rng.Below(3));
        }
        for (std::uint32_t k = 0; k < 8; ++k) {
            test::scene::Put32(kEntries + k * kPlayerIndexSize, test::scene::ThisVtableAddress());
        }
    }
}

std::uint32_t RunOp(const Op& op, std::uintptr_t fn) {
    void* const self = test::scene::ScenePtr(kSelf);
    switch (op.kind) {
        case Kind::PlayerProtocolCtor:
            return reinterpret_cast<Ctor4Fn>(fn)(self, nullptr, g_args[0], g_args[1], g_args[2], g_args[3]);
        case Kind::Open:
        case Kind::LobbyCtor:
            return reinterpret_cast<Open3Fn>(fn)(self, nullptr, g_args[0], g_args[1], g_args[2]);
        case Kind::Answer:
            return reinterpret_cast<Answer5Fn>(fn)(self, nullptr, g_args[0], g_args[1], g_args[2], g_args[3],
                                                   g_args[4]);
        case Kind::AdjustTimeout:
        case Kind::AckIds:
            return reinterpret_cast<Fn2Hook>(fn)(self, nullptr, g_args[0], g_args[1]);
        default:
            return reinterpret_cast<DtorFn>(fn)(self, nullptr);
    }
}

int Compare(test::Context& ctx, bool wrong, int cases) {
    const std::vector<Op> ops = Ops(wrong);
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(0x00, 1);
    state.thisResult = [](int, std::uint32_t, std::uint32_t*) { return test::scene::Current().rng.Next32(); };
    const auto random = [](CGameData*, std::uint32_t, const std::uint32_t*) {
        return test::scene::Current().rng.Next32();
    };
    // The CPlayerProtocol constructor: mostly `this`, sometimes null,
    // sometimes it throws (Open / Answer then free the block while the
    // exception unwinds).
    const auto constructed = [](CGameData* world, std::uint32_t ecx, const std::uint32_t*) {
        test::Rng& r = test::scene::Current().rng;
        if (r.Chance(1, 6)) {
            RaiseException(0xE0005152, 0, 0, nullptr);
        }
        return r.Chance(1, 4) ? 0u : ecx + static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world));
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
        if (rng.Chance(1, 6)) {
            options.failAllocation = 0;
        }
        const auto run = [&](std::uintptr_t fn) {
            test::CalleeStubs stubs;
            stubs.Install<2, kGenericVectorConstruct>(random);
            stubs.Install<3, kBlockDictConstruct>(random);
            stubs.Install<2, kMessageBlockConstruct>(random);
            stubs.Install<3, kReferenceDictConstruct>(random);
            stubs.Install<2, kSortedVectorConstruct>(random);
            stubs.Install<0, kBlockNodeConstruct>(random);
            stubs.Install<0, kResetRecord>(random);
            stubs.Install<0, kObjectConstruct>(random);
            stubs.Install<0, kObjectDestroy>(random);
            stubs.Install<1, kHasPlayer>([](CGameData*, std::uint32_t, const std::uint32_t*) {
                test::Rng& r = test::scene::Current().rng;
                return r.Chance(1, 4) ? (r.Next32() & ~0xFFu) : r.Next32() | 1u;
            });
            stubs.Install<1, kGetPlayer>(random);
            stubs.Install<1, kAdjustConnectionTimeout>(random);
            stubs.Install<1, kAcknowledgeId>(random);
            stubs.Install<0, kIsIdle>([](CGameData*, std::uint32_t, const std::uint32_t*) {
                test::Rng& r = test::scene::Current().rng;
                return r.Chance(1, 3) ? (r.Next32() & ~0xFFu) : r.Next32() | 1u;
            });
            // The message's ids: a uint vector written into the result
            // (fake vtable; ids in the scene), returned.
            stubs.Install<1, kMessageIds>([](CGameData*, std::uint32_t, const std::uint32_t* args) {
                test::Rng& r = test::scene::Current().rng;
                auto* const out = reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(args[0]));
                const std::uint32_t capacity = r.Below(7);
                out->vtable = test::scene::ThisVtableAddress();
                out->unk04 = 0;
                out->data = r.Chance(1, 8) ? 0u : test::scene::SceneAt(kIdBlock);
                out->capacity = capacity;
                out->filled = static_cast<std::int32_t>(r.Below(capacity + 1));
                out->length = r.Below(capacity + 1);
                out->grow = r.Below(6);
                if (out->data == 0) {  // a vector without block holds nothing
                    out->capacity = 0;
                    out->filled = 0;
                    out->length = 0;
                }
                return args[0];
            });
            stubs.Install<1, kGenericVectorBareResize>(random);
            stubs.Install<0, kSkipListClear>(random);
            stubs.Install<1, kPtrVectorResize>(random);
            stubs.Install<0, kUIntVectorDestroy>(random);
            stubs.Install<0, kSkipListBaseDestroy>(random);
            stubs.Install<0, kMessageBlockDestroy>(random);
            stubs.Install<0, kGenericVectorDestroy>(random);
            stubs.Install<0, kPlayerProtocolOpen>(random);
            stubs.Install<2, kPlayerProtocolAnswer>(random);
            stubs.Install<1, kThrowOutOfMemory>(random);
            if (op.kind != Kind::PlayerProtocolCtor) {
                stubs.Install<4, kPlayerProtocolConstruct>(constructed);
            }
            const auto patch = reinterpret_cast<std::uintptr_t>(&FakeTimeGetTime);
            test::PatchBytes(g_importTimeGetTime.address(), &patch, 4);
            g_clock = 1000;
            const test::scene::Result result =
                test::scene::Run(initial.data(), options, [&] { return RunOp(op, fn); }, &stubs);
            test::UnpatchBytes(g_importTimeGetTime.address());
            return result;
        };
        test::scene::Result a = run(op.original);
        test::scene::Result b = run(op.ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, op.name, i)) {
            ++failures;
        }
    }
    state.thisResult = nullptr;
    return failures;
}

}  // namespace

S3RE_TEST(LobbyProtocolLifetime_MatchOriginal) {
    Compare(ctx, false, 5000);
}

S3RE_TEST(LobbyProtocolLifetime_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, true, 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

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

#include "game/call.h"
#include "game/framework/exception_strings.h"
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
std::uint32_t __fastcall Lobby_CLobbyProtocol_HasPlayer(void* self, void*,
                                                        std::uint32_t key);  // game/net/protocol_index.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_GetPlayer(void* self, void*,
                                                        std::uint32_t key);  // game/net/protocol_index.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_AdjustConnectionTimeout(
    void* self, void*, std::uint32_t value);  // game/net/protocol_players.cpp
::s3re::watcom::VectorBase* __fastcall Lobby_CLMGeneric_ReadDwordList(
    void* self, void*, ::s3re::watcom::VectorBase* result);  // game/net/lobby_read_dword_list.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_ReceivedAcknowledge(
    void* self, void*, std::uint32_t msgid);  // game/net/protocol_received_ack.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_Construct(void* self, void* edx, std::uint32_t connection,
                                                         std::uint32_t arg27c, std::uint32_t key,
                                                         std::uint32_t arg250);  // game/net/protocol_lifetime.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Construct(
    void* self, void*, std::uint32_t key, std::uint32_t messageId);            // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_MessageBlockNode_Construct(void* self, void*);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_ResetRecord_603ef0(void* self, void*);          // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Destroy(void* self, void*);     // game/net/protocol_messages.cpp
std::uint32_t __fastcall WCUIntVector_Destroy(void* self, void*);        // game/framework/framework_small.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_Open(void* self, void*);  // game/net/protocol_player_state.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_Answer(void* self, void*, std::uint32_t accept,
                                                      std::uint32_t value);  // game/net/protocol_player_state.cpp
void* __fastcall Win32_CObject_Construct(void* self, void*);                 // game/framework/win32_classes.cpp
void __fastcall Win32_CObject_Destroy(void* self, void*);                    // game/framework/win32_classes.cpp
std::uint32_t __fastcall Lobby_MemoryBlock_Size(void* self, void*);          // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_IsIdle_606550(void* self, void*);  // game/net/protocol_players.cpp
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
// Lobby::priv::CPlayerProtocol (0x2ac bytes) as its constructor writes it.
struct PlayerProtocolObject {
    std::uint32_t vtable;               // +0x000 0x65d564
    std::uint8_t sendQueue[0x1c];       // +0x004 WCValOrderedVector<CLMGeneric>
    std::uint8_t received[0x7c];        // +0x020 WCValSkipListDict<uint, CLMMessageBlock> (its block at +0x7c)
    std::uint8_t receivedBlock[0x24];   // +0x09c its CLMMessageBlock
    std::uint8_t references[0x80];      // +0x0c0 WCValSkipListDict<uint, int>
    std::uint8_t sorted140[0x1c];       // +0x140 WCValSortedVector<uint>
    std::uint8_t sorted15c[0x1c];       // +0x15c WCValSortedVector<uint>
    std::uint8_t pending[0x1c];         // +0x178 WCValSortedVector<uint>
    std::uint32_t nextReceived;         // +0x194
    std::uint32_t unk198;               // +0x198
    std::uint32_t acknowledged;         // +0x19c
    std::uint8_t closeRequested;        // +0x1a0
    std::uint8_t unknown1a1[3];         // +0x1a1
    std::uint8_t blocks[0x78];          // +0x1a4 WCValSkipListDict<uint, CLMMessageBlock> (its node at +0x78)
    std::uint8_t blocksNode[0x28];      // +0x21c
    std::uint32_t pendingBlocks;        // +0x244
    std::uint32_t sinceStamp;           // +0x248
    std::uint32_t unk24c;               // +0x24c
    std::uint32_t stamp250;             // +0x250
    std::uint32_t timer;                // +0x254
    std::uint32_t cleared258[7];        // +0x258
    std::uint32_t unk274;               // +0x274
    std::int32_t state;                 // +0x278
    std::uint32_t arg27c;               // +0x27c
    std::uint32_t blockArg280;          // +0x280 the player's key
    std::uint32_t connection;           // +0x284
    std::uint32_t unk288[5];            // +0x288..+0x298
    std::uint8_t unk29c;                // +0x29c
    std::uint8_t unknown29d[3];         // +0x29d
    std::uint32_t randomId;             // +0x2a0
    std::uint32_t unk2a4;               // +0x2a4
    std::uint32_t timeout;              // +0x2a8
};
static_assert(sizeof(PlayerProtocolObject) == 0x2ac);
static_assert(offsetof(PlayerProtocolObject, blocks) == 0x1a4);
static_assert(offsetof(PlayerProtocolObject, pendingBlocks) == 0x244);
static_assert(offsetof(PlayerProtocolObject, cleared258) == 0x258);
static_assert(offsetof(PlayerProtocolObject, timeout) == 0x2a8);

// Lobby::priv::CPlayerIndex (12 bytes).
struct PlayerIndexObject {
    std::uint32_t vtable;    // +0
    std::uint32_t key;       // +4
    std::uint32_t protocol;  // +8 the player's CPlayerProtocol (owned)
};

// Lobby::CLobbyProtocol (0x854 bytes).
struct LobbyProtocolObject {
    std::uint32_t vtable;                // +0x000 0x65d5f4 (a Win32::CObject)
    std::uint8_t record[0x1c];           // +0x004 (0x603ef0)
    watcom::VectorBase index;            // +0x020 WCValOrderedVector<CPlayerIndex>
    std::uint32_t args[3];               // +0x03c
    std::uint8_t unknown048[4];          // +0x048
    std::uint32_t table04c[257];         // +0x04c
    std::uint32_t table450[257];         // +0x450
};
static_assert(offsetof(LobbyProtocolObject, index) == 0x20);
static_assert(offsetof(LobbyProtocolObject, args) == 0x3c);
static_assert(offsetof(LobbyProtocolObject, table450) == 0x450);
static_assert(sizeof(LobbyProtocolObject) == 0x854);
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
constexpr std::uintptr_t kMemoryBlockSize = 0x00601270;          // Lobby::CMemoryBlock::Size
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
void EnsureProtocol(PlayerIndexObject* self, std::uint32_t a, std::uint32_t b, std::uint32_t c,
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
    auto* const p = static_cast<PlayerProtocolObject*>(self);
    S3RE_CALL(kGenericVectorConstruct, watcom::VectorConstructor_60a070)(
        reinterpret_cast<watcom::VectorBase*>(p->sendQueue), nullptr, kListCapacity, kListGrow);
    std::uint32_t vtable = vtables::kWCValOrderedVector_CLMGeneric;
    std::memcpy(p->sendQueue, &vtable, 4);
    S3RE_CALL(kBlockDictConstruct, watcom::SkipListConstructor_609ed0)(
        reinterpret_cast<watcom::SkipNonTempBase*>(p->received), nullptr, kSkipListArgA, kSkipListArgB, 0);
    S3RE_CALL(kMessageBlockConstruct, Lobby_CLMMessageBlock_Construct)(p->receivedBlock, nullptr, 0, 0);
    vtable = vtables::kWCValSkipListDict_UIntMessageBlock;
    std::memcpy(p->received, &vtable, 4);
    S3RE_CALL(kReferenceDictConstruct, watcom::SkipListConstructor_609f20)(
        reinterpret_cast<watcom::SkipNonTempBase*>(p->references), nullptr, kSkipListArgA, kSkipListArgB, 0);
    vtable = vtables::kReferenceDict;
    std::memcpy(p->references, &vtable, 4);
    vtable = vtables::kWCValSortedVector_uint;
    S3RE_CALL(kSortedVectorConstruct, watcom::VectorConstructor_609f50)(
        reinterpret_cast<watcom::VectorBase*>(p->sorted140), nullptr, kListCapacity, kListGrow);
    std::memcpy(p->sorted140, &vtable, 4);
    S3RE_CALL(kSortedVectorConstruct, watcom::VectorConstructor_609f50)(
        reinterpret_cast<watcom::VectorBase*>(p->sorted15c), nullptr, kListCapacity, kListGrow);
    std::memcpy(p->sorted15c, &vtable, 4);
    S3RE_CALL(kSortedVectorConstruct, watcom::VectorConstructor_609f50)(
        reinterpret_cast<watcom::VectorBase*>(p->pending), nullptr, kListCapacity, kListGrow);
    std::memcpy(p->pending, &vtable, 4);
    p->nextReceived = 0;
    p->unk198 = 0;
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
    p->blockArg280 = key;
    for (std::uint32_t& field : p->unk288) {
        field = 0;
    }
    p->unk29c = 0;
    p->unk2a4 = 0;
    p->timeout = kDefaultTimeout;
    p->vtable = vtables::kCPlayerProtocol;
    // The +4 field of the first five members.
    std::memcpy(p->received + 4, &kMemberMark, 4);
    std::memcpy(p->pending + 4, &kMemberMark, 4);
    std::memcpy(p->sorted15c + 4, &kMemberMark, 4);
    std::memcpy(p->sorted140 + 4, &kMemberMark, 4);
    std::memcpy(p->sendQueue + 4, &kMemberMark, 4);
    for (std::uint32_t& field : p->cleared258) {
        field = 0;
    }
    return Address(self);
}

namespace {

void SetVtable(std::uint8_t* member, std::uint32_t vtable) { std::memcpy(member, &vtable, 4); }

// A member vector's length (+0x14) set to 0.
void ClearLength(std::uint8_t* member) {
    constexpr std::uint32_t kZero = 0;
    std::memcpy(member + offsetof(watcom::VectorBase, length), &kZero, 4);
}

// The destructor of a WCValSkipListDict<uint, CLMMessageBlock> member
// (its block at +0x7c); the empty error hook is left out.
void DestroyBlockDict(std::uint8_t* dict, bool destroyBase) {
    constexpr std::size_t kDictBlock = 0x7c;
    SetVtable(dict, vtables::kWCValSkipListDict_UIntMessageBlock);
    S3RE_CALL(kMessageBlockDestroy, Lobby_CLMMessageBlock_Destroy)(dict + kDictBlock, nullptr);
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
    auto* const p = static_cast<PlayerProtocolObject*>(self);
    p->vtable = vtables::kCPlayerProtocol;
    S3RE_CALL(kGenericVectorBareResize, watcom::LobbyMessageVector_BareResize)(
        reinterpret_cast<watcom::VectorBase*>(p->sendQueue), nullptr, 0);
    ClearLength(p->sendQueue);
    S3RE_CALL(kSkipListClear, watcom::WCSkipNonTempBase_Clear)(p->received, nullptr);
    S3RE_CALL(kSkipListClear, watcom::WCSkipNonTempBase_Clear)(p->references, nullptr);
    for (std::uint8_t* vector : {p->sorted140, p->sorted15c, p->pending}) {
        S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(reinterpret_cast<watcom::PtrVector*>(vector),
                                                              nullptr, 0);
        ClearLength(vector);
    }
    DestroyBlockDict(p->blocks, false);
    for (std::uint8_t* vector : {p->pending, p->sorted15c, p->sorted140}) {
        SetVtable(vector, vtables::kWCVectorBase_uint);
        S3RE_CALL(kUIntVectorDestroy, WCUIntVector_Destroy)(vector, nullptr);
    }
    SetVtable(p->references, vtables::kReferenceSkipListBase);
    S3RE_CALL(kSkipListClear, watcom::WCSkipNonTempBase_Clear)(p->references, nullptr);
    S3RE_CALL(kSkipListBaseDestroy, watcom::WCSkipNonTempBase_Destroy)(
        reinterpret_cast<std::uint32_t*>(p->references), nullptr);
    DestroyBlockDict(p->received, true);
    SetVtable(p->sendQueue, vtables::kWCVectorBase_CLMGeneric);
    return S3RE_CALL(kGenericVectorDestroy, watcom::ElementVectorDestructor_60a130)(
        reinterpret_cast<watcom::VectorBase*>(p->sendQueue), nullptr);
}

// Purpose: opens the connection to a lobby player, creating the player's
// protocol state on first use.
std::uint32_t __fastcall Lobby_CPlayerIndex_Open(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                 std::uint32_t c) {
    static_cast<void>(edx);
    auto* const entry = static_cast<PlayerIndexObject*>(self);
    EnsureProtocol(entry, a, b, c, kOpenCheckLine);
    return S3RE_CALL(kPlayerProtocolOpen, Lobby_CPlayerProtocol_Open)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(entry->protocol)), nullptr);
}

// Purpose: answers a lobby player's connection request (accept or refuse),
// creating the player's protocol state on first use.
std::uint32_t __fastcall Lobby_CPlayerIndex_Answer(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                   std::uint32_t c, std::uint32_t accept, std::uint32_t value) {
    static_cast<void>(edx);
    auto* const entry = static_cast<PlayerIndexObject*>(self);
    EnsureProtocol(entry, a, b, c, kAnswerCheckLine);
    return S3RE_CALL(kPlayerProtocolAnswer, Lobby_CPlayerProtocol_Answer)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(entry->protocol)), nullptr, accept, value);
}

// Purpose: builds the lobby protocol object (the player index and its
// tables).
std::uint32_t __fastcall Lobby_CLobbyProtocol_Construct(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                        std::uint32_t c) {
    static_cast<void>(edx);
    auto* const p = static_cast<LobbyProtocolObject*>(self);
    S3RE_CALL(kObjectConstruct, Win32_CObject_Construct)(self, nullptr);
    S3RE_CALL(kResetRecord, Lobby_ResetRecord_603ef0)(p->record, nullptr);
    watcom::VectorBase& index = p->index;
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
    p->args[0] = a;
    p->args[1] = b;
    p->args[2] = c;
    p->vtable = vtables::kCLobbyProtocol;
    index.unk04 = kIndexMark;
    for (std::size_t i = 0; i < 257; ++i) {
        p->table04c[i] = 0;
        p->table450[i] = 0;
    }
    return Address(self);
}

// Purpose: destroys the lobby protocol object and every player's entry.
std::uint32_t __fastcall Lobby_CLobbyProtocol_Destroy(void* self, void* edx) {
    static_cast<void>(edx);
    auto* const p = static_cast<LobbyProtocolObject*>(self);
    p->vtable = vtables::kCLobbyProtocol;
    watcom::VectorBase& index = p->index;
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
std::uint32_t __fastcall Lobby_CLMMessageBlock_GetSize(void* self, void* edx) {
    static_cast<void>(edx);
    const std::uint32_t memory = Address(self) + kMessageBlockMemory;
    if (S3RE_CALL(kMemoryBlockSize, Lobby_MemoryBlock_Size)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(memory)), nullptr) > kMaxBlockSize) {
        protocol::CheckFailed(texts::kDataLengthAtMostUshrtMax, kBlockSizeCheckLine);
    }
    return S3RE_CALL(kMemoryBlockSize, Lobby_MemoryBlock_Size)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(memory)), nullptr);
}

// Purpose: changes the connection timeout of a lobby player (probably),
// checking that the player is known.
std::uint32_t __fastcall Lobby_CLobbyProtocol_AdjustPlayerTimeout(void* self, void* edx, std::uint32_t key,
                                                                  std::uint32_t value) {
    static_cast<void>(edx);
    if ((S3RE_CALL(kHasPlayer, Lobby_CLobbyProtocol_HasPlayer)(self, nullptr, key) & 0xFF) == 0) {
        protocol::CheckFailed(texts::kIsPlayerContained, kPlayerContainedLine);
    }
    const std::uint32_t player = S3RE_CALL(kGetPlayer, Lobby_CLobbyProtocol_GetPlayer)(self, nullptr, key);
    return S3RE_CALL(kAdjustConnectionTimeout, Lobby_CPlayerProtocol_AdjustConnectionTimeout)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(player)), nullptr, value);
}

// Purpose: applies the message ids of a lobby message to a player's
// protocol state (probably the acknowledgements it carries).
std::uint32_t __fastcall Lobby_CLobbyProtocol_AcknowledgeMessageIds(void* self, void* edx, std::uint32_t key,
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
            const std::uint32_t result = Address(S3RE_CALL(kMessageIds, Lobby_CLMGeneric_ReadDwordList)(
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(message)), nullptr,
                reinterpret_cast<watcom::VectorBase*>(&temporary)));
            framework::UndoOnUnwind(  // state 1
                [&] {
                    if (result != Address(&local)) {
                        if (S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(
                                reinterpret_cast<watcom::PtrVector*>(&local), nullptr, 0) != 0 &&
                            local.length != 0) {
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
                    return S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(
                        reinterpret_cast<watcom::PtrVector*>(&local), nullptr, 1);
                });
                const std::uint32_t id =
                    reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(local.data))[at];
                const std::uint32_t player =
                    S3RE_CALL(kGetPlayer, Lobby_CLobbyProtocol_GetPlayer)(self, nullptr, key);
                S3RE_CALL(kAcknowledgeId, Lobby_CPlayerProtocol_ReceivedAcknowledge)(
                    reinterpret_cast<void*>(static_cast<std::uintptr_t>(player)), nullptr, id);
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
std::uint32_t __fastcall Lobby_CPlayerProtocol_CheckIdle(void* self, void* edx) {
    static_cast<void>(edx);
    const std::uint32_t idle = S3RE_CALL(kIsIdle, Lobby_CPlayerProtocol_IsIdle_606550)(self, nullptr);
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
S3RE_HOOK(0x006091c0, Lobby_CLobbyProtocol_AdjustPlayerTimeout, Fn2Hook,
          Original_Lobby_CLobbyProtocol_AdjustPlayerTimeout, Lobby_CLobbyProtocol_AdjustPlayerTimeout);
S3RE_HOOK(0x00609420, Lobby_CLobbyProtocol_AcknowledgeMessageIds, Fn2Hook,
          Original_Lobby_CLobbyProtocol_AcknowledgeMessageIds, Lobby_CLobbyProtocol_AcknowledgeMessageIds);
S3RE_HOOK(0x00606310, Lobby_CPlayerProtocol_CheckIdle, DtorFn, Original_Lobby_CPlayerProtocol_CheckIdle,
          Lobby_CPlayerProtocol_CheckIdle);
S3RE_HOOK(0x00601550, Lobby_CLMMessageBlock_GetSize, DtorFn, Original_Lobby_CLMMessageBlock_GetSize,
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
    static_cast<LobbyProtocolObject*>(self)->index.unk04 = kIndexMark - 1;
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
        auto* const entry = static_cast<PlayerIndexObject*>(self);
        entry->protocol = rng.Chance(1, 2) ? 0u : test::scene::SceneAt(0x2000);
    }
    if (op.kind == Kind::BlockSize) {
        // The CMemoryBlock's used size (+0xc of it).
        test::scene::Put32(kSelf + kMessageBlockMemory + 0xc,
                           rng.Chance(1, 2) ? rng.Below(0x10010) : (rng.Chance(1, 2) ? 0xFFFFu + rng.Below(3)
                                                                                     : rng.Next32()));
    }
    if (op.kind == Kind::LobbyDtor) {
        auto* const p = static_cast<LobbyProtocolObject*>(self);
        p->index.data = rng.Chance(1, 6) ? 0u : test::scene::SceneAt(kEntries);
        p->index.filled = rng.Chance(1, 6) ? static_cast<std::int32_t>(rng.Next32()) | INT32_MIN
                                           : static_cast<std::int32_t>(rng.Below(7));
        if (p->index.data == 0) {
            p->index.filled = rng.Chance(1, 2) ? 0 : -static_cast<std::int32_t>(rng.Below(3));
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

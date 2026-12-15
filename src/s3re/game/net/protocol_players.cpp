// Small members of the lobby protocol's per-player state and of the
// classes around it (Dirk\protocol.cpp and the unnamed code after it):
// Lobby::priv::CPlayerProtocol (one per connected player, 0x2ac bytes),
// Lobby::CLobbyProtocol (the players, looked up by index), a time stamp,
// and wrappers of the protocol's Watcom containers. All thiscall; names are
// ours. Callees that other work owns or that are not reimplemented yet are
// called through their S3.EXE addresses.
//
// Lobby_CTimeStamp_Now (0x00604410): () +0 = timeGetTime() (through the
//   import 0x655358). EAX = this.
// Lobby_CTimeStamp_Since (0x00609910): (t) EAX = +0 - t.
// Lobby_CTimeStamp_Set (0x00609c30): (t) +0 = t. EAX = t.
// Lobby::CLMGeneric copy constructor (0x006045a0): (other) CMemoryBlock copy
//   of other+4 at +4 (0x600e40), vtable 0x65d52c. EAX = this.
// CPlayerProtocol::SetClosed (0x00604780): state (+0x278) = 8. EAX is not
//   set (no caller reads it).
// CPlayerProtocol::IsClosedOrIdle (0x00604980): EAX = state is 0, 7 or 8.
// CPlayerProtocol::CloseKind (0x006049a0): EAX = 1 for state 7, 2 for state
//   8, else 0.
// CPlayerProtocol::Send (0x006051a0): (const CLMGeneric* msg) ret 4: in the
//   states 1..4 the message goes to 0x60a420 (ECX = this + 4, the
//   connection +0x18 and msg) and EAX is its result; otherwise EAX = state.
// CPlayerProtocol::SetTimer_6062f0 (0x006062f0): (v) +0x24c = 0, +0x254 = v.
//   EAX = v.
// CPlayerProtocol::IsIdle_606550 (0x00606550): EAX = 1 if +0x170 is 0 or
//   +0x244 is not 0, else 0.
// CPlayerProtocol::GetState (0x00606570): EAX = state.
// CPlayerProtocol::AdjustConnectionTimeout (0x00606580): (v) +0x2a8 = v,
//   then a CLMAdjustConnectionTimeout(v) is sent (Send) and destroyed. EAX
//   = ~CLMGeneric's.
// CPlayerIndex scalar deleting destructor (0x00606610) and destructor
//   (0x00606950): vtable 0x65d5ec; the object at +8, if any, is deleted
//   through its vtable slot 0 (flag 1). The destructor's EAX is a leftover
//   (that call's, or the caller's): no caller reads more than the deleting
//   destructor's `this`.
// CLobbyProtocol forwarders: 0x00608ea0 (index) and 0x00608ec0 (index):
//   0x604790 / 0x606310 on the player 0x609010(index) returns; 0x006095e0
//   (index, unused) ret 8: 0x606050 on it; 0x006095b0 (index, const
//   CLMGeneric* msg) ret 8: if 0x608ee0(index) (AL): 0x605d90(msg's dword
//   payload, 0x6038f0) on the player. EAX: the last callee's.
// CLobbyProtocol::GetPlayerCount (0x00608f70): EAX = +0x34.
// Lobby_RemoveKey_609c10 (0x00609c10): (const dword* key) +0x78 = *key, then
//   the skip list's base_remove (0x60be20) of &+0x78. EAX = its.
// Lobby_MessageBlockNode_Construct (0x00609f00): () a CLMMessageBlock(0, 0)
//   at +4 (0x601370). EAX = this.
// Lobby_MessageVector_Resize_60b1c0 (0x0060b1c0) /
// Lobby_PlayerIndexVector_Resize_60b280 (0x0060b280): (n) resize of a
//   Watcom value vector of CLMGeneric / CPlayerIndex: EAX = the
//   reallocation 0x60a1d0(n) / 0x60a820(n) on this; when that is not 0 and
//   the length (+0x14) > n (unsigned), the length = n.
// WCIsvSListBase::find (0x0060b4e0): (index) EAX = the first dword of
//   base_bfind(index) (0x60b4b0), or 0 when that is null.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/protocol.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_MemoryBlock_Copy(void* self, void*,
                                                const void* other);  // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall Lobby_CLMAdjustConnectionTimeout_Construct(
    void* self, void*, std::uint32_t value);                           // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);  // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_GetPlayer(void* self, void*,
                                                        std::uint32_t key);  // game/net/protocol_index.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_Close(void* self, void*);     // game/net/protocol_player_state.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_CheckIdle(void* self, void* edx);  // game/net/protocol_lifetime.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_ReceivedCloseConnection(
    void* self, void*);  // game/net/protocol_player_state.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_HasPlayer(void* self, void*,
                                                        std::uint32_t key);    // game/net/protocol_index.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_GetDwordPayload(void* self, void*);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_AcknowledgeUpTo(
    void* self, void*, std::uint32_t value);  // game/net/protocol_index.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Construct(
    void* self, void*, std::uint32_t key, std::uint32_t messageId);  // game/net/protocol_messages.cpp
}  // namespace s3re::game
namespace s3re::watcom {
struct IsvSList;
struct SLink;
std::uint32_t __fastcall LobbyMessageVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                                     std::uint32_t value);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseRemove(void* self, void*,
                                                      std::uint32_t key);                // watcom/skiplist_ops.cpp
SLink* __fastcall WCIsvSListBase_BeforeFind(IsvSList* self, void*, std::int32_t index);  // watcom/isv_slist.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using framework::CLMGeneric;
using framework::CPlayerIndex;

#pragma pack(push, 1)
// Lobby::priv::CPlayerProtocol (0x2ac bytes, operator new in 0x606970): the
// fields the members here use.
struct PlayerProtocol {
    std::uint32_t vtable;                // +0x000
    std::uint8_t sendQueue[0x14];        // +0x004 the object 0x60a420 sends through (unidentified)
    std::uint32_t connection;            // +0x018 passed to 0x60a420 with each message
    std::uint8_t unknown01c[0x154];      // +0x01c
    std::uint32_t unk170;                // +0x170 (IsIdle_606550: 0 = idle)
    std::uint8_t unknown174[0xd0];       // +0x174
    std::uint32_t pendingBlocks;         // +0x244 (non-zero while a message block is waiting, 0x605840)
    std::uint8_t unknown248[4];          // +0x248
    std::uint32_t unk24c;                // +0x24c set to 0 by SetTimer_6062f0
    std::uint8_t unknown250[4];          // +0x250
    std::uint32_t unk254;                // +0x254 set by SetTimer_6062f0
    std::uint8_t unknown258[0x20];       // +0x258
    std::int32_t state;                  // +0x278 the connection state, 0..8
    std::uint8_t unknown27c[0x2c];       // +0x27c
    std::uint32_t timeout;               // +0x2a8 the last value AdjustConnectionTimeout sent
};
static_assert(offsetof(PlayerProtocol, connection) == 0x18);
static_assert(offsetof(PlayerProtocol, unk170) == 0x170);
static_assert(offsetof(PlayerProtocol, pendingBlocks) == 0x244);
static_assert(offsetof(PlayerProtocol, unk254) == 0x254);
static_assert(offsetof(PlayerProtocol, state) == 0x278);
static_assert(sizeof(PlayerProtocol) == 0x2ac);

// Lobby::CLobbyProtocol: the player count.
struct LobbyProtocol {
    std::uint8_t unknown00[0x34];  // +0x00 (+0x20 a dictionary, +0x28 the index vector, ...)
    std::uint32_t playerCount;     // +0x34
};
static_assert(offsetof(LobbyProtocol, playerCount) == 0x34);

// The vector of 0x60b1c0 / 0x60b280 (+8 elements, +0xc allocated, +0x10
// constructed).
struct ResizableVector {
    std::uint8_t unknown00[0x14];  // +0x00
    std::uint32_t length;          // +0x14
};
static_assert(offsetof(ResizableVector, length) == 0x14);

// The object of 0x609c10 (a skip list; +0x78 holds the key to remove).
struct KeyedList {
    std::uint8_t unknown00[0x78];  // +0x00
    std::uint32_t removeKey;       // +0x78
};
static_assert(offsetof(KeyedList, removeKey) == 0x78);
#pragma pack(pop)

// The connection states (+0x278) the members here test (names from what
// they do; 1..4 are the states in which messages are sent).
enum class ConnectionState : std::int32_t {
    Idle = 0,
    FirstSending = 1,
    LastSending = 4,
    ClosedByPeer = 7,
    Closed = 8,
};

constexpr std::uint32_t kDeleteFlag = 1;

constexpr std::uintptr_t kMemoryBlockCopy = 0x00600e40;
constexpr std::uintptr_t kGenericDestroy = 0x00602190;
constexpr std::uintptr_t kAdjustTimeoutConstruct = 0x00603bc0;
constexpr std::uintptr_t kSendQueueSend = 0x0060a420;
constexpr std::uintptr_t kPlayerSend = 0x006051a0;
constexpr std::uintptr_t kPlayerIndexDestroy = 0x00606950;
constexpr std::uintptr_t kGetPlayer = 0x00609010;
constexpr std::uintptr_t kPlayerUpdate_604790 = 0x00604790;
constexpr std::uintptr_t kPlayerUpdate_606310 = 0x00606310;
constexpr std::uintptr_t kPlayerUpdate_606050 = 0x00606050;
constexpr std::uintptr_t kPlayerReceive_605d90 = 0x00605d90;
constexpr std::uintptr_t kHasPlayer = 0x00608ee0;
constexpr std::uintptr_t kSkipListRemove = 0x0060be20;
constexpr std::uintptr_t kMessageBlockConstruct = 0x00601370;
S3RE_CODE_CONSTANT std::uintptr_t kReallocate_60a1d0 = S3RE_CODE(0x0060a1d0, LobbyMessageVector_BareResize);
S3RE_CODE_CONSTANT std::uintptr_t kReallocate_60a820 = S3RE_CODE(0x0060a820, LobbyPlayerIndexVector_BareResize);
constexpr std::uintptr_t kIsvListBaseBfind = 0x0060b4b0;
constexpr std::uintptr_t kGetDwordPayload = 0x006038f0;

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using This1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using This2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);

std::uint32_t Call(std::uintptr_t address, void* self) {
    return reinterpret_cast<ThisFn>(address)(self, nullptr);
}

std::uint32_t Call(std::uintptr_t address, void* self, std::uint32_t a) {
    return reinterpret_cast<This1Fn>(address)(self, nullptr, a);
}

std::uint32_t Call(std::uintptr_t address, void* self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<This2Fn>(address)(self, nullptr, a, b);
}

std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

void* Pointer(std::uint32_t address) {
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(address));
}

PlayerProtocol* Player(void* self) {
    return static_cast<PlayerProtocol*>(self);
}

std::int32_t State(void* self) {
    return Player(self)->state;
}

}  // namespace

std::uint32_t __fastcall Lobby_CTimeStamp_Now(void* self, void* edx);
std::uint32_t __fastcall Lobby_CTimeStamp_Since(void* self, void* edx, std::uint32_t t);
std::uint32_t __fastcall Lobby_CTimeStamp_Set(void* self, void* edx, std::uint32_t t);
std::uint32_t __fastcall Lobby_CLMGeneric_CopyConstruct(void* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall Lobby_CPlayerProtocol_SetClosed(void* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_IsClosedOrIdle(void* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_CloseKind(void* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_Send(void* self, void* edx, std::uint32_t message);
std::uint32_t __fastcall Lobby_CPlayerProtocol_SetTimer_6062f0(void* self, void* edx, std::uint32_t value);
std::uint32_t __fastcall Lobby_CPlayerProtocol_IsIdle_606550(void* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_GetState(void* self, void* edx);
std::uint32_t __fastcall Lobby_CPlayerProtocol_AdjustConnectionTimeout(void* self, void* edx, std::uint32_t value);
std::uint32_t __fastcall Lobby_CPlayerIndex_ScalarDeletingDestructor(void* self, void* edx, std::uint32_t flags);
std::uint32_t __fastcall Lobby_CPlayerIndex_Destroy(void* self, void* edx);
std::uint32_t __fastcall Lobby_CLobbyProtocol_Update_608ea0(void* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall Lobby_CLobbyProtocol_Update_608ec0(void* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall Lobby_CLobbyProtocol_OnCloseConnection(void* self, void* edx, std::uint32_t index,
                                                           std::uint32_t unused);
std::uint32_t __fastcall Lobby_CLobbyProtocol_OnMinMissingAcknowledge(void* self, void* edx, std::uint32_t index,
                                                            std::uint32_t message);
std::uint32_t __fastcall Lobby_CLobbyProtocol_GetPlayerCount(void* self, void* edx);
std::uint32_t __fastcall Lobby_RemoveKey_609c10(void* self, void* edx, std::uint32_t key);
std::uint32_t __fastcall Lobby_MessageBlockNode_Construct(void* self, void* edx);
std::uint32_t __fastcall Lobby_MessageVector_Resize_60b1c0(void* self, void* edx, std::uint32_t x);
std::uint32_t __fastcall Lobby_PlayerIndexVector_Resize_60b280(void* self, void* edx, std::uint32_t x);
std::uint32_t __fastcall WCIsvSListBase_Find(void* self, void* edx, std::uint32_t index);

// --- a time stamp -------------------------------------------------------------

S3RE_HOOK(0x00604410, Lobby_CTimeStamp_Now, ThisFn, Original_Lobby_CTimeStamp_Now, Lobby_CTimeStamp_Now);

// Purpose: Stamps an object with the current time (ms).
std::uint32_t __fastcall Lobby_CTimeStamp_Now(void* self, void* /*edx*/) {
    const TimeGetTimeImport timeGetTimeImport = g_importTimeGetTime;
    *static_cast<std::uint32_t*>(self) = timeGetTimeImport();
    return Address(self);
}

S3RE_HOOK(0x00609910, Lobby_CTimeStamp_Since, This1Fn, Original_Lobby_CTimeStamp_Since, Lobby_CTimeStamp_Since);

// Purpose: The time between a stamp and an earlier time (ms).
std::uint32_t __fastcall Lobby_CTimeStamp_Since(void* self, void* /*edx*/, std::uint32_t t) {
    return *static_cast<const std::uint32_t*>(self) - t;
}

S3RE_HOOK(0x00609c30, Lobby_CTimeStamp_Set, This1Fn, Original_Lobby_CTimeStamp_Set, Lobby_CTimeStamp_Set);

// Purpose: Sets a time stamp.
std::uint32_t __fastcall Lobby_CTimeStamp_Set(void* self, void* /*edx*/, std::uint32_t t) {
    *static_cast<std::uint32_t*>(self) = t;
    return t;
}

// --- CLMGeneric ---------------------------------------------------------------

S3RE_HOOK(0x006045a0, Lobby_CLMGeneric_CopyConstruct, This1Fn, Original_Lobby_CLMGeneric_CopyConstruct,
          Lobby_CLMGeneric_CopyConstruct);

// Purpose: Copy constructor of a protocol message.
std::uint32_t __fastcall Lobby_CLMGeneric_CopyConstruct(void* self, void* /*edx*/, std::uint32_t other) {
    CLMGeneric* const message = static_cast<CLMGeneric*>(self);
    S3RE_CALL(kMemoryBlockCopy, Lobby_MemoryBlock_Copy)(&message->block, nullptr,
                                                        &static_cast<CLMGeneric*>(Pointer(other))->block);
    message->vtable = vtables::kCLMGeneric;
    return Address(self);
}

// --- CPlayerProtocol ----------------------------------------------------------

S3RE_HOOK(0x00604780, Lobby_CPlayerProtocol_SetClosed, ThisFn, Original_Lobby_CPlayerProtocol_SetClosed,
          Lobby_CPlayerProtocol_SetClosed);

// Purpose: Marks a player's protocol connection as closed.
std::uint32_t __fastcall Lobby_CPlayerProtocol_SetClosed(void* self, void* /*edx*/) {
    Player(self)->state = static_cast<std::int32_t>(ConnectionState::Closed);
    return 0;  // EAX not set by the original; no caller reads it
}

S3RE_HOOK(0x00604980, Lobby_CPlayerProtocol_IsClosedOrIdle, ThisFn, Original_Lobby_CPlayerProtocol_IsClosedOrIdle,
          Lobby_CPlayerProtocol_IsClosedOrIdle);

// Purpose: Whether a player's protocol connection is not active (never
// opened, or closed by either side).
std::uint32_t __fastcall Lobby_CPlayerProtocol_IsClosedOrIdle(void* self, void* /*edx*/) {
    const auto state = static_cast<ConnectionState>(State(self));
    return state == ConnectionState::Idle || state == ConnectionState::ClosedByPeer ||
                   state == ConnectionState::Closed
               ? 1
               : 0;
}

S3RE_HOOK(0x006049a0, Lobby_CPlayerProtocol_CloseKind, ThisFn, Original_Lobby_CPlayerProtocol_CloseKind,
          Lobby_CPlayerProtocol_CloseKind);

// Purpose: How a player's protocol connection was closed (1 or 2), or 0
// while it isn't.
std::uint32_t __fastcall Lobby_CPlayerProtocol_CloseKind(void* self, void* /*edx*/) {
    switch (static_cast<ConnectionState>(State(self))) {
        case ConnectionState::ClosedByPeer: return 1;
        case ConnectionState::Closed: return 2;
        default: return 0;
    }
}

S3RE_HOOK(0x006051a0, Lobby_CPlayerProtocol_Send, This1Fn, Original_Lobby_CPlayerProtocol_Send,
          Lobby_CPlayerProtocol_Send);

// Purpose: Sends a protocol message to a player while the connection is in
// a sending state.
std::uint32_t __fastcall Lobby_CPlayerProtocol_Send(void* self, void* /*edx*/, std::uint32_t message) {
    const std::int32_t state = State(self);
    if (state < static_cast<std::int32_t>(ConnectionState::FirstSending) ||
        state > static_cast<std::int32_t>(ConnectionState::LastSending)) {
        return static_cast<std::uint32_t>(state);
    }
    return S3RE_CALL(kSendQueueSend, watcom::LobbyMessageVector_InsertAt)(
        reinterpret_cast<watcom::VectorBase*>(Player(self)->sendQueue), nullptr, Player(self)->connection,
        message);
}

S3RE_HOOK(0x006062f0, Lobby_CPlayerProtocol_SetTimer_6062f0, This1Fn, Original_Lobby_CPlayerProtocol_SetTimer_6062f0,
          Lobby_CPlayerProtocol_SetTimer_6062f0);

// Purpose: Sets a value of a player's protocol state and clears the one
// before it (probably a timer and its start; meaning not known yet).
std::uint32_t __fastcall Lobby_CPlayerProtocol_SetTimer_6062f0(void* self, void* /*edx*/, std::uint32_t value) {
    Player(self)->unk24c = 0;
    Player(self)->unk254 = value;
    return value;
}

S3RE_HOOK(0x00606550, Lobby_CPlayerProtocol_IsIdle_606550, ThisFn, Original_Lobby_CPlayerProtocol_IsIdle_606550,
          Lobby_CPlayerProtocol_IsIdle_606550);

// Purpose: A condition on a player's protocol state (+0x170 clear or a
// message block waiting); meaning not known yet.
std::uint32_t __fastcall Lobby_CPlayerProtocol_IsIdle_606550(void* self, void* /*edx*/) {
    return Player(self)->unk170 == 0 || Player(self)->pendingBlocks != 0 ? 1 : 0;
}

S3RE_HOOK(0x00606570, Lobby_CPlayerProtocol_GetState, ThisFn, Original_Lobby_CPlayerProtocol_GetState,
          Lobby_CPlayerProtocol_GetState);

// Purpose: The state of a player's protocol connection.
std::uint32_t __fastcall Lobby_CPlayerProtocol_GetState(void* self, void* /*edx*/) {
    return static_cast<std::uint32_t>(State(self));
}

S3RE_HOOK(0x00606580, Lobby_CPlayerProtocol_AdjustConnectionTimeout, This1Fn,
          Original_Lobby_CPlayerProtocol_AdjustConnectionTimeout, Lobby_CPlayerProtocol_AdjustConnectionTimeout);

// Purpose: Tells a player the new connection timeout (and remembers it).
std::uint32_t __fastcall Lobby_CPlayerProtocol_AdjustConnectionTimeout(void* self, void* /*edx*/,
                                                                      std::uint32_t value) {
    Player(self)->timeout = value;
    CLMGeneric message;
    S3RE_CALL(kAdjustTimeoutConstruct, Lobby_CLMAdjustConnectionTimeout_Construct)(&message, nullptr, value);
    S3RE_CALL(kPlayerSend, Lobby_CPlayerProtocol_Send)(self, nullptr, Address(&message));
    return S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(&message, nullptr);
}

// --- CPlayerIndex -------------------------------------------------------------

S3RE_HOOK(0x00606950, Lobby_CPlayerIndex_Destroy, ThisFn, Original_Lobby_CPlayerIndex_Destroy,
          Lobby_CPlayerIndex_Destroy);

// Purpose: Destructor of a player index entry (deletes the object it owns).
std::uint32_t __fastcall Lobby_CPlayerIndex_Destroy(void* self, void* /*edx*/) {
    CPlayerIndex* const entry = static_cast<CPlayerIndex*>(self);
    entry->vtable = vtables::kCPlayerIndex;
    if (entry->unk08 == 0) {
        return 0;  // EAX: the caller's leftover in the original (see the file header)
    }
    void* owned = Pointer(entry->unk08);
    const std::uint32_t deleter = **static_cast<std::uint32_t**>(owned);
    return reinterpret_cast<This1Fn>(static_cast<std::uintptr_t>(deleter))(owned, nullptr, kDeleteFlag);
}

S3RE_HOOK(0x00606610, Lobby_CPlayerIndex_ScalarDeletingDestructor, This1Fn,
          Original_Lobby_CPlayerIndex_ScalarDeletingDestructor, Lobby_CPlayerIndex_ScalarDeletingDestructor);

// Purpose: Destroys a player index entry and frees it when asked.
std::uint32_t __fastcall Lobby_CPlayerIndex_ScalarDeletingDestructor(void* self, void* /*edx*/,
                                                                     std::uint32_t flags) {
    S3RE_CALL(kPlayerIndexDestroy, Lobby_CPlayerIndex_Destroy)(self, nullptr);
    if ((flags & kDeleteFlag) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return Address(self);
}

// --- CLobbyProtocol -----------------------------------------------------------

namespace {

void* PlayerAt(void* self, std::uint32_t index) {
    return Pointer(S3RE_CALL(kGetPlayer, Lobby_CLobbyProtocol_GetPlayer)(self, nullptr, index));
}

}  // namespace

S3RE_HOOK(0x00608ea0, Lobby_CLobbyProtocol_Update_608ea0, This1Fn, Original_Lobby_CLobbyProtocol_Update_608ea0,
          Lobby_CLobbyProtocol_Update_608ea0);

// Purpose: Runs a step of one player's protocol (0x604790) by index.
std::uint32_t __fastcall Lobby_CLobbyProtocol_Update_608ea0(void* self, void* /*edx*/, std::uint32_t index) {
    return S3RE_CALL(kPlayerUpdate_604790, Lobby_CPlayerProtocol_Close)(PlayerAt(self, index), nullptr);
}

S3RE_HOOK(0x00608ec0, Lobby_CLobbyProtocol_Update_608ec0, This1Fn, Original_Lobby_CLobbyProtocol_Update_608ec0,
          Lobby_CLobbyProtocol_Update_608ec0);

// Purpose: Runs a step of one player's protocol (0x606310) by index.
std::uint32_t __fastcall Lobby_CLobbyProtocol_Update_608ec0(void* self, void* /*edx*/, std::uint32_t index) {
    return S3RE_CALL(kPlayerUpdate_606310, Lobby_CPlayerProtocol_CheckIdle)(PlayerAt(self, index), nullptr);
}

S3RE_HOOK(0x006095e0, Lobby_CLobbyProtocol_OnCloseConnection, This2Fn, Original_Lobby_CLobbyProtocol_OnCloseConnection,
          Lobby_CLobbyProtocol_OnCloseConnection);

// Purpose: Runs a step of one player's protocol (0x606050) by index (the
// second argument is not used).
std::uint32_t __fastcall Lobby_CLobbyProtocol_OnCloseConnection(void* self, void* /*edx*/, std::uint32_t index,
                                                           std::uint32_t /*unused*/) {
    return S3RE_CALL(kPlayerUpdate_606050, Lobby_CPlayerProtocol_ReceivedCloseConnection)(PlayerAt(self, index),
                                                                                          nullptr);
}

S3RE_HOOK(0x006095b0, Lobby_CLobbyProtocol_OnMinMissingAcknowledge, This2Fn, Original_Lobby_CLobbyProtocol_OnMinMissingAcknowledge,
          Lobby_CLobbyProtocol_OnMinMissingAcknowledge);

// Purpose: Passes the value of a received one-dword message to a player's
// protocol (0x605d90), if the player exists.
std::uint32_t __fastcall Lobby_CLobbyProtocol_OnMinMissingAcknowledge(void* self, void* /*edx*/, std::uint32_t index,
                                                            std::uint32_t message) {
    const std::uint32_t found = S3RE_CALL(kHasPlayer, Lobby_CLobbyProtocol_HasPlayer)(self, nullptr, index);
    if ((found & 0xFF) == 0) {
        return found;
    }
    const std::uint32_t value =
        S3RE_CALL(kGetDwordPayload, Lobby_CLMGeneric_GetDwordPayload)(Pointer(message), nullptr);
    return S3RE_CALL(kPlayerReceive_605d90, Lobby_CPlayerProtocol_AcknowledgeUpTo)(PlayerAt(self, index), nullptr,
                                                                                   value);
}

S3RE_HOOK(0x00608f70, Lobby_CLobbyProtocol_GetPlayerCount, ThisFn, Original_Lobby_CLobbyProtocol_GetPlayerCount,
          Lobby_CLobbyProtocol_GetPlayerCount);

// Purpose: The number of players in the lobby protocol.
std::uint32_t __fastcall Lobby_CLobbyProtocol_GetPlayerCount(void* self, void* /*edx*/) {
    return static_cast<LobbyProtocol*>(self)->playerCount;
}

// --- container wrappers ---------------------------------------------------------

S3RE_HOOK(0x00609c10, Lobby_RemoveKey_609c10, This1Fn, Original_Lobby_RemoveKey_609c10, Lobby_RemoveKey_609c10);

// Purpose: Removes a key from one of the protocol's skip lists (the key is
// kept in the list object for the call).
std::uint32_t __fastcall Lobby_RemoveKey_609c10(void* self, void* /*edx*/, std::uint32_t key) {
    KeyedList* const list = static_cast<KeyedList*>(self);
    list->removeKey = *static_cast<const std::uint32_t*>(Pointer(key));
    return S3RE_CALL(kSkipListRemove, watcom::WCSkipNonTempBase_BaseRemove)(self, nullptr,
                                                                            Address(&list->removeKey));
}

S3RE_HOOK(0x00609f00, Lobby_MessageBlockNode_Construct, ThisFn, Original_Lobby_MessageBlockNode_Construct,
          Lobby_MessageBlockNode_Construct);

// Purpose: Constructor of a skip-list node holding a message block (the
// key at +0 is left as it is).
std::uint32_t __fastcall Lobby_MessageBlockNode_Construct(void* self, void* /*edx*/) {
    S3RE_CALL(kMessageBlockConstruct, Lobby_CLMMessageBlock_Construct)(static_cast<std::uint8_t*>(self) + 4,
                                                                       nullptr, 0, 0);
    return Address(self);
}

namespace {

std::uint32_t ResizeVector(void* self, std::uintptr_t reallocate, std::uint32_t n) {
    const std::uint32_t result = Call(reallocate, self, n);
    ResizableVector* const vector = static_cast<ResizableVector*>(self);
    if (result != 0 && vector->length > n) {
        vector->length = n;
    }
    return result;
}

}  // namespace

S3RE_HOOK(0x0060b1c0, Lobby_MessageVector_Resize_60b1c0, This1Fn, Original_Lobby_MessageVector_Resize_60b1c0,
          Lobby_MessageVector_Resize_60b1c0);

// Purpose: Resizes a vector of protocol messages (the length is cut to
// the new size).
std::uint32_t __fastcall Lobby_MessageVector_Resize_60b1c0(void* self, void* /*edx*/, std::uint32_t x) {
    return ResizeVector(self, kReallocate_60a1d0, x);
}

S3RE_HOOK(0x0060b280, Lobby_PlayerIndexVector_Resize_60b280, This1Fn, Original_Lobby_PlayerIndexVector_Resize_60b280,
          Lobby_PlayerIndexVector_Resize_60b280);

// Purpose: Resizes a vector of player index entries (the length is cut to
// the new size).
std::uint32_t __fastcall Lobby_PlayerIndexVector_Resize_60b280(void* self, void* /*edx*/, std::uint32_t x) {
    return ResizeVector(self, kReallocate_60a820, x);
}

S3RE_HOOK(0x0060b4e0, WCIsvSListBase_Find, This1Fn, Original_WCIsvSListBase_Find, WCIsvSListBase_Find);

// Purpose: The element at an index of a Watcom intrusive list (0 if none).
std::uint32_t __fastcall WCIsvSListBase_Find(void* self, void* /*edx*/, std::uint32_t index) {
    const std::uint32_t node = Address(S3RE_CALL(kIsvListBaseBfind, watcom::WCIsvSListBase_BeforeFind)(
        reinterpret_cast<watcom::IsvSList*>(self), nullptr, index));
    if (node == 0) {
        return 0;
    }
    return *static_cast<const std::uint32_t*>(Pointer(node));
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Each case runs one member through the original and through ours on two
// copies of a random object buffer, with the callees that are not ours
// replaced by recording stubs (test/callee_stub.h; ECX relative to the
// buffer); compared: EAX (relative to the buffer where it is an address),
// the buffers, the stub calls, and for the messages sent the bytes of the
// message (their address is a stack temporary).

namespace {

struct Ops {
    ThisFn now;
    This1Fn since;
    This1Fn set;
    This1Fn copy;
    ThisFn setClosed;
    ThisFn isClosedOrIdle;
    ThisFn closeKind;
    This1Fn send;
    This1Fn setTimer;
    ThisFn isIdle;
    ThisFn getState;
    This1Fn adjustTimeout;
    This1Fn indexDelete;
    ThisFn indexDestroy;
    This1Fn update608ea0;
    This1Fn update608ec0;
    This2Fn onCloseConnection;
    This2Fn onMinMissingAcknowledge;
    ThisFn playerCount;
    This1Fn removeKey;
    ThisFn nodeConstruct;
    This1Fn track60b1c0;
    This1Fn track60b280;
    This1Fn find;
};

Ops OriginalOps() {
    return {Original_Lobby_CTimeStamp_Now,
            Original_Lobby_CTimeStamp_Since,
            Original_Lobby_CTimeStamp_Set,
            Original_Lobby_CLMGeneric_CopyConstruct,
            Original_Lobby_CPlayerProtocol_SetClosed,
            Original_Lobby_CPlayerProtocol_IsClosedOrIdle,
            Original_Lobby_CPlayerProtocol_CloseKind,
            Original_Lobby_CPlayerProtocol_Send,
            Original_Lobby_CPlayerProtocol_SetTimer_6062f0,
            Original_Lobby_CPlayerProtocol_IsIdle_606550,
            Original_Lobby_CPlayerProtocol_GetState,
            Original_Lobby_CPlayerProtocol_AdjustConnectionTimeout,
            Original_Lobby_CPlayerIndex_ScalarDeletingDestructor,
            Original_Lobby_CPlayerIndex_Destroy,
            Original_Lobby_CLobbyProtocol_Update_608ea0,
            Original_Lobby_CLobbyProtocol_Update_608ec0,
            Original_Lobby_CLobbyProtocol_OnCloseConnection,
            Original_Lobby_CLobbyProtocol_OnMinMissingAcknowledge,
            Original_Lobby_CLobbyProtocol_GetPlayerCount,
            Original_Lobby_RemoveKey_609c10,
            Original_Lobby_MessageBlockNode_Construct,
            Original_Lobby_MessageVector_Resize_60b1c0,
            Original_Lobby_PlayerIndexVector_Resize_60b280,
            Original_WCIsvSListBase_Find};
}

Ops OurOps() {
    return {&Lobby_CTimeStamp_Now,
            &Lobby_CTimeStamp_Since,
            &Lobby_CTimeStamp_Set,
            &Lobby_CLMGeneric_CopyConstruct,
            &Lobby_CPlayerProtocol_SetClosed,
            &Lobby_CPlayerProtocol_IsClosedOrIdle,
            &Lobby_CPlayerProtocol_CloseKind,
            &Lobby_CPlayerProtocol_Send,
            &Lobby_CPlayerProtocol_SetTimer_6062f0,
            &Lobby_CPlayerProtocol_IsIdle_606550,
            &Lobby_CPlayerProtocol_GetState,
            &Lobby_CPlayerProtocol_AdjustConnectionTimeout,
            &Lobby_CPlayerIndex_ScalarDeletingDestructor,
            &Lobby_CPlayerIndex_Destroy,
            &Lobby_CLobbyProtocol_Update_608ea0,
            &Lobby_CLobbyProtocol_Update_608ec0,
            &Lobby_CLobbyProtocol_OnCloseConnection,
            &Lobby_CLobbyProtocol_OnMinMissingAcknowledge,
            &Lobby_CLobbyProtocol_GetPlayerCount,
            &Lobby_RemoveKey_609c10,
            &Lobby_MessageBlockNode_Construct,
            &Lobby_MessageVector_Resize_60b1c0,
            &Lobby_PlayerIndexVector_Resize_60b280,
            &WCIsvSListBase_Find};
}

constexpr int kOperations = 24;
constexpr std::size_t kBuffer = 0x400;      // the object (a CPlayerProtocol is 0x2ac bytes)
constexpr std::size_t kPlayerAt = 0x300;    // where the stubbed GetPlayer points
constexpr std::size_t kNodeAt = 0x380;      // where the stubbed base_bfind points

// A deleter for CPlayerIndex's owned object (vtable slot 0): records the
// call and returns a value of the case.
struct OwnedLog {
    std::vector<std::uint32_t> calls;  // ECX minus the buffer, the flag
    std::uintptr_t base = 0;
    std::uint32_t result = 0;
};
OwnedLog* g_ownedLog = nullptr;

std::uint32_t __fastcall OwnedDeleter(void* self, void* /*edx*/, std::uint32_t flags) {
    g_ownedLog->calls.push_back(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self) - g_ownedLog->base));
    g_ownedLog->calls.push_back(flags);
    return g_ownedLog->result;
}

// The bytes of the messages the stubbed 0x60a420 was given.
std::vector<std::uint8_t>* g_sentBytes = nullptr;

void SetUpBuffer(test::Context& ctx, std::uint8_t* buffer) {
    ctx.rng().Fill(buffer, kBuffer);
    PlayerProtocol* player = reinterpret_cast<PlayerProtocol*>(buffer);
    player->state = static_cast<std::int32_t>(ctx.rng().Chance(1, 8) ? ctx.rng().Next32() : ctx.rng().Below(10));
    if (ctx.rng().Chance(1, 3)) {
        player->unk170 = 0;
    }
    if (ctx.rng().Chance(1, 2)) {
        player->pendingBlocks = 0;
    }
}

std::uint32_t Rel(std::uint32_t value, const std::uint8_t* buffer) {
    return value - Address(buffer);
}

// Runs operation `op` on `buffer`; `message` is a real CLMGeneric (for the
// copy constructor and the received message).
std::uint32_t RunOperation(const Ops& ops, int op, std::uint8_t* buffer, std::uint32_t a, std::uint32_t b,
                           CLMGeneric* message) {
    void* self = buffer;
    switch (op) {
        case 0: return Rel(ops.now(self, nullptr), buffer);
        case 1: return ops.since(self, nullptr, a);
        case 2: return ops.set(self, nullptr, a);
        case 3: {
            const std::uint32_t r = Rel(ops.copy(self, nullptr, Address(message)), buffer);
            CLMGeneric* copy = reinterpret_cast<CLMGeneric*>(buffer);
            // Make the copy's buffer comparable: move its bytes into the
            // object buffer and free it.
            const std::uint32_t used = copy->block.used;
            std::uint8_t* data = copy->block.data;
            if (data != nullptr) {
                std::memcpy(buffer + 0x40, data, used < 0x40 ? used : 0x40);  // noqa-style: buffer offsets and sizes
                msvc6::GameOperatorDelete(data);
                copy->block.data = nullptr;
            }
            return r;
        }
        case 4: ops.setClosed(self, nullptr); return 0;
        case 5: return ops.isClosedOrIdle(self, nullptr);
        case 6: return ops.closeKind(self, nullptr);
        case 7: return ops.send(self, nullptr, Address(buffer + 0x3c0));
        case 8: return ops.setTimer(self, nullptr, a);
        case 9: return ops.isIdle(self, nullptr);
        case 10: return ops.getState(self, nullptr);
        case 11: return ops.adjustTimeout(self, nullptr, a);
        case 12: {
            // CPlayerIndex: +8 null or an owned object in the buffer.
            const std::uint32_t r = Rel(ops.indexDelete(self, nullptr, 0), buffer);
            return r;
        }
        case 13: ops.indexDestroy(self, nullptr); return 0;
        case 14: return ops.update608ea0(self, nullptr, a);
        case 15: return ops.update608ec0(self, nullptr, a);
        case 16: return ops.onCloseConnection(self, nullptr, a, b);
        case 17: return ops.onMinMissingAcknowledge(self, nullptr, a, Address(message));
        case 18: return ops.playerCount(self, nullptr);
        case 19: return ops.removeKey(self, nullptr, Address(buffer + 0x3f0));
        case 20: {
            const std::uint32_t r = Rel(ops.nodeConstruct(self, nullptr), buffer);
            // The node's message block: free its bytes (pointers differ).
            framework::CLMMessageBlock* block = reinterpret_cast<framework::CLMMessageBlock*>(buffer + 4);
            if (block->block.data != nullptr) {
                std::memcpy(buffer + 0x40, block->block.data, block->block.used < 0x40 ? block->block.used : 0x40);  // noqa-style: buffer offsets and sizes
                msvc6::GameOperatorDelete(block->block.data);
                block->block.data = nullptr;
            }
            return r;
        }
        case 21: return ops.track60b1c0(self, nullptr, a);
        case 22: return ops.track60b280(self, nullptr, a);
        default: return ops.find(self, nullptr, a);
    }
}

void SetUpOperation(test::Context& ctx, int op, std::uint8_t* buffer) {
    if (op == 12 || op == 13) {
        CPlayerIndex* entry = reinterpret_cast<CPlayerIndex*>(buffer);
        if (ctx.rng().Chance(1, 3)) {
            entry->unk08 = 0;
        } else {
            entry->unk08 = Address(buffer + 0x200);
            *reinterpret_cast<std::uint32_t*>(buffer + 0x200) = Address(buffer + 0x210);  // its vtable
            *reinterpret_cast<std::uint32_t*>(buffer + 0x210) = Address(reinterpret_cast<const void*>(&OwnedDeleter));
        }
    }
}

// The pointers SetUpOperation stored are buffer-relative in the comparison.
void Normalize(std::uint8_t* buffer, int op) {
    if (op == 12 || op == 13) {
        for (std::size_t at : {std::size_t{8}, std::size_t{0x200}}) {
            std::uint32_t value;
            std::memcpy(&value, buffer + at, 4);
            if (value >= Address(buffer) && value < Address(buffer) + kBuffer) {
                value -= Address(buffer);
            }
            std::memcpy(buffer + at, &value, 4);
        }
        std::memset(buffer + 0x210, 0, 4);
    }
}

void CompareProtocolPlayers(test::Context& ctx, const Ops& candidate, int cases) {
    const Ops original = OriginalOps();
    std::vector<std::uint8_t> bufferA(kBuffer), bufferB(kBuffer);
    test::CalleeStubs stubs;
    std::uint32_t stubSeed = 0;
    std::uint8_t* current = nullptr;
    auto value = [&stubSeed](const std::uint32_t* args, std::uint32_t salt) {
        return (stubSeed ^ (args[0] * 2654435761u) ^ salt) & 0xFFFF00FFu;
    };
    stubs.Install<2, kSendQueueSend>([&](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        const CLMGeneric* sent = static_cast<const CLMGeneric*>(Pointer(args[1]));
        if (sent->block.data != nullptr && sent->block.used < 0x100) {  // noqa-style: buffer offsets and sizes
            g_sentBytes->insert(g_sentBytes->end(), sent->block.data, sent->block.data + sent->block.used);
        } else {
            g_sentBytes->push_back(0xEE);
        }
        return value(args, 1);
    });
    stubs.Install<1, kGetPlayer>([&](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        return Address(current + kPlayerAt);
    });
    stubs.Install<0, kPlayerUpdate_604790>([&](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        return stubSeed ^ 2;
    });
    stubs.Install<0, kPlayerUpdate_606310>([&](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        return stubSeed ^ 3;
    });
    stubs.Install<0, kPlayerUpdate_606050>([&](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        return stubSeed ^ 4;
    });
    stubs.Install<1, kPlayerReceive_605d90>([&](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        return value(args, 5);
    });
    stubs.Install<1, kHasPlayer>([&](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        return value(args, 6) & ((stubSeed & 1) != 0 ? 0xFFFFFF00u : 0xFFFFFFFFu);
    });
    stubs.Install<1, kSkipListRemove>([&](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        return stubSeed ^ 7;
    });
    stubs.Install<1, kReallocate_60a1d0>([&](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        return (stubSeed & 2) != 0 ? 0u : value(args, 8);
    });
    stubs.Install<1, kReallocate_60a820>([&](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        return (stubSeed & 2) != 0 ? 0u : value(args, 9);
    });
    stubs.Install<1, kIsvListBaseBfind>([&](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        return (stubSeed & 4) != 0 ? 0u : Address(current + kNodeAt);
    });
    DWORD fakeTime = 0;
    for (int i = 0; i < cases; ++i) {
        const int op = static_cast<int>(ctx.rng().Below(kOperations));
        SetUpBuffer(ctx, bufferA.data());
        SetUpOperation(ctx, op, bufferA.data());
        bufferB = bufferA;
        // Re-aim B's self-pointers at B.
        if (op == 12 || op == 13) {
            CPlayerIndex* entryA = reinterpret_cast<CPlayerIndex*>(bufferA.data());
            if (entryA->unk08 != 0) {
                CPlayerIndex* entryB = reinterpret_cast<CPlayerIndex*>(bufferB.data());
                entryB->unk08 = Address(bufferB.data() + 0x200);
                *reinterpret_cast<std::uint32_t*>(bufferB.data() + 0x200) = Address(bufferB.data() + 0x210);
            }
        }
        const std::uint32_t a = ctx.rng().Chance(1, 2) ? ctx.rng().Below(64) : ctx.rng().Next32();
        const std::uint32_t b = ctx.rng().Next32();
        stubSeed = ctx.rng().Next32();
        // A real message: a CLMOpenConnection with a value (8 bytes, so its
        // dword payload can be read).
        CLMGeneric message{};
        Call(0x00603b60, &message, ctx.rng().Next32());
        fakeTime = ctx.rng().Next32();
        OwnedLog ownedA, ownedB;
        ownedA.base = Address(bufferA.data());
        ownedB.base = Address(bufferB.data());
        ownedA.result = ownedB.result = stubSeed;
        std::vector<std::uint8_t> sentA, sentB;

        stubs.SetWorld(reinterpret_cast<game::CGameData*>(bufferA.data()));
        current = bufferA.data();
        g_ownedLog = &ownedA;
        g_sentBytes = &sentA;
        std::uint32_t ra = 0, rb = 0;
        DWORD timeA = 0, timeB = 0;
        if (op == 0) {
            const DWORD before = static_cast<TimeGetTimeImport>(g_importTimeGetTime)();
            ra = RunOperation(original, op, bufferA.data(), a, b, &message);
            timeA = *reinterpret_cast<DWORD*>(bufferA.data()) - before;
            std::memset(bufferA.data(), 0, 4);
        } else {
            ra = RunOperation(original, op, bufferA.data(), a, b, &message);
        }
        std::vector<test::StubCall> callsA = stubs.Take();

        stubs.SetWorld(reinterpret_cast<game::CGameData*>(bufferB.data()));
        current = bufferB.data();
        g_ownedLog = &ownedB;
        g_sentBytes = &sentB;
        if (op == 0) {
            const DWORD before = static_cast<TimeGetTimeImport>(g_importTimeGetTime)();
            rb = RunOperation(candidate, op, bufferB.data(), a, b, &message);
            timeB = *reinterpret_cast<DWORD*>(bufferB.data()) - before;
            std::memset(bufferB.data(), 0, 4);
        } else {
            rb = RunOperation(candidate, op, bufferB.data(), a, b, &message);
        }
        std::vector<test::StubCall> callsB = stubs.Take();
        g_ownedLog = nullptr;
        g_sentBytes = nullptr;
        Call(kGenericDestroy, &message);

        // The stub calls of 0x60a420 carry a stack address (the message);
        // arguments that point into the buffer are compared relative to it.
        for (int side = 0; side < 2; ++side) {
            const std::uint32_t base = Address(side == 0 ? bufferA.data() : bufferB.data());
            for (test::StubCall& call : side == 0 ? callsA : callsB) {
                if (call.callee == kSendQueueSend) {
                    call.args[1] = 0;
                }
                for (std::uint32_t& arg : call.args) {
                    if (arg >= base && arg < base + kBuffer) {
                        arg -= base;
                    }
                }
            }
        }
        Normalize(bufferA.data(), op);
        Normalize(bufferB.data(), op);
        bool same = S3RE_EXPECT_EQ(ra, rb);
        if (op == 0) {
            same &= S3RE_EXPECT(timeA < 1000 && timeB < 1000);  // both read the clock now
        }
        same &= S3RE_EXPECT_MEM_EQ(bufferA.data(), bufferB.data(), kBuffer);
        same &= S3RE_EXPECT_EQ(callsA.size(), callsB.size());
        for (std::size_t c = 0; same && c < callsA.size(); ++c) {
            same &= S3RE_EXPECT(callsA[c] == callsB[c]);
        }
        same &= S3RE_EXPECT(sentA == sentB);
        same &= S3RE_EXPECT(ownedA.calls == ownedB.calls);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d a=%u", i, op, a);
            return;
        }
    }
    (void)fakeTime;
}

std::uint32_t __fastcall WrongCloseKind(void* self, void* edx) {
    return State(self) == 8 ? 1 : Lobby_CPlayerProtocol_CloseKind(self, edx);  // wrong: 8 gives 1
}

}  // namespace

S3RE_TEST(LobbyProtocolPlayers_MatchOriginal) {
    CompareProtocolPlayers(ctx, OurOps(), 6000);
}

S3RE_TEST(LobbyProtocolPlayers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Ops wrong = OurOps();
    wrong.closeKind = &WrongCloseKind;
    CompareProtocolPlayers(probe, wrong, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

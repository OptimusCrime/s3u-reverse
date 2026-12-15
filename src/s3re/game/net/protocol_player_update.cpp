// Lobby::priv::CPlayerProtocol::Update (0x006049c0; Dirk\protocol.cpp;
// r20-part5): (now) ret 4, called for every player by
// CLobbyProtocol::UpdatePlayers (0x607390) with timeGetTime(). Was
// Lobby_sub_6049c0.
//
// Locals: an iterator over the sent blocks (WCValSkipListDictIter, 0x609fd0
// on +0x20), a vector of blocks to resend (WCValOrderedVector<
// CLMMessageBlock>(10, 5), 0x609ff0), a CLMMessageBlock(0, 0) (0x601370), a
// CLMAcknowledgeMessages (0x603560) and a CLMMinMissingAcknowledge(0)
// (0x603880).
// - Queued messages (+0x18 != 0): SendQueuedMessages(now) (0x604ff0).
// - idle = nothing sent unacknowledged (+0x94), no ids to acknowledge
//   (+0x18c) and +0x19c == +0x194 + 1.
// - Idle steps (0x65d47c: 750, 2000, 5000, 15000, 30000, 60000, 0): when
//   now - +0x254 reaches the step +0x24c's time (signed), a non-zero step
//   moves to the next; on the last step (0) and now - +0x254 >= the timeout
//   +0x2a8: state (+0x278) = 7.
// - When now - +0x248 >= +0x250 (signed) and not IsClosedOrIdle (0x604980):
//   - step < 3: every sent block (iterator ++ 0x499df0) in state 1 or 2
//     only the block with key 1 (no node: NoOp 0x59f200); its resend time
//     read (GetResendAt 0x6017a0 of a copy, 0x60acf0, unused) and the copy
//     destroyed; when now - timeGetTime() is not negative (as the original
//     computes it): a copy inserted at the end of the resend vector
//     (insertAt 0x60aea0) and destroyed, and ScheduleResend(now) (0x6017c0)
//     on a third copy (destroyed).
//   - With blocks to resend: the local block = the first (IndexCheck
//     0x60ae10, operator= 0x601510); with ids to acknowledge, each id of
//     +0x178 (index check 0x428ee0) written into the acknowledgement
//     (0x6038e0), which is appended (0x6017f0); +0x198 + 1 written into the
//     other message, appended; the block sent (+0x284's slot 0) and its
//     first id's resend count (the skip list +0xc0, key at +0x138: find
//     0x60bab0, else insert 0x60bbe0; the entry is 4 bytes before) + 1.
//     Then each further block sent and counted the same way; +0x248 = now.
//   - Otherwise: in state 6 with idle and the close flag (+0x1a0): state 0,
//     flag 0. Else when idle: now - +0x248 >= 5000, otherwise >= the resend
//     delay of the step (0x65d498[+0x24c], read past its five entries for
//     steps 5 and 6 as the original does): SendAcknowledgements (0x604e70),
//     +0x248 = now.
// - The locals destroyed (0x602190 twice, 0x6014b0); the vector's elements
//   by their slot 0 (0), its block freed (operator delete 0x61e4ef; EAX:
//   its result, 0 without a block).
// Unwinding (EH map 0x68cee8) by stage; the copies of the first and third
// block are not in it (not destroyed when their callees throw).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/protocol_player.h"
#include "game/tables.h"
#include "game/vtables.h"
#include "hooks.h"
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
namespace s3re::game {
std::uint32_t __fastcall Lobby_CLMMessageBlock_FirstMessageId(framework::CLMMessageBlock* self,
                                                              void*);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Construct(
    void* self, void*, std::uint32_t key, std::uint32_t messageId);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMAcknowledgeMessages_Construct(void* self,
                                                                void*);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMinMissingAcknowledge_Construct(
    void* self, void*, std::uint32_t value);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_SendQueuedMessages(
    void* self, void*, std::uint32_t value);  // game/net/protocol_player_state.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_IsClosedOrIdle(void* self, void*);  // game/net/protocol_players.cpp
std::uint32_t* __fastcall Lobby_CLMMessageBlock_GetResendAt(framework::CLMMessageBlock* self, void*,
                                                            std::uint32_t* out);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_MessageBlockIterator_Value(void* self, void*,
                                                          std::uint32_t result);  // game/net/protocol_index.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Destroy(void* self, void*);        // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_ScheduleResend(
    framework::CLMMessageBlock* self, void*, std::uint32_t now);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Assign(framework::CLMMessageBlock* self, void*,
                                                      const void* other);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_WriteDword(framework::CLMGeneric* self, void*,
                                                     std::uint32_t value);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_AppendMessage(
    framework::CLMMessageBlock* self, void*, const void* message);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_SendAcknowledgements(void* self,
                                                                    void*);  // game/net/protocol_player_state.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);        // game/net/lobby_memory_block.cpp
}  // namespace s3re::game
namespace s3re::watcom {
struct SkipListIterBase;
std::uint32_t __fastcall WCSkipNonTempBase_BaseFind(void* self, void*,
                                                    std::uint32_t key);  // watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void*,
                                                      std::uint32_t key);  // watcom/skiplist_ops.cpp
std::uint32_t __fastcall LobbyMessageBlockVector_IndexCheck(::s3re::watcom::VectorBase* self, void*,
                                                            std::int32_t index);  // watcom/protocol_vectors.cpp
SkipListIterBase* __fastcall SkipListIterConstructor_609fd0(
    SkipListIterBase* self, void*, std::uint32_t dictionary);  // watcom/list_iterators.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_609ff0(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall SkipListIter_Increment(SkipListIterBase* self, void*);       // watcom/list_iterators.cpp
std::uint32_t __fastcall LobbyMessageBlockVector_InsertAt(::s3re::watcom::VectorBase* self, void*,
                                                          std::int32_t index,
                                                          std::uint32_t value);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom
namespace s3re::msvc6 {
void Crt_OperatorDelete();  // msvc6/crt_heap.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using namespace lobby_frames;
using lobby_protocol::BlockIterator;
using lobby_protocol::PlayerState;
using watcom::VectorBase;

constexpr std::uintptr_t kIteratorConstruct = 0x00609fd0;   // WCSkipListIterBase(dict)
S3RE_CODE_CONSTANT std::uintptr_t kIteratorUnwind = S3RE_CODE(0x00499620, WCIterExcept_Destroy);      // its destructor (the EH map's)
constexpr std::uintptr_t kIteratorNext = 0x00499df0;        // WCSkipListIterBase::operator++
S3RE_CODE_CONSTANT std::uintptr_t kIteratorNoNode = S3RE_CODE(0x0059f200, NoOp);      // NoOp
constexpr std::uintptr_t kIteratorValue = 0x0060acf0;       // Lobby_MessageBlockIterator_Value (out)
constexpr std::uintptr_t kResendConstruct = 0x00609ff0;     // WCOrderedVectorBase<CLMMessageBlock>(capacity, grow)
S3RE_CODE_CONSTANT std::uintptr_t kResendUnwind = S3RE_CODE(0x00609d10, ElementVectorDestructor_609d10);        // its destructor (the EH map's)
S3RE_CODE_CONSTANT std::uintptr_t kResendBaseUnwind = S3RE_CODE(0x00423a10, WCSkipNonTempBase_Destroy);    // the bare base's destructor (the EH map's)
S3RE_CODE_CONSTANT std::uintptr_t kResendNoOp = S3RE_CODE(0x0059f200, NoOp);          // NoOp (the inlined destructor's first call)
constexpr std::uintptr_t kResendIndexCheck = 0x0060ae10;    // WCValOrderedVector<CLMMessageBlock>::IndexCheck
constexpr std::uintptr_t kResendInsertAt = 0x0060aea0;      // WCValOrderedVector<CLMMessageBlock>::insertAt
constexpr std::uintptr_t kBlockConstruct = 0x00601370;      // CLMMessageBlock(a, b)
S3RE_CODE_CONSTANT std::uintptr_t kBlockDestroy = S3RE_CODE(0x006014b0, Lobby_CLMMessageBlock_Destroy);        // ~CLMMessageBlock
constexpr std::uintptr_t kBlockAssign = 0x00601510;         // CLMMessageBlock::operator=
constexpr std::uintptr_t kBlockResendAt = 0x006017a0;       // CLMMessageBlock::GetResendAt(out)
constexpr std::uintptr_t kBlockScheduleResend = 0x006017c0;  // CLMMessageBlock::ScheduleResend(now)
constexpr std::uintptr_t kBlockAppend = 0x006017f0;         // CLMMessageBlock::AppendMessage
constexpr std::uintptr_t kBlockFirstId = 0x00601d70;        // CLMMessageBlock::FirstMessageId
constexpr std::uintptr_t kAcknowledgeConstruct = 0x00603560;  // CLMAcknowledgeMessages()
constexpr std::uintptr_t kMinMissingConstruct = 0x00603880;   // CLMMinMissingAcknowledge(value)
constexpr std::uintptr_t kWriteDword = 0x006038e0;          // CLMGeneric::WriteDword
S3RE_CODE_CONSTANT std::uintptr_t kMessageUnwind = S3RE_CODE(0x00434680, JmpThunk_434680);       // the messages' destructor (the EH map's)
constexpr std::uintptr_t kMessageDestroy = 0x00602190;      // CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kIdsIndexCheck = 0x00428ee0;       // watcom::PtrVector::IndexCheck
constexpr std::uintptr_t kCountFind = 0x0060bab0;           // WCSkipNonTempBase::base_find
constexpr std::uintptr_t kCountInsert = 0x0060bbe0;         // WCSkipNonTempBase::base_insert
constexpr std::uintptr_t kSendQueued = 0x00604ff0;          // CPlayerProtocol::SendQueuedMessages
constexpr std::uintptr_t kIsClosedOrIdle = 0x00604980;      // CPlayerProtocol::IsClosedOrIdle
constexpr std::uintptr_t kSendAcknowledgements = 0x00604e70;  // CPlayerProtocol::SendAcknowledgements
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;

constexpr std::uint32_t kResendCapacity = 10;
constexpr std::uint32_t kResendGrow = 5;
constexpr std::uint32_t kBlockBytes = 0x24;        // CLMMessageBlock
constexpr std::uint32_t kMessageBytes = 0x14;      // CLMGeneric
constexpr std::uint32_t kNodeKeyOffset = 0x28;     // a sent block's key, before its node
constexpr std::uint32_t kCountKeyOffset = 0x78;    // the counting skip list's key slot
constexpr std::uint32_t kCountEntryOffset = 4;     // the count, before the found entry
constexpr std::uint32_t kFirstBlockKey = 1;
constexpr std::int32_t kStateOpening = 1;
constexpr std::int32_t kStateAnswered = 2;   // an incoming open answered (protocol_player_state.cpp lists the states)
constexpr std::int32_t kStateClosed = 6;     // closed on both sides
constexpr std::int32_t kStateTimedOut = 7;
constexpr std::int32_t kStateNone = 0;
constexpr std::int32_t kResendSteps = 3;          // resends only on the first three idle steps
constexpr std::int32_t kIdleAcknowledgeDelay = 5000;

using DeleteFn = std::uint32_t(__cdecl*)(std::uint32_t block);

// The counting skip list's entry for the block's first message id (found
// or inserted), counted up.
void CountResend(PlayerState* p, std::uint32_t block) {
    const std::uint32_t list = Address(p->skipList0c0);
    auto* const key = reinterpret_cast<std::uint32_t*>(p->skipList0c0 + kCountKeyOffset);
    *key = Call(S3RE_CALL(kBlockFirstId, Lobby_CLMMessageBlock_FirstMessageId), block);
    std::uint32_t entry = Call(S3RE_CALL(kCountFind, watcom::WCSkipNonTempBase_BaseFind), list, Address(key));
    if (entry == 0) {
        entry = Call(S3RE_CALL(kCountInsert, watcom::WCSkipNonTempBase_BaseInsert), list, Address(key));
    }
    if (entry != 0) {
        entry -= kCountEntryOffset;
    }
    auto* const count = static_cast<std::uint32_t*>(Pointer(entry));
    *count = *count + 1;
}

std::uint32_t ResendAt(VectorBase* resend, std::uint32_t index) {
    return resend->data +
           Call(S3RE_CALL(kResendIndexCheck, watcom::LobbyMessageBlockVector_IndexCheck), resend, index) *
               kBlockBytes;
}

}  // namespace

using UpdateFn = std::uint32_t(__fastcall*)(PlayerState* self, void* edx, std::uint32_t now);
std::uint32_t __fastcall Lobby_CPlayerProtocol_Update(PlayerState* self, void* edx, std::uint32_t now);

S3RE_HOOK(0x006049c0, Lobby_CPlayerProtocol_Update, UpdateFn, Original_Lobby_CPlayerProtocol_Update,
          Lobby_CPlayerProtocol_Update);

// Purpose: the per-player protocol tick: sends queued messages, resends
// blocks the other side has not acknowledged, sends acknowledgements, and
// marks the connection timed out when nothing has come back for too long.
std::uint32_t __fastcall Lobby_CPlayerProtocol_Update(PlayerState* p, void* /*edx*/, std::uint32_t now) {
    BlockIterator it{};
    VectorBase resend{};
    std::uint8_t block[kBlockBytes] = {};
    std::uint8_t acknowledge[kMessageBytes] = {};
    std::uint8_t minMissing[kMessageBytes] = {};
    Cleanups c;
    std::uint32_t eax = 0;
    Guarded(c, [&] {
        Call(S3RE_CALL(kIteratorConstruct, watcom::SkipListIterConstructor_609fd0), &it,
             Address(&p->sendConnection));
        it.vtable = vtables::kWCValSkipListDictIter_MessageBlock;
        c.Push(kIteratorUnwind, &it);
        Call(S3RE_CALL(kResendConstruct, watcom::VectorConstructor_609ff0), &resend, kResendCapacity, kResendGrow);
        resend.vtable = vtables::kWCValOrderedVector_CLMMessageBlock;
        c.Push(kResendUnwind, &resend);
        Call(S3RE_CALL(kBlockConstruct, Lobby_CLMMessageBlock_Construct), block, 0, 0);
        c.Push(kBlockDestroy, block);
        Call(S3RE_CALL(kAcknowledgeConstruct, Lobby_CLMAcknowledgeMessages_Construct), acknowledge);
        c.Push(kMessageUnwind, acknowledge);
        Call(S3RE_CALL(kMinMissingConstruct, Lobby_CLMMinMissingAcknowledge_Construct), minMissing, 0);
        c.Push(kMessageUnwind, minMissing);

        bool idle = false;
        if (p->sendQueue.length != 0) {
            Call(S3RE_CALL(kSendQueued, Lobby_CPlayerProtocol_SendQueuedMessages), p, now);
        }
        if (p->sentBlockCount == 0 && p->pending.length == 0 && p->acknowledged == p->nextReceived + 1) {
            idle = true;
        }

        // The idle steps and the timeout.
        const std::int32_t quiet = static_cast<std::int32_t>(now - p->timer);
        const std::int32_t step = g_protocolIdleSteps[p->unk24c];
        if (quiet >= step) {
            if (step != 0) {
                p->unk24c = p->unk24c + 1;
            }
            if (g_protocolIdleSteps[p->unk24c] == 0 && quiet >= static_cast<std::int32_t>(p->timeout)) {
                p->state = kStateTimedOut;
            }
        }

        bool stamp = false;
        if (static_cast<std::int32_t>(now - p->sinceStamp) >= static_cast<std::int32_t>(p->stamp250) &&
            static_cast<std::uint8_t>(Call(S3RE_CALL(kIsClosedOrIdle, Lobby_CPlayerProtocol_IsClosedOrIdle), p)) ==
                0) {
            bool resent = false;
            if (static_cast<std::int32_t>(p->unk24c) < kResendSteps) {
                const TimeGetTimeImport clock = g_importTimeGetTime.get();
                while (Call(S3RE_CALL(kIteratorNext, watcom::SkipListIter_Increment), &it) != 0) {
                    if (p->state == kStateOpening || p->state == kStateAnswered) {
                        if (it.node == 0) {
                            Call(kIteratorNoNode, &it);
                            continue;
                        }
                        if (*static_cast<const std::uint32_t*>(Pointer(it.node - kNodeKeyOffset)) != kFirstBlockKey) {
                            continue;
                        }
                    }
                    std::uint8_t copy[kBlockBytes];
                    std::uint32_t resendAt;
                    Call(S3RE_CALL(kBlockResendAt, Lobby_CLMMessageBlock_GetResendAt),
                         Call(S3RE_CALL(kIteratorValue, Lobby_MessageBlockIterator_Value), &it, Address(copy)),
                         Address(&resendAt));
                    const bool due = static_cast<std::int32_t>(now - clock()) >= 0;
                    Call(S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy), copy);
                    if (!due) {
                        continue;
                    }
                    std::uint8_t second[kBlockBytes];
                    const std::uint32_t value =
                        Call(S3RE_CALL(kIteratorValue, Lobby_MessageBlockIterator_Value), &it, Address(second));
                    c.Push(kBlockDestroy, second);
                    Call(S3RE_CALL(kResendInsertAt, watcom::LobbyMessageBlockVector_InsertAt), &resend,
                         resend.length, value);
                    c.Pop();
                    Call(S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy), second);
                    std::uint8_t third[kBlockBytes];
                    Call(S3RE_CALL(kBlockScheduleResend, Lobby_CLMMessageBlock_ScheduleResend),
                         Call(S3RE_CALL(kIteratorValue, Lobby_MessageBlockIterator_Value), &it, Address(third)),
                         now);
                    Call(S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy), third);
                }
                resent = resend.length != 0;
            }
            if (resent) {
                Call(S3RE_CALL(kBlockAssign, Lobby_CLMMessageBlock_Assign), block, ResendAt(&resend, 0));
                if (p->pending.length != 0) {
                    for (std::uint32_t i = 0; i < p->pending.length; ++i) {
                        const std::uint32_t at =
                            Call(S3RE_CALL(kIdsIndexCheck, watcom::PtrVector_Index), &p->pending, i);
                        Call(S3RE_CALL(kWriteDword, Lobby_CLMGeneric_WriteDword), acknowledge,
                             static_cast<const std::uint32_t*>(Pointer(p->pending.data))[at]);
                    }
                    Call(S3RE_CALL(kBlockAppend, Lobby_CLMMessageBlock_AppendMessage), block,
                         Address(acknowledge));
                }
                Call(S3RE_CALL(kWriteDword, Lobby_CLMGeneric_WriteDword), minMissing, p->unk198 + 1);
                Call(S3RE_CALL(kBlockAppend, Lobby_CLMMessageBlock_AppendMessage), block, Address(minMissing));
                auto send = [&](std::uint32_t what) {
                    const auto* const vtable = static_cast<const std::uintptr_t*>(
                        Pointer(*static_cast<const std::uint32_t*>(Pointer(p->connection))));
                    Call(vtable[0], p->connection, what);
                };
                send(Address(block));
                CountResend(p, Address(block));
                for (std::uint32_t i = 1; i < resend.length; ++i) {
                    send(ResendAt(&resend, i));
                    CountResend(p, ResendAt(&resend, i));
                }
                stamp = true;
            }
            if (!resent) {
                bool sendAcknowledgements = false;
                bool done = false;
                if (p->state == kStateClosed && idle && p->closeRequested != 0) {
                    p->state = kStateNone;
                    p->closeRequested = 0;
                    done = true;
                }
                if (!done) {
                    const std::int32_t since = static_cast<std::int32_t>(now - p->sinceStamp);
                    // Steps 5 and 6 read past the five delays, as the original.
                    const std::int32_t* const delays = g_messageResendDelays.get();
                    sendAcknowledgements = idle ? since >= kIdleAcknowledgeDelay : since >= delays[p->unk24c];
                }
                if (sendAcknowledgements) {
                    Call(S3RE_CALL(kSendAcknowledgements, Lobby_CPlayerProtocol_SendAcknowledgements), p);
                    stamp = true;
                }
            }
        }
        if (stamp) {
            p->sinceStamp = now;
        }

        c.Pop();
        Call(S3RE_CALL(kMessageDestroy, Lobby_CLMGeneric_Destroy), minMissing);
        c.Pop();
        Call(S3RE_CALL(kMessageDestroy, Lobby_CLMGeneric_Destroy), acknowledge);
        c.Pop();
        Call(S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy), block);
        c.Pop();
        // The resend vector's inlined destructor.
        resend.vtable = vtables::kWCBareVectorBase_CLMMessageBlock;
        c.Push(kResendBaseUnwind, &resend);
        if (resend.data != 0) {
            Call(kResendNoOp, &resend);
            for (std::int32_t i = 0; i < resend.filled; ++i) {
                const std::uint32_t element = resend.data + static_cast<std::uint32_t>(i) * kBlockBytes;
                const auto* const vtable =
                    static_cast<const std::uintptr_t*>(Pointer(*static_cast<const std::uint32_t*>(Pointer(element))));
                Call(vtable[0], element, 0);
            }
            eax = S3RE_CALL_AS(kOperatorDelete, msvc6::Crt_OperatorDelete, DeleteFn)(resend.data);
        }
        c.PopTo(0);
    });
    return eax;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a random CPlayerProtocol in the scene kit's scene (state, step,
// counters and times near their thresholds); every callee stubbed: the
// iterator (its increment runs 0..4 times, the node null, in the scene with
// a key of 1 or random), the resend vector's constructor (a block from the
// fake heap of 0..4 elements with the kit's logging vtable, filled and
// length random), insertAt (length + 1), the counting skip list (found, or
// inserted, or neither), the message members; the connection is an object
// with the kit's logging vtable; timeGetTime is a fake clock near `now`.
// Any stub may throw (one throw per run). Compared: EAX, the exception, the
// stub and slot calls, the heap log and arena, the scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

constexpr std::uint32_t kNodeAt = 0x2000;  // a sent block's node (its key 0x28 bytes before)
constexpr std::uint32_t kCountAt = 0x2100;  // the counting entries
constexpr std::uint32_t kIdsAt = 0x2200;    // the ids to acknowledge
constexpr std::uint32_t kConnectionAt = 0x2300;
constexpr std::uint32_t kElementsMax = 4;

std::uint32_t g_iterations = 0;  // the iterator's increments that find a node
std::uint32_t g_clock = 0;
std::uint32_t g_elements = 0;    // the resend vector's allocated elements

std::uint32_t __stdcall FakeClock() { return g_clock; }

void InstallStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    auto self = [](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        return Address(w) + s;
    };
    stubs.Install<1, kIteratorConstruct>(plain);
    stubs.Install<0, kIteratorUnwind>(plain);
    stubs.Install<0, kIteratorNext>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        auto* const it = static_cast<BlockIterator*>(Pointer(Address(w) + s));
        if (g_iterations == 0) {
            it->node = 0;
            return 0u;
        }
        g_iterations = g_iterations - 1;
        it->node = rng.Chance(1, 6) ? 0 : test::scene::SceneAt(kNodeAt + 0x40 * rng.Below(3));
        return rng.Next32() | 1;
    });
    stubs.Install<0, kIteratorNoNode>(plain);
    stubs.Install<1, kIteratorValue>(plain);
    stubs.Install<2, kResendConstruct>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        auto* const v = static_cast<VectorBase*>(Pointer(Address(w) + s));
        v->unk04 = 0;
        v->data = 0;
        if (g_elements != 0) {
            v->data = Address(test::scene::FakeNew(g_elements * kBlockBytes));
            for (std::uint32_t k = 0; k < g_elements; ++k) {
                *static_cast<std::uint32_t*>(Pointer(v->data + k * kBlockBytes)) = test::scene::ThisVtableAddress();
            }
        }
        v->capacity = g_elements;
        v->filled = static_cast<std::int32_t>(rng.Below(g_elements + 1));
        v->length = rng.Chance(1, 2) ? 0 : rng.Below(g_elements + 1);
        v->grow = 5;
        return rng.Next32();
    });
    stubs.Install<0, kResendUnwind>(plain);
    stubs.Install<0, kResendBaseUnwind>(plain);
    stubs.Install<1, kResendIndexCheck>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        return g_elements == 0 ? 0u : a[0] % g_elements;
    });
    stubs.Install<2, kResendInsertAt>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        auto* const v = static_cast<VectorBase*>(Pointer(Address(w) + s));
        v->length = v->length + 1;
        return test::scene::Current().rng.Next32();
    });
    stubs.Install<2, kBlockConstruct>(self);
    stubs.Install<0, kBlockDestroy>(plain);
    stubs.Install<1, kBlockAssign>(self);
    stubs.Install<1, kBlockResendAt>(plain);
    stubs.Install<1, kBlockScheduleResend>(plain);
    stubs.Install<1, kBlockAppend>(plain);
    stubs.Install<0, kBlockFirstId>(plain);
    stubs.Install<0, kAcknowledgeConstruct>(self);
    stubs.Install<1, kMinMissingConstruct>(self);
    stubs.Install<1, kWriteDword>(plain);
    stubs.Install<0, kMessageUnwind>(plain);
    stubs.Install<0, kMessageDestroy>(plain);
    stubs.Install<1, kIdsIndexCheck>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        return a[0] % 8;
    });
    auto entry = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return rng.Chance(1, 3) ? 0u : test::scene::SceneAt(kCountAt + 4 + 4 * rng.Below(8));
    };
    stubs.Install<1, kCountFind>(entry);
    stubs.Install<1, kCountInsert>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::SceneAt(kCountAt + 4 + 4 * test::scene::Current().rng.Below(8));
    });
    stubs.Install<1, kSendQueued>(plain);
    stubs.Install<0, kIsClosedOrIdle>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return (rng.Next32() & ~0xFFu) | (rng.Chance(1, 6) ? 1u + rng.Below(255) : 0u);
    });
    stubs.Install<0, kSendAcknowledgements>(plain);
}

// A value near `base`: equal, just below or above, or random.
std::uint32_t Near(test::Rng& rng, std::uint32_t base) {
    switch (rng.Below(5)) {
        case 0: return base;
        case 1: return base - 1;
        case 2: return base + 1 + rng.Below(100);
        case 3: return base - 1 - rng.Below(100);
        default: return rng.Next32();
    }
}

void Compare(test::Context& ctx, UpdateFn original, UpdateFn ours, int cases) {
    test::scene::ThisSlot(0, 1);
    test::scene::Current().thisResult = [](int, std::uint32_t, std::uint32_t*) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    const std::int32_t* const steps = g_protocolIdleSteps.get();
    const std::int32_t* const delays = g_messageResendDelays.get();  // read past its end, as Update
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const p = reinterpret_cast<PlayerState*>(initial.data());
        const std::uint32_t now = rng.Next32();
        p->sendQueue.length = rng.Chance(1, 2) ? 0 : 1 + rng.Below(3);
        p->sentBlockCount = rng.Chance(1, 2) ? 0 : rng.Next32();
        p->pending.length = rng.Chance(1, 2) ? 0 : rng.Below(4);
        p->pending.data = test::scene::SceneAt(kIdsAt);
        p->nextReceived = rng.Next32();
        p->acknowledged = rng.Chance(2, 3) ? p->nextReceived + 1 : rng.Next32();
        p->unk24c = rng.Below(7);
        p->timer = now - Near(rng, static_cast<std::uint32_t>(steps[p->unk24c]));
        p->timeout = rng.Chance(1, 2) ? now - p->timer - rng.Below(2) : rng.Next32();
        p->state = static_cast<std::int32_t>(rng.Below(8));
        p->closeRequested = rng.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(rng.Next32());
        p->stamp250 = rng.Below(2000);
        p->sinceStamp = now - (rng.Chance(1, 2) ? Near(rng, p->stamp250)
                                                : Near(rng, rng.Chance(1, 2) ? 5000u : static_cast<std::uint32_t>(
                                                                                           delays[p->unk24c])));
        p->connection = test::scene::SceneAt(kConnectionAt);
        const std::uint32_t vtable = test::scene::ThisVtableAddress();
        std::memcpy(initial.data() + kConnectionAt, &vtable, 4);
        for (std::uint32_t k = 0; k < 3; ++k) {
            const std::uint32_t key = rng.Chance(1, 2) ? kFirstBlockKey : rng.Next32();
            std::memcpy(initial.data() + kNodeAt + 0x40 * k - kNodeKeyOffset, &key, 4);
        }
        const std::uint32_t iterations = rng.Below(5);
        const std::uint32_t elements = rng.Below(kElementsMax + 1);
        const std::uint32_t clock = now - Near(rng, 0);
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(40) : 0;
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        auto run = [&](UpdateFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            g_iterations = iterations;
            g_elements = elements;
            g_clock = clock;
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            const void* fake = reinterpret_cast<const void*>(&FakeClock);
            test::PatchBytes(g_importTimeGetTime.address(), &fake, sizeof(fake));
            test::scene::Result result = test::scene::Run(initial.data(), options, [&] {
                return f(reinterpret_cast<PlayerState*>(test::scene::ScenePtr(0)), nullptr, now);
            }, &stubs);
            test::UnpatchBytes(g_importTimeGetTime.address());
            return result;
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "player protocol update", i)) {
            return;
        }
    }
}

// Wrong: a clock one millisecond later.
std::uint32_t __fastcall WrongUpdate(PlayerState* self, void* edx, std::uint32_t now) {
    return Lobby_CPlayerProtocol_Update(self, edx, now + 1);
}

}  // namespace

S3RE_TEST(LobbyProtocolUpdate_MatchOriginal) {
    Compare(ctx, Original_Lobby_CPlayerProtocol_Update, &Lobby_CPlayerProtocol_Update, 4000);
}

S3RE_TEST(LobbyProtocolUpdate_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_Lobby_CPlayerProtocol_Update, &WrongUpdate, 400);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

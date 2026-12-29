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

#include "game/framework/virtuals.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/lobby_frames.h"
#include "game/net/protocol_layout.h"
#include "game/tables.h"
#include "game/vtables.h"
#include "hooks.h"
#include "system/clock.h"
#include "watcom/error_hook.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/skip_list.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "watcom/except.h"
#include "watcom/value_skip_list.h"
#include "watcom/value_vector.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
// The destructors pushed on the unwind stack here.
namespace s3re::watcom {
void __fastcall WCSkipNonTempBase_Destroy(::s3re::watcom::WCExcept* self, void*);  // 0x423a10
}  // namespace s3re::watcom

namespace s3re::watcom {
struct VectorBase;
void __fastcall WCIterExcept_Destroy(::s3re::watcom::WCIterExcept* self, void*);  // 0x499620
std::uint32_t __fastcall ElementVectorDestructor_609d10(s3re::watcom::VectorBase* self, void*);  // 0x609d10
}  // namespace s3re::watcom

namespace s3re::game {
void __cdecl NoOp();  // 0x59f200
}  // namespace s3re::game

namespace s3re::game {
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMAcknowledgeMessages_Construct(s3re::game::framework::CLMGeneric* self,
                                                                void*);  // game/net/protocol_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMMinMissingAcknowledge_Construct(
    s3re::game::framework::CLMGeneric* self, void*, std::uint32_t value);  // game/net/protocol_messages.cpp
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_MessageBlockIterator_Value(const s3re::watcom::SkipListIterBase* self, void*,
                                                          s3re::game::framework::CLMMessageBlock* result);  // game/net/protocol_index.cpp
void __fastcall Lobby_CLMMessageBlock_Destroy(s3re::game::framework::CLMMessageBlock* self, void*);        // game/net/protocol_messages.cpp
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_CLMMessageBlock_Assign(framework::CLMMessageBlock* self, void*,
                                                      const s3re::game::framework::CLMMessageBlock* other);  // game/net/protocol_messages.cpp
}  // namespace s3re::game
namespace s3re::watcom {
struct SkipListIterBase;
std::uint32_t __fastcall LobbyMessageBlockVector_IndexCheck(::s3re::watcom::VectorBase* self, void*,
                                                            std::int32_t index);  // watcom/protocol_vectors.cpp
SkipListIterBase* __fastcall SkipListIterConstructor_609fd0(
    SkipListIterBase* self, void*, s3re::watcom::SkipNonTempBase* dictionary);  // watcom/list_iterators.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_609ff0(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_protocol.cpp
std::uint32_t __fastcall SkipListIter_Increment(SkipListIterBase* self, void*);       // watcom/list_iterators.cpp
std::uint32_t __fastcall LobbyMessageBlockVector_InsertAt(::s3re::watcom::VectorBase* self, void*,
                                                          std::int32_t index,
                                                          const ::s3re::game::framework::CLMMessageBlock* value);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom
namespace s3re::msvc6 {
std::uint32_t __cdecl Crt_OperatorDelete(void* block);  // msvc6/crt_heap.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using namespace lobby_frames;
using lobby_protocol::PlayerProtocol;
using watcom::VectorBase;

constexpr std::uintptr_t kIteratorNext = 0x00499df0;        // WCSkipListIterBase::operator++
S3RE_CODE_CONSTANT std::uintptr_t kIteratorNoNode = S3RE_CODE(0x0059f200, NoOp);      // NoOp
constexpr std::uintptr_t kIteratorValue = 0x0060acf0;       // Lobby_MessageBlockIterator_Value (out)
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

constexpr std::uint32_t kResendCapacity = 10;
constexpr std::uint32_t kResendGrow = 5;
constexpr std::uint32_t kBlockBytes = 0x24;        // CLMMessageBlock
constexpr std::uint32_t kFirstBlockKey = 1;
constexpr std::int32_t kStateOpening = 1;
constexpr std::int32_t kStateAnswered = 2;   // an incoming open answered (protocol_player_state.cpp lists the states)
constexpr std::int32_t kStateClosed = 6;     // closed on both sides
constexpr std::int32_t kStateTimedOut = 7;
constexpr std::int32_t kStateNone = 0;
constexpr std::int32_t kResendSteps = 3;          // resends only on the first three idle steps
constexpr std::int32_t kIdleAcknowledgeDelay = 5000;

// The counting skip list's entry for the block's first message id (found
// or inserted), counted up.
void CountResend(PlayerProtocol* p, framework::CLMMessageBlock* block) {
    int* const count = p->sends.ValueOf(block->FirstMessageId());
    *count = *count + 1;
}

// The checked element (the check first, then the block read).
framework::CLMMessageBlock* ResendAt(VectorBase* resend, std::uint32_t index) {
    const std::uint32_t at = S3RE_CALL(kResendIndexCheck, watcom::LobbyMessageBlockVector_IndexCheck)(resend, nullptr, index);
    return static_cast<framework::CLMMessageBlock*>(resend->data) + at;
}

}  // namespace

using UpdateFn = std::uint32_t(__fastcall*)(PlayerProtocol* self, void* edx, std::uint32_t now);
void __fastcall Lobby_CPlayerProtocol_Update(PlayerProtocol* self, void* edx, std::uint32_t now);

S3RE_HOOK(0x006049c0, Lobby_CPlayerProtocol_Update, decltype(&Lobby_CPlayerProtocol_Update), Original_Lobby_CPlayerProtocol_Update,
          Lobby_CPlayerProtocol_Update);

// Purpose: the per-player protocol tick: sends queued messages, resends
// blocks the other side has not acknowledged, sends acknowledgements, and
// marks the connection timed out when nothing has come back for too long.
void __fastcall Lobby_CPlayerProtocol_Update(PlayerProtocol* p, void* /*edx*/, std::uint32_t now) {
    watcom::WCValSkipListDictIter<unsigned, framework::CLMMessageBlock> walk(p->sentBlocks);
    watcom::SkipListIterBase& it = *walk.Plain();
    watcom::WCValOrderedVector<framework::CLMMessageBlock> due_blocks(kResendCapacity, kResendGrow);
    VectorBase& resend = *due_blocks.Plain();
    msvc6::ObjectBytes<framework::CLMMessageBlock> block{};
    msvc6::ObjectBytes<framework::CLMGeneric> acknowledge{};
    msvc6::ObjectBytes<framework::CLMGeneric> minMissing{};
    Cleanups c;
    Guarded(c, [&] {
        block->Construct(0, 0);
        c.Push(S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy), block.get());
        S3RE_CALL(kAcknowledgeConstruct, Lobby_CLMAcknowledgeMessages_Construct)(acknowledge.get(), nullptr);
        c.Push(MessageUnwind(), acknowledge.get());
        S3RE_CALL(kMinMissingConstruct, Lobby_CLMMinMissingAcknowledge_Construct)(minMissing.get(), nullptr, 0);
        c.Push(MessageUnwind(), minMissing.get());

        bool idle = false;
        if (p->sendQueue.length != 0) {
            p->SendQueuedMessages(now);
        }
        if (p->sentBlocks.count == 0 && p->pending.length == 0 && p->acknowledged == p->nextReceived + 1) {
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
        if (static_cast<std::int32_t>(now - p->sinceStamp.ms) >= static_cast<std::int32_t>(p->stamp250) &&
            static_cast<std::uint8_t>(p->IsClosedOrIdle()) == 0) {
            bool resent = false;
            if (static_cast<std::int32_t>(p->unk24c) < kResendSteps) {
                while (S3RE_CALL(kIteratorNext, watcom::SkipListIter_Increment)(&it, nullptr) != 0) {
                    if (p->state == kStateOpening || p->state == kStateAnswered) {
                        if (it.current == nullptr) {
                            watcom::ErrorHook(&it);
                            continue;
                        }
                        if (watcom::SkipNode<lobby_protocol::MessageBlockPair>::Of(it.current)->pair.key !=
                            kFirstBlockKey) {
                            continue;
                        }
                    }
                    msvc6::ObjectBytes<framework::CLMMessageBlock> copy;
                    std::uint32_t resendAt;
                    S3RE_CALL(kIteratorValue, Lobby_MessageBlockIterator_Value)(&it, nullptr, copy.get())
                        ->GetResendAt(&resendAt);
                    const bool due = static_cast<std::int32_t>(now - Milliseconds()) >= 0;
                    copy->Destroy();
                    if (!due) {
                        continue;
                    }
                    msvc6::ObjectBytes<framework::CLMMessageBlock> second;
                    const framework::CLMMessageBlock* const value =
                        S3RE_CALL(kIteratorValue, Lobby_MessageBlockIterator_Value)(&it, nullptr, second.get());
                    c.Push(S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy), second.get());
                    S3RE_CALL(kResendInsertAt, watcom::LobbyMessageBlockVector_InsertAt)(&resend, nullptr, resend.length, value);
                    c.Pop();
                    second->Destroy();
                    msvc6::ObjectBytes<framework::CLMMessageBlock> third;
                    S3RE_CALL(kIteratorValue, Lobby_MessageBlockIterator_Value)(&it, nullptr, third.get())
                        ->ScheduleResend(now);
                    third->Destroy();
                }
                resent = resend.length != 0;
            }
            if (resent) {
                block->Assign(ResendAt(&resend, 0));
                if (p->pending.length != 0) {
                    for (std::uint32_t i = 0; i < p->pending.length; ++i) {
                        const std::uint32_t at =
                            p->pending.Plain()->Index(i);
                        acknowledge->WriteDword(p->pending[at]);
                    }
                    block->AppendMessage(acknowledge.get());
                }
                minMissing->WriteDword(p->acknowledgedInOrder + 1);
                block->AppendMessage(minMissing.get());
                auto send = [&](const framework::CLMMessageBlock* what) { p->connection->Send(what); };
                send(block.get());
                CountResend(p, block.get());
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
                    const std::int32_t since = static_cast<std::int32_t>(now - p->sinceStamp.ms);
                    // Steps 5 and 6 read past the five delays, as the original.
                    const std::int32_t* const delays = g_messageResendDelays.get();
                    sendAcknowledgements = idle ? since >= kIdleAcknowledgeDelay : since >= delays[p->unk24c];
                }
                if (sendAcknowledgements) {
                    p->SendAcknowledgements();
                    stamp = true;
                }
            }
        }
        if (stamp) {
            p->sinceStamp.ms = now;
        }

        c.Pop();
        minMissing->Destroy();
        c.Pop();
        acknowledge->Destroy();
        c.Pop();
        block->Destroy();
    });
}

}  // namespace s3re::game

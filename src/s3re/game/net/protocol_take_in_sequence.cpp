// CPlayerProtocol::TakeInSequence (0x00605a40, Dirk\protocol.cpp; was
// Lobby_sub_605a40; r18-part7; our name, as protocol_player_state.cpp
// calls it): (unsigned msgid) ret 4, called by ReceiveBlock 0x605970 and
// 0x6079d0. Layout as in protocol_player_state.cpp: +0x15c a sorted dword
// vector of ids received out of order (length +0x170), +0x178 the ids
// waiting for an acknowledgement (length +0x18c), +0x194 the last id taken
// in sequence, +0x270 the most out-of-order ids seen.
//
// The check "msgid < UINT_MAX" (line 1430; protocol::CheckFailed). Then:
//   msgid == +0x194 + 1: +0x194 = msgid, taken; then while the out-of-order
//     vector is not empty and its first entry (IndexCheck(0) 0x428ee0) is
//     +0x194 + 1: it is removed (an empty vector: the error hook 0x59f200;
//     else RemoveAt(IndexCheck(0)) 0x60b1e0) and +0x194 += 1.
//   msgid above that (unsigned): unless the vector is not empty and its
//     slot 3 (find (&msgid, 0, &at)) finds it: at = 0, slot 3 (&msgid, 3,
//     &at) when not empty (the insert position), insertAt(at, &msgid)
//     0x428d10; taken.
//   below: nothing.
// +0x270 = max(+0x270, the out-of-order vector's length) (unsigned). When
// taken: at = 0, the acknowledgement vector's slot 3 (&msgid, 3, &at) when
// not empty, insertAt(at, &msgid). AL = taken (callers read AL only).
// The pointers passed are the original's argument slot; ours pass a local
// copy (the callees only read it).
// Known difference: the failed check leaks its two strings (as the other
// protocol checks); the test does not generate it.

#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "game/net/protocol.h"
#include "game/texts.h"
#include "hooks.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            const void* value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom
namespace s3re::game {
void NoOp();  // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall Lobby_DwordVector_RemoveAt_60b1e0(s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t index);  // game/net/protocol_lists.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using lobby_protocol::IdVector;
using watcom::VectorBase;

constexpr std::uint32_t kMaxId = 0xFFFFFFFFu;  // UINT_MAX
constexpr std::int32_t kLineMsgId = 1430;
constexpr std::uint32_t kSlotFind = 3;  // +0xc: (const T*, mode, int* at)

constexpr std::uintptr_t kRemoveAt = 0x0060b1e0;     // Lobby_DwordVector_RemoveAt_60b1e0

// The sorted insert: at = 0, the position from slot 3 when not empty.
void InsertSorted(IdVector* v, const std::uint32_t* value) {
    std::int32_t at = 0;
    if (v->length != 0) {
        v->Find(value, watcom::FindMode::AfterLast, &at);
    }
    watcom::IntVectorOf(v->Plain())->InsertAt(static_cast<std::uint32_t>(at), value);
}

}  // namespace

// Purpose: Records a received message id of a lobby player connection:
// advances the in-sequence counter (also over ids that arrived early),
// remembers ids that arrived ahead of sequence, and queues the id for
// acknowledgement; tells whether the id was new.
std::uint32_t __fastcall Lobby_CPlayerProtocol_TakeInSequence(lobby_protocol::PlayerProtocol* self, void* /*edx*/, std::uint32_t msgid) {
    const std::uint32_t id = msgid;
    if (id >= kMaxId) {
        protocol::CheckFailed(texts::kMsgIdBelowMax, kLineMsgId);
    }
    bool taken = false;
    IdVector* const early = &self->receivedAhead;
    if (id == self->nextReceived + 1) {
        self->nextReceived = id;
        taken = true;
        while (early->length != 0) {
            const std::uint32_t first = early->Plain()->Index(0);
            if ((*early)[first] != self->nextReceived + 1) {
                break;
            }
            if (early->length == 0) {
                watcom::ErrorHook(early);
            } else {
                const std::uint32_t at = early->Plain()->Index(0);
                S3RE_CALL(kRemoveAt, Lobby_DwordVector_RemoveAt_60b1e0)(early->Plain(), nullptr, at);
            }
            ++self->nextReceived;
        }
    } else if (id > self->nextReceived + 1) {
        std::int32_t at = 0;
        if (early->length == 0 || early->Find(&id, watcom::FindMode::First, &at) == 0) {
            InsertSorted(early, &id);
            taken = true;
        }
    }
    if (self->record258.maxReceivedAhead <= early->length) {
        self->record258.maxReceivedAhead = early->length;
    }
    if (taken) {
        InsertSorted(&self->pending, &id);
    }
    return taken ? 1 : 0;
}

using TakeInSequenceFn = decltype(&Lobby_CPlayerProtocol_TakeInSequence);
S3RE_HOOK(0x00605a40, Lobby_CPlayerProtocol_TakeInSequence, TakeInSequenceFn,
          Original_Lobby_CPlayerProtocol_TakeInSequence, Lobby_CPlayerProtocol_TakeInSequence);

}  // namespace s3re::game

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
#include "registration.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here.
namespace s3re::game {

namespace {

using lobby_protocol::IdVector;

constexpr std::uint32_t kMaxId = 0xFFFFFFFFu;  // UINT_MAX
constexpr std::int32_t kLineMsgId = 1430;

}  // namespace

// Purpose: Records a received message id of a lobby player connection:
// advances the in-sequence counter (also over ids that arrived early),
// remembers ids that arrived ahead of sequence, and queues the id for
// acknowledgement; tells whether the id was new.
std::uint32_t lobby_protocol::PlayerProtocol::TakeInSequence(std::uint32_t msgid) {
    const std::uint32_t id = msgid;
    if (id >= kMaxId) {
        protocol::CheckFailed(texts::kMsgIdBelowMax, kLineMsgId);
    }
    bool taken = false;
    IdVector* const early = &receivedAhead;
    if (id == nextReceived + 1) {
        nextReceived = id;
        taken = true;
        while (!early->empty() && (*early)[0] == nextReceived + 1) {
            early->RemoveAt(0);
            ++nextReceived;
        }
    } else if (id > nextReceived + 1) {
        if (!early->Contains(id)) {
            early->Insert(id);
            taken = true;
        }
    }
    if (record258.maxReceivedAhead <= early->size()) {
        record258.maxReceivedAhead = early->size();
    }
    if (taken) {
        pending.Insert(id);
    }
    return taken ? 1 : 0;
}

S3RE_METHOD(0x00605a40, lobby_protocol::PlayerProtocol::TakeInSequence);

}  // namespace s3re::game

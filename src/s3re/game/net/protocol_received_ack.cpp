// A sent block was acknowledged (Dirk\protocol.cpp).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using lobby_protocol::PlayerProtocol;

constexpr std::int32_t kStateAnswered = 2;  // an incoming open answered (protocol_player_state.cpp lists the states)
constexpr std::int32_t kStateOpen = 3;
constexpr std::uint32_t kOpeningMessageId = 1;
constexpr std::int32_t kLineContains = 1291;

// Notes the id; false: msgid was acknowledged before.
bool RecordAcknowledged(PlayerProtocol* p, std::uint32_t* msgid) {
    lobby_protocol::IdVector* const ids = &p->acknowledgedAhead;
    if (*msgid == p->acknowledgedInOrder + 1) {
        p->acknowledgedInOrder = *msgid;
        while (!ids->empty() && (*ids)[0] == p->acknowledgedInOrder + 1) {
            ids->RemoveAt(0);
            p->acknowledgedInOrder += 1;
        }
        return true;
    }
    if (*msgid <= p->acknowledgedInOrder + 1) {
        return false;
    }
    if (ids->Contains(*msgid)) {
        return false;
    }
    ids->Insert(*msgid);
    return true;
}

}  // namespace

// Advances the in-sequence acknowledgement counter, adds the block's sends and bytes to the statistics and forgets the
// block.
void lobby_protocol::PlayerProtocol::ReceivedAcknowledge(std::uint32_t msgid) {
    PlayerProtocol* const p = this;
    if (!RecordAcknowledged(p, &msgid)) {
        return;
    }
    if (p->state == kStateAnswered && msgid == kOpeningMessageId) {
        p->state = kStateOpen;
    }
    framework::CLMMessageBlock* const block = p->sentBlocks.Find(msgid);
    if (block == nullptr) {
        protocol::CheckFailedFormatted(texts::kNonAckContainsMsgid, kLineContains, texts::kInvalidId, msgid);
    }
    const std::int32_t sends = p->sends.ValueOf(msgid);
    p->ackedBytes += block->GetSize() * static_cast<std::uint32_t>(sends);
    p->ackedSends += static_cast<std::uint32_t>(sends);
    p->ackedBlocks += 1;
    p->maxSends = std::max(p->maxSends, sends);
    p->sends.Remove(msgid);
    p->sentBlocks.Remove(msgid);
}

S3RE_METHOD(0x006051d0, lobby_protocol::PlayerProtocol::ReceivedAcknowledge);

}  // namespace s3re::game

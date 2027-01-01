// The order of received blocks (Dirk\protocol.cpp).

#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "game/net/protocol.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using lobby_protocol::IdVector;

constexpr std::uint32_t kMaxId = 0xFFFFFFFFu;  // UINT_MAX
constexpr std::int32_t kLineMsgId = 1430;

}  // namespace

// Records a received message id of a lobby player connection: advances the in-sequence counter (also over ids that
// arrived early), remembers ids that arrived ahead of sequence, and queues the id for acknowledgement; tells whether
// the id was new.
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

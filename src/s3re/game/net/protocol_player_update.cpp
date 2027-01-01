// A lobby player's connection, step by step (Dirk\protocol.cpp).

#include "containers/vector.h"
#include "game/net/lobby_message_classes.h"
#include "game/framework/virtuals.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/protocol_layout.h"
#include "game/tables.h"
#include "registration.h"
#include "system/clock.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using lobby_protocol::PlayerProtocol;

constexpr std::uint32_t kFirstBlockKey = 1;
constexpr std::int32_t kStateOpening = 1;
constexpr std::int32_t kStateAnswered = 2;  // an incoming open answered (protocol_player_state.cpp lists the states)
constexpr std::int32_t kStateClosed = 6;    // closed on both sides
constexpr std::int32_t kStateTimedOut = 7;
constexpr std::int32_t kStateNone = 0;
constexpr std::int32_t kResendSteps = 3;  // resends only on the first three idle steps
constexpr std::int32_t kIdleAcknowledgeDelay = 5000;

void CountResend(PlayerProtocol* p, framework::CLMMessageBlock& block) { ++p->sends.ValueOf(block.FirstMessageId()); }

}  // namespace

S3RE_METHOD(0x006049c0, lobby_protocol::PlayerProtocol::Update);

// Sends queued messages, resends blocks the other side has not acknowledged, sends acknowledgements, and marks the
// connection timed out when nothing has come back for too long.
void lobby_protocol::PlayerProtocol::Update(std::uint32_t now) {
    bool idle = false;
    if (!sendQueue.empty()) {
        SendQueuedMessages(now);
    }
    if (sentBlocks.empty() && pending.empty() && acknowledged == nextReceived + 1) {
        idle = true;
    }

    // The idle steps and the timeout.
    const std::int32_t quiet = static_cast<std::int32_t>(now - timer);
    const std::int32_t step = g_protocolIdleSteps[unk24c];
    if (quiet >= step) {
        if (step != 0) {
            unk24c = unk24c + 1;
        }
        if (g_protocolIdleSteps[unk24c] == 0 && quiet >= static_cast<std::int32_t>(timeout)) {
            state = kStateTimedOut;
        }
    }

    bool stamp = false;
    if (static_cast<std::int32_t>(now - sinceStamp.ms) >= static_cast<std::int32_t>(stamp250) &&
        static_cast<std::uint8_t>(IsClosedOrIdle()) == 0) {
        bool resent = false;
        containers::Vector<framework::CLMMessageBlock> resend;
        if (static_cast<std::int32_t>(unk24c) < kResendSteps) {
            for (const auto& [id, block] : sentBlocks) {
                if ((state == kStateOpening || state == kStateAnswered) && id != kFirstBlockKey) {
                    continue;
                }
                if (static_cast<std::int32_t>(now - Milliseconds()) < 0) {
                    continue;
                }
                // (Original bug kept: the next resend is scheduled on a copy of the block; the block itself keeps its
                // times.)
                resend.Append(block);
            }
            resent = !resend.empty();
        }
        if (resent) {
            framework::CLMMessageBlock first(resend[0]);
            if (!pending.empty()) {
                lobby::CLMAcknowledgeMessages acknowledge;
                for (const std::uint32_t id : pending) {
                    acknowledge.WriteDword(id);
                }
                first.AppendMessage(&acknowledge);
            }
            lobby::CLMMinMissingAcknowledge minMissing(0);
            minMissing.WriteDword(acknowledgedInOrder + 1);
            first.AppendMessage(&minMissing);
            connection->Send(&first);
            CountResend(this, first);
            for (std::uint32_t i = 1; i < resend.size(); ++i) {
                connection->Send(&resend[i]);
                CountResend(this, resend[i]);
            }
            stamp = true;
        }
        if (!resent) {
            bool sendAcknowledgements = false;
            bool done = false;
            if (state == kStateClosed && idle && closeRequested != 0) {
                state = kStateNone;
                closeRequested = 0;
                done = true;
            }
            if (!done) {
                const std::int32_t since = static_cast<std::int32_t>(now - sinceStamp.ms);
                // (Original bug kept: steps 5 and 6 read past the five delays.)
                const std::int32_t* const delays = g_messageResendDelays.get();
                sendAcknowledgements = idle ? since >= kIdleAcknowledgeDelay : since >= delays[unk24c];
            }
            if (sendAcknowledgements) {
                SendAcknowledgements();
                stamp = true;
            }
        }
    }
    if (stamp) {
        sinceStamp.ms = now;
    }
}

}  // namespace s3re::game

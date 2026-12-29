// Lobby::priv::CPlayerProtocol::Update (0x006049c0; Dirk\protocol.cpp;
// r20-part5): (now) ret 4, called for every player by
// CLobbyProtocol::UpdatePlayers (0x607390) with timeGetTime(). Was
// Lobby_sub_6049c0.
//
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

#include "game/net/lobby_message_classes.h"
#include "game/framework/virtuals.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/protocol_layout.h"
#include "game/tables.h"
#include "registration.h"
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

namespace s3re::game {

namespace {

using lobby_protocol::PlayerProtocol;

constexpr std::uint32_t kFirstBlockKey = 1;
constexpr std::int32_t kStateOpening = 1;
constexpr std::int32_t kStateAnswered = 2;   // an incoming open answered (protocol_player_state.cpp lists the states)
constexpr std::int32_t kStateClosed = 6;     // closed on both sides
constexpr std::int32_t kStateTimedOut = 7;
constexpr std::int32_t kStateNone = 0;
constexpr std::int32_t kResendSteps = 3;          // resends only on the first three idle steps
constexpr std::int32_t kIdleAcknowledgeDelay = 5000;

void CountResend(PlayerProtocol* p, framework::CLMMessageBlock& block) {
    ++*p->sends.ValueOf(block.FirstMessageId());
}

}  // namespace

S3RE_METHOD(0x006049c0, lobby_protocol::PlayerProtocol::Update);

// Purpose: the per-player protocol tick: sends queued messages, resends
// blocks the other side has not acknowledged, sends acknowledgements, and
// marks the connection timed out when nothing has come back for too long.
void lobby_protocol::PlayerProtocol::Update(std::uint32_t now) {
    bool idle = false;
    if (sendQueue.length != 0) {
        SendQueuedMessages(now);
    }
    if (sentBlocks.count == 0 && pending.length == 0 && acknowledged == nextReceived + 1) {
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
        watcom::WCValOrderedVector<framework::CLMMessageBlock> resend;
        if (static_cast<std::int32_t>(unk24c) < kResendSteps) {
            watcom::WCValSkipListDictIter<unsigned, framework::CLMMessageBlock> walk(sentBlocks);
            while (watcom::SkipListIter_Increment(walk.Plain()) != 0) {
                if ((state == kStateOpening || state == kStateAnswered) && walk.Entry().key != kFirstBlockKey) {
                    continue;
                }
                if (static_cast<std::int32_t>(now - Milliseconds()) < 0) {
                    continue;
                }
                // (The original schedules the next resend on a copy of the
                // block: the block itself keeps its times.)
                resend.Append(*walk.Entry().Value());
            }
            resent = resend.length != 0;
        }
        if (resent) {
            framework::CLMMessageBlock first(resend[0]);
            if (pending.length != 0) {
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
            for (std::uint32_t i = 1; i < resend.length; ++i) {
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
                // Steps 5 and 6 read past the five delays, as the original.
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

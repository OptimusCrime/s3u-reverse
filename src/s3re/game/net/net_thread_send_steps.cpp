// The network thread's regular send (Dirk\Net.cpp).

#include "containers/vector.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/net/net_help_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

struct StepMessage : net::ExecuteToMessage {  // header {0x11, 0, 8, 1}
    std::uint32_t flag;                       // low byte only (see the known difference)
};

// The step of the first pending entry.
std::uint32_t FirstPendingValue(net::NetThread* thread) {
    const std::uint8_t* const record = thread->pending[0]->data;
    std::uint32_t value;
    std::memcpy(&value, record + 6, 4);
    return value;
}

}  // namespace

S3RE_METHOD(0x0046b270, net::NetThread::SendStepMessages);

// Probably the net thread's regular send: the host tells every other player up to which step the game may run (with
// ping information when players are overdue); a client reports to the host.
void net::NetThread::SendStepMessages() {
    containers::SortedVector<int> ids;
    StepMessage message{{{0x11, 0, 8, 1}, 0}, 0};
    alignas(4) net::PingInfoMessage status;
    std::memset(&status, 0, sizeof(status));  // filled by FillPingInfo when used

    if (is_host == 0) {
        if ((CheckPlayersOverdue() & 0xff) != 0) {
            FillPingInfo(&status);
            PostStatus(&status);
        }
        BundleNetDataClient(0, &status);
    } else {
        // the step the others may run to
        const std::uint32_t limit = last_step;
        if (limit > MinActivePlayerStep() + ping_steps228) {
            message.step = limit;
        } else {
            message.step = MinActivePlayerStep() + ping_steps228;
        }
        if (!pending.empty() && message.step >= FirstPendingValue(this) - 1) {
            message.step = FirstPendingValue(this) - 1;
        }
        bool overdue = false;
        if ((CheckPlayersOverdue() & 0xff) != 0) {
            FillPingInfo(&status);
            overdue = true;
            message.flag = 1;
        }
        if (ttp_refused == 0) {
            OnNetExecuteTo(&message);
        }
        if (overdue) {
            PostStatus(&status);
        }
        // the players
        ids = g_gameSettings->SortedPlayerIdsOfType1();
        const std::uint32_t flag = message.flag;
        for (std::uint32_t i = 0; i < ids.size(); ++i) {
            const int id = ids[i];
            if (player_active[id] == 0) {
                continue;
            }
            if (player_marks[ids[i]] != 0) {
                continue;
            }
            if (static_cast<std::uint32_t>(ids[i]) == local_index) {
                continue;
            }
            BundleNetDataServer(static_cast<std::uint32_t>(ids[i]), &message, flag, &status);
        }
    }
}

}  // namespace s3re::game

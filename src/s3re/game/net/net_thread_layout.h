#pragma once

// The in-game network thread: the lockstep of a multiplayer game (Dirk\Net.cpp).

#include "containers/dictionary.h"
#include "containers/vector.h"
#include "game/class_types.h"
#include "game/framework/thread_layout.h"
#include <cstddef>
#include <cstdint>
#include <memory>

namespace s3re::game {
struct MessageQueue;
}

namespace s3re::game::framework {
struct CLocalPlayer;
struct CPlayer;
}  // namespace s3re::game::framework

namespace s3re::game::net {

inline constexpr int kNetPlayers = 20;  // the per-player arrays

struct ExecuteToMessage;
struct NetSession;
struct NewHostMessage;
struct PingInfoMessage;

// The commands of one ExecuteStep.
using ExecuteTypes = containers::SortedVector<CExecuteType>;
using RequestVector = containers::Vector<CRequestType>;
using AnnounceVector = containers::SortedVector<CAnnounceType>;
using AcknowledgeVector = containers::Vector<CAcknowledgeType>;

struct NetMessageHead;
struct TickMessage;

// What the two in-game network threads have in common (net_thread_base.cpp).
struct NetThreadBase : framework::CGameThread {
    NetThreadBase();                            // 0x46a000
    ~NetThreadBase() noexcept(false) override;  // 0x46a050
    void OnStart() override;                    // 0x46a090; CNetBounceThread's own, 0x46f6a0, only calls it
    void SetConnections(net::NetSession* session, s3re::game::MessageQueue* toNetQueue,
                        s3re::game::MessageQueue* fromNetQueue, std::uint32_t gameCounter);

    NetSession* session;                       // the net session (CConsoleThread +0x9c)
    s3re::game::MessageQueue* to_net_queue;    // logic -> net messages
    s3re::game::MessageQueue* from_net_queue;  // net -> logic messages
    std::uint32_t game_counter;                // CConsoleThread +0xb8
};

struct NetThread : NetThreadBase {
    NetThread();                            // 0x46a0d0
    ~NetThread() noexcept(false) override;  // 0x46a3c0
    void OnStart() override;                // 0x46a710
    void OnExit() override;                 // 0x46ab00
    void Step() override;                   // 0x46ab50

    std::uint32_t packets_received;  // packets accepted from players
    std::uint32_t bytes_received;    // their bytes
    std::uint32_t bytes_sent;
    std::uint32_t bad_packets;  // packets with a wrong CRC
    std::uint32_t bundles_sent;
    std::uint32_t requests;  // counters of messages, for the debug log
    std::uint32_t announces;
    std::uint32_t acknowledges;
    std::uint32_t duplicates;
    std::uint32_t misses;
    std::uint32_t unmatched;
    std::uint32_t late_ticks;
    std::uint32_t tick_count;
    std::uint8_t debug_log;  // network debug logging on
    std::uint8_t recording;  // the game's -record option
    std::uint8_t playing;    // the game's -play option
    std::uint8_t unk08b;
    std::uint32_t play_last_step;  // -play: the event file's header value (its last step)
    std::uint32_t play_next_step;  // -play: the ExecuteStep of the last packet played
    std::unique_ptr<CEventFile> event_file;
    framework::CLocalPlayer* local_player;  // (a CGameLocalPlayer)
    std::uint32_t local_index;              // the local player's index in the per-player arrays
    // the host's player record
    framework::CPlayer* host_player;
    std::uint8_t is_host;  // we are the host (the log's "time server"): requests are handled locally,
    std::uint8_t unk0a5[3];
    std::uint32_t host_index;       // the host's index (-1: none); PostStatus reports it
    framework::CWaitableBag waits;  // what Step waits for
    containers::Dictionary<std::uint32_t, ExecuteTypes> execute_types;  // the commands per ExecuteStep
    RequestVector outgoing;  // requests to send, our announces not seen back yet
    RequestVector requests_sorted;
    AnnounceVector pending;  // sent, not yet acknowledged by everyone
    AcknowledgeVector acknowledge_vector;
    std::uint8_t sequence;  // of the requests we send (OnLogicRequest counts it up)
    std::uint8_t unk1d1[3];
    std::uint32_t player_steps[kNetPlayers];  // each player's current step (net)
    std::uint32_t last_step;                  // the last ExecuteStep
    std::int32_t ping_steps228;               // clamp(2.4 * ping, 500, 6500) / 68 (SetTimesFromPing 0x46f100)
    std::int32_t ping_steps22c;               // clamp(2.5 * ping, 500, 7000) / 68 (SetTimesFromPing)
    std::int32_t transfer_interval;           // Step: after this many ms the step counts as changed
    std::uint32_t last_transfer;              // Step: when it last transferred (ms)
    std::int32_t transfer_min;                // Step: the shortest time between two transfers (ms)
    std::uint8_t step_changed;                // the combined step changed
    std::uint8_t player_active[kNetPlayers];  // per player: packets accepted from it
    std::uint8_t player_marks[kNetPlayers];   // per player (MarkPlayerAndUpdate); packets then ignored
    std::uint8_t unk265[0x268 - 0x265];
    std::uint32_t player_times[kNetPlayers];   // per player: when its last packet came (PostStatus: now - it)
    std::uint32_t player_misses[kNetPlayers];  // per player: zeroed by every packet from it
    std::uint32_t silence_timeout;  // ms, by GameSettings::SilenceChoice (probably when a player counts as silent)
    std::uint8_t ttp_refused;       // (log: "CurrentStep due to TTP not accepted")
    std::uint8_t unk30d[0x310 - 0x30d];
    std::uint32_t new_host_time;                     // OnNetNewHost: `now` when the host changed
    std::uint32_t max_execute_to[kNetPlayers];       // per player: the step it may execute to (MaxExecuteTo)
    std::uint8_t max_execute_received[kNetPlayers];  // per player: a MaxExecuteTo came
    std::uint32_t now;                               // the current time (ms; timeGetTime at each Step)
    std::uint32_t ping;  // the measured ping time (ms; CNetThread::OnPingTimeReceived 0x46ec90)
    // per player: the average ping
    std::uint32_t average_ping[kNetPlayers];
    std::uint32_t ping_sum[kNetPlayers];          // of the ring (OnPingTimeReceived)
    std::uint32_t ping_next[kNetPlayers];         // the ring's next place
    std::uint32_t ping_ring[kNetPlayers][30];     // per player: the last ping times
    std::uint32_t ping_count[kNetPlayers];        // how many there are
    std::uint32_t bad_packet_times[kNetPlayers];  // per player: when a bad packet was last reported
    std::uint32_t last_overdue;                   // CheckPlayersOverdue: when it last reported; set at the start
    std::uint32_t last_status;                    // when PostStatus last posted
    std::uint32_t crc_table[256];

    void BroadcastCorrectExecuteTo();
    void BundleNetDataClient(std::uint32_t arg1, const PingInfoMessage* arg2);
    void BundleNetDataServer(std::uint32_t id, const ExecuteToMessage* message, bool withStatus,
                             const PingInfoMessage* status);
    bool CheckPlayersOverdue();
    void CorrectExecuteTo(const ExecuteToMessage* message);
    std::uint32_t Crc32(const void* data, std::int32_t dwords);
    void FillPingInfo(PingInfoMessage* message);
    void InitCrcTable();
    void MarkPlayerAndUpdate(const std::uint8_t* packet);
    void OnMaxExecuteTo(const MaxExecuteToMessage* message, std::uint32_t player);
    void OnLogicRequest(const std::uint8_t* message);
    void OnNetAnnounce(const std::uint8_t* packet);
    void OnNetRequest(const std::uint8_t* message, std::uint32_t player);
    void OnNetAcknowledge(const std::uint8_t* message, std::uint32_t player);
    void OnNetCurrentStep(const CurrentStepMessage* message, std::uint32_t player);
    void OnNetExecuteTo(const ExecuteToMessage* message);
    void OnNetNewHost(const NewHostMessage* arg1, std::uint32_t player);
    void OnPingTimeReceived(std::uint32_t player, std::uint32_t ping);
    void PassToLogic(const std::uint8_t* packet, std::uint32_t arg2);
    void PlayEventsFromFile();
    void PostStatus(const PingInfoMessage* message);
    void ProcessLogicMessages();
    void ReceivePackets();
    void ReportBadPacket(std::uint32_t index);
    void ReportSilentPlayers();
    void SendStepMessages();
    void SetTimesFromPing();
    void UpdatePlayerPresence();

    std::uint32_t MinActivePlayerStep();
    void SendToPlayerMask(const NetMessageHead* message);
    void OnLogicCurrentStep(const TickMessage* message);
};

// --- The messages the thread's members take
//
// A player's "max execute to" message.
struct MaxExecuteToMessage {
    std::uint8_t header[4];
    std::uint32_t execute_to;
    std::uint32_t step;
};
struct ExecuteToMessage {
    std::uint8_t header[4];
    std::uint32_t step;  // +4
};
// "I am the new host".
struct NewHostMessage {
    std::uint8_t header[4];
    std::uint32_t step;  // +4 the sender's last step
};
// A player's "current step" message.
struct CurrentStepMessage {
    std::uint8_t header[4];
    std::uint32_t step;  // +4 the player's step
};
struct NetMessageHead {
    std::uint8_t unk00[2];
    std::uint8_t size;  // +2 bytes of the whole message
    std::uint8_t unk03[5];
    std::uint32_t players;  // +8 bit i: player i
};
struct TickMessage {
    std::uint8_t type;
    std::uint8_t unk1;
    std::uint8_t size;
    std::uint8_t unk3;
    std::uint32_t value;
};
// The ping information (FillPingInfo writes it, PostStatus passes it on to the logic).
struct PingTimes {
    std::uint16_t average_ping;
    std::uint16_t silence;  // ms since the player's last packet
};
struct PingInfoMessage {
    std::uint8_t header[4];
    PingTimes host;                  // the host's (0 / 0 from the host itself)
    PingTimes players[kNetPlayers];  // filled in by the host
};
static_assert(sizeof(PingInfoMessage) == 0x58);
static_assert(sizeof(MaxExecuteToMessage) == 12 && offsetof(MaxExecuteToMessage, step) == 8);
static_assert(sizeof(ExecuteToMessage) == 8 && sizeof(NewHostMessage) == 8 && sizeof(CurrentStepMessage) == 8);
static_assert(sizeof(NetMessageHead) == 12 && sizeof(TickMessage) == 8 && offsetof(TickMessage, value) == 4);

// A packet as the thread puts it together: its messages are copied in as
// bytes, the checksum (the first dword) is made over the dwords behind it.
inline constexpr std::uint32_t kBundlePacketBytes = 0x9c40;
union BundlePacket {
    std::uint32_t dwords[kBundlePacketBytes / 4];
    std::uint8_t bytes[kBundlePacketBytes];
};
static_assert(offsetof(NetMessageHead, players) == 8);

}  // namespace s3re::game::net

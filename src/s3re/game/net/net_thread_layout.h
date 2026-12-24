#pragma once

// CNetThread (Dirk\Net.cpp; the in-game lockstep thread, base
// CNetThreadBase, its handle part at +4; 0x1278 bytes or more): the fields
// our code uses (net_small.cpp, net_thread_step.cpp). Moved out of
// net_small.cpp in wip/net-r15.

#include "game/class_types.h"
#include "game/framework/thread_layout.h"
#include "game/net/skip_list_pair.h"
#include "watcom/skip_list.h"
#include "watcom/skip_list_nodes.h"
#include "watcom/value_skip_list.h"
#include "watcom/value_vector.h"
#include "watcom/value_vectors.h"
#include <cstddef>
#include <cstdint>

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

// The commands of one ExecuteStep, and all of them by step:
// WCValSkipListDict<unsigned long, WCPtrSortedVector<CExecuteType>>.
using ExecuteTypes = watcom::WCPtrSortedVector<CExecuteType>;
using ExecuteTypesDict = watcom::WCValSkipListDict<unsigned long, ExecuteTypes>;
using ExecuteTypesPair = ExecuteTypesDict::Pair;
using ExecuteTypesIterator = watcom::WCValSkipListDictIter<unsigned long, ExecuteTypes>;
using RequestVector = watcom::WCPtrOrderedVector<CRequestType>;
using AnnounceVector = watcom::WCPtrSortedVector<CAnnounceType>;
using AcknowledgeVector = watcom::WCPtrOrderedVector<CAcknowledgeType>;

// What the thread's Step waits for: a CWin32WaitableBag, built and destroyed
// by the framework's functions.
struct ThreadWaits {
    ThreadWaits();
    ~ThreadWaits() noexcept(false);
    ThreadWaits(const ThreadWaits&) = delete;
    ThreadWaits& operator=(const ThreadWaits&) = delete;

    framework::CWaitableBag* get() { return bag.get(); }
    framework::CWaitableBag* operator->() { return bag.get(); }

    msvc6::ObjectBytes<framework::CWaitableBag> bag;
};

// CNetThreadBase's own fields (net_thread_base.cpp; in this header so that
// the derived threads' constructors can declare its constructor).
#pragma pack(push, 1)
struct NetThreadBase : framework::CGameThread {
    NetThreadBase();                             // 0x46a000
    ~NetThreadBase() noexcept(false) override;   // 0x46a050; the handle part's slot 0: 0x46a020
    void OnStart() override;                     // slot 4: 0x46a090; CNetBounceThread's own, 0x46f6a0, only calls it

    NetSession* session;         // +0x44 the net session (CConsoleThread +0x9c)
    s3re::game::MessageQueue* to_net_queue;    // +0x48 logic -> net messages
    s3re::game::MessageQueue* from_net_queue;  // +0x4c net -> logic messages
    std::uint32_t game_counter;    // +0x50 CConsoleThread +0xb8
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(NetThreadBase, session) == 0x44);
static_assert(sizeof(void*) != 4 || offsetof(NetThreadBase, game_counter) == 0x50);

#pragma pack(push, 1)
// CNetThreadBase: +0x44 the session, +0x48 logic -> net messages (+0x24
// the queue's count), +0x4c net -> logic messages, +0x50 the game counter.
struct NetThread : NetThreadBase {
    NetThread();                             // 0x46a0d0
    ~NetThread() noexcept(false) override;   // 0x46a3c0; the handle part's slot 0: 0x46a390
    void OnStart() override;                 // slot 4: 0x46a710
    void OnExit() override;                  // slot 6: 0x46ab00
    std::uint32_t Step() override;           // slot 9: 0x46ab50

    std::uint32_t packets_received;  // +0x54 packets accepted from players
    std::uint32_t bytes_received;   // +0x58 their bytes
    std::uint32_t bytes_sent;       // +0x5c
    std::uint32_t bad_packets;      // +0x60 packets with a wrong CRC
    std::uint32_t bundles_sent;     // +0x64
    std::uint32_t requests;         // +0x68 counters of messages, for the debug log
    std::uint32_t announces;        // +0x6c
    std::uint32_t acknowledges;     // +0x70
    std::uint32_t duplicates;       // +0x74
    std::uint32_t misses;           // +0x78
    std::uint32_t unmatched;        // +0x7c
    std::uint32_t late_ticks;       // +0x80
    std::uint32_t tick_count;       // +0x84
    std::uint8_t debug_log;         // +0x88 network debug logging on
    std::uint8_t recording;         // +0x89 the game's -record option
    std::uint8_t playing;           // +0x8a the game's -play option
    std::uint8_t unk08b;
    std::uint32_t play_last_step;   // +0x8c -play: the event file's header value (its last step)
    std::uint32_t play_next_step;   // +0x90 -play: the ExecuteStep of the last packet played
    CEventFile* event_file;       // +0x94 the CEventFile
    framework::CLocalPlayer* local_player;  // +0x98 (a CGameLocalPlayer)
    std::uint32_t local_index;      // +0x9c the local player's index in the per-player arrays
    framework::CPlayer* host_player;  // +0xa0 the host's player record (OnNetNewHost; Step transfers when it or is_host
                                    //       is set)
    std::uint8_t is_host;           // +0xa4 we are the host (the log's "time server"): requests are handled locally,
                                    //       PostStatus sends 0 / 0 (was status_zero)
    std::uint8_t unk0a5[3];
    std::uint32_t host_index;       // +0xa8 the host's index (-1: none); PostStatus reports it (was status_player)
    ThreadWaits waits;  // +0xac what Step waits for
    ExecuteTypesDict execute_types;  // +0xc8 the commands per ExecuteStep (last.key at +0x140: the key it is searched
                                     //       with)
    RequestVector outgoing;  // +0x160 CRequestType*: requests to send, our announces not seen back yet
    RequestVector requests_sorted;  // +0x17c
    AnnounceVector pending;  // +0x198 sent, not yet acknowledged by everyone
    AcknowledgeVector acknowledge_vector;  // +0x1b4
    std::uint8_t sequence;          // +0x1d0 of the requests we send (OnLogicRequest counts it up)
    std::uint8_t unk1d1[3];
    std::uint32_t player_steps[kNetPlayers];  // +0x1d4 each player's current step (net)
    std::uint32_t last_step;        // +0x224 the last ExecuteStep
    std::int32_t ping_steps228;     // +0x228 clamp(2.4 * ping, 500, 6500) / 68 (SetTimesFromPing 0x46f100)
    std::int32_t ping_steps22c;     // +0x22c clamp(2.5 * ping, 500, 7000) / 68 (SetTimesFromPing)
    std::int32_t transfer_interval;  // +0x230 Step: after this many ms the step counts as changed
    std::uint32_t last_transfer;    // +0x234 Step: when it last transferred (ms)
    std::int32_t transfer_min;      // +0x238 Step: the shortest time between two transfers (ms)
    std::uint8_t step_changed;      // +0x23c the combined step changed
    std::uint8_t player_active[kNetPlayers];  // +0x23d per player: packets accepted from it
    std::uint8_t player_marks[kNetPlayers];   // +0x251 per player (MarkPlayerAndUpdate); packets then ignored
    std::uint8_t unk265[0x268 - 0x265];
    std::uint32_t player_times[kNetPlayers];  // +0x268 per player: when its last packet came (PostStatus: now - it)
    std::uint32_t player_misses[kNetPlayers];  // +0x2b8 per player: zeroed by every packet from it
    std::uint32_t silence_timeout;  // +0x308 ms, by GameSettings::ValueC8 (probably when a player counts as silent)
    std::uint8_t ttp_refused;       // +0x30c (log: "CurrentStep due to TTP not accepted")
    std::uint8_t unk30d[0x310 - 0x30d];
    std::uint32_t new_host_time;    // +0x310 OnNetNewHost: `now` when the host changed
    std::uint32_t max_execute_to[kNetPlayers];  // +0x314 per player: the step it may execute to (MaxExecuteTo)
    std::uint8_t max_execute_received[kNetPlayers];  // +0x364 per player: a MaxExecuteTo came
    std::uint32_t now;              // +0x378 the current time (ms; timeGetTime at each Step)
    std::uint32_t ping;             // +0x37c the measured ping time (ms; CNetThread::OnPingTimeReceived 0x46ec90)
    std::uint32_t average_ping[kNetPlayers];  // +0x380 per player: the average ping (OnPingTimeReceived 0x46ec90 writes it, PostStatus reports it; was status_steps)
    std::uint32_t ping_sum[kNetPlayers];      // +0x3d0 of the ring (OnPingTimeReceived)
    std::uint32_t ping_next[kNetPlayers];     // +0x420 the ring's next place
    std::uint32_t ping_ring[kNetPlayers][30];  // +0x470 per player: the last ping times
    std::uint32_t ping_count[kNetPlayers];    // +0xdd0 how many there are
    std::uint32_t bad_packet_times[kNetPlayers];  // +0xe20 per player: when a bad packet was last reported
    std::uint32_t last_overdue;     // +0xe70 CheckPlayersOverdue: when it last reported; set at the start
    std::uint32_t last_status;      // +0xe74 when PostStatus last posted
    std::uint32_t crc_table[256];   // +0xe78

    // <generated methods: python tools/class_methods.py gen>
    void BroadcastCorrectExecuteTo();
    void BundleNetDataClient(std::uint32_t arg2, const s3re::game::net::PingInfoMessage* arg3);
    void BundleNetDataServer(std::uint32_t id, const s3re::game::net::ExecuteToMessage* message, std::uint32_t withStatus, const s3re::game::net::PingInfoMessage* status);
    std::uint32_t CheckPlayersOverdue();
    s3re::game::net::NetThread* Construct();
    std::uint32_t CorrectExecuteTo(const s3re::game::net::ExecuteToMessage* message);
    std::uint32_t Crc32(const void* data, std::int32_t dwords);
    void FillPingInfo(s3re::game::net::PingInfoMessage* message);
    void InitCrcTable();
    void MarkPlayerAndUpdate(const std::uint8_t* packet);
    std::uint32_t MinActivePlayerStep();
    void OnMaxExecuteTo(const s3re::game::net::MaxExecuteToMessage* message, std::uint32_t player);
    void OnNetAcknowledge(const std::uint8_t* message, std::uint32_t player);
    void OnNetCurrentStep(const s3re::game::net::CurrentStepMessage* message, std::uint32_t player);
    void OnNetExecuteTo(const s3re::game::net::ExecuteToMessage* message);
    void OnNetNewHost(const s3re::game::net::NewHostMessage* arg2, std::uint32_t player);
    void OnPingTimeReceived(std::uint32_t player, std::uint32_t ping);
    void PassToLogic(const std::uint8_t* packet, std::uint32_t arg3);
    void PlayEventsFromFile();
    void PostStatus(const s3re::game::net::PingInfoMessage* message);
    void ProcessLogicMessages();
    void ReceivePackets();
    void ReportBadPacket(std::uint32_t index);
    void ReportSilentPlayers();
    void SendStepMessages();
    void SetTimesFromPing();
    void UpdatePlayerPresence();
    // </generated methods>
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(NetThread, to_net_queue) == 0x48);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, packets_received) == 0x54);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, bad_packets) == 0x60);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, session) == 0x44);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, debug_log) == 0x88);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, recording) == 0x89);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, event_file) == 0x94);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, local_player) == 0x98);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, local_index) == 0x9c);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, is_host) == 0xa4);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, host_index) == 0xa8);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, execute_types) == 0xc8);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, execute_types.last) == 0x140);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, outgoing) == 0x160);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, pending) == 0x198);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, player_steps) == 0x1d4);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, silence_timeout) == 0x308);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, ping_sum) == 0x3d0);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, crc_table) == 0xe78);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, waits) == 0xac);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, player_steps) == 0x1d4);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, last_step) == 0x224);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, transfer_interval) == 0x230);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, step_changed) == 0x23c);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, player_active) == 0x23d);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, player_marks) == 0x251);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, player_times) == 0x268);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, player_misses) == 0x2b8);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, ttp_refused) == 0x30c);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, now) == 0x378);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, ping_steps228) == 0x228);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, ping) == 0x37c);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, max_execute_to) == 0x314);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, max_execute_received) == 0x364);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, average_ping) == 0x380);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, bad_packet_times) == 0xe20);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, last_status) == 0xe74);
static_assert(sizeof(void*) != 4 || offsetof(NetThread, crc_table) == 0xe78);


// Net messages as the CNetThread members that take them read them (in
// this header so that their callers can declare those members):
// CorrectExecuteTo 0x46d820 (net_thread_correct_execute.cpp), SendToPlayerMask
// 0x46c6e0 (net_thread_send_mask.cpp), OnLogicCurrentStep 0x46c170
// (net_thread_tick_message.cpp).
#pragma pack(push, 1)
// A player's "max execute to" message.
struct MaxExecuteToMessage {
    std::uint8_t header[4];
    std::uint32_t execute_to;  // +0x04
    std::uint32_t step;        // +0x08
};
struct ExecuteToMessage {
    std::uint8_t header[4];
    std::uint32_t step;  // +4
};
// "I am the new host" (OnNetNewHost 0x46d6a0, which doesn't read it).
struct NewHostMessage {
    std::uint8_t header[4];
    std::uint32_t step;  // +4 the sender's last step
};
// A player's "current step" message (OnNetCurrentStep 0x46d610 reads +4).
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
// The ping information (FillPingInfo 0x46bfe0 writes it, PostStatus
// 0x46db40 passes it on to the logic).
struct PingTimes {
    std::uint16_t average_ping;
    std::uint16_t silence;  // ms since the player's last packet
};
struct PingInfoMessage {
    std::uint8_t header[4];
    PingTimes host;                  // +0x04 the host's (0 / 0 from the host itself)
    PingTimes players[kNetPlayers];  // +0x08 filled in by the host
};
static_assert(sizeof(PingInfoMessage) == 0x58);
static_assert(sizeof(MaxExecuteToMessage) == 12 && offsetof(MaxExecuteToMessage, step) == 8);
static_assert(sizeof(ExecuteToMessage) == 8 && sizeof(NewHostMessage) == 8 && sizeof(CurrentStepMessage) == 8);
static_assert(sizeof(NetMessageHead) == 12 && sizeof(TickMessage) == 8 && offsetof(TickMessage, value) == 4);
#pragma pack(pop)

// A packet as the thread puts it together: its messages are copied in as
// bytes, the checksum (the first dword) is made over the dwords behind it.
inline constexpr std::uint32_t kBundlePacketBytes = 0x9c40;
union BundlePacket {
    std::uint32_t dwords[kBundlePacketBytes / 4];
    std::uint8_t bytes[kBundlePacketBytes];
};
static_assert(offsetof(NetMessageHead, players) == 8);

}  // namespace s3re::game::net

#include "game/net/net_thread_methods.h"

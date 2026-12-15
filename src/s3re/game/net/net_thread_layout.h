#pragma once

// CNetThread (Dirk\Net.cpp; the in-game lockstep thread, base
// CNetThreadBase, its handle part at +4; 0x1278 bytes or more): the fields
// our code uses (net_small.cpp, net_thread_step.cpp). Moved out of
// net_small.cpp in wip/net-r15.

#include "game/class_types.h"
#include "watcom/vector_base.h"
#include <cstddef>
#include <cstdint>

namespace s3re::game::net {

inline constexpr int kNetPlayers = 20;  // the per-player arrays

#pragma pack(push, 1)
struct NetThread {
    std::uint32_t vtable;           // +0x00
    std::uint32_t handle_vtable;    // +0x04 the Win32 handle base
    std::uint8_t unk008[0x44 - 0x08];
    std::uint32_t session;          // +0x44 the CNetSession
    std::uint32_t to_net_queue;     // +0x48 logic -> net messages (a MessageQueue; +0x24 its count)
    std::uint32_t from_net_queue;   // +0x4c net -> logic messages (CNetThreadBase)
    std::uint8_t unk050[0x54 - 0x50];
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
    std::uint32_t event_file;       // +0x94 the CEventFile
    std::uint32_t local_player;     // +0x98 the DirectX::CLocalPlayer (slot 4: send to a net player, slot 5: pending
                                    //       packets, slot 7: receive)
    std::uint32_t local_index;      // +0x9c the local player's index in the per-player arrays
    std::uint32_t host_player;      // +0xa0 the host's player record (OnNetNewHost; Step transfers when it or is_host
                                    //       is set)
    std::uint8_t is_host;           // +0xa4 we are the host (the log's "time server"): requests are handled locally,
                                    //       PostStatus sends 0 / 0 (was status_zero)
    std::uint8_t unk0a5[3];
    std::uint32_t host_index;       // +0xa8 the host's index (-1: none); PostStatus reports it (was status_player)
    std::uint8_t bag[4];            // +0xac a Win32::CWin32WaitableBag (Step waits on it): its vtable
    std::uint8_t waitables[0x10];   // +0xb0 its list
    std::uint32_t link_allocator;   // +0xc0 the list's allocator
    std::uint8_t unk0c4[4];
    std::uint8_t execute_types[0x140 - 0xc8];  // +0xc8 WCValSkipListDict<unsigned long, WCPtrSortedVector<CExecuteType>>:
                                    //       the commands per ExecuteStep
    std::uint32_t execute_key;      // +0x140 the key it is searched with
    watcom::VectorBase execute_types_vector;  // +0x144 its value member
    watcom::VectorBase outgoing;    // +0x160 CRequestType*: requests to send, our announces not seen back yet
    watcom::VectorBase requests_sorted;  // +0x17c WCPtrSortedVector<CRequestType>
    watcom::VectorBase pending;     // +0x198 NetPendingPacket*: sent, not yet acknowledged by everyone
    watcom::VectorBase acknowledge_vector;  // +0x1b4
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
    std::uint32_t BroadcastCorrectExecuteTo();
    std::uint32_t BundleNetDataClient(std::uint32_t arg2, std::uint32_t arg3);
    std::uint32_t BundleNetDataServer(std::uint32_t id, const std::uint8_t* message, std::uint32_t withStatus, const std::uint8_t* status);
    std::uint32_t CheckPlayersOverdue();
    std::uint32_t Construct();
    std::uint32_t Crc32(std::uint32_t data, std::int32_t dwords);
    std::uint32_t FillPingInfo(std::uint32_t messageAddress);
    std::uint32_t InitCrcTable();
    std::uint32_t MarkPlayerAndUpdate(std::uint32_t packet);
    std::uint32_t MinActivePlayerStep();
    std::uint32_t OnExit();
    std::uint32_t OnMaxExecuteTo(std::uint32_t message, std::uint32_t player);
    std::uint32_t OnNetAcknowledge(const std::uint8_t* message, std::uint32_t player);
    std::uint32_t OnNetCurrentStep(std::uint32_t message, std::uint32_t player);
    std::uint32_t OnNetExecuteTo(const std::uint8_t* message);
    std::uint32_t OnNetNewHost(std::uint32_t arg2, std::uint32_t player);
    std::uint32_t OnPingTimeReceived(std::uint32_t player, std::uint32_t ping);
    void OnStart();
    std::uint32_t PassToLogic(std::uint32_t packet, std::uint32_t arg3);
    void PlayEventsFromFile();
    std::uint32_t PostStatus(std::uint32_t message);
    std::uint32_t ProcessLogicMessages();
    std::uint32_t ReceivePackets();
    std::uint32_t ReportBadPacket(std::uint32_t index);
    std::uint32_t ReportSilentPlayers();
    std::uint32_t ScalarDeletingDestructor(std::uint32_t flags);
    std::uint32_t SendStepMessages();
    std::uint32_t SetTimesFromPing();
    std::uint32_t Step();
    std::uint32_t UpdatePlayerPresence();
    // </generated methods>
};
#pragma pack(pop)
static_assert(offsetof(NetThread, to_net_queue) == 0x48);
static_assert(offsetof(NetThread, packets_received) == 0x54);
static_assert(offsetof(NetThread, bad_packets) == 0x60);
static_assert(offsetof(NetThread, session) == 0x44);
static_assert(offsetof(NetThread, debug_log) == 0x88);
static_assert(offsetof(NetThread, recording) == 0x89);
static_assert(offsetof(NetThread, event_file) == 0x94);
static_assert(offsetof(NetThread, local_player) == 0x98);
static_assert(offsetof(NetThread, local_index) == 0x9c);
static_assert(offsetof(NetThread, is_host) == 0xa4);
static_assert(offsetof(NetThread, host_index) == 0xa8);
static_assert(offsetof(NetThread, execute_key) == 0x140);
static_assert(offsetof(NetThread, outgoing) == 0x160);
static_assert(offsetof(NetThread, pending) == 0x198);
static_assert(offsetof(NetThread, player_steps) == 0x1d4);
static_assert(offsetof(NetThread, silence_timeout) == 0x308);
static_assert(offsetof(NetThread, ping_sum) == 0x3d0);
static_assert(offsetof(NetThread, crc_table) == 0xe78);
static_assert(offsetof(NetThread, bag) == 0xac);
static_assert(offsetof(NetThread, player_steps) == 0x1d4);
static_assert(offsetof(NetThread, last_step) == 0x224);
static_assert(offsetof(NetThread, transfer_interval) == 0x230);
static_assert(offsetof(NetThread, step_changed) == 0x23c);
static_assert(offsetof(NetThread, player_active) == 0x23d);
static_assert(offsetof(NetThread, player_marks) == 0x251);
static_assert(offsetof(NetThread, player_times) == 0x268);
static_assert(offsetof(NetThread, player_misses) == 0x2b8);
static_assert(offsetof(NetThread, ttp_refused) == 0x30c);
static_assert(offsetof(NetThread, now) == 0x378);
static_assert(offsetof(NetThread, ping_steps228) == 0x228);
static_assert(offsetof(NetThread, ping) == 0x37c);
static_assert(offsetof(NetThread, max_execute_to) == 0x314);
static_assert(offsetof(NetThread, max_execute_received) == 0x364);
static_assert(offsetof(NetThread, average_ping) == 0x380);
static_assert(offsetof(NetThread, bad_packet_times) == 0xe20);
static_assert(offsetof(NetThread, last_status) == 0xe74);
static_assert(offsetof(NetThread, crc_table) == 0xe78);

// CNetThreadBase's own fields (net_thread_base.cpp; in this header so that
// the derived threads' constructors can declare its constructor).
#pragma pack(push, 1)
struct NetThreadBase {
    std::uint32_t vtable;          // +0x00
    std::uint32_t handle_vtable;   // +0x04
    std::uint8_t unk08[0x44 - 0x08];
    std::uint32_t session;         // +0x44 the net session (CConsoleThread +0x9c)
    std::uint32_t to_net_queue;    // +0x48 logic -> net messages
    std::uint32_t from_net_queue;  // +0x4c net -> logic messages
    std::uint32_t game_counter;    // +0x50 CConsoleThread +0xb8
};
#pragma pack(pop)
static_assert(offsetof(NetThreadBase, session) == 0x44);
static_assert(offsetof(NetThreadBase, game_counter) == 0x50);

// Net messages as the CNetThread members that take them read them (in
// this header so that their callers can declare those members):
// CorrectExecuteTo 0x46d820 (net_thread_correct_execute.cpp), SendToPlayerMask
// 0x46c6e0 (net_thread_send_mask.cpp), OnLogicCurrentStep 0x46c170
// (net_thread_tick_message.cpp).
#pragma pack(push, 1)
struct ExecuteToMessage {
    std::uint8_t header[4];
    std::uint32_t step;  // +4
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
#pragma pack(pop)
static_assert(offsetof(NetMessageHead, players) == 8);

}  // namespace s3re::game::net

#include "game/net/net_thread_methods.h"

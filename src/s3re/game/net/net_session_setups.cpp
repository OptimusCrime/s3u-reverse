// CNetSession::SendPlayerSetups (0x004718b0; was Net_sub_4718b0; Dirk\Net.cpp,
// netb-r17): thiscall (closed) ret 4. Callers CNetSession::CloseJoining
// 0x471510 (with 1) and CNetSession::ReceiveSetupMessage 0x470e10 (the GameSetup handler).
//
// Builds one message with every player's setup and sends it to all players
// through the local player's record (+0xf8, slot 4: (to 0 = everybody,
// flags 1, packet, size)). A local DirkPlayer (0x49e8f0) receives
// each setup; under the game settings' lock (CLock(ReturnThis(
// &g_gameSettings))):
//   header (4 bytes): type 0x14 when `closed` (its low byte) is set, else
//     0x1a; byte 1 = 0; byte 2 = 0xff; byte 3 never written.
//   per player i < the settings' player count (the folded getter 0x49f540 on
//     the settings), a 24-byte entry: the setup copied (GameSettings::
//     PlayerSetup(i) 0x4351e0, operator= 0x49edf0); +0 the dword getter
//     0x618250 (setup +4); bytes +4 (getter +0x10), +5 = i, +6 (+0x14),
//     +7 (+0x5c), +8 (+0x64), +9 (byte +0x68), +0xa (Colour 0x49fec0); +0xb
//     never written; +0xc, +0x10, +0x14 from SavedValues 0x49fed0 (three
//     out pointers).
//   GameSettings::ClearSlotInfosRequested 0x4373b0; the lock left (before
//   the send; the count is read again after it).
// The size sent is 5 + 24 * count: one byte past the last entry.
// EAX: ~DirkPlayer's 0x49ec80.
//
// Known difference (docs/reimplementation_notes.md "Uninitialized stack
// data in general"; docs/known_differences.md): the header's byte 3,
// each entry's byte +0xb and the byte past the last entry are bytes of the
// original's frame it never writes, sent as they are; ours sends 0. The
// receiver (CNetSession::ReceiveSetupMessage 0x470e10) reads the entries' defined fields only
// (probably; the protocol carries them only as padding).

#include "game/framework/critical_section.h"
#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/framework/directx_drawer.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here.
namespace s3re::game {
std::uint8_t GetMemberByte68(const DirkPlayer* self);       // game/framework/folded_getters.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uint8_t kMessageClosed = 0x14;   // sent by CloseJoining
constexpr std::uint8_t kMessageSetups = 0x1a;
constexpr std::uint8_t kHeaderByte2 = 0xff;
constexpr framework::CPlayer* kSendToAll = nullptr;
constexpr std::uint32_t kSendGuaranteed = 1;
constexpr std::uint32_t kHeaderBytes = 4;
constexpr std::uint32_t kEntryBytes = 24;
constexpr std::uint32_t kSizeExtra = 5;         // the size sent: 5 + 24 * count
constexpr std::uint32_t kPacketBytes = 0x14110; // the original's frame room behind the setup

struct SetupEntry {
    std::uint32_t member4;  // +0x00
    std::uint8_t member10;  // +0x04
    std::uint8_t index;     // +0x05
    std::uint8_t member14;  // +0x06
    std::uint8_t member5c;  // +0x07
    std::uint8_t member64;  // +0x08
    std::uint8_t member68;  // +0x09
    std::uint8_t colour;    // +0x0a
    std::uint8_t unused0b;  // +0x0b never written
    std::uint32_t saved[3];  // +0x0c SavedValues
};
static_assert(sizeof(SetupEntry) == kEntryBytes);
// The message (the original's room for it: more entries than there are players).
struct SetupsPacket {
    std::uint8_t header[kHeaderBytes];
    SetupEntry entries[(kPacketBytes - kHeaderBytes) / kEntryBytes];
    std::uint8_t unused[(kPacketBytes - kHeaderBytes) % kEntryBytes];
};
static_assert(sizeof(SetupsPacket) == kPacketBytes);

std::int32_t PlayerCount() {
    return static_cast<std::int32_t>(g_gameSettings->PlayerCount());
}

// One player's entry.
void FillEntry(SetupEntry* entry, std::int32_t index) {
    DirkPlayer setup(*g_gameSettings->PlayerSetup(index));
    entry->member4 = setup.NetPlayerId();
    entry->member10 = static_cast<std::uint8_t>(setup.PlayerId());
    entry->index = static_cast<std::uint8_t>(index);
    entry->member14 = static_cast<std::uint8_t>(setup.Party());
    entry->member5c = static_cast<std::uint8_t>(setup.Type());
    entry->member64 = static_cast<std::uint8_t>(setup.Race());
    entry->member68 = setup.RaceLocked();
    entry->colour = static_cast<std::uint8_t>(setup.Colour());
    setup.SavedValues(&entry->saved[0], &entry->saved[1], &entry->saved[2]);
}

}  // namespace

S3RE_METHOD(0x004718b0, net::NetSession::SendPlayerSetups);

// Purpose: sends every player's setup (race, team, colour, ...) to all
// players in one message, probably so the joined players' game launch
// dialogs show the host's settings; with `closed` as the message that the
// session is closed for joining.
void net::NetSession::SendPlayerSetups(std::uint32_t closed) {
    SetupsPacket packet{};
    {
        const GameLock locked(&g_gameSettings->lock);
        packet.header[0] = (closed & 0xff) != 0 ? kMessageClosed : kMessageSetups;
        packet.header[1] = 0;
        packet.header[2] = kHeaderByte2;
        for (std::int32_t i = 0; i < PlayerCount(); ++i) {
            FillEntry(&packet.entries[i], i);
        }
        g_gameSettings->ClearSlotInfosRequested();
    }
    const std::uint32_t size = static_cast<std::uint32_t>(PlayerCount()) * kEntryBytes + kSizeExtra;
    local_player->Send(kSendToAll, kSendGuaranteed, &packet, size);
}

}  // namespace s3re::game

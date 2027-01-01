// Every player's setup sent to all (Dirk\Net.cpp).

#include "game/net/message_bytes.h"
#include "game/framework/critical_section.h"
#include "game/framework/local_player.h"
#include "game/class_types.h"
#include "game/framework/thread_layout.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint8_t kMessageClosed = 0x14;  // sent by CloseJoining
constexpr std::uint8_t kMessageSetups = 0x1a;
constexpr std::uint8_t kHeaderByte2 = 0xff;
constexpr framework::CPlayer* kSendToAll = nullptr;
constexpr std::uint32_t kHeaderBytes = 4;
constexpr std::uint32_t kEntryBytes = 24;
constexpr std::uint32_t kSizeExtra = 5;          // the size sent: 5 + 24 * count
constexpr std::uint32_t kPacketBytes = 0x14110;  // the original's room for it

struct SetupEntry {
    std::uint32_t member4;
    std::uint8_t member10;
    std::uint8_t index;
    std::uint8_t member14;
    std::uint8_t member5c;
    std::uint8_t member64;
    std::uint8_t member68;
    std::uint8_t colour;
    std::uint8_t unused0b;   // never written
    std::uint32_t saved[3];  // SavedValues
};
static_assert(sizeof(SetupEntry) == kEntryBytes);
// The message (the original's room for it: more entries than there are players).
struct SetupsPacket {
    std::uint8_t header[kHeaderBytes];
    SetupEntry entries[(kPacketBytes - kHeaderBytes) / kEntryBytes];
    std::uint8_t unused[(kPacketBytes - kHeaderBytes) % kEntryBytes];
};
static_assert(sizeof(SetupsPacket) == kPacketBytes);

std::int32_t PlayerCount() { return static_cast<std::int32_t>(g_gameSettings->PlayerCount()); }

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

// Sends every player's setup (race, team, colour, ...) to all players in one message, probably so the joined players'
// game launch dialogs show the host's settings; with `closed` as the message that the session is closed for joining.
void net::NetSession::SendPlayerSetups(bool closed) {
    SetupsPacket packet{};
    {
        const GameLock locked(&g_gameSettings->lock);
        packet.header[0] = closed ? kMessageClosed : kMessageSetups;
        packet.header[1] = 0;
        packet.header[2] = kHeaderByte2;
        for (std::int32_t i = 0; i < PlayerCount(); ++i) {
            FillEntry(&packet.entries[i], i);
        }
        g_gameSettings->ClearSlotInfosRequested();
    }
    const std::uint32_t size = static_cast<std::uint32_t>(PlayerCount()) * kEntryBytes + kSizeExtra;
    local_player->Send(kSendToAll, AsBytes(&packet, size));
}

}  // namespace s3re::game

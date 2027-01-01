// Small network types (Dirk\nethelp.cpp): the lobby's player-data message, the queues' entries and the event file's
// constructor.

#include "game/net/net_help_types.h"
#include "game/framework/thread_layout.h"
#include "game/net/net_help_layout.h"
#include "game/net/event_file_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <string>
#include <utility>

namespace s3re::game {

namespace {

using net::CAnnounceType;
using net::CExecuteType;
using net::CRequestType;

constexpr std::uint32_t kPlayerdataMessageId = 0;
constexpr std::int32_t kOffsetFlag = 0;
constexpr std::int32_t kOffsetValue4 = 0x10;
constexpr std::int32_t kOffsetValue5 = 0x14;
constexpr std::int32_t kOffsetClanPack = 0x18;
constexpr std::int32_t kOffsetText = 0x1c;

constexpr int kPlayers = 20;  // CAnnounceType's flag and counter arrays
constexpr std::uint32_t kEventFileMagic = 0x47832443u;

// The fields of the announce and acknowledge packets that the entries compare (net_thread_announce.cpp).
constexpr std::size_t kPacketSender = 4;
constexpr std::size_t kPacketSequence = 5;
constexpr std::size_t kPacketStep = 6;  // the ExecuteStep (unaligned dword)

std::uint32_t PacketStep(const std::uint8_t* packet) {
    std::uint32_t step;
    std::memcpy(&step, packet + kPacketStep, sizeof(step));
    return step;
}

std::uint32_t ReadDwordAt(framework::CLMGeneric* message, std::int32_t offset) { return (message)->ReadDword(&offset); }

}  // namespace

// --- The player-data message: a flag, five values, the clan pack, the text

// Builds the message with a player's data, or from received bytes.
lobby::CLMPlayerdata::CLMPlayerdata(std::uint32_t flag, std::uint32_t v1, std::uint32_t v2, std::uint32_t v3,
                                    std::uint32_t v4, std::uint32_t v5, std::uint32_t clanPack, const std::string* text)
    : CLMGeneric(kPlayerdataMessageId) {
    for (const std::uint32_t value : {flag & 0xff, v1, v2, v3, v4, v5, clanPack}) {
        WriteDword(value);
    }
    WriteString(text);
    DebugLog(texts::kClanPackLog, clanPack, text->c_str());
}

lobby::CLMPlayerdata::CLMPlayerdata(const void* data, std::uint32_t size) : CLMGeneric(data, size, 0) {}

// Reads the player-data message's flag (its first value).
std::uint32_t CLMPlayerdata_IsFlagSet(s3re::game::framework::CLMGeneric* self) {
    return ReadDwordAt(self, kOffsetFlag) != 0 ? 1 : 0;
}

// Read the player-data message's fifth and sixth values.
std::uint32_t CLMPlayerdata_Value4(s3re::game::framework::CLMGeneric* self) { return ReadDwordAt(self, kOffsetValue4); }
std::uint32_t CLMPlayerdata_Value5(s3re::game::framework::CLMGeneric* self) { return ReadDwordAt(self, kOffsetValue5); }

// Reads the player-data message's clan pack value.
std::uint32_t CLMPlayerdata_ClanPack(s3re::game::framework::CLMGeneric* self) {
    return ReadDwordAt(self, kOffsetClanPack);
}

// Reads the player-data message's text.
std::string CLMPlayerdata_Text(s3re::game::framework::CLMGeneric* self) {
    std::int32_t offset = kOffsetText;
    return self->ReadString(&offset);
}

// --- The queues' entries

namespace net {

// A request with the packet it owns.
CRequestType::CRequestType(PacketBytes packet, std::uint32_t sent_time)
    : packet(std::move(packet)), sender(this->packet[4]), sequence(this->packet[5]), sent_time(sent_time) {}

// Only the packet's two key bytes, for looking one up.
CRequestType::CRequestType(std::uint32_t sender, std::uint32_t sequence) : sender(sender), sequence(sequence) {}

}  // namespace net

// Requests are equal when both packet bytes are.
bool net::CRequestType::operator==(const CRequestType& other) const {
    return sender == other.sender && sequence == other.sequence;
}

// Ordering of the announcement list (by the dword, then the two bytes; unsigned).
bool net::CAnnounceType::operator<(const CAnnounceType& other) const {
    const std::uint8_t* const a = data.get();
    const std::uint8_t* const b = other.data.get();
    if (PacketStep(a) != PacketStep(b)) {
        return PacketStep(a) < PacketStep(b);
    }
    if (a[kPacketSender] != b[kPacketSender]) {
        return a[kPacketSender] < b[kPacketSender];
    }
    return a[kPacketSequence] < b[kPacketSequence];
}

// Equality of the announcement list's entries.
bool net::CAnnounceType::operator==(const CAnnounceType& other) const {
    const std::uint8_t* const a = data.get();
    const std::uint8_t* const b = other.data.get();
    return PacketStep(a) == PacketStep(b) && a[kPacketSender] == b[kPacketSender] &&
           a[kPacketSequence] == b[kPacketSequence];
}

// Equality and ordering (signed) of the execution list's keys.
bool net::CExecuteType::operator==(const CExecuteType& other) const {
    return sender == other.sender && sequence == other.sequence;
}
bool net::CExecuteType::operator<(const CExecuteType& other) const {
    return sender != other.sender ? sender < other.sender : sequence < other.sequence;
}

// Equality of the acknowledgement list's entries (two bytes).
bool net::CAcknowledgeType::operator==(const CAcknowledgeType& other) const {
    const std::uint8_t* const a = packet.get();
    const std::uint8_t* const b = other.packet.get();
    return a[kPacketSender] == b[kPacketSender] && a[kPacketSequence] == b[kPacketSequence];
}

// --- CAnnounceType

// Starts tracking a sent packet: players not in the game count as having acknowledged it.
net::CAnnounceType::CAnnounceType(PacketBytes data, std::uint32_t time, const std::uint8_t* present)
    : data(std::move(data)), resends{}, sent_time(time) {
    for (int i = 0; i < kPlayers; ++i) {
        acknowledged[i] = present[i] != 0 ? 0 : 1;
    }
}

// Notes a player's acknowledgement; true when every player has.
bool net::CAnnounceType::Acknowledge(std::uint32_t player) {
    acknowledged[player] = 1;  // the index is not checked
    for (int i = 0; i < kPlayers; ++i) {
        if (acknowledged[i] == 0) {
            return false;
        }
    }
    return true;
}

// Whether a player acknowledged the packet.
bool net::CAnnounceType::IsAcknowledged(std::uint32_t player) const { return acknowledged[player] != 0; }

// Counts one more resend of the packet to a player.
void net::CAnnounceType::CountResend(std::uint32_t player) { ++resends[player]; }

// How often the packet was resent to a player.
std::uint32_t net::CAnnounceType::Resends(std::uint32_t player) const { return resends[player]; }

// When the packet was sent.
std::uint32_t net::CAnnounceType::GetSentTime() const { return sent_time; }

// The configuration's detach flags.
std::uint32_t GameConfig::GetDetachFlags() const { return detach_flags; }

// --- CEventFile

// Constructor of the `-record` / `-play` event file.
net::CEventFile::CEventFile() {
    buffer = nullptr;
    header[0] = kEventFileMagic;
    header[1] = 0;
}

// Destructor of the event file (closes the stream).
net::CEventFile::~CEventFile() noexcept(false) = default;

S3RE_METHOD(0x0049ca80, lobby::CLMPlayerdata::CLMPlayerdata);
S3RE_METHOD(0x0049cb70, lobby::CLMPlayerdata::CLMPlayerdata);
S3RE_FUNCTION(0x0049cba0, CLMPlayerdata_IsFlagSet);
S3RE_FUNCTION(0x0049cbc0, CLMPlayerdata_Value4);
S3RE_FUNCTION(0x0049cbe0, CLMPlayerdata_Value5);
S3RE_FUNCTION(0x0049cc00, CLMPlayerdata_ClanPack);
S3RE_FUNCTION(0x0049cc20, CLMPlayerdata_Text);
S3RE_METHOD(0x0049d760, net::CRequestType::CRequestType);
S3RE_METHOD(0x0049d7b0, net::CRequestType::CRequestType);
S3RE_METHOD(0x0049d7f0, net::CRequestType::operator==);
S3RE_METHOD(0x0049d900, net::CAnnounceType::operator<);
S3RE_METHOD(0x0049d940, net::CAnnounceType::operator==);
S3RE_METHOD(0x0049d990, net::CExecuteType::operator==);
S3RE_METHOD(0x0049d9c0, net::CExecuteType::operator<);
S3RE_METHOD(0x0049d9f0, net::CAcknowledgeType::operator==);
S3RE_METHOD(0x0049d820, net::CAnnounceType::CAnnounceType);
S3RE_METHOD(0x0049d890, net::CAnnounceType::Acknowledge);
S3RE_METHOD(0x0049d8c0, net::CAnnounceType::IsAcknowledged);
S3RE_METHOD(0x0049d8d0, net::CAnnounceType::CountResend);
S3RE_METHOD(0x0049d8e0, net::CAnnounceType::Resends);
S3RE_METHOD(0x0049d8f0, net::CAnnounceType::GetSentTime);
S3RE_METHOD(0x0049da20, net::CEventFile::CEventFile);
S3RE_METHOD(0x0049dab0, net::CEventFile::~CEventFile);

}  // namespace s3re::game

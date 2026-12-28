#pragma once

// The messages of Windows' DirectPlay as records: bytes to records and back, for network games with
// the original game (docs/original_network_plan.md, stage 1). No sockets, no threads; the user is
// directplay_transport.cpp. Checked with packets recorded from Windows' DirectPlay
// (tools/check_directplay_messages.py).
//
// Written from Microsoft's [MC-DPL4CS], revision 20.0; "CS" with a number is a section of it,
// "question" with a number an open one of the plan.
//
// Records hold numbers and texts as they are on the wire: also the fields the specification calls
// undefined or ignored, so that reading and writing gives the same bytes. Those are named
// `undefined_...` where Windows is known to send what happens to be in memory, and `ignored_...`
// where the receiver must not look. Whoever makes a message leaves them at their defaults.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace s3re::host::directplay {

using Bytes = std::vector<std::uint8_t>;
// 16 bytes as they are sent, which is also how a Guid lies in memory (game/framework/guid.h).
using Id16 = std::array<std::uint8_t, 16>;
// A text without its closing zero; none: offset or length 0 in the message.
using Text = std::optional<std::u16string>;

// CS 2.2.6. The others (groups, secure sessions, split messages, voice, chat) are refused.
enum class Command : std::uint16_t {
    SessionFound = 1,         // ENUMSESSIONSREPLY
    FindSessions = 2,         // ENUMSESSIONS
    ListPlayers = 4,          // ENUMPLAYER
    RequestId = 5,            // REQUESTPLAYERID
    IdAnswer = 7,             // REQUESTPLAYERREPLY
    PlayerCreated = 8,        // CREATEPLAYER
    PlayerDeleted = 11,       // DELETEPLAYER
    PlayerDataChanged = 15,   // PLAYERDATACHANGED
    JoinRequest = 19,         // ADDFORWARDREQUEST
    Ping = 22,                // PING
    PingAnswer = 23,          // PINGREPLY
    YouAreDead = 24,          // YOUAREDEAD
    SessionChanged = 26,      // SESSIONDESCCHANGED
    JoinRefused = 36,         // ADDFORWARDREPLY
    SessionPlayers = 41,      // SUPERENUMPLAYERSREPLY
    ComputerJoined = 46,      // ADDFORWARD
    ComputerJoinedSeen = 47,  // ADDFORWARDACK
    NewHost = 53,             // IAMNAMESERVER
    PlayerVerified = 56,      // CREATEPLAYERVERIFY
};

// Flags of a player (CS 2.2.2); bit 3 means something only to the sender.
inline constexpr std::uint32_t kPlayerSystem = 0x1;
inline constexpr std::uint32_t kPlayerHost = 0x2;
inline constexpr std::uint32_t kPlayerInGroup = 0x4;  // (CS: set for system players; question 7)
inline constexpr std::uint32_t kPlayerLocal = 0x8;
// Flags of a search (CS 2.2.29).
inline constexpr std::uint32_t kFindAvailable = 0x1;
inline constexpr std::uint32_t kFindAll = 0x2;
inline constexpr std::uint32_t kFindPasswordRequired = 0x40;

inline constexpr std::uint16_t kDialectDirectX9 = 14;  // (question 8: which one to claim)

// An Internet address as Windows keeps it in memory (sockaddr_in, CS 2.2.1), 16 bytes.
struct SocketAddress {
    std::uint16_t family = 2;
    std::uint16_t port = 0;              // sent with its high byte first
    std::array<std::uint8_t, 4> ip{};    // 1.2.3.4 is {1, 2, 3, 4}; zeros: the address the packet came from
    std::array<std::uint8_t, 8> ignored_padding{};
    bool operator==(const SocketAddress&) const = default;
};

// The first 20 bytes of a packet: its size (reckoned when written), what it is, and the sender's TCP port.
struct ProviderHeader {
    std::uint16_t token = kFromComputer;
    SocketAddress sender;
    bool operator==(const ProviderHeader&) const = default;

    static constexpr std::uint16_t kFromComputer = 0xfab;
    static constexpr std::uint16_t kToForward = 0xcab;
    static constexpr std::uint16_t kFromServer = 0xbab;
};

// The data a player has at Windows' TCP/IP service provider: 32 bytes (CS 2.2.2).
struct PlayerAddresses {
    SocketAddress stream;    // TCP
    SocketAddress datagram;  // UDP
    bool operator==(const PlayerAddresses&) const = default;
};
Bytes ProviderDataOf(const PlayerAddresses& addresses);
std::optional<PlayerAddresses> AddressesOf(std::span<const std::uint8_t> provider_data);  // none: not 32 bytes

// DPSESSIONDESC2 (CS 2.2.5), 80 bytes. The name and the password follow in the message itself.
struct Session {
    std::uint32_t flags = 0;
    Id16 instance{};
    Id16 application{};
    std::uint32_t max_players = 0;
    std::uint32_t current_players = 0;
    std::uint32_t undefined_name = 0;      // pointers, which Windows doesn't clear (CS notes 7 and 8; question 7)
    std::uint32_t undefined_password = 0;
    std::uint32_t id_key = 0;              // Reserved1: player ids are combined with it (CS 3.2.5.4)
    std::uint32_t reserved = 0;
    std::array<std::uint32_t, 4> user{};
    bool operator==(const Session&) const = default;
};

// DPLAYI_PACKEDPLAYER (CS 2.2.2): one player, in the messages about a single one.
struct PackedPlayer {
    std::uint32_t flags = 0;
    std::uint32_t id = 0;
    std::uint32_t system_player = 0;  // its computer's
    std::uint32_t version = kDialectDirectX9;
    std::uint32_t parent = 0;         // groups only
    Text short_name;
    Text long_name;
    Bytes provider_data;
    Bytes data;
    std::vector<std::uint32_t> members;  // groups only
    bool operator==(const PackedPlayer&) const = default;
};

// DPLAYI_SUPERPACKEDPLAYER (CS 2.2.3): the same in the list of all players.
struct SuperPackedPlayer {
    std::uint32_t flags = 0;
    std::uint32_t id = 0;
    std::uint32_t version_or_system_player = 0;  // a system player's version, any other one's system player
    Text short_name;
    Text long_name;
    Bytes data;
    Bytes provider_data;
    std::vector<std::uint32_t> members;  // groups only, as the next two
    std::optional<std::uint32_t> parent;
    std::vector<std::uint32_t> shortcuts;
    // The mask of what is present, when it isn't the one we would write: a count in more bytes than it
    // needs, or bits without a meaning. 0: the usual one.
    std::uint32_t unusual_mask = 0;
    bool operator==(const SuperPackedPlayer&) const = default;
};

// ---------------------------------------------------------------------------
// The messages
// ---------------------------------------------------------------------------

struct SessionFound {  // [1], CS 2.2.30
    static constexpr Command kCommand = Command::SessionFound;
    Session session;
    Text name;
    bool operator==(const SessionFound&) const = default;
};
struct FindSessions {  // [2], CS 2.2.29
    static constexpr Command kCommand = Command::FindSessions;
    Id16 application{};
    std::uint32_t flags = 0;
    Text password;  // (question 3: none or an empty one)
    bool operator==(const FindSessions&) const = default;
};
struct ListPlayers {  // [4], CS 2.2.27
    static constexpr Command kCommand = Command::ListPlayers;
    bool operator==(const ListPlayers&) const = default;
};
struct RequestId {  // [5], CS 2.2.49
    static constexpr Command kCommand = Command::RequestId;
    std::uint32_t flags = 0;
    bool operator==(const RequestId&) const = default;
};
struct IdAnswer {  // [7], CS 2.2.50
    static constexpr Command kCommand = Command::IdAnswer;
    std::uint32_t id = 0;
    std::array<std::uint8_t, 24> security{};  // of secure sessions, which we don't have
    Text security_provider;
    Text cryptography_provider;
    std::uint32_t result = 0;  // an HRESULT
    bool operator==(const IdAnswer&) const = default;
};
struct PlayerCreated {  // [8], CS 2.2.21
    static constexpr Command kCommand = Command::PlayerCreated;
    std::uint32_t ignored_to = 0;
    std::uint32_t id = 0;
    std::uint32_t ignored_group = 0;
    std::uint32_t ignored_password = 0;
    PackedPlayer player;
    // "Reserved" 2 and 4 bytes behind the player; read as none when they aren't there (question 7).
    std::optional<std::array<std::uint8_t, 6>> ignored_end = std::array<std::uint8_t, 6>{};
    bool operator==(const PlayerCreated&) const = default;
};
struct PlayerVerified {  // [56], CS 2.2.22: the same bytes. To be treated as [8]
    static constexpr Command kCommand = Command::PlayerVerified;
    PlayerCreated created;
    bool operator==(const PlayerVerified&) const = default;
};
struct PlayerDeleted {  // [11], CS 2.2.25
    static constexpr Command kCommand = Command::PlayerDeleted;
    std::uint32_t ignored_to = 0;
    std::uint32_t id = 0;
    std::uint32_t ignored_group = 0;
    std::uint32_t ignored_create = 0;
    std::uint32_t ignored_password = 0;
    bool operator==(const PlayerDeleted&) const = default;
};
struct PlayerDataChanged {  // [15], CS 2.2.44
    static constexpr Command kCommand = Command::PlayerDataChanged;
    std::uint32_t ignored_to = 0;
    std::uint32_t id = 0;
    Bytes data;
    bool operator==(const PlayerDataChanged&) const = default;
};
struct JoinRequest {  // [19], CS 2.2.11
    static constexpr Command kCommand = Command::JoinRequest;
    std::uint32_t to = 0;
    std::uint32_t id = 0;
    std::uint32_t ignored_group = 0;
    PackedPlayer player;
    Text password;
    std::uint32_t last = 0;  // CS: the tick count; Wine: Session::id_key (question 4)
    bool operator==(const JoinRequest&) const = default;
};
struct Ping {  // [22], CS 2.2.42
    static constexpr Command kCommand = Command::Ping;
    std::uint32_t from = 0;
    std::uint32_t ticks = 0;
    bool operator==(const Ping&) const = default;
};
struct PingAnswer {  // [23], CS 2.2.43
    static constexpr Command kCommand = Command::PingAnswer;
    std::uint32_t from = 0;
    std::uint32_t ticks = 0;  // the question's
    bool operator==(const PingAnswer&) const = default;
};
struct YouAreDead {  // [24], CS 2.2.55
    static constexpr Command kCommand = Command::YouAreDead;
    bool operator==(const YouAreDead&) const = default;
};
struct SessionChanged {  // [26], CS 2.2.51
    static constexpr Command kCommand = Command::SessionChanged;
    std::uint32_t to = 0;
    Session session;
    Text name;
    Text password;
    bool operator==(const SessionChanged&) const = default;
};
struct JoinRefused {  // [36], CS 2.2.10
    static constexpr Command kCommand = Command::JoinRefused;
    std::uint32_t result = 0;  // an HRESULT
    bool operator==(const JoinRefused&) const = default;
};
struct SessionPlayers {  // [41], CS 2.2.53
    static constexpr Command kCommand = Command::SessionPlayers;
    Session session;
    Text name;
    Text password;
    std::vector<SuperPackedPlayer> players;
    std::vector<SuperPackedPlayer> groups;
    // CS note 9: uninitialized in the old form of this message [3]. Here it counts records; if Windows
    // sends rubbish here too, such a message is refused (question 7).
    std::vector<SuperPackedPlayer> shortcuts;
    bool operator==(const SessionPlayers&) const = default;
};
struct ComputerJoined {  // [46], CS 2.2.8
    static constexpr Command kCommand = Command::ComputerJoined;
    std::uint32_t to = 0;
    std::uint32_t id = 0;
    std::uint32_t group = 0;
    std::uint32_t ignored_password = 0;
    PackedPlayer player;
    bool operator==(const ComputerJoined&) const = default;
};
struct ComputerJoinedSeen {  // [47], CS 2.2.9
    static constexpr Command kCommand = Command::ComputerJoinedSeen;
    std::uint32_t id = 0;
    bool operator==(const ComputerJoinedSeen&) const = default;
};
struct NewHost {  // [53], CS 2.2.33
    static constexpr Command kCommand = Command::NewHost;
    std::uint32_t to = 0;
    std::uint32_t host = 0;
    std::uint32_t flags = 0;
    Bytes provider_data;
    bool operator==(const NewHost&) const = default;
};

using Body = std::variant<SessionFound, FindSessions, ListPlayers, RequestId, IdAnswer, PlayerCreated, PlayerDeleted,
                          JoinRequest, Ping, PingAnswer, YouAreDead, SessionChanged, JoinRefused, SessionPlayers,
                          ComputerJoined, ComputerJoinedSeen, NewHost, PlayerVerified, PlayerDataChanged>;

struct Message {
    ProviderHeader header;
    std::uint16_t dialect = kDialectDirectX9;
    Body body;
    bool operator==(const Message&) const = default;
};

// What the game sends, not DirectPlay: over TCP behind a provider header, over UDP without (CS 2.2.45).
struct GameData {
    ProviderHeader header;  // TCP only
    std::uint32_t from = 0;
    std::uint32_t to = 0;  // 0: everybody
    Bytes data;
    bool operator==(const GameData&) const = default;
};

// ---------------------------------------------------------------------------
// Reading
// ---------------------------------------------------------------------------

enum class Refusal : std::uint8_t {
    None,
    TooShort,        // the packet ends inside a field
    WrongToken,      // no provider header
    WrongSize,       // the size in the header isn't the packet's, or can't be
    NotDirectPlay,   // no 'play' where it belongs
    UnknownCommand,  // a message we don't need: to be ignored
    WrongRecordSize,  // a session's or player's own size isn't what the specification demands
    WrongOffset,     // points outside of the packet or into its fixed part
    WrongLength,     // a block or count larger than what is left
    WrongText,       // no closing zero, or not at the end of its length
};
const char* Describe(Refusal refusal);

// A record or the reason why there is none. Nothing read allocates more than a small multiple of the
// packet's own size.
template <class Record>
struct Reading {
    std::optional<Record> record;
    Refusal refusal = Refusal::None;
    std::size_t place = 0;  // the byte of the packet where reading stopped, when refused
    std::uint16_t command = 0;  // the message's number, also of one we don't know
    // Writing the record gives this packet again. If not, the packet has its parts in another order or
    // bytes no field covers (behind the end, in gaps): the specification allows it, so the record
    // holds, but the packet deserves a line in the log (question 7).
    bool exact = false;
};

// How long the packet at the start of a TCP stream is.
struct PacketLength {
    std::size_t size = 0;  // 0: not known yet, when nothing is refused
    Refusal refusal = Refusal::None;  // the stream is no longer in step: close it
};
PacketLength LengthOfPacket(std::span<const std::uint8_t> stream);
inline constexpr std::size_t kMaxPacketSize = (1u << 20) - 1;

// Whether a packet, of either kind, is a message (else the game's data): 'play' at byte 20. CS 3.1.5 says
// byte 8, but 3.1.4.16.2, the header's size and its own examples say 20. The game's data that looks like
// one would have to be sent wrapped ([25], CS 2.2.47), which we don't do.
bool IsMessage(std::span<const std::uint8_t> packet);

// Each takes one whole packet.
Reading<Message> ReadMessage(std::span<const std::uint8_t> packet);
Reading<GameData> ReadStreamData(std::span<const std::uint8_t> packet);
Reading<GameData> ReadDatagramData(std::span<const std::uint8_t> packet);

// ---------------------------------------------------------------------------
// Writing. Empty when the packet would be larger than kMaxPacketSize. A text ends at its first zero.
// ---------------------------------------------------------------------------

Bytes WriteMessage(const Message& message);
Bytes WriteStreamData(const GameData& data);
Bytes WriteDatagramData(const GameData& data);

}  // namespace s3re::host::directplay

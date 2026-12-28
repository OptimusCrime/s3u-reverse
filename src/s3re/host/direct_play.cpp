// Our own DirectPlay, for the 64-bit build (64-bit Windows has none) and
// later for other systems: what the game uses of IDirectPlay4A and
// IDirectPlayLobby3A (game/framework/direct_play.h), over TCP/IP.
//
// It does not talk to Windows' DirectPlay: every player of a session needs
// this layer. How it works:
//   - Every computer of a session has a TCP connection to every other one, as
//     DirectPlay's peer-to-peer sessions do. Messages of one sender arrive in
//     their order; all are guaranteed.
//   - The session's host answers searches on a UDP port (the first free one
//     of kSearchPorts); a search goes to the address the player typed, or to
//     the whole local network.
//   - Joining: the new computer asks the host over TCP, gets a computer number
//     and the other computers' addresses, and connects to each of them. Each
//     sends its own players; Open returns when all have.
//   - When the host's computer leaves, the one with the lowest number becomes
//     the host (DPSESSION_MIGRATEHOST) and its player gets DPSYS_HOST.
//   - A thread per DirectPlay object receives, answers and searches. The
//     game's threads only take messages out of the queue.
//
// The results and system messages follow Windows' DirectPlay; the test
// OwnDirectPlay_MatchesWindows runs both through the same script.
//
// S3RE_NETWORK_RELAY=HOST[:PORT] (off by default): no port is opened; every
// connection goes out to a relay (our Go server, tools/lobby_server/relay),
// which joins them in pairs. A computer's address is then the relay's number
// for it, in Address::ip with port 0; the rest works as with direct
// connections. Protocol: docs/network_layer.md, "The relay".
//
// S3RE_NETWORK_LOOPBACK=1 keeps everything on this computer (127.0.0.1), for
// the checks that run several games here.

#include "host/direct_play.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "game/framework/direct_play.h"
#include "game/framework/guid.h"
#include "game/framework/running_session.h"
#include "game/tables.h"
#include "log.h"
#include "platform/sockets.h"
#include "system/environment_variables.h"
#include "system/program.h"
#include "system/threads.h"

namespace s3re::host {

namespace {

using game::framework::CGameNetSession;
using game::framework::DirectPlay4;
using game::framework::DirectPlayLobby3;
using game::framework::DirectPlayName;
using game::framework::Guid;
using game::framework::IUnknownVirtuals;
using game::framework::SessionDescription;
using platform::Socket;
using Address = platform::NetAddress;
using Clock = std::chrono::steady_clock;
using std::chrono::milliseconds;

// ---------------------------------------------------------------------------
// DirectPlay's numbers (dplay.h)
// ---------------------------------------------------------------------------

constexpr std::int32_t DirectPlayError(std::uint32_t code) { return static_cast<std::int32_t>(0x88770000u | code); }

constexpr std::int32_t kOk = 0;                                      // DP_OK
constexpr std::int32_t kAlreadyInitialized = DirectPlayError(5);     // DPERR_ALREADYINITIALIZED
constexpr std::int32_t kAccessDenied = DirectPlayError(10);          // DPERR_ACCESSDENIED
constexpr std::int32_t kBufferTooSmall = DirectPlayError(30);        // DPERR_BUFFERTOOSMALL
constexpr std::int32_t kCantCreatePlayer = DirectPlayError(60);      // DPERR_CANTCREATEPLAYER
constexpr std::int32_t kInvalidPlayer = DirectPlayError(150);        // DPERR_INVALIDPLAYER
constexpr std::int32_t kNoConnection = DirectPlayError(170);         // DPERR_NOCONNECTION
constexpr std::int32_t kNoMessages = DirectPlayError(190);           // DPERR_NOMESSAGES
constexpr std::int32_t kNoSessions = DirectPlayError(220);           // DPERR_NOSESSIONS
constexpr std::int32_t kUnavailable = DirectPlayError(250);          // DPERR_UNAVAILABLE
constexpr std::int32_t kUninitialized = DirectPlayError(320);        // DPERR_UNINITIALIZED
constexpr std::int32_t kNoNewPlayers = DirectPlayError(330);         // DPERR_NONEWPLAYERS
constexpr std::int32_t kInvalidPassword = DirectPlayError(340);      // DPERR_INVALIDPASSWORD
constexpr std::int32_t kNotLobbied = DirectPlayError(1070);          // DPERR_NOTLOBBIED
constexpr std::int32_t kGeneric = static_cast<std::int32_t>(0x80004005);        // DPERR_GENERIC
constexpr std::int32_t kInvalidParams = static_cast<std::int32_t>(0x80070057);  // DPERR_INVALIDPARAMS
constexpr std::int32_t kUnsupported = static_cast<std::int32_t>(0x80004001);    // DPERR_UNSUPPORTED
constexpr std::int32_t kNoInterface = static_cast<std::int32_t>(0x80004002);    // DPERR_NOINTERFACE

// DPSESSION_*.
constexpr std::uint32_t kSessionNewPlayersDisabled = 0x1;
constexpr std::uint32_t kSessionMigrateHost = 0x4;
constexpr std::uint32_t kSessionJoinDisabled = 0x20;
constexpr std::uint32_t kSessionPrivate = 0x200;
constexpr std::uint32_t kSessionPasswordRequired = 0x400;
// DPOPEN_*.
constexpr std::uint32_t kOpenJoin = 1;
constexpr std::uint32_t kOpenCreate = 2;
// DPENUMSESSIONS_*.
constexpr std::uint32_t kListAll = 0x2;
constexpr std::uint32_t kListAsync = 0x10;
constexpr std::uint32_t kListStopAsync = 0x20;
constexpr std::uint32_t kListPasswordRequired = 0x40;
constexpr std::uint32_t kListTimedOut = 1;  // DPESC_TIMEDOUT
// DPENUMPLAYERS_*, DPCONNECTION_DIRECTPLAY, DPGET_LOCAL / DPSET_LOCAL.
constexpr std::uint32_t kPlayersOfSession = 0x80;
constexpr std::uint32_t kConnectionDirectPlay = 1;
constexpr std::uint32_t kLocalData = 1;
// DPRECEIVE_*.
constexpr std::uint32_t kReceiveToPlayer = 0x2;
constexpr std::uint32_t kReceiveFromPlayer = 0x4;
constexpr std::uint32_t kReceivePeek = 0x8;
// DPSYS_* and DPPLAYERTYPE_PLAYER; DPID_SYSMSG and DPID_ALLPLAYERS.
constexpr std::uint32_t kSystemCreatePlayer = 0x3;
constexpr std::uint32_t kSystemDestroyPlayer = 0x5;
constexpr std::uint32_t kSystemSessionLost = 0x31;
constexpr std::uint32_t kSystemHost = 0x101;
constexpr std::uint32_t kSystemSetPlayerData = 0x102;
constexpr std::uint32_t kSystemSetSession = 0x104;
constexpr std::uint32_t kPlayerTypePlayer = 1;
constexpr std::uint32_t kPlayerLocal = 0x8;  // DPPLAYER_LOCAL
constexpr std::uint32_t kSystemPlayer = 0;
constexpr std::uint32_t kAllPlayers = 0;

using ListSessions = std::int32_t(__stdcall*)(const SessionDescription* session, std::uint32_t* timeout,
                                              std::uint32_t flags, void* context);
using ListPlayers = std::int32_t(__stdcall*)(std::uint32_t id, std::uint32_t type, const DirectPlayName* name,
                                             std::uint32_t flags, void* context);
using ListConnections = std::int32_t(__stdcall*)(const Guid* provider, const void* connection, std::uint32_t size,
                                                 const DirectPlayName* name, std::uint32_t flags, void* context);

// The system messages (DPMSG_*) as the game reads them.
struct PlayerDestroyedMessage {  // DPMSG_DESTROYPLAYERORGROUP
    std::uint32_t type;
    std::uint32_t player_type;
    std::uint32_t id;
    const void* local_data;
    std::uint32_t local_data_size;
    const void* data;
    std::uint32_t data_size;
    DirectPlayName name;
    std::uint32_t parent;
    std::uint32_t flags;
};
struct PlayerCreatedMessage {  // DPMSG_CREATEPLAYERORGROUP
    game::framework::CreatePlayerMessage player;
    std::uint32_t parent;
    std::uint32_t flags;
};
struct PlayerDataMessage {  // DPMSG_SETPLAYERORGROUPDATA
    std::uint32_t type;
    std::uint32_t player_type;
    std::uint32_t id;
    const void* data;
    std::uint32_t data_size;
};
struct SessionMessage {  // DPMSG_SETSESSIONDESC
    std::uint32_t type;
    SessionDescription session;
};
struct Capabilities {  // DPCAPS
    std::uint32_t size;
    std::uint32_t flags;
    std::uint32_t max_buffer_size;
    std::uint32_t max_queue_size;
    std::uint32_t max_players;
    std::uint32_t hundred_baud;
    std::uint32_t latency;
    std::uint32_t max_local_players;
    std::uint32_t header_length;
    std::uint32_t timeout;
};
static_assert(sizeof(Capabilities) == 40);

// ---------------------------------------------------------------------------
// The protocol
// ---------------------------------------------------------------------------

constexpr std::uint32_t kProtocol = 0x314e3353;  // "S3N1": the first word of every search and join
constexpr std::uint16_t kSearchPorts[] = {47625, 47626, 47627, 47628};  // (47624 is DirectPlay's)
constexpr std::uint16_t kFirstGamePort = 47630;  // the TCP port: the first free one from here, else any
constexpr std::uint16_t kGamePortCount = 30;

constexpr std::size_t kMaxFrame = 1u << 20;     // a longer frame is no frame of ours
constexpr std::size_t kMaxPacket = 8 * 1024;    // a search or its answer
constexpr std::uint32_t kMaxPlayers = 256;
constexpr std::uint32_t kPlayersPerComputer = 0x10000;  // player id = computer * this + a count

constexpr milliseconds kSearchInterval{500};    // between two searches of an ongoing one
constexpr milliseconds kSessionLifetime{5000};  // a session not heard of for this long is gone
constexpr milliseconds kSyncSearchTime{1500};   // a search the caller waits for
constexpr milliseconds kConnectTime{5000};      // connecting to a computer
constexpr milliseconds kJoinTime{15000};        // until all computers sent their players
constexpr milliseconds kPingInterval{2000};
constexpr milliseconds kSilenceLimit{30000};    // no word for this long: the computer is gone
constexpr milliseconds kCloseTime{1000};        // for the last messages to go out

enum class Packet : std::uint8_t { kSearch = 1, kSessionFound };
enum class Frame : std::uint8_t {
    kJoin = 1,        // a new computer to the host
    kJoinAnswer,      // the result; the session and its computers
    kHello,           // a new computer to the others
    kPlayers,         // the sender's players (the first frame to a new computer)
    kPlayerCreated,
    kPlayerDestroyed,
    kPlayerData,
    kSession,         // the host changed the description
    kMessage,
    kPing,
};

// The relay's frames (tools/lobby_server/relay/relay.go).
constexpr std::uint32_t kRelayProtocol = 0x31523353;  // "S3R1"
constexpr std::uint16_t kRelayPort = 3346;
constexpr milliseconds kRelayPingInterval{10000};
constexpr milliseconds kRelayRetry{2000};          // between two attempts to reach it
constexpr milliseconds kPublishInterval{200};      // between two looks at whether the search answer changed
enum class RelayFrame : std::uint8_t {
    kHello = 1,
    kWelcome,
    kConnected,
    kRefused,
    kPublish,
    kUnpublish,
    kSearch,
    kFound,
    kIncoming,
    kPing,
};
enum class RelayPurpose : std::uint8_t { kControl = 1, kConnect, kAccept };

// Writes numbers (low byte first), texts and blocks one after the other.
class Writer {
public:
    void U8(std::uint32_t value) { bytes_.push_back(static_cast<std::uint8_t>(value)); }
    void U16(std::uint32_t value) {
        U8(value & 0xff);
        U8(value >> 8 & 0xff);
    }
    void U32(std::uint32_t value) {
        U16(value & 0xffff);
        U16(value >> 16);
    }
    void Raw(const void* data, std::size_t size) {
        if (size == 0) return;
        const auto* const first = static_cast<const std::uint8_t*>(data);
        bytes_.insert(bytes_.end(), first, first + size);
    }
    void Block(const void* data, std::size_t size) {
        U32(static_cast<std::uint32_t>(size));
        Raw(data, size);
    }
    void Text(const std::string& text) { Block(text.data(), text.size()); }
    void Id(const Guid& guid) { Raw(&guid, sizeof(guid)); }
    const std::vector<std::uint8_t>& bytes() const { return bytes_; }

private:
    std::vector<std::uint8_t> bytes_;
};

// Reads the same back. Whatever came over the network can be wrong: reading
// past the end gives zeros and makes ok() false.
class Reader {
public:
    Reader(const std::uint8_t* data, std::size_t size) : data_(data), left_(size) {}
    std::uint8_t U8() {
        std::uint8_t value = 0;
        Raw(&value, 1);
        return value;
    }
    std::uint16_t U16() {
        const std::uint32_t low = U8();
        return static_cast<std::uint16_t>(low | U8() << 8);
    }
    std::uint32_t U32() {
        const std::uint32_t low = U16();
        return low | static_cast<std::uint32_t>(U16()) << 16;
    }
    void Raw(void* out, std::size_t size) {
        if (size > left_) {
            ok_ = false;
            left_ = 0;
            std::memset(out, 0, size);
            return;
        }
        std::memcpy(out, data_, size);
        data_ += size;
        left_ -= size;
    }
    std::vector<std::uint8_t> Block() {
        const std::uint32_t size = U32();
        if (size > left_) {
            ok_ = false;
            left_ = 0;
            return {};
        }
        std::vector<std::uint8_t> block(data_, data_ + size);
        data_ += size;
        left_ -= size;
        return block;
    }
    std::string Text() {
        const std::vector<std::uint8_t> block = Block();
        return std::string(block.begin(), std::find(block.begin(), block.end(), 0));
    }
    Guid Id() {
        Guid guid{};
        Raw(&guid, sizeof(guid));
        return guid;
    }
    bool ok() const { return ok_; }

private:
    const std::uint8_t* data_;
    std::size_t left_;
    bool ok_ = true;
};

bool operator==(const Guid& a, const Guid& b) { return std::memcmp(&a, &b, sizeof(Guid)) == 0; }

// ---------------------------------------------------------------------------
// Sessions, players, messages
// ---------------------------------------------------------------------------

// A session's description with its own texts.
struct Session {
    SessionDescription desc{};
    std::string name;
    std::string password;
    bool password_given = false;  // the description has it (a computer that joined doesn't see it)

    static Session From(const SessionDescription& from) {
        Session session;
        session.desc = from;
        session.desc.size = sizeof(SessionDescription);
        session.name = from.name != nullptr ? from.name : "";
        session.password = from.password != nullptr ? from.password : "";
        session.password_given = from.password != nullptr;
        if (session.password.empty()) {
            session.desc.flags &= ~kSessionPasswordRequired;
        } else {
            session.desc.flags |= kSessionPasswordRequired;
        }
        return session;
    }

    void Write(Writer* out) const {
        out->U32(desc.flags);
        out->Id(desc.instance);
        out->Id(desc.application);
        out->U32(desc.max_players);
        out->U32(desc.current_players);
        out->U32(desc.build[0]);
        out->U32(desc.build[1]);
        out->U32(desc.version);
        out->U32(desc.options);
        out->Text(name);
    }
    void Read(Reader* in) {
        desc = {};
        desc.size = sizeof(SessionDescription);
        desc.flags = in->U32();
        desc.instance = in->Id();
        desc.application = in->Id();
        desc.max_players = in->U32();
        desc.current_players = in->U32();
        desc.build[0] = in->U32();
        desc.build[1] = in->U32();
        desc.version = in->U32();
        desc.options = in->U32();
        name = in->Text();
    }

    bool Joinable() const {
        return (desc.flags & (kSessionJoinDisabled | kSessionNewPlayersDisabled)) == 0 &&
               (desc.max_players == 0 || desc.current_players < desc.max_players);
    }
};

struct Player {
    std::uint32_t id = 0;
    std::uint32_t flags = 0;
    std::string short_name;
    std::string long_name;
    std::vector<std::uint8_t> data;

    void Write(Writer* out) const {
        out->U32(id);
        out->U32(flags);
        out->Text(short_name);
        out->Text(long_name);
        out->Block(data.data(), data.size());
    }
    void Read(Reader* in) {
        id = in->U32();
        flags = in->U32();
        short_name = in->Text();
        long_name = in->Text();
        data = in->Block();
    }
    std::uint32_t Computer() const { return id / kPlayersPerComputer; }
    DirectPlayName Name() const {
        return {sizeof(DirectPlayName), 0, short_name.c_str(), long_name.c_str()};
    }
};

// A message in a local player's queue: a player's (from != 0) or DirectPlay's.
struct Message {
    std::uint32_t from = kSystemPlayer;
    std::vector<std::uint8_t> data;  // a player's message
    std::uint32_t type = 0;          // DPSYS_*
    std::uint32_t player_count = 0;  // kSystemCreatePlayer: players, the new one included
    Player player;
    Session session;
};

struct LocalPlayer {
    std::uint32_t id = 0;
    void* event = nullptr;
    std::vector<std::uint8_t> local_data;
    std::deque<Message> queue;
};

// Fills a buffer with a struct and, behind it, what its pointers point to.
class Packer {
public:
    explicit Packer(void* buffer) : buffer_(static_cast<std::uint8_t*>(buffer)) {}
    // The first pass (no buffer) only counts.
    void Reserve(std::size_t bytes) { used_ += bytes; }
    const void* Add(const void* data, std::size_t size) {
        if (size == 0) return nullptr;
        std::uint8_t* const at = buffer_ != nullptr ? buffer_ + used_ : nullptr;
        if (at != nullptr) std::memcpy(at, data, size);
        used_ += size;
        return at;
    }
    const char* AddText(const std::string& text) {
        return static_cast<const char*>(Add(text.c_str(), text.size() + 1));
    }
    std::uint32_t used() const { return static_cast<std::uint32_t>(used_); }

private:
    std::uint8_t* buffer_;
    std::size_t used_ = 0;
};

// The description with its texts behind it; with a null buffer only counts.
std::uint32_t PackSession(const Session& session, SessionDescription* out, Packer* packer) {
    SessionDescription desc = session.desc;
    desc.name = session.name.empty() ? nullptr : packer->AddText(session.name);
    desc.password = session.password_given ? packer->AddText(session.password) : nullptr;
    if (out != nullptr) *out = desc;
    return packer->used();
}

DirectPlayName PackName(const Player& player, Packer* packer) {
    DirectPlayName name{sizeof(DirectPlayName), 0, nullptr, nullptr};
    name.shortName = packer->AddText(player.short_name);
    name.longName = packer->AddText(player.long_name);
    return name;
}

// The message as the game gets it; with a null buffer only counts.
std::uint32_t PackMessage(const Message& message, void* buffer) {
    Packer packer(buffer);
    if (message.from != kSystemPlayer) {
        packer.Add(message.data.data(), message.data.size());
        return packer.used();
    }
    const Player& player = message.player;
    const auto dataSize = static_cast<std::uint32_t>(player.data.size());
    const auto put = [buffer](const auto& made) {
        if (buffer != nullptr) std::memcpy(buffer, &made, sizeof(made));
    };
    switch (message.type) {
    case kSystemCreatePlayer: {
        PlayerCreatedMessage out{};
        packer.Reserve(sizeof(out));
        out.player.type = message.type;
        out.player.player_type = kPlayerTypePlayer;
        out.player.id = player.id;
        out.player.current_players = message.player_count;
        out.player.name = PackName(player, &packer);
        out.player.data = packer.Add(player.data.data(), player.data.size());
        out.player.data_size = dataSize;
        out.flags = player.flags;
        put(out);
        break;
    }
    case kSystemDestroyPlayer: {
        PlayerDestroyedMessage out{};
        packer.Reserve(sizeof(out));
        out.type = message.type;
        out.player_type = kPlayerTypePlayer;
        out.id = player.id;
        out.name = PackName(player, &packer);
        out.data = packer.Add(player.data.data(), player.data.size());
        out.data_size = dataSize;
        out.flags = player.flags;
        put(out);
        break;
    }
    case kSystemSetPlayerData: {
        PlayerDataMessage out{};
        packer.Reserve(sizeof(out));
        out.type = message.type;
        out.player_type = kPlayerTypePlayer;
        out.id = player.id;
        out.data = packer.Add(player.data.data(), player.data.size());
        out.data_size = dataSize;
        put(out);
        break;
    }
    case kSystemSetSession: {
        SessionMessage out{};
        packer.Reserve(sizeof(out));
        out.type = message.type;
        PackSession(message.session, &out.session, &packer);
        put(out);
        break;
    }
    default:  // kSystemHost, kSystemSessionLost: only the type
        packer.Add(&message.type, sizeof(message.type));
        break;
    }
    return packer.used();
}

// The connection to another computer of the session.
struct Computer {
    std::uint32_t number = 0;  // 0: it has not said who it is yet
    Socket socket;
    Address address;  // where it accepts connections
    std::vector<std::uint8_t> received;
    std::vector<std::uint8_t> unsent;
    Clock::time_point last_received = Clock::now();
    Clock::time_point last_sent = Clock::now();
    bool players_known = false;
    bool lost = false;

    void Send(RelayFrame type, const Writer& body) { Send(static_cast<Frame>(type), body); }
    void Send(Frame type, const Writer& body) {
        if (lost) return;
        Writer head;
        head.U32(static_cast<std::uint32_t>(body.bytes().size() + 1));
        head.U8(static_cast<std::uint32_t>(type));
        unsent.insert(unsent.end(), head.bytes().begin(), head.bytes().end());
        unsent.insert(unsent.end(), body.bytes().begin(), body.bytes().end());
        last_sent = Clock::now();
        Flush();
    }
    void Flush() {
        std::size_t done = 0;
        while (done < unsent.size()) {
            const int sent = socket.Send(unsent.data() + done, unsent.size() - done);
            if (sent <= 0) {
                if (sent < 0) lost = true;
                break;
            }
            done += static_cast<std::size_t>(sent);
        }
        unsent.erase(unsent.begin(), unsent.begin() + static_cast<std::ptrdiff_t>(done));
    }
    // Takes what has arrived. (What came before the connection ended is
    // still handled.)
    void Fetch() {
        char buffer[16 * 1024];
        for (;;) {
            const int got = socket.Receive(buffer, sizeof(buffer));
            if (got > 0) {
                received.insert(received.end(), buffer, buffer + got);
                last_received = Clock::now();
                continue;
            }
            if (got < 0) lost = true;
            return;
        }
    }
    // The next whole frame; false when there is none yet.
    bool NextFrame(Frame* type, std::vector<std::uint8_t>* body) {
        constexpr std::size_t kLengthBytes = 4;
        if (received.size() < kLengthBytes) return false;
        const std::uint32_t length = Reader(received.data(), kLengthBytes).U32();
        if (length == 0 || length > kMaxFrame) {
            lost = true;
            received.clear();
            return false;
        }
        if (received.size() < kLengthBytes + length) return false;
        const std::uint8_t kind = received[kLengthBytes];
        *type = static_cast<Frame>(kind);
        const auto first = received.begin() + static_cast<std::ptrdiff_t>(kLengthBytes);
        body->assign(first + 1, first + static_cast<std::ptrdiff_t>(length));
        received.erase(received.begin(), first + static_cast<std::ptrdiff_t>(length));
        return true;
    }
};

// ---------------------------------------------------------------------------
// DirectPlay addresses: chunks of a GUID, a size and data
// ---------------------------------------------------------------------------

constexpr Guid kTotalSizeChunk = {{0x1318f560, 0x11d0912c, 0xa000aa9d, 0xcb430ac9}};  // DPAID_TotalSize

struct AddressChunk {  // DPADDRESS
    Guid type;
    std::uint32_t size;
};
static_assert(sizeof(AddressChunk) == 20);

struct AddressElement {  // DPCOMPOUNDADDRESSELEMENT
    Guid type;
    std::uint32_t size;
    const void* data;
};

Guid GuidOf(const std::uint32_t (&words)[4]) { return {{words[0], words[1], words[2], words[3]}}; }

std::vector<std::uint8_t> MakeAddress(const AddressElement* elements, std::uint32_t count) {
    Writer body;
    for (std::uint32_t i = 0; i < count; ++i) {
        body.Id(elements[i].type);
        body.Block(elements[i].data, elements[i].size);
    }
    Writer all;
    all.Id(kTotalSizeChunk);
    all.U32(sizeof(std::uint32_t));
    all.U32(static_cast<std::uint32_t>(sizeof(AddressChunk) + sizeof(std::uint32_t) + body.bytes().size()));
    all.Raw(body.bytes().data(), body.bytes().size());
    return all.bytes();
}

// ---------------------------------------------------------------------------
// IDirectPlay4A
// ---------------------------------------------------------------------------

class OwnDirectPlay final : public DirectPlay4 {
public:
    explicit OwnDirectPlay(const NetworkOptions& options)
        : loopback_only_(options.loopback_only), relay_key_(options.relay_key) {
        const std::size_t colon = options.relay.find(':');
        relay_host_ = options.relay.substr(0, colon);
        if (colon != std::string::npos) {
            relay_port_ = static_cast<std::uint16_t>(std::strtoul(options.relay.c_str() + colon + 1, nullptr, 10));
        }
    }

    std::int32_t __stdcall QueryInterface(const void* id, void** object) override {
        if (std::memcmp(id, game::g_iidDirectPlay4A.get(), sizeof(Guid)) != 0) {
            *object = nullptr;
            return kNoInterface;
        }
        AddRef();
        *object = this;
        return kOk;
    }
    std::uint32_t __stdcall AddRef() override { return ++references_; }
    std::uint32_t __stdcall Release() override {
        const std::uint32_t left = --references_;
        if (left == 0) delete this;
        return left;
    }

    std::int32_t __stdcall EnumConnections(const Guid* application, std::uintptr_t callback, CGameNetSession* context,
                                           std::uint32_t flags) override;
    std::int32_t __stdcall InitializeConnection(const void* connection, std::uint32_t flags) override;
    std::int32_t __stdcall GetCaps(void* caps, std::uint32_t flags) override;
    std::int32_t __stdcall EnumSessions(const SessionDescription* description, std::uint32_t timeout,
                                        std::uintptr_t callback, void* context, std::uint32_t flags) override;
    std::int32_t __stdcall Open(SessionDescription* description, std::uint32_t flags) override;
    std::int32_t __stdcall Close() override;
    std::int32_t __stdcall GetSessionDesc(SessionDescription* description, std::uint32_t* size) override;
    std::int32_t __stdcall SetSessionDesc(const SessionDescription* description, std::uint32_t flags) override;
    std::int32_t __stdcall EnumPlayers(const Guid* instance, std::uintptr_t callback, CGameNetSession* context,
                                       std::uint32_t flags) override;
    std::int32_t __stdcall CreatePlayer(std::uint32_t* id, const DirectPlayName* name, void* event, const void* data,
                                        std::uint32_t size, std::uint32_t flags) override;
    std::int32_t __stdcall DestroyPlayer(std::uint32_t id) override;
    std::int32_t __stdcall GetPlayerData(std::uint32_t player, void* data, std::uint32_t* size,
                                         std::uint32_t flags) override;
    std::int32_t __stdcall SetPlayerData(std::uint32_t player, const void* data, std::uint32_t size,
                                         std::uint32_t flags) override;
    std::int32_t __stdcall GetMessageCount(std::uint32_t player, std::uint32_t* count) override;
    std::int32_t __stdcall Receive(std::uint32_t* from, std::uint32_t* to, std::uint32_t flags, void* data,
                                   std::uint32_t* size) override;
    std::int32_t __stdcall Send(std::uint32_t from, std::uint32_t to, std::uint32_t flags, const void* data,
                                std::uint32_t size) override;

    // Not used by the game.
    std::int32_t __stdcall AddPlayerToGroup() override { return kUnsupported; }
    std::int32_t __stdcall CreateGroup() override { return kUnsupported; }
    std::int32_t __stdcall DeletePlayerFromGroup() override { return kUnsupported; }
    std::int32_t __stdcall DestroyGroup() override { return kUnsupported; }
    std::int32_t __stdcall EnumGroupPlayers() override { return kUnsupported; }
    std::int32_t __stdcall EnumGroups() override { return kUnsupported; }
    std::int32_t __stdcall GetGroupData() override { return kUnsupported; }
    std::int32_t __stdcall GetGroupName() override { return kUnsupported; }
    std::int32_t __stdcall GetPlayerAddress() override { return kUnsupported; }
    std::int32_t __stdcall GetPlayerCaps() override { return kUnsupported; }
    std::int32_t __stdcall GetPlayerName() override { return kUnsupported; }
    std::int32_t __stdcall Initialize() override { return kUnsupported; }
    std::int32_t __stdcall SetGroupData() override { return kUnsupported; }
    std::int32_t __stdcall SetGroupName() override { return kUnsupported; }
    std::int32_t __stdcall SetPlayerName() override { return kUnsupported; }
    std::int32_t __stdcall AddGroupToGroup() override { return kUnsupported; }
    std::int32_t __stdcall CreateGroupInGroup() override { return kUnsupported; }
    std::int32_t __stdcall DeleteGroupFromGroup() override { return kUnsupported; }
    std::int32_t __stdcall EnumGroupsInGroup() override { return kUnsupported; }
    std::int32_t __stdcall GetGroupConnectionSettings() override { return kUnsupported; }

private:
    // A session a search found.
    struct Found {
        Session session;
        bool password_matches = false;
        Address host;  // its TCP port
        std::vector<Player> players;
        Clock::time_point seen;
    };

    virtual ~OwnDirectPlay() {
        Close();
        stop_ = true;
        if (thread_.joinable()) thread_.join();
    }

    std::uint32_t AnyAddress() const { return loopback_only_ ? platform::kThisComputer : platform::kAnyComputer; }
    bool IsHost() const { return open_ && host_number_ == own_number_; }

    // (All below with mutex_ held.)
    void StartThread() {
        if (!thread_.joinable()) thread_ = std::thread([this] { Run(); });
    }
    bool ListenForComputers(std::unique_lock<std::mutex>* lock);
    void ListenForSearches();
    void AnswerSearch();
    void WriteSearchAnswer(Writer* out);
    void ReadSearchAnswer(Reader* in, const Address& host, bool passwordMatches);
    void SendSearch();
    void ReadSearchAnswers();
    Computer* FindComputer(std::uint32_t number);
    void Broadcast(Frame type, const Writer& body) {
        for (Computer& computer : computers_) {
            if (computer.number != 0) computer.Send(type, body);
        }
    }
    void Notify(const Message& message, std::uint32_t except = 0) {
        for (LocalPlayer& local : locals_) {
            if (local.id != except) Queue(&local, message);
        }
    }
    static void Queue(LocalPlayer* local, const Message& message) {
        local->queue.push_back(message);
        if (local->event != nullptr) RaiseSignal(local->event);
    }
    void AddPlayer(const Player& player, bool announce);
    void RemovePlayer(std::uint32_t id);
    void WriteOwnPlayers(Writer* out) const;
    void HandleFrame(Computer* computer, Frame type, const std::vector<std::uint8_t>& body);
    void HandleJoin(Computer* computer, Reader* in);
    void DropLostComputers();
    void Reset();
    LocalPlayer* FindLocal(std::uint32_t id) {
        for (LocalPlayer& local : locals_) {
            if (local.id == id) return &local;
        }
        return nullptr;
    }

    // The relay. (These two without mutex_: they wait for the network.)
    bool UsesRelay() const { return !relay_host_.empty(); }
    bool ConnectToRelay();
    bool ConnectThroughRelay(const Writer& hello, Computer* computer) const;
    Writer RelayHello(RelayPurpose purpose) const;
    void TendRelay();
    void ReadRelay();
    void Publish();

    void Run();
    // Waits for a search's answers; `instance`: until this session was found.
    void SearchAndWait(std::unique_lock<std::mutex>* lock, const Guid* instance);
    std::int32_t Join(std::unique_lock<std::mutex>* lock, const Session& wanted);

    std::atomic<std::uint32_t> references_{1};
    const bool loopback_only_;
    platform::Network network_;
    std::mutex mutex_;
    std::condition_variable changed_;
    std::thread thread_;
    std::atomic<bool> stop_{false};

    bool connected_ = false;  // InitializeConnection
    std::string search_host_;  // empty: the whole local network

    // Searching.
    Socket search_socket_;
    bool searching_ = false;
    Guid search_application_{};
    std::string search_password_;
    std::uint32_t search_flags_ = 0;  // DPENUMSESSIONS_*
    std::uint32_t search_number_ = 0;  // answers to an older search do not count
    Clock::time_point last_search_{};
    std::vector<Address> search_targets_;
    std::vector<Found> found_;
    std::vector<Session> listed_;  // the last list
    // The names its descriptions point to. The game's dialog keeps a description while its other thread
    // already asks for the next list, so a name stays as long as this object.
    std::set<std::string> listed_names_;

    // The relay's side.
    std::string relay_host_;  // empty: direct connections
    std::uint16_t relay_port_ = kRelayPort;
    const std::string relay_key_;
    std::mutex relay_connecting_;  // one attempt at a time; taken before mutex_
    std::optional<Computer> relay_;  // the control connection
    std::uint32_t relay_address_ = 0;  // ours, for the others
    std::array<std::uint8_t, 16> relay_secret_{};
    Clock::time_point last_relay_attempt_{};
    struct Caller {
        std::uint32_t address;
        std::array<std::uint8_t, 16> ticket;
    };
    std::vector<Caller> callers_;  // computers that want a connection to us
    bool publishing_ = false;
    std::vector<std::uint8_t> published_;
    Clock::time_point last_publish_{};

    // The open session.
    bool open_ = false;
    Session session_;
    std::uint32_t own_number_ = 0;
    std::uint32_t host_number_ = 0;
    std::uint32_t last_number_ = 0;  // the highest number given to a computer
    std::uint32_t players_made_ = 0;
    Socket listener_;
    Socket search_listener_;  // the host's
    std::deque<Computer> computers_;
    std::map<std::uint32_t, Player> players_;
    std::deque<LocalPlayer> locals_;
};

// --- Connections -----------------------------------------------------------

std::int32_t __stdcall OwnDirectPlay::EnumConnections(const Guid* /*application*/, std::uintptr_t callback,
                                                      CGameNetSession* context, std::uint32_t /*flags*/) {
    const Guid provider = GuidOf(game::g_dpspGuidTcpip.get());
    const AddressElement element{GuidOf(game::g_dpaidServiceProvider.get()), sizeof(provider), &provider};
    const std::vector<std::uint8_t> address = MakeAddress(&element, 1);
    const char* const text = "Internet TCP/IP Connection For DirectPlay";
    const DirectPlayName name{sizeof(DirectPlayName), 0, text, nullptr};
    reinterpret_cast<ListConnections>(callback)(&provider, address.data(), static_cast<std::uint32_t>(address.size()),
                                                &name, kConnectionDirectPlay, context);
    return kOk;
}

std::int32_t __stdcall OwnDirectPlay::InitializeConnection(const void* connection, std::uint32_t /*flags*/) {
    if (connection == nullptr) return kInvalidParams;
    if (!network_.started) return kUnavailable;
    const std::lock_guard lock(mutex_);
    if (connected_) return kAlreadyInitialized;
    const auto* at = static_cast<const std::uint8_t*>(connection);
    AddressChunk chunk;
    std::memcpy(&chunk, at, sizeof(chunk));
    if (!(chunk.type == kTotalSizeChunk) || chunk.size != sizeof(std::uint32_t)) return kInvalidParams;
    std::uint32_t total = 0;
    std::memcpy(&total, at + sizeof(chunk), sizeof(total));
    const std::uint8_t* const end = at + total;
    at += sizeof(chunk) + sizeof(total);
    bool tcp = false;
    while (static_cast<std::size_t>(end - at) >= sizeof(chunk)) {
        std::memcpy(&chunk, at, sizeof(chunk));
        at += sizeof(chunk);
        if (chunk.size > static_cast<std::size_t>(end - at)) return kInvalidParams;
        if (chunk.type == GuidOf(game::g_dpaidServiceProvider.get()) && chunk.size == sizeof(Guid)) {
            const Guid provider = GuidOf(game::g_dpspGuidTcpip.get());
            tcp = std::memcmp(at, &provider, sizeof(provider)) == 0;
        } else if (chunk.type == GuidOf(game::g_dpaidINet.get())) {
            const auto* const text = reinterpret_cast<const char*>(at);
            search_host_.assign(text, strnlen(text, chunk.size));
        }
        at += chunk.size;
    }
    if (!tcp) return kUnavailable;
    connected_ = true;
    return kOk;
}

std::int32_t __stdcall OwnDirectPlay::GetCaps(void* caps, std::uint32_t /*flags*/) {
    const std::lock_guard lock(mutex_);
    if (!connected_) return kUninitialized;
    constexpr std::uint32_t kIsHost = 0x2;
    constexpr std::uint32_t kGuaranteedOptimized = 0x8;
    constexpr std::uint32_t kKeepAlive = 0x20;
    constexpr std::uint32_t kGuaranteedSupported = 0x40;
    Capabilities out{};
    out.size = sizeof(out);
    out.flags = kGuaranteedOptimized | kKeepAlive | kGuaranteedSupported | (IsHost() ? kIsHost : 0);
    out.max_buffer_size = static_cast<std::uint32_t>(kMaxFrame / 2);
    out.max_players = kMaxPlayers;
    out.max_local_players = kMaxPlayers;
    out.latency = 1;
    out.timeout = 5000;
    std::memcpy(caps, &out, sizeof(out));
    return kOk;
}

// --- Searching for sessions ------------------------------------------------

void OwnDirectPlay::SendSearch() {
    if (UsesRelay()) {
        last_search_ = Clock::now();
        if (!relay_ || relay_->lost) return;
        Writer search;
        search.U32(search_number_);
        search.Id(search_application_);
        search.Text(search_password_);
        relay_->Send(RelayFrame::kSearch, search);
        return;
    }
    if (!search_socket_.valid()) {
        Socket socket = Socket::Udp();
        if (!socket.valid() || !socket.Bind({AnyAddress(), 0})) return;
        socket.AllowBroadcast();
        search_socket_ = std::move(socket);
    }
    if (search_targets_.empty()) {
        std::vector<std::uint32_t> computers;
        if (loopback_only_) {
            computers = {platform::kThisComputer};
        } else if (search_host_.empty()) {
            computers = platform::BroadcastAddresses(search_socket_);
            computers.push_back(platform::kThisComputer);
        } else {
            computers = platform::AddressesOf(search_host_);
        }
        for (const std::uint32_t computer : computers) {
            for (const std::uint16_t port : kSearchPorts) search_targets_.push_back({computer, port});
        }
    }
    Writer packet;
    packet.U32(kProtocol);
    packet.U8(static_cast<std::uint32_t>(Packet::kSearch));
    packet.U32(search_number_);
    packet.Id(search_application_);
    packet.Text(search_password_);
    for (const Address& target : search_targets_) {
        search_socket_.SendTo(target, packet.bytes().data(), packet.bytes().size());
    }
    last_search_ = Clock::now();
}

// The host's side: every search for this game gets the session and its
// players. (The searching computer decides what to show; only a private
// session is not shown without its password.)
void OwnDirectPlay::AnswerSearch() {
    for (;;) {
        std::uint8_t buffer[kMaxPacket];
        Address sender;
        const int got = search_listener_.ReceiveFrom(&sender, buffer, sizeof(buffer));
        if (got < 0) return;
        Reader in(buffer, static_cast<std::size_t>(got));
        if (in.U32() != kProtocol || in.U8() != static_cast<std::uint8_t>(Packet::kSearch)) continue;
        const std::uint32_t number = in.U32();
        const Guid application = in.Id();
        const std::string password = in.Text();
        if (!in.ok() || !IsHost()) continue;
        if (!(application == Guid{}) && !(application == session_.desc.application)) continue;
        const bool matches = password == session_.password;
        if ((session_.desc.flags & kSessionPrivate) != 0 && !matches) continue;
        Writer packet;
        packet.U32(kProtocol);
        packet.U8(static_cast<std::uint32_t>(Packet::kSessionFound));
        packet.U32(number);
        packet.U16(listener_.Port());
        packet.U8(matches ? 1 : 0);
        WriteSearchAnswer(&packet);
        search_listener_.SendTo(sender, packet.bytes().data(), packet.bytes().size());
    }
}

void OwnDirectPlay::WriteSearchAnswer(Writer* out) {
    session_.desc.current_players = static_cast<std::uint32_t>(players_.size());
    session_.Write(out);
    out->U32(static_cast<std::uint32_t>(players_.size()));
    for (const auto& [id, player] : players_) {
        out->U32(id);
        out->Text(player.short_name);
        out->Text(player.long_name);
    }
}

void OwnDirectPlay::ReadSearchAnswers() {
    for (;;) {
        std::uint8_t buffer[kMaxPacket];
        Address sender;
        const int got = search_socket_.ReceiveFrom(&sender, buffer, sizeof(buffer));
        if (got < 0) return;
        Reader in(buffer, static_cast<std::size_t>(got));
        if (in.U32() != kProtocol || in.U8() != static_cast<std::uint8_t>(Packet::kSessionFound)) continue;
        if (in.U32() != search_number_) continue;
        const Address host{sender.ip, in.U16()};
        const bool matches = in.U8() != 0;
        ReadSearchAnswer(&in, host, matches);
    }
}

void OwnDirectPlay::ReadSearchAnswer(Reader* in, const Address& host, bool passwordMatches) {
    Found found;
    found.host = host;
    found.password_matches = passwordMatches;
    found.session.Read(in);
    const std::uint32_t count = in->U32();
    for (std::uint32_t i = 0; i < count && in->ok(); ++i) {
        Player player;
        player.id = in->U32();
        player.short_name = in->Text();
        player.long_name = in->Text();
        found.players.push_back(std::move(player));
    }
    if (!in->ok()) return;
    found.seen = Clock::now();
    const auto known = std::find_if(found_.begin(), found_.end(), [&found](const Found& other) {
        return other.session.desc.instance == found.session.desc.instance;
    });
    if (known == found_.end()) {
        found_.push_back(std::move(found));
    } else {
        // (The answers over several networks: the address first heard of stays.)
        found.host = known->host.ip != found.host.ip && Clock::now() - known->seen < kSearchInterval ? known->host
                                                                                                      : found.host;
        *known = std::move(found);
    }
    changed_.notify_all();
}

void OwnDirectPlay::SearchAndWait(std::unique_lock<std::mutex>* lock, const Guid* instance) {
    const auto isKnown = [this, instance] {
        return instance != nullptr && std::any_of(found_.begin(), found_.end(), [instance](const Found& found) {
                   return found.session.desc.instance == *instance;
               });
    };
    const bool wasSearching = std::exchange(searching_, true);
    StartThread();
    if (UsesRelay()) {
        lock->unlock();
        ConnectToRelay();
        lock->lock();
    }
    SendSearch();
    changed_.wait_for(*lock, kSyncSearchTime, isKnown);
    searching_ = wasSearching;
}

std::int32_t __stdcall OwnDirectPlay::EnumSessions(const SessionDescription* description, std::uint32_t /*timeout*/,
                                                   std::uintptr_t callback, void* context, std::uint32_t flags) {
    if (description == nullptr) return kInvalidParams;
    std::vector<Session> listed;
    {
        std::unique_lock lock(mutex_);
        if (!connected_) return kUninitialized;
        if ((flags & kListStopAsync) != 0) {
            if (!searching_) return kGeneric;
            searching_ = false;
            found_.clear();
            return kOk;
        }
        // A search that goes on keeps the settings it was started with until it
        // is stopped, as Windows' does: the game's later calls only ask what was
        // found so far.
        if (!searching_) {
            search_application_ = description->application;
            search_password_ = description->password != nullptr ? description->password : "";
            search_flags_ = flags;
            ++search_number_;
            found_.clear();
            if ((flags & kListAsync) == 0) {
                SearchAndWait(&lock, nullptr);
            } else {
                searching_ = true;
                last_search_ = {};
                StartThread();
            }
        }
        const auto now = Clock::now();
        std::erase_if(found_, [now](const Found& found) { return now - found.seen > kSessionLifetime; });
        for (const Found& found : found_) {
            const bool hidden = !found.password_matches &&
                                (found.session.desc.flags & kSessionPasswordRequired) != 0 &&
                                (search_flags_ & kListPasswordRequired) == 0;
            if (hidden || ((search_flags_ & kListAll) == 0 && !found.session.Joinable())) continue;
            listed.push_back(found.session);
        }
        listed_ = std::move(listed);
        for (Session& session : listed_) {
            session.desc.name = listed_names_.insert(session.name).first->c_str();
            session.desc.password = nullptr;
        }
        listed = {};
    }
    // Without the lock: the callback may ask us things. (One thread searches.)
    const auto call = reinterpret_cast<ListSessions>(callback);
    std::uint32_t timeout = 0;
    for (const Session& session : listed_) {
        if (call(&session.desc, &timeout, 0, context) == 0) return kOk;
    }
    call(nullptr, &timeout, kListTimedOut, context);
    return kOk;
}

// --- Opening and closing ---------------------------------------------------

bool OwnDirectPlay::ListenForComputers(std::unique_lock<std::mutex>* lock) {
    if (UsesRelay()) {  // it tells us of them
        lock->unlock();
        const bool connected = ConnectToRelay();
        lock->lock();
        return connected;
    }
    for (std::uint32_t i = 0; i <= kGamePortCount; ++i) {
        Socket socket = Socket::Tcp();
        const std::uint32_t port = i < kGamePortCount ? kFirstGamePort + i : 0;
        if (!socket.valid()) return false;
        if (!socket.Bind({AnyAddress(), static_cast<std::uint16_t>(port)})) continue;
        if (!socket.Listen()) continue;
        listener_ = std::move(socket);
        return true;
    }
    return false;
}

void OwnDirectPlay::ListenForSearches() {
    if (UsesRelay()) {
        publishing_ = true;
        published_.clear();
        last_publish_ = {};
        return;
    }
    for (const std::uint16_t port : kSearchPorts) {
        Socket socket = Socket::Udp();
        if (!socket.valid() || !socket.Bind({AnyAddress(), port})) continue;
        search_listener_ = std::move(socket);
        return;
    }
    S3RE_LOG("network: no free port for searches (%u to %u): the session can't be found", kSearchPorts[0],
             kSearchPorts[std::size(kSearchPorts) - 1]);
}

std::int32_t __stdcall OwnDirectPlay::Open(SessionDescription* description, std::uint32_t flags) {
    if (description == nullptr) return kInvalidParams;
    std::unique_lock lock(mutex_);
    if (!connected_) return kUninitialized;
    if (open_) return kAlreadyInitialized;
    const Session wanted = Session::From(*description);
    if ((flags & kOpenJoin) != 0) return Join(&lock, wanted);
    if ((flags & kOpenCreate) == 0) return kInvalidParams;
    if (!ListenForComputers(&lock)) return kNoConnection;
    session_ = wanted;
    if (NewUniqueNumber(&session_.desc.instance) < 0) return kNoConnection;
    own_number_ = host_number_ = last_number_ = 1;
    open_ = true;
    searching_ = false;
    ListenForSearches();
    StartThread();
    S3RE_LOG("network: session \"%s\" opened (TCP port %u)", session_.name.c_str(), listener_.Port());
    return kOk;
}

std::int32_t OwnDirectPlay::Join(std::unique_lock<std::mutex>* lock, const Session& wanted) {
    const auto find = [this, &wanted]() -> const Found* {
        for (const Found& found : found_) {
            if (found.session.desc.instance == wanted.desc.instance) return &found;
        }
        return nullptr;
    };
    if (find() == nullptr) {
        search_application_ = wanted.desc.application;
        search_password_ = wanted.password;
        ++search_number_;
        SearchAndWait(lock, &wanted.desc.instance);
    }
    const Found* const found = find();
    if (found == nullptr) return kNoSessions;
    const Address hostAddress = found->host;
    if (!ListenForComputers(lock)) return kNoConnection;

    // The host's answer (without the lock: this can take a while).
    Computer host;
    host.address = hostAddress;
    std::uint32_t result = static_cast<std::uint32_t>(kNoConnection);
    std::vector<std::uint8_t> answer;
    Writer request;
    request.U32(kProtocol);
    request.Id(wanted.desc.instance);
    request.Id(wanted.desc.application);
    request.Text(wanted.password);
    request.U16(listener_.Port());
    lock->unlock();
    const auto connect = [this](Computer* computer) {
        if (!UsesRelay()) {
            computer->socket = platform::ConnectTo(computer->address, static_cast<int>(kConnectTime.count()));
            return;
        }
        Writer hello = RelayHello(RelayPurpose::kConnect);
        {
            const std::lock_guard guard(mutex_);
            hello.Raw(relay_secret_.data(), relay_secret_.size());
        }
        hello.U32(computer->address.ip);
        if (!ConnectThroughRelay(hello, computer)) computer->socket.Close();
    };
    connect(&host);
    if (host.socket.valid()) {
        host.Send(Frame::kJoin, request);
        const auto end = Clock::now() + kConnectTime;
        Frame type{};
        while (!host.lost && Clock::now() < end) {
            host.Fetch();
            if (host.NextFrame(&type, &answer)) {
                if (type == Frame::kJoinAnswer) result = Reader(answer.data(), answer.size()).U32();
                break;
            }
            std::this_thread::sleep_for(milliseconds(1));
        }
    }
    struct Other {
        std::uint32_t number;
        Address address;
    };
    std::vector<Other> others;
    std::deque<Computer> computers;
    Session session;
    std::uint32_t ownNumber = 0;
    if (static_cast<std::int32_t>(result) == kOk) {
        Reader in(answer.data(), answer.size());
        in.U32();
        ownNumber = in.U32();
        host.number = in.U32();
        session.Read(&in);
        session.password = wanted.password;
        const std::uint32_t count = in.U32();
        for (std::uint32_t i = 0; i < count && in.ok(); ++i) {
            Other other{};
            other.number = in.U32();
            other.address.ip = in.U32();
            other.address.port = in.U16();
            // A computer the host reaches as "this computer" is the host's.
            if (!UsesRelay() && other.address.IsThisComputer()) other.address.ip = hostAddress.ip;
            others.push_back(other);
        }
        if (!in.ok()) result = static_cast<std::uint32_t>(kNoConnection);
        Writer hello;
        hello.U32(kProtocol);
        hello.Id(session.desc.instance);
        hello.U32(ownNumber);
        hello.U16(listener_.Port());
        computers.push_back(std::move(host));
        for (const Other& other : others) {
            if (static_cast<std::int32_t>(result) != kOk) break;
            Computer computer;
            computer.number = other.number;
            computer.address = other.address;
            connect(&computer);
            if (!computer.socket.valid()) {
                S3RE_LOG("network: computer %u of the session can't be reached", other.number);
                result = static_cast<std::uint32_t>(kNoConnection);
                break;
            }
            computer.Send(Frame::kHello, hello);
            computers.push_back(std::move(computer));
        }
    }
    lock->lock();
    if (static_cast<std::int32_t>(result) != kNoNewPlayers) searching_ = false;  // (else it goes on)
    if (static_cast<std::int32_t>(result) != kOk) {
        listener_.Close();
        S3RE_LOG("network: joining failed (0x%08x)", result);
        return static_cast<std::int32_t>(result);
    }

    session_ = session;
    own_number_ = ownNumber;
    last_number_ = ownNumber;
    host_number_ = computers.front().number;
    for (Computer& computer : computers) {
        last_number_ = std::max(last_number_, computer.number);
        computers_.push_back(std::move(computer));
    }
    open_ = true;
    StartThread();
    const bool complete = changed_.wait_for(*lock, kJoinTime, [this] {
        return computers_.empty() || std::all_of(computers_.begin(), computers_.end(), [](const Computer& computer) {
                   return computer.number == 0 || computer.players_known;
               });
    });
    if (!complete || computers_.empty()) {
        Reset();
        return kNoConnection;
    }
    S3RE_LOG("network: joined session \"%s\" as computer %u of %u", session_.name.c_str(), own_number_,
             static_cast<unsigned>(computers_.size() + 1));
    return kOk;
}

void OwnDirectPlay::Reset() {
    open_ = false;
    listener_.Close();
    search_listener_.Close();
    if (publishing_ && relay_) relay_->Send(RelayFrame::kUnpublish, Writer());
    publishing_ = false;
    callers_.clear();
    computers_.clear();
    players_.clear();
    locals_.clear();
    session_ = {};
    own_number_ = host_number_ = last_number_ = 0;
    players_made_ = 0;
}

std::int32_t __stdcall OwnDirectPlay::Close() {
    std::unique_lock lock(mutex_);
    searching_ = false;
    if (!open_) return kNoSessions;
    while (!locals_.empty()) {
        Writer body;
        body.U32(locals_.front().id);
        Broadcast(Frame::kPlayerDestroyed, body);
        players_.erase(locals_.front().id);
        locals_.pop_front();
    }
    // The connections leave the session; what is still to be sent goes out,
    // then the other side ends its half too.
    std::deque<Computer> leaving = std::move(computers_);
    Reset();
    lock.unlock();
    const auto end = Clock::now() + kCloseTime;
    for (Computer& computer : leaving) {
        while (!computer.lost && !computer.unsent.empty() && Clock::now() < end) {
            computer.Flush();
            if (!computer.unsent.empty()) std::this_thread::sleep_for(milliseconds(1));
        }
        computer.socket.EndSending();
    }
    for (Computer& computer : leaving) {
        while (!computer.lost && Clock::now() < end) {
            computer.Fetch();
            computer.received.clear();
            if (!computer.lost) std::this_thread::sleep_for(milliseconds(1));
        }
    }
    S3RE_LOG("network: session closed");
    return kOk;
}

// --- The session's description ---------------------------------------------

std::int32_t __stdcall OwnDirectPlay::GetSessionDesc(SessionDescription* description, std::uint32_t* size) {
    if (size == nullptr) return kInvalidParams;
    const std::lock_guard lock(mutex_);
    if (!open_) return kNoSessions;
    session_.desc.current_players = static_cast<std::uint32_t>(players_.size());
    Packer count(nullptr);
    count.Reserve(sizeof(SessionDescription));
    const std::uint32_t needed = PackSession(session_, nullptr, &count);
    if (description == nullptr || *size < needed) {
        *size = needed;
        return kBufferTooSmall;
    }
    Packer packer(description);
    packer.Reserve(sizeof(SessionDescription));
    PackSession(session_, description, &packer);
    *size = needed;
    return kOk;
}

std::int32_t __stdcall OwnDirectPlay::SetSessionDesc(const SessionDescription* description, std::uint32_t /*flags*/) {
    if (description == nullptr) return kInvalidParams;
    const std::lock_guard lock(mutex_);
    if (!open_) return kNoSessions;
    if (!IsHost()) return kAccessDenied;
    if (description->max_players != 0 && description->max_players < players_.size()) return kInvalidParams;
    Session changed = Session::From(*description);
    changed.desc.instance = session_.desc.instance;
    changed.desc.application = session_.desc.application;
    changed.desc.current_players = static_cast<std::uint32_t>(players_.size());
    session_ = changed;
    Writer body;
    session_.Write(&body);
    body.Text(session_.password);
    body.U8(session_.password_given ? 1 : 0);
    Broadcast(Frame::kSession, body);
    Message message;
    message.type = kSystemSetSession;
    message.session = session_;
    Notify(message);
    return kOk;
}

// --- Players ---------------------------------------------------------------

std::int32_t __stdcall OwnDirectPlay::EnumPlayers(const Guid* instance, std::uintptr_t callback,
                                                  CGameNetSession* context, std::uint32_t flags) {
    std::vector<Player> players;
    {
        std::unique_lock lock(mutex_);
        if (!connected_) return kUninitialized;
        if ((flags & kPlayersOfSession) != 0) {
            if (instance == nullptr) return kInvalidParams;
            const auto find = [this, instance] {
                return std::find_if(found_.begin(), found_.end(), [instance](const Found& found) {
                    return found.session.desc.instance == *instance;
                });
            };
            if (find() == found_.end()) SearchAndWait(&lock, instance);
            const auto found = find();
            if (found == found_.end()) return kNoSessions;
            players = found->players;
        } else {
            if (!open_) return kNoSessions;
            for (const auto& [id, player] : players_) players.push_back(player);
        }
    }
    for (const Player& player : players) {
        const DirectPlayName name = player.Name();
        if (reinterpret_cast<ListPlayers>(callback)(player.id, kPlayerTypePlayer, &name, flags & kPlayersOfSession,
                                                    context) == 0) {
            break;
        }
    }
    return kOk;
}

void OwnDirectPlay::AddPlayer(const Player& player, bool announce) {
    if (announce) {
        Message message;
        message.type = kSystemCreatePlayer;
        message.player_count = static_cast<std::uint32_t>(players_.size()) + 1;
        message.player = player;
        Notify(message);
    }
    players_[player.id] = player;
}

void OwnDirectPlay::RemovePlayer(std::uint32_t id) {
    const auto player = players_.find(id);
    if (player == players_.end()) return;
    Message message;
    message.type = kSystemDestroyPlayer;
    message.player = std::move(player->second);
    players_.erase(player);
    std::erase_if(locals_, [id](const LocalPlayer& local) { return local.id == id; });
    Notify(message);
}

void OwnDirectPlay::WriteOwnPlayers(Writer* out) const {
    out->U32(static_cast<std::uint32_t>(locals_.size()));
    for (const LocalPlayer& local : locals_) players_.at(local.id).Write(out);
}

std::int32_t __stdcall OwnDirectPlay::CreatePlayer(std::uint32_t* id, const DirectPlayName* name, void* event,
                                                   const void* data, std::uint32_t size, std::uint32_t flags) {
    if (id == nullptr) return kInvalidParams;
    const std::lock_guard lock(mutex_);
    if (!open_) return kInvalidParams;
    if ((session_.desc.flags & kSessionNewPlayersDisabled) != 0 ||
        (session_.desc.max_players != 0 && players_.size() >= session_.desc.max_players)) {
        return kCantCreatePlayer;
    }
    Player player;
    player.id = own_number_ * kPlayersPerComputer + ++players_made_;
    player.flags = flags;
    if (name != nullptr) {
        player.short_name = name->shortName != nullptr ? name->shortName : "";
        player.long_name = name->longName != nullptr ? name->longName : "";
    }
    if (data != nullptr) {
        const auto* const first = static_cast<const std::uint8_t*>(data);
        player.data.assign(first, first + size);
    }
    AddPlayer(player, true);
    LocalPlayer local;
    local.id = player.id;
    local.event = event;
    locals_.push_back(std::move(local));
    Writer body;
    player.Write(&body);
    Broadcast(Frame::kPlayerCreated, body);
    *id = player.id;
    return kOk;
}

std::int32_t __stdcall OwnDirectPlay::DestroyPlayer(std::uint32_t id) {
    const std::lock_guard lock(mutex_);
    if (!open_ || players_.count(id) == 0) return kInvalidPlayer;
    if (FindLocal(id) == nullptr && !IsHost()) return kAccessDenied;
    Writer body;
    body.U32(id);
    Broadcast(Frame::kPlayerDestroyed, body);
    RemovePlayer(id);
    return kOk;
}

std::int32_t __stdcall OwnDirectPlay::GetPlayerData(std::uint32_t player, void* data, std::uint32_t* size,
                                                    std::uint32_t flags) {
    if (size == nullptr) return kInvalidParams;
    const std::lock_guard lock(mutex_);
    const auto known = players_.find(player);
    if (known == players_.end()) return kInvalidPlayer;
    const LocalPlayer* const local = FindLocal(player);
    static const std::vector<std::uint8_t> kNothing;
    const std::vector<std::uint8_t>& bytes = (flags & kLocalData) == 0 ? known->second.data
                                             : local != nullptr        ? local->local_data
                                                                       : kNothing;
    const std::uint32_t room = std::exchange(*size, static_cast<std::uint32_t>(bytes.size()));
    if (data == nullptr || room < bytes.size()) return kBufferTooSmall;
    if (!bytes.empty()) std::memcpy(data, bytes.data(), bytes.size());
    return kOk;
}

std::int32_t __stdcall OwnDirectPlay::SetPlayerData(std::uint32_t player, const void* data, std::uint32_t size,
                                                    std::uint32_t flags) {
    const std::lock_guard lock(mutex_);
    const auto known = players_.find(player);
    LocalPlayer* const local = FindLocal(player);
    if (known == players_.end()) return kInvalidPlayer;
    if (local == nullptr) return kAccessDenied;
    const auto* const first = static_cast<const std::uint8_t*>(data);
    std::vector<std::uint8_t> bytes(first, first + size);
    if ((flags & kLocalData) != 0) {
        local->local_data = std::move(bytes);
        return kOk;
    }
    known->second.data = std::move(bytes);
    Writer body;
    body.U32(player);
    body.Block(data, size);
    Broadcast(Frame::kPlayerData, body);
    Message message;  // (the player itself gets it too)
    message.type = kSystemSetPlayerData;
    message.player = known->second;
    Notify(message);
    return kOk;
}

// --- Messages --------------------------------------------------------------

std::int32_t __stdcall OwnDirectPlay::GetMessageCount(std::uint32_t player, std::uint32_t* count) {
    if (count == nullptr) return kInvalidParams;
    const std::lock_guard lock(mutex_);
    *count = 0;
    if (player != 0 && FindLocal(player) == nullptr && players_.count(player) == 0) return kInvalidPlayer;
    for (const LocalPlayer& local : locals_) {
        if (player == 0 || local.id == player) *count += static_cast<std::uint32_t>(local.queue.size());
    }
    return kOk;
}

std::int32_t __stdcall OwnDirectPlay::Receive(std::uint32_t* from, std::uint32_t* to, std::uint32_t flags, void* data,
                                              std::uint32_t* size) {
    if (from == nullptr || to == nullptr || size == nullptr) return kInvalidParams;
    const std::lock_guard lock(mutex_);
    if ((flags & kReceiveToPlayer) != 0 && FindLocal(*to) == nullptr && players_.count(*to) == 0) {
        return kInvalidPlayer;
    }
    for (LocalPlayer& local : locals_) {
        if ((flags & kReceiveToPlayer) != 0 && local.id != *to) continue;
        const auto message = std::find_if(local.queue.begin(), local.queue.end(), [&](const Message& waiting) {
            return (flags & kReceiveFromPlayer) == 0 || waiting.from == *from;
        });
        if (message == local.queue.end()) continue;
        *from = message->from;
        *to = local.id;
        const std::uint32_t needed = PackMessage(*message, nullptr);
        const std::uint32_t room = std::exchange(*size, needed);
        if (data == nullptr || room < needed) return kBufferTooSmall;
        PackMessage(*message, data);
        if ((flags & kReceivePeek) == 0) local.queue.erase(message);
        return kOk;
    }
    return kNoMessages;
}

std::int32_t __stdcall OwnDirectPlay::Send(std::uint32_t from, std::uint32_t to, std::uint32_t /*flags*/,
                                           const void* data, std::uint32_t size) {
    if (data == nullptr || size == 0) return kInvalidParams;
    const std::lock_guard lock(mutex_);
    if (players_.count(from) == 0) return kInvalidPlayer;
    if (FindLocal(from) == nullptr) return kAccessDenied;
    if (to != kAllPlayers && players_.count(to) == 0) return kInvalidParams;
    if (to == from) return kOk;  // (Windows' DirectPlay does not deliver it either.)
    const auto* const first = static_cast<const std::uint8_t*>(data);
    Message message;
    message.from = from;
    message.data.assign(first, first + size);
    Writer body;
    body.U32(from);
    body.U32(to);
    body.Block(data, size);
    if (to == kAllPlayers) {
        Notify(message, from);
        Broadcast(Frame::kMessage, body);
    } else if (LocalPlayer* const local = FindLocal(to)) {
        Queue(local, message);
    } else if (Computer* const computer = FindComputer(players_.at(to).Computer())) {
        computer->Send(Frame::kMessage, body);
    }
    return kOk;
}

// --- The thread ------------------------------------------------------------

Computer* OwnDirectPlay::FindComputer(std::uint32_t number) {
    for (Computer& computer : computers_) {
        if (computer.number == number) return &computer;
    }
    return nullptr;
}

// A new computer asks to join (we are the host).
void OwnDirectPlay::HandleJoin(Computer* computer, Reader* in) {
    const std::uint32_t protocol = in->U32();
    const Guid instance = in->Id();
    const Guid application = in->Id();
    const std::string password = in->Text();
    const std::uint16_t port = in->U16();
    session_.desc.current_players = static_cast<std::uint32_t>(players_.size());
    std::int32_t result = kOk;
    if (!in->ok() || protocol != kProtocol || !IsHost() || !(instance == session_.desc.instance) ||
        !(application == session_.desc.application)) {
        result = kNoSessions;
    } else if (password != session_.password) {
        result = kInvalidPassword;
    } else if (!session_.Joinable()) {
        result = kNoNewPlayers;
    }
    Writer body;
    body.U32(static_cast<std::uint32_t>(result));
    if (result != kOk) {
        computer->Send(Frame::kJoinAnswer, body);
        return;  // it closes the connection
    }
    const std::uint32_t number = ++last_number_;
    body.U32(number);
    body.U32(own_number_);
    session_.Write(&body);
    const auto others = std::count_if(computers_.begin(), computers_.end(),
                                      [](const Computer& other) { return other.number != 0; });
    body.U32(static_cast<std::uint32_t>(others));
    for (const Computer& other : computers_) {
        if (other.number == 0) continue;
        body.U32(other.number);
        body.U32(other.address.ip);
        body.U16(other.address.port);
    }
    computer->Send(Frame::kJoinAnswer, body);
    computer->number = number;
    computer->address.port = port;
    computer->players_known = true;  // it has none yet
    Writer own;
    WriteOwnPlayers(&own);
    computer->Send(Frame::kPlayers, own);
}

void OwnDirectPlay::HandleFrame(Computer* computer, Frame type, const std::vector<std::uint8_t>& body) {
    Reader in(body.data(), body.size());
    if (computer->number == 0) {  // it has to say who it is first
        if (type == Frame::kJoin) {
            HandleJoin(computer, &in);
        } else if (type == Frame::kHello && in.U32() == kProtocol && in.Id() == session_.desc.instance) {
            const std::uint32_t number = in.U32();
            const std::uint16_t port = in.U16();
            if (in.ok() && number != 0 && number != own_number_ && FindComputer(number) == nullptr) {
                computer->number = number;
                computer->address.port = port;
                computer->players_known = true;
                last_number_ = std::max(last_number_, number);
                Writer own;
                WriteOwnPlayers(&own);
                computer->Send(Frame::kPlayers, own);
                return;
            }
            computer->lost = true;
        } else {
            computer->lost = true;
        }
        return;
    }
    // A computer speaks for its own players only (and the host for all).
    const auto mayActFor = [computer](std::uint32_t id) { return id / kPlayersPerComputer == computer->number; };
    switch (type) {
    case Frame::kPlayers: {
        const std::uint32_t count = in.U32();
        for (std::uint32_t i = 0; i < count && in.ok(); ++i) {
            Player player;
            player.Read(&in);
            if (in.ok() && mayActFor(player.id)) AddPlayer(player, false);
        }
        computer->players_known = true;
        break;
    }
    case Frame::kPlayerCreated: {
        Player player;
        player.Read(&in);
        if (in.ok() && mayActFor(player.id) && players_.count(player.id) == 0) AddPlayer(player, true);
        break;
    }
    case Frame::kPlayerDestroyed: {
        const std::uint32_t id = in.U32();
        if (!in.ok() || (!mayActFor(id) && computer->number != host_number_)) break;
        if (LocalPlayer* const local = FindLocal(id)) {
            // The host removed our player: that is its last message.
            const auto player = players_.find(id);
            if (player == players_.end()) break;
            Message message;
            message.type = kSystemDestroyPlayer;
            message.player = std::move(player->second);
            message.player.flags |= kPlayerLocal;
            players_.erase(player);
            Queue(local, message);
        } else {
            RemovePlayer(id);
        }
        break;
    }
    case Frame::kPlayerData: {
        const std::uint32_t id = in.U32();
        std::vector<std::uint8_t> data = in.Block();
        const auto player = players_.find(id);
        if (!in.ok() || !mayActFor(id) || player == players_.end()) break;
        player->second.data = std::move(data);
        Message message;
        message.type = kSystemSetPlayerData;
        message.player = player->second;
        Notify(message);
        break;
    }
    case Frame::kSession: {
        Session changed;
        changed.Read(&in);
        changed.password = in.Text();
        changed.password_given = in.U8() != 0;
        if (!in.ok() || computer->number != host_number_) break;
        session_ = std::move(changed);
        Message message;
        message.type = kSystemSetSession;
        message.session = session_;
        Notify(message);
        break;
    }
    case Frame::kMessage: {
        Message message;
        message.from = in.U32();
        const std::uint32_t to = in.U32();
        message.data = in.Block();
        if (!in.ok() || !mayActFor(message.from)) break;
        if (to == kAllPlayers) {
            Notify(message);
        } else if (LocalPlayer* const local = FindLocal(to)) {
            Queue(local, message);
        }
        break;
    }
    case Frame::kPing:
        break;
    default:
        computer->lost = true;
        break;
    }
}

// The computers whose connection ended: their players leave; without the host
// the one with the lowest number takes over, or the session is lost.
void OwnDirectPlay::DropLostComputers() {
    for (std::size_t i = 0; i < computers_.size();) {
        if (!computers_[i].lost) {
            ++i;
            continue;
        }
        const std::uint32_t number = computers_[i].number;
        computers_.erase(computers_.begin() + static_cast<std::ptrdiff_t>(i));
        if (number == 0) continue;
        S3RE_LOG("network: computer %u left the session", number);
        std::vector<std::uint32_t> gone;
        for (const auto& [id, player] : players_) {
            if (player.Computer() == number) gone.push_back(id);
        }
        for (const std::uint32_t id : gone) RemovePlayer(id);
        if (number != host_number_) continue;
        Message message;
        if ((session_.desc.flags & kSessionMigrateHost) == 0) {
            message.type = kSystemSessionLost;
            Notify(message);
            continue;
        }
        host_number_ = own_number_;
        for (const Computer& computer : computers_) {
            if (computer.number != 0 && !computer.lost) host_number_ = std::min(host_number_, computer.number);
        }
        if (host_number_ == own_number_) {
            S3RE_LOG("network: this computer is the host now");
            ListenForSearches();
            message.type = kSystemHost;
            Notify(message);
        }
    }
}

// --- The relay ---------------------------------------------------------------

Writer OwnDirectPlay::RelayHello(RelayPurpose purpose) const {
    Writer hello;
    hello.U32(kRelayProtocol);
    hello.Text(relay_key_);
    hello.U8(static_cast<std::uint32_t>(purpose));
    return hello;
}

// A connection to another computer: what follows the relay's kConnected (it
// may have arrived with it) is the other computer's.
bool OwnDirectPlay::ConnectThroughRelay(const Writer& hello, Computer* computer) const {
    const std::vector<std::uint32_t> addresses = platform::AddressesOf(relay_host_);
    if (addresses.empty()) return false;
    computer->socket =
        platform::ConnectTo({addresses.front(), relay_port_}, static_cast<int>(kConnectTime.count()));
    if (!computer->socket.valid()) return false;
    computer->Send(RelayFrame::kHello, hello);
    const auto end = Clock::now() + kConnectTime;
    while (!computer->lost && Clock::now() < end) {
        computer->Flush();
        computer->Fetch();
        Frame type{};
        std::vector<std::uint8_t> body;
        if (computer->NextFrame(&type, &body)) return static_cast<RelayFrame>(type) == RelayFrame::kConnected;
        std::this_thread::sleep_for(milliseconds(1));
    }
    return false;
}

// Makes the control connection if there is none.
bool OwnDirectPlay::ConnectToRelay() {
    const std::lock_guard connecting(relay_connecting_);
    {
        const std::lock_guard lock(mutex_);
        if (relay_ && !relay_->lost) return true;
        last_relay_attempt_ = Clock::now();
    }
    Computer relay;
    const std::vector<std::uint32_t> addresses = platform::AddressesOf(relay_host_);
    if (!addresses.empty()) {
        relay.socket = platform::ConnectTo({addresses.front(), relay_port_}, static_cast<int>(kConnectTime.count()));
    }
    if (!relay.socket.valid()) {
        S3RE_LOG("network: the relay can't be reached");
        return false;
    }
    relay.Send(RelayFrame::kHello, RelayHello(RelayPurpose::kControl));
    const auto end = Clock::now() + kConnectTime;
    while (!relay.lost && Clock::now() < end) {
        relay.Flush();
        relay.Fetch();
        Frame type{};
        std::vector<std::uint8_t> body;
        if (!relay.NextFrame(&type, &body)) {
            std::this_thread::sleep_for(milliseconds(1));
            continue;
        }
        if (static_cast<RelayFrame>(type) != RelayFrame::kWelcome) break;
        Reader in(body.data(), body.size());
        const std::lock_guard lock(mutex_);
        relay_address_ = in.U32();
        in.Raw(relay_secret_.data(), relay_secret_.size());
        if (!in.ok()) break;
        relay_ = std::move(relay);
        published_.clear();  // (the relay forgot our session with the old connection)
        S3RE_LOG("network: connected to the relay");
        return true;
    }
    S3RE_LOG("network: the relay refused us");
    return false;
}

// Once a round of Run, without mutex_: the control connection, and the
// connections other computers asked for.
void OwnDirectPlay::TendRelay() {
    bool connect = false;
    std::vector<Caller> callers;
    {
        const std::lock_guard lock(mutex_);
        const auto now = Clock::now();
        connect = (searching_ || open_) && (!relay_ || relay_->lost) && now - last_relay_attempt_ >= kRelayRetry;
    }
    if (connect) ConnectToRelay();
    {
        const std::lock_guard lock(mutex_);
        if (relay_ && !relay_->lost) ReadRelay();
        if (publishing_ && IsHost()) Publish();
        callers.swap(callers_);
    }
    for (const Caller& caller : callers) {
        Computer computer;
        computer.address = {caller.address, 0};
        Writer hello = RelayHello(RelayPurpose::kAccept);
        hello.Raw(caller.ticket.data(), caller.ticket.size());
        if (!ConnectThroughRelay(hello, &computer)) continue;
        const std::lock_guard lock(mutex_);
        if (open_) computers_.push_back(std::move(computer));
    }
}

void OwnDirectPlay::ReadRelay() {
    const auto now = Clock::now();
    relay_->Fetch();
    Frame type{};
    std::vector<std::uint8_t> body;
    while (relay_->NextFrame(&type, &body)) {
        Reader in(body.data(), body.size());
        switch (static_cast<RelayFrame>(type)) {
        case RelayFrame::kFound: {
            const std::uint32_t number = in.U32();
            const bool matches = in.U8() != 0;
            const Address host{in.U32(), 0};
            const std::vector<std::uint8_t> answer = in.Block();
            Reader found(answer.data(), answer.size());
            if (in.ok() && number == search_number_) ReadSearchAnswer(&found, host, matches);
            break;
        }
        case RelayFrame::kIncoming: {
            Caller caller{};
            caller.address = in.U32();
            in.Raw(caller.ticket.data(), caller.ticket.size());
            if (in.ok() && open_) callers_.push_back(caller);
            break;
        }
        default:  // kPing
            break;
        }
    }
    relay_->Flush();
    if (now - relay_->last_sent >= kRelayPingInterval) relay_->Send(RelayFrame::kPing, Writer());
    if (now > relay_->last_received && now - relay_->last_received >= kSilenceLimit) relay_->lost = true;
    if (relay_->lost) S3RE_LOG("network: the connection to the relay ended");
}

// The host's entry at the relay, sent again when it changed.
void OwnDirectPlay::Publish() {
    const auto now = Clock::now();
    if (!relay_ || relay_->lost || now - last_publish_ < kPublishInterval) return;
    last_publish_ = now;
    Writer answer;
    WriteSearchAnswer(&answer);
    Writer entry;
    entry.U32(session_.desc.flags);
    entry.Id(session_.desc.instance);
    entry.Id(session_.desc.application);
    entry.Text(session_.password);
    entry.Block(answer.bytes().data(), answer.bytes().size());
    if (entry.bytes() == published_) return;
    published_ = entry.bytes();
    relay_->Send(RelayFrame::kPublish, entry);
}

void OwnDirectPlay::Run() {
    while (!stop_) {
        // What to wait for (the sockets may close meanwhile: the wait then
        // fails, and the next round has the new ones).
        std::vector<std::intptr_t> readable;
        std::vector<std::intptr_t> writable;
        {
            const std::lock_guard lock(mutex_);
            if (relay_ && !relay_->lost) {
                readable.push_back(relay_->socket.get());
                if (!relay_->unsent.empty()) writable.push_back(relay_->socket.get());
            }
            for (const Socket* const socket : {&search_socket_, &listener_, &search_listener_}) {
                if (socket->valid()) readable.push_back(socket->get());
            }
            for (const Computer& computer : computers_) {
                readable.push_back(computer.socket.get());
                if (!computer.unsent.empty()) writable.push_back(computer.socket.get());
            }
        }
        constexpr int kWaitMilliseconds = 10;  // new sockets are noticed after this
        if (!platform::WaitForSockets(readable, writable, kWaitMilliseconds)) {
            std::this_thread::sleep_for(milliseconds(5));
        }

        if (UsesRelay()) TendRelay();

        const std::lock_guard lock(mutex_);
        const auto now = Clock::now();
        if (searching_ && now - last_search_ >= kSearchInterval) SendSearch();
        if (search_socket_.valid()) ReadSearchAnswers();
        if (!open_) continue;
        if (search_listener_.valid()) AnswerSearch();
        while (listener_.valid()) {
            Address from;
            Socket socket = listener_.Accept(&from);
            if (!socket.valid()) break;
            Computer computer;
            computer.socket = std::move(socket);
            computer.address = from;
            computers_.push_back(std::move(computer));
        }
        for (Computer& computer : computers_) {
            computer.Fetch();
            Frame type{};
            std::vector<std::uint8_t> body;
            while (computer.NextFrame(&type, &body)) HandleFrame(&computer, type, body);
            if (!computer.unsent.empty()) computer.Flush();
            if (now - computer.last_sent >= kPingInterval) computer.Send(Frame::kPing, Writer());
            if (now > computer.last_received && now - computer.last_received >= kSilenceLimit) computer.lost = true;
        }
        DropLostComputers();
        changed_.notify_all();
    }
}

// ---------------------------------------------------------------------------
// IDirectPlayLobby3A: only makes addresses. (No program starts ours as a
// DirectPlay lobby would.)
// ---------------------------------------------------------------------------

class OwnDirectPlayLobby final : public DirectPlayLobby3 {
public:
    std::int32_t __stdcall QueryInterface(const void* /*id*/, void** object) override {
        *object = nullptr;
        return kNoInterface;
    }
    std::uint32_t __stdcall AddRef() override { return ++references_; }
    std::uint32_t __stdcall Release() override {
        const std::uint32_t left = --references_;
        if (left == 0) delete this;
        return left;
    }
    std::int32_t __stdcall Connect(std::uint32_t, IUnknownVirtuals**, void*) override { return kNotLobbied; }
    std::int32_t __stdcall GetConnectionSettings(std::uint32_t, void*, std::uint32_t*) override { return kNotLobbied; }
    std::int32_t __stdcall SetConnectionSettings(std::uint32_t, std::uint32_t, const void*) override {
        return kNotLobbied;
    }
    std::int32_t __stdcall CreateCompoundAddress(const void* elements, std::uint32_t count, void* address,
                                                 std::uint32_t* size) override {
        const std::vector<std::uint8_t> made = MakeAddress(static_cast<const AddressElement*>(elements), count);
        const std::uint32_t room = std::exchange(*size, static_cast<std::uint32_t>(made.size()));
        if (address == nullptr || room < made.size()) return kBufferTooSmall;
        std::memcpy(address, made.data(), made.size());
        return kOk;
    }

    // Not used by the game.
    std::int32_t __stdcall CreateAddress() override { return kUnsupported; }
    std::int32_t __stdcall EnumAddress() override { return kUnsupported; }
    std::int32_t __stdcall EnumAddressTypes() override { return kUnsupported; }
    std::int32_t __stdcall EnumLocalApplications() override { return kUnsupported; }
    std::int32_t __stdcall ReceiveLobbyMessage() override { return kUnsupported; }
    std::int32_t __stdcall RunApplication() override { return kUnsupported; }
    std::int32_t __stdcall SendLobbyMessage() override { return kUnsupported; }
    std::int32_t __stdcall SetLobbyMessageEvent() override { return kUnsupported; }

private:
    virtual ~OwnDirectPlayLobby() = default;
    std::atomic<std::uint32_t> references_{1};
};

}  // namespace

DirectPlay4* CreateOwnDirectPlay(const NetworkOptions& options) { return new OwnDirectPlay(options); }

DirectPlayLobby3* CreateOwnDirectPlayLobby() { return new OwnDirectPlayLobby(); }

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS

namespace {

bool IsSet(const char* variable) {
    char value[4] = {};
    return LauncherOption(variable, value, sizeof(value)) == 1 && value[0] == '1';
}

std::string Option(const char* variable) {
    char value[256] = {};
    const std::uint32_t length = LauncherOption(variable, value, sizeof(value));
    return length < sizeof(value) ? std::string(value, length) : std::string();
}

}  // namespace

bool NewOwnNetwork(const void* classId, void** object) {
    if (std::memcmp(classId, game::g_clsidDirectPlay.get(), sizeof(Guid)) == 0) {
        *object = CreateOwnDirectPlay(
            {IsSet("S3RE_NETWORK_LOOPBACK"), Option("S3RE_NETWORK_RELAY"), Option("S3RE_NETWORK_RELAY_KEY")});
        return true;
    }
    if (std::memcmp(classId, game::g_clsidDirectPlayLobby.get(), sizeof(Guid)) == 0) {
        *object = CreateOwnDirectPlayLobby();
        return true;
    }
    return false;
}

#endif

}  // namespace s3re::host

// Carrying a session over TCP/IP:
//   - Every computer of a session has a TCP connection to every other one.
//     Messages of one sender arrive in their order; none gets lost.
//   - The session's host answers searches on a UDP port (the first free one
//     of kSearchPorts); a search goes to the address the player typed, or to
//     the whole local network.
//   - Joining: the new computer asks the host over TCP, gets a computer number
//     and the other computers' addresses, and connects to each of them. Each
//     sends its own players; Join returns when all have.
//   - When the host's computer leaves, the one with the lowest number becomes
//     the host (kSessionMigrateHost) and its player is told (Message::Kind::kHost).
//
// With a relay (relay_settings.h; off by default) no port is opened; every
// connection goes out to a relay (our Go server, tools/lobby_server/relay),
// which joins them in pairs. A computer's address is then the relay's number
// for it, in Address::ip with port 0; the rest works as with direct
// connections. Protocol: docs/network_layer.md, "The relay".
// An address the player typed is searched directly too, and a session found
// there is joined directly: a session goes either way, never both.

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "host/network_bytes.h"
#include "host/play_transport.h"
#include "host/relay_settings.h"
#include "platform/connection.h"
#include "log.h"
#include "system/program.h"

namespace s3re::host {

namespace {

using platform::Socket;

constexpr std::uint32_t kProtocol = 0x314e3353;  // "S3N1": the first word of every search and join
constexpr std::uint16_t kSearchPorts[] = {47625, 47626, 47627, 47628};  // (47624 was DirectPlay's)
constexpr std::uint16_t kFirstGamePort = 47630;  // the TCP port: the first free one from here, else any
constexpr std::uint16_t kGamePortCount = 30;

constexpr std::size_t kMaxFrame = 1u << 20;             // a longer frame is no frame of ours
constexpr std::size_t kMaxPacket = 8 * 1024;            // a search or its answer
constexpr std::uint32_t kPlayersPerComputer = 0x10000;  // player id = computer * this + a count

constexpr milliseconds kSearchInterval{500};  // between two searches of an ongoing one
constexpr milliseconds kConnectTime{5000};    // connecting to a computer
constexpr milliseconds kJoinTime{15000};      // until all computers sent their players
constexpr milliseconds kPingInterval{2000};
constexpr milliseconds kSilenceLimit{30000};  // no word for this long: the computer is gone
constexpr milliseconds kCloseTime{1000};      // for the last messages to go out

enum class Packet : std::uint8_t { kSearch = 1, kSessionFound };
enum class Frame : std::uint8_t {
    kJoin = 1,    // a new computer to the host
    kJoinAnswer,  // the result; the session and its computers
    kHello,       // a new computer to the others
    kPlayers,     // the sender's players (the first frame to a new computer)
    kPlayerCreated,
    kPlayerDestroyed,
    kPlayerData,
    kSession,  // the host changed the description
    kMessage,
    kPing,
};

// The relay's frames (tools/lobby_server/relay/relay.go).
constexpr std::uint32_t kRelayProtocol = 0x32523353;  // "S3R2"
constexpr milliseconds kRelayPingInterval{10000};
constexpr milliseconds kRelayRetry{2000};      // between two attempts to reach it
constexpr milliseconds kPublishInterval{200};  // between two looks at whether the search answer changed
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

void WriteSession(const CRunningSession& session, Writer* out) {
    out->U32(session.flags);
    out->Id(session.instance);
    out->Id(session.application);
    out->U32(session.max_players);
    out->U32(session.current_players);
    out->U32(session.build[0]);
    out->U32(session.build[1]);
    out->U32(session.version);
    out->U32(session.options);
    out->Text(session.name);
}
CRunningSession ReadSession(Reader* in) {
    CRunningSession session;
    session.flags = in->U32();
    session.instance = in->Id();
    session.application = in->Id();
    session.max_players = in->U32();
    session.current_players = in->U32();
    session.build[0] = in->U32();
    session.build[1] = in->U32();
    session.version = in->U32();
    session.options = in->U32();
    session.name = in->Text();
    return session;
}

void WritePlayer(const Player& player, Writer* out) {
    out->U32(player.id);
    out->U32(0);  // (not used)
    out->Text(player.short_name);
    out->Text(player.long_name);
    out->Block(player.data.data(), player.data.size());
}
Player ReadPlayer(Reader* in) {
    Player player;
    player.id = in->U32();
    in->U32();  // (not used)
    player.short_name = in->Text();
    player.long_name = in->Text();
    player.data = in->Block();
    return player;
}
std::uint32_t ComputerOf(std::uint32_t player) { return player / kPlayersPerComputer; }

// The connection to another computer of the session.
struct Computer {
    std::uint32_t number = 0;         // 0: it has not said who it is yet
    platform::Connection connection;  // encrypted when it goes through the relay
    Address address;                  // where it accepts connections
    std::vector<std::uint8_t> received;
    std::vector<std::uint8_t> unsent;
    Clock::time_point last_received = Clock::now();
    Clock::time_point last_sent = Clock::now();
    bool players_known = false;
    bool lost = false;

    void Send(RelayFrame type, const Writer& body) { Send(static_cast<Frame>(type), body); }
    void Send(Frame type, const Writer& body) {
        if (lost) {
            return;
        }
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
            const int sent = connection.Send(unsent.data() + done, unsent.size() - done);
            if (sent <= 0) {
                if (sent < 0) {
                    lost = true;
                }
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
            const int got = connection.Receive(buffer, sizeof(buffer));
            if (got > 0) {
                received.insert(received.end(), buffer, buffer + got);
                last_received = Clock::now();
                continue;
            }
            if (got < 0) {
                lost = true;
            }
            return;
        }
    }
    // The next whole frame; false when there is none yet.
    bool NextFrame(Frame* type, std::vector<std::uint8_t>* body) {
        constexpr std::size_t kLengthBytes = 4;
        if (received.size() < kLengthBytes) {
            return false;
        }
        const std::uint32_t length = Reader(received.data(), kLengthBytes).U32();
        if (length == 0 || length > kMaxFrame) {
            lost = true;
            received.clear();
            return false;
        }
        if (received.size() < kLengthBytes + length) {
            return false;
        }
        const std::uint8_t kind = received[kLengthBytes];
        *type = static_cast<Frame>(kind);
        const auto first = received.begin() + static_cast<std::ptrdiff_t>(kLengthBytes);
        body->assign(first + 1, first + static_cast<std::ptrdiff_t>(length));
        received.erase(received.begin(), first + static_cast<std::ptrdiff_t>(length));
        return true;
    }
};

class OwnTransport final : public Transport {
public:
    OwnTransport(PlaySession* play, const NetworkOptions& options)
        : Transport(play), loopback_only_(options.loopback_only), relay_key_(options.relay_key) {
        if (const auto relay = RelayAddressOf(options.relay)) {
            relay_server_ = *relay;
        } else if (!options.relay.empty()) {
            S3RE_LOG("network: ERROR: \"%s\" is no address of a relay (%s): no relay is used", options.relay.c_str(),
                     kServerAddressForm);
        }
    }
    ~OwnTransport() override {
        Stop();
        if (relay_connector_.joinable()) {
            relay_connector_.join();
        }
    }

    void SearchSoon() override { last_search_ = {}; }
    void SearchNow(std::unique_lock<std::mutex>* lock) override {
        if (SearchesDirectly()) {
            SendDirectSearch();  // (first: the relay may keep us waiting)
        }
        if (HasRelay()) {
            lock->unlock();
            ConnectToRelay();
            lock->lock();
        }
        SendSearch();
    }
    NetworkError Host(std::unique_lock<std::mutex>* lock, const CRunningSession& wanted,
                      const std::string& password) override;
    NetworkError Join(std::unique_lock<std::mutex>* lock, const Guid& application, const std::string& password,
                      const Found& found) override;
    void Leave(std::unique_lock<std::mutex>* lock) override;
    bool IsHost() const override { return play_.open && host_number_ == own_number_; }
    std::uint32_t NewPlayerId() override { return own_number_ * kPlayersPerComputer + ++players_made_; }
    void PlayerCreated(const Player& player) override;
    void PlayerDestroyed(std::uint32_t id) override;
    void PlayerDataSet(const Player& player) override;
    void SessionChanged() override;
    void Send(std::uint32_t from, std::uint32_t to, std::span<const std::uint8_t> data) override;

private:
    std::uint32_t AnyAddress() const { return loopback_only_ ? platform::kThisComputer : platform::kAnyComputer; }

    // (All below with the mutex held.)
    bool ListenForComputers(std::unique_lock<std::mutex>* lock, bool relayed);
    void ListenForSearches();
    void AnswerSearch();
    void WriteSearchAnswer(Writer* out);
    void ReadSearchAnswer(Reader* in, const Address& host, bool relayed, bool passwordMatches);
    void SendSearch();
    void SendDirectSearch();
    void ReadSearchAnswers();
    Computer* FindComputer(std::uint32_t number);
    void Broadcast(Frame type, const Writer& body) {
        for (Computer& computer : computers_) {
            if (computer.number != 0) {
                computer.Send(type, body);
            }
        }
    }
    void WriteOwnPlayers(Writer* out) const;
    void HandleFrame(Computer* computer, Frame type, const std::vector<std::uint8_t>& body);
    void HandleJoin(Computer* computer, Reader* in);
    void DropLostComputers();
    void Reset();

    // The relay. (These two without the mutex: they wait for the network.)
    bool HasRelay() const { return !relay_server_.host.empty(); }
    // With a relay only at the address the player typed: nobody else is asked, in the local network neither.
    bool SearchesDirectly() const { return !HasRelay() || !play_.search_host.empty(); }
    bool ConnectToRelay();
    void ConnectToRelaySoon();
    platform::SecureResult ReachRelay() const;
    bool ConnectThroughRelay(const Writer& hello, Computer* computer) const;
    Writer RelayHello(RelayPurpose purpose) const;
    void TendRelay();
    void ReadRelay();
    void Publish();
    bool TryRelay();

    void Round() override;

    const bool loopback_only_;

    // Searching.
    Socket search_socket_;
    Clock::time_point last_search_{};
    std::vector<Address> search_targets_;

    // The relay's side.
    ServerAddress relay_server_;  // no host: direct connections
    const std::string relay_key_;
    std::mutex relay_connecting_;      // one attempt at a time; taken before the session's
    std::optional<Computer> relay_;    // the control connection
    std::uint32_t relay_address_ = 0;  // ours, for the others
    std::array<std::uint8_t, 16> relay_secret_{};
    Clock::time_point last_relay_attempt_{};  // its end
    std::thread relay_connector_;             // (started by our thread alone, and joined by it or after its end)
    std::atomic<bool> relay_connector_busy_ = false;
    struct Caller {
        std::uint32_t address;
        std::array<std::uint8_t, 16> ticket;
    };
    std::vector<Caller> callers_;  // computers that want a connection to us
    bool publishing_ = false;
    std::vector<std::uint8_t> published_;
    Clock::time_point last_publish_{};

    // The open session.
    bool relayed_ = false;  // all its connections go through the relay (else none does)
    std::uint32_t own_number_ = 0;
    std::uint32_t host_number_ = 0;
    std::uint32_t last_number_ = 0;  // the highest number given to a computer
    std::uint32_t players_made_ = 0;
    Socket listener_;
    Socket search_listener_;  // the host's
    std::deque<Computer> computers_;
};

// --- Searching for sessions ------------------------------------------------

void OwnTransport::SendSearch() {
    last_search_ = Clock::now();
    if (relay_ && !relay_->lost) {
        Writer search;
        search.U32(play_.search_number);
        search.Id(play_.search_application);
        search.Text(play_.search_password);
        relay_->Send(RelayFrame::kSearch, search);
    }
    if (SearchesDirectly()) {
        SendDirectSearch();
    }
}

void OwnTransport::SendDirectSearch() {
    if (!search_socket_.valid()) {
        Socket socket = Socket::Udp();
        if (!socket.valid() || !socket.Bind({AnyAddress(), 0})) {
            return;
        }
        socket.AllowBroadcast();
        search_socket_ = std::move(socket);
    }
    if (search_targets_.empty()) {
        std::vector<std::uint32_t> computers;
        if (loopback_only_) {
            computers = {platform::kThisComputer};
        } else if (play_.search_host.empty()) {
            computers = platform::BroadcastAddresses(search_socket_);
            computers.push_back(platform::kThisComputer);
        } else {
            computers = platform::AddressesOf(play_.search_host);
        }
        for (const std::uint32_t computer : computers) {
            for (const std::uint16_t port : kSearchPorts) {
                search_targets_.push_back({computer, port});
            }
        }
    }
    Writer packet;
    packet.U32(kProtocol);
    packet.U8(static_cast<std::uint32_t>(Packet::kSearch));
    packet.U32(play_.search_number);
    packet.Id(play_.search_application);
    packet.Text(play_.search_password);
    for (const Address& target : search_targets_) {
        search_socket_.SendTo(target, packet.bytes().data(), packet.bytes().size());
    }
}

// The host's side: every search for this game gets the session and its
// players. (The searching computer decides what to show.)
void OwnTransport::AnswerSearch() {
    for (;;) {
        std::uint8_t buffer[kMaxPacket];
        Address sender;
        const int got = search_listener_.ReceiveFrom(&sender, buffer, sizeof(buffer));
        if (got < 0) {
            return;
        }
        Reader in(buffer, static_cast<std::size_t>(got));
        if (in.U32() != kProtocol || in.U8() != static_cast<std::uint8_t>(Packet::kSearch)) {
            continue;
        }
        const std::uint32_t number = in.U32();
        const Guid application = in.Id();
        const std::string password = in.Text();
        if (!in.ok() || !IsHost()) {
            continue;
        }
        if (application != Guid{} && application != play_.session.application) {
            continue;
        }
        const bool matches = password == play_.password;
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

void OwnTransport::WriteSearchAnswer(Writer* out) {
    play_.session.current_players = play_.PlayerCount();
    WriteSession(play_.session, out);
    out->U32(play_.PlayerCount());
    for (const auto& [id, player] : play_.players) {
        out->U32(id);
        out->Text(player.short_name);
        out->Text(player.long_name);
    }
}

void OwnTransport::ReadSearchAnswers() {
    for (;;) {
        std::uint8_t buffer[kMaxPacket];
        Address sender;
        const int got = search_socket_.ReceiveFrom(&sender, buffer, sizeof(buffer));
        if (got < 0) {
            return;
        }
        Reader in(buffer, static_cast<std::size_t>(got));
        if (in.U32() != kProtocol || in.U8() != static_cast<std::uint8_t>(Packet::kSessionFound)) {
            continue;
        }
        if (in.U32() != play_.search_number) {
            continue;
        }
        const Address host{sender.ip, in.U16()};
        const bool matches = in.U8() != 0;
        ReadSearchAnswer(&in, host, false, matches);
    }
}

void OwnTransport::ReadSearchAnswer(Reader* in, const Address& host, bool relayed, bool passwordMatches) {
    Found found;
    found.host = host;
    found.relayed = relayed;
    found.password_matches = passwordMatches;
    found.session = ReadSession(in);
    const std::uint32_t count = in->U32();
    for (std::uint32_t i = 0; i < count && in->ok(); ++i) {
        Player player;
        player.id = in->U32();
        player.short_name = in->Text();
        player.long_name = in->Text();
        found.players.push_back(std::move(player));
    }
    if (!in->ok()) {
        return;
    }
    found.seen = Clock::now();
    if (Found* const known = play_.FindFound(found.session.instance)) {
        // (The answers over several networks: the address first heard of stays.)
        if (known->host.ip != found.host.ip && Clock::now() - known->seen < kSearchInterval) {
            found.host = known->host;
            found.relayed = known->relayed;
        }
        *known = std::move(found);
    } else {
        play_.found.push_back(std::move(found));
    }
    play_.changed.notify_all();
}

// --- Opening and closing ---------------------------------------------------

bool OwnTransport::ListenForComputers(std::unique_lock<std::mutex>* lock, bool relayed) {
    if (relayed) {  // it tells us of them
        lock->unlock();
        const bool connected = ConnectToRelay();
        lock->lock();
        return connected;
    }
    for (std::uint32_t i = 0; i <= kGamePortCount; ++i) {
        Socket socket = Socket::Tcp();
        const std::uint32_t port = i < kGamePortCount ? kFirstGamePort + i : 0;
        if (!socket.valid()) {
            return false;
        }
        if (!socket.Bind({AnyAddress(), static_cast<std::uint16_t>(port)})) {
            continue;
        }
        if (!socket.Listen()) {
            continue;
        }
        listener_ = std::move(socket);
        return true;
    }
    return false;
}

void OwnTransport::ListenForSearches() {
    if (relayed_) {
        publishing_ = true;
        published_.clear();
        last_publish_ = {};
        return;
    }
    for (const std::uint16_t port : kSearchPorts) {
        Socket socket = Socket::Udp();
        if (!socket.valid() || !socket.Bind({AnyAddress(), port})) {
            continue;
        }
        search_listener_ = std::move(socket);
        return;
    }
    S3RE_LOG("network: no free port for searches (%u to %u): the session can't be found", kSearchPorts[0],
             kSearchPorts[std::size(kSearchPorts) - 1]);
}

NetworkError OwnTransport::Host(std::unique_lock<std::mutex>* lock, const CRunningSession& wanted,
                                const std::string& password) {
    if (!ListenForComputers(lock, HasRelay())) {
        return NetworkError::kNoConnection;
    }
    relayed_ = HasRelay();
    play_.session = wanted;
    play_.password = password;
    if (NewUniqueNumber(&play_.session.instance) < 0) {
        return NetworkError::kNoConnection;
    }
    own_number_ = host_number_ = last_number_ = 1;
    play_.open = true;
    play_.searching = false;
    ListenForSearches();
    Start();
    S3RE_LOG("network: session \"%s\" opened (TCP port %u)", play_.session.name.c_str(), listener_.Port());
    return NetworkError::kNone;
}

NetworkError OwnTransport::Join(std::unique_lock<std::mutex>* lock, const Guid& application,
                                const std::string& password, const Found& found) {
    const Address hostAddress = found.host;
    const bool relayed = found.relayed;
    if (!ListenForComputers(lock, relayed)) {
        return NetworkError::kNoConnection;
    }

    // The host's answer (without the lock: this can take a while).
    Computer host;
    host.address = hostAddress;
    NetworkError result = NetworkError::kNoConnection;
    std::vector<std::uint8_t> answer;
    Writer request;
    request.U32(kProtocol);
    request.Id(found.session.instance);
    request.Id(application);
    request.Text(password);
    request.U16(listener_.Port());
    lock->unlock();
    const auto connect = [this, relayed](Computer* computer) {
        if (!relayed) {
            computer->connection =
                platform::Connection(platform::ConnectTo(computer->address, static_cast<int>(kConnectTime.count())));
            return;
        }
        Writer hello = RelayHello(RelayPurpose::kConnect);
        {
            const std::lock_guard guard(play_.mutex);
            hello.Raw(relay_secret_.data(), relay_secret_.size());
        }
        hello.U32(computer->address.ip);
        if (!ConnectThroughRelay(hello, computer)) {
            computer->connection.Close();
        }
    };
    connect(&host);
    if (host.connection.valid()) {
        host.Send(Frame::kJoin, request);
        const auto end = Clock::now() + kConnectTime;
        Frame type{};
        while (!host.lost && Clock::now() < end) {
            host.Flush();
            host.Fetch();
            if (host.NextFrame(&type, &answer)) {
                if (type == Frame::kJoinAnswer) {
                    result = static_cast<NetworkError>(Reader(answer.data(), answer.size()).U32());
                }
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
    CRunningSession session;
    std::uint32_t ownNumber = 0;
    if (result == NetworkError::kNone) {
        Reader in(answer.data(), answer.size());
        in.U32();
        ownNumber = in.U32();
        host.number = in.U32();
        session = ReadSession(&in);
        const std::uint32_t count = in.U32();
        for (std::uint32_t i = 0; i < count && in.ok(); ++i) {
            Other other{};
            other.number = in.U32();
            other.address.ip = in.U32();
            other.address.port = in.U16();
            // A computer the host reaches as "this computer" is the host's.
            if (!relayed && other.address.IsThisComputer()) {
                other.address.ip = hostAddress.ip;
            }
            others.push_back(other);
        }
        if (!in.ok()) {
            result = NetworkError::kNoConnection;
        }
        Writer hello;
        hello.U32(kProtocol);
        hello.Id(session.instance);
        hello.U32(ownNumber);
        hello.U16(listener_.Port());
        computers.push_back(std::move(host));
        for (const Other& other : others) {
            if (result != NetworkError::kNone) {
                break;
            }
            Computer computer;
            computer.number = other.number;
            computer.address = other.address;
            connect(&computer);
            if (!computer.connection.valid()) {
                S3RE_LOG("network: computer %u of the session can't be reached", other.number);
                result = NetworkError::kNoConnection;
                break;
            }
            computer.Send(Frame::kHello, hello);
            computers.push_back(std::move(computer));
        }
    }
    lock->lock();
    if (result != NetworkError::kNone) {
        listener_.Close();
        return result;  // (the caller logs it)
    }

    play_.session = session;
    play_.password = password;
    relayed_ = relayed;
    own_number_ = ownNumber;
    last_number_ = ownNumber;
    host_number_ = computers.front().number;
    for (Computer& computer : computers) {
        last_number_ = std::max(last_number_, computer.number);
        computers_.push_back(std::move(computer));
    }
    play_.open = true;
    Start();
    const bool complete = play_.changed.wait_for(*lock, kJoinTime, [this] {
        return computers_.empty() || std::all_of(computers_.begin(), computers_.end(), [](const Computer& computer) {
                   return computer.number == 0 || computer.players_known;
               });
    });
    if (!complete || computers_.empty()) {
        Reset();
        return NetworkError::kNoConnection;
    }
    S3RE_LOG("network: joined session \"%s\" as computer %u of %u", play_.session.name.c_str(), own_number_,
             static_cast<unsigned>(computers_.size() + 1));
    return NetworkError::kNone;
}

void OwnTransport::Reset() {
    listener_.Close();
    search_listener_.Close();
    if (publishing_ && relay_) {
        relay_->Send(RelayFrame::kUnpublish, Writer());
    }
    publishing_ = false;
    relayed_ = false;
    callers_.clear();
    computers_.clear();
    play_.Reset();
    own_number_ = host_number_ = last_number_ = 0;
    players_made_ = 0;
}

void OwnTransport::Leave(std::unique_lock<std::mutex>* lock) {
    // The connections leave the session; what is still to be sent goes out,
    // then the other side ends its half too.
    std::deque<Computer> leaving = std::move(computers_);
    Reset();
    lock->unlock();
    const auto end = Clock::now() + kCloseTime;
    for (Computer& computer : leaving) {
        while (!computer.lost && !computer.unsent.empty() && Clock::now() < end) {
            computer.Flush();
            if (!computer.unsent.empty()) {
                std::this_thread::sleep_for(milliseconds(1));
            }
        }
        computer.connection.EndSending();
    }
    for (Computer& computer : leaving) {
        while (!computer.lost && Clock::now() < end) {
            computer.Fetch();
            computer.received.clear();
            if (!computer.lost) {
                std::this_thread::sleep_for(milliseconds(1));
            }
        }
    }
}

// --- What the game's calls tell the others ----------------------------------

void OwnTransport::PlayerCreated(const Player& player) {
    Writer body;
    WritePlayer(player, &body);
    Broadcast(Frame::kPlayerCreated, body);
}

void OwnTransport::PlayerDestroyed(std::uint32_t id) {
    Writer body;
    body.U32(id);
    Broadcast(Frame::kPlayerDestroyed, body);
}

void OwnTransport::PlayerDataSet(const Player& player) {
    Writer body;
    body.U32(player.id);
    body.Block(player.data.data(), player.data.size());
    Broadcast(Frame::kPlayerData, body);
}

void OwnTransport::SessionChanged() {
    Writer body;
    WriteSession(play_.session, &body);
    body.Text(play_.password);
    body.U8(1);  // (not used: whether there is a password)
    Broadcast(Frame::kSession, body);
}

void OwnTransport::Send(std::uint32_t from, std::uint32_t to, std::span<const std::uint8_t> data) {
    Writer body;
    body.U32(from);
    body.U32(to);
    body.Block(data.data(), data.size());
    if (to == NetworkSession::kAllPlayers) {
        Broadcast(Frame::kMessage, body);
    } else if (Computer* const computer = FindComputer(ComputerOf(to))) {
        computer->Send(Frame::kMessage, body);
    }
}

void OwnTransport::WriteOwnPlayers(Writer* out) const {
    out->U32(static_cast<std::uint32_t>(play_.locals.size()));
    for (const LocalPlayer& local : play_.locals) {
        WritePlayer(play_.players.at(local.id), out);
    }
}

// --- The thread ------------------------------------------------------------

Computer* OwnTransport::FindComputer(std::uint32_t number) {
    for (Computer& computer : computers_) {
        if (computer.number == number) {
            return &computer;
        }
    }
    return nullptr;
}

// A new computer asks to join (we are the host).
void OwnTransport::HandleJoin(Computer* computer, Reader* in) {
    const std::uint32_t protocol = in->U32();
    const Guid instance = in->Id();
    const Guid application = in->Id();
    const std::string password = in->Text();
    const std::uint16_t port = in->U16();
    play_.session.current_players = play_.PlayerCount();
    NetworkError result = NetworkError::kNone;
    if (!in->ok() || protocol != kProtocol || !IsHost() || instance != play_.session.instance ||
        application != play_.session.application) {
        result = NetworkError::kNoSessions;
    } else if (password != play_.password) {
        result = NetworkError::kInvalidPassword;
    } else if (!Joinable(play_.session)) {
        result = NetworkError::kClosedToNewPlayers;
    }
    Writer body;
    body.U32(static_cast<std::uint32_t>(result));
    if (result != NetworkError::kNone) {
        computer->Send(Frame::kJoinAnswer, body);
        return;  // it closes the connection
    }
    const std::uint32_t number = ++last_number_;
    body.U32(number);
    body.U32(own_number_);
    WriteSession(play_.session, &body);
    const auto others =
        std::count_if(computers_.begin(), computers_.end(), [](const Computer& other) { return other.number != 0; });
    body.U32(static_cast<std::uint32_t>(others));
    for (const Computer& other : computers_) {
        if (other.number == 0) {
            continue;
        }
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

void OwnTransport::HandleFrame(Computer* computer, Frame type, const std::vector<std::uint8_t>& body) {
    Reader in(body.data(), body.size());
    if (computer->number == 0) {  // it has to say who it is first
        if (type == Frame::kJoin) {
            HandleJoin(computer, &in);
        } else if (type == Frame::kHello && in.U32() == kProtocol && in.Id() == play_.session.instance) {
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
            const Player player = ReadPlayer(&in);
            if (in.ok() && mayActFor(player.id)) {
                play_.AddPlayer(player, false);
            }
        }
        computer->players_known = true;
        break;
    }
    case Frame::kPlayerCreated: {
        const Player player = ReadPlayer(&in);
        if (in.ok() && mayActFor(player.id) && play_.players.count(player.id) == 0) {
            play_.AddPlayer(player, true);
        }
        break;
    }
    case Frame::kPlayerDestroyed: {
        const std::uint32_t id = in.U32();
        if (!in.ok() || (!mayActFor(id) && computer->number != host_number_)) {
            break;
        }
        if (LocalPlayer* const local = play_.FindLocal(id)) {
            play_.LoseLocalPlayer(local);
        } else {
            play_.RemovePlayer(id);
        }
        break;
    }
    case Frame::kPlayerData: {
        const std::uint32_t id = in.U32();
        std::vector<std::uint8_t> data = in.Block();
        if (in.ok() && mayActFor(id)) {
            play_.SetPlayerData(id, std::move(data));
        }
        break;
    }
    case Frame::kSession: {
        const CRunningSession changed = ReadSession(&in);
        const std::string password = in.Text();
        in.U8();  // (not used)
        if (!in.ok() || computer->number != host_number_) {
            break;
        }
        play_.password = password;
        play_.ChangeSession(changed);
        break;
    }
    case Frame::kMessage: {
        Message message;
        message.from = in.U32();
        const std::uint32_t to = in.U32();
        message.data = in.Block();
        if (!in.ok() || !mayActFor(message.from)) {
            break;
        }
        if (to == NetworkSession::kAllPlayers) {
            play_.Notify(message);
        } else if (LocalPlayer* const local = play_.FindLocal(to)) {
            PlaySession::Queue(local, message);
        }
        break;
    }
    case Frame::kPing: break;
    default: computer->lost = true; break;
    }
}

// The computers whose connection ended: their players leave; without the host
// the one with the lowest number takes over, or the session is lost.
void OwnTransport::DropLostComputers() {
    for (std::size_t i = 0; i < computers_.size();) {
        if (!computers_[i].lost) {
            ++i;
            continue;
        }
        const std::uint32_t number = computers_[i].number;
        computers_.erase(computers_.begin() + static_cast<std::ptrdiff_t>(i));
        if (number == 0) {
            continue;
        }
        S3RE_LOG("network: computer %u left the session", number);
        std::vector<std::uint32_t> gone;
        for (const auto& [id, player] : play_.players) {
            if (ComputerOf(player.id) == number) {
                gone.push_back(id);
            }
        }
        for (const std::uint32_t id : gone) {
            play_.RemovePlayer(id);
        }
        if (number != host_number_) {
            continue;
        }
        if ((play_.session.flags & kSessionMigrateHost) == 0) {
            play_.Notify({.kind = Message::Kind::kSessionLost});
            continue;
        }
        host_number_ = own_number_;
        for (const Computer& computer : computers_) {
            if (computer.number != 0 && !computer.lost) {
                host_number_ = std::min(host_number_, computer.number);
            }
        }
        if (host_number_ == own_number_) {
            S3RE_LOG("network: this computer is the host now");
            ListenForSearches();
            play_.Notify({.kind = Message::Kind::kHost});
        }
    }
}

// --- The relay ---------------------------------------------------------------

Writer OwnTransport::RelayHello(RelayPurpose purpose) const {
    Writer hello;
    hello.U32(kRelayProtocol);
    hello.Text(relay_key_);
    hello.U8(static_cast<std::uint32_t>(purpose));
    return hello;
}

platform::SecureResult OwnTransport::ReachRelay() const {
    const std::vector<std::uint32_t> addresses = platform::AddressesOf(relay_server_.host);
    if (addresses.empty()) {
        platform::SecureResult unknown;
        unknown.problem = "nobody knows its name";
        return unknown;
    }
    return platform::ConnectSecurely({addresses.front(), relay_server_.port}, static_cast<int>(kConnectTime.count()),
                                     relay_server_.key);
}

// A connection to another computer: what follows the relay's kConnected (it
// may have arrived with it) is the other computer's.
bool OwnTransport::ConnectThroughRelay(const Writer& hello, Computer* computer) const {
    platform::SecureResult reached = ReachRelay();
    if (!reached.connection.valid()) {
        S3RE_LOG("network: no connection through the relay: %s", reached.problem.c_str());
        return false;
    }
    computer->connection = std::move(reached.connection);
    computer->Send(RelayFrame::kHello, hello);
    const auto end = Clock::now() + kConnectTime;
    while (!computer->lost && Clock::now() < end) {
        computer->Flush();
        computer->Fetch();
        Frame type{};
        std::vector<std::uint8_t> body;
        if (computer->NextFrame(&type, &body)) {
            return static_cast<RelayFrame>(type) == RelayFrame::kConnected;
        }
        std::this_thread::sleep_for(milliseconds(1));
    }
    return false;
}

// Makes the control connection if there is none.
bool OwnTransport::ConnectToRelay() {
    const std::lock_guard connecting(relay_connecting_);
    {
        const std::lock_guard lock(play_.mutex);
        if (relay_ && !relay_->lost) {
            return true;
        }
    }
    const bool connected = TryRelay();
    const std::lock_guard lock(play_.mutex);
    last_relay_attempt_ = Clock::now();
    return connected;
}

bool OwnTransport::TryRelay() {
    Computer relay;
    platform::SecureResult reached = ReachRelay();
    if (!reached.connection.valid()) {
        S3RE_LOG("network: no connection to the relay: %s", reached.problem.c_str());
        return false;
    }
    relay.connection = std::move(reached.connection);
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
        if (static_cast<RelayFrame>(type) != RelayFrame::kWelcome) {
            break;
        }
        Reader in(body.data(), body.size());
        const std::lock_guard lock(play_.mutex);
        relay_address_ = in.U32();
        in.Raw(relay_secret_.data(), relay_secret_.size());
        if (!in.ok()) {
            break;
        }
        relay_ = std::move(relay);
        published_.clear();  // (the relay forgot our session with the old connection)
        if (relay_server_.key) {
            S3RE_LOG("network: connected to the relay, encrypted; its key is the one in its address");
        } else {
            S3RE_LOG(
                "network: WARNING: connected to the relay, encrypted, but NOT CHECKED whether it is the right one: its "
                "address came without a fingerprint. The key it has shown: #%s",
                platform::TextOf(reached.server).c_str());
        }
        return true;
    }
    S3RE_LOG("network: the relay refused us");
    return false;
}

// The same beside our thread, which goes on meanwhile: a relay that doesn't answer takes kConnectTime, and a direct
// search or the connections of a running game can't wait for that.
void OwnTransport::ConnectToRelaySoon() {
    if (relay_connector_busy_) {
        return;
    }
    if (relay_connector_.joinable()) {
        relay_connector_.join();
    }
    relay_connector_busy_ = true;
    relay_connector_ = std::thread([this] {
        ConnectToRelay();
        relay_connector_busy_ = false;
    });
}

// Once a round of Run, without play_.mutex: the control connection, and the
// connections other computers asked for.
void OwnTransport::TendRelay() {
    bool connect = false;
    std::vector<Caller> callers;
    {
        const std::lock_guard lock(play_.mutex);
        const auto now = Clock::now();
        const bool wanted = play_.open ? relayed_ : play_.searching;
        connect = wanted && (!relay_ || relay_->lost) && now - last_relay_attempt_ >= kRelayRetry;
    }
    if (connect) {
        ConnectToRelaySoon();
    }
    {
        const std::lock_guard lock(play_.mutex);
        if (relay_ && !relay_->lost) {
            ReadRelay();
        }
        if (publishing_ && IsHost()) {
            Publish();
        }
        callers.swap(callers_);
    }
    for (const Caller& caller : callers) {
        Computer computer;
        computer.address = {caller.address, 0};
        Writer hello = RelayHello(RelayPurpose::kAccept);
        hello.Raw(caller.ticket.data(), caller.ticket.size());
        if (!ConnectThroughRelay(hello, &computer)) {
            continue;
        }
        const std::lock_guard lock(play_.mutex);
        if (play_.open && relayed_) {
            computers_.push_back(std::move(computer));
        }
    }
}

void OwnTransport::ReadRelay() {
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
            if (in.ok() && number == play_.search_number) {
                ReadSearchAnswer(&found, host, true, matches);
            }
            break;
        }
        case RelayFrame::kIncoming: {
            Caller caller{};
            caller.address = in.U32();
            in.Raw(caller.ticket.data(), caller.ticket.size());
            if (in.ok() && play_.open && relayed_) {
                callers_.push_back(caller);
            }
            break;
        }
        default:  // kPing
            break;
        }
    }
    relay_->Flush();
    if (now - relay_->last_sent >= kRelayPingInterval) {
        relay_->Send(RelayFrame::kPing, Writer());
    }
    if (now > relay_->last_received && now - relay_->last_received >= kSilenceLimit) {
        relay_->lost = true;
    }
    if (relay_->lost) {
        S3RE_LOG("network: the connection to the relay ended");
    }
}

// The host's entry at the relay, sent again when it changed.
void OwnTransport::Publish() {
    const auto now = Clock::now();
    if (!relay_ || relay_->lost || now - last_publish_ < kPublishInterval) {
        return;
    }
    last_publish_ = now;
    Writer answer;
    WriteSearchAnswer(&answer);
    Writer entry;
    entry.U32(play_.session.flags);
    entry.Id(play_.session.instance);
    entry.Id(play_.session.application);
    entry.Text(play_.password);
    entry.Block(answer.bytes().data(), answer.bytes().size());
    if (entry.bytes() == published_) {
        return;
    }
    published_ = entry.bytes();
    relay_->Send(RelayFrame::kPublish, entry);
}

void OwnTransport::Round() {
    // What to wait for (the sockets may close meanwhile: the wait then
    // fails, and the next round has the new ones).
    std::vector<std::intptr_t> readable;
    std::vector<std::intptr_t> writable;
    {
        const std::lock_guard lock(play_.mutex);
        if (relay_ && !relay_->lost) {
            readable.push_back(relay_->connection.get());
            if (!relay_->unsent.empty()) {
                writable.push_back(relay_->connection.get());
            }
        }
        for (const Socket* const socket : {&search_socket_, &listener_, &search_listener_}) {
            if (socket->valid()) {
                readable.push_back(socket->get());
            }
        }
        for (const Computer& computer : computers_) {
            readable.push_back(computer.connection.get());
            if (!computer.unsent.empty()) {
                writable.push_back(computer.connection.get());
            }
        }
    }
    constexpr int kWaitMilliseconds = 10;  // new sockets are noticed after this
    if (!platform::WaitForSockets(readable, writable, kWaitMilliseconds)) {
        std::this_thread::sleep_for(milliseconds(5));
    }

    if (HasRelay()) {
        TendRelay();
    }

    const std::lock_guard lock(play_.mutex);
    const auto now = Clock::now();
    if (play_.searching && now - last_search_ >= kSearchInterval) {
        SendSearch();
    }
    if (search_socket_.valid()) {
        ReadSearchAnswers();
    }
    if (!play_.open) {
        return;
    }
    if (search_listener_.valid()) {
        AnswerSearch();
    }
    while (listener_.valid()) {
        Address from;
        Socket socket = listener_.Accept(&from);
        if (!socket.valid()) {
            break;
        }
        Computer computer;
        computer.connection = platform::Connection(std::move(socket));
        computer.address = from;
        computers_.push_back(std::move(computer));
    }
    for (Computer& computer : computers_) {
        computer.Fetch();
        Frame type{};
        std::vector<std::uint8_t> body;
        while (computer.NextFrame(&type, &body)) {
            HandleFrame(&computer, type, body);
        }
        if (!computer.unsent.empty()) {
            computer.Flush();
        }
        if (now - computer.last_sent >= kPingInterval) {
            computer.Send(Frame::kPing, Writer());
        }
        if (now > computer.last_received && now - computer.last_received >= kSilenceLimit) {
            computer.lost = true;
        }
    }
    DropLostComputers();
    play_.changed.notify_all();
}

}  // namespace

std::unique_ptr<Transport> NewOwnTransport(PlaySession* play, const NetworkOptions& options) {
    return std::make_unique<OwnTransport>(play, options);
}

}  // namespace s3re::host

// A DirectPlay session carried as Windows' DirectPlay does it, for games with the original
// (docs/original_network_plan.md; the messages: directplay_messages.h). In use with
// S3RE_NETWORK_PROTOCOL=directplay.
//
//   - Every computer has a TCP port (2300 to 2349) and a UDP port (2350 to 2399). Whoever has something to say
//     connects to the other's TCP port and only writes there: two connections per pair of computers.
//   - A search goes to UDP port 47624; the host connects to the searcher and answers over TCP.
//   - Each computer has a "system player" with an id of its own, which the game never sees. All ids are
//     given out by the host.
//   - Guaranteed messages of the game go over TCP, the others over UDP, where they may get lost.
//   - When the host leaves, the computer with the lowest id takes over and says so.
//
// Two threads: Round receives, answers and looks after the time-outs; the other one connects, which can
// take seconds when a computer doesn't answer, so that a game doesn't wait for it.

#include <algorithm>
#include <array>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <deque>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <span>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include "host/directplay_messages.h"
#include "host/play_transport.h"
#include "log.h"
#include "system/languages.h"
#include "system/program.h"

namespace s3re::host {

namespace {

using platform::Socket;
namespace dp = directplay;

constexpr std::uint16_t kSearchPort = 47624;
constexpr std::uint16_t kFirstStreamPort = 2300;
constexpr std::uint16_t kFirstDatagramPort = 2350;
constexpr std::uint16_t kPortCount = 50;
constexpr std::uint32_t kWindows1252 = 1252;
constexpr std::size_t kMostConnections = 40;     // (select takes 64 sockets)
constexpr std::size_t kLargestDatagram = 60000;  // a larger message goes over TCP

constexpr milliseconds kSearchInterval{1000};
constexpr milliseconds kConnectTime{4000};
constexpr milliseconds kAnswerTime{5000};        // [MC-DPL4CS] 3.1.2.2
constexpr milliseconds kNewComputerTime{15000};  // until everybody knows a new computer (3.2.6.1)
constexpr milliseconds kPingInterval{10000};     // to a computer that says nothing (Windows: 35 s)
constexpr milliseconds kFastPingInterval{1000};  // to one whose connection ended without a word
constexpr int kMostPings = 8;                    // without an answer: the computer is gone (3.1.6.2)
constexpr milliseconds kIdleLink{30000};         // a connection to a computer that isn't in the session
constexpr milliseconds kCloseTime{1000};         // for the last messages to go out

std::string FromWide(const dp::Text& text) {
    if (!text || text->empty()) {
        return {};
    }
    std::string bytes(text->size(), '\0');
    const int count = WideToBytes(kWindows1252, false, text->data(), static_cast<int>(text->size()), bytes.data(),
                                  static_cast<int>(bytes.size()), nullptr);
    bytes.resize(static_cast<std::size_t>(std::max(count, 0)));
    return bytes;
}
std::u16string ToWide(const std::string& text) {
    std::u16string wide(text.size(), u'\0');
    if (text.empty()) {
        return wide;
    }
    const int count = BytesToWide(kWindows1252, false, text.data(), static_cast<int>(text.size()), wide.data(),
                                  static_cast<int>(wide.size()));
    wide.resize(static_cast<std::size_t>(std::max(count, 0)));
    return wide;
}

dp::Id16 IdOf(const Guid& guid) {
    dp::Id16 id;
    static_assert(sizeof(id) == sizeof(guid));
    std::memcpy(id.data(), &guid, sizeof(id));
    return id;
}
Guid GuidOf(const dp::Id16& id) {
    Guid guid;
    std::memcpy(&guid, id.data(), sizeof(guid));
    return guid;
}

// Zeros as IP address: "the address this packet came from".
dp::SocketAddress Wire(const Address& address) {
    dp::SocketAddress wire;
    std::memcpy(wire.ip.data(), &address.ip, sizeof(address.ip));
    wire.port = address.port;
    return wire;
}
// An address in a packet that came from `sender`. ("This computer" is the sender's, not ours.)
Address Resolve(const dp::SocketAddress& wire, std::uint32_t sender) {
    Address address;
    std::memcpy(&address.ip, wire.ip.data(), sizeof(address.ip));
    address.port = wire.port;
    if (address.ip == 0 || address.IsThisComputer()) {
        address.ip = sender;
    }
    return address;
}
// A socket at a port nobody has. (A port taken for all addresses can still be taken for 127.0.0.1, and then
// what comes goes to only one of the two, so the first question is always for all.)
Socket AtFreePort(Socket (*make)(), std::uint32_t ip, std::uint16_t port) {
    if (ip != platform::kAnyComputer) {
        const Socket probe = make();
        if (!probe.valid() || !probe.Bind({platform::kAnyComputer, port})) {
            return {};
        }
    }
    Socket socket = make();
    if (!socket.valid() || !socket.Bind({ip, port})) {
        return {};
    }
    return socket;
}

bool Same(const Address& a, const Address& b) { return a.ip == b.ip && a.port == b.port; }

// Another computer of the session: its system player.
struct Member {
    std::uint32_t id = 0;
    std::uint32_t version = dp::kDialectDirectX9;
    Address stream;
    Address datagram;
    bool complete = true;  // false: the host told the others of it, and hasn't answered it yet
    Clock::time_point last_heard = Clock::now();
    Clock::time_point last_ping = Clock::now();
    int pings = 0;         // without an answer
    bool suspect = false;  // its connection to us ended without a word
};

// Our connection to another computer's TCP port.
struct Link {
    Socket socket;
    std::deque<dp::Bytes> packets;
    std::size_t sent = 0;  // of the first packet
    int failures = 0;
    Clock::time_point last_used = Clock::now();
};

// Another computer's connection to our port.
struct Visitor {
    Socket socket;
    Address from;  // (its port is any one, not the computer's TCP port)
    dp::Bytes received;
    std::uint32_t member = 0;  // whose packets came last
    bool ended = false;
};

// A computer that wants to join, until all others know it.
struct Newcomer {
    std::uint32_t id = 0;
    std::set<std::uint32_t> waiting_for;
    Clock::time_point since = Clock::now();
};

class DirectPlayTransport final : public Transport {
public:
    DirectPlayTransport(PlaySession* play, const NetworkOptions& options)
        : Transport(play), loopback_only_(options.loopback_only), lose_percent_(options.lose_percent) {}
    ~DirectPlayTransport() override {
        Stop();
        {
            const std::lock_guard lock(play_.mutex);
            links_wanted_.notify_all();
        }
        if (connector_.joinable()) {
            connector_.join();
        }
    }

    void SearchSoon() override { last_search_ = {}; }
    void SearchNow(std::unique_lock<std::mutex>* /*lock*/) override { SendSearch(); }
    void AskForPlayers(std::unique_lock<std::mutex>* lock, const Guid& instance) override;
    std::int32_t Host(std::unique_lock<std::mutex>* lock, const Session& wanted) override;
    std::int32_t Join(std::unique_lock<std::mutex>* lock, const Session& wanted, const Found& found) override;
    void Leave(std::unique_lock<std::mutex>* lock) override;
    bool IsHost() const override { return play_.open && host_id_ == own_id_; }
    std::int32_t NewPlayerId(std::unique_lock<std::mutex>* lock, std::uint32_t* id) override;
    void PlayerCreated(const Player& player) override;
    void PlayerDestroyed(std::uint32_t id) override;
    void PlayerDataSet(const Player& player, bool guaranteed) override;
    void SessionChanged() override;
    void Send(std::uint32_t from, std::uint32_t to, bool guaranteed, const void* data, std::uint32_t size) override;

private:
    using LinkKey = std::pair<std::uint32_t, std::uint16_t>;
    static LinkKey KeyOf(const Address& address) { return {address.ip, address.port}; }
    std::uint32_t AnyAddress() const { return loopback_only_ ? platform::kThisComputer : platform::kAnyComputer; }

    // (All below with the mutex held.)
    bool OpenPorts();
    void ListenForSearches();
    void SendSearch();

    // Sending.
    dp::Bytes Packet(dp::Body body) const;
    void SendPacket(const Address& to, dp::Bytes packet);
    void SendMessage(const Address& to, dp::Body body) { SendPacket(to, Packet(std::move(body))); }
    void SendDatagram(const Address& to, const dp::Bytes& packet) const {
        datagram_.SendTo(to, packet.data(), packet.size());
    }
    // As a bad line would, when a check asks for it (NetworkOptions::lose_percent).
    void SendBadly(const Address& to, const dp::Bytes& packet) {
        const int chance = lose_percent_ > 0 ? static_cast<int>(bad_luck_() % 100) / lose_percent_ : 3;
        ++sent_;
        if (chance < 3) {
            ++spoilt_;
        }
        if (chance == 0) {
            return;
        }
        if (chance == 1) {
            SendDatagram(to, packet);
        }
        if (chance == 2) {
            late_.emplace_back(to, packet);  // sent behind the next one
            return;
        }
        SendDatagram(to, packet);
        for (const auto& [address, late] : std::exchange(late_, {})) {
            SendDatagram(address, late);
        }
    }
    void SendToAll(const dp::Body& body) {
        for (const auto& [id, member] : members_) {
            if (member.complete) {
                SendMessage(member.stream, body);
            }
        }
    }
    void Flush(Link* link);
    void Connect();  // the second thread
    void LinkFailed(const LinkKey& key);

    // Records of the messages.
    dp::Session SessionRecord() const;
    dp::Bytes OwnAddresses() const {
        return dp::ProviderDataOf({Wire({0, listener_.Port()}), Wire({0, datagram_.Port()})});
    }
    dp::PackedPlayer OwnSystemPlayer() const;
    dp::SessionPlayers AllPlayers() const;
    void SetSession(const dp::Session& record, const dp::Text& name, const dp::Text& password);

    // Receiving.
    void Round() override;
    void ReadVisitors();
    void ReadDatagrams();
    void HandlePacket(std::span<const std::uint8_t> packet, bool stream, std::uint32_t ip, Visitor* visitor);
    void HandleData(const dp::GameData& data, const Address& from);
    void Handle(const dp::SessionFound& m, const Address& sender);
    void Handle(const dp::FindSessions& m, const Address& sender);
    void Handle(const dp::ListPlayers& m, const Address& sender);
    void Handle(const dp::RequestId& m, const Address& sender);
    void Handle(const dp::IdAnswer& m, const Address& sender);
    void Handle(const dp::PlayerCreated& m, const Address& sender);
    void Handle(const dp::PlayerVerified& m, const Address& sender) { Handle(m.created, sender); }
    void Handle(const dp::PlayerDeleted& m, const Address& sender);
    void Handle(const dp::PlayerDataChanged& m, const Address& sender);
    void Handle(const dp::JoinRequest& m, const Address& sender);
    void Handle(const dp::Ping& m, const Address& sender);
    void Handle(const dp::PingAnswer& m, const Address& sender);
    void Handle(const dp::YouAreDead& m, const Address& sender);
    void Handle(const dp::SessionChanged& m, const Address& sender);
    void Handle(const dp::JoinRefused& m, const Address& sender);
    void Handle(const dp::SessionPlayers& m, const Address& sender);
    void Handle(const dp::ComputerJoined& m, const Address& sender);
    void Handle(const dp::ComputerJoinedSeen& m, const Address& sender);
    void Handle(const dp::NewHost& m, const Address& sender);

    Member* MemberAt(const Address& stream);
    Member* MemberOf(std::uint32_t player);
    Member* HostMember() {
        const auto host = members_.find(host_id_);
        return host != members_.end() ? &host->second : nullptr;
    }
    std::uint32_t NewId();
    void FinishNewcomers();
    void RemoveMember(std::uint32_t id);
    void HostIsGone();
    void WatchMembers();
    void Reset();

    const bool loopback_only_;
    std::thread connector_;
    std::condition_variable links_wanted_;

    Socket listener_;         // TCP, 2300 on
    Socket datagram_;         // UDP, 2350 on
    Socket search_datagram_;  // the host's, 47624
    Socket search_listener_;
    Clock::time_point last_listen_{};
    std::map<LinkKey, Link> links_;
    std::deque<Visitor> visitors_;

    Clock::time_point last_search_{};
    std::vector<Address> search_targets_;
    const int lose_percent_;
    std::mt19937 bad_luck_;  // (the same luck in every run)
    std::vector<std::pair<Address, dp::Bytes>> late_;
    int sent_ = 0;
    int spoilt_ = 0;
    std::map<dp::Id16, std::uint32_t> found_keys_;  // the id keys of the sessions found

    // What a caller waits for.
    std::optional<dp::IdAnswer> id_answer_;
    std::optional<std::int32_t> join_result_;
    bool joining_ = false;
    Address join_host_;
    bool players_answered_ = false;

    // The open session.
    std::uint32_t id_key_ = 0;
    std::uint32_t own_id_ = 0;  // our system player
    std::uint32_t host_id_ = 0;
    std::map<std::uint32_t, Member> members_;
    std::map<std::uint32_t, std::uint32_t> owners_;     // player: its computer
    std::map<std::uint32_t, Clock::time_point> given_;  // ids of players that don't exist yet
    std::map<std::uint16_t, std::uint16_t> places_;     // how often each place of the id table was used
    std::vector<Newcomer> newcomers_;
};

// --- Ports and searches ----------------------------------------------------

bool DirectPlayTransport::OpenPorts() {
    const auto bind = [this](Socket (*make)(), std::uint16_t first) {
        for (std::uint16_t k = 0; k < kPortCount; ++k) {
            Socket socket = AtFreePort(make, AnyAddress(), static_cast<std::uint16_t>(first + k));
            if (socket.valid()) {
                return socket;
            }
        }
        return Socket();
    };
    if (!listener_.valid()) {
        listener_ = bind(&Socket::Tcp, kFirstStreamPort);
        if (listener_.valid() && !listener_.Listen()) {
            listener_.Close();
        }
    }
    if (!datagram_.valid()) {
        datagram_ = bind(&Socket::Udp, kFirstDatagramPort);
        if (datagram_.valid()) {
            datagram_.AllowBroadcast();
        }
    }
    if (!connector_.joinable()) {
        connector_ = std::thread([this] { Connect(); });
    }
    if (listener_.valid() && datagram_.valid()) {
        return true;
    }
    S3RE_LOG("network: no free port from %u or %u on", kFirstStreamPort, kFirstDatagramPort);
    return false;
}

// Only one program of a computer can have this port. (With the original that is Windows' dplaysvr.exe, which
// keeps it for a while after the game.) Tried again by WatchMembers.
void DirectPlayTransport::ListenForSearches() {
    const bool first = last_listen_ == Clock::time_point{};
    last_listen_ = Clock::now();
    if (!search_datagram_.valid()) {
        search_datagram_ = AtFreePort(&Socket::Udp, AnyAddress(), kSearchPort);
    }
    if (!search_listener_.valid()) {
        search_listener_ = AtFreePort(&Socket::Tcp, AnyAddress(), kSearchPort);
        if (search_listener_.valid() && !search_listener_.Listen()) {
            search_listener_.Close();
        }
    }
    if (first && !search_datagram_.valid()) {
        S3RE_LOG("network: port %u is taken: the session can't be found until it is free", kSearchPort);
    }
}

void DirectPlayTransport::SendSearch() {
    last_search_ = Clock::now();
    if (!OpenPorts()) {
        return;
    }
    if (search_targets_.empty()) {
        std::vector<std::uint32_t> computers;
        if (loopback_only_) {
            computers = {platform::kThisComputer};
        } else if (play_.search_host.empty()) {
            computers = platform::BroadcastAddresses(datagram_);
            computers.push_back(platform::kThisComputer);
        } else {
            computers = platform::AddressesOf(play_.search_host);
        }
        for (const std::uint32_t computer : computers) {
            search_targets_.push_back({computer, kSearchPort});
        }
    }
    dp::FindSessions search;
    search.application = IdOf(play_.search_application);
    search.flags = play_.search_flags;
    search.password = ToWide(play_.search_password);
    const dp::Bytes packet = Packet(std::move(search));
    for (const Address& target : search_targets_) {
        SendDatagram(target, packet);
    }
}

void DirectPlayTransport::Handle(const dp::FindSessions& m, const Address& sender) {
    if (!IsHost()) {
        return;
    }
    const Guid application = GuidOf(m.application);
    if (!(application == Guid{}) && !(application == play_.session.desc.application)) {
        return;
    }
    const std::uint32_t flags = play_.session.desc.flags;
    const bool matches = FromWide(m.password) == play_.session.password;
    if (!matches && (flags & kSessionPrivate) != 0) {
        return;
    }
    if (!matches && (flags & kSessionPasswordRequired) != 0 && (m.flags & dp::kFindPasswordRequired) == 0) {
        return;
    }
    play_.session.desc.current_players = static_cast<std::uint32_t>(play_.players.size());
    if ((m.flags & dp::kFindAll) == 0 && !play_.session.Joinable()) {
        return;
    }
    dp::SessionFound answer;
    answer.session = SessionRecord();
    answer.name = ToWide(play_.session.name);
    SendMessage(sender, std::move(answer));
}

Session SessionFrom(const dp::Session& record, const dp::Text& name) {
    Session session;
    session.desc.size = sizeof(SessionDescription);
    session.desc.flags = record.flags;
    session.desc.instance = GuidOf(record.instance);
    session.desc.application = GuidOf(record.application);
    session.desc.max_players = record.max_players;
    session.desc.current_players = record.current_players;
    session.desc.build[0] = record.user[0];
    session.desc.build[1] = record.user[1];
    session.desc.version = record.user[2];
    session.desc.options = record.user[3];
    session.name = FromWide(name);
    return session;
}

void DirectPlayTransport::Handle(const dp::SessionFound& m, const Address& sender) {
    if (!play_.searching) {
        return;
    }
    Found found;
    found.session = SessionFrom(m.session, m.name);
    if (!(play_.search_application == Guid{}) && !(found.session.desc.application == play_.search_application)) {
        return;
    }
    found_keys_[m.session.instance] = m.session.id_key;
    found.password_matches = true;  // (the host only answers those who may see it)
    found.host = sender;
    if (const Found* const known = play_.FindFound(found.session.desc.instance)) {
        found.players = known->players;
        // The answers over several networks: the address first heard of stays.
        if (known->host.ip != sender.ip && Clock::now() - known->seen < 2 * kSearchInterval) {
            found.host = known->host;
        }
    }
    play_.AddFound(std::move(found));
}

void DirectPlayTransport::AskForPlayers(std::unique_lock<std::mutex>* lock, const Guid& instance) {
    const Found* const found = play_.FindFound(instance);
    if (found == nullptr || joining_ || play_.open) {
        return;
    }
    players_answered_ = false;
    SendMessage(found->host, dp::ListPlayers{});
    play_.changed.wait_for(*lock, kAnswerTime, [this] { return players_answered_; });
}

void DirectPlayTransport::Handle(const dp::ListPlayers&, const Address& sender) {
    if (IsHost()) {
        SendMessage(sender, AllPlayers());
    }
}

// --- Records ---------------------------------------------------------------

dp::Session DirectPlayTransport::SessionRecord() const {
    const SessionDescription& desc = play_.session.desc;
    dp::Session record;
    record.flags = desc.flags;
    record.instance = IdOf(desc.instance);
    record.application = IdOf(desc.application);
    record.max_players = desc.max_players;
    record.current_players = static_cast<std::uint32_t>(play_.players.size());
    record.id_key = id_key_;
    record.user = {desc.build[0], desc.build[1], desc.version, desc.options};
    return record;
}

void DirectPlayTransport::SetSession(const dp::Session& record, const dp::Text& name, const dp::Text& password) {
    Session session = SessionFrom(record, name);
    session.password = FromWide(password);
    session.password_given = password.has_value();
    play_.session = std::move(session);
    id_key_ = record.id_key;
}

dp::PackedPlayer DirectPlayTransport::OwnSystemPlayer() const {
    dp::PackedPlayer player;
    player.flags = dp::kPlayerSystem | dp::kPlayerLocal;
    player.id = player.system_player = own_id_;
    player.provider_data = OwnAddresses();
    return player;
}

dp::SessionPlayers DirectPlayTransport::AllPlayers() const {
    dp::SessionPlayers all;
    all.session = SessionRecord();
    all.name = ToWide(play_.session.name);
    const auto addressesOf = [this](std::uint32_t computer) {
        const auto member = members_.find(computer);
        if (member == members_.end()) {
            return OwnAddresses();
        }
        return dp::ProviderDataOf({Wire(member->second.stream), Wire(member->second.datagram)});
    };
    const auto addSystem = [&](std::uint32_t id, std::uint32_t flags, std::uint32_t version) {
        dp::SuperPackedPlayer player;
        player.flags = dp::kPlayerSystem | dp::kPlayerInGroup | flags;
        player.id = id;
        player.version_or_system_player = version;
        player.provider_data = addressesOf(id);
        all.players.push_back(std::move(player));
    };
    for (const auto& [id, member] : members_) {
        addSystem(id, 0, member.version);
    }
    addSystem(own_id_, dp::kPlayerHost | dp::kPlayerLocal, dp::kDialectDirectX9);
    for (const auto& [id, player] : play_.players) {
        const auto owner = owners_.find(id);
        const std::uint32_t computer = owner != owners_.end() ? owner->second : own_id_;
        dp::SuperPackedPlayer record;
        record.flags = dp::kPlayerInGroup | (computer == own_id_ ? dp::kPlayerLocal : 0);
        record.id = id;
        record.version_or_system_player = computer;
        record.short_name = ToWide(player.short_name);
        record.long_name = ToWide(player.long_name);
        record.data = player.data;
        record.provider_data = addressesOf(computer);
        all.players.push_back(std::move(record));
    }
    return all;
}

// --- Player ids (CS 3.2.5.4) -----------------------------------------------

// The lowest free place of the host's table, and how often it was used, both combined with the session's key.
std::uint32_t DirectPlayTransport::NewId() {
    std::set<std::uint16_t> taken;
    const auto take = [&](std::uint32_t id) { taken.insert(static_cast<std::uint16_t>(id ^ id_key_)); };
    if (own_id_ != 0) {
        take(own_id_);
    }
    for (const auto& [id, member] : members_) {
        take(id);
    }
    for (const auto& [id, player] : play_.players) {
        take(id);
    }
    std::erase_if(given_, [](const auto& given) { return Clock::now() - given.second > kNewComputerTime; });
    for (const auto& [id, when] : given_) {
        take(id);
    }
    std::uint16_t place = 0;
    while (taken.count(place) != 0) {
        ++place;
    }
    const std::uint32_t uses = ++places_[place];
    const std::uint32_t id = (uses << 16 | place) ^ id_key_;
    if (id == 0) {
        return NewId();  // (0 means "all")
    }
    given_[id] = Clock::now();
    return id;
}

void DirectPlayTransport::Handle(const dp::RequestId& m, const Address& sender) {
    if (!IsHost()) {
        return;
    }
    dp::IdAnswer answer;
    play_.session.desc.current_players = static_cast<std::uint32_t>(play_.players.size());
    const bool system = (m.flags & dp::kPlayerSystem) != 0;
    const bool closed = (play_.session.desc.flags & kSessionNewPlayersDisabled) != 0 ||
                        (play_.session.desc.max_players != 0 && play_.players.size() >= play_.session.desc.max_players);
    if (system ? !play_.session.Joinable() : closed || MemberAt(sender) == nullptr) {
        answer.result = static_cast<std::uint32_t>(kNoNewPlayers);
    } else {
        answer.id = NewId();
    }
    SendMessage(sender, std::move(answer));
}

void DirectPlayTransport::Handle(const dp::IdAnswer& m, const Address& sender) {
    const Member* const host = HostMember();
    if (joining_ ? sender.ip == join_host_.ip : host != nullptr && Same(host->stream, sender)) {
        id_answer_ = m;
    }
}

std::int32_t DirectPlayTransport::NewPlayerId(std::unique_lock<std::mutex>* lock, std::uint32_t* id) {
    if (IsHost()) {
        *id = NewId();
        owners_[*id] = own_id_;
        return kOk;
    }
    const Member* const host = HostMember();
    if (host == nullptr) {
        return kCantCreatePlayer;
    }
    id_answer_.reset();
    SendMessage(host->stream, dp::RequestId{dp::kPlayerLocal});
    if (!play_.changed.wait_for(*lock, kAnswerTime, [this] { return id_answer_.has_value() || !play_.open; }) ||
        !play_.open) {
        return kCantCreatePlayer;
    }
    if (static_cast<std::int32_t>(id_answer_->result) < 0) {
        return kCantCreatePlayer;
    }
    *id = id_answer_->id;
    owners_[*id] = own_id_;
    return kOk;
}

// --- Opening, joining, leaving ---------------------------------------------

std::int32_t DirectPlayTransport::Host(std::unique_lock<std::mutex>* /*lock*/, const Session& wanted) {
    if (!OpenPorts()) {
        return kNoConnection;
    }
    Guid key{};
    play_.session = wanted;
    if (NewUniqueNumber(&play_.session.desc.instance) < 0 || NewUniqueNumber(&key) < 0) {
        return kNoConnection;
    }
    Reader random(reinterpret_cast<const std::uint8_t*>(&key), sizeof(key));
    id_key_ = random.U32() & 0xffffff;  // (Windows takes its clock: small numbers)
    own_id_ = 0;
    host_id_ = own_id_ = NewId();
    given_.clear();
    play_.open = true;
    play_.searching = false;
    last_listen_ = {};
    ListenForSearches();
    Start();
    S3RE_LOG("network: session \"%s\" opened for DirectPlay (TCP port %u, UDP port %u)", play_.session.name.c_str(),
             listener_.Port(), datagram_.Port());
    return kOk;
}

std::int32_t DirectPlayTransport::Join(std::unique_lock<std::mutex>* lock, const Session& wanted, const Found& found) {
    if ((found.session.desc.flags & (kSessionJoinDisabled | kSessionNewPlayersDisabled)) != 0) {
        return kNoNewPlayers;
    }
    if (!OpenPorts()) {
        return kNoConnection;
    }
    Start();
    joining_ = true;
    join_host_ = found.host;
    join_result_.reset();
    id_answer_.reset();
    SendMessage(join_host_, dp::RequestId{dp::kPlayerSystem | dp::kPlayerLocal});
    std::int32_t result = kNoConnection;
    if (play_.changed.wait_for(*lock, kAnswerTime, [this] { return id_answer_.has_value(); })) {
        result = static_cast<std::int32_t>(id_answer_->result);
    }
    if (result >= 0) {
        own_id_ = id_answer_->id;
        // (The answer is handled by the thread, so that what comes right behind it finds an open session.)
        dp::JoinRequest request;
        request.id = own_id_;
        request.player = OwnSystemPlayer();
        request.password = ToWide(wanted.password);
        request.last = found_keys_[IdOf(wanted.desc.instance)];
        SendMessage(join_host_, std::move(request));
        const bool answered =
            play_.changed.wait_for(*lock, kNewComputerTime + kAnswerTime, [this] { return join_result_.has_value(); });
        result = answered ? *join_result_ : kNoConnection;
    }
    joining_ = false;
    if (result < 0) {
        Reset();
        return result;
    }
    S3RE_LOG("network: joined session \"%s\" with DirectPlay's packets, %u computers", play_.session.name.c_str(),
             static_cast<unsigned>(members_.size() + 1));
    return kOk;
}

// A new computer sends its system player: the others are told first, then it gets the list of all.
void DirectPlayTransport::Handle(const dp::JoinRequest& m, const Address& sender) {
    if (!IsHost() || given_.count(m.id) == 0 || m.player.id != m.id || members_.count(m.id) != 0) {
        return;
    }
    given_.erase(m.id);
    std::int32_t result = kOk;
    play_.session.desc.current_players = static_cast<std::uint32_t>(play_.players.size());
    if (FromWide(m.password) != play_.session.password) {
        result = kInvalidPassword;
    }
    if (result == kOk && !play_.session.Joinable()) {
        result = kNoNewPlayers;
    }
    const std::optional<dp::PlayerAddresses> addresses = dp::AddressesOf(m.player.provider_data);
    if (!addresses) {
        result = kNoConnection;
    }
    if (result != kOk) {
        SendMessage(sender, dp::JoinRefused{static_cast<std::uint32_t>(result)});
        return;
    }
    Member member;
    member.id = m.id;
    member.version = m.player.version;
    member.stream = sender;
    member.datagram = Resolve(addresses->datagram, sender.ip);
    member.complete = false;
    dp::ComputerJoined joined;
    joined.id = m.id;
    joined.player = m.player;
    joined.player.flags = dp::kPlayerSystem | dp::kPlayerInGroup;
    joined.player.provider_data = dp::ProviderDataOf({Wire(member.stream), Wire(member.datagram)});
    Newcomer newcomer;
    newcomer.id = m.id;
    for (const auto& [id, other] : members_) {
        if (!other.complete) {
            continue;
        }
        newcomer.waiting_for.insert(id);
        SendMessage(other.stream, joined);
    }
    members_[m.id] = member;
    newcomers_.push_back(std::move(newcomer));
    FinishNewcomers();
}

void DirectPlayTransport::Handle(const dp::ComputerJoinedSeen& m, const Address& sender) {
    const Member* const from = MemberAt(sender);
    if (from == nullptr) {
        return;
    }
    for (Newcomer& newcomer : newcomers_) {
        if (newcomer.id == m.id) {
            newcomer.waiting_for.erase(from->id);
        }
    }
    FinishNewcomers();
}

void DirectPlayTransport::FinishNewcomers() {
    std::erase_if(newcomers_, [this](const Newcomer& newcomer) {
        if (!newcomer.waiting_for.empty() && Clock::now() - newcomer.since < kNewComputerTime) {
            return false;
        }
        const auto member = members_.find(newcomer.id);
        if (member == members_.end()) {
            return true;
        }
        member->second.complete = true;
        SendMessage(member->second.stream, AllPlayers());
        return true;
    });
}

// The host tells of a new computer.
void DirectPlayTransport::Handle(const dp::ComputerJoined& m, const Address& sender) {
    const Member* const host = HostMember();
    const std::optional<dp::PlayerAddresses> addresses = dp::AddressesOf(m.player.provider_data);
    if (host == nullptr || !Same(host->stream, sender) || !addresses || m.id == own_id_) {
        return;
    }
    Member member;
    member.id = m.id;
    member.version = m.player.version;
    member.stream = Resolve(addresses->stream, sender.ip);
    member.datagram = Resolve(addresses->datagram, sender.ip);
    members_[m.id] = member;
    SendMessage(sender, dp::ComputerJoinedSeen{m.id});
}

// The answer to joining, or to the question for the players of a session that was only found.
void DirectPlayTransport::Handle(const dp::SessionPlayers& m, const Address& sender) {
    const auto toPlayer = [](const dp::SuperPackedPlayer& record) {
        Player player;
        player.id = record.id;
        player.short_name = FromWide(record.short_name);
        player.long_name = FromWide(record.long_name);
        player.data = record.data;
        return player;
    };
    if (!joining_) {
        Found* const found = play_.FindFound(GuidOf(m.session.instance));
        if (found == nullptr || play_.open) {
            return;
        }
        found->players.clear();
        for (const dp::SuperPackedPlayer& record : m.players) {
            if ((record.flags & dp::kPlayerSystem) == 0) {
                found->players.push_back(toPlayer(record));
            }
        }
        players_answered_ = true;
        return;
    }
    if (join_result_ || own_id_ == 0 || sender.ip != join_host_.ip) {
        return;
    }
    SetSession(m.session, m.name, m.password);
    for (const dp::SuperPackedPlayer& record : m.players) {
        if (record.id == own_id_) {
            continue;
        }
        if ((record.flags & dp::kPlayerSystem) == 0) {
            play_.AddPlayer(toPlayer(record), false);
            owners_[record.id] = record.version_or_system_player;
            continue;
        }
        const std::optional<dp::PlayerAddresses> addresses = dp::AddressesOf(record.provider_data);
        if (!addresses) {
            continue;
        }
        Member member;
        member.id = record.id;
        member.version = record.version_or_system_player;
        member.stream = Resolve(addresses->stream, sender.ip);
        member.datagram = Resolve(addresses->datagram, sender.ip);
        members_[record.id] = member;
        if ((record.flags & dp::kPlayerHost) != 0) {
            host_id_ = record.id;
        }
    }
    if (HostMember() == nullptr) {
        join_result_ = kNoConnection;
        return;
    }
    play_.open = true;
    join_result_ = kOk;
}

void DirectPlayTransport::Handle(const dp::JoinRefused& m, const Address& sender) {
    if (joining_ && !join_result_ && sender.ip == join_host_.ip) {
        const auto result = static_cast<std::int32_t>(m.result);
        join_result_ = result < 0 ? result : kNoConnection;
    }
}

void DirectPlayTransport::Reset() {
    if (spoilt_ > 0) {
        S3RE_LOG("network: %d of %d messages without guarantee lost, doubled or delayed", spoilt_, sent_);
    }
    sent_ = spoilt_ = 0;
    play_.Reset();
    search_datagram_.Close();
    search_listener_.Close();
    members_.clear();
    owners_.clear();
    given_.clear();
    places_.clear();
    newcomers_.clear();
    own_id_ = host_id_ = id_key_ = 0;
}

void DirectPlayTransport::Leave(std::unique_lock<std::mutex>* lock) {
    dp::PlayerDeleted gone;
    gone.id = own_id_;
    SendToAll(gone);
    Reset();
    // (The other thread may still be connecting; what is to be sent goes out, then the connections end.)
    play_.changed.wait_for(*lock, kCloseTime, [this] {
        return std::all_of(links_.begin(), links_.end(), [](const auto& link) { return link.second.packets.empty(); });
    });
    for (auto& [key, link] : links_) {
        if (link.socket.valid()) {
            link.socket.EndSending();
        }
    }
    links_.clear();
}

// --- What the game's calls tell the others ---------------------------------

void DirectPlayTransport::PlayerCreated(const Player& player) {
    given_.erase(player.id);
    dp::PlayerCreated created;
    created.id = player.id;
    created.player.flags = dp::kPlayerLocal;
    created.player.id = player.id;
    created.player.system_player = own_id_;
    created.player.short_name = ToWide(player.short_name);
    created.player.long_name = ToWide(player.long_name);
    created.player.data = player.data;
    created.player.provider_data = OwnAddresses();
    SendToAll(created);
}

void DirectPlayTransport::PlayerDestroyed(std::uint32_t id) {
    dp::PlayerDeleted deleted;
    deleted.id = id;
    SendToAll(deleted);
    owners_.erase(id);
}

void DirectPlayTransport::PlayerDataSet(const Player& player, bool guaranteed) {
    dp::PlayerDataChanged changed;
    changed.id = player.id;
    changed.data = player.data;
    const dp::Bytes packet = Packet(std::move(changed));
    for (const auto& [id, member] : members_) {
        if (!member.complete) {
            continue;
        }
        if (guaranteed || packet.size() > kLargestDatagram) {
            SendPacket(member.stream, packet);
        } else {
            SendDatagram(member.datagram, packet);
        }
    }
}

void DirectPlayTransport::SessionChanged() {
    dp::SessionChanged changed;
    changed.session = SessionRecord();
    changed.name = ToWide(play_.session.name);
    if (play_.session.password_given) {
        changed.password = ToWide(play_.session.password);
    }
    SendToAll(changed);
}

void DirectPlayTransport::Send(std::uint32_t from, std::uint32_t to, bool guaranteed, const void* data,
                               std::uint32_t size) {
    dp::GameData message;
    message.header.sender = Wire({0, listener_.Port()});
    message.from = from;
    message.to = to;
    const auto* const first = static_cast<const std::uint8_t*>(data);
    message.data.assign(first, first + size);
    const bool stream = guaranteed || size > kLargestDatagram;
    const dp::Bytes packet = stream ? dp::WriteStreamData(message) : dp::WriteDatagramData(message);
    if (packet.empty()) {
        S3RE_LOG("network: a message of %u bytes is too large for DirectPlay's packets", size);
        return;
    }
    const auto send = [&](const Member& member) {
        if (stream) {
            SendPacket(member.stream, packet);
        } else {
            SendBadly(member.datagram, packet);
        }
    };
    if (to != kAllPlayers) {
        if (const Member* const member = MemberOf(to)) {
            send(*member);
        }
        return;
    }
    for (const auto& [id, member] : members_) {
        if (member.complete) {
            send(member);
        }
    }
}

// --- Messages about players and the session --------------------------------

Member* DirectPlayTransport::MemberAt(const Address& stream) {
    for (auto& [id, member] : members_) {
        if (Same(member.stream, stream)) {
            return &member;
        }
    }
    return nullptr;
}

Member* DirectPlayTransport::MemberOf(std::uint32_t player) {
    const auto owner = owners_.find(player);
    if (owner == owners_.end()) {
        return nullptr;
    }
    const auto member = members_.find(owner->second);
    return member != members_.end() ? &member->second : nullptr;
}

// (A computer speaks for its own players only, the host also takes others' away.)
void DirectPlayTransport::Handle(const dp::PlayerCreated& m, const Address& sender) {
    const Member* const from = MemberAt(sender);
    if (from == nullptr || m.player.system_player != from->id || (m.player.flags & dp::kPlayerSystem) != 0) {
        return;
    }
    given_.erase(m.id);
    if (play_.players.count(m.id) != 0) {
        return;
    }
    Player player;
    player.id = m.id;
    player.short_name = FromWide(m.player.short_name);
    player.long_name = FromWide(m.player.long_name);
    player.data = m.player.data;
    owners_[m.id] = from->id;
    play_.AddPlayer(player, true);
}

void DirectPlayTransport::Handle(const dp::PlayerDeleted& m, const Address& sender) {
    const Member* const from = MemberAt(sender);
    if (from == nullptr) {
        return;
    }
    const bool byHost = from->id == host_id_;
    if (m.id == from->id) {
        RemoveMember(m.id);
    } else if (members_.count(m.id) != 0) {
        if (byHost) {
            RemoveMember(m.id);
        }
    } else if (LocalPlayer* const local = play_.FindLocal(m.id)) {
        if (byHost) {
            play_.LoseLocalPlayer(local);
        }
    } else {
        const Member* const owner = MemberOf(m.id);
        if (owner == nullptr || (owner != from && !byHost)) {
            return;
        }
        play_.RemovePlayer(m.id);
        owners_.erase(m.id);
    }
}

void DirectPlayTransport::Handle(const dp::PlayerDataChanged& m, const Address& sender) {
    const Member* const owner = MemberOf(m.id);
    if (owner != nullptr && owner->stream.ip == sender.ip) {
        play_.SetPlayerData(m.id, m.data);
    }
}

void DirectPlayTransport::Handle(const dp::SessionChanged& m, const Address& sender) {
    const Member* const host = HostMember();
    if (host == nullptr || !Same(host->stream, sender)) {
        return;
    }
    SetSession(m.session, m.name, m.password);
    play_.ChangeSession(play_.session);
}

void DirectPlayTransport::HandleData(const dp::GameData& data, const Address& from) {
    const Member* const member = MemberOf(data.from);
    if (member == nullptr || member->stream.ip != from.ip) {
        return;
    }
    Message message;
    message.from = data.from;
    message.data = data.data;
    if (data.to == kAllPlayers) {
        play_.Notify(message);
    } else if (LocalPlayer* const local = play_.FindLocal(data.to)) {
        play_.Queue(local, message);
    }
}

// --- Computers that leave --------------------------------------------------

void DirectPlayTransport::RemoveMember(std::uint32_t id) {
    if (members_.erase(id) == 0) {
        return;
    }
    S3RE_LOG("network: a computer left the session (%08x)", id);
    std::vector<std::uint32_t> gone;
    for (const auto& [player, owner] : owners_) {
        if (owner == id) {
            gone.push_back(player);
        }
    }
    for (const std::uint32_t player : gone) {
        play_.RemovePlayer(player);
        owners_.erase(player);
    }
    for (Newcomer& newcomer : newcomers_) {
        newcomer.waiting_for.erase(id);
    }
    if (id == host_id_) {
        HostIsGone();
    }
}

// The lowest id takes over (CS 3.1.7.1). Every computer reckons it by itself; the new host says so too.
void DirectPlayTransport::HostIsGone() {
    Message message;
    if ((play_.session.desc.flags & kSessionMigrateHost) == 0) {
        host_id_ = 0;
        message.type = kSystemSessionLost;
        play_.Notify(message);
        return;
    }
    host_id_ = members_.empty() ? own_id_ : std::min(own_id_, members_.begin()->first);
    if (host_id_ != own_id_) {
        return;
    }
    S3RE_LOG("network: this computer is the host now");
    // The id table goes on where the old host's was, as far as we know it.
    const auto note = [this](std::uint32_t id) {
        const std::uint32_t entry = id ^ id_key_;
        std::uint16_t& uses = places_[static_cast<std::uint16_t>(entry)];
        uses = std::max(uses, static_cast<std::uint16_t>(entry >> 16));
    };
    note(own_id_);
    for (const auto& [id, member] : members_) {
        note(id);
    }
    for (const auto& [id, player] : play_.players) {
        note(id);
    }
    last_listen_ = {};
    ListenForSearches();
    dp::NewHost announced;
    announced.host = own_id_;
    announced.flags = dp::kPlayerSystem | dp::kPlayerHost | dp::kPlayerLocal;
    announced.provider_data = OwnAddresses();
    SendToAll(announced);
    message.type = kSystemHost;
    play_.Notify(message);
}

void DirectPlayTransport::Handle(const dp::NewHost& m, const Address& sender) {
    const Member* const from = MemberAt(sender);
    if (from == nullptr || from->id != m.host || m.host == host_id_) {
        return;
    }
    const std::uint32_t old = std::exchange(host_id_, m.host);
    if (old != own_id_) {
        RemoveMember(old);
    }
}

void DirectPlayTransport::Handle(const dp::Ping& m, const Address& sender) {
    const auto member = members_.find(m.from);
    if (member != members_.end() && member->second.stream.ip == sender.ip) {
        SendDatagram(member->second.datagram, Packet(dp::PingAnswer{own_id_, m.ticks}));
    } else if (IsHost()) {
        SendMessage(sender, dp::YouAreDead{});
    }
}
void DirectPlayTransport::Handle(const dp::PingAnswer&, const Address&) {}  // (it was heard: HandlePacket)

void DirectPlayTransport::Handle(const dp::YouAreDead&, const Address& sender) {
    const Member* const host = HostMember();
    if (host == nullptr || !Same(host->stream, sender)) {
        return;
    }
    S3RE_LOG("network: the host doesn't know this computer any more");
    Message message;
    message.type = kSystemSessionLost;
    play_.Notify(message);
}

// The host looks after everybody, the others after the host. A computer whose connection ended without a word
// is asked more often; one that doesn't answer is gone.
void DirectPlayTransport::WatchMembers() {
    const auto now = Clock::now();
    if (IsHost() && !(search_datagram_.valid() && search_listener_.valid()) && now - last_listen_ >= kSearchInterval) {
        ListenForSearches();
    }
    FinishNewcomers();
    std::vector<std::uint32_t> gone;
    for (auto& [id, member] : members_) {
        if (!IsHost() && id != host_id_ && !member.suspect) {
            continue;
        }
        const milliseconds interval = member.suspect ? kFastPingInterval : kPingInterval;
        if (now - member.last_heard < interval || now - member.last_ping < interval) {
            continue;
        }
        if (member.pings >= kMostPings) {
            gone.push_back(id);
            continue;
        }
        ++member.pings;
        member.last_ping = now;
        const auto ticks =
            static_cast<std::uint32_t>(std::chrono::duration_cast<milliseconds>(now.time_since_epoch()).count());
        SendDatagram(member.datagram, Packet(dp::Ping{own_id_, ticks}));
    }
    for (const std::uint32_t id : gone) {
        S3RE_LOG("network: no answer from computer %08x", id);
        if (IsHost()) {
            for (const auto& [player, owner] : owners_) {
                if (owner != id) {
                    continue;
                }
                dp::PlayerDeleted deleted;
                deleted.id = player;
                SendToAll(deleted);
            }
            dp::PlayerDeleted deleted;
            deleted.id = id;
            SendToAll(deleted);
        }
        RemoveMember(id);
    }
}

// --- Connections to others -------------------------------------------------

dp::Bytes DirectPlayTransport::Packet(dp::Body body) const {
    dp::Message message;
    message.header.sender = Wire({0, listener_.Port()});
    message.body = std::move(body);
    return dp::WriteMessage(message);
}

void DirectPlayTransport::SendPacket(const Address& to, dp::Bytes packet) {
    if (packet.empty() || to.port == 0) {
        return;
    }
    const LinkKey key = KeyOf(to);
    Link& link = links_[key];
    link.packets.push_back(std::move(packet));
    link.last_used = Clock::now();
    if (link.socket.valid()) {
        Flush(&link);
    } else {
        links_wanted_.notify_all();
    }
}

// Sends what goes. When the connection has ended, it is made again and the packet begun is sent anew.
void DirectPlayTransport::Flush(Link* link) {
    while (link->socket.valid() && !link->packets.empty()) {
        const dp::Bytes& packet = link->packets.front();
        const int sent = link->socket.Send(packet.data() + link->sent, packet.size() - link->sent);
        if (sent == 0) {
            return;
        }
        if (sent < 0) {
            link->socket.Close();
            link->sent = 0;
            links_wanted_.notify_all();
            return;
        }
        link->sent += static_cast<std::size_t>(sent);
        if (link->sent < packet.size()) {
            continue;
        }
        link->sent = 0;
        link->failures = 0;
        link->packets.pop_front();
    }
}

void DirectPlayTransport::Connect() {
    std::unique_lock lock(play_.mutex);
    while (!stop_) {
        // (Computers of the session before others, such as one that only searches.)
        const std::pair<const LinkKey, Link>* next = nullptr;
        for (const auto& link : links_) {
            if (link.second.socket.valid() || link.second.packets.empty()) {
                continue;
            }
            const bool isMember = MemberAt({link.first.first, link.first.second}) != nullptr;
            if (next == nullptr || isMember) {
                next = &link;
            }
            if (isMember) {
                break;
            }
        }
        if (next == nullptr) {
            links_wanted_.wait(lock);
            continue;
        }
        const LinkKey key = next->first;
        lock.unlock();
        Socket socket = platform::ConnectTo({key.first, key.second}, static_cast<int>(kConnectTime.count()));
        lock.lock();
        const auto link = links_.find(key);
        if (link == links_.end()) {
            continue;
        }
        if (socket.valid()) {
            link->second.socket = std::move(socket);
            link->second.sent = 0;
            Flush(&link->second);
            play_.changed.notify_all();
        } else if (++link->second.failures >= 2) {
            LinkFailed(key);
        }
    }
}

void DirectPlayTransport::LinkFailed(const LinkKey& key) {
    links_.erase(key);
    if (Member* const member = MemberAt({key.first, key.second})) {
        S3RE_LOG("network: computer %08x can't be reached (TCP port %u)", member->id, key.second);
        member->suspect = true;
        member->last_heard = {};
    }
    play_.changed.notify_all();
}

// --- The thread ------------------------------------------------------------

void DirectPlayTransport::HandlePacket(std::span<const std::uint8_t> packet, bool stream, std::uint32_t ip,
                                       Visitor* visitor) {
    if (!dp::IsMessage(packet)) {
        const dp::Reading<dp::GameData> reading = stream ? dp::ReadStreamData(packet) : dp::ReadDatagramData(packet);
        if (!reading.record) {
            return;
        }
        if (Member* const member = MemberOf(reading.record->from); member != nullptr && member->stream.ip == ip) {
            member->last_heard = Clock::now();
            member->pings = 0;
        }
        HandleData(*reading.record, {ip, 0});
        return;
    }
    const dp::Reading<dp::Message> reading = dp::ReadMessage(packet);
    if (!reading.record) {
        S3RE_LOG("network: DirectPlay message %u left out: %s", reading.command, dp::Describe(reading.refusal));
        return;
    }
    const Address sender = Resolve(reading.record->header.sender, ip);
    if (Member* const member = MemberAt({ip, sender.port})) {
        member->last_heard = Clock::now();
        member->pings = 0;
        if (visitor != nullptr) {
            visitor->member = member->id;
            member->suspect = false;
        }
    }
    std::visit([&](const auto& body) { Handle(body, Address{ip, sender.port}); }, reading.record->body);
}

void DirectPlayTransport::ReadDatagrams() {
    for (const Socket* const socket : {&datagram_, &search_datagram_}) {
        while (socket->valid()) {
            static thread_local std::array<std::uint8_t, 65536> buffer;
            Address from;
            const int got = socket->ReceiveFrom(&from, buffer.data(), buffer.size());
            if (got < 0) {
                break;
            }
            HandlePacket({buffer.data(), static_cast<std::size_t>(got)}, false, from.ip, nullptr);
        }
    }
}

void DirectPlayTransport::ReadVisitors() {
    for (const Socket* const listener : {&listener_, &search_listener_}) {
        while (listener->valid() && visitors_.size() < kMostConnections) {
            Address from;
            Socket socket = listener->Accept(&from);
            if (!socket.valid()) {
                break;
            }
            Visitor visitor;
            visitor.socket = std::move(socket);
            visitor.from = from;
            visitors_.push_back(std::move(visitor));
        }
    }
    for (Visitor& visitor : visitors_) {
        std::array<std::uint8_t, 16 * 1024> buffer;
        for (;;) {
            const int got = visitor.socket.Receive(buffer.data(), buffer.size());
            if (got > 0) {
                visitor.received.insert(visitor.received.end(), buffer.data(), buffer.data() + got);
                continue;
            }
            if (got < 0) {
                visitor.ended = true;
            }
            break;
        }
        std::size_t done = 0;
        for (;;) {
            const std::span<const std::uint8_t> left = std::span(visitor.received).subspan(done);
            const dp::PacketLength length = dp::LengthOfPacket(left);
            if (length.refusal != dp::Refusal::None) {
                S3RE_LOG("network: a connection that doesn't speak DirectPlay is closed");
                visitor.ended = true;
                done = visitor.received.size();
                break;
            }
            if (length.size == 0 || left.size() < length.size) {
                break;
            }
            HandlePacket(left.first(length.size), true, visitor.from.ip, &visitor);
            done += length.size;
        }
        visitor.received.erase(visitor.received.begin(), visitor.received.begin() + static_cast<std::ptrdiff_t>(done));
        if (!visitor.ended) {
            continue;
        }
        const auto member = members_.find(visitor.member);
        if (member != members_.end()) {
            member->second.suspect = true;
        }
    }
    std::erase_if(visitors_, [](const Visitor& visitor) { return visitor.ended; });
}

void DirectPlayTransport::Round() {
    std::vector<std::intptr_t> readable;
    std::vector<std::intptr_t> writable;
    {
        const std::lock_guard lock(play_.mutex);
        for (const Socket* const socket : {&listener_, &datagram_, &search_datagram_, &search_listener_}) {
            if (socket->valid()) {
                readable.push_back(socket->get());
            }
        }
        for (const Visitor& visitor : visitors_) {
            readable.push_back(visitor.socket.get());
        }
        for (const auto& [key, link] : links_) {
            if (link.socket.valid() && !link.packets.empty()) {
                writable.push_back(link.socket.get());
            }
        }
    }
    constexpr int kWaitMilliseconds = 10;  // new sockets are noticed after this
    if (!platform::WaitForSockets(readable, writable, kWaitMilliseconds)) {
        std::this_thread::sleep_for(milliseconds(5));
    }

    const std::lock_guard lock(play_.mutex);
    const auto now = Clock::now();
    if (play_.searching && now - last_search_ >= kSearchInterval) {
        SendSearch();
    }
    ReadVisitors();
    ReadDatagrams();
    for (auto& [key, link] : links_) {
        // Nobody answers on these; a connection the other side has ended is noticed here.
        std::uint8_t byte = 0;
        if (link.socket.valid() && link.socket.Receive(&byte, 1) < 0) {
            link.socket.Close();
            links_wanted_.notify_all();
        }
        Flush(&link);
    }
    std::erase_if(links_, [&](const auto& link) {
        const Address to{link.first.first, link.first.second};
        return link.second.packets.empty() && now - link.second.last_used > kIdleLink && MemberAt(to) == nullptr;
    });
    if (play_.open) {
        WatchMembers();
    }
    play_.changed.notify_all();
}

}  // namespace

std::unique_ptr<Transport> NewDirectPlayTransport(PlaySession* play, const NetworkOptions& options) {
    return std::make_unique<DirectPlayTransport>(play, options);
}

}  // namespace s3re::host

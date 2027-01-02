// The network layer's side of the relay (host/own_transport.cpp; the protocol: docs/network_layer.md, "The relay"),
// with a relay of the test's own on this computer's own address (127.0.0.1).

#include "host/network_bytes.h"
#include "host/network_session.h"
#include "platform/sockets.h"
#include "system/program.h"
#include "tls_server.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <list>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace s3re::host {
namespace {

using Bytes = std::vector<std::uint8_t>;
using platform::Socket;

// The protocol as it is written down; the numbers are not the code's own names on purpose.
constexpr std::uint32_t kGreeting = 0x32523353;  // "S3R2"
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
constexpr std::uint8_t kControl = 1;
constexpr std::uint8_t kConnect = 2;
constexpr std::uint8_t kAccept = 3;
constexpr std::size_t kSecretSize = 16;

bool Eventually(const std::function<bool()>& condition) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!condition()) {
        if (std::chrono::steady_clock::now() > end) {
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return true;
}

// A small relay: one thread that serves every connection in turn.
class Relay {
public:
    explicit Relay(std::string key) : key_(std::move(key)), listener_(Socket::Tcp()) {
        listening_ = listener_.Bind({platform::kThisComputer, 0}) && listener_.Listen();
        thread_ = std::thread([this] {
            while (!stop_) {
                Round();
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        });
    }
    ~Relay() {
        stop_ = true;
        thread_.join();
    }
    Relay(const Relay&) = delete;
    Relay& operator=(const Relay&) = delete;

    bool IsListening() const { return listening_; }
    std::string Address() const { return Address(server_key_.Fingerprint()); }
    std::string Address(const platform::KeyFingerprint& key) const {
        return "127.0.0.1:" + std::to_string(listener_.Port()) + "#" + platform::TextOf(key);
    }

    void BreakControlConnections() {
        const std::lock_guard lock(mutex_);
        std::erase_if(clients_, [](const Client& client) { return client.purpose == kControl; });
    }
    // Answers every search first as if it were an older one.
    void AnswerOldSearchesOnly(bool only) { old_only_ = only; }
    // Whether somebody on the way could have read this, in all that went over the connections that are still open.
    bool IsReadable(std::string_view text) {
        const std::lock_guard lock(mutex_);
        return std::ranges::any_of(clients_, [text](const Client& client) {
            const Bytes wire = client.connection->Wire();
            return std::search(wire.begin(), wire.end(), text.begin(), text.end()) != wire.end();
        });
    }
    int Greetings() const { return greetings_; }
    int Published() const { return published_; }
    int Searches() const { return searches_; }
    std::size_t Sessions() {
        const std::lock_guard lock(mutex_);
        return static_cast<std::size_t>(
            std::ranges::count_if(clients_, [](const Client& client) { return !client.answer.empty(); }));
    }

private:
    struct Client {
        std::unique_ptr<testing_tls::ServerConnection> connection;
        Bytes received;
        std::uint8_t purpose = 0;  // 0: its greeting has not come yet
        bool gone = false;
        // A control connection: the computer's number and secret, and the session it told of.
        std::uint32_t address = 0;
        Bytes secret;
        std::string password;
        Bytes answer;
        // A connection to another computer: who it is joined with, and until then what the other one has to show.
        Client* partner = nullptr;
        Bytes ticket;
    };

    static void SendAll(const Client& client, const Bytes& bytes) {
        for (std::size_t sent = 0; sent < bytes.size();) {
            const int count = client.connection->Send(bytes.data() + sent, bytes.size() - sent);
            if (count < 0) {
                return;
            }
            sent += static_cast<std::size_t>(count);
        }
    }
    static void Send(const Client& client, RelayFrame type, const Writer& body) {
        Writer frame;
        frame.U32(static_cast<std::uint32_t>(body.bytes().size() + 1));  // (the type is counted)
        frame.U8(static_cast<std::uint8_t>(type));
        frame.Raw(body.bytes().data(), body.bytes().size());
        SendAll(client, frame.bytes());
    }
    static std::optional<std::pair<RelayFrame, Bytes>> NextFrame(Client* client) {
        constexpr std::size_t kLengthSize = 4;
        if (client->received.size() <= kLengthSize) {
            return std::nullopt;
        }
        const std::size_t size = Reader(client->received.data(), kLengthSize).U32();
        if (client->received.size() < kLengthSize + size) {
            return std::nullopt;
        }
        const auto type = static_cast<RelayFrame>(client->received[kLengthSize]);
        const auto end = client->received.begin() + static_cast<std::ptrdiff_t>(kLengthSize + size);
        Bytes bytes(client->received.begin() + static_cast<std::ptrdiff_t>(kLengthSize + 1), end);
        client->received.erase(client->received.begin(), end);
        return std::pair(type, std::move(bytes));
    }

    void Round() {
        const std::lock_guard lock(mutex_);
        platform::NetAddress from;
        if (Socket socket = listener_.Accept(&from); socket.valid()) {
            clients_.emplace_back().connection =
                std::make_unique<testing_tls::ServerConnection>(std::move(socket), &server_key_);
        }
        for (Client& client : clients_) {
            std::array<std::uint8_t, 4096> buffer{};
            const int count = client.connection->Receive(buffer.data(), buffer.size());
            client.gone = client.gone || count < 0;
            if (count > 0) {
                client.received.insert(client.received.end(), buffer.begin(), buffer.begin() + count);
            }
            Serve(&client);
        }
        for (Client& client : clients_) {
            if (client.partner != nullptr && client.gone) {
                client.partner->gone = true;
            }
        }
        std::erase_if(clients_, [](const Client& client) { return client.gone; });
    }
    void Serve(Client* client) {
        if (client->partner != nullptr) {
            SendAll(*client->partner, client->received);
            client->received.clear();
            return;
        }
        while (client->partner == nullptr && !client->gone) {
            const auto frame = NextFrame(client);
            if (!frame) {
                return;
            }
            Reader in(frame->second.data(), frame->second.size());
            if (client->purpose == 0) {
                client->gone = frame->first != RelayFrame::kHello || !Greet(client, &in);
            } else if (client->purpose == kControl) {
                Control(client, frame->first, &in);
            }
        }
    }
    // False: the connection ends.
    bool Greet(Client* client, Reader* in) {
        ++greetings_;
        if (in->U32() != kGreeting || in->Text() != key_) {
            Send(*client, RelayFrame::kRefused, Writer());
            return false;
        }
        client->purpose = in->U8();
        Bytes proof(kSecretSize);
        if (client->purpose == kControl) {
            client->address = ++last_address_;
            client->secret = Bytes(kSecretSize, static_cast<std::uint8_t>(client->address));
            Writer welcome;
            welcome.U32(client->address);
            welcome.Raw(client->secret.data(), client->secret.size());
            Send(*client, RelayFrame::kWelcome, welcome);
            return true;
        }
        in->Raw(proof.data(), proof.size());
        if (client->purpose == kConnect) {
            return CallComputer(client, proof, in->U32());
        }
        return client->purpose == kAccept && JoinWithCaller(client, proof);
    }
    bool CallComputer(Client* caller, const Bytes& secret, std::uint32_t address) {
        const auto find = [this](auto matches) {
            return std::ranges::find_if(
                clients_, [&](const Client& client) { return client.purpose == kControl && matches(client); });
        };
        const auto self = find([&](const Client& client) { return client.secret == secret; });
        const auto other = find([&](const Client& client) { return client.address == address; });
        if (self == clients_.end() || other == clients_.end()) {
            return false;
        }
        caller->ticket = Bytes(kSecretSize, ++last_ticket_);
        Writer incoming;
        incoming.U32(self->address);
        incoming.Raw(caller->ticket.data(), caller->ticket.size());
        Send(*other, RelayFrame::kIncoming, incoming);
        return true;
    }
    bool JoinWithCaller(Client* client, const Bytes& ticket) {
        const auto caller = std::ranges::find_if(clients_, [&](const Client& one) { return one.ticket == ticket; });
        if (caller == clients_.end()) {
            return false;
        }
        caller->ticket.clear();
        caller->partner = client;
        client->partner = &*caller;
        Send(*caller, RelayFrame::kConnected, Writer());
        Send(*client, RelayFrame::kConnected, Writer());
        return true;
    }
    void Control(Client* client, RelayFrame type, Reader* in) {
        switch (type) {
        case RelayFrame::kPublish:
            in->U32();  // the session's flags
            in->Id();
            in->Id();
            client->password = in->Text();
            client->answer = in->Block();
            ++published_;
            break;
        case RelayFrame::kUnpublish: client->answer.clear(); break;
        case RelayFrame::kSearch: {
            const std::uint32_t number = in->U32();
            in->Id();
            const std::string password = in->Text();
            ++searches_;
            for (const Client& host : clients_) {
                if (host.answer.empty()) {
                    continue;
                }
                Writer found;
                found.U32(old_only_ ? number - 1 : number);
                found.U8(host.password == password ? 1 : 0);
                found.U32(host.address);
                found.Block(host.answer.data(), host.answer.size());
                Send(*client, RelayFrame::kFound, found);
            }
            break;
        }
        default: break;
        }
    }

    const platform::Network network_;  // (first: the sockets need it)
    const std::string key_;
    testing_tls::ServerKey server_key_;
    Socket listener_;
    bool listening_ = false;
    std::mutex mutex_;
    std::list<Client> clients_;  // (a list: they point at each other)
    std::uint32_t last_address_ = 0x1000;
    std::uint8_t last_ticket_ = 0;
    std::atomic<bool> old_only_ = false;
    std::atomic<int> greetings_ = 0;
    std::atomic<int> published_ = 0;
    std::atomic<int> searches_ = 0;
    std::atomic<bool> stop_ = false;
    std::thread thread_;
};

class RelayedSessions : public testing::Test {
protected:
    RelayedSessions() {
        NewUniqueNumber(&application_);
        game_.application = application_;
        game_.name = "The game";
        game_.max_players = 4;
    }
    ~RelayedSessions() noexcept override = default;

    std::unique_ptr<NetworkSession> NewSide(const std::string& key = "the key") const {
        return std::make_unique<NetworkSession>(
            "", NetworkOptions{.loopback_only = true, .relay = relay_.Address(), .relay_key = key});
    }
    std::vector<CRunningSession> Found(NetworkSession* side) const {
        return side->FindSessions(application_, "", true);
    }
    static std::optional<Message> Next(NetworkSession* side, std::uint32_t player) {
        std::optional<Message> message;
        Eventually([&] {
            message = side->Receive(player, 1024);
            return message.has_value();
        });
        return message;
    }

    Guid application_{};
    CRunningSession game_;
    Relay relay_{"the key"};
};

TEST_F(RelayedSessions, ComputersMeetAndTalkThroughTheRelay) {
    ASSERT_TRUE(relay_.IsListening());
    const auto host = NewSide();
    const auto guest = NewSide();
    host->Host(game_, "");
    const std::uint32_t hostPlayer = host->CreatePlayer("Host", "", {}, nullptr);
    ASSERT_TRUE(Eventually([&] {
        const auto found = Found(guest.get());
        return found.size() == 1 && found[0].current_players == 1;
    }));

    const Guid instance = host->Description().instance;
    guest->Join(application_, instance, "");
    const std::uint32_t guestPlayer = guest->CreatePlayer("Guest", "", {}, nullptr);
    EXPECT_EQ(guest->Players().size(), 2u);
    const auto created = Next(host.get(), hostPlayer);
    ASSERT_TRUE(created);
    EXPECT_EQ(created->kind, Message::Kind::kPlayerCreated);
    EXPECT_EQ(created->player.short_name, "Guest");

    const Bytes question{1, 2, 3};
    guest->Send(guestPlayer, hostPlayer, question);
    const auto asked = Next(host.get(), hostPlayer);
    ASSERT_TRUE(asked);
    EXPECT_EQ(asked->from, guestPlayer);
    EXPECT_EQ(asked->data, question);
    const Bytes answer(900, 7);
    host->Send(hostPlayer, NetworkSession::kAllPlayers, answer);
    const auto answered = Next(guest.get(), guestPlayer);
    ASSERT_TRUE(answered);
    EXPECT_EQ(answered->data, answer);

    guest->Close();
    host->Close();
    EXPECT_TRUE(Eventually([&] { return relay_.Sessions() == 0; }));  // the host took its entry back
}

TEST_F(RelayedSessions, ARelayThatWantsAnotherKeyGivesNoSessions) {
    ASSERT_TRUE(relay_.IsListening());
    const auto host = NewSide();
    host->Host(game_, "");
    ASSERT_TRUE(Eventually([&] { return relay_.Sessions() == 1; }));
    const int before = relay_.Greetings();
    const auto stranger = NewSide("another key");
    Found(stranger.get());
    ASSERT_TRUE(Eventually([&] { return relay_.Greetings() > before; }));
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    EXPECT_TRUE(Found(stranger.get()).empty());
    EXPECT_EQ(relay_.Searches(), 0);
}

TEST_F(RelayedSessions, AnAnswerToAnOlderSearchDoesNotCount) {
    ASSERT_TRUE(relay_.IsListening());
    relay_.AnswerOldSearchesOnly(true);
    const auto host = NewSide();
    const auto guest = NewSide();
    host->Host(game_, "");
    ASSERT_TRUE(Eventually([&] { return relay_.Sessions() == 1; }));
    Found(guest.get());
    const int before = relay_.Searches();
    ASSERT_TRUE(Eventually([&] { return relay_.Searches() >= before + 2; }));
    EXPECT_TRUE(Found(guest.get()).empty());
    relay_.AnswerOldSearchesOnly(false);
    EXPECT_TRUE(Eventually([&] { return Found(guest.get()).size() == 1; }));
}

TEST_F(RelayedSessions, ABrokenConnectionIsMadeAgainAndTheSessionToldAgain) {
    ASSERT_TRUE(relay_.IsListening());
    const auto host = NewSide();
    host->Host(game_, "");
    ASSERT_TRUE(Eventually([&] { return relay_.Sessions() == 1; }));
    const int published = relay_.Published();
    relay_.BreakControlConnections();
    EXPECT_EQ(relay_.Sessions(), 0u);
    EXPECT_TRUE(Eventually([&] { return relay_.Sessions() == 1; }));
    EXPECT_GT(relay_.Published(), published);

    // And a player still finds the way in.
    const auto guest = NewSide();
    guest->Join(application_, host->Description().instance, "");
    EXPECT_EQ(guest->Description().name, "The game");
}

TEST_F(RelayedSessions, NobodyOnTheWayReadsTheWords) {
    ASSERT_TRUE(relay_.IsListening());
    const auto host = NewSide();
    const auto guest = NewSide();
    host->Host(game_, "the password");
    const std::uint32_t player = host->CreatePlayer("A host's name", "", {}, nullptr);
    guest->Join(application_, host->Description().instance, "the password");
    const std::string said = "said in the game";
    guest->Send(guest->CreatePlayer("Guest", "", {}, nullptr), player, Bytes(said.begin(), said.end()));
    ASSERT_TRUE(Next(host.get(), player));
    for (const char* const text : {"the key", "the password", "The game", "A host's name", "said in the game"}) {
        EXPECT_FALSE(relay_.IsReadable(text)) << text;
    }
}

TEST_F(RelayedSessions, ARelayWithAnotherKeyThanTheAddressSaysHearsNothing) {
    ASSERT_TRUE(relay_.IsListening());
    const testing_tls::ServerKey other;
    NetworkSession guest(
        "",
        NetworkOptions{.loopback_only = true, .relay = relay_.Address(other.Fingerprint()), .relay_key = "the key"});
    Found(&guest);
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    EXPECT_TRUE(Found(&guest).empty());
    EXPECT_EQ(relay_.Greetings(), 0);
}

// --- with an address the player typed

class TypedAddress : public RelayedSessions {
protected:
    // A computer without a relay, and one with it whose player typed this computer's address.
    static std::unique_ptr<NetworkSession> NewDirectSide() {
        return std::make_unique<NetworkSession>("", NetworkOptions{.loopback_only = true});
    }
    static std::unique_ptr<NetworkSession> NewSideWithAddress(const std::string& relay) {
        return std::make_unique<NetworkSession>(
            "127.0.0.1", NetworkOptions{.loopback_only = true, .relay = relay, .relay_key = "the key"});
    }
};

TEST_F(TypedAddress, ItsSessionIsJoinedDirectlyAndTheRelaysThroughTheRelay) {
    ASSERT_TRUE(relay_.IsListening());
    const auto directHost = NewDirectSide();
    directHost->Host(game_, "");
    const std::uint32_t directPlayer = directHost->CreatePlayer("Direct", "", {}, nullptr);
    const auto relayedHost = NewSide();
    relayedHost->Host(game_, "");
    const std::uint32_t relayedPlayer = relayedHost->CreatePlayer("Relayed", "", {}, nullptr);
    const Guid direct = directHost->Description().instance;
    const Guid relayed = relayedHost->Description().instance;

    const auto guest = NewSideWithAddress(relay_.Address());
    ASSERT_TRUE(Eventually([&] { return Found(guest.get()).size() == 2; }));
    guest->Join(application_, direct, "");
    guest->CreatePlayer("Guest", "", {}, nullptr);
    auto created = Next(directHost.get(), directPlayer);
    ASSERT_TRUE(created);
    EXPECT_EQ(created->player.short_name, "Guest");
    // A third one without a relay reaches the guest too, whose port is open.
    const auto third = NewDirectSide();
    third->Join(application_, direct, "");
    EXPECT_EQ(third->Players().size(), 2u);
    third->Close();
    guest->Close();

    guest->Join(application_, relayed, "");
    guest->CreatePlayer("Guest", "", {}, nullptr);
    created = Next(relayedHost.get(), relayedPlayer);
    ASSERT_TRUE(created);
    EXPECT_EQ(created->player.short_name, "Guest");
}

TEST_F(TypedAddress, WithoutOneOnlyTheRelayIsAsked) {
    ASSERT_TRUE(relay_.IsListening());
    const auto host = NewDirectSide();
    host->Host(game_, "");
    const auto guest = NewSide();
    Found(guest.get());
    ASSERT_TRUE(Eventually([&] { return relay_.Searches() >= 2; }));
    EXPECT_TRUE(Found(guest.get()).empty());
}

// A relay that takes the connection and never says a word, the longest wait there is: the direct way doesn't feel it.
TEST_F(TypedAddress, ASilentRelayDoesNotHoldItUp) {
    const Socket silent = Socket::Tcp();
    ASSERT_TRUE(silent.Bind({platform::kThisComputer, 0}) && silent.Listen());
    const auto host = NewDirectSide();
    host->Host(game_, "");
    const auto guest = NewSideWithAddress("127.0.0.1:" + std::to_string(silent.Port()));
    const auto start = std::chrono::steady_clock::now();
    ASSERT_TRUE(Eventually([&] { return Found(guest.get()).size() == 1; }));
    EXPECT_LT(std::chrono::steady_clock::now() - start, std::chrono::seconds(3));
    // It stays in the list (a session not heard of for 5 seconds goes).
    while (std::chrono::steady_clock::now() - start < std::chrono::seconds(7)) {
        ASSERT_EQ(Found(guest.get()).size(), 1u);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    guest->Join(application_, host->Description().instance, "");
    EXPECT_EQ(guest->Description().name, "The game");
}

}  // namespace
}  // namespace s3re::host

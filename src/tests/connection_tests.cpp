// Encrypted connections (platform/connection.h) against a server in the same process, over 127.0.0.1.

#include "host/server_address.h"
#include "platform/connection.h"
#include "platform/sockets.h"
#include "tls_server.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <list>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace s3re::platform {
namespace {

using testing_tls::ServerConnection;
using testing_tls::ServerKey;
using Bytes = std::vector<std::uint8_t>;

constexpr int kPatience = 10000;  // milliseconds

// SHA-256 of nothing, and its base32 as Python's base64 module writes it.
constexpr KeyFingerprint kOfNothing = {0xe3, 0xb0, 0xc4, 0x42, 0x98, 0xfc, 0x1c, 0x14, 0x9a, 0xfb, 0xf4,
                                       0xc8, 0x99, 0x6f, 0xb9, 0x24, 0x27, 0xae, 0x41, 0xe4, 0x64, 0x9b,
                                       0x93, 0x4c, 0xa4, 0x95, 0x99, 0x1b, 0x78, 0x52, 0xb8, 0x55};
const std::string kTextOfNothing = "4oym-iquy-7qob-jgx3-6tej-s35z-eqt2-4qpe-msnz-gtfe-swmr-w6cs-xbkq";

TEST(KeyFingerprint, ItsTextIsTheServers) {
    EXPECT_EQ(TextOf(kOfNothing), kTextOfNothing);
    EXPECT_EQ(FingerprintOf(kTextOfNothing), kOfNothing);
    EXPECT_EQ(FingerprintOf("4OYMIQUY7QOBJGX36TEJS35ZEQT24QPEMSNZGTFESWMRW6CSXBKQ"), kOfNothing);
}

TEST(KeyFingerprint, EverythingElseIsNone) {
    for (const std::string& text :
         {std::string(), std::string("-"), kTextOfNothing.substr(1), kTextOfNothing + "a",
          "0" + kTextOfNothing.substr(1), kTextOfNothing.substr(0, kTextOfNothing.size() - 1) + "r",
          kTextOfNothing + " ", " " + kTextOfNothing}) {
        EXPECT_EQ(FingerprintOf(text), std::nullopt) << text;
    }
}

TEST(ServerAddress, WithAFingerprint) {
    using host::ServerAddress;
    using host::ServerAddressOf;
    EXPECT_EQ(ServerAddressOf("example.org#" + kTextOfNothing, 3344), (ServerAddress{"example.org", 3344, kOfNothing}));
    EXPECT_EQ(ServerAddressOf("192.0.2.7:1#" + kTextOfNothing, 3344), (ServerAddress{"192.0.2.7", 1, kOfNothing}));
    EXPECT_EQ(ServerAddressOf("192.0.2.7:1", 3344), (ServerAddress{"192.0.2.7", 1, std::nullopt}));
    // One that is wrong is no address at all: it must not become one without a check.
    for (const std::string& text : {"example.org#", "example.org#abcd", "#4oym", "example.org:#4oym"}) {
        EXPECT_EQ(ServerAddressOf(text, 3344), std::nullopt) << text;
    }
    EXPECT_EQ(ServerAddressOf("#" + kTextOfNothing, 3344), std::nullopt);
    EXPECT_EQ(ServerAddressOf("example.org#" + kTextOfNothing + "#", 3344), std::nullopt);
    EXPECT_EQ(ServerAddressOf("example.org#" + kTextOfNothing + ":1", 3344), std::nullopt);
}

// A server that takes one connection and does something with it, in a thread of its own.
class Server {
public:
    using Serving = std::function<void(ServerConnection*, const std::atomic<bool>& stop)>;
    explicit Server(Serving serving, ServerKey* signer = nullptr) : listener_(Socket::Tcp()) {
        testing_tls::Require(listener_.Bind({kThisComputer, 0}) && listener_.Listen(), "no port");
        thread_ = std::thread([this, serving = std::move(serving), signer] {
            while (!stop_) {
                NetAddress from;
                Socket socket = listener_.Accept(&from);
                if (socket.valid()) {
                    ServerConnection connection(std::move(socket), &key, signer);
                    serving(&connection, stop_);
                    return;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        });
    }
    ~Server() {
        stop_ = true;
        thread_.join();
    }
    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    NetAddress Address() const { return {kThisComputer, listener_.Port()}; }

private:
    const Network network_;  // (first: the sockets need it)

public:
    ServerKey key;

private:
    Socket listener_;
    std::atomic<bool> stop_ = false;
    std::thread thread_;
};

// Both sides' loops: the next bytes, or nothing when the connection has ended (or the time is up).
template <typename Side>
Bytes Take(Side* side, std::size_t atLeast) {
    Bytes all;
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(kPatience);
    while (all.size() < atLeast && std::chrono::steady_clock::now() < end) {
        std::uint8_t buffer[5000];
        const int got = side->Receive(buffer, sizeof(buffer));
        if (got < 0) {
            break;
        }
        all.insert(all.end(), buffer, buffer + got);
        if (got == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
    return all;
}
template <typename Side>
bool Give(Side* side, const Bytes& bytes) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(kPatience);
    for (std::size_t done = 0; done < bytes.size();) {
        const int sent = side->Send(bytes.data() + done, bytes.size() - done);
        if (sent < 0 || std::chrono::steady_clock::now() > end) {
            return false;
        }
        done += static_cast<std::size_t>(sent);
        if (sent == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
    return true;
}
Bytes BytesOf(std::string_view text) { return {text.begin(), text.end()}; }
bool Holds(const Bytes& all, std::string_view text) {
    return std::search(all.begin(), all.end(), text.begin(), text.end()) != all.end();
}

TEST(SecureConnection, WordsGoBothWaysAndNobodyOnTheWayReadsThem) {
    Bytes wire;
    Bytes heard;
    {
        Server server([&](ServerConnection* side, const std::atomic<bool>&) {
            heard = Take(side, 18);
            Give(side, BytesOf("the answer"));
            Take(side, 1);  // (until the client ends)
            wire = side->Wire();
        });
        SecureResult result = ConnectSecurely(server.Address(), kPatience, server.key.Fingerprint());
        ASSERT_TRUE(result.connection.valid()) << result.problem;
        EXPECT_EQ(result.server, server.key.Fingerprint());
        ASSERT_TRUE(Give(&result.connection, BytesOf("a secret password!")));
        EXPECT_EQ(Take(&result.connection, 10), BytesOf("the answer"));
        result.connection.EndSending();
        result.connection.Close();
    }
    EXPECT_EQ(heard, BytesOf("a secret password!"));
    EXPECT_GT(wire.size(), 500u);
    EXPECT_FALSE(Holds(wire, "a secret password!"));
    EXPECT_FALSE(Holds(wire, "the answer"));
}

TEST(SecureConnection, AnotherKeyThanTheFingerprintsIsRefused) {
    Bytes heard;
    const ServerKey other;
    {
        Server server([&](ServerConnection* side, const std::atomic<bool>&) { heard = Take(side, 1); });
        const SecureResult result = ConnectSecurely(server.Address(), kPatience, other.Fingerprint());
        EXPECT_FALSE(result.connection.valid());
        EXPECT_NE(result.problem.find("fingerprint"), std::string::npos) << result.problem;
    }
    EXPECT_TRUE(heard.empty());
}

// Without a fingerprint every server will do, and the caller learns which key it was.
TEST(SecureConnection, WithoutAFingerprintTheKeyIsReported) {
    Server server([](ServerConnection* side, const std::atomic<bool>&) { Give(side, BytesOf("x")); });
    SecureResult result = ConnectSecurely(server.Address(), kPatience, std::nullopt);
    ASSERT_TRUE(result.connection.valid()) << result.problem;
    EXPECT_EQ(result.server, server.key.Fingerprint());
    EXPECT_EQ(Take(&result.connection, 1), BytesOf("x"));
}

// Everybody sees the server's certificate; who shows it without having its key is found out, fingerprint or not.
TEST(SecureConnection, ACertificateWithoutItsKeyIsRefused) {
    for (const bool withFingerprint : {true, false}) {
        ServerKey thief;
        Bytes heard;
        {
            Server server([&](ServerConnection* side, const std::atomic<bool>&) { heard = Take(side, 1); }, &thief);
            const SecureResult result = ConnectSecurely(
                server.Address(), kPatience, withFingerprint ? std::optional(server.key.Fingerprint()) : std::nullopt);
            EXPECT_FALSE(result.connection.valid());
            EXPECT_FALSE(result.problem.empty());
        }
        EXPECT_TRUE(heard.empty());
    }
}

TEST(SecureConnection, AGoodbyeIsToldFromACutOff) {
    for (const bool properly : {true, false}) {
        Server server([&](ServerConnection* side, const std::atomic<bool>&) {
            Give(side, BytesOf("last words"));
            if (properly) {
                side->Goodbye();
            } else {
                side->CutOff();
            }
        });
        SecureResult result = ConnectSecurely(server.Address(), kPatience, server.key.Fingerprint());
        ASSERT_TRUE(result.connection.valid()) << result.problem;
        EXPECT_EQ(Take(&result.connection, 1000), BytesOf("last words"));
        char more = 0;
        EXPECT_EQ(result.connection.Receive(&more, 1), -1);
        EXPECT_EQ(result.connection.EndedProperly(), properly);
    }
}

// Megabytes both ways at once, the client's blocks growing while an earlier part waits; the server's network takes and
// gives only a few bytes at a time.
TEST(SecureConnection, LargeMessagesArriveWhole) {
    for (const std::size_t trickle : {std::size_t{0}, std::size_t{700}}) {
        const std::size_t size = trickle == 0 ? 3'000'000 : 300'000;
        Bytes up(size);
        Bytes down(size);
        std::iota(up.begin(), up.end(), std::uint8_t{1});
        for (std::size_t k = 0; k < size; ++k) {
            down[k] = static_cast<std::uint8_t>(k * k >> 7);
        }
        Bytes got;
        std::atomic<std::size_t> gotSize = 0;
        Bytes received;
        {
            Server server([&](ServerConnection* side, const std::atomic<bool>& stop) {
                if (trickle != 0) {
                    side->Trickle(trickle);
                }
                std::size_t given = 0;
                while (!stop && (got.size() < size || given < size)) {
                    std::uint8_t buffer[3000];
                    const int count = side->Receive(buffer, sizeof(buffer));
                    if (count < 0) {
                        return;
                    }
                    got.insert(got.end(), buffer, buffer + count);
                    gotSize = got.size();
                    if (given < size) {
                        given += static_cast<std::size_t>((std::max)(0, side->Send(down.data() + given, size - given)));
                    }
                }
                while (!stop && side->Receive(&received, 0) == 0) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
            });
            SecureResult result = ConnectSecurely(server.Address(), kPatience, server.key.Fingerprint());
            ASSERT_TRUE(result.connection.valid()) << result.problem;
            std::size_t sent = 0;
            const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(3 * kPatience);
            for (std::size_t offered = 10'000;
                 (sent < size || received.size() < size) && std::chrono::steady_clock::now() < end;
                 offered = (std::min)(offered + 7'777, size)) {
                if (sent < offered) {
                    const int count = result.connection.Send(up.data() + sent, offered - sent);
                    ASSERT_GE(count, 0);
                    sent += static_cast<std::size_t>(count);
                }
                std::uint8_t buffer[20'000];
                const int count = result.connection.Receive(buffer, sizeof(buffer));
                ASSERT_GE(count, 0);
                received.insert(received.end(), buffer, buffer + count);
            }
            while (gotSize < size && std::chrono::steady_clock::now() < end) {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
        }
        EXPECT_EQ(got == up, true) << got.size();
        EXPECT_EQ(received == down, true) << received.size();
    }
}

// A relayed game has a connection for every other player, and the relay's own.
TEST(SecureConnection, ManyAtOnce) {
    constexpr int kCount = 30;
    std::list<Server> servers;
    std::vector<SecureResult> results;
    for (int k = 0; k < kCount; ++k) {
        Server& server = servers.emplace_back([](ServerConnection* side, const std::atomic<bool>&) {
            Give(side, Take(side, 1));
            Take(side, 1);  // (until the client ends)
        });
        results.push_back(ConnectSecurely(server.Address(), kPatience, server.key.Fingerprint()));
        ASSERT_TRUE(results.back().connection.valid()) << k << ": " << results.back().problem;
    }
    for (int k = 0; k < kCount; ++k) {
        const Bytes word{static_cast<std::uint8_t>(k)};
        ASSERT_TRUE(Give(&results[static_cast<std::size_t>(k)].connection, word));
        EXPECT_EQ(Take(&results[static_cast<std::size_t>(k)].connection, 1), word);
    }
    results.clear();
}

TEST(SecureConnection, AServerThatSaysNothingOrSomethingElseIsGivenUp) {
    const Network network;
    const Socket silent = Socket::Tcp();
    ASSERT_TRUE(silent.Bind({kThisComputer, 0}) && silent.Listen());
    const auto start = std::chrono::steady_clock::now();
    EXPECT_FALSE(ConnectSecurely(silent.Address(), 300, std::nullopt).connection.valid());
    EXPECT_LT(std::chrono::steady_clock::now() - start, std::chrono::seconds(3));
    EXPECT_FALSE(ConnectSecurely({kThisComputer, 1}, 300, std::nullopt).connection.valid());  // nobody there

    std::thread other([&] {
        NetAddress from;
        for (int k = 0; k < 2; ++k) {  // (the first one is the connection from above)
            Socket socket;
            for (int tries = 0; tries < 5000 && !socket.valid(); ++tries) {
                socket = silent.Accept(&from);
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            const std::string answer = "HTTP/1.1 400 Bad Request\r\n\r\n";
            socket.Send(answer.data(), answer.size());
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    });
    const SecureResult result = ConnectSecurely(silent.Address(), kPatience, std::nullopt);
    other.join();
    EXPECT_FALSE(result.connection.valid());
    EXPECT_NE(result.problem.find("no encrypted connection"), std::string::npos) << result.problem;
}

// What a server does that has no room for another player (tools/lobby_server).
TEST(SecureConnection, AServerThatClosesAtOnceMayBeFull) {
    const Network network;
    const Socket full = Socket::Tcp();
    ASSERT_TRUE(full.Bind({kThisComputer, 0}) && full.Listen());
    std::thread server([&] {
        NetAddress from;
        for (int tries = 0; tries < 5000; ++tries) {
            Socket socket = full.Accept(&from);
            if (socket.valid()) {
                // Our first message is taken: bytes left unread would make it a reset.
                char bytes[1024];
                for (int wait = 0; wait < 1000 && socket.Receive(bytes, sizeof(bytes)) == 0; ++wait) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
                return;  // closes it
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    });
    const SecureResult result = ConnectSecurely(full.Address(), kPatience, std::nullopt);
    server.join();
    EXPECT_FALSE(result.connection.valid());
    EXPECT_NE(result.problem.find("may be full"), std::string::npos) << result.problem;
}

}  // namespace
}  // namespace s3re::platform

// How the lobby's blocks travel (host/secure_lobby.h, portable/system/internet_library.cpp), against a server in the same
// process that sends every block back.

#include "host/secure_lobby.h"
#include "system/internet_library.h"
#include "tls_server.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace s3re::host {
namespace {

using Bytes = std::vector<std::uint8_t>;
using platform::NetAddress;
using testing_tls::ServerConnection;
using testing_tls::ServerKey;

constexpr int kPatience = 10000;  // milliseconds

Bytes BytesOf(std::string_view text) { return {text.begin(), text.end()}; }

constexpr int kFlood = 3000;              // blocks
constexpr std::size_t kFloodSize = 1000;  // bytes of each
Bytes FloodBlock(int number) { return Bytes(kFloodSize, static_cast<std::uint8_t>(number)); }

// Takes one connection after another and sends back what comes. The blocks "goodbye" and "cut" end the connection,
// "empty" is answered with an empty block and "flood" with very many.
class Echo {
public:
    explicit Echo(ServerKey* key) : key_(key), listener_(platform::Socket::Tcp()) {
        testing_tls::Require(listener_.Bind({platform::kThisComputer, 0}) && listener_.Listen(), "no port");
        thread_ = std::thread([this] {
            while (!stop_) {
                NetAddress from;
                if (platform::Socket socket = listener_.Accept(&from); socket.valid()) {
                    ++connections_;
                    ServerConnection connection(std::move(socket), key_);
                    Serve(&connection);
                    const Bytes wire = connection.Wire();
                    const std::lock_guard lock(mutex_);
                    wire_.insert(wire_.end(), wire.begin(), wire.end());
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        });
    }
    ~Echo() {
        stop_ = true;
        thread_.join();
    }
    Echo(const Echo&) = delete;
    Echo& operator=(const Echo&) = delete;

    NetAddress Address() const { return {platform::kThisComputer, listener_.Port()}; }
    int Connections() const { return connections_; }
    int Blocks() const { return blocks_; }
    bool IsReadable(std::string_view text) {  // in the connections that have ended
        const std::lock_guard lock(mutex_);
        return std::search(wire_.begin(), wire_.end(), text.begin(), text.end()) != wire_.end();
    }
    std::size_t WireSize() {
        const std::lock_guard lock(mutex_);
        return wire_.size();
    }

private:
    void Serve(ServerConnection* connection) {
        Bytes received;
        Bytes unsent;
        while (!stop_) {
            std::uint8_t buffer[4096];
            const int got = connection->Receive(buffer, sizeof(buffer));
            if (got < 0) {
                return;
            }
            received.insert(received.end(), buffer, buffer + got);
            while (received.size() >= 2 &&
                   received.size() - 2 >= static_cast<std::size_t>(received[0] | received[1] << 8)) {
                const auto end = received.begin() + 2 + (received[0] | received[1] << 8);
                const Bytes block(received.begin() + 2, end);
                ++blocks_;
                if (block == BytesOf("goodbye")) {
                    connection->Goodbye();
                    return;
                }
                if (block == BytesOf("cut")) {
                    return;
                }
                if (block == BytesOf("empty")) {
                    unsent.insert(unsent.end(), {0, 0});
                } else if (block == BytesOf("flood")) {
                    for (int k = 0; k < kFlood; ++k) {
                        const Bytes part = FloodBlock(k);
                        unsent.insert(unsent.end(), {kFloodSize & 0xff, kFloodSize >> 8});
                        unsent.insert(unsent.end(), part.begin(), part.end());
                    }
                } else {
                    unsent.insert(unsent.end(), received.begin(), end);
                }
                received.erase(received.begin(), end);
            }
            if (!unsent.empty()) {
                const int sent = connection->Send(unsent.data(), unsent.size());
                if (sent < 0) {
                    return;
                }
                unsent.erase(unsent.begin(), unsent.begin() + sent);
            }
            if (got == 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        }
    }

    const platform::Network network_;  // (first: the sockets need it)
    ServerKey* const key_;
    platform::Socket listener_;
    std::atomic<bool> stop_ = false;
    std::atomic<int> connections_ = 0;
    std::atomic<int> blocks_ = 0;
    std::mutex mutex_;
    Bytes wire_;
    std::thread thread_;
};

void Send(SecureLobby* lobby, const NetAddress& to, const Bytes& block) {
    lobby->SendTo(to, block.data(), block.size());
}
// The next block, or "lost" or "nothing".
Bytes Next(SecureLobby* lobby, NetAddress* from = nullptr, int patience = kPatience) {
    if (!lobby->HasSomething(patience)) {
        return BytesOf("nothing");
    }
    Bytes block(0x10000);
    NetAddress sender;
    const int got = lobby->ReceiveFrom(from != nullptr ? from : &sender, block.data(), block.size());
    if (got < 0) {
        return BytesOf("lost");
    }
    block.resize(static_cast<std::size_t>(got));
    return block;
}

TEST(LobbyKeys, AreTakenOutOfTheAddresses) {
    const ServerKey key;
    const std::string text = platform::TextOf(key.Fingerprint());
    containers::Vector<std::string> servers;
    servers.Append("a.example.org:3344");
    LobbySecurity security = TakeLobbyKeys(&servers, false);
    EXPECT_FALSE(security.cleartext);
    EXPECT_TRUE(security.keys.empty());
    EXPECT_FALSE(security.refuse_all);

    servers.Append("b.example.org#" + text);
    servers.Append("c.example.org:7#" + text);
    security = TakeLobbyKeys(&servers, false);
    EXPECT_EQ(security.keys, (std::vector{key.Fingerprint(), key.Fingerprint()}));
    EXPECT_FALSE(security.refuse_all);
    EXPECT_EQ(Bytes(servers.begin()[0].begin(), servers.begin()[0].end()), BytesOf("a.example.org:3344"));
    EXPECT_EQ(servers.begin()[1], "b.example.org:3344");
    EXPECT_EQ(servers.begin()[2], "c.example.org:7");

    servers.Append("d.example.org:3344#abcd");  // a fingerprint that is none
    EXPECT_TRUE(TakeLobbyKeys(&servers, false).refuse_all);
    EXPECT_EQ(servers.begin()[3], "d.example.org:3344");
}

TEST(LobbyKeys, CleartextIsOnlyWithoutAFingerprint) {
    const ServerKey key;
    containers::Vector<std::string> servers;
    servers.Append("127.0.0.1:3344");
    EXPECT_TRUE(TakeLobbyKeys(&servers, true).cleartext);
    servers.Append("127.0.0.1:3344#" + platform::TextOf(key.Fingerprint()));
    const LobbySecurity security = TakeLobbyKeys(&servers, true);
    EXPECT_FALSE(security.cleartext);
    EXPECT_TRUE(security.refuse_all);
}

TEST(SecureLobby, BlocksComeBackWholeAndUnreadable) {
    ServerKey key;
    Echo first(&key);
    Echo second(&key);
    {
        SecureLobby lobby({.keys = {key.Fingerprint()}});
        EXPECT_FALSE(lobby.HasSomething(0));
        NetAddress from;
        Send(&lobby, first.Address(), BytesOf("the password"));
        EXPECT_EQ(Next(&lobby, &from), BytesOf("the password"));
        EXPECT_EQ(from.port, first.Address().port);
        EXPECT_EQ(from.ip, first.Address().ip);
        Send(&lobby, second.Address(), BytesOf("another one"));
        EXPECT_EQ(Next(&lobby, &from), BytesOf("another one"));
        EXPECT_EQ(from.port, second.Address().port);
        // Many at once, of every size there is.
        std::vector<Bytes> blocks;
        for (const std::size_t size : {1, 2, 255, 256, 257, 1400, 8192, 65535}) {
            blocks.emplace_back(size, static_cast<std::uint8_t>(size));
        }
        for (const Bytes& block : blocks) {
            Send(&lobby, first.Address(), block);
        }
        for (const Bytes& block : blocks) {
            EXPECT_EQ(Next(&lobby) == block, true) << block.size();
        }
        EXPECT_EQ(first.Connections(), 1);
        Send(&lobby, first.Address(), BytesOf("the last word"));  // (goes out although the lobby closes)
    }
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(kPatience);
    while ((first.WireSize() == 0 || second.WireSize() == 0) && std::chrono::steady_clock::now() < end) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    EXPECT_EQ(first.Blocks(), 10);
    EXPECT_GT(first.WireSize(), 70000u);
    EXPECT_FALSE(first.IsReadable("the password"));
    EXPECT_FALSE(first.IsReadable("the last word"));
    EXPECT_FALSE(second.IsReadable("another one"));
}

// A block that doesn't fit is cut, as a packet is.
TEST(SecureLobby, ALongBlockIsCutToTheRoomThereIs) {
    ServerKey key;
    Echo echo(&key);
    SecureLobby lobby({.keys = {key.Fingerprint()}});
    Send(&lobby, echo.Address(), BytesOf("0123456789"));
    ASSERT_TRUE(lobby.HasSomething(kPatience));
    char text[5] = "";
    NetAddress from;
    EXPECT_EQ(lobby.ReceiveFrom(&from, text, 4), 4);
    EXPECT_STREQ(text, "0123");
}

TEST(SecureLobby, AnotherKeyIsRefusedAndHearsNothing) {
    ServerKey key;
    const ServerKey other;
    Echo echo(&key);
    for (const bool refuseAll : {false, true}) {
        SecureLobby lobby({.keys = {other.Fingerprint()}, .refuse_all = refuseAll});
        Send(&lobby, echo.Address(), BytesOf("the password"));
        EXPECT_EQ(Next(&lobby), BytesOf("lost"));
    }
    EXPECT_EQ(echo.Blocks(), 0);
    EXPECT_EQ(echo.Connections(), 1);  // (none at all when every one is refused)
}

TEST(SecureLobby, WithoutAFingerprintItIsEncryptedAllTheSame) {
    ServerKey key;
    Echo echo(&key);
    SecureLobby lobby({});
    Send(&lobby, echo.Address(), BytesOf("x"));
    EXPECT_EQ(Next(&lobby), BytesOf("x"));
}

TEST(SecureLobby, ACutConnectionIsLostAndAGoodbyeIsNot) {
    ServerKey key;
    Echo echo(&key);
    SecureLobby lobby({.keys = {key.Fingerprint()}});
    Send(&lobby, echo.Address(), BytesOf("goodbye"));
    EXPECT_EQ(Next(&lobby, nullptr, 500), BytesOf("nothing"));
    Send(&lobby, echo.Address(), BytesOf("again"));  // over a new connection
    EXPECT_EQ(Next(&lobby), BytesOf("again"));
    EXPECT_EQ(echo.Connections(), 2);
    Send(&lobby, echo.Address(), BytesOf("cut"));
    EXPECT_EQ(Next(&lobby), BytesOf("lost"));
    EXPECT_EQ(Next(&lobby, nullptr, 0), BytesOf("nothing"));  // (told once)
}

// An empty block would look like nothing to the game, and any number of them would count as no bytes.
TEST(SecureLobby, AnEmptyBlockEndsTheConnection) {
    ServerKey key;
    Echo echo(&key);
    SecureLobby lobby({.keys = {key.Fingerprint()}});
    Send(&lobby, echo.Address(), BytesOf("empty"));
    EXPECT_EQ(Next(&lobby), BytesOf("lost"));
}

// More than the lobby keeps for a game that doesn't ask: the rest waits in the network and nothing gets lost.
TEST(SecureLobby, AGameThatDoesNotListenForAWhileMissesNothing) {
    ServerKey key;
    Echo echo(&key);
    SecureLobby lobby({.keys = {key.Fingerprint()}});
    Send(&lobby, echo.Address(), BytesOf("flood"));
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    for (int k = 0; k < kFlood; ++k) {
        ASSERT_EQ(Next(&lobby) == FloodBlock(k), true) << k;
    }
}

// One server of several that isn't there doesn't matter; when none is left it does.
TEST(SecureLobby, AServerThatIsNotThereIsMissedOnlyWhenItIsTheLast) {
    ServerKey key;
    Echo echo(&key);
    const NetAddress nobody{platform::kThisComputer, 1};
    SecureLobby lobby({.keys = {key.Fingerprint()}});
    Send(&lobby, echo.Address(), BytesOf("here"));
    EXPECT_EQ(Next(&lobby), BytesOf("here"));
    Send(&lobby, nobody, BytesOf("there?"));
    EXPECT_EQ(Next(&lobby, nullptr, 3000), BytesOf("nothing"));
    SecureLobby alone({.keys = {key.Fingerprint()}});
    Send(&alone, nobody, BytesOf("there?"));
    EXPECT_EQ(Next(&alone), BytesOf("lost"));
}

// A server that takes the connection and is silent: closing doesn't wait for the whole time it may take.
TEST(SecureLobby, ClosingDoesNotWaitForASilentServer) {
    const platform::Network network;
    const platform::Socket silent = platform::Socket::Tcp();
    ASSERT_TRUE(silent.Bind({platform::kThisComputer, 0}) && silent.Listen());
    const auto start = std::chrono::steady_clock::now();
    {
        SecureLobby lobby({});
        Send(&lobby, silent.Address(), BytesOf("x"));
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    EXPECT_LT(std::chrono::steady_clock::now() - start, std::chrono::seconds(2));
}

// --- As the game calls it

template <typename Function>
Function* WinsockFunction(const char* name) {
    return reinterpret_cast<Function*>(portable::InternetFunction(name));
}

class LobbySocket : public testing::Test {
protected:
    LobbySocket() {
        std::uint8_t data[0x198];
        WinsockFunction<std::uint32_t(std::uint32_t, void*)>("WSAStartup")(0x101, data);
    }
    ~LobbySocket() noexcept override { UseLobbySecurity({}); }

    static std::uintptr_t Open() {
        return WinsockFunction<std::uintptr_t(std::uint32_t, std::uint32_t, std::uint32_t)>("socket")(2, 2, 0);
    }
    static std::uint32_t Close(std::uintptr_t socket) {
        return WinsockFunction<std::uint32_t(std::uintptr_t)>("closesocket")(socket);
    }
    static Bytes Record(const NetAddress& address) {  // sockaddr_in
        Bytes record(16);
        record[0] = 2;
        record[2] = static_cast<std::uint8_t>(address.port >> 8);
        record[3] = static_cast<std::uint8_t>(address.port);
        std::memcpy(&record[4], &address.ip, 4);
        return record;
    }
    static std::uint32_t SendTo(std::uintptr_t socket, const NetAddress& to, const Bytes& bytes) {
        return WinsockFunction<std::uint32_t(std::uintptr_t, const void*, std::uint32_t, std::uint32_t, const void*,
                                             std::uint32_t)>("sendto")(
            socket, bytes.data(), static_cast<std::uint32_t>(bytes.size()), 0, Record(to).data(), 16);
    }
    static bool Wait(std::uintptr_t socket, int seconds) {
        struct {
            std::uint32_t count;
            std::uintptr_t sockets[64];
        } set{1, {socket}};
        const std::int32_t time[2] = {seconds, 0};
        return WinsockFunction<std::uint32_t(std::uint32_t, void*, void*, void*, const void*)>("select")(
                   0, &set, nullptr, nullptr, time) == 1;
    }
    static std::uint32_t ReceiveFrom(std::uintptr_t socket, Bytes* bytes, Bytes* from) {
        from->resize(16);
        std::uint32_t length = 16;
        return WinsockFunction<std::uint32_t(std::uintptr_t, void*, std::uint32_t, std::uint32_t, void*,
                                             std::uint32_t*)>("recvfrom")(
            socket, bytes->data(), static_cast<std::uint32_t>(bytes->size()), 0, from->data(), &length);
    }
    static std::uint32_t LastError() { return WinsockFunction<std::uint32_t()>("WSAGetLastError")(); }
};

TEST_F(LobbySocket, IsEncryptedWithoutAnyOption) {
    ServerKey key;
    Echo echo(&key);
    const std::uintptr_t socket = Open();
    EXPECT_EQ(SendTo(socket, echo.Address(), BytesOf("hello")), 5u);
    ASSERT_TRUE(Wait(socket, 10));
    Bytes bytes(100);
    Bytes from;
    EXPECT_EQ(ReceiveFrom(socket, &bytes, &from), 5u);
    EXPECT_EQ(from, Record(echo.Address()));
    SendTo(socket, echo.Address(), BytesOf("cut"));
    ASSERT_TRUE(Wait(socket, 10));
    EXPECT_EQ(ReceiveFrom(socket, &bytes, &from), 0xffffffffu);
    EXPECT_EQ(LastError(), 10054u);  // WSAECONNRESET
    EXPECT_EQ(Close(socket), 0u);
}

TEST_F(LobbySocket, CleartextStaysOnThisComputer) {
    const platform::Network network;
    const platform::Socket server = platform::Socket::Udp();
    ASSERT_TRUE(server.Bind({platform::kThisComputer, 0}));
    UseLobbySecurity({.cleartext = true});
    const std::uintptr_t socket = Open();
    EXPECT_EQ(SendTo(socket, server.Address(), BytesOf("hello")), 5u);
    ASSERT_TRUE(server.HasSomething(kPatience));
    std::uint8_t bytes[10];
    NetAddress from;
    EXPECT_EQ(server.ReceiveFrom(&from, bytes, sizeof(bytes)), 5);
    // 192.0.2.1: an address nobody has (RFC 5737).
    EXPECT_EQ(SendTo(socket, {0x010200c0, 9}, BytesOf("hello")), 0xffffffffu);
    EXPECT_EQ(LastError(), 10051u);  // WSAENETUNREACH
    EXPECT_EQ(Close(socket), 0u);
}

}  // namespace
}  // namespace s3re::host

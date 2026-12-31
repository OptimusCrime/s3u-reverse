// portable_sockets_check FILE: what the functions of platform/sockets.h answer, on this computer
// alone (127.0.0.1), as lines in FILE. They must be the same with Winsock and with the sockets of
// other systems (tools/check_portable_system.py). Exit code 0 when it ran to its end.

#include "platform/sockets.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

using namespace s3re::platform;

namespace {

std::ofstream g_results;

void Tell(const std::string& what, long long value) { g_results << what << ": " << value << '\n'; }

long long MillisecondsOf(const auto& call) {
    const auto start = std::chrono::steady_clock::now();
    call();
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
}

// Waits for a caller, a second at most.
Socket Answered(const Socket& listening, NetAddress* from) {
    for (int k = 0; k < 100; ++k) {
        Socket socket = listening.Accept(from);
        if (socket.valid()) {
            return socket;
        }
        WaitForSockets({listening.get()}, {}, 10);
    }
    return {};
}

// All bytes until the other side ends its sending.
std::vector<unsigned char> Everything(const Socket& socket, bool* ended) {
    std::vector<unsigned char> all;
    unsigned char part[5000];
    for (int idle = 0; idle < 200;) {
        const int count = socket.Receive(part, sizeof(part));
        if (count < 0) {
            *ended = true;
            break;
        }
        if (count == 0) {
            WaitForSockets({socket.get()}, {}, 10);
            ++idle;
        }
        all.insert(all.end(), part, part + count);
    }
    return all;
}

void Connections() {
    const Socket listening = Socket::Tcp();
    Tell("bind", listening.Bind({kThisComputer, 0}));
    Tell("listen", listening.Listen());
    const NetAddress here{kThisComputer, listening.Port()};
    Tell("a port", here.port != 0);
    Tell("the same port once more", Socket::Tcp().Bind(here));
    NetAddress from;
    Tell("nobody calls", listening.Accept(&from).valid());
    const Socket caller = ConnectTo(here, 1000);
    Tell("connected", caller.valid());
    const Socket answering = Answered(listening, &from);
    Tell("answered", answering.valid());
    Tell("the caller's address", from.ip == kThisComputer && from.port == caller.Port());
    char room[16] = {};
    Tell("nothing there", answering.Receive(room, sizeof(room)));
    Tell("wait for nothing", MillisecondsOf([&] { Tell("wait", WaitForSockets({answering.get()}, {}, 60)); }) >= 30);
    Tell("wait for room to send",
         MillisecondsOf([&] { Tell("wait", WaitForSockets({}, {caller.get()}, 5000)); }) < 1000);
    Tell("send", caller.Send("hello", 5));
    Tell("wait for bytes", MillisecondsOf([&] { Tell("wait", WaitForSockets({answering.get()}, {}, 5000)); }) < 1000);
    Tell("receive", answering.Receive(room, sizeof(room)));
    Tell("the bytes", std::string(room) == "hello");

    // More than fits: sending stops, goes on when the other side reads, and everything arrives.
    std::vector<unsigned char> many(20'000'000);
    for (std::size_t k = 0; k < many.size(); ++k) {
        many[k] = static_cast<unsigned char>(k * 7 + k / 251);
    }
    std::size_t sent = 0;
    int full = 0;
    std::vector<unsigned char> arrived;
    bool ended = false;
    std::thread reader;
    while (sent < many.size()) {
        const int count = caller.Send(many.data() + sent, many.size() - sent);
        if (count < 0) {
            break;
        }
        sent += static_cast<std::size_t>(count);
        if (count == 0) {
            ++full;
            if (!reader.joinable()) {
                reader = std::thread([&] { arrived = Everything(answering, &ended); });
            }
            WaitForSockets({}, {caller.get()}, 100);
        }
    }
    Tell("sending had to wait", full > 0);
    caller.EndSending();
    if (reader.joinable()) {
        reader.join();
    }
    Tell("the other side's end was seen", ended);
    Tell("everything arrived", arrived == many);
    Tell("the other direction still sends", answering.Send("bye", 3));
    WaitForSockets({caller.get()}, {}, 1000);
    Tell("and arrives", caller.Receive(room, sizeof(room)));
}

void LostOnes() {
    Socket listening = Socket::Tcp();
    listening.Bind({kThisComputer, 0});
    listening.Listen();
    const NetAddress here{kThisComputer, listening.Port()};
    NetAddress from;
    const Socket caller = ConnectTo(here, 1000);
    Socket answering = Answered(listening, &from);
    answering.Close();
    Tell("closed", answering.valid());
    WaitForSockets({caller.get()}, {}, 1000);
    char room[16];
    Tell("receive from a closed one", caller.Receive(room, sizeof(room)));
    int result = 0;
    for (int k = 0; k < 100 && result >= 0; ++k) {  // (the first ones are still taken)
        result = caller.Send("hello", 5);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    Tell("send to a closed one", result);
    listening.Close();
    Tell("nobody listens there", ConnectTo(here, 3000).valid());
    Tell("wait for no socket", WaitForSockets({}, {}, 0));
    Socket gone = Socket::Udp();
    const std::intptr_t number = gone.get();
    gone.Close();
    Tell("wait for a closed one", WaitForSockets({number}, {}, 0));
}

void Packets() {
    const Socket a = Socket::Udp();
    const Socket b = Socket::Udp();
    Tell("bind", a.Bind({kThisComputer, 0}) && b.Bind({kThisComputer, 0}));
    const NetAddress toA{kThisComputer, a.Port()};
    const NetAddress toB{kThisComputer, b.Port()};
    Tell("the same port once more", Socket::Udp().Bind(toA));
    char room[2000] = {};
    NetAddress from;
    Tell("no packet", b.ReceiveFrom(&from, room, sizeof(room)));
    Tell("nothing there", b.HasSomething(0));
    Tell("waited for nothing", MillisecondsOf([&] { b.HasSomething(200); }) >= 180);
    Tell("own address", b.Address().ip == kThisComputer && b.Address().port == b.Port());
    Tell("sent", a.SendTo(toB, "one", 3));
    Tell("something there", b.HasSomething(1000));
    a.SendTo(toB, "", 0);
    a.SendTo(toB, std::string(1400, 'x').data(), 1400);
    for (int k = 0; k < 3; ++k) {
        WaitForSockets({b.get()}, {}, 1000);
        Tell("packet", b.ReceiveFrom(&from, room, sizeof(room)));
        Tell("from", from.ip == toA.ip && from.port == toA.port);
    }
    // To a port nobody has: the answer to that is no error of the socket.
    std::uint16_t nobody = 0;
    {
        const Socket c = Socket::Udp();
        c.Bind({kThisComputer, 0});
        nobody = c.Port();
    }
    a.SendTo({kThisComputer, nobody}, "?", 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    b.SendTo(toA, "back", 4);
    WaitForSockets({a.get()}, {}, 1000);
    Tell("after nobody was there", a.ReceiveFrom(&from, room, sizeof(room)));
    Tell("no more", a.ReceiveFrom(&from, room, sizeof(room)));
}

void Addresses() {
    const Socket socket = Socket::Udp();
    socket.AllowBroadcast();
    const std::vector<std::uint32_t> all = BroadcastAddresses(socket);
    Tell("broadcast to all", !all.empty() && all.front() == 0xffffffff);
    Tell("no address of this computer alone",
         std::none_of(all.begin(), all.end(), [](std::uint32_t ip) { return NetAddress{ip, 0}.IsThisComputer(); }));
    const std::vector<std::uint32_t> written = AddressesOf("127.0.0.1");
    Tell("a written address", !written.empty() && written.front() == kThisComputer);
    const std::vector<std::uint32_t> named = AddressesOf("localhost");
    Tell("a name", !named.empty() && NetAddress{named.front(), 0}.IsThisComputer());
}

}  // namespace

int main(int count, char** arguments) {
    if (count < 2) {
        std::printf("portable_sockets_check FILE\n");
        return 2;
    }
    g_results.open(arguments[1], std::ios::binary);
    const Network network;
    Tell("started", network.started);
    Connections();
    LostOnes();
    Packets();
    Addresses();
    return 0;
}

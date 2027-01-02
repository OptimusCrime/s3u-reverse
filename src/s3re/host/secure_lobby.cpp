#include "host/secure_lobby.h"

#include "host/relay_settings.h"
#include "host/server_address.h"
#include "log.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <list>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>

namespace s3re::host {

namespace {

using Clock = std::chrono::steady_clock;
using platform::NetAddress;
using Bytes = std::vector<std::uint8_t>;

constexpr int kConnectTime = 5000;                       // milliseconds
constexpr int kPause = 50;                               // how soon a line sees what is new without its socket
constexpr std::chrono::milliseconds kGoodbyeTime{1000};  // for what is still to be sent at the end
constexpr std::size_t kLengthBytes = 2;
constexpr std::size_t kMostWaiting = 1 << 20;  // bytes; more to send is dropped, more to receive waits in the network

LobbySecurity g_security;

std::string TextOfAddress(const NetAddress& address) {
    const auto* const part = reinterpret_cast<const std::uint8_t*>(&address.ip);
    return std::to_string(part[0]) + "." + std::to_string(part[1]) + "." + std::to_string(part[2]) + "." +
           std::to_string(part[3]) + ":" + std::to_string(address.port);
}

}  // namespace

LobbySecurity TakeLobbyKeys(containers::Vector<std::string>* servers, bool cleartext) {
    LobbySecurity security;
    bool unchecked = false;
    for (std::string& server : *servers) {
        const std::size_t hash = server.find('#');
        if (hash == std::string::npos) {
            unchecked = true;
            continue;
        }
        const std::optional<ServerAddress> address = ServerAddressOf(server, kLobbyPort);
        if (address) {
            security.keys.push_back(*address->key);
            server = address->host + ":" + std::to_string(address->port);
        } else {
            S3RE_LOG("lobby: ERROR: \"%s\" is no address of a lobby server (%s): no lobby server is used",
                     server.c_str(), kServerAddressForm);
            security.refuse_all = true;
            server.resize(hash);
        }
    }
    if (unchecked && !security.keys.empty()) {
        S3RE_LOG("lobby: one of the addresses came without a fingerprint: that server needs one of the others' keys");
    }
    if (cleartext && !security.keys.empty()) {
        S3RE_LOG("lobby: ERROR: a fingerprint and S3RE_LOBBY_CLEARTEXT exclude each other: no lobby server is used");
        security.refuse_all = true;
    }
    security.cleartext = cleartext && !security.refuse_all;
    if (security.cleartext) {
        S3RE_LOG("lobby: WARNING: NOT ENCRYPTED (S3RE_LOBBY_CLEARTEXT), for the test server on this computer only");
    }
    return security;
}

void UseLobbySecurity(const LobbySecurity& security) { g_security = security; }
const LobbySecurity& LobbySecurityInUse() { return g_security; }

// What the game's calls and the lines have in common.
struct SecureLobby::Shared {
    struct Block {
        NetAddress from;
        Bytes bytes;
    };

    explicit Shared(LobbySecurity wanted) : security(std::move(wanted)) {}

    void Arrived(const NetAddress& from, Bytes bytes) {
        {
            const std::lock_guard lock(mutex);
            waiting += bytes.size();
            arrived.push_back({from, std::move(bytes)});
        }
        changed.notify_all();
    }
    bool Full() {
        const std::lock_guard lock(mutex);
        return waiting > kMostWaiting;
    }
    void Lost() {
        {
            const std::lock_guard lock(mutex);
            lost = true;
        }
        changed.notify_all();
    }

    const LobbySecurity security;
    std::mutex mutex;  // for the three below; held for a moment only
    std::condition_variable changed;
    std::deque<Block> arrived;
    std::size_t waiting = 0;  // bytes in `arrived`
    bool lost = false;        // to be told once, after the blocks

    std::mutex lines_mutex;
    std::list<Line> lines;
};

// The connection to one address, with a thread that connects, receives and sends what couldn't go at once.
class SecureLobby::Line {
public:
    Line(Shared* shared, const NetAddress& address) : address(address), shared_(shared) {
        thread_ = std::thread([this] { Run(); });
    }
    ~Line() {
        Stop();
        thread_.join();
    }
    Line(const Line&) = delete;
    Line& operator=(const Line&) = delete;

    void Send(const std::uint8_t* bytes, std::size_t size) {
        const std::lock_guard lock(mutex_);
        if (state_ == State::kFailed || unsent_.size() > kMostWaiting) {
            return;
        }
        unsent_.push_back(static_cast<std::uint8_t>(size));
        unsent_.push_back(static_cast<std::uint8_t>(size >> 8));
        unsent_.insert(unsent_.end(), bytes, bytes + size);
        if (state_ == State::kOpen) {
            SendUnsent();  // (if that fails, the thread finds out too)
        }
    }

    // Tells the thread to come to an end.
    void Stop() { stop_ = true; }

    // Ended by the server with a goodbye: whoever wants to send again needs a new one.
    bool Ended() const { return state_ == State::kEnded; }
    bool Failed() const { return state_ == State::kFailed; }

    const NetAddress address;

private:
    enum class State { kConnecting, kOpen, kEnded, kFailed };

    // (Both with the mutex.)
    bool SendUnsent() {
        std::size_t done = 0;
        int sent = 1;
        while (done < unsent_.size() && sent > 0) {
            sent = connection_.Send(unsent_.data() + done, unsent_.size() - done);
            done += static_cast<std::size_t>((std::max)(sent, 0));
        }
        unsent_.erase(unsent_.begin(), unsent_.begin() + static_cast<std::ptrdiff_t>(done));
        return sent >= 0;
    }
    // Takes what has arrived, unless the game leaves too much lying. False: the connection has ended, or is no good.
    bool ReceiveSome() {
        std::uint8_t buffer[0x4000];
        while (!shared_->Full()) {
            const int got = connection_.Receive(buffer, sizeof(buffer));
            if (got <= 0) {
                return got == 0;
            }
            received_.insert(received_.end(), buffer, buffer + got);
            std::size_t at = 0;
            while (received_.size() - at >= kLengthBytes) {
                const std::size_t size = received_[at] | received_[at + 1] << 8;
                if (size == 0) {
                    return false;  // (not allowed)
                }
                if (received_.size() - at - kLengthBytes < size) {
                    break;
                }
                const auto start = received_.begin() + static_cast<std::ptrdiff_t>(at + kLengthBytes);
                shared_->Arrived(address, Bytes(start, start + static_cast<std::ptrdiff_t>(size)));
                at += kLengthBytes + size;
            }
            received_.erase(received_.begin(), received_.begin() + static_cast<std::ptrdiff_t>(at));
        }
        return true;
    }

    bool Connect() {
        const std::string name = TextOfAddress(address);
        if (shared_->security.refuse_all) {
            S3RE_LOG("lobby: %s is not connected to: see the error about the addresses above", name.c_str());
            return false;
        }
        platform::SecureResult result = platform::ConnectSecurely(address, kConnectTime, std::nullopt, &stop_);
        if (!result.connection.valid()) {
            if (!stop_) {
                S3RE_LOG("lobby: no connection to %s: %s", name.c_str(), result.problem.c_str());
            }
            return false;
        }
        const std::vector<platform::KeyFingerprint>& keys = shared_->security.keys;
        if (keys.empty()) {
            S3RE_LOG(
                "lobby: WARNING: connected to %s, encrypted, but NOT CHECKED whether it is the right server: its "
                "address came without a fingerprint. The key it has shown: #%s",
                name.c_str(), platform::TextOf(result.server).c_str());
        } else if (std::ranges::find(keys, result.server) == keys.end()) {
            S3RE_LOG(
                "lobby: ERROR: %s is refused: its key is not the one the fingerprint in the address belongs to. "
                "Nothing was sent to it",
                name.c_str());
            return false;
        } else {
            S3RE_LOG("lobby: connected to %s, encrypted; its key is the one in the address", name.c_str());
        }
        const std::lock_guard lock(mutex_);
        connection_ = std::move(result.connection);
        state_ = State::kOpen;
        return true;
    }

    void Run() {
        if (!Connect()) {
            state_ = State::kFailed;
            // One server of several that isn't there is no harm, as with packets.
            if (!stop_ && NoneLeft()) {
                shared_->Lost();
            }
            return;
        }
        std::optional<Clock::time_point> end;  // once the game has closed its socket
        for (;;) {
            bool sending = false;
            {
                const std::lock_guard lock(mutex_);
                if (!ReceiveSome() || !SendUnsent()) {
                    const bool properly = connection_.EndedProperly();
                    state_ = properly ? State::kEnded : State::kFailed;
                    if (!properly && !stop_) {
                        S3RE_LOG("lobby: the connection to %s was cut off", TextOfAddress(address).c_str());
                        shared_->Lost();
                    }
                    connection_.Close();
                    return;
                }
                if (stop_ && !end) {
                    end = Clock::now() + kGoodbyeTime;
                }
                if (end && (unsent_.empty() || Clock::now() > *end)) {
                    connection_.EndSending();
                    connection_.Close();
                    return;
                }
                sending = !unsent_.empty();
            }
            // (The handle stays open: only this thread closes it.)
            const std::vector<std::intptr_t> handle{connection_.get()};
            const bool full = shared_->Full();
            if (full && !sending) {
                std::this_thread::sleep_for(std::chrono::milliseconds(kPause));
            } else {
                platform::WaitForSockets(full ? std::vector<std::intptr_t>{} : handle,
                                         sending ? handle : std::vector<std::intptr_t>{}, kPause);
            }
        }
    }

    bool NoneLeft() const {
        const std::lock_guard lock(shared_->lines_mutex);
        return std::ranges::all_of(shared_->lines, [](const Line& line) { return line.Failed() || line.Ended(); });
    }

    Shared* const shared_;
    std::atomic<bool> stop_ = false;
    std::atomic<State> state_ = State::kConnecting;
    std::mutex mutex_;  // for the three below
    platform::Connection connection_;
    Bytes unsent_;
    Bytes received_;
    std::thread thread_;
};

SecureLobby::SecureLobby(LobbySecurity security) : shared_(std::make_unique<Shared>(std::move(security))) {}

SecureLobby::~SecureLobby() {
    std::list<Line> lines;
    {
        const std::lock_guard lock(shared_->lines_mutex);
        lines.swap(shared_->lines);
    }
    for (Line& line : lines) {  // (all at once; then each is waited for)
        line.Stop();
    }
}

void SecureLobby::SendTo(const NetAddress& to, const void* bytes, std::size_t size) {
    if (size == 0 || size > 0xffff) {  // (an empty block would end the connection)
        return;
    }
    const std::lock_guard lock(shared_->lines_mutex);
    auto line = std::ranges::find_if(
        shared_->lines, [&to](const Line& each) { return each.address.ip == to.ip && each.address.port == to.port; });
    if (line != shared_->lines.end() && line->Ended()) {
        shared_->lines.erase(line);
        line = shared_->lines.end();
    }
    if (line == shared_->lines.end()) {
        line = shared_->lines.emplace(shared_->lines.end(), shared_.get(), to);
    }
    line->Send(static_cast<const std::uint8_t*>(bytes), size);
}

bool SecureLobby::HasSomething(int milliseconds) {
    std::unique_lock lock(shared_->mutex);
    const auto ready = [this] { return !shared_->arrived.empty() || shared_->lost; };
    if (milliseconds < 0) {
        shared_->changed.wait(lock, ready);
        return true;
    }
    return shared_->changed.wait_for(lock, std::chrono::milliseconds(milliseconds), ready);
}

int SecureLobby::ReceiveFrom(NetAddress* from, void* bytes, std::size_t size) {
    const std::lock_guard lock(shared_->mutex);
    if (shared_->arrived.empty()) {
        return std::exchange(shared_->lost, false) ? -1 : 0;
    }
    const Shared::Block block = std::move(shared_->arrived.front());
    shared_->arrived.pop_front();
    shared_->waiting -= block.bytes.size();
    *from = block.from;
    const std::size_t part = (std::min)(size, block.bytes.size());
    std::memcpy(bytes, block.bytes.data(), part);
    return static_cast<int>(part);
}

}  // namespace s3re::host

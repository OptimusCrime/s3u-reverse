// Our own DirectPlay, for the 64-bit build (64-bit Windows has none) and
// other systems: what the game uses of IDirectPlay4A and
// IDirectPlayLobby3A (game/framework/direct_play.h), over TCP/IP.
//
// Here are the game's calls: lists of sessions and players, the players' message queues, results. What
// goes over the network is a Transport's affair (play_transport.h), one of two:
//   - our own connections (own_transport.cpp), also through a relay: the usual one;
//   - the packets of Windows' DirectPlay (directplay_transport.cpp), S3RE_NETWORK_PROTOCOL=directplay, for games
//     with the original.
// All computers of a session must use the same. The transport's thread receives, answers and searches;
// the game's threads only take messages out of the queues.
//
// The results and system messages follow Windows' DirectPlay; the test
// OwnDirectPlay_MatchesWindows runs both through the same script.
//
// S3RE_NETWORK_LOOPBACK=1 keeps everything on this computer (127.0.0.1), for
// the checks that run several games here.

#include "host/direct_play.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "game/framework/direct_play.h"
#include "game/framework/guid.h"
#include "game/framework/running_session.h"
#include "game/tables.h"
#include "host/play_transport.h"
#include "log.h"
#include "platform/sockets.h"
#include "system/environment_variables.h"

namespace s3re::host {

namespace {

using game::framework::CGameNetSession;
using game::framework::DirectPlay4;
using game::framework::DirectPlayLobby3;
using game::framework::IUnknownVirtuals;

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
constexpr std::uint32_t kGuaranteed = 1;      // DPSEND_GUARANTEED
constexpr std::uint32_t kGuaranteedData = 2;  // DPSET_GUARANTEED
// DPRECEIVE_*.
constexpr std::uint32_t kReceiveToPlayer = 0x2;
constexpr std::uint32_t kReceiveFromPlayer = 0x4;
constexpr std::uint32_t kReceivePeek = 0x8;
using ListSessions = std::int32_t (*)(const SessionDescription* session, std::uint32_t* timeout, std::uint32_t flags,
                                      void* context);
using ListPlayers = std::int32_t (*)(std::uint32_t id, std::uint32_t type, const DirectPlayName* name,
                                     std::uint32_t flags, void* context);
using ListConnections = std::int32_t (*)(const Guid* provider, const void* connection, std::uint32_t size,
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

constexpr std::uint32_t kMaxPlayers = 256;
constexpr std::uint32_t kMaxMessage = 1u << 19;
constexpr milliseconds kSessionLifetime{5000};  // a session not heard of for this long is gone
constexpr milliseconds kSyncSearchTime{1500};   // a search the caller waits for

// Fills a buffer with a struct and, behind it, what its pointers point to.
class Packer {
public:
    explicit Packer(void* buffer) : buffer_(static_cast<std::uint8_t*>(buffer)) {}
    // The first pass (no buffer) only counts.
    void Reserve(std::size_t bytes) { used_ += bytes; }
    const void* Add(const void* data, std::size_t size) {
        if (size == 0) {
            return nullptr;
        }
        std::uint8_t* const at = buffer_ != nullptr ? buffer_ + used_ : nullptr;
        if (at != nullptr) {
            std::memcpy(at, data, size);
        }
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
    if (out != nullptr) {
        *out = desc;
    }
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
        if (buffer != nullptr) {
            std::memcpy(buffer, &made, sizeof(made));
        }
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
        : transport_(options.directplay_packets ? NewDirectPlayTransport(&play_, options)
                                                : NewOwnTransport(&play_, options)) {}

    std::int32_t QueryInterface(const void* id, void** object) override {
        if (std::memcmp(id, game::g_iidDirectPlay4A.get(), sizeof(Guid)) != 0) {
            *object = nullptr;
            return kNoInterface;
        }
        AddRef();
        *object = this;
        return kOk;
    }
    std::uint32_t AddRef() override { return ++references_; }
    std::uint32_t Release() override {
        const std::uint32_t left = --references_;
        if (left == 0) {
            delete this;
        }
        return left;
    }

    std::int32_t EnumConnections(const Guid* application, std::uintptr_t callback, CGameNetSession* context,
                                 std::uint32_t flags) override;
    std::int32_t InitializeConnection(const void* connection, std::uint32_t flags) override;
    std::int32_t GetCaps(void* caps, std::uint32_t flags) override;
    std::int32_t EnumSessions(const SessionDescription* description, std::uint32_t timeout, std::uintptr_t callback,
                              void* context, std::uint32_t flags) override;
    std::int32_t Open(SessionDescription* description, std::uint32_t flags) override;
    std::int32_t Close() override;
    std::int32_t GetSessionDesc(SessionDescription* description, std::uint32_t* size) override;
    std::int32_t SetSessionDesc(const SessionDescription* description, std::uint32_t flags) override;
    std::int32_t EnumPlayers(const Guid* instance, std::uintptr_t callback, CGameNetSession* context,
                             std::uint32_t flags) override;
    std::int32_t CreatePlayer(std::uint32_t* id, const DirectPlayName* name, void* event, const void* data,
                              std::uint32_t size, std::uint32_t flags) override;
    std::int32_t DestroyPlayer(std::uint32_t id) override;
    std::int32_t GetPlayerData(std::uint32_t player, void* data, std::uint32_t* size, std::uint32_t flags) override;
    std::int32_t SetPlayerData(std::uint32_t player, const void* data, std::uint32_t size,
                               std::uint32_t flags) override;
    std::int32_t GetMessageCount(std::uint32_t player, std::uint32_t* count) override;
    std::int32_t Receive(std::uint32_t* from, std::uint32_t* to, std::uint32_t flags, void* data,
                         std::uint32_t* size) override;
    std::int32_t Send(std::uint32_t from, std::uint32_t to, std::uint32_t flags, const void* data,
                      std::uint32_t size) override;

    // Not used by the game.
    std::int32_t AddPlayerToGroup() override { return kUnsupported; }
    std::int32_t CreateGroup() override { return kUnsupported; }
    std::int32_t DeletePlayerFromGroup() override { return kUnsupported; }
    std::int32_t DestroyGroup() override { return kUnsupported; }
    std::int32_t EnumGroupPlayers() override { return kUnsupported; }
    std::int32_t EnumGroups() override { return kUnsupported; }
    std::int32_t GetGroupData() override { return kUnsupported; }
    std::int32_t GetGroupName() override { return kUnsupported; }
    std::int32_t GetPlayerAddress() override { return kUnsupported; }
    std::int32_t GetPlayerCaps() override { return kUnsupported; }
    std::int32_t GetPlayerName() override { return kUnsupported; }
    std::int32_t Initialize() override { return kUnsupported; }
    std::int32_t SetGroupData() override { return kUnsupported; }
    std::int32_t SetGroupName() override { return kUnsupported; }
    std::int32_t SetPlayerName() override { return kUnsupported; }
    std::int32_t AddGroupToGroup() override { return kUnsupported; }
    std::int32_t CreateGroupInGroup() override { return kUnsupported; }
    std::int32_t DeleteGroupFromGroup() override { return kUnsupported; }
    std::int32_t EnumGroupsInGroup() override { return kUnsupported; }
    std::int32_t GetGroupConnectionSettings() override { return kUnsupported; }

private:
    virtual ~OwnDirectPlay() {
        Close();
        transport_->Stop();
    }

    // Waits for a search's answers; `instance`: until this session was found.
    void SearchAndWait(std::unique_lock<std::mutex>* lock, const Guid* instance);
    std::int32_t Join(std::unique_lock<std::mutex>* lock, const Session& wanted);

    std::atomic<std::uint32_t> references_{1};
    platform::Network network_;
    PlaySession play_;
    std::unique_ptr<Transport> transport_;

    // (All below with play_.mutex held.)
    bool connected_ = false;       // InitializeConnection
    std::vector<Session> listed_;  // the last list of sessions
    // The names its descriptions point to. The game's dialog keeps a description while its other thread
    // already asks for the next list, so a name stays as long as this object.
    std::set<std::string> listed_names_;
};

// --- Connections -----------------------------------------------------------

std::int32_t OwnDirectPlay::EnumConnections(const Guid* /*application*/, std::uintptr_t callback,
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

std::int32_t OwnDirectPlay::InitializeConnection(const void* connection, std::uint32_t /*flags*/) {
    if (connection == nullptr) {
        return kInvalidParams;
    }
    if (!network_.started) {
        return kUnavailable;
    }
    const std::lock_guard lock(play_.mutex);
    if (connected_) {
        return kAlreadyInitialized;
    }
    const auto* at = static_cast<const std::uint8_t*>(connection);
    AddressChunk chunk;
    std::memcpy(&chunk, at, sizeof(chunk));
    if (!(chunk.type == kTotalSizeChunk) || chunk.size != sizeof(std::uint32_t)) {
        return kInvalidParams;
    }
    std::uint32_t total = 0;
    std::memcpy(&total, at + sizeof(chunk), sizeof(total));
    const std::uint8_t* const end = at + total;
    at += sizeof(chunk) + sizeof(total);
    bool tcp = false;
    while (static_cast<std::size_t>(end - at) >= sizeof(chunk)) {
        std::memcpy(&chunk, at, sizeof(chunk));
        at += sizeof(chunk);
        if (chunk.size > static_cast<std::size_t>(end - at)) {
            return kInvalidParams;
        }
        if (chunk.type == GuidOf(game::g_dpaidServiceProvider.get()) && chunk.size == sizeof(Guid)) {
            const Guid provider = GuidOf(game::g_dpspGuidTcpip.get());
            tcp = std::memcmp(at, &provider, sizeof(provider)) == 0;
        } else if (chunk.type == GuidOf(game::g_dpaidINet.get())) {
            const auto* const text = reinterpret_cast<const char*>(at);
            play_.search_host.assign(text, strnlen(text, chunk.size));
        }
        at += chunk.size;
    }
    if (!tcp) {
        return kUnavailable;
    }
    connected_ = true;
    return kOk;
}

std::int32_t OwnDirectPlay::GetCaps(void* caps, std::uint32_t /*flags*/) {
    const std::lock_guard lock(play_.mutex);
    if (!connected_) {
        return kUninitialized;
    }
    constexpr std::uint32_t kIsHost = 0x2;
    constexpr std::uint32_t kGuaranteedOptimized = 0x8;
    constexpr std::uint32_t kKeepAlive = 0x20;
    constexpr std::uint32_t kGuaranteedSupported = 0x40;
    Capabilities out{};
    out.size = sizeof(out);
    out.flags = kGuaranteedOptimized | kKeepAlive | kGuaranteedSupported | (transport_->IsHost() ? kIsHost : 0);
    out.max_buffer_size = kMaxMessage;
    out.max_players = kMaxPlayers;
    out.max_local_players = kMaxPlayers;
    out.latency = 1;
    out.timeout = 5000;
    std::memcpy(caps, &out, sizeof(out));
    return kOk;
}

// --- Searching for sessions ------------------------------------------------

void OwnDirectPlay::SearchAndWait(std::unique_lock<std::mutex>* lock, const Guid* instance) {
    const auto isKnown = [this, instance] { return instance != nullptr && play_.FindFound(*instance) != nullptr; };
    const bool wasSearching = std::exchange(play_.searching, true);
    transport_->Start();
    transport_->SearchNow(lock);
    play_.changed.wait_for(*lock, kSyncSearchTime, isKnown);
    play_.searching = wasSearching;
}

std::int32_t OwnDirectPlay::EnumSessions(const SessionDescription* description, std::uint32_t /*timeout*/,
                                         std::uintptr_t callback, void* context, std::uint32_t flags) {
    if (description == nullptr) {
        return kInvalidParams;
    }
    std::vector<Session> listed;
    {
        std::unique_lock lock(play_.mutex);
        if (!connected_) {
            return kUninitialized;
        }
        if ((flags & kListStopAsync) != 0) {
            if (!play_.searching) {
                return kGeneric;
            }
            play_.searching = false;
            play_.found.clear();
            return kOk;
        }
        // A search that goes on keeps the settings it was started with until it
        // is stopped, as Windows' does: the game's later calls only ask what was
        // found so far.
        if (!play_.searching) {
            play_.search_application = description->application;
            play_.search_password = description->password != nullptr ? description->password : "";
            play_.search_flags = flags;
            ++play_.search_number;
            play_.found.clear();
            if ((flags & kListAsync) == 0) {
                SearchAndWait(&lock, nullptr);
            } else {
                play_.searching = true;
                transport_->SearchSoon();
                transport_->Start();
            }
        }
        const auto now = Clock::now();
        std::erase_if(play_.found, [now](const Found& found) { return now - found.seen > kSessionLifetime; });
        for (const Found& found : play_.found) {
            const bool hidden = !found.password_matches && (found.session.desc.flags & kSessionPasswordRequired) != 0 &&
                                (play_.search_flags & kListPasswordRequired) == 0;
            if (hidden || ((play_.search_flags & kListAll) == 0 && !found.session.Joinable())) {
                continue;
            }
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
        if (call(&session.desc, &timeout, 0, context) == 0) {
            return kOk;
        }
    }
    call(nullptr, &timeout, kListTimedOut, context);
    return kOk;
}

// --- Opening and closing ---------------------------------------------------

std::int32_t OwnDirectPlay::Open(SessionDescription* description, std::uint32_t flags) {
    if (description == nullptr) {
        return kInvalidParams;
    }
    std::unique_lock lock(play_.mutex);
    if (!connected_) {
        return kUninitialized;
    }
    if (play_.open) {
        return kAlreadyInitialized;
    }
    const Session wanted = Session::From(*description);
    if ((flags & kOpenJoin) != 0) {
        return Join(&lock, wanted);
    }
    if ((flags & kOpenCreate) == 0) {
        return kInvalidParams;
    }
    return transport_->Host(&lock, wanted);
}

std::int32_t OwnDirectPlay::Join(std::unique_lock<std::mutex>* lock, const Session& wanted) {
    if (play_.FindFound(wanted.desc.instance) == nullptr) {
        play_.search_application = wanted.desc.application;
        play_.search_password = wanted.password;
        ++play_.search_number;
        SearchAndWait(lock, &wanted.desc.instance);
    }
    const Found* const known = play_.FindFound(wanted.desc.instance);
    if (known == nullptr) {
        return kNoSessions;
    }
    const Found found = *known;
    const std::int32_t result = transport_->Join(lock, wanted, found);
    if (result != kNoNewPlayers) {
        play_.searching = false;  // (else it goes on)
    }
    if (result != kOk) {
        S3RE_LOG("network: joining failed (0x%08x)", static_cast<unsigned>(result));
    }
    return result;
}

std::int32_t OwnDirectPlay::Close() {
    std::unique_lock lock(play_.mutex);
    play_.searching = false;
    if (!play_.open) {
        return kNoSessions;
    }
    while (!play_.locals.empty()) {
        const std::uint32_t id = play_.locals.front().id;
        if (play_.players.erase(id) != 0) {
            transport_->PlayerDestroyed(id);
        }
        play_.locals.pop_front();
    }
    transport_->Leave(&lock);
    S3RE_LOG("network: session closed");
    return kOk;
}

// --- The session's description ---------------------------------------------

std::int32_t OwnDirectPlay::GetSessionDesc(SessionDescription* description, std::uint32_t* size) {
    if (size == nullptr) {
        return kInvalidParams;
    }
    const std::lock_guard lock(play_.mutex);
    if (!play_.open) {
        return kNoSessions;
    }
    play_.session.desc.current_players = static_cast<std::uint32_t>(play_.players.size());
    Packer count(nullptr);
    count.Reserve(sizeof(SessionDescription));
    const std::uint32_t needed = PackSession(play_.session, nullptr, &count);
    if (description == nullptr || *size < needed) {
        *size = needed;
        return kBufferTooSmall;
    }
    Packer packer(description);
    packer.Reserve(sizeof(SessionDescription));
    PackSession(play_.session, description, &packer);
    *size = needed;
    return kOk;
}

std::int32_t OwnDirectPlay::SetSessionDesc(const SessionDescription* description, std::uint32_t /*flags*/) {
    if (description == nullptr) {
        return kInvalidParams;
    }
    const std::lock_guard lock(play_.mutex);
    if (!play_.open) {
        return kNoSessions;
    }
    if (!transport_->IsHost()) {
        return kAccessDenied;
    }
    if (description->max_players != 0 && description->max_players < play_.players.size()) {
        return kInvalidParams;
    }
    Session changed = Session::From(*description);
    changed.desc.instance = play_.session.desc.instance;
    changed.desc.application = play_.session.desc.application;
    changed.desc.current_players = static_cast<std::uint32_t>(play_.players.size());
    play_.ChangeSession(std::move(changed));
    transport_->SessionChanged();
    return kOk;
}

// --- Players ---------------------------------------------------------------

std::int32_t OwnDirectPlay::EnumPlayers(const Guid* instance, std::uintptr_t callback, CGameNetSession* context,
                                        std::uint32_t flags) {
    std::vector<Player> players;
    {
        std::unique_lock lock(play_.mutex);
        if (!connected_) {
            return kUninitialized;
        }
        if ((flags & kPlayersOfSession) != 0) {
            if (instance == nullptr) {
                return kInvalidParams;
            }
            if (play_.FindFound(*instance) == nullptr) {
                SearchAndWait(&lock, instance);
            }
            if (play_.FindFound(*instance) == nullptr) {
                return kNoSessions;
            }
            transport_->AskForPlayers(&lock, *instance);
            if (const Found* const found = play_.FindFound(*instance)) {
                players = found->players;
            }
        } else {
            if (!play_.open) {
                return kNoSessions;
            }
            for (const auto& [id, player] : play_.players) {
                players.push_back(player);
            }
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

std::int32_t OwnDirectPlay::CreatePlayer(std::uint32_t* id, const DirectPlayName* name, void* event, const void* data,
                                         std::uint32_t size, std::uint32_t flags) {
    if (id == nullptr) {
        return kInvalidParams;
    }
    std::unique_lock lock(play_.mutex);
    if (!play_.open) {
        return kInvalidParams;
    }
    if ((play_.session.desc.flags & kSessionNewPlayersDisabled) != 0 ||
        (play_.session.desc.max_players != 0 && play_.players.size() >= play_.session.desc.max_players)) {
        return kCantCreatePlayer;
    }
    Player player;
    const std::int32_t result = transport_->NewPlayerId(&lock, &player.id);
    if (result != kOk) {
        return result;
    }
    if (!play_.open) {
        return kNoConnection;  // (it ended while we waited)
    }
    player.flags = flags;
    if (name != nullptr) {
        player.short_name = name->shortName != nullptr ? name->shortName : "";
        player.long_name = name->longName != nullptr ? name->longName : "";
    }
    if (data != nullptr) {
        const auto* const first = static_cast<const std::uint8_t*>(data);
        player.data.assign(first, first + size);
    }
    play_.AddPlayer(player, true);
    LocalPlayer local;
    local.id = player.id;
    local.event = event;
    play_.locals.push_back(std::move(local));
    transport_->PlayerCreated(player);
    *id = player.id;
    return kOk;
}

std::int32_t OwnDirectPlay::DestroyPlayer(std::uint32_t id) {
    const std::lock_guard lock(play_.mutex);
    if (!play_.open || play_.players.count(id) == 0) {
        return kInvalidPlayer;
    }
    if (play_.FindLocal(id) == nullptr && !transport_->IsHost()) {
        return kAccessDenied;
    }
    transport_->PlayerDestroyed(id);
    play_.RemovePlayer(id);
    return kOk;
}

std::int32_t OwnDirectPlay::GetPlayerData(std::uint32_t player, void* data, std::uint32_t* size, std::uint32_t flags) {
    if (size == nullptr) {
        return kInvalidParams;
    }
    const std::lock_guard lock(play_.mutex);
    const auto known = play_.players.find(player);
    if (known == play_.players.end()) {
        return kInvalidPlayer;
    }
    const LocalPlayer* const local = play_.FindLocal(player);
    static const std::vector<std::uint8_t> kNothing;
    const std::vector<std::uint8_t>& bytes = (flags & kLocalData) == 0 ? known->second.data
                                             : local != nullptr        ? local->local_data
                                                                       : kNothing;
    const std::uint32_t room = std::exchange(*size, static_cast<std::uint32_t>(bytes.size()));
    if (data == nullptr || room < bytes.size()) {
        return kBufferTooSmall;
    }
    if (!bytes.empty()) {
        std::memcpy(data, bytes.data(), bytes.size());
    }
    return kOk;
}

std::int32_t OwnDirectPlay::SetPlayerData(std::uint32_t player, const void* data, std::uint32_t size,
                                          std::uint32_t flags) {
    const std::lock_guard lock(play_.mutex);
    const auto known = play_.players.find(player);
    LocalPlayer* const local = play_.FindLocal(player);
    if (known == play_.players.end()) {
        return kInvalidPlayer;
    }
    if (local == nullptr) {
        return kAccessDenied;
    }
    const auto* const first = static_cast<const std::uint8_t*>(data);
    std::vector<std::uint8_t> bytes(first, first + size);
    if ((flags & kLocalData) != 0) {
        local->local_data = std::move(bytes);
        return kOk;
    }
    play_.SetPlayerData(player, std::move(bytes));  // (the player itself gets the message too)
    transport_->PlayerDataSet(known->second, (flags & kGuaranteedData) != 0);
    return kOk;
}

// --- Messages --------------------------------------------------------------

std::int32_t OwnDirectPlay::GetMessageCount(std::uint32_t player, std::uint32_t* count) {
    if (count == nullptr) {
        return kInvalidParams;
    }
    const std::lock_guard lock(play_.mutex);
    *count = 0;
    if (player != 0 && play_.FindLocal(player) == nullptr && play_.players.count(player) == 0) {
        return kInvalidPlayer;
    }
    for (const LocalPlayer& local : play_.locals) {
        if (player == 0 || local.id == player) {
            *count += static_cast<std::uint32_t>(local.queue.size());
        }
    }
    return kOk;
}

std::int32_t OwnDirectPlay::Receive(std::uint32_t* from, std::uint32_t* to, std::uint32_t flags, void* data,
                                    std::uint32_t* size) {
    if (from == nullptr || to == nullptr || size == nullptr) {
        return kInvalidParams;
    }
    const std::lock_guard lock(play_.mutex);
    if ((flags & kReceiveToPlayer) != 0 && play_.FindLocal(*to) == nullptr && play_.players.count(*to) == 0) {
        return kInvalidPlayer;
    }
    for (LocalPlayer& local : play_.locals) {
        if ((flags & kReceiveToPlayer) != 0 && local.id != *to) {
            continue;
        }
        const auto message = std::find_if(local.queue.begin(), local.queue.end(), [&](const Message& waiting) {
            return (flags & kReceiveFromPlayer) == 0 || waiting.from == *from;
        });
        if (message == local.queue.end()) {
            continue;
        }
        *from = message->from;
        *to = local.id;
        const std::uint32_t needed = PackMessage(*message, nullptr);
        const std::uint32_t room = std::exchange(*size, needed);
        if (data == nullptr || room < needed) {
            return kBufferTooSmall;
        }
        PackMessage(*message, data);
        if ((flags & kReceivePeek) == 0) {
            local.queue.erase(message);
        }
        return kOk;
    }
    return kNoMessages;
}

std::int32_t OwnDirectPlay::Send(std::uint32_t from, std::uint32_t to, std::uint32_t flags, const void* data,
                                 std::uint32_t size) {
    if (data == nullptr || size == 0) {
        return kInvalidParams;
    }
    const std::lock_guard lock(play_.mutex);
    if (play_.players.count(from) == 0) {
        return kInvalidPlayer;
    }
    if (play_.FindLocal(from) == nullptr) {
        return kAccessDenied;
    }
    if (to != kAllPlayers && play_.players.count(to) == 0) {
        return kInvalidParams;
    }
    if (to == from) {
        return kOk;  // (Windows' DirectPlay does not deliver it either.)
    }
    const auto* const first = static_cast<const std::uint8_t*>(data);
    Message message;
    message.from = from;
    message.data.assign(first, first + size);
    const bool guaranteed = (flags & kGuaranteed) != 0;
    if (to == kAllPlayers) {
        play_.Notify(message, from);
        transport_->Send(from, to, guaranteed, data, size);
    } else if (LocalPlayer* const local = play_.FindLocal(to)) {
        play_.Queue(local, message);
    } else {
        transport_->Send(from, to, guaranteed, data, size);
    }
    return kOk;
}

// ---------------------------------------------------------------------------
// IDirectPlayLobby3A: only makes addresses. (No program starts ours as a
// DirectPlay lobby would.)
// ---------------------------------------------------------------------------

class OwnDirectPlayLobby final : public DirectPlayLobby3 {
public:
    std::int32_t QueryInterface(const void* /*id*/, void** object) override {
        *object = nullptr;
        return kNoInterface;
    }
    std::uint32_t AddRef() override { return ++references_; }
    std::uint32_t Release() override {
        const std::uint32_t left = --references_;
        if (left == 0) {
            delete this;
        }
        return left;
    }
    std::int32_t Connect(std::uint32_t, IUnknownVirtuals**, void*) override { return kNotLobbied; }
    std::int32_t GetConnectionSettings(std::uint32_t, void*, std::uint32_t*) override { return kNotLobbied; }
    std::int32_t SetConnectionSettings(std::uint32_t, std::uint32_t, const void*) override { return kNotLobbied; }
    std::int32_t CreateCompoundAddress(const void* elements, std::uint32_t count, void* address,
                                       std::uint32_t* size) override {
        const std::vector<std::uint8_t> made = MakeAddress(static_cast<const AddressElement*>(elements), count);
        const std::uint32_t room = std::exchange(*size, static_cast<std::uint32_t>(made.size()));
        if (address == nullptr || room < made.size()) {
            return kBufferTooSmall;
        }
        std::memcpy(address, made.data(), made.size());
        return kOk;
    }

    // Not used by the game.
    std::int32_t CreateAddress() override { return kUnsupported; }
    std::int32_t EnumAddress() override { return kUnsupported; }
    std::int32_t EnumAddressTypes() override { return kUnsupported; }
    std::int32_t EnumLocalApplications() override { return kUnsupported; }
    std::int32_t ReceiveLobbyMessage() override { return kUnsupported; }
    std::int32_t RunApplication() override { return kUnsupported; }
    std::int32_t SendLobbyMessage() override { return kUnsupported; }
    std::int32_t SetLobbyMessageEvent() override { return kUnsupported; }

private:
    virtual ~OwnDirectPlayLobby() = default;
    std::atomic<std::uint32_t> references_{1};
};

}  // namespace

DirectPlay4* CreateOwnDirectPlay(const NetworkOptions& options) { return new OwnDirectPlay(options); }

DirectPlayLobby3* CreateOwnDirectPlayLobby() { return new OwnDirectPlayLobby(); }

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
        *object = CreateOwnDirectPlay({.loopback_only = IsSet("S3RE_NETWORK_LOOPBACK"),
                                       .relay = Option("S3RE_NETWORK_RELAY"),
                                       .relay_key = Option("S3RE_NETWORK_RELAY_KEY"),
                                       .directplay_packets = Option("S3RE_NETWORK_PROTOCOL") == "directplay",
                                       .lose_percent = std::atoi(Option("S3RE_NETWORK_LOSS").c_str())});
        return true;
    }
    if (std::memcmp(classId, game::g_clsidDirectPlayLobby.get(), sizeof(Guid)) == 0) {
        *object = CreateOwnDirectPlayLobby();
        return true;
    }
    return false;
}

}  // namespace s3re::host

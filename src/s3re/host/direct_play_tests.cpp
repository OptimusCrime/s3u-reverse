// Tests of our own DirectPlay (host/direct_play.cpp): the same script, with
// three objects on this computer (127.0.0.1), through Windows' DirectPlay and
// through ours. Every result, every session and player listed and every
// message received becomes a line of text; the two texts must be equal.
//
// Windows' DirectPlay is an optional feature: without it only ours runs.

#include "host/direct_play.h"

#include <objbase.h>
#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <map>
#include <string>
#include <thread>
#include <vector>

#include "game/framework/direct_play.h"
#include "game/framework/guid.h"
#include "game/framework/running_session.h"
#include "game/globals.h"
#include "game/tables.h"
#include "log.h"
#include "system/environment_variables.h"
#include "test/difftest.h"

#if S3RE_WITH_TESTS

namespace s3re::host {

namespace {

using game::framework::DirectPlay4;
using game::framework::DirectPlayLobby3;
using game::framework::DirectPlayName;
using game::framework::Guid;
using game::framework::SessionDescription;

// DPSYS_*.
constexpr std::uint32_t kCreated = 3;
constexpr std::uint32_t kDestroyed = 5;
constexpr std::uint32_t kPlayerData = 0x102;
constexpr std::uint32_t kSessionDescription = 0x104;

constexpr Guid kTestApplication = {{0x5e77e125, 0x4d3a7e57, 0x9c1fa2b4, 0x31415926}};

std::string Text(const char* format, ...) {
    char buffer[512];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(buffer, sizeof(buffer), format, arguments);
    va_end(arguments);
    return buffer;
}
const char* OrNull(const char* text) { return text != nullptr ? text : "(null)"; }

struct Implementation {
    const char* name;
    DirectPlay4* (*play)();
    DirectPlayLobby3* (*lobby)();
};

template <typename Interface>
Interface* CreateFromWindows(const void* clsid, const void* iid) {
    void* made = nullptr;
    const HRESULT hr = CoCreateInstance(*static_cast<const GUID*>(clsid), nullptr, CLSCTX_ALL,
                                        *static_cast<const GUID*>(iid), &made);
    return hr >= 0 ? static_cast<Interface*>(made) : nullptr;
}
const Implementation kWindows = {
    "Windows",
    [] { return CreateFromWindows<DirectPlay4>(game::g_clsidDirectPlay.get(), game::g_iidDirectPlay4A.get()); },
    [] {
        return CreateFromWindows<DirectPlayLobby3>(game::g_clsidDirectPlayLobby.get(),
                                                   game::g_iidDirectPlayLobby3A.get());
    }};
const Implementation kOurs = {"ours", [] { return CreateOwnDirectPlay({.loopback_only = true}); },
                              [] { return CreateOwnDirectPlayLobby(); }};

// (Its ports on all addresses, as in a game: Windows would take a port again that is taken for 127.0.0.1 only, and
// then packets go to one of the two.)
const Implementation kPackets = {
    "ours with DirectPlay's packets",
    [] { return CreateOwnDirectPlay({.directplay_packets = true}); },
    [] { return CreateOwnDirectPlayLobby(); }};

// One computer of the script: its object, its player and the message event.
struct Side {
    const char* name;
    const Implementation* implementation;
    DirectPlay4* play = nullptr;
    std::uint32_t player = 0;
    HANDLE event = nullptr;
};

class Script {
public:
    explicit Script(const Implementation& all) : Script(all, all, all) {}
    // A opens the sessions, B and C join.
    Script(const Implementation& a, const Implementation& b, const Implementation& c) : a_(a), b_(b), c_(c) {}
    std::vector<std::string> Run(bool with_passwords = true);
    std::vector<std::string> RunPasswords();
    std::vector<std::string> RunHostLeaves();

private:
    void Passwords(Side* a, Side* b, Side* c);
    void Line(const std::string& text) { lines_.push_back(text); }
    void Result(const char* step, std::int32_t hr) { Line(Text("%s: %08x", step, static_cast<unsigned>(hr))); }
    std::string PlayerName(std::uint32_t id) const {
        const auto known = names_.find(id);
        return known != names_.end() ? known->second : Text("player %u", id == 0 ? 0 : 999);
    }

    std::vector<std::uint8_t> TcpAddress(const Implementation& implementation, const char* host);
    void Create(Side* side, const char* host);
    void CreatePlayer(Side* side, const char* step, const char* shortName, const char* longName);
    void Messages(Side* side, const char* step, std::size_t expected);
    void ListSessions(const Side& side, const char* step, const char* password, std::uint32_t flags, bool wait,
                      bool restart = true);
    void ListPlayers(const Side& side, const char* step, const Guid* instance, std::uint32_t flags);
    void ShowSession(const Side& side, const char* step);
    std::int32_t SetFlags(const Side& side, std::uint32_t flags);
    void OpenHost(Side* side, const char* step, const char* password, std::uint32_t flags);
    std::int32_t Join(const Side& side, const char* password);
    void Finish(Side* side);
    std::string Describe(const std::uint8_t* data, std::uint32_t size) const;

    const Implementation& a_;
    const Implementation& b_;
    const Implementation& c_;
    std::vector<std::string> lines_;
    std::map<std::uint32_t, std::string> names_;
    Guid instance_{};
};

std::vector<std::uint8_t> Script::TcpAddress(const Implementation& implementation, const char* host) {
    struct Element {
        Guid type;
        std::uint32_t size;
        const void* data;
    } elements[2];
    std::memcpy(&elements[0].type, game::g_dpaidServiceProvider.get(), sizeof(Guid));
    elements[0].size = sizeof(Guid);
    elements[0].data = game::g_dpspGuidTcpip.get();
    std::memcpy(&elements[1].type, game::g_dpaidINet.get(), sizeof(Guid));
    elements[1].size = static_cast<std::uint32_t>(std::strlen(host) + 1);
    elements[1].data = host;
    DirectPlayLobby3* const lobby = implementation.lobby();
    std::uint32_t size = 4;
    std::uint8_t tooShort[4];
    Result("address, small buffer", lobby->CreateCompoundAddress(elements, 2, tooShort, &size));
    std::vector<std::uint8_t> address(size);
    Result("address", lobby->CreateCompoundAddress(elements, 2, address.data(), &size));
    std::string bytes;
    for (const std::uint8_t byte : address) bytes += Text("%02x", byte);
    Line("address bytes " + bytes);
    std::uint32_t settingsSize = 0;
    Result("lobby settings", lobby->GetConnectionSettings(0, nullptr, &settingsSize));
    lobby->Release();
    return address;
}

void Script::Create(Side* side, const char* host) {
    side->play = side->implementation->play();
    side->event = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    std::uint8_t caps[40] = {40};
    Result("caps, no connection", side->play->GetCaps(caps, 0));
    Result("connection", side->play->InitializeConnection(TcpAddress(*side->implementation, host).data(), 0));
    std::uint32_t count = 0;
    Result("count, no session", side->play->GetMessageCount(0, &count));
    std::uint32_t size = 0;
    Result("description, no session", side->play->GetSessionDesc(nullptr, &size));
}

void Script::CreatePlayer(Side* side, const char* step, const char* shortName, const char* longName) {
    const DirectPlayName name{sizeof(DirectPlayName), 0, shortName, longName};
    side->player = 0;
    const std::int32_t hr = side->play->CreatePlayer(&side->player, &name, side->event, "data", 5, 0);
    Result(step, hr);
    if (hr >= 0) names_[side->player] = shortName;
}

std::string Script::Describe(const std::uint8_t* data, std::uint32_t size) const {
    struct Created {
        std::uint32_t type, player_type, id, players;
        const char* data;
        std::uint32_t data_size;
        DirectPlayName name;
        std::uint32_t parent, flags;
    };
    struct Destroyed {
        std::uint32_t type, player_type, id;
        const char* local_data;
        std::uint32_t local_data_size;
        const char* data;
        std::uint32_t data_size;
        DirectPlayName name;
        std::uint32_t parent, flags;
    };
    struct Data {
        std::uint32_t type, player_type, id;
        const char* data;
        std::uint32_t data_size;
    };
    struct Described {
        std::uint32_t type;
        SessionDescription session;
    };
    std::uint32_t type = 0;
    std::memcpy(&type, data, sizeof(type));
    switch (type) {
    case kCreated: {
        const auto* const m = reinterpret_cast<const Created*>(data);
        return Text("created type %u players %u name %s / %s data %u %s parent %u flags %x", m->player_type, m->players,
                    OrNull(m->name.shortName), OrNull(m->name.longName), m->data_size, OrNull(m->data), m->parent,
                    m->flags);
    }
    case kDestroyed: {
        const auto* const m = reinterpret_cast<const Destroyed*>(data);
        return Text("destroyed %s type %u name %s / %s data %u %s local %u parent %u flags %x",
                    PlayerName(m->id).c_str(), m->player_type, OrNull(m->name.shortName), OrNull(m->name.longName),
                    m->data_size, OrNull(m->data), m->local_data_size, m->parent, m->flags);
    }
    case kPlayerData: {
        const auto* const m = reinterpret_cast<const Data*>(data);
        return Text("data of %s type %u: %u %s", PlayerName(m->id).c_str(), m->player_type, m->data_size,
                    OrNull(m->data));
    }
    case kSessionDescription: {
        const auto* const m = reinterpret_cast<const Described*>(data);
        return Text("session flags %x max %u name %s", m->session.flags, m->session.max_players,
                    OrNull(m->session.name));
    }
    default: return Text("system %x size %u", type, size);
    }
}

// Every message waiting; waits until `expected` came (10 seconds at most) and
// then a moment for one too many.
void Script::Messages(Side* side, const char* step, std::size_t expected) {
    const DWORD start = GetTickCount();
    std::size_t received = 0;
    DWORD quiet = GetTickCount();
    for (;;) {
        alignas(8) std::uint8_t buffer[4096];
        std::uint32_t from = 0;
        std::uint32_t to = side->player;
        std::uint32_t size = sizeof(buffer);
        const std::int32_t hr = side->play->Receive(&from, &to, 2, buffer, &size);
        if (hr >= 0) {
            ++received;
            quiet = GetTickCount();
            Line(Text("%s: %s gets ", step, side->name) +
                 (from == 0 ? Describe(buffer, size)
                            : Text("%u bytes from %s: %.40s", size, PlayerName(from).c_str(),
                                   reinterpret_cast<const char*>(buffer))));
            continue;
        }
        if (static_cast<std::uint32_t>(hr) != 0x887700beu) {
            Result("receive", hr);
            return;
        }
        const DWORD now = GetTickCount();
        if (received >= expected ? now - quiet >= 150 : now - start >= 10000) break;
        WaitForSingleObject(side->event, 50);
    }
    if (received < expected) Line(Text("%s: %s got only %u messages", step, side->name, static_cast<unsigned>(received)));
}

struct SessionList {
    std::vector<std::string> lines;
    Guid instance{};
};
std::int32_t __stdcall CollectSession(const SessionDescription* session, std::uint32_t*, std::uint32_t flags,
                                      void* context) {
    auto* const list = static_cast<SessionList*>(context);
    if ((flags & 1) != 0) return 0;
    list->instance = session->instance;
    list->lines.push_back(Text("flags %x players %u of %u name %s password %s build %x %x version %u options %u",
                               session->flags, session->current_players, session->max_players, OrNull(session->name),
                               OrNull(session->password), session->build[0], session->build[1], session->version,
                               session->options));
    return 1;
}

// The sessions listed (`wait`: until there is one, 10 seconds at most; else
// what is there after 1.5 seconds of searching).
void Script::ListSessions(const Side& side, const char* step, const char* password, std::uint32_t flags, bool wait,
                          bool restart) {
    SessionDescription wanted{};
    wanted.size = sizeof(wanted);
    wanted.application = kTestApplication;
    wanted.password = password;
    SessionList list;
    const DWORD start = GetTickCount();
    constexpr std::uint32_t kAsync = 0x10;
    constexpr std::uint32_t kStop = 0x20;
    const auto callback = reinterpret_cast<std::uintptr_t>(&CollectSession);
    if (restart) Result("stop", side.play->EnumSessions(&wanted, 0, callback, &list, kStop));
    for (;;) {
        list.lines.clear();
        const std::int32_t hr = side.play->EnumSessions(&wanted, 0, callback, &list, flags | kAsync);
        if (hr < 0) {
            Result(step, hr);
            break;
        }
        const DWORD spent = GetTickCount() - start;
        if (wait ? !list.lines.empty() || spent > 10000 : spent > 1500) break;
        Sleep(100);
    }
    // (Not stopped here: that forgets the sessions found, and the game joins
    // without stopping the search.)
    if (list.lines.empty()) Line(Text("%s: no sessions", step));
    for (const std::string& line : list.lines) Line(Text("%s: session ", step) + line);
    if (!list.lines.empty()) instance_ = list.instance;
}

std::int32_t __stdcall CollectPlayer(std::uint32_t, std::uint32_t type, const DirectPlayName* name, std::uint32_t flags,
                                     void* context) {
    static_cast<std::vector<std::string>*>(context)->push_back(
        Text("%s / %s type %u flags %x", OrNull(name->shortName), OrNull(name->longName), type, flags));
    return 1;
}

void Script::ListPlayers(const Side& side, const char* step, const Guid* instance, std::uint32_t flags) {
    std::vector<std::string> players;
    Result(step, side.play->EnumPlayers(instance, reinterpret_cast<std::uintptr_t>(&CollectPlayer),
                                        reinterpret_cast<game::framework::CGameNetSession*>(&players), flags));
    std::sort(players.begin(), players.end());
    for (const std::string& player : players) Line(Text("%s: ", step) + player);
}

void Script::ShowSession(const Side& side, const char* step) {
    alignas(8) std::uint8_t buffer[1024];
    std::uint32_t size = sizeof(buffer);
    const std::int32_t hr = side.play->GetSessionDesc(reinterpret_cast<SessionDescription*>(buffer), &size);
    Result(step, hr);
    if (hr < 0) return;
    const auto* const session = reinterpret_cast<const SessionDescription*>(buffer);
    Line(Text("%s: size %u flags %x players %u of %u name %s password %s options %u", step, session->size,
              session->flags, session->current_players, session->max_players, OrNull(session->name),
              OrNull(session->password), session->options));
}

std::int32_t Script::SetFlags(const Side& side, std::uint32_t flags) {
    alignas(8) std::uint8_t buffer[1024];
    std::uint32_t size = sizeof(buffer);
    side.play->GetSessionDesc(reinterpret_cast<SessionDescription*>(buffer), &size);
    auto* const session = reinterpret_cast<SessionDescription*>(buffer);
    session->flags = flags;
    return side.play->SetSessionDesc(session, 0);
}

void Script::OpenHost(Side* side, const char* step, const char* password, std::uint32_t flags) {
    SessionDescription desc{};
    desc.size = sizeof(desc);
    desc.flags = flags;
    desc.application = kTestApplication;
    desc.max_players = 3;
    desc.name = "The game";
    desc.password = password;
    desc.build[0] = 0x1234;
    desc.build[1] = 0x5678;
    desc.version = 160;
    desc.options = 1;
    Result(step, side->play->Open(&desc, 2));
}

std::int32_t Script::Join(const Side& side, const char* password) {
    SessionDescription desc{};
    desc.size = sizeof(desc);
    desc.application = kTestApplication;
    desc.instance = instance_;
    desc.password = password;
    return side.play->Open(&desc, 1);
}

void Script::Finish(Side* side) {
    if (side->play != nullptr) side->play->Release();
    if (side->event != nullptr) CloseHandle(side->event);
    side->play = nullptr;
    side->event = nullptr;
}

std::vector<std::string> Script::Run(bool with_passwords) {
    constexpr std::uint32_t kMigrateAndKeepAlive = 0x44;
    constexpr std::uint32_t kClosed = 0x21;  // no new players, no joining
    constexpr std::uint32_t kGuaranteed = 1;
    Side a{"A", &a_};
    Side b{"B", &b_};
    Side c{"C", &c_};
    Create(&a, "");
    Create(&b, "127.0.0.1");
    Create(&c, "127.0.0.1");

    Line("-- open, list, join");
    OpenHost(&a, "A opens", "", kMigrateAndKeepAlive);
    ShowSession(a, "A's session");
    ListPlayers(a, "A's players, none yet", nullptr, 0);
    CreatePlayer(&a, "A's player", "Anna", "Anna Long");
    Messages(&a, "after A's player", 0);
    ListSessions(b, "B lists", "", 1, true);
    ListPlayers(b, "B asks for the session's players", &instance_, 0x80);
    Result("B joins", Join(b, ""));
    ShowSession(b, "B's session");
    ListPlayers(b, "B's players", nullptr, 0);
    CreatePlayer(&b, "B's player", "Bert", "");
    ListPlayers(b, "B's players with its own", nullptr, 0);
    Messages(&a, "B is there", 1);
    Messages(&b, "B is there", 0);

    Line("-- messages");
    Result("A to all", a.play->Send(a.player, 0, kGuaranteed, "hello all", 10));
    Messages(&b, "A to all", 1);
    Messages(&a, "A to all", 0);
    Result("B to A", b.play->Send(b.player, a.player, kGuaranteed, "hello A", 8));
    Messages(&a, "B to A", 1);
    Result("B to itself", b.play->Send(b.player, b.player, kGuaranteed, "hello me", 9));
    Messages(&b, "B to itself", 1);
    Result("B to nobody", b.play->Send(b.player, 12345, kGuaranteed, "hello?", 7));
    Result("from A at B", b.play->Send(a.player, b.player, kGuaranteed, "hello?", 7));
    Result("empty message", b.play->Send(b.player, a.player, kGuaranteed, "", 0));
    for (int i = 0; i < 20; ++i) b.play->Send(b.player, a.player, kGuaranteed, Text("number %02d", i).c_str(), 10);
    Messages(&a, "twenty", 20);
    std::vector<std::uint8_t> large(20000, 'x');
    Result("large message", b.play->Send(b.player, a.player, kGuaranteed, large.data(), 20000));
    {
        const DWORD start = GetTickCount();
        std::uint32_t count = 0;
        while (count == 0 && GetTickCount() - start < 10000) {
            a.play->GetMessageCount(a.player, &count);
            Sleep(10);
        }
        std::uint32_t from = 0;
        std::uint32_t to = a.player;
        std::uint32_t size = 100;
        const std::int32_t hr = a.play->Receive(&from, &to, 2, large.data(), &size);
        Line(Text("small buffer: %08x size %u count %u", static_cast<unsigned>(hr), size, count));
        from = 0;
        const std::int32_t whole = a.play->Receive(&from, &to, 2, large.data(), &size);
        Line(Text("whole: %08x size %u from %s", static_cast<unsigned>(whole), size, PlayerName(from).c_str()));
        Result("count of a remote player", a.play->GetMessageCount(b.player, &count));
        to = b.player;
        Result("receive for a remote player", a.play->Receive(&from, &to, 2, large.data(), &size));
    }

    Line("-- player data");
    Result("B's data", b.play->SetPlayerData(b.player, "new data", 9, 0));
    Messages(&a, "B's data", 1);
    Messages(&b, "B's data", 0);
    Result("A's data set by B", b.play->SetPlayerData(a.player, "wrong", 6, 0));
    Messages(&a, "A's data set by B", 0);
    {
        char data[32] = {};
        std::uint32_t size = 2;
        Result("B's data at A, small", a.play->GetPlayerData(b.player, data, &size, 0));
        Line(Text("size %u", size));
        Result("B's data at A", a.play->GetPlayerData(b.player, data, &size, 0));
        Line(Text("size %u: %s", size, data));
        size = sizeof(data);
        Result("nobody's data", a.play->GetPlayerData(12345, data, &size, 0));
    }

    Line("-- the session's description");
    Result("B closes the session", SetFlags(b, kMigrateAndKeepAlive | kClosed));
    Result("A closes the session", SetFlags(a, kMigrateAndKeepAlive | kClosed));
    Messages(&b, "session closed", 1);
    Messages(&a, "session closed", 0);
    ShowSession(b, "B's session, closed");
    ListSessions(c, "C lists the closed session", "", 1, false);
    ListSessions(c, "C lists all, the same search", "", 2, false, false);
    ListSessions(c, "C lists all", "", 2, true);
    Result("C joins the closed session", Join(c, ""));
    Result("A opens the session again", SetFlags(a, kMigrateAndKeepAlive));
    Messages(&b, "session opened again", 1);
    Messages(&a, "session opened again", 0);

    Line("-- a third computer");
    ListSessions(c, "C lists", "", 1, true);
    Result("C joins", Join(c, ""));
    ListPlayers(c, "C's players", nullptr, 0);
    CreatePlayer(&c, "C's player", "Carl", "Carl Long");
    Messages(&a, "C is there", 1);
    Messages(&b, "C is there", 1);
    Messages(&c, "C is there", 0);
    Result("C to all", c.play->Send(c.player, 0, kGuaranteed, "C here", 7));
    Messages(&a, "C to all", 1);
    Messages(&b, "C to all", 1);
    Side extra{"X", &c_};
    extra.play = c.play;
    CreatePlayer(&extra, "one player too many", "Dora", "");
    extra.play = nullptr;
    Result("B removes C", b.play->DestroyPlayer(c.player));
    Result("A removes C", a.play->DestroyPlayer(c.player));
    Messages(&a, "C removed", 0);
    Messages(&b, "C removed", 1);
    Messages(&c, "C removed", 1);
    ListPlayers(b, "B's players without C", nullptr, 0);
    Result("C destroys its player", c.play->DestroyPlayer(c.player));
    Result("C closes", c.play->Close());

    Line("-- the host leaves");
    Result("A destroys its player", a.play->DestroyPlayer(a.player));
    Messages(&b, "A's player gone", 1);
    Result("A closes", a.play->Close());
    Messages(&b, "A gone", 1);
    ListPlayers(b, "B's players alone", nullptr, 0);
    Result("B changes the session", SetFlags(b, kMigrateAndKeepAlive | kClosed));
    Result("B closes", b.play->Close());
    Result("B closes again", b.play->Close());

    if (with_passwords) Passwords(&a, &b, &c);
    Finish(&a);
    Finish(&b);
    Finish(&c);
    return std::move(lines_);
}

std::vector<std::string> Script::RunPasswords() {
    Side a{"A", &a_};
    Side b{"B", &b_};
    Side c{"C", &c_};
    Create(&a, "");
    Create(&b, "127.0.0.1");
    Create(&c, "127.0.0.1");
    Passwords(&a, &b, &c);
    Finish(&a);
    Finish(&b);
    Finish(&c);
    return std::move(lines_);
}

void Script::Passwords(Side* a, Side* b, Side* c) {
    constexpr std::uint32_t kMigrateAndKeepAlive = 0x44;
    constexpr std::uint32_t kPrivate = 0x200;
    Line("-- passwords");
    OpenHost(a, "A opens with a password", "secret", kMigrateAndKeepAlive);
    CreatePlayer(a, "A's player", "Anna", "");
    ListSessions(*b, "no password, available", "", 1, false);
    ListSessions(*b, "no password, required", "", 0x41, true);
    Result("B joins without", Join(*b, ""));
    ListSessions(*b, "the password", "secret", 1, true);
    Result("B joins with", Join(*b, "secret"));
    ShowSession(*b, "B's session");
    Result("B closes", b->play->Close());
    Result("A closes", a->play->Close());
    Sleep(500);
    OpenHost(a, "A opens a private session", "secret", kMigrateAndKeepAlive | kPrivate);
    ListSessions(*c, "private, no password, required", "", 0x41, false);
    ListSessions(*c, "private, all", "", 0x42, false);
    ListSessions(*c, "private, the password", "secret", 1, true);
    Result("A closes", a->play->Close());
}

// The host leaves while two others play on: one of them must take over, and both must agree on it. Which one
// differs (it depends on the ids given out), so the lines speak of "the new host" and "the other".
std::vector<std::string> Script::RunHostLeaves() {
    constexpr std::uint32_t kMigrateAndKeepAlive = 0x44;
    constexpr std::uint32_t kHost = 0x101;
    Side a{"A", &a_};
    Side b{"B", &b_};
    Side c{"C", &c_};
    Create(&a, "");
    Create(&b, "127.0.0.1");
    Create(&c, "127.0.0.1");
    OpenHost(&a, "A opens", "", kMigrateAndKeepAlive);
    CreatePlayer(&a, "A's player", "Anna", "");
    for (Side* const side : {&b, &c}) {
        ListSessions(*side, "lists", "", 1, true);
        Result("joins", Join(*side, ""));
        CreatePlayer(side, "player", side->name, "");
    }
    Messages(&a, "all there", 2);
    Messages(&b, "all there", 1);

    Line("-- not guaranteed");
    Result("A to all", a.play->Send(a.player, 0, 0, "to all", 7));
    Result("C to B", c.play->Send(c.player, b.player, 0, "to B", 5));
    Messages(&b, "without guarantee", 2);
    Messages(&c, "without guarantee", 1);

    Line("-- the host leaves");
    Result("A closes", a.play->Close());
    std::map<const Side*, int> told;
    const DWORD start = GetTickCount();
    while (GetTickCount() - start < 8000) {
        for (Side* const side : {&b, &c}) {
            alignas(8) std::uint8_t buffer[4096];
            std::uint32_t from = 0;
            std::uint32_t to = side->player;
            std::uint32_t size = sizeof(buffer);
            if (side->play->Receive(&from, &to, 2, buffer, &size) < 0 || from != 0) continue;
            std::uint32_t type = 0;
            std::memcpy(&type, buffer, sizeof(type));
            if (type == kHost) {
                ++told[side];
            } else {
                Line(Text("%s gets ", side->name) + Describe(buffer, size));
            }
        }
        Sleep(20);
    }
    Line(Text("new hosts: %u", static_cast<unsigned>(told.size())));
    if (told.size() == 1) {
        Side* const host = told.count(&b) != 0 ? &b : &c;
        Side* const other = host == &b ? &c : &b;
        S3RE_LOG("own DirectPlay: the new host is %s", host->name);
        Result("the other changes the session", SetFlags(*other, kMigrateAndKeepAlive | 0x21));
        Result("the new host changes the session", SetFlags(*host, kMigrateAndKeepAlive | 0x21));
        const auto flagsOf = [&](Side* side) {
            alignas(8) std::uint8_t buffer[4096];
            std::uint32_t from = 0;
            std::uint32_t to = side->player;
            std::uint32_t size = sizeof(buffer);
            for (int wait = 0; wait < 250; ++wait) {
                size = sizeof(buffer);
                if (side->play->Receive(&from, &to, 2, buffer, &size) >= 0) return Describe(buffer, size);
                Sleep(20);
            }
            return std::string("nothing");
        };
        Line("the other gets " + flagsOf(other));
        Result("the new host opens it again", SetFlags(*host, kMigrateAndKeepAlive));
        Line("the other gets " + flagsOf(other));
        // Players can still be made: the ids come from the new host.
        Side extra{"X", other->implementation};
        extra.play = other->play;
        CreatePlayer(&extra, "another player at the other", "Xenia", "");
        flagsOf(host);  // (its own two changes of the session)
        flagsOf(host);
        const std::string created = flagsOf(host);
        Line(std::string("the new host hears of it: ") + (created.rfind("created", 0) == 0 ? created : "no, " + created));
        Result("the new host removes it", host->play->DestroyPlayer(extra.player));
        Result("the other closes", other->play->Close());
        Result("the new host closes", host->play->Close());
    }
    Finish(&a);
    Finish(&b);
    Finish(&c);
    return std::move(lines_);
}

}  // namespace

S3RE_TEST(OwnDirectPlay_MatchesWindows) {
    const HRESULT initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    std::vector<std::string> ours;
    std::thread other([&ours] {  // (at the same time: they don't see each other)
        const HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        ours = Script(kOurs).Run();
        if (hr >= 0) CoUninitialize();
    });
    std::vector<std::string> windows;
    DirectPlay4* const present = kWindows.play();
    if (present != nullptr) {
        present->Release();
        windows = Script(kWindows).Run();
    }
    other.join();
    if (present == nullptr) {
        S3RE_LOG("own DirectPlay: Windows' DirectPlay is not installed, only ours ran");
        windows = ours;
    }
    if (initialized >= 0) CoUninitialize();
    for (const std::string& line : windows) S3RE_LOG("own DirectPlay: Windows: %s", line.c_str());
    for (const std::string& line : ours) S3RE_LOG("own DirectPlay: ours: %s", line.c_str());
    S3RE_EXPECT_EQ(ours.size(), windows.size());
    S3RE_EXPECT(ours == windows);
}

// The same script through a relay (S3RE_NETWORK_RELAY=HOST:PORT, a running
// s3lobby; tools/check_relay.py starts one): the same lines as directly.
S3RE_TEST(OwnDirectPlay_ThroughRelay) {
    static std::string relay;
    char address[256] = {};
    const std::uint32_t length = LauncherOption("S3RE_NETWORK_RELAY", address, sizeof(address));
    if (length == 0 || length >= sizeof(address)) {
        S3RE_LOG("own DirectPlay: no relay (S3RE_NETWORK_RELAY), nothing compared");
        return;
    }
    relay = address;
    const Implementation throughRelay = {"relay", [] { return CreateOwnDirectPlay({.relay = relay}); },
                                         [] { return CreateOwnDirectPlayLobby(); }};
    std::vector<std::string> direct;
    std::thread other([&direct] { direct = Script(kOurs).Run(); });
    const std::vector<std::string> relayed = Script(throughRelay).Run();
    other.join();
    for (const std::string& line : direct) S3RE_LOG("own DirectPlay: direct: %s", line.c_str());
    for (const std::string& line : relayed) S3RE_LOG("own DirectPlay: relay: %s", line.c_str());
    S3RE_EXPECT(!direct.empty());
    S3RE_EXPECT_EQ(relayed.size(), direct.size());
    S3RE_EXPECT(relayed == direct);
}

// The same script with the packets of Windows' DirectPlay (host/directplay_transport.cpp): ours alone, then ours and
// Windows' in one session. They need the ports for themselves, so only with S3RE_TEST_DIRECTPLAY, three letters
// for A, B and C: w Windows, o ours (tools/check_directplay.py).
S3RE_TEST(OwnDirectPlay_DirectPlayPackets) {
    char value[16] = {};
    const std::uint32_t length = LauncherOption("S3RE_TEST_DIRECTPLAY", value, sizeof(value));
    if (length != 3) {
        S3RE_LOG("own DirectPlay: S3RE_TEST_DIRECTPLAY is not set, nothing compared");
        return;
    }
    const HRESULT initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    char script[16] = {};
    LauncherOption("S3RE_TEST_DIRECTPLAY_SCRIPT", script, sizeof(script));
    // (The passwords apart: once Windows' DirectPlay was the host, its dplaysvr.exe keeps the port for searches
    // until this process ends, and ours can't be found on the same computer.)
    const auto run = [which = std::string(script)](Script&& made) {
        return which == "hostleaves" ? made.RunHostLeaves() : which == "passwords" ? made.RunPasswords() : made.Run(false);
    };
    const auto side = [&value](int k) -> const Implementation& { return value[k] == 'w' ? kWindows : kPackets; };
    std::vector<std::string> expected;
    std::thread other([&expected, &run] { expected = run(Script(kOurs)); });
    const std::vector<std::string> lines = run(Script(side(0), side(1), side(2)));
    other.join();
    if (initialized >= 0) CoUninitialize();
    for (const std::string& line : expected) S3RE_LOG("own DirectPlay: expected: %s", line.c_str());
    for (const std::string& line : lines) S3RE_LOG("own DirectPlay: %s: %s", value, line.c_str());
    S3RE_EXPECT(!expected.empty());
    S3RE_EXPECT_EQ(lines.size(), expected.size());
    S3RE_EXPECT(lines == expected);
}

}  // namespace s3re::host

#endif  // S3RE_WITH_TESTS

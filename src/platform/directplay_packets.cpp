// portable_directplay_packets FILE: recorded packets of Windows' DirectPlay read by our code
// (host/directplay_messages.h) and shown as text, one line each. tools/directplay_packets.py makes the
// file from a recording and calls this.
//
// FILE: lines of "LABEL<tab>stream|datagram<tab>BYTES as hex". A packet we refuse gives "REFUSED", one that
// writing doesn't give again byte by byte "NOT EXACT" (zeros behind the last field are only counted); a message we don't use is only named.
//
// Exit code 0 when every packet was read and is exact, or is a message we don't use.

#include "host/directplay_messages.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <string>
#include <type_traits>
#include <variant>

using namespace s3re::host::directplay;

namespace {

std::string Format(const char* format, auto... values) {
    char buffer[256];
    std::snprintf(buffer, sizeof(buffer), format, values...);
    return buffer;
}

std::string Show(const Bytes& bytes) {
    std::string text = Format("%u bytes", static_cast<unsigned>(bytes.size()));
    for (std::size_t k = 0; k < bytes.size() && k < 32; ++k) {
        text += Format(k % 4 == 0 ? " %02x" : "%02x", bytes[k]);
    }
    return text;
}
std::string Show(const Text& text) {
    if (!text) {
        return "none";
    }
    std::string shown = "\"";
    for (const char16_t letter : *text) {
        shown += letter < 128 ? static_cast<char>(letter) : '?';
    }
    return shown + "\"";
}
std::string Show(const SocketAddress& address) {
    std::string text =
        Format("%u.%u.%u.%u:%u", address.ip[0], address.ip[1], address.ip[2], address.ip[3], address.port);
    if (address.family != 2) {
        text += Format(" family %u", address.family);
    }
    if (address.ignored_padding != std::array<std::uint8_t, 8>{}) {
        text += " padding not 0";
    }
    return text;
}
std::string ShowProviderData(const Bytes& data) {
    const std::optional<PlayerAddresses> addresses = AddressesOf(data);
    if (!addresses) {
        return Show(data);
    }
    return "TCP " + Show(addresses->stream) + " UDP " + Show(addresses->datagram);
}
std::string Show(const Session& session) {
    std::string text = Format(
        "flags %x players %u of %u key %08x reserved %x user %x %x %x %x name pointer %x password pointer %x",
        session.flags, session.current_players, session.max_players, session.id_key, session.reserved, session.user[0],
        session.user[1], session.user[2], session.user[3], session.undefined_name, session.undefined_password);
    return text;
}
std::string Show(const PackedPlayer& player) {
    return Format("{player %08x flags %x system player %08x version %u parent %x ", player.id, player.flags,
                  player.system_player, player.version, player.parent) +
           "names " + Show(player.short_name) + " " + Show(player.long_name) + " data " + Show(player.data) + " at " +
           ShowProviderData(player.provider_data) + "}";
}
std::string Show(const SuperPackedPlayer& player) {
    return Format("\n      {player %08x flags %x version or system player %08x mask %x ", player.id, player.flags,
                  player.version_or_system_player, player.unusual_mask) +
           "names " + Show(player.short_name) + " " + Show(player.long_name) + " data " + Show(player.data) + " at " +
           ShowProviderData(player.provider_data) + "}";
}

std::string Show(const SessionFound& m) { return "session found: " + Show(m.session) + " name " + Show(m.name); }
std::string Show(const FindSessions& m) {
    return Format("find sessions: flags %x password ", m.flags) + Show(m.password);
}
std::string Show(const ListPlayers&) { return "list players"; }
std::string Show(const RequestId& m) { return Format("request id: flags %x", m.flags); }
std::string Show(const IdAnswer& m) {
    return Format("id answer: %08x result %08x%s", m.id, m.result,
                  m.security == std::array<std::uint8_t, 24>{} ? "" : " security not 0");
}
std::string Show(const PlayerCreated& m) {
    std::string end = "no end";
    if (m.ignored_end) {
        end = "end " + Show(Bytes(m.ignored_end->begin(), m.ignored_end->end()));
    }
    return Format("player created: to %x id %08x group %x password %x ", m.ignored_to, m.id, m.ignored_group,
                  m.ignored_password) +
           Show(m.player) + " " + end;
}
std::string Show(const PlayerVerified& m) { return "verify: " + Show(m.created); }
std::string Show(const PlayerDeleted& m) {
    return Format("player deleted: to %x id %08x group %x create %x password %x", m.ignored_to, m.id, m.ignored_group,
                  m.ignored_create, m.ignored_password);
}
std::string Show(const PlayerDataChanged& m) {
    return Format("player's data: to %x id %08x ", m.ignored_to, m.id) + Show(m.data);
}
std::string Show(const JoinRequest& m) {
    return Format("join request: to %x id %08x group %x last %08x password ", m.to, m.id, m.ignored_group, m.last) +
           Show(m.password) + " " + Show(m.player);
}
std::string Show(const Ping& m) { return Format("ping: from %08x ticks %u", m.from, m.ticks); }
std::string Show(const PingAnswer& m) { return Format("ping answer: from %08x ticks %u", m.from, m.ticks); }
std::string Show(const YouAreDead&) { return "you are dead"; }
std::string Show(const SessionChanged& m) {
    return Format("session changed: to %x ", m.to) + Show(m.session) + " name " + Show(m.name) + " password " +
           Show(m.password);
}
std::string Show(const JoinRefused& m) { return Format("join refused: %08x", m.result); }
std::string Show(const SessionPlayers& m) {
    std::string text = "session's players: " + Show(m.session) + " name " + Show(m.name) + " password " +
                       Show(m.password) +
                       Format(" %u groups %u shortcuts", static_cast<unsigned>(m.groups.size()),
                              static_cast<unsigned>(m.shortcuts.size()));
    for (const SuperPackedPlayer& player : m.players) {
        text += Show(player);
    }
    return text;
}
std::string Show(const ComputerJoined& m) {
    return Format("computer joined: to %x id %08x group %x password %x ", m.to, m.id, m.group, m.ignored_password) +
           Show(m.player);
}
std::string Show(const ComputerJoinedSeen& m) { return Format("computer joined, seen: %08x", m.id); }
std::string Show(const NewHost& m) {
    return Format("new host: to %x host %08x flags %x at ", m.to, m.host, m.flags) + ShowProviderData(m.provider_data);
}

Bytes FromHex(const std::string& hex) {
    Bytes bytes;
    for (std::size_t k = 0; k + 1 < hex.size(); k += 2) {
        bytes.push_back(static_cast<std::uint8_t>(std::stoul(hex.substr(k, 2), nullptr, 16)));
    }
    return bytes;
}

struct Shown {
    std::string text;
    bool good = true;
};
template <class Record>
Shown Refused(const Reading<Record>& reading) {
    if (reading.refusal == Refusal::UnknownCommand) {
        return {Format("[%u] not used by us", reading.command)};
    }
    return {Format("[%u] REFUSED at byte %u: %s", reading.command, static_cast<unsigned>(reading.place),
                   Describe(reading.refusal)),
            false};
}

// Windows' [26] ends with zeros no field covers: how many, or 0 when the packet differs otherwise.
std::size_t ZerosBehind(const Message& message, const Bytes& packet) {
    const Bytes own = WriteMessage(message);
    if (own.size() >= packet.size() || !std::equal(own.begin() + 4, own.end(), packet.begin() + 4)) {
        return 0;
    }
    const auto rest = packet.begin() + static_cast<std::ptrdiff_t>(own.size());
    return std::all_of(rest, packet.end(), [](std::uint8_t byte) { return byte == 0; }) ? packet.size() - own.size()
                                                                                        : 0;
}

Shown ShowPacket(const Bytes& packet, bool stream) {
    if (IsMessage(packet)) {
        const Reading<Message> reading = ReadMessage(packet);
        if (!reading.record) {
            return Refused(reading);
        }
        const Message& message = *reading.record;
        std::string text = Format("[%u] ", reading.command);
        if (message.header.token != ProviderHeader::kFromComputer) {
            text += Format("token %x ", message.header.token);
        }
        text += "answer to " + Show(message.header.sender) + " ";
        if (message.dialect != kDialectDirectX9) {
            text += Format("dialect %u ", message.dialect);
        }
        text += std::visit([](const auto& body) { return Show(body); }, message.body);
        if (reading.exact) {
            return {text};
        }
        const std::size_t zeros = ZerosBehind(message, packet);
        if (zeros != 0) {
            return {text + Format(" and %u bytes of 0", static_cast<unsigned>(zeros))};
        }
        return {text + " NOT EXACT", false};
    }
    const Reading<GameData> reading = stream ? ReadStreamData(packet) : ReadDatagramData(packet);
    if (!reading.record) {
        return Refused(reading);
    }
    const std::string text =
        Format("data %08x -> %08x ", reading.record->from, reading.record->to) + Show(reading.record->data);
    return {reading.exact ? text : text + " NOT EXACT", reading.exact};
}

}  // namespace

int main(int argc, char** argv) {
    std::ifstream file(argc > 1 ? argv[1] : "");
    if (!file) {
        std::printf("no file\n");
        return 2;
    }
    int packets = 0;
    int wrong = 0;
    for (std::string line; std::getline(file, line);) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        const std::size_t first = line.find('\t');
        const std::size_t second = line.find('\t', first + 1);
        if (second == std::string::npos) {
            return 2;
        }
        const Shown shown =
            ShowPacket(FromHex(line.substr(second + 1)), line.substr(first + 1, second - first - 1) == "stream");
        std::printf("%s %s\n", line.substr(0, first).c_str(), shown.text.c_str());
        ++packets;
        if (!shown.good) {
            ++wrong;
        }
    }
    std::printf("%d packets, %d refused or not exact\n", packets, wrong);
    return wrong == 0 && packets != 0 ? 0 : 1;
}

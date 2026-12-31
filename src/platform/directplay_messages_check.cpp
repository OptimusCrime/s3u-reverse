// portable_directplay_check [SEED [ROUNDS]]: the messages of Windows' DirectPlay
// (host/directplay_messages.h), read and written. tools/check_directplay_messages.py runs it.
//
//   1. The two examples of [MC-DPL4CS] 4.1 and 4.2, and one packet of each kind laid out here by hand,
//      number by number at the offsets of the specification's section 2.2: written, they must be
//      these bytes, and read, these records.
//   2. Records with random contents: written, read and compared.
//   3. Damaged packets: cut at every length, single bytes changed, extreme numbers at every place.
//      Reading must refuse them or give a record that can be written and read again, and may not
//      ask for much memory. Built with S3RE_CHECK=address or undefined, a read outside the packet or
//      a wrong calculation is reported as well.
//
// None of this shows that Windows writes or accepts the same: the examples are lists of fields, not
// bytes, and the hand-made packets rest on our reading of the specification.
//
// Exit code 0 when everything was as expected.

#include "host/directplay_messages.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace s3re::host::directplay;

// Everything asked of the heap since the last look.
static std::size_t g_asked = 0;

void* operator new(std::size_t size) {
    g_asked += size;
    if (size > (std::size_t{64} << 20)) {  // (before the computer runs out of it)
        std::printf("WRONG: %zu bytes asked for at once\n", size);
        std::exit(1);
    }
    if (void* const memory = std::malloc(size != 0 ? size : 1)) {
        return memory;
    }
    throw std::bad_alloc();
}
void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }

namespace {

int g_faults = 0;
long long g_checks = 0;

void Check(bool good, const std::string& what) {
    ++g_checks;
    if (good) {
        return;
    }
    if (++g_faults <= 20) {
        std::printf("WRONG: %s\n", what.c_str());
    }
}

std::string Hex(const Bytes& bytes) {
    std::string text;
    char part[4];
    for (const std::uint8_t byte : bytes) {
        std::snprintf(part, sizeof(part), "%02x ", byte);
        text += part;
    }
    return text;
}

// A packet in a block of exactly its size, so that the address check sees a read behind it.
class Block {
public:
    explicit Block(const Bytes& bytes) : bytes_(new std::uint8_t[bytes.size()]), size_(bytes.size()) {
        std::copy(bytes.begin(), bytes.end(), bytes_.get());
    }
    std::span<const std::uint8_t> span() const { return {bytes_.get(), size_}; }

private:
    std::unique_ptr<std::uint8_t[]> bytes_;
    std::size_t size_;
};

// ---------------------------------------------------------------------------
// 1. Packets laid out by hand
// ---------------------------------------------------------------------------

// Puts numbers at absolute places of a packet. Shares nothing with the code it checks.
class Layout {
public:
    explicit Layout(std::size_t size) : bytes(size, 0) {}
    Layout& U8(std::size_t at, unsigned value) {
        bytes.at(at) = static_cast<std::uint8_t>(value);
        return *this;
    }
    Layout& U16(std::size_t at, unsigned value) { return U8(at, value & 255).U8(at + 1, value >> 8); }
    Layout& U32(std::size_t at, std::uint32_t value) { return U16(at, value & 65535).U16(at + 2, value >> 16); }
    Layout& Raw(std::size_t at, const Bytes& raw) {
        for (std::size_t k = 0; k < raw.size(); ++k) {
            U8(at + k, raw[k]);
        }
        return *this;
    }
    Layout& Letters(std::size_t at, const char* text) {  // the closing zero is there already
        for (; *text != 0; ++text, at += 2) {
            U16(at, static_cast<unsigned char>(*text));
        }
        return *this;
    }
    // Size and token, address family, port 2300 with its high byte first, the rest 0.
    Layout& Provider() {
        U32(0, 0xfab00000u + static_cast<std::uint32_t>(bytes.size()));
        return U16(4, 2).U8(6, 0x08).U8(7, 0xfc);
    }
    Layout& Head(unsigned command) { return Provider().Raw(20, {'p', 'l', 'a', 'y'}).U16(24, command).U16(26, 14); }
    // CS 2.2.5: flags 0x44, 8 players at most, 3 there.
    Layout& PutSession(std::size_t at) {
        U32(at, 80).U32(at + 4, 0x44);
        for (unsigned k = 0; k < 16; ++k) {
            U8(at + 8 + k, 0x10 + k).U8(at + 24 + k, 0x30 + k);
        }
        U32(at + 40, 8).U32(at + 44, 3).U32(at + 48, 0xdead0001).U32(at + 52, 0xdead0002);
        U32(at + 56, 0x1234abcd).U32(at + 60, 0x99);
        return U32(at + 64, 101).U32(at + 68, 102).U32(at + 72, 103).U32(at + 76, 104);
    }
    // CS 2.2.2: "Abc", "De", two addresses, three bytes of data. 48 + 8 + 6 + 32 + 3 = 97 bytes.
    Layout& PutPlayer(std::size_t at) {
        U32(at, 97).U32(at + 4, 0x5).U32(at + 8, 0x11110001).U32(at + 12, 8).U32(at + 16, 6);
        U32(at + 20, 32).U32(at + 24, 3).U32(at + 28, 0).U32(at + 32, 0x22220002).U32(at + 36, 48);
        U32(at + 40, 13).U32(at + 44, 0);
        Letters(at + 48, "Abc").Letters(at + 56, "De").PutAddresses(at + 62);
        return Raw(at + 94, {7, 8, 9});
    }
    // TCP 192.168.1.2:2301, UDP 10.0.0.3:2350.
    Layout& PutAddresses(std::size_t at) {
        U16(at, 2).U8(at + 2, 0x08).U8(at + 3, 0xfd).Raw(at + 4, {192, 168, 1, 2});
        return U16(at + 16, 2).U8(at + 18, 0x09).U8(at + 19, 0x2e).Raw(at + 20, {10, 0, 0, 3});
    }

    Bytes bytes;
};

Session SampleSession() {
    Session session;
    session.flags = 0x44;
    for (unsigned k = 0; k < 16; ++k) {
        session.instance[k] = static_cast<std::uint8_t>(0x10 + k);
        session.application[k] = static_cast<std::uint8_t>(0x30 + k);
    }
    session.max_players = 8;
    session.current_players = 3;
    session.undefined_name = 0xdead0001;
    session.undefined_password = 0xdead0002;
    session.id_key = 0x1234abcd;
    session.reserved = 0x99;
    session.user = {101, 102, 103, 104};
    return session;
}

PlayerAddresses SampleAddresses() { return {{2, 2301, {192, 168, 1, 2}, {}}, {2, 2350, {10, 0, 0, 3}, {}}}; }

PackedPlayer SamplePlayer() {
    PackedPlayer player;
    player.flags = kPlayerSystem | kPlayerInGroup;
    player.id = 0x11110001;
    player.system_player = 0x22220002;
    player.version = 13;
    player.short_name = u"Abc";
    player.long_name = u"De";
    player.provider_data = ProviderDataOf(SampleAddresses());
    player.data = {7, 8, 9};
    return player;
}

Message MessageOf(Body body) {
    Message message;
    message.header.sender.port = 2300;
    message.body = std::move(body);
    return message;
}

void CheckPacket(const std::string& name, const Bytes& packet, const Message& message) {
    const Bytes written = WriteMessage(message);
    Check(written == packet, name + ": written\n  ours     " + Hex(written) + "\n  expected " + Hex(packet));
    const Block block(packet);
    const Reading<Message> reading = ReadMessage(block.span());
    Check(reading.record == message,
          name + ": read, " + Describe(reading.refusal) + " at " + std::to_string(reading.place));
    Check(reading.exact, name + ": read, not exact");
    Check(IsMessage(block.span()), name + ": not taken for a message");
    const PacketLength length = LengthOfPacket(block.span().first(4));
    Check(length.size == packet.size() && length.refusal == Refusal::None, name + ": its length in a stream");
    Check(LengthOfPacket(block.span().first(3)).size == 0, name + ": a length from three bytes");
}

void CheckExamples() {
    // CS 4.1. It writes the application {A052A50B-FFE0-CF11-9C4E-00A0C905425E}, which are most likely the bytes
    // in their order on the wire (as a GUID it would be 0BA552A0-E0FF-11CF-9C4E-00A0C905425E, of the usual form).
    const Id16 application{0xa0, 0x52, 0xa5, 0x0b, 0xff, 0xe0, 0xcf, 0x11,
                           0x9c, 0x4e, 0x00, 0xa0, 0xc9, 0x05, 0x42, 0x5e};
    const Bytes search{
        0x46, 0x00, 0xb0, 0xfa, 0x02, 0x00, 0x08, 0xfc, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
        0,    0,  // 70, 0xfab; port 2300
        'p',  'l',  'a',  'y',  0x02, 0x00, 0x0e, 0x00, 0xa0, 0x52, 0xa5, 0x0b, 0xff, 0xe0, 0xcf, 0x11, 0x9c, 0x4e,
        0x00, 0xa0, 0xc9, 0x05, 0x42, 0x5e, 0x20, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,  // password at 32; flags
        'P',  0,    'a',  0,    's',  0,    's',  0,    'w',  0,    'o',  0,    'r',  0,    'd',  0,    0,    0};
    CheckPacket("CS 4.1", search, MessageOf(FindSessions{application, kFindAll, u"Password"}));

    const Bytes answer{0x80, 0x00, 0xb0, 0xfa, 0x02, 0x00, 0x08, 0xfc, 0,    0,    0,    0,    0,    0,    0,    0,
                       0,    0,    0,    0,  // 128
                       'p',  'l',  'a',  'y',  0x01, 0x00, 0x0e, 0x00, 0x50, 0x00, 0x00, 0x00, 0x04, 0x04, 0x00, 0x00,
                       0x21, 0xfa, 0xa0, 0x8e, 0x42, 0xfc, 0xb5, 0x46, 0xaf, 0xd3, 0x5e, 0x15, 0x84, 0xfb, 0xbb, 0x60,
                       0xa0, 0x52, 0xa5, 0x0b, 0xff, 0xe0, 0xcf, 0x11, 0x9c, 0x4e, 0x00, 0xa0, 0xc9, 0x05, 0x42, 0x5e,
                       0xe8, 0x03, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0,    0,    0,    0,    0,    0,    0,    0,
                       0xa1, 0xa0, 0x52, 0x1e, 0,    0,    0,    0,  // Reserved1 508731553
                       0,    0,    0,    0,    2,    0,    0,    0,    3,    0,    0,    0,    4,    0,    0,    0,
                       0x5c, 0x00, 0x00, 0x00,  // name at 92
                       'L',  0,    'O',  0,    'T',  0,    'H',  0,    'A',  0,    'I',  0,    'R',  0,    0,    0};
    Session session;
    session.flags = 0x404;
    session.instance = {0x21, 0xfa, 0xa0, 0x8e, 0x42, 0xfc, 0xb5, 0x46, 0xaf, 0xd3, 0x5e, 0x15, 0x84, 0xfb, 0xbb, 0x60};
    session.application = application;
    session.max_players = 1000;
    session.current_players = 1;
    session.id_key = 508731553;
    session.user = {0, 2, 3, 4};
    CheckPacket("CS 4.2", answer, MessageOf(SessionFound{session, u"LOTHAIR"}));
}

void CheckLayouts() {
    // The packet's place = the specification's offset + 20.
    CheckPacket("[1]", Layout(120).Head(1).PutSession(28).U32(108, 92).Letters(112, "Abc").bytes,
                MessageOf(SessionFound{SampleSession(), u"Abc"}));
    CheckPacket("[1] without a name", Layout(112).Head(1).PutSession(28).bytes,
                MessageOf(SessionFound{SampleSession(), {}}));
    Layout search(54);
    search.Head(2).U32(44, 32).U32(48, 0x41);
    for (unsigned k = 0; k < 16; ++k) {
        search.U8(28 + k, 0x30 + k);
    }
    CheckPacket("[2] with an empty password", search.bytes,
                MessageOf(FindSessions{SampleSession().application, kFindAvailable | kFindPasswordRequired, u""}));
    CheckPacket("[4]", Layout(28).Head(4).bytes, MessageOf(ListPlayers{}));
    CheckPacket("[15]", Layout(47).Head(15).U32(32, 0x11110001).U32(36, 3).U32(40, 24).Raw(44, {7, 8, 9}).bytes,
                MessageOf(PlayerDataChanged{0, 0x11110001, {7, 8, 9}}));
    CheckPacket("[5]", Layout(32).Head(5).U32(28, 9).bytes, MessageOf(RequestId{kPlayerSystem | kPlayerLocal}));
    CheckPacket("[7]", Layout(68).Head(7).U32(28, 0x11110001).U32(64, 0x8877014a).bytes,
                MessageOf(IdAnswer{0x11110001, {}, {}, {}, 0x8877014a}));
    Layout secure(78);
    secure.Head(7).U32(28, 1).U8(32, 0xa1).U8(55, 0xa2).U32(56, 48).U32(60, 52).Letters(68, "N").Letters(72, "MS");
    IdAnswer answer{1, {}, u"N", u"MS", 0};
    answer.security[0] = 0xa1;
    answer.security[23] = 0xa2;
    CheckPacket("[7] of a secure session", secure.bytes, MessageOf(answer));
    const auto created = [](unsigned command) {
        Layout packet(48 + 97 + 6);
        packet.Head(command).U32(28, 0x50).U32(32, 0x11110001).U32(36, 0x51).U32(40, 28).U32(44, 0x52).PutPlayer(48);
        return packet.Raw(145, {1, 2, 3, 4, 5, 6}).bytes;
    };
    const PlayerCreated player{0x50, 0x11110001,     0x51,
                               0x52, SamplePlayer(), std::array<std::uint8_t, 6>{1, 2, 3, 4, 5, 6}};
    CheckPacket("[8]", created(8), MessageOf(player));
    CheckPacket("[56]", created(56), MessageOf(PlayerVerified{player}));
    CheckPacket("[11]", Layout(48).Head(11).U32(28, 1).U32(32, 2).U32(36, 3).U32(40, 4).U32(44, 5).bytes,
                MessageOf(PlayerDeleted{1, 2, 3, 4, 5}));
    Layout join(48 + 97 + 6 + 4);
    join.Head(19).U32(28, 0x50).U32(32, 0x11110001).U32(36, 0x51).U32(40, 28).U32(44, 28 + 97).PutPlayer(48);
    join.Letters(145, "pw").U32(151, 0x1234abcd);
    CheckPacket("[19]", join.bytes, MessageOf(JoinRequest{0x50, 0x11110001, 0x51, SamplePlayer(), u"pw", 0x1234abcd}));
    CheckPacket("[22]", Layout(36).Head(22).U32(28, 0x11110001).U32(32, 777).bytes, MessageOf(Ping{0x11110001, 777}));
    CheckPacket("[23]", Layout(36).Head(23).U32(28, 0x11110001).U32(32, 777).bytes,
                MessageOf(PingAnswer{0x11110001, 777}));
    CheckPacket("[24]", Layout(28).Head(24).bytes, MessageOf(YouAreDead{}));
    Layout changed(134);
    changed.Head(26).U32(28, 0x50).U32(32, 100).U32(36, 108).PutSession(40).Letters(120, "Abc").Letters(128, "pw");
    CheckPacket("[26]", changed.bytes, MessageOf(SessionChanged{0x50, SampleSession(), u"Abc", u"pw"}));
    CheckPacket("[36]", Layout(32).Head(36).U32(28, 0x88770154).bytes, MessageOf(JoinRefused{0x88770154}));

    // [41]: a system player as Windows' provider makes it (note 3: its data's size in one byte), another
    // player with data of its own, a group, a shortcut.
    Layout all(291);
    all.Head(41).U32(28, 2).U32(32, 1).U32(36, 130).U32(40, 1).U32(44, 36).U32(48, 116).U32(52, 124);
    all.PutSession(56).Letters(136, "Abc").Letters(144, "pw");
    all.U32(150, 16).U32(154, 7).U32(158, 0x11110001).U32(162, 0x4).U32(166, 14).U8(170, 32).PutAddresses(171);
    all.U32(203, 16).U32(207, 0).U32(211, 0x11110002).U32(215, 0x11).U32(219, 0x11110001);
    all.Letters(223, "A").U8(227, 4).Raw(228, {1, 2, 3, 4});
    all.U32(232, 16).U32(236, 0).U32(240, 5).U32(244, 0x142).U32(248, 6).Letters(252, "G").U8(256, 1).U32(257, 0x77);
    all.U32(261, 0x88);
    all.U32(265, 16).U32(269, 0).U32(273, 9).U32(277, 0x400).U32(281, 10).U16(285, 1).U32(287, 0x55);
    SessionPlayers players{SampleSession(), u"Abc", u"pw", {}, {}, {}};
    SuperPackedPlayer system;
    system.flags = kPlayerSystem | kPlayerHost | kPlayerInGroup;
    system.id = 0x11110001;
    system.version_or_system_player = 14;
    system.provider_data = ProviderDataOf(SampleAddresses());
    SuperPackedPlayer second;
    second.id = 0x11110002;
    second.version_or_system_player = 0x11110001;
    second.short_name = u"A";
    second.data = {1, 2, 3, 4};
    SuperPackedPlayer group;
    group.id = 5;
    group.version_or_system_player = 6;
    group.long_name = u"G";
    group.members = {0x77};
    group.parent = 0x88;
    SuperPackedPlayer shortcut;
    shortcut.id = 9;
    shortcut.version_or_system_player = 10;
    shortcut.shortcuts = {0x55};
    shortcut.unusual_mask = 0x400;  // its count in two bytes, where one is enough
    players.players = {system, second};
    players.groups = {group};
    players.shortcuts = {shortcut};
    CheckPacket("[41]", all.bytes, MessageOf(players));

    Layout joined(48 + 97);
    joined.Head(46).U32(28, 0x50).U32(32, 0x11110001).U32(36, 0x51).U32(40, 28).U32(44, 0x52).PutPlayer(48);
    CheckPacket("[46]", joined.bytes, MessageOf(ComputerJoined{0x50, 0x11110001, 0x51, 0x52, SamplePlayer()}));
    CheckPacket("[47]", Layout(32).Head(47).U32(28, 0x11110001).bytes, MessageOf(ComputerJoinedSeen{0x11110001}));
    CheckPacket("[53]", Layout(76).Head(53).U32(28, 1).U32(32, 2).U32(36, 7).U32(40, 32).PutAddresses(44).bytes,
                MessageOf(NewHost{1, 2, 7, ProviderDataOf(SampleAddresses())}));

    // The game's data: over TCP behind the provider header, over UDP alone.
    const GameData data{{ProviderHeader::kFromComputer, {2, 2300, {}, {}}}, 0x11110001, 0, {5, 6, 7}};
    const Bytes stream = Layout(31).Provider().U32(20, 0x11110001).Raw(28, {5, 6, 7}).bytes;
    Check(WriteStreamData(data) == stream && ReadStreamData(stream).record == data && !IsMessage(stream),
          "data over TCP");
    GameData bare = data;
    bare.header = {};
    const Bytes datagram = Layout(11).U32(0, 0x11110001).Raw(8, {5, 6, 7}).bytes;
    Check(WriteDatagramData(data) == datagram && ReadDatagramData(datagram).record == bare && !IsMessage(datagram),
          "data over UDP");
    bare.data = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'p', 'l', 'a', 'y'};
    Check(IsMessage(WriteDatagramData(bare)), "data that looks like a message");
    Check(AddressesOf(SamplePlayer().provider_data) == SampleAddresses() && !AddressesOf(datagram), "addresses");
}

// What a packet may have in another order, and what must be refused.
void CheckOddPackets() {
    const auto refused = [](const Bytes& packet, Refusal why, const char* what) {
        const Reading<Message> reading = ReadMessage(Block(packet).span());
        Check(!reading.record && reading.refusal == why, std::string(what) + ": " + Describe(reading.refusal));
    };
    Layout changed(136);  // the password before the name, and two bytes nobody points to
    changed.Head(26).U32(32, 108).U32(36, 102).PutSession(40).U16(120, 0xffff).Letters(122, "pw").Letters(128, "Abc");
    const Reading<Message> reading = ReadMessage(changed.bytes);
    Check(reading.record == MessageOf(SessionChanged{0, SampleSession(), u"Abc", u"pw"}) && !reading.exact,
          "parts in another order");
    Bytes longer = Layout(33).Head(5).U32(28, 9).bytes;
    Check(ReadMessage(longer).record == MessageOf(RequestId{9}) && !ReadMessage(longer).exact, "a byte too many");

    refused(Layout(28).Head(3).bytes, Refusal::UnknownCommand, "[3]");
    refused(Layout(28).Head(25).bytes, Refusal::UnknownCommand, "[25]");
    refused(Layout(28).Head(4).U8(20, 'q').bytes, Refusal::NotDirectPlay, "another signature");
    refused(Layout(28).Head(4).U8(3, 0xfb).bytes, Refusal::WrongToken, "another token");
    refused(Layout(28).Head(4).U8(0, 29).bytes, Refusal::WrongSize, "another size");
    refused(Layout(120).Head(1).PutSession(28).U32(28, 81).bytes, Refusal::WrongRecordSize, "a session of 81 bytes");
    refused(Layout(120).Head(1).PutSession(28).U32(108, 91).bytes, Refusal::WrongOffset, "a name in the fixed part");
    refused(Layout(120).Head(1).PutSession(28).U32(108, 101).bytes, Refusal::WrongOffset, "a name behind the end");
    refused(Layout(120).Head(1).PutSession(28).U32(108, 0xffffffec).bytes, Refusal::WrongOffset, "an offset of -20");
    refused(Layout(114).Head(1).PutSession(28).U32(108, 92).U16(112, 'A').bytes, Refusal::WrongText,
            "a text without end");
    const auto player = [] { return Layout(145).Head(46).U32(40, 28).PutPlayer(48); };
    Check(ReadMessage(player().bytes).record.has_value(), "the player the next ones change");
    refused(player().U32(48, 98).bytes, Refusal::WrongRecordSize, "a player's wrong size");
    refused(player().U32(84, 44).bytes, Refusal::WrongRecordSize, "a player's wrong fixed size");
    refused(player().U32(48, 95).U32(60, 6).bytes, Refusal::WrongText, "a name longer than its length");
    refused(player().U32(48, 99).U32(60, 10).bytes, Refusal::WrongText, "a name shorter than its length");
    refused(player().U32(60, 0xfffffff8).U32(64, 0x16).bytes, Refusal::WrongRecordSize,
            "lengths that add up past 2^32");
    refused(player().U32(48, 1097).U32(72, 1003).bytes, Refusal::WrongLength, "more data than there is");
    refused(player().U32(76, 0x40000000).bytes, Refusal::WrongLength, "2^30 members");
    Check(LengthOfPacket(Bytes{19, 0, 0xb0, 0xfa}).refusal == Refusal::WrongSize, "a stream's packet of 19 bytes");
    Check(LengthOfPacket(Bytes{'G', 'E', 'T', ' '}).refusal == Refusal::WrongToken, "a stream that is something else");

    Message huge = MessageOf(NewHost{0, 0, 0, Bytes(kMaxPacketSize - 44)});
    Check(WriteMessage(huge).size() == kMaxPacketSize && ReadMessage(WriteMessage(huge)).exact, "the largest packet");
    std::get<NewHost>(huge.body).provider_data.push_back(0);
    Check(WriteMessage(huge).empty(), "a packet too large");
}

// ---------------------------------------------------------------------------
// 2. Random records
// ---------------------------------------------------------------------------

class Random {
public:
    explicit Random(std::uint32_t seed) : numbers_(seed) {}
    std::uint32_t U32() { return static_cast<std::uint32_t>(numbers_()); }
    std::uint32_t Below(std::uint32_t limit) { return U32() % limit; }  // (the same on every system)
    bool OneIn(std::uint32_t count) { return Below(count) == 0; }

    template <std::size_t Size>
    std::array<std::uint8_t, Size> Array() {
        std::array<std::uint8_t, Size> bytes;
        for (std::uint8_t& byte : bytes) {
            byte = static_cast<std::uint8_t>(U32());
        }
        return bytes;
    }
    Bytes SomeBytes(std::uint32_t limit) {
        Bytes bytes(OneIn(3) ? 0 : Below(limit));
        for (std::uint8_t& byte : bytes) {
            byte = static_cast<std::uint8_t>(U32());
        }
        return bytes;
    }
    std::vector<std::uint32_t> Numbers(std::uint32_t limit) {
        std::vector<std::uint32_t> numbers(OneIn(2) ? 0 : Below(limit));
        for (std::uint32_t& number : numbers) {
            number = U32();
        }
        return numbers;
    }
    Text SomeText() {
        if (OneIn(4)) {
            return std::nullopt;
        }
        std::u16string text(OneIn(4) ? 0 : Below(20), u'\0');
        for (char16_t& letter : text) {
            letter = static_cast<char16_t>(1 + Below(OneIn(4) ? 0xffff : 0x7f));
        }
        return text;
    }
    SocketAddress Address() {
        return {static_cast<std::uint16_t>(OneIn(8) ? U32() : 2), static_cast<std::uint16_t>(U32()), Array<4>(),
                Array<8>()};
    }
    ProviderHeader Header() {
        const std::uint16_t tokens[] = {ProviderHeader::kFromComputer, ProviderHeader::kToForward,
                                        ProviderHeader::kFromServer};
        return {tokens[Below(3)], Address()};
    }
    Session ASession() {
        return {U32(), Array<16>(), Array<16>(), U32(), U32(),
                U32(), U32(),       U32(),       U32(), {U32(), U32(), U32(), U32()}};
    }
    Bytes ProviderData() { return OneIn(2) ? ProviderDataOf({Address(), Address()}) : SomeBytes(50); }
    PackedPlayer Player() {
        return {U32(), U32(), U32(), U32(), U32(), SomeText(), SomeText(), ProviderData(), SomeBytes(300), Numbers(4)};
    }
    SuperPackedPlayer SuperPlayer() {
        SuperPackedPlayer player{U32(),
                                 U32(),
                                 U32(),
                                 SomeText(),
                                 SomeText(),
                                 SomeBytes(OneIn(20) ? 70000 : 300),
                                 ProviderData(),
                                 Numbers(OneIn(10) ? 300 : 4),
                                 {},
                                 Numbers(4),
                                 0};
        if (OneIn(2)) {
            player.parent = U32();
        }
        return player;
    }
    std::vector<SuperPackedPlayer> SuperPlayers() {
        std::vector<SuperPackedPlayer> players(Below(5));
        for (SuperPackedPlayer& player : players) {
            player = SuperPlayer();
        }
        return players;
    }

    void Fill(SessionFound& x) { x = {ASession(), SomeText()}; }
    void Fill(FindSessions& x) { x = {Array<16>(), U32(), SomeText()}; }
    void Fill(ListPlayers&) {}
    void Fill(RequestId& x) { x = {U32()}; }
    void Fill(IdAnswer& x) { x = {U32(), Array<24>(), SomeText(), SomeText(), U32()}; }
    void Fill(PlayerCreated& x) {
        x = {U32(), U32(), U32(), U32(), Player(), {}};
        if (!OneIn(4)) {
            x.ignored_end = Array<6>();
        }
    }
    void Fill(PlayerVerified& x) { Fill(x.created); }
    void Fill(PlayerDeleted& x) { x = {U32(), U32(), U32(), U32(), U32()}; }
    void Fill(PlayerDataChanged& x) { x = {U32(), U32(), SomeBytes(300)}; }
    void Fill(JoinRequest& x) { x = {U32(), U32(), U32(), Player(), SomeText(), U32()}; }
    void Fill(Ping& x) { x = {U32(), U32()}; }
    void Fill(PingAnswer& x) { x = {U32(), U32()}; }
    void Fill(YouAreDead&) {}
    void Fill(SessionChanged& x) { x = {U32(), ASession(), SomeText(), SomeText()}; }
    void Fill(JoinRefused& x) { x = {U32()}; }
    void Fill(SessionPlayers& x) {
        x = {ASession(), SomeText(), SomeText(), SuperPlayers(), SuperPlayers(), SuperPlayers()};
    }
    void Fill(ComputerJoined& x) { x = {U32(), U32(), U32(), U32(), Player()}; }
    void Fill(ComputerJoinedSeen& x) { x = {U32()}; }
    void Fill(NewHost& x) { x = {U32(), U32(), U32(), ProviderData()}; }

private:
    std::mt19937 numbers_;
};

template <std::size_t Index = 0>
Body BodyOfKind(std::size_t kind) {
    if constexpr (Index + 1 < std::variant_size_v<Body>) {
        if (kind != Index) {
            return BodyOfKind<Index + 1>(kind);
        }
    }
    return Body(std::in_place_index<Index>);
}

Message RandomMessage(Random& random, std::size_t kind) {
    Message message{random.Header(), static_cast<std::uint16_t>(random.U32()), BodyOfKind(kind)};
    std::visit([&random](auto& body) { random.Fill(body); }, message.body);
    return message;
}

int CommandOf(const Message& message) {
    return std::visit([](const auto& body) { return static_cast<int>(body.kCommand); }, message.body);
}

// ---------------------------------------------------------------------------
// 3. Damaged packets
// ---------------------------------------------------------------------------

struct Damage {
    long long packets = 0;
    long long accepted = 0;
    double most_memory = 0;  // asked for while reading, per byte of the packet
};
Damage g_damage;

// Reads a packet that may be anything. True: accepted.
bool ReadAnything(const Bytes& packet, const char* what) {
    const Block block(packet);
    g_asked = 0;
    const Reading<Message> reading = ReadMessage(block.span());
    const std::size_t asked = g_asked;
    ++g_damage.packets;
    g_damage.most_memory =
        std::max(g_damage.most_memory, static_cast<double>(asked) / static_cast<double>(packet.size() + 64));
    if (!reading.record) {
        Check(reading.refusal != Refusal::None && reading.place <= packet.size(),
              std::string(what) + ": refused without a reason");
        return false;
    }
    ++g_damage.accepted;
    const Bytes again = WriteMessage(*reading.record);
    const Reading<Message> second = ReadMessage(Block(again).span());
    Check(reading.refusal == Refusal::None && reading.exact == (again == packet), std::string(what) + ": exact or not");
    Check(second.record == reading.record && second.exact, std::string(what) + ": the record written and read again");
    return true;
}

void SetU32(Bytes& packet, std::size_t at, std::uint32_t value) {
    for (std::size_t k = 0; k < 4 && at + k < packet.size(); ++k) {
        packet[at + k] = static_cast<std::uint8_t>(value >> (8 * k));
    }
}
void SetSize(Bytes& packet) {
    if (packet.size() >= 4) {
        SetU32(packet, 0, 0xfab00000u | static_cast<std::uint32_t>(packet.size()));
    }
}

void DamagePacket(Random& random, const Message& message, const Bytes& packet) {
    // Cut at every length: as it is, and with the size in the header made right.
    const auto* created = std::get_if<PlayerCreated>(&message.body);
    if (const auto* const verified = std::get_if<PlayerVerified>(&message.body)) {
        created = &verified->created;
    }
    for (std::size_t size = 0; size < packet.size(); ++size) {
        Bytes cut(packet.begin(), packet.begin() + static_cast<std::ptrdiff_t>(size));
        Check(!ReadAnything(cut, "cut"), "a cut packet was accepted");
        SetSize(cut);
        const bool may_end = created != nullptr && created->ignored_end && size + 6 >= packet.size();
        Check(ReadAnything(cut, "cut, size corrected") == may_end, "[" + std::to_string(CommandOf(message)) + "] of " +
                                                                       std::to_string(packet.size()) +
                                                                       " bytes cut to " + std::to_string(size));
    }
    // A single byte changed: it must be refused or noticed, in the record or as not exact (an offset that
    // now points to another text which is empty as well).
    for (std::size_t at = 0; at < packet.size(); ++at) {
        Bytes changed = packet;
        changed[at] ^= static_cast<std::uint8_t>(1 + random.Below(255));
        ReadAnything(changed, "a byte changed");
        const Reading<Message> reading = ReadMessage(changed);
        Check(reading.record != message || !reading.exact,
              "[" + std::to_string(CommandOf(message)) + "]: byte " + std::to_string(at) + " doesn't matter");
    }
    // Extreme numbers at every place.
    const auto size = static_cast<std::uint32_t>(packet.size());
    const std::uint32_t extremes[] = {0,          1,          0x7fffffff, 0x80000000, 0xffffffff, 0xfffffffe,
                                      0xffffffec, 0xffffffeb, 0x40000000, 0x3fffffff, 0x0ccccccd, 0x01010101,
                                      size,       size - 19,  size - 20,  size - 21,  size - 22,  size - 24};
    for (std::size_t at = 20; at + 4 <= packet.size(); ++at) {
        for (const std::uint32_t extreme : extremes) {
            Bytes changed = packet;
            SetU32(changed, at, extreme);
            ReadAnything(changed, "an extreme number");
        }
    }
    // Several at once, and other lengths.
    for (int k = 0; k < 200; ++k) {
        Bytes changed = packet;
        if (random.OneIn(4)) {
            changed.resize(28 + random.Below(size + 40));
        }
        for (std::uint32_t count = 1 + random.Below(6); count > 0; --count) {
            const std::size_t at = 28 + random.Below(static_cast<std::uint32_t>(changed.size()));
            SetU32(changed, at, random.OneIn(2) ? extremes[random.Below(18)] : random.Below(size + 8));
        }
        SetSize(changed);
        ReadAnything(changed, "several changes");
    }
}

// A message of every kind with nothing but noise in it.
void Noise(Random& random, int rounds) {
    for (int round = 0; round < rounds; ++round) {
        Bytes packet = WriteMessage({random.Header(), 14, BodyOfKind(random.Below(std::variant_size_v<Body>))});
        packet.resize(28 + random.Below(600));
        for (std::size_t k = 28; k < packet.size(); ++k) {
            packet[k] = static_cast<std::uint8_t>(random.OneIn(3)   ? random.U32()
                                                  : random.OneIn(4) ? random.Below(120)
                                                                    : 0);
        }
        SetSize(packet);
        ReadAnything(packet, "noise");
    }
}

// Largest packets whose counts make as many records as they can.
void Greedy() {
    Bytes packet(kMaxPacketSize, 0);
    Layout head(136);
    head.Head(41)
        .PutSession(56)
        .U32(28, static_cast<std::uint32_t>((packet.size() - 136) / 20))
        .U32(36, 116)
        .U32(44, 36);
    std::copy(head.bytes.begin(), head.bytes.end(), packet.begin());
    for (std::size_t at = 136; at + 20 <= packet.size(); at += 20) {
        packet[at] = 16;
    }
    SetSize(packet);
    Check(ReadAnything(packet, "many small players"), "many small players refused");
    SetU32(packet, 28, 0xffffffff);
    Check(!ReadAnything(packet, "2^32 players"), "2^32 players accepted");
}

}  // namespace

int main(int argc, char** argv) {
    const std::uint32_t seed = argc > 1 ? static_cast<std::uint32_t>(std::strtoul(argv[1], nullptr, 10)) : 1;
    const int rounds = argc > 2 ? std::atoi(argv[2]) : 2000;
    CheckExamples();
    CheckLayouts();
    CheckOddPackets();
    std::printf("examples and packets laid out by hand: %lld checks\n", g_checks);

    Random random(seed);
    long long records = 0;
    for (std::size_t kind = 0; kind < std::variant_size_v<Body>; ++kind) {
        int damaged = 0;
        for (int round = 0; round < rounds; ++round) {
            const Message message = RandomMessage(random, kind);
            const Bytes packet = WriteMessage(message);
            const Reading<Message> reading = ReadMessage(Block(packet).span());
            Check(reading.record == message && reading.exact,
                  "[" + std::to_string(CommandOf(message)) + "] written and read: " + Describe(reading.refusal));
            ++records;
            if (packet.size() <= 1500 && damaged < 1 + rounds / 200) {
                ++damaged;
                DamagePacket(random, message, packet);
            }
        }
    }
    for (int round = 0; round < rounds; ++round) {
        GameData data{random.Header(), random.U32(), random.U32(), random.SomeBytes(1400)};
        const Bytes stream = WriteStreamData(data);
        Check(ReadStreamData(Block(stream).span()).record == data, "data over TCP written and read");
        const Bytes datagram = WriteDatagramData(data);
        data.header = {};
        Check(ReadDatagramData(Block(datagram).span()).record == data, "data over UDP written and read");
        records += 2;
        for (std::size_t size = 0; size < 40; ++size) {
            Bytes cut(stream.begin(), stream.begin() + static_cast<std::ptrdiff_t>(std::min(size, stream.size() - 1)));
            Check(!ReadStreamData(Block(cut).span()).record, "cut data over TCP accepted");
            SetSize(cut);
            Check(ReadStreamData(Block(cut).span()).record.has_value() == (cut.size() >= 28), "cut data over TCP");
            Check(ReadDatagramData(Block(cut).span()).record.has_value() == (cut.size() >= 8), "cut data over UDP");
            static_cast<void>(LengthOfPacket(Block(cut).span()));
            static_cast<void>(IsMessage(Block(cut).span()));
        }
    }
    Noise(random, rounds * 20);
    Greedy();
    Check(g_damage.most_memory < 40, "reading asked for much memory");
    std::printf("random records written and read: %lld\n", records);
    std::printf("damaged packets: %lld, %lld of them accepted; heap asked for per byte: %.1f at most\n",
                g_damage.packets, g_damage.accepted, g_damage.most_memory);
    std::printf("%lld checks, %d wrong\n", g_checks, g_faults);
    std::printf("DIRECTPLAY MESSAGES %s\n", g_faults == 0 ? "PASS" : "FAILED");
    return g_faults == 0 ? 0 : 1;
}

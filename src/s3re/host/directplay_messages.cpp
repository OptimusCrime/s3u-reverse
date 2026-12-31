// Reads and writes the messages of Windows' DirectPlay (directplay_messages.h).
//
// Each message has a pair of functions, Read and Write, that go through its fields in the order of
// the wire. Offsets inside a message count from its signature, byte 20 of the packet (CS 4.1 and
// 4.2 add up only so). A Reader never leaves the packet: after the first fault everything it gives
// is zero or empty, and the message is refused at the end.

#include "host/directplay_messages.h"

#include <algorithm>
#include <type_traits>
#include <utility>

namespace s3re::host::directplay {

namespace {

constexpr std::size_t kHeaderSize = 20;           // the provider header
constexpr std::uint32_t kSignature = 0x79616c70;  // "play"
constexpr std::uint32_t kSizeMask = (1u << 20) - 1;
constexpr std::uint32_t kSessionSize = 80;
constexpr std::uint32_t kPackedPlayerSize = 48;
constexpr std::uint32_t kSuperPackedPlayerSize = 16;  // the first four fields; a fifth always follows
constexpr std::uint32_t kSmallestSuperPackedPlayer = 20;
constexpr std::uint32_t kPlayerOffset = 28;  // of the packed player: signature, command, dialect, five numbers

// The mask of a super-packed player (CS 2.2.3). Two bits tell how many bytes a count takes: 0 (it is
// absent), 1, 2 or 4.
constexpr std::uint32_t kHasShortName = 0x1;
constexpr std::uint32_t kHasLongName = 0x2;
constexpr int kProviderDataWidth = 2;  // the bit where its two begin
constexpr int kDataWidth = 4;
constexpr int kMembersWidth = 6;
constexpr std::uint32_t kHasParent = 0x100;
constexpr int kShortcutsWidth = 9;
constexpr std::uint32_t kWidthBits = 3;
constexpr std::uint32_t kMeaninglessBits = 0xfffff800;

// ---------------------------------------------------------------------------
// Bytes
// ---------------------------------------------------------------------------

class Reader {
public:
    explicit Reader(std::span<const std::uint8_t> packet) : packet_(packet) {}

    std::size_t left() const { return packet_.size() - at_; }
    Refusal refusal() const { return refusal_; }
    std::size_t place() const { return place_; }  // where it was refused
    bool ok() const { return refusal_ == Refusal::None; }

    void Refuse(Refusal refusal) { RefuseAt(refusal, at_); }

    std::uint8_t U8() { return static_cast<std::uint8_t>(Number(1)); }
    std::uint16_t U16() { return static_cast<std::uint16_t>(Number(2)); }
    std::uint32_t U32() { return Number(4); }

    template <std::size_t Size>
    std::array<std::uint8_t, Size> Array() {
        std::array<std::uint8_t, Size> bytes{};
        if (Has(Size, Refusal::TooShort)) {
            std::copy_n(packet_.begin() + at_, Size, bytes.begin());
            at_ += Size;
        }
        return bytes;
    }
    Bytes Block(std::uint32_t size) {
        if (!Has(size, Refusal::WrongLength)) {
            return {};
        }
        const auto first = packet_.begin() + at_;
        at_ += size;
        return Bytes(first, first + size);
    }
    std::vector<std::uint32_t> Numbers(std::uint32_t count) {
        if (count > left() / 4) {
            Refuse(Refusal::WrongLength);
            return {};
        }
        std::vector<std::uint32_t> numbers(count);
        for (std::uint32_t& number : numbers) {
            number = U32();
        }
        return numbers;
    }
    // Up to and with its closing zero.
    std::u16string TextToZero() {
        const std::size_t start = at_;
        std::size_t end = start;
        while (packet_.size() - end >= 2 && (packet_[end] != 0 || packet_[end + 1] != 0)) {
            end += 2;
        }
        if (packet_.size() - end < 2) {
            Refuse(Refusal::WrongText);
            return {};
        }
        std::u16string text((end - start) / 2, u'\0');
        for (char16_t& letter : text) {
            letter = static_cast<char16_t>(U16());
        }
        U16();
        return text;
    }
    // CS 2.2.2 gives the length "in octets" and doesn't say whether the closing zero counts. It must:
    // otherwise the next field would begin with it.
    Text TextOfLength(std::uint32_t size) {
        if (size == 0 || !Has(size, Refusal::WrongLength)) {
            return std::nullopt;
        }
        const std::size_t start = at_;
        std::u16string text = TextToZero();
        if (ok() && at_ - start != size) {
            RefuseAt(Refusal::WrongText, start);
        }
        return text;
    }
    // `fixed`: where the parts that offsets point to can begin, counted from the signature.
    void GoTo(std::uint32_t offset, std::uint32_t fixed) {
        if (!ok()) {
            return;
        }
        if (offset < fixed || offset > packet_.size() - kHeaderSize) {
            Refuse(Refusal::WrongOffset);
            return;
        }
        at_ = kHeaderSize + offset;
    }
    Text TextAt(std::uint32_t offset, std::uint32_t fixed) {
        if (offset == 0) {
            return std::nullopt;
        }
        GoTo(offset, fixed);
        return TextToZero();
    }

private:
    bool Has(std::size_t size, Refusal otherwise) {
        if (!ok()) {
            return false;
        }
        if (size > left()) {
            Refuse(otherwise);
            return false;
        }
        return true;
    }
    std::uint32_t Number(int size) {
        if (!Has(static_cast<std::size_t>(size), Refusal::TooShort)) {
            return 0;
        }
        std::uint32_t value = 0;
        for (int k = 0; k < size; ++k) {
            value |= static_cast<std::uint32_t>(packet_[at_++]) << (8 * k);
        }
        return value;
    }
    void RefuseAt(Refusal refusal, std::size_t place) {
        if (!ok()) {
            return;
        }
        refusal_ = refusal;
        place_ = place;
        at_ = packet_.size();
    }

    std::span<const std::uint8_t> packet_;
    std::size_t at_ = 0;
    Refusal refusal_ = Refusal::None;
    std::size_t place_ = 0;
};

class Writer {
public:
    void U8(std::uint32_t value) { bytes_.push_back(static_cast<std::uint8_t>(value)); }
    void U16(std::uint32_t value) {
        U8(value & 0xff);
        U8(value >> 8 & 0xff);
    }
    void U32(std::uint32_t value) {
        U16(value & 0xffff);
        U16(value >> 16);
    }
    void Raw(std::span<const std::uint8_t> bytes) { bytes_.insert(bytes_.end(), bytes.begin(), bytes.end()); }
    void Numbers(const std::vector<std::uint32_t>& numbers) {
        for (const std::uint32_t number : numbers) {
            U32(number);
        }
    }
    void PutText(const Text& text) {
        if (!text) {
            return;
        }
        for (const char16_t letter : *text) {
            if (letter == u'\0') {
                break;
            }
            U16(letter);
        }
        U16(0);
    }
    // An offset not known yet, and the text it points to.
    std::size_t LeaveOffset() {
        U32(0);
        return bytes_.size() - 4;
    }
    void SetOffset(std::size_t place) { Set(place, static_cast<std::uint32_t>(bytes_.size() - kHeaderSize)); }
    void PutTextFor(std::size_t place, const Text& text) {
        if (!text) {
            return;
        }
        SetOffset(place);
        PutText(text);
    }
    void Set(std::size_t place, std::uint32_t value) {
        for (int k = 0; k < 4; ++k) {
            bytes_[place + k] = static_cast<std::uint8_t>(value >> (8 * k));
        }
    }
    Bytes& bytes() { return bytes_; }

private:
    Bytes bytes_;
};

std::uint32_t SizeOf(const Text& text) {
    if (!text) {
        return 0;
    }
    return static_cast<std::uint32_t>((std::min(text->find(u'\0'), text->size()) + 1) * 2);
}
template <class Element>
std::uint32_t CountOf(const std::vector<Element>& elements) {
    return static_cast<std::uint32_t>(elements.size());
}

// ---------------------------------------------------------------------------
// The records inside of messages
// ---------------------------------------------------------------------------

SocketAddress ReadAddress(Reader& in) {
    SocketAddress address;
    address.family = in.U16();
    const int port_high = in.U8();
    address.port = static_cast<std::uint16_t>(port_high << 8 | in.U8());
    address.ip = in.Array<4>();
    address.ignored_padding = in.Array<8>();
    return address;
}
void Write(Writer& out, const SocketAddress& address) {
    out.U16(address.family);
    out.U8(address.port >> 8);
    out.U8(address.port & 0xff);
    out.Raw(address.ip);
    out.Raw(address.ignored_padding);
}

Session ReadSession(Reader& in) {
    Session session;
    if (in.U32() != kSessionSize) {
        in.Refuse(Refusal::WrongRecordSize);
    }
    session.flags = in.U32();
    session.instance = in.Array<16>();
    session.application = in.Array<16>();
    session.max_players = in.U32();
    session.current_players = in.U32();
    session.undefined_name = in.U32();
    session.undefined_password = in.U32();
    session.id_key = in.U32();
    session.reserved = in.U32();
    for (std::uint32_t& value : session.user) {
        value = in.U32();
    }
    return session;
}
void Write(Writer& out, const Session& session) {
    out.U32(kSessionSize);
    out.U32(session.flags);
    out.Raw(session.instance);
    out.Raw(session.application);
    out.U32(session.max_players);
    out.U32(session.current_players);
    out.U32(session.undefined_name);
    out.U32(session.undefined_password);
    out.U32(session.id_key);
    out.U32(session.reserved);
    for (const std::uint32_t value : session.user) {
        out.U32(value);
    }
}

PackedPlayer ReadPackedPlayer(Reader& in) {
    PackedPlayer player;
    const std::uint32_t size = in.U32();
    player.flags = in.U32();
    player.id = in.U32();
    const std::uint32_t short_name = in.U32();
    const std::uint32_t long_name = in.U32();
    const std::uint32_t provider_data = in.U32();
    const std::uint32_t data = in.U32();
    const std::uint32_t members = in.U32();
    player.system_player = in.U32();
    const std::uint32_t fixed_size = in.U32();
    player.version = in.U32();
    player.parent = in.U32();
    // (In 64 bits: four lengths near 2^32 must not add up to a small number.) A group's members are
    // not in the sum, by the words of CS 2.2.2.
    const std::uint64_t whole = std::uint64_t{kPackedPlayerSize} + short_name + long_name + provider_data + data;
    if (fixed_size != kPackedPlayerSize || size != whole) {
        in.Refuse(Refusal::WrongRecordSize);
    }
    player.short_name = in.TextOfLength(short_name);
    player.long_name = in.TextOfLength(long_name);
    player.provider_data = in.Block(provider_data);
    player.data = in.Block(data);
    player.members = in.Numbers(members);
    return player;
}
void Write(Writer& out, const PackedPlayer& player) {
    const std::uint32_t short_name = SizeOf(player.short_name);
    const std::uint32_t long_name = SizeOf(player.long_name);
    out.U32(kPackedPlayerSize + short_name + long_name + CountOf(player.provider_data) + CountOf(player.data));
    out.U32(player.flags);
    out.U32(player.id);
    out.U32(short_name);
    out.U32(long_name);
    out.U32(CountOf(player.provider_data));
    out.U32(CountOf(player.data));
    out.U32(CountOf(player.members));
    out.U32(player.system_player);
    out.U32(kPackedPlayerSize);
    out.U32(player.version);
    out.U32(player.parent);
    out.PutText(player.short_name);
    out.PutText(player.long_name);
    out.Raw(player.provider_data);
    out.Raw(player.data);
    out.Numbers(player.members);
}

// A count of 1, 2 or 4 bytes, as the mask's two bits at `bit` say.
std::uint32_t ReadCount(Reader& in, std::uint32_t mask, int bit) {
    switch (mask >> bit & kWidthBits) {
    case 1: return in.U8();
    case 2: return in.U16();
    case 3: return in.U32();
    default: return 0;
    }
}
void WriteCount(Writer& out, std::uint32_t mask, int bit, std::uint32_t count) {
    switch (mask >> bit & kWidthBits) {
    case 1: out.U8(count); break;
    case 2: out.U16(count); break;
    case 3: out.U32(count); break;
    default: break;
    }
}
// The mask's two bits for a count: `wanted`, or more if it needs more.
std::uint32_t WidthFor(std::uint32_t count, std::uint32_t wanted, int bit) {
    const std::uint32_t needed = count == 0 ? 0 : count <= 0xff ? 1 : count <= 0xffff ? 2 : 3;
    return std::max(needed, wanted >> bit & kWidthBits) << bit;
}
std::uint32_t MaskOf(const SuperPackedPlayer& player, std::uint32_t wanted) {
    return (player.short_name ? kHasShortName : 0) | (player.long_name ? kHasLongName : 0) |
           WidthFor(CountOf(player.provider_data), wanted, kProviderDataWidth) |
           WidthFor(CountOf(player.data), wanted, kDataWidth) |
           WidthFor(CountOf(player.members), wanted, kMembersWidth) | (player.parent ? kHasParent : 0) |
           WidthFor(CountOf(player.shortcuts), wanted, kShortcutsWidth) | (wanted & kMeaninglessBits);
}

SuperPackedPlayer ReadSuperPackedPlayer(Reader& in) {
    SuperPackedPlayer player;
    if (in.U32() != kSuperPackedPlayerSize) {
        in.Refuse(Refusal::WrongRecordSize);
    }
    player.flags = in.U32();
    player.id = in.U32();
    const std::uint32_t mask = in.U32();
    player.version_or_system_player = in.U32();
    if ((mask & kHasShortName) != 0) {
        player.short_name = in.TextToZero();
    }
    if ((mask & kHasLongName) != 0) {
        player.long_name = in.TextToZero();
    }
    // (In the mask the provider's data come first, in the record the player's.)
    player.data = in.Block(ReadCount(in, mask, kDataWidth));
    player.provider_data = in.Block(ReadCount(in, mask, kProviderDataWidth));
    player.members = in.Numbers(ReadCount(in, mask, kMembersWidth));
    if ((mask & kHasParent) != 0) {
        player.parent = in.U32();
    }
    player.shortcuts = in.Numbers(ReadCount(in, mask, kShortcutsWidth));
    if (mask != MaskOf(player, 0)) {
        player.unusual_mask = mask;
    }
    return player;
}
void Write(Writer& out, const SuperPackedPlayer& player) {
    const std::uint32_t mask = MaskOf(player, player.unusual_mask);
    out.U32(kSuperPackedPlayerSize);
    out.U32(player.flags);
    out.U32(player.id);
    out.U32(mask);
    out.U32(player.version_or_system_player);
    out.PutText(player.short_name);
    out.PutText(player.long_name);
    WriteCount(out, mask, kDataWidth, CountOf(player.data));
    out.Raw(player.data);
    WriteCount(out, mask, kProviderDataWidth, CountOf(player.provider_data));
    out.Raw(player.provider_data);
    WriteCount(out, mask, kMembersWidth, CountOf(player.members));
    out.Numbers(player.members);
    if (player.parent) {
        out.U32(*player.parent);
    }
    WriteCount(out, mask, kShortcutsWidth, CountOf(player.shortcuts));
    out.Numbers(player.shortcuts);
}

// ---------------------------------------------------------------------------
// The messages, from behind the dialect
// ---------------------------------------------------------------------------

void Read(Reader& in, SessionFound& found) {
    found.session = ReadSession(in);
    found.name = in.TextAt(in.U32(), 92);
}
void Write(Writer& out, const SessionFound& found) {
    Write(out, found.session);
    const std::size_t name = out.LeaveOffset();
    out.PutTextFor(name, found.name);
}

void Read(Reader& in, FindSessions& search) {
    search.application = in.Array<16>();
    const std::uint32_t password = in.U32();
    search.flags = in.U32();
    search.password = in.TextAt(password, 32);
}
void Write(Writer& out, const FindSessions& search) {
    out.Raw(search.application);
    const std::size_t password = out.LeaveOffset();
    out.U32(search.flags);
    out.PutTextFor(password, search.password);
}

void Read(Reader&, ListPlayers&) {}
void Write(Writer&, const ListPlayers&) {}

void Read(Reader& in, RequestId& request) { request.flags = in.U32(); }
void Write(Writer& out, const RequestId& request) { out.U32(request.flags); }

void Read(Reader& in, IdAnswer& answer) {
    answer.id = in.U32();
    answer.security = in.Array<24>();
    const std::uint32_t security_provider = in.U32();
    const std::uint32_t cryptography_provider = in.U32();
    answer.result = in.U32();
    answer.security_provider = in.TextAt(security_provider, 48);
    answer.cryptography_provider = in.TextAt(cryptography_provider, 48);
}
void Write(Writer& out, const IdAnswer& answer) {
    out.U32(answer.id);
    out.Raw(answer.security);
    const std::size_t security_provider = out.LeaveOffset();
    const std::size_t cryptography_provider = out.LeaveOffset();
    out.U32(answer.result);
    out.PutTextFor(security_provider, answer.security_provider);
    out.PutTextFor(cryptography_provider, answer.cryptography_provider);
}

void Read(Reader& in, PlayerCreated& created) {
    created.ignored_to = in.U32();
    created.id = in.U32();
    created.ignored_group = in.U32();
    const std::uint32_t player = in.U32();
    created.ignored_password = in.U32();
    in.GoTo(player, kPlayerOffset);
    created.player = ReadPackedPlayer(in);
    created.ignored_end.reset();
    if (in.left() >= 6) {
        created.ignored_end = in.Array<6>();
    }
}
void Write(Writer& out, const PlayerCreated& created) {
    out.U32(created.ignored_to);
    out.U32(created.id);
    out.U32(created.ignored_group);
    out.U32(kPlayerOffset);
    out.U32(created.ignored_password);
    Write(out, created.player);
    if (created.ignored_end) {
        out.Raw(*created.ignored_end);
    }
}
void Read(Reader& in, PlayerVerified& verified) { Read(in, verified.created); }
void Write(Writer& out, const PlayerVerified& verified) { Write(out, verified.created); }

void Read(Reader& in, PlayerDeleted& deleted) {
    deleted.ignored_to = in.U32();
    deleted.id = in.U32();
    deleted.ignored_group = in.U32();
    deleted.ignored_create = in.U32();
    deleted.ignored_password = in.U32();
}
void Write(Writer& out, const PlayerDeleted& deleted) {
    out.U32(deleted.ignored_to);
    out.U32(deleted.id);
    out.U32(deleted.ignored_group);
    out.U32(deleted.ignored_create);
    out.U32(deleted.ignored_password);
}

void Read(Reader& in, PlayerDataChanged& changed) {
    constexpr std::uint32_t kDataOffset = 24;
    changed.ignored_to = in.U32();
    changed.id = in.U32();
    const std::uint32_t size = in.U32();
    in.GoTo(in.U32(), kDataOffset);
    changed.data = in.Block(size);
}
void Write(Writer& out, const PlayerDataChanged& changed) {
    out.U32(changed.ignored_to);
    out.U32(changed.id);
    out.U32(CountOf(changed.data));
    out.U32(24);
    out.Raw(changed.data);
}

void Read(Reader& in, JoinRequest& request) {
    request.to = in.U32();
    request.id = in.U32();
    request.ignored_group = in.U32();
    const std::uint32_t player = in.U32();
    const std::uint32_t password = in.U32();
    in.GoTo(player, kPlayerOffset);
    request.player = ReadPackedPlayer(in);
    // The last number has no offset of its own: it follows the password, or the player without one.
    request.password = in.TextAt(password, kPlayerOffset);
    request.last = in.U32();
}
void Write(Writer& out, const JoinRequest& request) {
    out.U32(request.to);
    out.U32(request.id);
    out.U32(request.ignored_group);
    out.U32(kPlayerOffset);
    const std::size_t password = out.LeaveOffset();
    Write(out, request.player);
    out.PutTextFor(password, request.password);
    out.U32(request.last);
}

void Read(Reader& in, Ping& ping) {
    ping.from = in.U32();
    ping.ticks = in.U32();
}
void Write(Writer& out, const Ping& ping) {
    out.U32(ping.from);
    out.U32(ping.ticks);
}
void Read(Reader& in, PingAnswer& answer) {
    answer.from = in.U32();
    answer.ticks = in.U32();
}
void Write(Writer& out, const PingAnswer& answer) {
    out.U32(answer.from);
    out.U32(answer.ticks);
}

void Read(Reader&, YouAreDead&) {}
void Write(Writer&, const YouAreDead&) {}

void Read(Reader& in, SessionChanged& changed) {
    changed.to = in.U32();
    const std::uint32_t name = in.U32();
    const std::uint32_t password = in.U32();
    changed.session = ReadSession(in);
    changed.name = in.TextAt(name, 100);
    changed.password = in.TextAt(password, 100);
}
void Write(Writer& out, const SessionChanged& changed) {
    out.U32(changed.to);
    const std::size_t name = out.LeaveOffset();
    const std::size_t password = out.LeaveOffset();
    Write(out, changed.session);
    out.PutTextFor(name, changed.name);
    out.PutTextFor(password, changed.password);
}

void Read(Reader& in, JoinRefused& refused) { refused.result = in.U32(); }
void Write(Writer& out, const JoinRefused& refused) { out.U32(refused.result); }

std::vector<SuperPackedPlayer> ReadSuperPackedPlayers(Reader& in, std::uint32_t count) {
    std::vector<SuperPackedPlayer> players;
    if (count > in.left() / kSmallestSuperPackedPlayer) {
        in.Refuse(Refusal::WrongLength);
        return players;
    }
    players.reserve(count);
    for (std::uint32_t k = 0; k < count && in.ok(); ++k) {
        players.push_back(ReadSuperPackedPlayer(in));
    }
    return players;
}
void Read(Reader& in, SessionPlayers& all) {
    constexpr std::uint32_t kFixed = 36;
    const std::uint32_t players = in.U32();
    const std::uint32_t groups = in.U32();
    const std::uint32_t packed = in.U32();
    const std::uint32_t shortcuts = in.U32();
    const std::uint32_t session = in.U32();
    const std::uint32_t name = in.U32();
    const std::uint32_t password = in.U32();
    in.GoTo(session, kFixed);
    all.session = ReadSession(in);
    all.name = in.TextAt(name, kFixed);
    all.password = in.TextAt(password, kFixed);
    in.GoTo(packed, kFixed);
    all.players = ReadSuperPackedPlayers(in, players);
    all.groups = ReadSuperPackedPlayers(in, groups);
    all.shortcuts = ReadSuperPackedPlayers(in, shortcuts);
}
void Write(Writer& out, const SessionPlayers& all) {
    out.U32(CountOf(all.players));
    out.U32(CountOf(all.groups));
    const std::size_t packed = out.LeaveOffset();
    out.U32(CountOf(all.shortcuts));
    const std::size_t session = out.LeaveOffset();
    const std::size_t name = out.LeaveOffset();
    const std::size_t password = out.LeaveOffset();
    out.SetOffset(session);
    Write(out, all.session);
    out.PutTextFor(name, all.name);
    out.PutTextFor(password, all.password);
    out.SetOffset(packed);
    for (const auto* const list : {&all.players, &all.groups, &all.shortcuts}) {
        for (const SuperPackedPlayer& player : *list) {
            Write(out, player);
        }
    }
}

void Read(Reader& in, ComputerJoined& joined) {
    joined.to = in.U32();
    joined.id = in.U32();
    joined.group = in.U32();
    const std::uint32_t player = in.U32();
    joined.ignored_password = in.U32();
    in.GoTo(player, kPlayerOffset);
    joined.player = ReadPackedPlayer(in);
}
void Write(Writer& out, const ComputerJoined& joined) {
    out.U32(joined.to);
    out.U32(joined.id);
    out.U32(joined.group);
    out.U32(kPlayerOffset);
    out.U32(joined.ignored_password);
    Write(out, joined.player);
}

void Read(Reader& in, ComputerJoinedSeen& seen) { seen.id = in.U32(); }
void Write(Writer& out, const ComputerJoinedSeen& seen) { out.U32(seen.id); }

void Read(Reader& in, NewHost& host) {
    host.to = in.U32();
    host.host = in.U32();
    host.flags = in.U32();
    host.provider_data = in.Block(in.U32());
}
void Write(Writer& out, const NewHost& host) {
    out.U32(host.to);
    out.U32(host.host);
    out.U32(host.flags);
    out.U32(CountOf(host.provider_data));
    out.Raw(host.provider_data);
}

// ---------------------------------------------------------------------------
// Whole packets
// ---------------------------------------------------------------------------

ProviderHeader ReadHeader(Reader& in, std::size_t packet_size) {
    ProviderHeader header;
    const std::uint32_t word = in.U32();
    header.token = static_cast<std::uint16_t>(word >> 20);
    if (header.token != ProviderHeader::kFromComputer && header.token != ProviderHeader::kToForward &&
        header.token != ProviderHeader::kFromServer) {
        in.Refuse(Refusal::WrongToken);
    }
    if ((word & kSizeMask) != packet_size) {
        in.Refuse(Refusal::WrongSize);
    }
    header.sender = ReadAddress(in);
    return header;
}
void Write(Writer& out, const ProviderHeader& header) {
    out.U32(0);  // (Finished fills it in)
    Write(out, header.sender);
}
Bytes Finished(Writer& out, const ProviderHeader& header) {
    const std::size_t size = out.bytes().size();
    if (size > kMaxPacketSize) {
        return {};
    }
    out.Set(0, static_cast<std::uint32_t>(size) | static_cast<std::uint32_t>(header.token) << 20);
    return std::move(out.bytes());
}

// The body of the message with this number, empty; false: we don't know it.
template <std::size_t Index = 0>
bool MakeBody(std::uint16_t command, Body& body) {
    if constexpr (Index == std::variant_size_v<Body>) {
        return false;
    } else {
        if (static_cast<std::uint16_t>(std::variant_alternative_t<Index, Body>::kCommand) != command) {
            return MakeBody<Index + 1>(command, body);
        }
        body.template emplace<Index>();
        return true;
    }
}

template <class Record>
void Finish(const Reader& in, Reading<Record>& reading, Record&& record, std::span<const std::uint8_t> packet,
            Bytes (*write)(const Record&)) {
    reading.refusal = in.refusal();
    if (!in.ok()) {
        reading.place = in.place();
        return;
    }
    const Bytes again = write(record);
    reading.exact = std::equal(again.begin(), again.end(), packet.begin(), packet.end());
    reading.record = std::move(record);
}

Reading<GameData> ReadData(std::span<const std::uint8_t> packet, bool stream) {
    Reading<GameData> reading;
    Reader in(packet);
    GameData data;
    if (stream) {
        data.header = ReadHeader(in, packet.size());
    }
    data.from = in.U32();
    data.to = in.U32();
    data.data = in.Block(static_cast<std::uint32_t>(in.left()));
    Finish(in, reading, std::move(data), packet, stream ? &WriteStreamData : &WriteDatagramData);
    return reading;
}

}  // namespace

Bytes ProviderDataOf(const PlayerAddresses& addresses) {
    Writer out;
    Write(out, addresses.stream);
    Write(out, addresses.datagram);
    return std::move(out.bytes());
}

std::optional<PlayerAddresses> AddressesOf(std::span<const std::uint8_t> provider_data) {
    if (provider_data.size() != 32) {
        return std::nullopt;
    }
    Reader in(provider_data);
    PlayerAddresses addresses;
    addresses.stream = ReadAddress(in);
    addresses.datagram = ReadAddress(in);
    return addresses;
}

const char* Describe(Refusal refusal) {
    switch (refusal) {
    case Refusal::None: return "nothing wrong";
    case Refusal::TooShort: return "ends inside a field";
    case Refusal::WrongToken: return "no provider header";
    case Refusal::WrongSize: return "the header's size is wrong";
    case Refusal::NotDirectPlay: return "no DirectPlay signature";
    case Refusal::UnknownCommand: return "a message we don't use";
    case Refusal::WrongRecordSize: return "a record's own size is wrong";
    case Refusal::WrongOffset: return "an offset points outside";
    case Refusal::WrongLength: return "a length or count is larger than the rest";
    case Refusal::WrongText: return "a text doesn't end where it should";
    }
    return "unknown";
}

PacketLength LengthOfPacket(std::span<const std::uint8_t> stream) {
    if (stream.size() < 4) {
        return {};
    }
    Reader in(stream);
    const std::uint32_t word = in.U32();
    const std::uint32_t token = word >> 20;
    const std::size_t size = word & kSizeMask;
    if (token != ProviderHeader::kFromComputer && token != ProviderHeader::kToForward &&
        token != ProviderHeader::kFromServer) {
        return {0, Refusal::WrongToken};
    }
    if (size < kHeaderSize) {
        return {0, Refusal::WrongSize};
    }
    return {size, Refusal::None};
}

bool IsMessage(std::span<const std::uint8_t> packet) {
    if (packet.size() < kHeaderSize) {
        return false;
    }
    Reader in(packet.subspan(kHeaderSize));
    return in.U32() == kSignature;  // (0 when the packet ends before)
}

Reading<Message> ReadMessage(std::span<const std::uint8_t> packet) {
    Reading<Message> reading;
    Reader in(packet);
    Message message;
    message.header = ReadHeader(in, packet.size());
    if (in.U32() != kSignature) {
        in.Refuse(Refusal::NotDirectPlay);
    }
    // The command before the dialect: CS 2.2.6 draws them the other way round, its examples in 4.1 and
    // 4.2 list them so.
    reading.command = in.U16();
    message.dialect = in.U16();
    if (in.ok() && !MakeBody(reading.command, message.body)) {
        in.Refuse(Refusal::UnknownCommand);
    }
    if (in.ok()) {
        std::visit([&in](auto& body) { Read(in, body); }, message.body);
    }
    Finish(in, reading, std::move(message), packet, &WriteMessage);
    return reading;
}

Reading<GameData> ReadStreamData(std::span<const std::uint8_t> packet) { return ReadData(packet, true); }
Reading<GameData> ReadDatagramData(std::span<const std::uint8_t> packet) { return ReadData(packet, false); }

Bytes WriteMessage(const Message& message) {
    Writer out;
    Write(out, message.header);
    out.U32(kSignature);
    std::visit(
        [&](const auto& body) {
            out.U16(static_cast<std::uint16_t>(std::decay_t<decltype(body)>::kCommand));
            out.U16(message.dialect);
            Write(out, body);
        },
        message.body);
    return Finished(out, message.header);
}

Bytes WriteStreamData(const GameData& data) {
    Writer out;
    Write(out, data.header);
    out.U32(data.from);
    out.U32(data.to);
    out.Raw(data.data);
    return Finished(out, data.header);
}

Bytes WriteDatagramData(const GameData& data) {
    Writer out;
    out.U32(data.from);
    out.U32(data.to);
    out.Raw(data.data);
    if (out.bytes().size() > kMaxPacketSize) {
        return {};
    }
    return std::move(out.bytes());
}

}  // namespace s3re::host::directplay

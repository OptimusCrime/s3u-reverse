#include "game/net/lobby_received.h"

#include "game/framework/framework_layout.h"
#include "game/net/lobby_message_handler.h"
#include "game/net/message_bytes.h"
#include "game/net/socket_address.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game::lobby::received {

namespace {

using framework::CLMGeneric;

// Sizes and offsets count from the message's header, a payload's cursor from behind it.
constexpr std::uint32_t kHeader = 4;
constexpr std::uint32_t kOneField = kHeader + 4;
constexpr std::uint32_t kTwoFields = kHeader + 8;
constexpr std::uint32_t kThreeFields = kHeader + 12;
constexpr std::uint32_t kSocketAddressBytes = 16;
constexpr std::uint32_t kPlayerFields = kTwoFields + kSocketAddressBytes;

// The ASSERTs about a message's size: it is exactly this long, or longer.
void AssertSizeIs(CLMGeneric* message, std::uint32_t size, const GameText& condition, std::int32_t line) {
    if (message->GetSize() != size) {
        LobbyAssertFailed(condition, line);
    }
}
void AssertLongerThan(CLMGeneric* message, std::uint32_t size, const GameText& condition, std::int32_t line) {
    if (message->GetSize() <= size) {
        LobbyAssertFailed(condition, line);
    }
}

std::uint32_t DwordAt(CLMGeneric* message, std::uint32_t offset) {
    std::uint32_t value;
    std::memcpy(&value, message->GetData()->CheckedAt(offset), sizeof(value));
    return value;
}
std::string TextAt(CLMGeneric* message, std::uint32_t offset) {
    return MessageAs<char>(message->GetData()->CheckedAt(offset));
}

std::string ReadText(CLMGeneric* message, std::int32_t cursor) { return message->ReadString(&cursor); }
std::uint32_t ReadDword(CLMGeneric* message, std::int32_t cursor) { return message->ReadDword(&cursor); }

SocketAddress ReadAddress(CLMGeneric* message, std::int32_t* cursor) {
    std::uint8_t sockaddr[kSocketAddressBytes];
    message->Read(sockaddr, sizeof(sockaddr), cursor);
    return SocketAddress(sockaddr);
}

// Goes through a message's lists.
class Reader {
public:
    Reader(CLMGeneric* message, std::uint32_t offset) : message_(message), offset_(offset) {}

    // (signed: the offset may pass the end)
    bool AtEnd() const { return static_cast<std::int32_t>(offset_) >= static_cast<std::int32_t>(message_->GetSize()); }
    std::string Text() {
        std::string text = TextAt(message_, offset_);
        offset_ += static_cast<std::uint32_t>(text.size()) + 1;
        return text;
    }
    std::uint32_t Dword() {
        const std::uint32_t value = DwordAt(message_, offset_);
        offset_ += sizeof(value);
        return value;
    }
    void Skip(std::uint32_t bytes) { offset_ += bytes; }
    void AssertInside(const GameText& condition, std::int32_t line) const {
        if (AtEnd()) {
            LobbyAssertFailed(condition, line);
        }
    }

private:
    CLMGeneric* message_;
    std::uint32_t offset_;
};

}  // namespace

// --- Servers, results, chat

// Each has an address and a name.
ServerDataVector ServerList::Servers() const {
    ServerDataVector servers;
    Reader reader(message_, kHeader);
    while (!reader.AtEnd()) {
        ServerData server;
        server.address = reader.Text();
        reader.AssertInside(texts::kIBelowLength, 99);
        server.name = reader.Text();
        servers.Append(server);
    }
    return servers;
}

std::uint32_t Result::Code() const {
    AssertSizeIs(message_, kTwoFields, texts::kSizeIsHeaderIntUint, 266);
    return DwordAt(message_, 4);
}
std::uint32_t Result::Value() const {
    AssertSizeIs(message_, kTwoFields, texts::kSizeIsHeaderIntUint, 274);
    return DwordAt(message_, 8);
}

std::uint32_t ChatLine::GroupId() const {
    AssertLongerThan(message_, kTwoFields, texts::kSizeAboveHeaderUintDpid, 313);
    return DwordAt(message_, 4);
}
std::uint32_t ChatLine::PlayerId() const {
    AssertLongerThan(message_, kTwoFields, texts::kSizeAboveHeaderTwoUints, 321);
    return DwordAt(message_, 8);
}
std::string ChatLine::Text() const {
    AssertLongerThan(message_, kTwoFields, texts::kSizeAboveHeaderUintDpid, 328);
    return TextAt(message_, 12);
}

std::uint32_t ChatLine2::GroupId() const { return message_->FirstDword(); }
std::uint32_t ChatLine2::PlayerId() const { return message_->DwordAt4(); }
std::uint32_t ChatLine2::Kind() const { return message_->DwordAt8(); }
std::string ChatLine2::Text() const { return ReadText(message_, 12); }

std::uint32_t ChatResponse::GroupId() const { return message_->FirstDword(); }
TextVector ChatResponse::Texts() const {
    std::int32_t cursor = 8;
    return message_->ReadTextList(&cursor);
}

// --- Players in groups

void AddedPlayer::AssertSize(std::int32_t line) const {
    AssertLongerThan(message_, kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, line);
}
std::uint32_t AddedPlayer::GroupId() const {
    AssertSize(line_);
    return DwordAt(message_, 4);
}
std::uint32_t AddedPlayer::PlayerId() const {
    AssertSize(line_ + 8);
    return DwordAt(message_, 8);
}
SocketAddress AddedPlayer::Address() const {
    AssertSize(line_ + 16);
    std::int32_t cursor = 8;
    return ReadAddress(message_, &cursor);
}
std::string AddedPlayer::Name() const {
    AssertSize(line_ + 23);
    return TextAt(message_, kPlayerFields);
}
std::int32_t AddedPlayer::BehindName() const {
    return static_cast<std::int32_t>(kPlayerFields - kHeader + Name().size() + 1);
}

// Behind the name: the second text, the clan, the clan's text, the last number.
std::string AddedPlayer2::SecondText() const { return ReadText(message_, BehindName()); }
std::uint32_t AddedPlayer2::Clan() const {
    std::int32_t cursor = BehindName();
    message_->ReadString(&cursor);
    return message_->ReadDword(&cursor);
}
std::string AddedPlayer2::ClanText() const {
    std::int32_t cursor = BehindName();
    message_->ReadString(&cursor);
    message_->ReadDword(&cursor);
    return message_->ReadString(&cursor);
}
std::uint32_t AddedPlayer3::LastNumber() const {
    std::int32_t cursor = BehindName();
    message_->ReadString(&cursor);
    message_->ReadDword(&cursor);
    message_->ReadString(&cursor);
    return message_->ReadDword(&cursor);
}

std::uint32_t RemovedPlayer::GroupId() const {
    AssertSizeIs(message_, kTwoFields, texts::kSizeIsHeaderUintDpid, 1065);
    return DwordAt(message_, 4);
}
std::uint32_t RemovedPlayer::PlayerId() const {
    AssertSizeIs(message_, kTwoFields, texts::kSizeIsHeaderTwoUints, 1073);
    return DwordAt(message_, 8);
}

// --- Groups

namespace {

// Flags of an added group.
constexpr std::uint32_t kHasRecord = 0x400;
constexpr std::uint32_t kHasData = 0x40000;  // raw-ok: a flag

constexpr std::int32_t kGroupTexts = 16;        // behind four numbers
constexpr std::int32_t kShortRecordBytes = 44;  // address, GUID, three numbers
constexpr std::int32_t kLongRecordBytes = 52;   // and two more
constexpr std::uint32_t kBehindDataSize = 8;    // the size's four bytes, and the header a cursor doesn't count

}  // namespace

std::string GroupMessage::TextNumber(int index) const {
    std::int32_t cursor = kGroupTexts;
    for (int k = 0; k < index; ++k) {
        message_->ReadString(&cursor);
    }
    return message_->ReadString(&cursor);
}
std::int32_t GroupMessage::BehindTexts() const {
    std::int32_t cursor = kGroupTexts;
    for (int k = 0; k < 3; ++k) {
        message_->ReadString(&cursor);
    }
    return cursor;
}
bool GroupMessage::Has(std::uint32_t flag) const {
    return parts_ == Parts::kAlways || (message_->DwordAt8() & flag) != 0;
}
std::int32_t GroupMessage::BehindRecord() const {
    const std::int32_t cursor = BehindTexts();
    if (!Has(kHasRecord)) {
        return cursor;
    }
    return cursor + (form_ == Form::kLongRecord ? kLongRecordBytes : kShortRecordBytes);
}

GroupRecord GroupMessage::Record() const {
    GroupRecord record;
    std::int32_t cursor = BehindTexts();
    if (Has(kHasRecord)) {
        record.address = ReadAddress(message_, &cursor);
        message_->Read(record.guid, sizeof(record.guid), &cursor);
        record.version = message_->ReadDword(&cursor);
        record.build[0] = message_->ReadDword(&cursor);
        record.build[1] = message_->ReadDword(&cursor);
        if (form_ == Form::kLongRecord) {
            record.flags = message_->ReadDword(&cursor);
            record.league = message_->ReadDword(&cursor);
        }
    }
    return record;
}
std::uint32_t GroupMessage::DataSize() const {
    const std::int32_t cursor = BehindRecord();
    return Has(kHasData) ? ReadDword(message_, cursor) : 0;
}

std::uint32_t AddedGroup::ParentId() const { return message_->FirstDword(); }
std::uint32_t AddedGroup::GroupId() const { return message_->DwordAt4(); }
std::uint32_t AddedGroup::Flags() const { return message_->DwordAt8(); }
const std::uint8_t* AddedGroup::Data() const {
    const auto offset = static_cast<std::uint32_t>(BehindRecord()) + kBehindDataSize;
    return Has(kHasData) ? message_->GetData()->CheckedAt(offset) : nullptr;
}

std::uint32_t UpdatedGroup::GroupId() const { return message_->FirstDword(); }
std::uint32_t UpdatedGroup::Changes() const { return message_->DwordAt4(); }
std::uint32_t UpdatedGroup::Flags() const { return message_->DwordAt8(); }
std::uint32_t UpdatedGroup::MaxPlayers() const { return message_->DwordAt12(); }
const std::uint8_t* UpdatedGroup::Data() const {
    const auto offset = static_cast<std::uint32_t>(BehindRecord()) + kBehindDataSize;
    const std::uint32_t size = DataSize();
    if (static_cast<std::int32_t>(message_->GetSize()) < static_cast<std::int32_t>(offset + size)) {
        LobbyAssertFailed(texts::kUserDescriptionFits, line_);
    }
    return size != 0 ? message_->GetData()->CheckedAt(offset) : nullptr;
}

std::uint32_t RemovedGroup::ParentId() const {
    AssertSizeIs(message_, kTwoFields, texts::kSizeIsHeaderTwoUints, 787);
    return DwordAt(message_, 4);
}
std::uint32_t RemovedGroup::GroupId() const {
    AssertSizeIs(message_, kTwoFields, texts::kSizeIsHeaderTwoUints, 796);
    return DwordAt(message_, 8);
}

// --- The logon

std::uint32_t OwnPlayer::Id() const {
    AssertSizeIs(message_, kOneField, texts::kDwordPayloadSize, 1095);
    return DwordAt(message_, 4);
}

std::uint32_t ClanLogon::Id() const { return message_->FirstDword(); }
std::uint32_t ClanLogon::Clan() const { return message_->DwordAt4(); }
std::string ClanLogon::Name() const { return ReadText(message_, 8); }

// --- The patch: a number, a count and that many servers, a count and that many files (a name and a number each)

namespace {

constexpr std::uint32_t kPatchServers = 8;

// The number of files, with the reader at the first one. The ASSERTs' lines: of a server, of the count.
std::uint32_t SkipToFiles(Reader& reader, std::int32_t serverLine, std::int32_t countLine) {
    for (std::uint32_t count = reader.Dword(); count != 0; --count) {
        reader.AssertInside(texts::kPosBelowSize, serverLine);
        reader.Text();
    }
    reader.AssertInside(texts::kPosBelowSize, countLine);
    return reader.Dword();
}

}  // namespace

std::uint32_t PatchInfos::Offered() const {
    AssertLongerThan(message_, kThreeFields, texts::kSizeAboveHeaderThreeUints, 1202);
    return DwordAt(message_, 4);
}
containers::SortedVector<std::string> PatchInfos::Servers() const {
    AssertLongerThan(message_, kThreeFields, texts::kSizeAboveHeaderThreeUints, 1215);
    containers::SortedVector<std::string> servers;
    Reader reader(message_, kPatchServers);
    for (std::uint32_t count = reader.Dword(); count != 0; --count) {
        servers.Insert(reader.Text());
    }
    return servers;
}
TextVector PatchInfos::Files() const {
    AssertLongerThan(message_, kThreeFields, texts::kSizeAboveHeaderThreeUints, 1237);
    TextVector files;
    Reader reader(message_, kPatchServers);
    for (std::uint32_t count = SkipToFiles(reader, 1244, 1249); count != 0; --count) {
        reader.AssertInside(texts::kPosBelowSize, 1255);
        files.Append(reader.Text());
        reader.Skip(sizeof(std::uint32_t));
    }
    return files;
}
containers::Vector<std::uint32_t> PatchInfos::Versions() const {
    AssertLongerThan(message_, kThreeFields, texts::kSizeAboveHeaderThreeUints, 1274);
    containers::Vector<std::uint32_t> versions;
    Reader reader(message_, kPatchServers);
    for (std::uint32_t count = SkipToFiles(reader, 1281, 1286); count != 0; --count) {
        reader.AssertInside(texts::kPosBelowSize, 1292);
        reader.Text();
        reader.AssertInside(texts::kPosBelowSize, 1296);
        versions.Append(reader.Dword());
    }
    return versions;
}

// --- Texts, numbers and images

std::uint32_t GroupTextIds::GroupId() const { return message_->FirstDword(); }
containers::SortedVector<std::uint32_t> GroupTextIds::Ids() const {
    constexpr std::uint32_t kFirstId = kTwoFields;  // behind the group and the count
    if (message_->GetSize() < kFirstId) {
        LobbyAssertFailed(texts::kIdListHasCount, 1337);
    }
    Reader reader(message_, 8);
    const std::uint32_t count = reader.Dword();
    if (message_->GetSize() != count * sizeof(std::uint32_t) + kFirstId) {
        LobbyAssertFailed(texts::kIdListSizeMatches, 1340);
    }
    containers::SortedVector<std::uint32_t> ids;
    for (auto left = static_cast<std::int32_t>(count); left > 0; --left) {
        ids.Insert(reader.Dword());
    }
    return ids;
}

std::uint32_t TextMessage::Id() const { return message_->FirstDword(); }
std::string TextMessage::Text() const { return ReadText(message_, 4); }
TextVector TextMessage::Arguments() const {
    std::int32_t cursor = 4;
    message_->ReadString(&cursor);
    return message_->ReadTextList(&cursor);
}

std::array<std::uint32_t, 6> ServerNumbers::Numbers() const {
    std::array<std::uint32_t, 6> numbers;
    message_->Read(numbers.data(), sizeof(numbers), nullptr);
    return numbers;
}

std::uint32_t GroupImages::GroupId() const { return message_->FirstDword(); }
ImageVector GroupImages::Images() const {
    ImageVector images;
    std::int32_t cursor = 4;
    for (auto left = static_cast<std::int32_t>(message_->ReadDword(&cursor)); left > 0; --left) {
        ImageDescription image;
        image.id = message_->ReadDword(&cursor);
        image.second = message_->ReadDword(&cursor);
        image.name = message_->ReadString(&cursor);
        images.Append(image);
    }
    return images;
}

S3RE_METHOD(0x005e1710, ServerList::Servers);
S3RE_METHOD(0x005e1e30, Result::Code);
S3RE_METHOD(0x005e2080, Result::Value);
S3RE_METHOD(0x005e22f0, ChatLine::GroupId);
S3RE_METHOD(0x005e2540, ChatLine::PlayerId);
S3RE_METHOD(0x005e2790, ChatLine::Text);
S3RE_METHOD(0x005e2b50, ChatLine2::Text);
S3RE_METHOD(0x005e2cf0, ChatResponse::Texts);
S3RE_METHOD(0x005e2e90, AddedGroup::Name);
S3RE_METHOD(0x005e2fc0, AddedGroup::Description);
S3RE_METHOD(0x005e3160, AddedGroup::Password);
S3RE_METHOD(0x005e3340, AddedGroup::Record);
S3RE_METHOD(0x005e3660, AddedGroup::DataSize);
S3RE_METHOD(0x005e3880, AddedGroup::Data);
S3RE_METHOD(0x005e3cb0, AddedGroup2::Name);
S3RE_METHOD(0x005e3de0, AddedGroup2::Description);
S3RE_METHOD(0x005e3f80, AddedGroup2::Password);
S3RE_METHOD(0x005e4160, AddedGroup2::Record);
S3RE_METHOD(0x005e44c0, AddedGroup2::DataSize);
S3RE_METHOD(0x005e46e0, AddedGroup2::Data);
S3RE_METHOD(0x005e4970, RemovedGroup::ParentId);
S3RE_METHOD(0x005e4bc0, RemovedGroup::GroupId);
S3RE_METHOD(0x005e4ed0, AddedPlayer::GroupId);
S3RE_METHOD(0x005e5120, AddedPlayer::PlayerId);
S3RE_METHOD(0x005e5370, AddedPlayer::Address);
S3RE_METHOD(0x005e55f0, AddedPlayer::Name);
S3RE_METHOD(0x005e5940, AddedPlayer2::GroupId);
S3RE_METHOD(0x005e5b90, AddedPlayer2::PlayerId);
S3RE_METHOD(0x005e5de0, AddedPlayer2::Address);
S3RE_METHOD(0x005e6060, AddedPlayer2::Name);
S3RE_METHOD(0x005e63b0, AddedPlayer2::SecondText);
S3RE_METHOD(0x005e6550, AddedPlayer2::Clan);
S3RE_METHOD(0x005e6740, AddedPlayer2::ClanText);
S3RE_METHOD(0x005e6920, AddedPlayer3::GroupId);
S3RE_METHOD(0x005e6b70, AddedPlayer3::PlayerId);
S3RE_METHOD(0x005e6dc0, AddedPlayer3::Address);
S3RE_METHOD(0x005e7040, AddedPlayer3::Name);
S3RE_METHOD(0x005e7390, AddedPlayer3::SecondText);
S3RE_METHOD(0x005e7530, AddedPlayer3::Clan);
S3RE_METHOD(0x005e7720, AddedPlayer3::ClanText);
S3RE_METHOD(0x005e7900, AddedPlayer3::LastNumber);
S3RE_METHOD(0x005e7b60, RemovedPlayer::GroupId);
S3RE_METHOD(0x005e7db0, RemovedPlayer::PlayerId);
S3RE_METHOD(0x005e8000, OwnPlayer::Id);
S3RE_METHOD(0x005e8250, ClanLogon::Name);
S3RE_METHOD(0x005e83f0, PatchInfos::Offered);
S3RE_METHOD(0x005e8640, PatchInfos::Servers);
S3RE_METHOD(0x005e8a40, PatchInfos::Files);
S3RE_METHOD(0x005e9220, PatchInfos::Versions);
S3RE_METHOD(0x005e9b70, GroupTextIds::Ids);
S3RE_METHOD(0x005e9fc0, TextMessage::Text);
S3RE_METHOD(0x005ea0f0, TextMessage::Arguments);
S3RE_METHOD(0x005ea450, UpdatedGroup::Name);
S3RE_METHOD(0x005ea580, UpdatedGroup::Description);
S3RE_METHOD(0x005ea720, UpdatedGroup::Password);
S3RE_METHOD(0x005ea900, UpdatedGroup::Record);
S3RE_METHOD(0x005eac10, UpdatedGroup::DataSize);
S3RE_METHOD(0x005eae00, UpdatedGroup::Data);
S3RE_METHOD(0x005eb1c0, UpdatedGroup2::Name);
S3RE_METHOD(0x005eb2f0, UpdatedGroup2::Description);
S3RE_METHOD(0x005eb490, UpdatedGroup2::Password);
S3RE_METHOD(0x005eb670, UpdatedGroup2::Record);
S3RE_METHOD(0x005eb9c0, UpdatedGroup2::DataSize);
S3RE_METHOD(0x005ebbb0, UpdatedGroup2::Data);
S3RE_METHOD(0x005ebf10, ServerNumbers::Numbers);
S3RE_METHOD(0x005ec000, GroupImages::Images);

}  // namespace s3re::game::lobby::received

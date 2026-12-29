// The lists in the lobby server's messages (Dirk\lobby.cpp): texts, ids,
// images and servers.

#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_fields.h"
#include "game/net/lobby_message_reader.h"
#include "game/texts.h"
#include "msvc6/string.h"
#include "registration.h"
#include "watcom/value_vector.h"

#include <cstdint>

namespace s3re::game {

namespace {

using lobby_message::Reader;
using msvc6::String;

constexpr std::int32_t kFirstField = 4;  // behind the message's header

// The index server's patch infos: a header with a count, that many texts,
// then a count and that many entries of a text and a number.
constexpr std::uint32_t kPatchInfosHeader = 16;  // the smallest message
constexpr std::uint32_t kPatchInfosFirstList = 8;

void AssertPatchInfosSize(framework::CLMGeneric* message, std::int32_t line) {
    if (message->GetSize() <= kPatchInfosHeader) {
        lobby_message::Fail(texts::kSizeAboveHeaderThreeUints, line);
    }
}
void AssertInside(const Reader& reader, std::int32_t line) {
    if (reader.AtEnd()) {
        lobby_message::Fail(texts::kPosBelowSize, line);
    }
}
// The number of entries, with the reader at the first one.
std::uint32_t SkipToEntries(Reader& reader, std::int32_t textLine, std::int32_t countLine) {
    for (std::uint32_t count = reader.Dword(); count != 0; --count) {
        AssertInside(reader, textLine);
        reader.Text();
    }
    AssertInside(reader, countLine);
    return reader.Dword();
}

constexpr std::int32_t kServersSizeLine = 1215;
constexpr std::int32_t kFilesSizeLine = 1237;
constexpr std::int32_t kFilesSkipLine = 1244;
constexpr std::int32_t kFilesCountLine = 1249;
constexpr std::int32_t kFilesEntryLine = 1255;
constexpr std::int32_t kVersionsSizeLine = 1274;
constexpr std::int32_t kVersionsSkipLine = 1281;
constexpr std::int32_t kVersionsCountLine = 1286;
constexpr std::int32_t kVersionsEntryLine = 1292;
constexpr std::int32_t kVersionsValueLine = 1296;

constexpr std::int32_t kServerInsideLine = 99;

constexpr std::uint32_t kIdCount = 8;
constexpr std::uint32_t kFirstId = 12;
constexpr std::int32_t kIdsHasCountLine = 1337;
constexpr std::int32_t kIdsSizeLine = 1340;

}  // namespace

// Purpose: the FTP servers of the patch the index server offers.
watcom::WCValSortedVector<String> Lobby_CLMMessage18_GetSortedTexts(framework::CLMGeneric* message) {
    AssertPatchInfosSize(message, kServersSizeLine);
    watcom::WCValSortedVector<String> servers;
    Reader reader(message, kPatchInfosFirstList);
    for (std::uint32_t count = reader.Dword(); count != 0; --count) {
        servers.Insert(reader.Text());
    }
    return servers;
}

// Purpose: the patch's files.
lobby::TextVector Lobby_CLMMessage18_GetEntryTexts(framework::CLMGeneric* message) {
    AssertPatchInfosSize(message, kFilesSizeLine);
    lobby::TextVector files;
    Reader reader(message, kPatchInfosFirstList);
    for (std::uint32_t count = SkipToEntries(reader, kFilesSkipLine, kFilesCountLine); count != 0; --count) {
        AssertInside(reader, kFilesEntryLine);
        files.Append(reader.Text());
        reader.Skip(sizeof(std::uint32_t));
    }
    return files;
}

// Purpose: the number of each of the patch's files (probably its version).
watcom::WCValOrderedVector<std::uint32_t> Lobby_CLMMessage18_GetEntryIds(framework::CLMGeneric* message) {
    AssertPatchInfosSize(message, kVersionsSizeLine);
    watcom::WCValOrderedVector<std::uint32_t> versions;
    Reader reader(message, kPatchInfosFirstList);
    for (std::uint32_t count = SkipToEntries(reader, kVersionsSkipLine, kVersionsCountLine); count != 0; --count) {
        AssertInside(reader, kVersionsEntryLine);
        reader.Text();
        AssertInside(reader, kVersionsValueLine);
        versions.Append(reader.Dword());
    }
    return versions;
}

// Purpose: the lobby servers a server list message names (each an address
// and a name).
lobby::ServerDataVector Lobby_CLMLobbyServerList_GetServers(framework::CLMGeneric* message) {
    lobby::ServerDataVector servers;
    Reader reader(message, kFirstField);
    while (!reader.AtEnd()) {
        lobby::ServerData server;
        server.address = reader.Text();
        if (reader.AtEnd()) {
            lobby_message::Fail(texts::kIBelowLength, kServerInsideLine);
        }
        server.name = reader.Text();
        servers.Append(server);
    }
    return servers;
}

// Purpose: the ids of a group's texts.
watcom::WCValSortedVector<std::uint32_t> Lobby_CLMIdList_GetIds(framework::CLMGeneric* message) {
    if (message->GetSize() < kFirstId) {
        lobby_message::Fail(texts::kIdListHasCount, kIdsHasCountLine);
    }
    Reader reader(message, kIdCount);
    const std::uint32_t count = reader.Dword();
    if (message->GetSize() != count * sizeof(std::uint32_t) + kFirstId) {
        lobby_message::Fail(texts::kIdListSizeMatches, kIdsSizeLine);
    }
    watcom::WCValSortedVector<std::uint32_t> ids;
    for (auto left = static_cast<std::int32_t>(count); left > 0; --left) {
        ids.Insert(reader.Dword());
    }
    return ids;
}

// Purpose: a counted list of texts in a lobby message at the cursor (a
// dword count, then the texts).
lobby::TextVector framework::CLMGeneric::ReadTextList(std::int32_t* cursor) {
    lobby::TextVector texts;
    for (auto left = static_cast<std::int32_t>(ReadDword(cursor)); left > 0; --left) {
        String text;
        ReadString(&text, cursor);
        texts.Append(text);
    }
    return texts;
}

// Purpose: the texts of a chat response.
lobby::TextVector Lobby_CLMMessage35_GetTexts(framework::CLMGeneric* message) {
    std::int32_t cursor = 2 * kFirstField;
    return message->ReadTextList(&cursor);
}

// Purpose: a text's arguments (the list behind the message's first text).
lobby::TextVector Lobby_CLMTextList_GetTextList(framework::CLMGeneric* message) {
    String first;
    Lobby_CLMMessage21_GetText(message, &first);
    std::int32_t cursor = kFirstField + static_cast<std::int32_t>(first.len) + 1;
    return message->ReadTextList(&cursor);
}

// Purpose: Reads the lobby server's image list (per image two values and
// a name, probably the images the lobby can show) out of its reply message.
lobby::ImageVector Lobby_CLMImageList_GetImageList(framework::CLMGeneric* message) {
    lobby::ImageVector images;
    std::int32_t cursor = kFirstField;
    for (auto left = static_cast<std::int32_t>(message->ReadDword(&cursor)); left > 0; --left) {
        lobby::ImageDescription image;
        image.id = message->ReadDword(&cursor);
        image.second = message->ReadDword(&cursor);
        message->ReadString(&image.name, &cursor);
        images.Append(image);
    }
    return images;
}

S3RE_FUNCTION(0x005e1710, Lobby_CLMLobbyServerList_GetServers);
S3RE_FUNCTION(0x005e2cf0, Lobby_CLMMessage35_GetTexts);
S3RE_FUNCTION(0x005e8640, Lobby_CLMMessage18_GetSortedTexts);
S3RE_FUNCTION(0x005e8a40, Lobby_CLMMessage18_GetEntryTexts);
S3RE_FUNCTION(0x005e9220, Lobby_CLMMessage18_GetEntryIds);
S3RE_FUNCTION(0x005e9b70, Lobby_CLMIdList_GetIds);
S3RE_FUNCTION(0x005ea0f0, Lobby_CLMTextList_GetTextList);
S3RE_FUNCTION(0x005ec000, Lobby_CLMImageList_GetImageList);
S3RE_METHOD(0x00602e40, framework::CLMGeneric::ReadTextList);

}  // namespace s3re::game

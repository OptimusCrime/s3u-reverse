#pragma once

// The lobby server's messages as they arrive, each read field by field (Dirk\Lobby.cpp). A message is a four-byte header
// (id, 0, size word), then the payload; the ones that go out are built in lobby_message_classes.h. A message that is too
// short, or of the wrong length, throws the lobby's data error.

#include "containers/vector.h"
#include "game/net/lobby_client_layout.h"

#include <array>
#include <cstdint>
#include <string>

namespace s3re::game::framework {
struct CLMGeneric;
}  // namespace s3re::game::framework

namespace s3re::game::lobby::received {

class Message {
public:
    explicit Message(framework::CLMGeneric* message) : message_(message) {}

protected:
    framework::CLMGeneric* message_;
};

// 6: the lobby servers there are.
struct ServerList : Message {
    using Message::Message;
    ServerDataVector Servers() const;
};

// 9: how a request ended.
struct Result : Message {
    using Message::Message;
    std::uint32_t Code() const;
    std::uint32_t Value() const;  // (a player, for a private chat)
};

// 11: a line of chat.
struct ChatLine : Message {
    using Message::Message;
    std::uint32_t GroupId() const;  // (0: a private chat)
    std::uint32_t PlayerId() const;
    std::uint32_t Kind() const { return 0; }
    std::string Text() const;
};
// 30: the same with one more field.
struct ChatLine2 : Message {
    using Message::Message;
    std::uint32_t GroupId() const;
    std::uint32_t PlayerId() const;
    std::uint32_t Kind() const;
    std::string Text() const;
};
// 35: the answer to a chat command.
struct ChatResponse : Message {
    using Message::Message;
    std::uint32_t GroupId() const;
    TextVector Texts() const;
};

// 12: a player came into a group.
class AddedPlayer : public Message {
public:
    explicit AddedPlayer(framework::CLMGeneric* message) : AddedPlayer(message, 823) {}
    std::uint32_t GroupId() const;
    std::uint32_t PlayerId() const;
    SocketAddress Address() const;
    std::string Name() const;

protected:
    // `line`: of its first ASSERT, for the error's text.
    AddedPlayer(framework::CLMGeneric* message, std::int32_t line) : Message(message), line_(line) {}
    // Where the payload goes on behind the name.
    std::int32_t BehindName() const;

private:
    void AssertSize(std::int32_t line) const;

    std::int32_t line_;
};
// 37: the same with the player's clan.
class AddedPlayer2 : public AddedPlayer {
public:
    explicit AddedPlayer2(framework::CLMGeneric* message) : AddedPlayer(message, 879) {}
    std::string SecondText() const;  // (nobody reads it)
    std::uint32_t Clan() const;
    std::string ClanText() const;

protected:
    using AddedPlayer::AddedPlayer;
};
// 38: and with one more number.
class AddedPlayer3 : public AddedPlayer2 {
public:
    explicit AddedPlayer3(framework::CLMGeneric* message) : AddedPlayer2(message, 948) {}
    std::uint32_t LastNumber() const;
};
// 13: a player left a group.
struct RemovedPlayer : Message {
    using Message::Message;
    std::uint32_t GroupId() const;
    std::uint32_t PlayerId() const;
};

// What the messages about a group have in common: three texts, then the group's record (who hosts the game), then the
// data its owner gave it.
class GroupMessage : public Message {
public:
    std::string Name() const { return TextNumber(0); }
    std::string Description() const { return TextNumber(1); }
    std::string Password() const { return TextNumber(2); }
    GroupRecord Record() const;  // (empty if there is none)
    std::uint32_t DataSize() const;

protected:
    // Whether the record has flags and a league, and whether record and data are always there or only if the group's
    // flags say so.
    enum class Form { kShortRecord, kLongRecord };
    enum class Parts { kByFlags, kAlways };
    GroupMessage(framework::CLMGeneric* message, Form form, Parts parts)
        : Message(message), form_(form), parts_(parts) {}

    std::string TextNumber(int index) const;
    bool Has(std::uint32_t flag) const;
    std::int32_t BehindTexts() const;
    std::int32_t BehindRecord() const;

private:
    Form form_;
    Parts parts_;
};
// 15 and 32 (with the long record): a group was added, or a player opens a private chat.
class AddedGroup : public GroupMessage {
public:
    explicit AddedGroup(framework::CLMGeneric* message) : AddedGroup(message, Form::kShortRecord) {}
    std::uint32_t ParentId() const;
    std::uint32_t GroupId() const;
    std::uint32_t Flags() const;
    const std::uint8_t* Data() const;  // (null: none)

protected:
    AddedGroup(framework::CLMGeneric* message, Form form) : GroupMessage(message, form, Parts::kByFlags) {}
};
class AddedGroup2 : public AddedGroup {
public:
    explicit AddedGroup2(framework::CLMGeneric* message) : AddedGroup(message, Form::kLongRecord) {}
};
// 25 and 33 (with the long record): a group changed.
class UpdatedGroup : public GroupMessage {
public:
    explicit UpdatedGroup(framework::CLMGeneric* message) : UpdatedGroup(message, Form::kShortRecord, 1603) {}
    std::uint32_t GroupId() const;
    std::uint32_t Changes() const;  // which fields are new
    std::uint32_t Flags() const;
    std::uint32_t MaxPlayers() const;
    const std::uint8_t* Data() const;  // (null: none)

protected:
    UpdatedGroup(framework::CLMGeneric* message, Form form, std::int32_t line)
        : GroupMessage(message, form, Parts::kAlways), line_(line) {}

private:
    std::int32_t line_;
};
class UpdatedGroup2 : public UpdatedGroup {
public:
    explicit UpdatedGroup2(framework::CLMGeneric* message) : UpdatedGroup(message, Form::kLongRecord, 1709) {}
};
// 16: a group was removed from another.
struct RemovedGroup : Message {
    using Message::Message;
    std::uint32_t ParentId() const;
    std::uint32_t GroupId() const;
};

// 14: the logon's answer with our own player.
struct OwnPlayer : Message {
    using Message::Message;
    std::uint32_t Id() const;
};
// 36: the clan server's.
struct ClanLogon : Message {
    using Message::Message;
    std::uint32_t Id() const;
    std::uint32_t Clan() const;
    std::string Name() const;
};

// 18: the index server's patch.
struct PatchInfos : Message {
    using Message::Message;
    std::uint32_t Offered() const;
    containers::SortedVector<std::string> Servers() const;  // for FTP
    TextVector Files() const;
    containers::Vector<std::uint32_t> Versions() const;  // (probably) of each file
};

// 20: the ids of a group's texts.
struct GroupTextIds : Message {
    using Message::Message;
    std::uint32_t GroupId() const;
    containers::SortedVector<std::uint32_t> Ids() const;
};
// 21: a text the client asked for.
struct TextMessage : Message {
    using Message::Message;
    std::uint32_t Id() const;
    std::string Text() const;
    TextVector Arguments() const;
};
// 27: numbers of the lobby (players, games, ...; probably).
struct ServerNumbers : Message {
    using Message::Message;
    std::array<std::uint32_t, 6> Numbers() const;
};
// 28: a group's images.
struct GroupImages : Message {
    using Message::Message;
    std::uint32_t GroupId() const;
    ImageVector Images() const;
};

}  // namespace s3re::game::lobby::received

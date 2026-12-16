#pragma once

// The lobby client's records (Dirk\lobbyclient.cpp; RTTI names
// LobbyClient::CLobbyClient, CPlayer, CGroup, CChatMessage, CPrivateChat,
// LobbyClient::priv::CLobbySession). Only the fields our code touches are
// named; the rest is padding with its offset. Evidence: the constructors
// (0x5d9e20 CPlayer, 0x5da750 CGroup, 0x5dc1e0 CChatMessage, 0x5dc4e0
// CPrivateChat) and the accessors in lobby_client_records.cpp.

#include "game/class_types.h"
#include "game/framework/thread_layout.h"
#include "game/net/socket_address.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {
struct CCriticalSection;
}

namespace s3re::game::framework {
struct CCriticalSection;
}
namespace s3re::game::lobby {
struct LobbySession;
struct HelperThread;
}
namespace s3re::game::lobby_protocol {
struct LobbyProtocol;
}

namespace s3re::game::lobby {

#pragma pack(push, 1)

// CStatusMessage (RTTI: the element of the session's WCQueue): what the
// lobby connection reports. 0x5dc820 sets the fields, 0x5dc840 compares
// them, 0x5e1190 copies them into a list node.
struct StatusMessage {
    std::uint32_t kind;   // +0x00 1 a group request answered, 2 a group closed, 6 disconnected
    std::uint32_t value;  // +0x04 kind 1: 0 = it failed; 6: the reason (ReportConnectionError 0x5c4fe0)
    std::uint32_t id;     // +0x08 kinds 1 and 2: the group; 6: an error code

    // Shared members (game/net/lobby_group_access.h).
    std::uint32_t GetKind() const;
    std::uint32_t GetValue() const;
    std::uint32_t GetId() const;
};
static_assert(sizeof(StatusMessage) == 0x0c);

// A node of the Watcom singly linked value list that holds status messages
// (WCValSList; built by 0x5e0c80, constructor 0x5e1190): the link, then
// the value.
struct StatusMessageNode {
    std::uint32_t next;  // +0x00
    StatusMessage value;        // +0x04
};
static_assert(sizeof(StatusMessageNode) == 0x10);


// A group record (CGroupInfo; CGroupEntry adds +0x40, +0x44), as far as the
// lobby message constructors read it (net/lobby_messages.cpp; in this
// header so that callers can declare those constructors).

// LobbyClient::CPlayer (0x54 bytes; vtable 0x65d230).
struct Player {
    std::uint32_t vtable;        // +0x00
    std::uint32_t id;            // +0x04 (the comparisons use it)
    std::uint32_t clan;          // +0x08 probably the clan's id, 0 = none (the game setup shows the clan button)
    msvc6::String name;          // +0x0c
    msvc6::String text1c;        // +0x1c
    std::uint8_t address[0x24];  // +0x2c a lobby address record (constructor 0x5ec9f0)
    std::uint32_t unk50;         // +0x50

    // With typed arguments (game/net/lobby_group_access.h).
    std::uint32_t GetId() const;
    std::uint32_t GetClan() const;
    bool IsSame(const Player* other) const;

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::lobby::Player* Assign(const s3re::game::lobby::Player* other);
    std::uint32_t Construct();
    std::uint32_t ConstructWithId(std::uint32_t id);
    s3re::game::lobby::Player* Copy(const s3re::game::lobby::Player* other);
    std::uint32_t Destroy();
    std::uint32_t GetAddress();
    std::uint32_t GetName(std::uint32_t result);
    std::uint32_t GetUnk50();
    // </generated methods>
};
static_assert(sizeof(Player) == 0x54);
static_assert(offsetof(Player, address) == 0x2c);
static_assert(offsetof(Player, unk50) == 0x50);

struct Group;
struct ChatMessage;
struct Player;
struct PrivateChat;

// A Watcom vector of CGroup (WCValSortedVector / WCValOrderedVector).
struct GroupVector : watcom::VectorBase {
    Group* Elements() const;
    std::uint32_t FixIndex(std::uint32_t index);
    std::uint32_t BareResize(std::uint32_t n);
    std::uint32_t Resize(std::uint32_t n);
    std::uint32_t Assign(const GroupVector* from);
    std::uint32_t InsertAt(std::uint32_t index, const Group* value);
    std::uint32_t RemoveAt(std::uint32_t index);
    std::uint32_t CopyFound(const Group* value, Group* result);  // *result = the element equal to *value
};
static_assert(sizeof(GroupVector) == 0x1c);

// A Watcom vector of CChatMessage.
struct ChatMessageVector : watcom::VectorBase {
    ChatMessage* Elements() const;
    std::uint32_t FixIndex(std::uint32_t index);
    std::uint32_t BareResize(std::uint32_t n);
    std::uint32_t Resize(std::uint32_t n);
    std::uint32_t CopyPart(const ChatMessageVector* from);
    std::uint32_t Assign(const ChatMessageVector* from);
};
static_assert(sizeof(ChatMessageVector) == 0x1c);

// Watcom vectors of CPlayer and of CPrivateChat.
struct PlayerVector : watcom::VectorBase {
    Player* Elements() const;
    std::uint32_t FixIndex(std::uint32_t index);
    std::uint32_t Resize(std::uint32_t n);
    std::uint32_t Assign(const PlayerVector* from);
};
struct PrivateChatVector : watcom::VectorBase {
    PrivateChat* Elements() const;
    std::uint32_t FixIndex(std::uint32_t index);
    std::uint32_t Resize(std::uint32_t n);
    std::uint32_t Assign(const PrivateChatVector* from);
};

struct GroupRecord {
    SocketAddress address;
    std::uint8_t guid[16];       // +0x24
    std::uint32_t version;       // +0x34 100 * major + minor
    std::uint32_t build[2];      // +0x38 as g_buildInfo
    std::uint32_t flags;         // +0x40 (CGroupEntry) bit 0: probably running or full
    std::uint32_t league;        // +0x44 (CGroupEntry) 0 none, 1 league, 2 clan league

    // By hand (game/net/lobby_group_access.h).
    const GroupRecord* ConstructEntry();  // Lobby::CGroupEntry's constructor
    const GroupRecord* ConstructInfo();   // Lobby::CGroupInfo's (+0x40 and +0x44 untouched)
};
static_assert(sizeof(GroupRecord) == 0x48);

// CImageDescription: a picture the lobby server offers (its banner).
struct ImageDescription {
    std::uint32_t id;       // +0x00 0 = none
    std::uint32_t second;   // +0x04 probably its version
    msvc6::String name;     // +0x08 the file on the FTP server
};
static_assert(sizeof(ImageDescription) == 0x18);

// LobbyClient::CGroup (0x11c bytes; vtable 0x65d238).
struct Group {
    std::uint32_t vtable;             // +0x00
    std::uint32_t id;                 // +0x04 (operator< 0x5db570 orders by it)
    msvc6::String name;               // +0x08
    msvc6::String description;        // +0x18 one with a password starts with "(user) "
    std::uint8_t joined;              // +0x28 probably: the client is in the group
    std::uint8_t pad29[3];            // +0x29
    std::uint32_t flags;              // +0x2c 0x400 password, 0x1000 probably open, ...
    GroupRecord entry;                // +0x30 CGroupEntry: the address, game and build
    std::uint32_t player_count;       // +0x78 the count the server told, used while players is empty
    std::uint32_t max_players;        // +0x7c
    std::uint32_t settings80;         // +0x80 bit 0: the dialogs show it in another colour
    std::uint32_t server_numbers[6];  // +0x84 the server's statistics (constructor 0x5ec1e0)
    PlayerVector players;             // +0x9c (vtable 0x657058)
    GroupVector groups;               // +0xb8 the groups inside this one (vtable 0x65707c)
    watcom::VectorBase text_ids;      // +0xd4 WCValSortedVector<unsigned>, the ids of its texts
    std::uint8_t blockF0[0x10];       // +0xf0 a Lobby::CMemoryBlock
    watcom::VectorBase images;        // +0x100 WCValOrderedVector<CImageDescription> (vtable 0x65d240)

    // With typed arguments.
    const Group* ConstructFull(std::uint32_t id, std::uint32_t unk28, const msvc6::String* name,
                               const msvc6::String* text, std::uint32_t flags, const GroupRecord* entry,
                               std::uint32_t data, std::uint32_t size);
    // Shared members (game/net/lobby_group_access.h).
    const Group* ConstructDefault();  // Construct; the original passes its result on
    std::uint32_t IsValidEax() const;
    bool IsValid() const;
    std::uint32_t IsSameEax(const Group* other) const;
    bool IsSame(const Group* other) const;
    std::uint32_t GetId() const;
    std::uint32_t GetFlags() const;
    bool IsJoined() const;

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t AddVisibleGroup(std::uint32_t group);
    s3re::game::lobby::Group* Assign(const s3re::game::lobby::Group* other);
    std::uint32_t AssignTextIds(std::uint32_t other);
    std::uint32_t Clear();
    s3re::game::lobby::Group* Construct();
    s3re::game::lobby::Group* ConstructFull(std::uint32_t id, std::uint32_t unk28, std::uint32_t name, std::uint32_t text, std::uint32_t unk2c, std::uint32_t entry, std::uint32_t data, std::uint32_t size);
    s3re::game::lobby::Group* Copy(const s3re::game::lobby::Group* other);
    std::uint32_t Destroy();
    s3re::msvc6::String* GetAddressText(s3re::msvc6::String* result);
    std::uint32_t GetFlag80();
    s3re::game::lobby::GroupVector* GetGroups();
    std::uint32_t GetGuid(std::uint32_t result);
    s3re::watcom::VectorBase* GetImages();
    std::uint32_t GetName(std::uint32_t result);
    std::uint32_t GetPlayerCount();
    s3re::game::lobby::PlayerVector* GetPlayers();
    std::uint32_t GetServerNumbers(std::uint32_t result);
    std::uint32_t GetText(std::uint32_t result);
    s3re::watcom::VectorBase* GetTextIds();
    std::uint32_t InsertVector9c(std::uint32_t value);
    std::uint32_t Less(std::uint32_t other);
    std::uint32_t RemovePlayer(std::uint32_t player);
    void SetBlock84(std::uint32_t source);
    std::uint32_t SetPlayerCounts(std::uint32_t a, std::uint32_t b, std::uint32_t c);
    void SetVector100(std::uint32_t other);
    // </generated methods>
};
static_assert(sizeof(Group) == 0x11c);
static_assert(offsetof(Group, entry) == 0x30);
static_assert(offsetof(Group, player_count) == 0x78);
static_assert(offsetof(Group, server_numbers) == 0x84);
static_assert(offsetof(Group, players) == 0x9c);
static_assert(offsetof(Group, players.length) == 0xb0);
static_assert(offsetof(Group, groups) == 0xb8);
static_assert(offsetof(Group, text_ids) == 0xd4);
static_assert(offsetof(Group, images) == 0x100);

// LobbyClient::CChatMessage (0x20 bytes; vtable 0x657184).
struct ChatMessage {
    std::uint32_t vtable;  // +0x00
    std::uint32_t unk04;   // +0x04
    std::uint32_t unk08;   // +0x08
    msvc6::String text;    // +0x0c
    std::uint32_t unk1c;   // +0x1c

    // Shared members (game/net/lobby_group_access.h).
    std::uint32_t GetMember4() const;
    std::uint32_t GetMember8() const;

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::lobby::ChatMessage* Construct();
    std::uint32_t ConstructFull(std::uint32_t unk04, std::uint32_t unk08, const s3re::msvc6::String* text, std::uint32_t unk1c);
    std::uint32_t Destroy();
    std::uint32_t Equal(std::uint32_t other);
    std::uint32_t GetUnk1c();
    // </generated methods>
};
static_assert(sizeof(ChatMessage) == 0x20);

// LobbyClient::CPrivateChat (0x17c bytes; vtable 0x65d27c): a group, the
// partner and three fields.
struct PrivateChat {
    std::uint32_t vtable;  // +0x000
    Group group;           // +0x004
    Player partner;        // +0x120
    std::uint8_t flag174;  // +0x174 set by 0x5dc800, read by 0x5dc750
    std::uint8_t flag175;  // +0x175
    std::uint8_t pad176[2];
    std::uint32_t unk178;  // +0x178

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::lobby::PrivateChat* Assign(const s3re::game::lobby::PrivateChat* other);
    std::uint32_t Construct();
    std::uint32_t ConstructFrom(const s3re::game::lobby::Group* group, const s3re::game::lobby::Player* partner, std::uint32_t value178, std::uint32_t flag175);
    std::uint32_t ConstructWithId(std::uint32_t id);
    std::uint32_t Copy(const s3re::game::lobby::PrivateChat* other);
    std::uint32_t Destroy();
    std::uint32_t Equal(std::uint32_t other);
    std::uint32_t GetPartner();
    std::uint32_t GetUnk178Address();
    std::uint32_t IsFlag174();
    void SetFlag174();
    // </generated methods>
};
static_assert(sizeof(PrivateChat) == 0x17c);
static_assert(offsetof(PrivateChat, partner) == 0x120);
static_assert(offsetof(PrivateChat, flag174) == 0x174);
static_assert(offsetof(PrivateChat, unk178) == 0x178);

// LobbyClient::CLobbyClient (the part our code touches).
struct LobbyClient {
    std::uint32_t vtable;     // +0x00
    std::uint32_t session;    // +0x04 the LobbyClient::priv::CLobbySession (0 when none)
    std::uint8_t vector08[0x1c];  // +0x08 handed to a new session (CLobbySession::SetVector60)
    std::uint8_t servers[0x1c];    // +0x24 a Watcom vector of CLobbyServer (0x20 bytes; length at +0x38)
    std::uint8_t addresses[0x1c];  // +0x40 WCValOrderedVector<CSocketAddress> (length at +0x54)
    std::uint8_t unk5c[0x10];
    std::uint8_t logon6c[0x10];    // +0x6c passed to CLobbySession::Logon (by LogonToServer 0x5dd090)
    std::uint32_t loginArg;   // +0x7c the second argument of the last GetPatchInfos (0x5dcc70)
    std::uint8_t logon80[0x10];    // +0x80 passed to Logon
    std::uint8_t logon90[0x10];    // +0x90 passed to Logon
    msvc6::String serverName;      // +0xa0 the server LogonToServer was given
    std::uint8_t loggedIn;    // +0xb0 cleared by Logout (0x5dd380)
    std::uint8_t unkB1;       // +0xb1 cleared with it by NewSession (0x5dcbd0); set while LogonToServer runs

    // With typed arguments (game/net/lobby_group_access.h).
    std::uint32_t OpenPrivateChat(const Group* group, const Player* partner, std::uint32_t waiting);
    std::uint32_t SendPrivateChatMessage(const PrivateChat* chat, const msvc6::String* text);

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t AnswerPrivateChat(std::uint32_t a0, std::uint32_t a1);
    std::uint32_t ClosePrivateChat(std::uint32_t a0);
    std::uint32_t CreateGameGroup(const s3re::game::lobby::Group* parent, const s3re::msvc6::String* name, const s3re::msvc6::String* description, std::uint32_t flags, const s3re::msvc6::String* password, std::uint32_t a5, std::uint32_t guid, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10, std::uint32_t a11, std::uint32_t a12, std::uint32_t a13);
    std::uint32_t CreateGroup(const s3re::game::lobby::Group* group, const s3re::game::lobby::Group* parent);
    std::uint32_t Destroy();
    std::uint32_t Forward_5cba60(std::uint32_t a0);
    s3re::game::lobby::GroupVector* GetGroups(s3re::game::lobby::GroupVector* result);
    s3re::game::lobby::Player* GetOwnPlayer(s3re::game::lobby::Player* result);
    std::uint32_t GetPatchInfos(std::uint32_t a0, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6);
    std::uint32_t GetPrivateChats(std::uint32_t result);
    std::uint32_t GetTextMessage(std::uint32_t id, s3re::msvc6::String* text, s3re::watcom::VectorBase* arguments);
    std::uint32_t IsLoggedIn();
    std::uint32_t JoinGroup(const s3re::game::lobby::Group* group, const s3re::msvc6::String* password);
    std::uint32_t LeaveGroup(const s3re::game::lobby::Group* group);
    std::uint32_t Logout();
    std::uint32_t NewSession();
    std::uint32_t OpenPrivateChat(std::uint32_t a0, std::uint32_t a1, std::uint32_t a2);
    std::uint32_t RemoveGroup(const s3re::game::lobby::Group* group, const s3re::game::lobby::Group* parent);
    std::uint32_t SendChatMessage(const s3re::game::lobby::Group* group, const s3re::msvc6::String* text);
    std::uint32_t SendGameStatus(const s3re::game::lobby::Group* game, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
    std::uint32_t SendPrivateChatMessage(std::uint32_t a0, std::uint32_t a1);
    void SetTexts(const s3re::msvc6::String* a, const s3re::msvc6::String* b, const s3re::msvc6::String* c);
    s3re::game::lobby::ChatMessageVector* TakeChatMessages(s3re::game::lobby::ChatMessageVector* result);
    std::uint32_t TakeStatusMessage(s3re::game::lobby::StatusMessage* message);
    std::uint32_t UpdateGroup(const s3re::game::lobby::Group* group, std::uint32_t changes, const s3re::msvc6::String* a2, const s3re::msvc6::String* a3, const s3re::msvc6::String* a4, std::uint32_t flags, std::uint32_t a6, const s3re::game::lobby::GroupRecord* info, std::uint32_t data, std::uint32_t size);
    // </generated methods>
};
static_assert(offsetof(LobbyClient, servers) == 0x24);
static_assert(offsetof(LobbyClient, addresses) == 0x40);
static_assert(offsetof(LobbyClient, logon6c) == 0x6c);
static_assert(offsetof(LobbyClient, serverName) == 0xa0);
static_assert(offsetof(LobbyClient, session) == 0x04);
static_assert(offsetof(LobbyClient, loginArg) == 0x7c);
static_assert(offsetof(LobbyClient, loggedIn) == 0xb0);

// LobbyClient::priv::CLobbySession (the part our code touches).
struct LobbySession {
    std::uint32_t vtable;         // +0x00 (0x65d0c4)
    std::uint8_t unk04[0x44];     // +0x04 the Lobby::CUDPSession part
    std::uint32_t vtable48;       // +0x48 the Lobby::CLMMessageHandler base's (0x65d01c)
    s3re::game::framework::CCriticalSection* lock;           // +0x4c the critical section the members lock (Win32::CLock 0x60da00)
    s3re::game::lobby::HelperThread* helperThread;  // +0x50 its LobbyClient::priv::CHelperThread (constructor 0x5c4930)
    s3re::game::lobby_protocol::LobbyProtocol* connection;     // +0x54 the server connection (0x6091c0 is called on it)
    std::uint32_t connectionArg;  // +0x58 passed with it
    std::uint32_t ownPlayer;      // +0x5c the own CPlayer record, or 0
    watcom::VectorBase indexServerAddresses;  // +0x60 CSocketAddress records: probably the index servers (SetVector60 0x5c5040)
    std::uint8_t connectionLost;  // +0x7c set by ReportConnectionError (0x5c4fe0)
    std::uint8_t protocolPending;  // +0x7d bProtocolPending: a request (patch infos, server list) sent,
                                   //       its answer awaited; also set while Logon (0x5c5c10) opens the servers
    std::uint8_t answerReceived;   // +0x7e bProtocolAnswerReceived: its answer arrived
    std::uint8_t pad7f;
    std::uint32_t answerCode;     // +0x80 the answer's result code (GetPatchInfos: 102 or 9 = success)
    watcom::VectorBase patchFiles;     // +0x84 a Watcom string vector (GetPatchInfos' first result)
    watcom::VectorBase patchVersions;  // +0xa0 a Watcom string vector (its second)
    watcom::VectorBase patchIds;       // +0xbc a Watcom dword vector (its third)
    std::uint32_t patchDword;     // +0xd8 GetPatchInfos' last result
    watcom::VectorBase serverData;  // +0xdc the CServerData vector (GetLobbyServer)
    watcom::VectorBase serverAddresses;  // +0xf8 WCValOrderedVector<CSocketAddress>: the servers Logon opens
    std::uint8_t indexServer;     // +0x114 bIndexServer (OnResult's ASSERTs): set by GetPatchInfos,
                                  //        cleared by GetLobbyServer
    std::uint8_t lobbyServer;     // +0x115 bLobbyServer: set by Logon, cleared by Logout
    std::uint8_t pad116[2];
    std::uint32_t logonRetval;    // +0x118 LogonRetval (OnResult): 2 logged out (the constructor's),
                                  //        3 LogonPending, else OnResult's code for the answer
    GroupVector groups; // +0x11c WCValSortedVector<CGroup> (returned by 0x5c6150)
    PrivateChatVector privateChats;  // +0x138 WCValOrderedVector<CPrivateChat> (its slot 3 finds by key)
    ChatMessageVector chatMessages;  // +0x154 WCValOrderedVector<CChatMessage>
    watcom::VectorBase ignoredPlayers;  // +0x170 WCValSortedVector<unsigned int>: ids of ignored players (IgnorePlayer 0x5c8630)
    framework::PtrSList statusList;  // +0x18c WCQueue<CStatusMessage, WCValSList<..>> (vtable 0x65d0d0;
                                    //        +4..+0xc the list base 0x5de110, +8 its last link;
                                    //        +0x10/+0x14 0; the constructor 0x5c4930)
    std::uint32_t textId;           // +0x1a4 the id GetTextMessage asked for (-1: none)
    msvc6::String text;             // +0x1a8 its text ("" until it arrived)
    watcom::VectorBase textArguments;  // +0x1b8 WCValVector<String>: the text's arguments
    std::uint8_t chatLogEnabled;    // +0x1d4 chat lines go to the chat log (AddChatMessage 0x5cbd00)
    std::uint8_t pad1d5[3];
    std::uint8_t chatLog[0x58];     // +0x1d8 the chat log file stream (MSVCIRT ofstream, "Chatlog.txt")
    ChatMessageVector chatBacklog; // +0x230 WCValOrderedVector<CChatMessage>: the last 100 lines while the log is off

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t AddChatMessage(s3re::game::lobby::ChatMessage* message);
    std::uint32_t AnswerPrivateChat(std::uint32_t key, std::uint32_t accept);
    std::uint32_t ClosePrivateChat(std::uint32_t key);
    std::uint32_t CreateGameGroup(std::uint32_t parent, std::uint32_t a2, std::uint32_t a3, std::uint32_t flags, std::uint32_t a5, std::uint32_t a6, std::uint32_t guid, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10, std::uint32_t a11, std::uint32_t a12, std::uint32_t a13, std::uint32_t a14);
    std::uint32_t CreateGroup(std::uint32_t group, std::uint32_t parent);
    std::uint32_t Destroy();
    std::uint32_t GetMember11c();
    s3re::game::lobby::Player* GetOwnPlayer(s3re::game::lobby::Player* result);
    std::uint32_t GetPatchInfos(std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t files, std::uint32_t versions, std::uint32_t ids, std::uint32_t dword);
    s3re::game::lobby::Player* GetPrivateChatPartner(s3re::game::lobby::Player* result, std::uint32_t id);
    std::uint32_t GetPrivateChats(std::uint32_t result);
    std::uint32_t GetTextMessage(std::uint32_t id, std::uint32_t text, std::uint32_t arguments);
    std::uint32_t IsConnectionLost();
    std::uint32_t JoinGroup(std::uint32_t group, std::uint32_t a2);
    std::uint32_t LeaveGroup(std::uint32_t group);
    std::uint32_t Logon(std::uint32_t addresses, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
    std::uint32_t Logout();
    std::uint32_t OnAddGroupToGroup(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t OnAddGroupToGroup2(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t OnAddPlayerToGroup(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t OnChatMessage(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t OnChatMessage2(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t OnClanLogon(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t OnConnectionClosed(std::uint32_t address, std::uint32_t byLocal, std::uint32_t reason);
    std::uint32_t OnMessage14(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t OnMessage37(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t OnMessage38(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t OnRemovePlayerFromGroup(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t OnResult(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t RemoveGroup(std::uint32_t group, std::uint32_t parent);
    std::uint32_t ReportConnectionError(std::uint32_t error);
    std::uint32_t SendGameStatus(std::uint32_t group, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6);
    std::uint32_t SendLocked(s3re::game::framework::CLMMessageBlock* message);
    std::uint32_t SendPrivateChatMessage(std::uint32_t key, std::uint32_t text);
    void SetVector60(std::uint32_t other);
    std::uint32_t StopHelperThread();
    std::uint32_t TakeChatMessages(std::uint32_t result);
    std::uint32_t TakeStatusMessage(s3re::game::lobby::StatusMessage* message);
    std::uint32_t UpdateGroup(std::uint32_t group, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10);
    std::uint32_t vf00_sub48(s3re::game::framework::CLMMessageBlock* message);
    std::uint32_t vf18_sub48(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t vf21_sub48(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t vf22_sub48(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t vf27_sub48(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t vf29_sub48(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t vf31_sub48(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t vf34_sub48(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t vf35_sub48(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t vf36_sub48(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t vf37_sub48(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    std::uint32_t vf39_sub48(std::uint32_t sender, s3re::game::framework::CLMGeneric* message);
    // </generated methods>
};
static_assert(offsetof(LobbySession, lock) == 0x4c);
static_assert(offsetof(LobbySession, connection) == 0x54);
static_assert(offsetof(LobbySession, ownPlayer) == 0x5c);
static_assert(offsetof(LobbySession, indexServerAddresses) == 0x60);
static_assert(offsetof(LobbySession, connectionLost) == 0x7c);
static_assert(offsetof(LobbySession, groups) == 0x11c);
static_assert(offsetof(LobbySession, answerCode) == 0x80);
static_assert(offsetof(LobbySession, patchDword) == 0xd8);
static_assert(offsetof(LobbySession, serverData) == 0xdc);
static_assert(offsetof(LobbySession, serverAddresses) == 0xf8);
static_assert(offsetof(LobbySession, indexServer) == 0x114);
static_assert(offsetof(LobbySession, lobbyServer) == 0x115);
static_assert(offsetof(LobbySession, logonRetval) == 0x118);
static_assert(offsetof(LobbySession, chatMessages) == 0x154);
static_assert(offsetof(LobbySession, textId) == 0x1a4);
static_assert(offsetof(LobbySession, text) == 0x1a8);
static_assert(offsetof(LobbySession, textArguments) == 0x1b8);
static_assert(offsetof(LobbySession, privateChats) == 0x138);
static_assert(offsetof(LobbySession, statusList) == 0x18c);
static_assert(offsetof(LobbySession, ignoredPlayers) == 0x170);
static_assert(offsetof(LobbySession, chatLogEnabled) == 0x1d4);
static_assert(offsetof(LobbySession, chatLog) == 0x1d8);
static_assert(offsetof(LobbySession, chatBacklog) == 0x230);

// The session's Watcom vectors are kept as byte arrays above; this views
// one as the vector it is.
inline watcom::VectorBase* VectorOf(std::uint8_t* bytes) { return reinterpret_cast<watcom::VectorBase*>(bytes); }

// LobbyClient::priv::CHelperThread (the part before its virtual bases;
// vbtable 0x65d00c: CThread at +0x18, CMessageQueue at +0x44). Its
// constructor 0x5c43c0 stores the three fields.
struct HelperThread {
    std::uint32_t vbtable;   // +0x00
    std::uint32_t unk04;     // +0x04
    std::uint32_t protocol;  // +0x08 the protocol handler the frames go to (0x6075b0 is called on it)
    s3re::game::lobby::LobbySession* session;   // +0x0c the LobbyClient::priv::CLobbySession whose socket it serves
    s3re::game::framework::CCriticalSection* lock;      // +0x10 the session's critical section (Win32::CLock)
};
static_assert(offsetof(HelperThread, session) == 0x0c);
static_assert(offsetof(HelperThread, lock) == 0x10);

#pragma pack(pop)

}  // namespace s3re::game::lobby

#include "game/net/lobby_session_methods.h"
#include "game/net/lobby_group_methods.h"
#include "game/net/lobby_player_methods.h"
#include "game/net/lobby_private_chat_methods.h"
#include "game/net/lobby_client_methods.h"
#include "game/net/chat_message_methods.h"
#include "game/net/lobby_group_access.h"

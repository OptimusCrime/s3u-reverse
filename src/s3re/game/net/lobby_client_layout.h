#pragma once

// The lobby client's records (Dirk\lobbyclient.cpp; RTTI names
// LobbyClient::CLobbyClient, CPlayer, CGroup, CChatMessage, CPrivateChat,
// LobbyClient::priv::CLobbySession). Only the fields our code touches are
// named; the rest is padding with its offset. Evidence: the constructors
// (0x5d9e20 CPlayer, 0x5da750 CGroup, 0x5dc1e0 CChatMessage, 0x5dc4e0
// CPrivateChat) and the accessors in lobby_client_records.cpp.

#include "game/class_types.h"
#include "game/framework/framework_layout.h"
#include "game/framework/guid.h"
#include "game/framework/thread_layout.h"
#include "game/framework/virtuals.h"
#include "game/net/lobby_udp_session_layout.h"
#include "game/net/message_handler.h"
#include "game/net/socket_address.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "watcom/value_vectors.h"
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
struct CHelperThread;
}
namespace s3re::game::lobby_protocol {
struct LobbyProtocol;
}

namespace s3re::game::lobby {

// Lobby::CGamePlayerStatus (the six dwords the game status message sends).
struct GamePlayerStatus {
    std::uint32_t player;   // +0x00 the slot in the game (0..19); the sort key
    std::uint32_t lobbyId;  // +0x04 the lobby's id of the player (0: none)
    std::uint32_t team;     // +0x08
    std::uint32_t race;     // +0x0c
    std::uint32_t unk10;    // +0x10 always 0 when the game fills it in
    std::uint32_t flags;    // +0x14 4: no setup (+0x64 0xff), 1 / 2: the setup's +0x5c is 2 / 3
};
static_assert(sizeof(GamePlayerStatus) == 0x18);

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

// The session's queue of them (vtable 0x65d0d0) and one of its links
// (WCNIsvSLink<CStatusMessage>: built by 0x5e0c80, constructor 0x5e1190).
using StatusMessageQueue = watcom::WCQueue<StatusMessage>;
using StatusMessageLink = watcom::ValueLink<StatusMessage>;
static_assert(sizeof(void*) != 4 || sizeof(StatusMessageQueue) == 0x18);
static_assert(sizeof(void*) != 4 || (sizeof(StatusMessageLink) == 0x10 && offsetof(StatusMessageLink, value) == 4));

// A group record (CGroupInfo; CGroupEntry adds +0x40, +0x44), as far as the
// lobby message constructors read it (net/lobby_messages.cpp; in this
// header so that callers can declare those constructors).

// LobbyClient::CPlayer (0x54 bytes; vtable 0x65d230): a real C++ virtual
// class (docs/virtual_classes_plan.md); its bodies are in
// lobby_client_objects.cpp and lobby_player_records.cpp. Code that builds and
// destroys one explicitly through the hooked functions (the original's
// locals, CPrivateChat's member) holds msvc6::ObjectBytes<Player>.
struct Player {
    S3RE_GAME_HEAP_OPERATORS
    Player();                          // 0x5d9e20
    explicit Player(std::uint32_t id);  // 0x5d9ec0
    // 0x5d9f40; `address` is the by-value argument's slot, which the
    // original copies from and destroys (lobby_player_records.cpp).
    Player(std::uint32_t id, std::uint32_t clan, const msvc6::String* name, const msvc6::String* text,
           SocketAddress* address, std::uint32_t unk50);
    Player(const Player& other);          // 0x5da0a0
    Player& operator=(const Player&) = delete;  // the original's is Assign (0x5da500), a hooked function
    virtual ~Player() noexcept(false);  // 0x5da200; slot 0: 0x5d9ea0

    // vptr                      // +0x00
    std::uint32_t id;            // +0x04 (the comparisons use it)
    std::uint32_t clan;          // +0x08 probably the clan's id, 0 = none (the game setup shows the clan button)
    msvc6::String name;          // +0x0c
    msvc6::String text1c;        // +0x1c
    msvc6::ObjectBytes<SocketAddress> address;  // +0x2c (built and destroyed in place, between the strings)
    std::uint32_t unk50;         // +0x50

    // With typed arguments (game/net/lobby_group_access.h).
    std::uint32_t GetId() const;
    std::uint32_t GetClan() const;
    bool IsSame(const Player* other) const;

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::lobby::Player* Assign(const s3re::game::lobby::Player* other);
    s3re::game::lobby::Player* Construct();
    s3re::game::lobby::Player* ConstructWithId(std::uint32_t id);
    s3re::game::lobby::Player* Copy(const s3re::game::lobby::Player* other);
    void Destroy();
    s3re::game::lobby::SocketAddress* GetAddress();
    s3re::msvc6::String* GetName(s3re::msvc6::String* result);
    std::uint32_t GetUnk50();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(Player) == 0x54);
static_assert(sizeof(void*) != 4 || offsetof(Player, address) == 0x2c);
static_assert(sizeof(void*) != 4 || offsetof(Player, unk50) == 0x50);

struct Group;
struct ChatMessage;
struct Player;
struct PrivateChat;

// A Watcom vector of CGroup (WCValSortedVector / WCValOrderedVector).
struct GroupVector : watcom::ValueVector<Group> {
    std::uint32_t FixIndex(std::uint32_t index);
    std::uint32_t BareResize(std::uint32_t n);
    std::uint32_t Resize(std::uint32_t n);
    void* Assign(const GroupVector* from);  // EAX: the new element block
    std::uint32_t InsertAt(std::uint32_t index, const Group* value);
    std::uint32_t RemoveAt(std::uint32_t index);
    std::uint32_t CopyFound(const Group* value, Group* result);  // *result = the element equal to *value
};
static_assert(sizeof(void*) != 4 || sizeof(GroupVector) == 0x1c);

// A Watcom vector of CChatMessage.
struct ChatMessageVector : watcom::ValueVector<ChatMessage> {
    std::uint32_t FixIndex(std::uint32_t index);
    std::uint32_t BareResize(std::uint32_t n);
    std::uint32_t Resize(std::uint32_t n);
    std::uint32_t CopyPart(const ChatMessageVector* from);
    void* Assign(const ChatMessageVector* from);  // EAX: the new element block
};
static_assert(sizeof(void*) != 4 || sizeof(ChatMessageVector) == 0x1c);

// Watcom vectors of CPlayer and of CPrivateChat.
struct PlayerVector : watcom::ValueVector<Player> {
    std::uint32_t FixIndex(std::uint32_t index);
    std::uint32_t Resize(std::uint32_t n);
    void* Assign(const PlayerVector* from);  // EAX: the new element block
};
struct PrivateChatVector : watcom::ValueVector<PrivateChat> {
    std::uint32_t FixIndex(std::uint32_t index);
    std::uint32_t Resize(std::uint32_t n);
    void* Assign(const PrivateChatVector* from);  // EAX: the new element block
};

// A list as the struct above that has the game's functions for it.
inline GroupVector& ListOf(watcom::WCVectorBase<Group>& list) { return static_cast<GroupVector&>(*list.Plain()); }
inline PlayerVector& ListOf(watcom::WCVectorBase<Player>& list) { return static_cast<PlayerVector&>(*list.Plain()); }
inline PrivateChatVector& ListOf(watcom::WCVectorBase<PrivateChat>& list) {
    return static_cast<PrivateChatVector&>(*list.Plain());
}

struct GroupRecord {
    msvc6::ObjectBytes<SocketAddress> address;  // (built in place; its host name destroyed by the owner)
    std::uint8_t guid[16];       // +0x24
    std::uint32_t version;       // +0x34 100 * major + minor
    std::uint32_t build[2];      // +0x38 as g_buildInfo
    std::uint32_t flags;         // +0x40 (CGroupEntry) bit 0: probably running or full
    std::uint32_t league;        // +0x44 (CGroupEntry) 0 none, 1 league, 2 clan league

    // By hand (game/net/lobby_group_access.h).
    const GroupRecord* ConstructEntry();  // Lobby::CGroupEntry's constructor
    const GroupRecord* ConstructInfo();   // Lobby::CGroupInfo's (+0x40 and +0x44 untouched)
};
static_assert(sizeof(void*) != 4 || sizeof(GroupRecord) == 0x48);

// CImageDescription: a picture the lobby server offers (its banner).
struct ImageDescription {
    std::uint32_t id;       // +0x00 0 = none
    std::uint32_t second;   // +0x04 probably its version
    msvc6::String name;     // +0x08 the file on the FTP server
};
static_assert(sizeof(void*) != 4 || sizeof(ImageDescription) == 0x18);

// The lobby's lists of these records.
using ImageVector = watcom::WCValOrderedVector<ImageDescription>;
using ServerDataVector = watcom::WCValOrderedVector<ServerData>;
using LobbyServerVector = watcom::WCValSortedVector<framework::CLobbyServer>;  // by address
using SocketAddressVector = watcom::WCValOrderedVector<SocketAddress>;
using TextVector = watcom::WCValOrderedVector<msvc6::String>;

// The stack arguments of the lobby client's constructor (0x5dc870).
struct LobbyClientArgs {
    msvc6::ObjectBytes<TextVector> servers;  // by value: the callee destroys it
    const framework::Guid* application;
};
static_assert(sizeof(void*) != 4 || sizeof(LobbyClientArgs) == 0x20);

// LobbyClient::CGroup (0x11c bytes; vtable 0x65d238): a real C++ virtual
// class (docs/virtual_classes_plan.md); its bodies are in lobby_group.cpp.
// Code that builds and destroys one explicitly through the hooked functions
// (the original's locals, the lobby manager's and CPrivateChat's members)
// holds msvc6::ObjectBytes<Group>. The members with their own vtables (the
// Watcom vectors, the memory block) stay plain data until their classes
// convert.
struct Group {
    S3RE_GAME_HEAP_OPERATORS
    Group();  // 0x5da750
    // 0x5da8a0: from the server's data
    Group(std::uint32_t id, std::uint32_t unk28, const msvc6::String* name, const msvc6::String* text,
          std::uint32_t unk2c, const GroupRecord* entry, const void* data, std::uint32_t size);
    Group(const Group& other);                // 0x5daa50
    Group& operator=(const Group&) = delete;  // the original's is Assign (0x5db590), a hooked function
    virtual ~Group() noexcept(false);         // 0x5dac50; slot 0: 0x5da880

    // vptr                           // +0x00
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
    watcom::IntVector text_ids;      // +0xd4 WCValSortedVector<unsigned>, the ids of its texts
    msvc6::ObjectBytes<framework::CMemoryBlock> user_data;  // +0xf0 the bytes the group's owner gave it (the "user description" data)
    msvc6::ObjectBytes<ImageVector> images;  // +0x100 (built and destroyed in place, between the other steps; lobby_group.cpp)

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
    void AddVisibleGroup(s3re::game::lobby::Group* group);
    s3re::game::lobby::Group* Assign(const s3re::game::lobby::Group* other);
    std::uint32_t AssignTextIds(const s3re::watcom::VectorBase* other);
    void Clear();
    s3re::game::lobby::Group* Construct();
    s3re::game::lobby::Group* ConstructFull(std::uint32_t id, std::uint32_t unk28, const s3re::msvc6::String* name, const s3re::msvc6::String* text, std::uint32_t unk2c, const s3re::game::lobby::GroupRecord* entry, const void* data, std::uint32_t size);
    s3re::game::lobby::Group* Copy(const s3re::game::lobby::Group* other);
    void Destroy();
    s3re::msvc6::String* GetAddressText(s3re::msvc6::String* result);
    std::uint32_t GetFlag80();
    s3re::game::lobby::GroupVector* GetGroups();
    const s3re::game::framework::Guid* GetGuid(s3re::game::framework::Guid* result);
    s3re::watcom::VectorBase* GetImages();
    s3re::msvc6::String* GetName(s3re::msvc6::String* result);
    std::uint32_t GetPlayerCount();
    s3re::game::lobby::PlayerVector* GetPlayers();
    std::uint32_t* GetServerNumbers(std::uint32_t* result);
    s3re::msvc6::String* GetText(s3re::msvc6::String* result);
    s3re::watcom::VectorBase* GetTextIds();
    std::uint32_t InsertVector9c(s3re::game::lobby::Player* value);
    std::uint32_t Less(s3re::game::lobby::Group* other);
    void RemovePlayer(s3re::game::lobby::Player* player);
    void SetBlock84(const std::uint32_t* source);
    void SetPlayerCounts(std::uint32_t a, std::uint32_t b, std::uint32_t c);
    void SetVector100(const s3re::watcom::VectorBase* other);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(Group) == 0x11c);
static_assert(sizeof(void*) != 4 || offsetof(Group, entry) == 0x30);
static_assert(sizeof(void*) != 4 || offsetof(Group, player_count) == 0x78);
static_assert(sizeof(void*) != 4 || offsetof(Group, server_numbers) == 0x84);
static_assert(sizeof(void*) != 4 || offsetof(Group, players) == 0x9c);
static_assert(sizeof(void*) != 4 || offsetof(Group, players.length) == 0xb0);
static_assert(sizeof(void*) != 4 || offsetof(Group, groups) == 0xb8);
static_assert(sizeof(void*) != 4 || offsetof(Group, text_ids) == 0xd4);
static_assert(sizeof(void*) != 4 || offsetof(Group, images) == 0x100);

// LobbyClient::CChatMessage (0x20 bytes; vtable 0x657184): a real C++
// virtual class (docs/virtual_classes_plan.md); its bodies are in
// lobby_chat_message.cpp. Code that builds and destroys one explicitly
// holds msvc6::ObjectBytes<ChatMessage>.
struct ChatMessage {
    S3RE_GAME_HEAP_OPERATORS
    explicit ChatMessage(std::uint8_t allocator);  // 0x5dc1e0
    ChatMessage(std::uint32_t unk04, std::uint32_t unk08, const msvc6::String* text, std::uint32_t unk1c);  // 0x5dc210
    // The copy constructor, only inlined in the original (in the vectors);
    // `allocator` is the leftover byte its text's allocator gets there.
    ChatMessage(const ChatMessage& other, std::uint8_t allocator);
    ChatMessage& operator=(const ChatMessage&) = delete;
    virtual ~ChatMessage() noexcept(false);  // 0x5dc350; slot 0: 0x44ebe0

    // vptr                // +0x00
    std::uint32_t unk04;   // +0x04
    std::uint32_t unk08;   // +0x08
    msvc6::String text;    // +0x0c
    std::uint32_t unk1c;   // +0x1c

    // Shared members (game/net/lobby_group_access.h).
    std::uint32_t GetMember4() const;
    std::uint32_t GetMember8() const;

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::lobby::ChatMessage* Construct();
    s3re::game::lobby::ChatMessage* ConstructFull(std::uint32_t unk04, std::uint32_t unk08, const s3re::msvc6::String* text, std::uint32_t unk1c);
    void Destroy();
    std::uint32_t Equal(const s3re::game::lobby::ChatMessage* other);
    std::uint32_t GetUnk1c();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(ChatMessage) == 0x20);

// LobbyClient::CPrivateChat (0x17c bytes; vtable 0x65d27c): a group, the
// partner and three fields. A real C++ virtual class
// (docs/virtual_classes_plan.md); its bodies are in lobby_private_chat.cpp.
// Code that builds and destroys one explicitly holds
// msvc6::ObjectBytes<PrivateChat>. The group and the partner are built and
// destroyed by calls of their own constructors and destructors in the
// bodies, as the original's code does.
struct PrivateChat {
    S3RE_GAME_HEAP_OPERATORS
    PrivateChat();                          // 0x5dc4e0
    PrivateChat(const Group* group, const Player* partner, SocketAddress* address, std::uint8_t flag175);  // 0x5dc570
    explicit PrivateChat(std::uint32_t id);  // 0x5dc5f0
    PrivateChat(const PrivateChat& other);   // 0x5dc660
    PrivateChat& operator=(const PrivateChat&) = delete;  // the original's is Assign (0x5dc7a0), a hooked function
    virtual ~PrivateChat() noexcept(false);  // 0x5dc6f0; slot 0: 0x5dc550

    // vptr                // +0x000
    msvc6::ObjectBytes<Group> group;  // +0x004 built and destroyed explicitly (lobby_private_chat.cpp)
    msvc6::ObjectBytes<Player> partner;  // +0x120 built and destroyed explicitly (lobby_private_chat.cpp)
    std::uint8_t flag174;  // +0x174 set by 0x5dc800, read by 0x5dc750
    std::uint8_t flag175;  // +0x175
    std::uint8_t pad176[2];
    SocketAddress* address;  // +0x178 the partner's address (a sender of the UDP session)

    // A getter shared with another class (game/net/lobby_group_access.h).
    Group* GetGroup();

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::lobby::PrivateChat* Assign(const s3re::game::lobby::PrivateChat* other);
    s3re::game::lobby::PrivateChat* Construct();
    s3re::game::lobby::PrivateChat* ConstructFrom(const s3re::game::lobby::Group* group, const s3re::game::lobby::Player* partner, s3re::game::lobby::SocketAddress* address, std::uint32_t flag175);
    s3re::game::lobby::PrivateChat* ConstructWithId(std::uint32_t id);
    s3re::game::lobby::PrivateChat* Copy(const s3re::game::lobby::PrivateChat* other);
    void Destroy();
    std::uint32_t Equal(const s3re::game::lobby::PrivateChat* other);
    s3re::game::lobby::SocketAddress** GetAddress();
    s3re::game::lobby::Player* GetPartner();
    std::uint32_t IsFlag174();
    void SetFlag174();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(PrivateChat) == 0x17c);
static_assert(sizeof(void*) != 4 || offsetof(PrivateChat, partner) == 0x120);
static_assert(sizeof(void*) != 4 || offsetof(PrivateChat, flag174) == 0x174);
static_assert(sizeof(void*) != 4 || offsetof(PrivateChat, address) == 0x178);

// LobbyClient::CLobbyClient (the part our code touches). RTTI base:
// Win32::CObject (re/classes.json).
struct LobbyClient : framework::CObject {
    // The servers as "host:port" texts; `addressAllocator`: the allocator
    // byte of the copied addresses' host names (lobby_client_construct.cpp).
    LobbyClient(watcom::WCValOrderedVector<msvc6::String>& serverTexts, const framework::Guid* game, std::uint8_t addressAllocator);  // 0x5dc870
    LobbyClient(const LobbyClient&) = delete;
    virtual ~LobbyClient() noexcept(false);  // 0x5dca40; slot 0: 0x5dca20

    // vptr +0x00 (CObject's; vtable 0x65d284)
    LobbySession* session;    // +0x04 the LobbyClient::priv::CLobbySession (0 when none)
    SocketAddressVector indexServerAddresses;  // +0x08 handed to a new session (CLobbySession::SetVector60)
    LobbyServerVector servers;      // +0x24 the lobby servers the player can choose
    SocketAddressVector addresses;  // +0x40 the addresses of the chosen server (LogonToServer)
    framework::Guid application;  // +0x5c the game's GUID (a constructor argument)
    msvc6::String logon6c;    // +0x6c passed to CLobbySession::Logon (by LogonToServer 0x5dd090)
    std::uint32_t loginArg;   // +0x7c the second argument of the last GetPatchInfos (0x5dcc70)
    msvc6::String logon80;    // +0x80 passed to Logon
    msvc6::String logon90;    // +0x90 passed to Logon
    msvc6::String serverName;      // +0xa0 the server LogonToServer was given
    std::uint8_t loggedIn;    // +0xb0 cleared by Logout (0x5dd380)
    std::uint8_t unkB1;       // +0xb1 cleared with it by NewSession (0x5dcbd0); set while LogonToServer runs
    std::uint8_t unkB2[2];

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t AnswerPrivateChat(const s3re::game::lobby::PrivateChat* a0, std::uint32_t a1);
    void ClosePrivateChat(const s3re::game::lobby::PrivateChat* a0);
    std::uint32_t CreateGameGroup(const s3re::game::lobby::Group* parent, const s3re::msvc6::String* name, const s3re::msvc6::String* description, std::uint32_t flags, const s3re::msvc6::String* password, std::uint32_t a5, const s3re::game::framework::Guid* guid, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10, std::uint32_t a11, const void* a12, std::uint32_t a13);
    void CreateGroup(const s3re::game::lobby::Group* group, const s3re::game::lobby::Group* parent);
    void Destroy();
    void Forward_5cba60(std::uint32_t a0);
    s3re::game::lobby::GroupVector* GetGroups(s3re::game::lobby::GroupVector* result);
    s3re::game::lobby::Player* GetOwnPlayer(s3re::game::lobby::Player* result);
    std::uint32_t GetPatchInfos(std::uint32_t a0, std::uint32_t a1, std::uint32_t a2, s3re::watcom::VectorBase* files, s3re::watcom::VectorBase* versions, s3re::watcom::VectorBase* ids, std::uint32_t* dword);
    s3re::game::lobby::PrivateChatVector* GetPrivateChats(s3re::game::lobby::PrivateChatVector* result);
    std::uint32_t GetTextMessage(std::uint32_t id, s3re::msvc6::String* text, s3re::watcom::VectorBase* arguments);
    std::uint32_t IsLoggedIn();
    std::uint32_t JoinGroup(const s3re::game::lobby::Group* group, const s3re::msvc6::String* password);
    std::uint32_t LeaveGroup(const s3re::game::lobby::Group* group);
    std::uint32_t LogonToServer(const s3re::msvc6::String* server, std::uint32_t a, std::uint32_t b);
    std::uint32_t Logout();
    void NewSession();
    void OpenPrivateChat(const s3re::game::lobby::Group* a0, const s3re::game::lobby::Player* a1, std::uint32_t a2);
    void RemoveGroup(const s3re::game::lobby::Group* group, const s3re::game::lobby::Group* parent);
    std::uint32_t SendChatMessage(const s3re::game::lobby::Group* group, const s3re::msvc6::String* text);
    void SendGameStatus(const s3re::game::lobby::Group* game, const s3re::msvc6::String* a1, s3re::watcom::VectorBase* a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
    void SendPrivateChatMessage(const s3re::game::lobby::PrivateChat* a0, const s3re::msvc6::String* a1);
    void SetTexts(const s3re::msvc6::String* a, const s3re::msvc6::String* b, const s3re::msvc6::String* c);
    s3re::game::lobby::ChatMessageVector* TakeChatMessages(s3re::game::lobby::ChatMessageVector* result);
    std::uint32_t TakeStatusMessage(s3re::game::lobby::StatusMessage* message);
    void UpdateGroup(const s3re::game::lobby::Group* group, std::uint32_t changes, const s3re::msvc6::String* a2, const s3re::msvc6::String* a3, const s3re::msvc6::String* a4, std::uint32_t flags, std::uint32_t a6, const s3re::game::lobby::GroupRecord* info, const void* data, std::uint32_t size);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(LobbyClient, indexServerAddresses) == 0x08);
static_assert(sizeof(void*) != 4 || offsetof(LobbyClient, servers) == 0x24);
static_assert(sizeof(void*) != 4 || offsetof(LobbyClient, addresses) == 0x40);
static_assert(sizeof(void*) != 4 || offsetof(LobbyClient, application) == 0x5c);
static_assert(sizeof(void*) != 4 || offsetof(LobbyClient, logon6c) == 0x6c);
static_assert(sizeof(void*) != 4 || offsetof(LobbyClient, serverName) == 0xa0);
static_assert(sizeof(void*) != 4 || offsetof(LobbyClient, session) == 0x04);
static_assert(sizeof(void*) != 4 || offsetof(LobbyClient, loginArg) == 0x7c);
static_assert(sizeof(void*) != 4 || offsetof(LobbyClient, loggedIn) == 0xb0);
static_assert(sizeof(void*) != 4 || sizeof(LobbyClient) == 0xb4);

struct LobbySession;

// LobbyClient::priv::CLobbySession (the part our code touches).
// A real C++ virtual class (docs/virtual_classes_plan.md). Bases: +0x00 its UDP
// socket (vtable 0x65d0c4), +0x48 the message handler (vtable 0x65d01c),
// whose slots below are in lobby_session_slots.cpp.
struct LobbySession : CUDPSession, CLMMessageHandler {
    S3RE_GAME_HEAP_OPERATORS
    explicit LobbySession(std::uint8_t textAllocator);  // 0x5c4930 (`text`'s allocator byte: a leftover of its frame)
    ~LobbySession() noexcept(false) override;           // 0x5c4d30; slot 1 of +0x00: 0x5c4d10

    std::uint32_t Send(const framework::CLMMessageBlock* block) override;  // 0x5cbad0
    void OnConnectionClosed(SocketAddress* player, std::uint32_t lost, std::uint32_t kind) override;  // 0x5cc840
    void OnMessage15(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d2790
    void OnMessage32(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d3b50
    void OnMessage12(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d5990
    void OnMessage37(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d5f60
    void OnMessage38(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d6520
    void OnMessage11(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d0800
    void OnMessage30(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d1610
    void OnMessage35(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d2420
    void OnMessage26(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d8580
    void OnMessage06(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5cd310
    void OnMessage16(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d5360
    void OnMessage13(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d6af0
    void OnMessage18(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5ccc50
    void OnMessage09(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5cd820
    void OnMessage27(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d96b0
    void OnMessage14(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d7300
    void OnMessage36(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d7830
    void OnMessage21(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d8270
    void OnMessage20(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d7d60
    void OnMessage25(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d8a50
    void OnMessage33(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d9090
    void OnMessage28(SocketAddress* sender, framework::CLMGeneric* message) override;  // 0x5d4e50

    s3re::game::framework::CCriticalSection* lock;           // +0x4c the critical section the members lock (Win32::CLock 0x60da00)
    s3re::game::lobby::CHelperThread* helperThread;  // +0x50 its LobbyClient::priv::CHelperThread (constructor 0x5c4930)
    s3re::game::lobby_protocol::LobbyProtocol* connection;     // +0x54 the server connection (0x6091c0 is called on it)
    SocketAddress* server;        // +0x58 lpServer: the server's address (a sender of the UDP session; 0: none),
                                  //       the key of its player in the protocol
    Player* ownPlayer;      // +0x5c the own CPlayer record, or 0
    // The lists are built and destroyed in place, between the other steps of
    // the original's constructor and destructor (lobby_session_construct.cpp,
    // lobby_session_lifetime.cpp).
    msvc6::ObjectBytes<SocketAddressVector> indexServerAddresses;  // +0x60 probably the index servers (SetVector60 0x5c5040)
    std::uint8_t connectionLost;  // +0x7c set by ReportConnectionError (0x5c4fe0)
    std::uint8_t protocolPending;  // +0x7d bProtocolPending: a request (patch infos, server list) sent,
                                   //       its answer awaited; also set while Logon (0x5c5c10) opens the servers
    std::uint8_t answerReceived;   // +0x7e bProtocolAnswerReceived: its answer arrived
    std::uint8_t pad7f;
    std::uint32_t answerCode;     // +0x80 the answer's result code (GetPatchInfos: 102 or 9 = success)
    msvc6::ObjectBytes<watcom::WCValSortedVector<msvc6::String>> patchFiles;  // +0x84 GetPatchInfos' first result
    msvc6::ObjectBytes<TextVector> patchVersions;                             // +0xa0 its second
    msvc6::ObjectBytes<watcom::WCValOrderedVector<std::uint32_t>> patchIds;   // +0xbc its third
    std::uint32_t patchDword;     // +0xd8 GetPatchInfos' last result
    msvc6::ObjectBytes<ServerDataVector> serverData;          // +0xdc the lobby servers (GetLobbyServer)
    msvc6::ObjectBytes<SocketAddressVector> serverAddresses;  // +0xf8 the servers Logon opens
    std::uint8_t indexServer;     // +0x114 bIndexServer (OnResult's ASSERTs): set by GetPatchInfos,
                                  //        cleared by GetLobbyServer
    std::uint8_t lobbyServer;     // +0x115 bLobbyServer: set by Logon, cleared by Logout
    std::uint8_t pad116[2];
    std::uint32_t logonRetval;    // +0x118 LogonRetval (OnResult): 2 logged out (the constructor's),
                                  //        3 LogonPending, else OnResult's code for the answer
    GroupVector groups; // +0x11c WCValSortedVector<CGroup> (returned by 0x5c6150)
    PrivateChatVector privateChats;  // +0x138 WCValOrderedVector<CPrivateChat> (its slot 3 finds by key)
    ChatMessageVector chatMessages;  // +0x154 WCValOrderedVector<CChatMessage>
    watcom::IntVector ignoredPlayers;  // +0x170 WCValSortedVector<unsigned int>: ids of ignored players (IgnorePlayer 0x5c8630)
    msvc6::ObjectBytes<StatusMessageQueue> statusList;  // +0x18c (the constructor 0x5c4930)
    std::uint32_t textId;           // +0x1a4 the id GetTextMessage asked for (-1: none)
    msvc6::String text;             // +0x1a8 its text ("" until it arrived)
    msvc6::ObjectBytes<TextVector> textArguments;  // +0x1b8 the text's arguments
    std::uint8_t chatLogEnabled;    // +0x1d4 chat lines go to the chat log (AddChatMessage 0x5cbd00)
    std::uint8_t pad1d5[3];
    msvc6::ObjectBytes<msvc6::old_ios::Ofstream> chatLog;  // +0x1d8 the chat log file stream (MSVCIRT ofstream, "Chatlog.txt")
    ChatMessageVector chatBacklog; // +0x230 WCValOrderedVector<CChatMessage>: the last 100 lines while the log is off

    // <generated methods: python tools/class_methods.py gen>
    void AddChatMessage(s3re::game::lobby::ChatMessage* message);
    void AdjustConnectionTimeout(std::uint32_t timeout);
    std::uint32_t AnswerPrivateChat(const s3re::game::lobby::PrivateChat* key, std::uint32_t accept);
    void ClosePrivateChat(const s3re::game::lobby::PrivateChat* key);
    s3re::game::lobby::LobbySession* Construct();
    std::uint32_t CreateGameGroup(const s3re::game::lobby::Group* parent, const s3re::msvc6::String* a2, const s3re::msvc6::String* a3, std::uint32_t flags, const s3re::msvc6::String* a5, std::uint32_t a6, const s3re::game::framework::Guid* guid, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10, std::uint32_t a11, std::uint32_t a12, const void* a13, std::uint32_t a14);
    void CreateGroup(const s3re::game::lobby::Group* group, const s3re::game::lobby::Group* parent);
    void Destroy();
    s3re::game::lobby::GroupVector* GetMember11c();
    s3re::game::lobby::Player* GetOwnPlayer(s3re::game::lobby::Player* result);
    std::uint32_t GetPatchInfos(std::uint32_t a, std::uint32_t b, std::uint32_t c, s3re::watcom::VectorBase* files, s3re::watcom::VectorBase* versions, s3re::watcom::VectorBase* ids, std::uint32_t* dword);
    s3re::game::lobby::Player* GetPrivateChatPartner(s3re::game::lobby::Player* result, const s3re::game::lobby::SocketAddress* id);
    s3re::game::lobby::PrivateChatVector* GetPrivateChats(s3re::game::lobby::PrivateChatVector* result);
    std::uint32_t GetTextMessage(std::uint32_t id, s3re::msvc6::String* text, s3re::watcom::VectorBase* arguments);
    void IgnorePlayer(const s3re::msvc6::String* name, const s3re::game::lobby::Group* group, std::uint32_t ignore);
    std::uint32_t IsConnectionLost();
    std::uint32_t JoinGroup(const s3re::game::lobby::Group* group, const s3re::msvc6::String* a2);
    std::uint32_t LeaveGroup(const s3re::game::lobby::Group* group);
    std::uint32_t Logon(const s3re::watcom::VectorBase* addresses, const s3re::msvc6::String* a2, const s3re::msvc6::String* a3, std::uint32_t a4, const s3re::msvc6::String* a5);
    std::uint32_t Logout();
    std::uint32_t OpenPrivateChat(const s3re::game::lobby::Group* group, const s3re::game::lobby::Player* partner, std::uint32_t a3);
    void RemoveGroup(const s3re::game::lobby::Group* group, const s3re::game::lobby::Group* parent);
    void ReportConnectionError(s3re::game::framework::CException* error);
    std::uint32_t RunChatCommand(const s3re::game::lobby::Group* group, const s3re::msvc6::String* text);
    std::uint32_t SendChatMessage(const s3re::game::lobby::Group* group, const s3re::msvc6::String* text);
    void SendGameStatus(const s3re::game::lobby::Group* group, const s3re::msvc6::String* a2, s3re::watcom::VectorBase* a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6);
    void SendPrivateChatMessage(const s3re::game::lobby::PrivateChat* key, const s3re::msvc6::String* text);
    void SetVector60(const s3re::watcom::VectorBase* other);
    void StopHelperThread();
    s3re::game::lobby::ChatMessageVector* TakeChatMessages(s3re::game::lobby::ChatMessageVector* result);
    std::uint32_t TakeStatusMessage(s3re::game::lobby::StatusMessage* message);
    void ToggleChatLog(const s3re::game::lobby::Group* group);
    void UpdateGroup(const s3re::game::lobby::Group* group, std::uint32_t a2, const s3re::msvc6::String* a3, const s3re::msvc6::String* a4, const s3re::msvc6::String* a5, std::uint32_t a6, std::uint32_t a7, const s3re::game::lobby::GroupRecord* a8, const void* a9, std::uint32_t a10);
    // </generated methods>
};
inline LobbySession* CLMMessageHandler::Session() {
    return static_cast<LobbySession*>(this);
}
// Where a session's message handler part lies.
inline constexpr std::uint32_t kSessionHandlerAt = 0x48;
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, lock) == 0x4c);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, connection) == 0x54);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, ownPlayer) == 0x5c);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, indexServerAddresses) == 0x60);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, connectionLost) == 0x7c);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, groups) == 0x11c);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, answerCode) == 0x80);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, patchFiles) == 0x84);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, patchVersions) == 0xa0);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, patchIds) == 0xbc);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, patchDword) == 0xd8);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, serverData) == 0xdc);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, serverAddresses) == 0xf8);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, indexServer) == 0x114);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, lobbyServer) == 0x115);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, logonRetval) == 0x118);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, chatMessages) == 0x154);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, textId) == 0x1a4);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, text) == 0x1a8);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, textArguments) == 0x1b8);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, privateChats) == 0x138);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, statusList) == 0x18c);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, ignoredPlayers) == 0x170);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, chatLogEnabled) == 0x1d4);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, chatLog) == 0x1d8);
static_assert(sizeof(void*) != 4 || offsetof(LobbySession, chatBacklog) == 0x230);

// The session's Watcom vectors are kept as byte arrays above; this views
// one as the vector it is.
inline watcom::VectorBase* VectorOf(watcom::VectorBase* bytes) { return bytes; }

// LobbyClient::priv::CHelperThread: the thread that serves the session's
// socket.
struct CHelperThread : framework::CMessagedThread {
    CHelperThread(lobby_protocol::LobbyProtocol* frameHandler, LobbySession* servedSession,
                 framework::CCriticalSection* sessionLock);  // 0x5c43c0
    virtual ~CHelperThread() noexcept(false);                 // 0x5c44a0; slot 0: 0x5e1690
    void OnStart() override;                                 // slot 4: 0x5c44f0
    std::uint32_t Main() override;                           // slot 5: 0x5c4510
    void OnExit() override {}                                // slot 6: 0x59f200 (folded: empty)
    void OnIdle() override;                                  // slot 1: 0x5c4520

    lobby_protocol::LobbyProtocol* protocol;  // +0x08 the protocol handler the frames go to (0x6075b0 is called on it)
    LobbySession* session;                    // +0x0c the LobbyClient::priv::CLobbySession whose socket it serves
    framework::CCriticalSection* lock;        // +0x10 the session's critical section (Win32::CLock)
};
static_assert(sizeof(void*) != 4 || offsetof(CHelperThread, session) == 0x0c);
static_assert(sizeof(void*) != 4 || offsetof(CHelperThread, lock) == 0x10);
static_assert(sizeof(void*) != 4 || sizeof(CHelperThread) == 0x4c);
static_assert(sizeof(void*) != 4 || (framework::kThreadPlace<CHelperThread> == 0x18 && framework::kQueuePlace<CHelperThread> == 0x44));

}  // namespace s3re::game::lobby

#include "game/net/lobby_session_methods.h"
#include "game/net/lobby_group_methods.h"
#include "game/net/lobby_player_methods.h"
#include "game/net/lobby_private_chat_methods.h"
#include "game/net/lobby_client_methods.h"
#include "game/net/chat_message_methods.h"
#include "game/net/lobby_group_access.h"
#include "watcom/value_slist.h"

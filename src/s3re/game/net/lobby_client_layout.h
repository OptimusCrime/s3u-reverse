#pragma once

// The lobby client's records (Dirk\lobbyclient.cpp): players, groups, chat lines, private chats, and the client and its
// session with the lobby server.

#include "containers/vector.h"
#include "game/class_types.h"
#include "game/framework/framework_layout.h"
#include "game/framework/guid.h"
#include "game/framework/thread_layout.h"
#include "game/framework/virtuals.h"
#include "game/net/lobby_udp_session_layout.h"
#include "game/net/message_handler.h"
#include "game/net/socket_address.h"
#include "game/framework/game_file.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>

namespace s3re::game::framework {
struct CCriticalSection;
}

namespace s3re::game::framework {
struct CCriticalSection;
}
namespace s3re::game::lobby {
struct LobbySession;
struct CHelperThread;
}  // namespace s3re::game::lobby
namespace s3re::game::lobby_protocol {
struct LobbyProtocol;
}

namespace s3re::game::lobby {

// A player's line of the game status message.
struct GamePlayerStatus {
    std::uint32_t player = 0;   // the slot in the game (0..19); the sort key
    std::uint32_t lobbyId = 0;  // the lobby's id of the player (0: none)
    std::uint32_t team = 0;
    std::uint32_t race = 0;
    std::uint32_t unk10 = 0;  // always 0 when the game fills it in
    std::uint32_t flags = 0;  // 4: no setup (+0x64 0xff), 1 / 2: the setup's +0x5c is 2 / 3

    bool operator==(const GamePlayerStatus& other) const = default;  // 0x5ec200
    bool operator<(const GamePlayerStatus& other) const;             // 0x5ec250
};
static_assert(sizeof(GamePlayerStatus) == 0x18);

// What the lobby connection reports: an element of the session's queue.
struct StatusMessage {
    std::uint32_t kind = 0;   // 1 a group request answered, 2 a group closed, 6 disconnected
    std::uint32_t value = 0;  // kind 1: 0 = it failed; 6: the reason (ReportConnectionError 0x5c4fe0)
    std::uint32_t id = 0;     // kinds 1 and 2: the group; 6: an error code

    bool operator==(const StatusMessage& other) const = default;  // 0x5dc840

    std::uint32_t GetKind() const;
    std::uint32_t GetValue() const;
    std::uint32_t GetId() const;
};
static_assert(sizeof(StatusMessage) == 0x0c);

// The session's queue of them.
using StatusMessageQueue = std::deque<StatusMessage>;

// A group record (CGroupEntry has league and flags, too), as the lobby's messages carry it.

// A player in the lobby (lobby_client_objects.cpp, lobby_player_records.cpp).
struct Player {
    Player();                           // 0x5d9e20
    explicit Player(std::uint32_t id);  // 0x5d9ec0
    // 0x5d9f40
    Player(std::uint32_t id, std::uint32_t clan, const std::string* name, const std::string* text,
           const SocketAddress& address, std::uint32_t unk50);
    Player(const Player& other) = default;             // 0x5da0a0
    Player& operator=(const Player& other) = default;  // 0x5da500
    virtual ~Player() = default;                       // 0x5da200

    std::uint32_t id = 0;    // (the comparisons use it)
    std::uint32_t clan = 0;  // probably the clan's id, 0 = none (the game setup shows the clan button)
    std::string name;
    std::string text1c;
    SocketAddress address;
    std::uint32_t unk50 = 0;

    std::uint32_t GetId() const;
    std::uint32_t GetClan() const;
    bool IsSame(const Player* other) const;
    bool operator==(const Player& other) const { return id == other.id; }
    bool operator<(const Player& other) const { return id < other.id; }

    Player* Assign(const Player* other) {
        *this = *other;
        return this;
    }

    // Releases what it holds; an empty one remains.
    void Destroy() { *this = Player(); }
};

struct Group;
struct ChatMessage;
struct Player;
struct PrivateChat;

struct GroupRecord {
    SocketAddress address;
    std::uint8_t guid[16]{};
    std::uint32_t version = 0;  // 100 * major + minor
    std::uint32_t build[2]{};   // the host's net::OwnNetworkBuild (the original: g_buildInfo)
    std::uint32_t flags = 0;    // (CGroupEntry) bit 0: probably running or full
    std::uint32_t league = 0;   // (CGroupEntry) 0 none, 1 league, 2 clan league
};

// CImageDescription: a picture the lobby server offers (its banner).
struct ImageDescription {
    std::uint32_t id = 0;      // 0 = none
    std::uint32_t second = 0;  // probably its version
    std::string name;          // the file on the FTP server

    bool operator==(const ImageDescription& other) const;  // 0x5ebfd0: its two ids
};

// The lobby's lists of these records.
using ImageVector = containers::Vector<ImageDescription>;
using ServerDataVector = containers::Vector<ServerData>;
using LobbyServerVector = containers::SortedVector<framework::CLobbyServer>;  // by address
using SocketAddressVector = containers::Vector<SocketAddress>;
using Groups = containers::SortedVector<Group>;
using ChatMessages = containers::Vector<ChatMessage>;
using PrivateChats = containers::Vector<PrivateChat>;
using GameStatuses = containers::SortedVector<GamePlayerStatus>;
using TextVector = containers::Vector<std::string>;

// What the index server says about patches for the game.
struct PatchInfos {
    containers::SortedVector<std::string> servers;  // the FTP servers that have them
    TextVector files;
    containers::Vector<std::uint32_t> versions;  // one per file
    std::uint32_t offered = 0;                   // not 0: there is a patch
};
// What it is asked with.
struct GameVersion {
    std::uint32_t number;
    std::uint32_t group;  // the game's language or edition (g_gfxGroupSet)
    std::uint32_t build;
};

// A chat room or a game of the lobby, with its players and the groups inside it (lobby_group.cpp).
struct Group {
    Group();  // 0x5da750
    // 0x5da8a0: from the server's data
    Group(std::uint32_t id, std::uint32_t unk28, const std::string* name, const std::string* text, std::uint32_t unk2c,
          const GroupRecord* entry, const void* data, std::uint32_t size);
    Group(const Group& other) = default;             // 0x5daa50
    Group& operator=(const Group& other) = default;  // 0x5db590
    virtual ~Group() = default;                      // 0x5dac50

    std::uint32_t id = 0;  // (operator< 0x5db570 orders by it)
    std::string name;
    std::string description;  // one with a password starts with "(user) "
    std::uint8_t joined = 0;  // probably: the client is in the group
    std::uint8_t pad29[3]{};
    std::uint32_t flags = 0;         // 0x400 password, 0x1000 probably open, ...
    GroupRecord entry;               // CGroupEntry: the address, game and build
    std::uint32_t player_count = 0;  // the count the server told, used while players is empty
    std::uint32_t max_players = 0;
    std::uint32_t settings80 = 0;       // bit 0: the dialogs show it in another colour
    std::uint32_t server_numbers[6]{};  // the server's statistics (constructor 0x5ec1e0)
    containers::SortedVector<Player> players{0};
    containers::SortedVector<Group> groups{0};            // the groups inside this one
    containers::SortedVector<std::uint32_t> text_ids{0};  // the ids of its texts
    framework::CMemoryBlock user_data;  // the bytes the group's owner gave it (the "user description" data)
    ImageVector images{0};

    std::uint32_t IsValidEax() const;
    bool IsValid() const;
    std::uint32_t IsSameEax(const Group* other) const;
    bool IsSame(const Group* other) const;
    std::uint32_t GetId() const;
    std::uint32_t GetFlags() const;
    bool IsJoined() const;

    void AddVisibleGroup(Group* group);
    Group* Assign(const Group* other) {
        *this = *other;
        return this;
    }
    void Clear();
    std::string GetAddressText();
    const framework::Guid* GetGuid(framework::Guid* result);
    std::uint32_t GetPlayerCount();
    std::uint32_t* GetServerNumbers(std::uint32_t* result);
    const std::string& GetText() const { return description; }
    bool operator==(const Group& other) const { return id == other.id; }
    bool operator<(const Group& other) const;
    void RemovePlayer(Player* player);
    void SetBlock84(const std::uint32_t* source);
    void SetPlayerCounts(std::uint32_t a, std::uint32_t b, std::uint32_t c);

    // Releases what it holds; an empty one remains.
    void Destroy() { *this = Group(); }
};

// A line of the lobby's chat (lobby_chat_message.cpp).
struct ChatMessage {
    ChatMessage() = default;  // 0x5dc1e0
    // 0x5dc210
    ChatMessage(std::uint32_t unk04, std::uint32_t unk08, const std::string* text, std::uint32_t unk1c);
    ChatMessage(const ChatMessage& other) = default;
    ChatMessage& operator=(const ChatMessage& other) = default;
    virtual ~ChatMessage() = default;  // 0x5dc350

    std::uint32_t unk04 = 0;
    std::uint32_t unk08 = 0;
    std::string text;
    std::uint32_t unk1c = 0;

    std::uint32_t GetMember4() const;
    std::uint32_t GetMember8() const;

    bool operator==(const ChatMessage& other) const;

    // Releases what it holds; an empty one remains.
    void Destroy() { *this = ChatMessage(); }
};

// A chat between two players: a group, the partner and three fields (lobby_private_chat.cpp).
struct PrivateChat {
    PrivateChat() = default;                                                                               // 0x5dc4e0
    PrivateChat(const Group* group, const Player* partner, SocketAddress* address, std::uint8_t flag175);  // 0x5dc570
    explicit PrivateChat(std::uint32_t id);                                                                // 0x5dc5f0
    PrivateChat(const PrivateChat& other) = default;                                                       // 0x5dc660
    PrivateChat& operator=(const PrivateChat& other) = default;                                            // 0x5dc7a0
    virtual ~PrivateChat() = default;                                                                      // 0x5dc6f0

    Group group;
    Player partner;
    std::uint8_t flag174 = 0;  // set by 0x5dc800, read by 0x5dc750
    std::uint8_t flag175 = 0;
    std::uint8_t pad176[2]{};
    SocketAddress* address = nullptr;  // the partner's address (a sender of the UDP session)

    Group* GetGroup();

    PrivateChat* Assign(const PrivateChat* other) {
        *this = *other;
        return this;
    }
    bool operator==(const PrivateChat& other) const;  // with the same partner

    // Releases what it holds; an empty one remains.
    void Destroy() { *this = PrivateChat(); }
};

// The lobby client.
struct LobbyClient : framework::CObject {
    LobbyClient(containers::Vector<std::string>& serverTexts, const framework::Guid* game);  // 0x5dc870
    LobbyClient(const LobbyClient&) = delete;
    ~LobbyClient() noexcept(false) override;  // 0x5dca40

    LobbySession* session;                     // the LobbyClient::priv::CLobbySession (0 when none)
    SocketAddressVector indexServerAddresses;  // handed to a new session (CLobbySession::SetIndexServers)
    LobbyServerVector servers;                 // the lobby servers the player can choose
    SocketAddressVector addresses;             // the addresses of the chosen server (LogonToServer)
    framework::Guid application;               // the game's GUID (a constructor argument)
    std::string logon6c;                       // passed to CLobbySession::Logon (by LogonToServer 0x5dd090)
    std::uint32_t loginArg;                    // the second argument of the last GetPatchInfos (0x5dcc70)
    std::string logon80;                       // passed to Logon
    std::string logon90;                       // passed to Logon
    std::string serverName;                    // the server LogonToServer was given
    std::uint8_t loggedIn;                     // cleared by Logout (0x5dd380)
    std::uint8_t unkB1;                        // cleared with it by NewSession (0x5dcbd0); set while LogonToServer runs
    std::uint8_t unkB2[2];

    void AnswerPrivateChat(const PrivateChat* a0, std::uint32_t a1);
    void ClosePrivateChat(const PrivateChat* a0);
    void CreateGameGroup(const Group* parent, const std::string* name, const std::string* description,
                         std::uint32_t flags, const std::string* password, std::uint32_t maxPlayers,
                         const framework::Guid* guid, std::uint32_t league, std::uint32_t build0, std::uint32_t build1,
                         std::uint32_t version, std::uint32_t entryFlags, const void* data, std::uint32_t size);
    void CreateGroup(const Group* group, const Group* parent);
    void Forward_5cba60(std::uint32_t a0);
    Groups GetGroups();
    Player GetOwnPlayer();
    bool GetPatchInfos(const GameVersion& version, PatchInfos* infos);
    PrivateChats GetPrivateChats();
    bool GetTextMessage(std::uint32_t id, std::string* text, TextVector* arguments);
    std::uint32_t IsLoggedIn();
    void JoinGroup(const Group* group, const std::string* password);
    void LeaveGroup(const Group* group);
    void Logout();
    void NewSession();
    void OpenPrivateChat(const Group* a0, const Player* a1, std::uint32_t a2);
    LobbyServerVector GetLobbyServer();
    void SendChatMessage(const Group* group, const std::string* text);
    void SendGameStatus(const Group* game, const std::string* a1, const GameStatuses& a2, std::uint32_t a3,
                        std::uint32_t a4, std::uint32_t a5);
    void SendPrivateChatMessage(const PrivateChat* a0, const std::string* a1);
    void SetTexts(const std::string* a, const std::string* b, const std::string* c);
    ChatMessages TakeChatMessages();
    bool TakeStatusMessage(StatusMessage* message);
    void UpdateGroup(const Group* group, std::uint32_t changes, const std::string* a2, const std::string* a3,
                     const std::string* a4, std::uint32_t flags, std::uint32_t a6, const GroupRecord* info,
                     const void* data, std::uint32_t size);

    std::uint32_t LogonToServer(const std::string* server, bool a, bool b);
    containers::SortedVector<std::string> GetLobbyServerNames();
    void RemoveGroup(const Group* group, const Group* parent);
};

struct LobbySession;

// The client's session with the lobby server: its UDP socket, and the handler of the server's messages
// (lobby_session_slots.cpp).
struct LobbySession : CUDPSession, CLMMessageHandler {
    explicit LobbySession();                   // 0x5c4930
    ~LobbySession() noexcept(false) override;  // 0x5c4d30

    std::uint32_t Send(const framework::CLMMessageBlock* block) override;                             // 0x5cbad0
    void OnConnectionClosed(SocketAddress* player, std::uint32_t lost, std::uint32_t kind) override;  // 0x5cc840
    void OnMessage15(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d2790
    void OnMessage32(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d3b50
    void OnMessage12(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d5990
    void OnMessage37(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d5f60
    void OnMessage38(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d6520
    void OnMessage11(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d0800
    void OnMessage30(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d1610
    void OnMessage35(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d2420
    void OnMessage26(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d8580
    void OnMessage06(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5cd310
    void OnMessage16(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d5360
    void OnMessage13(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d6af0
    void OnMessage18(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5ccc50
    void OnMessage09(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5cd820
    void OnMessage27(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d96b0
    void OnMessage14(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d7300
    void OnMessage36(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d7830
    void OnMessage21(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d8270
    void OnMessage20(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d7d60
    void OnMessage25(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d8a50
    void OnMessage33(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d9090
    void OnMessage28(SocketAddress* sender, framework::CLMGeneric* message) override;                 // 0x5d4e50

    // the members lock it
    s3re::game::framework::CCriticalSection* lock = nullptr;
    // serves the socket
    s3re::game::lobby::CHelperThread* helperThread = nullptr;
    // the protocol of the server connection
    s3re::game::lobby_protocol::LobbyProtocol* connection = nullptr;
    // the server's address (null: none), the key of its player in the protocol
    SocketAddress* server = nullptr;
    Player* ownPlayer = nullptr;               // the own CPlayer record, or 0
    SocketAddressVector indexServerAddresses;  // probably the index servers (SetIndexServers 0x5c5040)
    std::uint8_t connectionLost = 0;           // set by ReportConnectionError (0x5c4fe0)
    std::uint8_t protocolPending = 0;          // bProtocolPending: a request (patch infos, server list) sent,
    //       its answer awaited; also set while Logon (0x5c5c10) opens the servers
    std::uint8_t answerReceived = 0;  // bProtocolAnswerReceived: its answer arrived
    std::uint8_t pad7f = 0;
    std::uint32_t answerCode = 0x66;      // the answer's result code (GetPatchInfos: 102 or 9 = success)
    PatchInfos patch;                     // the index server's answer (GetPatchInfos)
    ServerDataVector serverData;          // the lobby servers (GetLobbyServer)
    SocketAddressVector serverAddresses;  // the servers Logon opens
    std::uint8_t indexServer = 0;         // bIndexServer (OnResult's ASSERTs): set by GetPatchInfos,
                                          //        cleared by GetLobbyServer
    std::uint8_t lobbyServer = 0;         // bLobbyServer: set by Logon, cleared by Logout
    std::uint8_t pad116[2]{};
    std::uint32_t logonRetval = 2;  // LogonRetval (OnResult): 2 logged out (the constructor's),
                                    //        3 LogonPending, else OnResult's code for the answer
    containers::SortedVector<Group> groups;
    containers::Vector<PrivateChat> privateChats;
    containers::Vector<ChatMessage> chatMessages;
    // the ids of ignored players
    containers::SortedVector<std::uint32_t> ignoredPlayers;
    StatusMessageQueue statusList;      // (the constructor 0x5c4930)
    std::uint32_t textId = 0xFFFFFFFF;  // the id GetTextMessage asked for (-1: none)
    std::string text;                   // its text ("" until it arrived)
    TextVector textArguments;           // the text's arguments
    std::uint8_t chatLogEnabled = 0;    // chat lines go to the chat log (AddChatMessage 0x5cbd00)
    std::uint8_t pad1d5[3]{};
    framework::GameFile chatLog;  // "Chatlog.txt"
    // the last 100 lines while the log is off
    containers::Vector<ChatMessage> chatBacklog;

    void AddChatMessage(ChatMessage* message);
    void AdjustConnectionTimeout(std::uint32_t timeout);
    void AnswerPrivateChat(const PrivateChat* key, std::uint32_t accept);
    void ClosePrivateChat(const PrivateChat* key);
    void CreateGameGroup(const Group* parent, const std::string* name, const std::string* description,
                         std::uint32_t flags, const std::string* password, std::uint32_t maxPlayers,
                         const framework::Guid* guid, std::uint32_t league, std::uint32_t build0, std::uint32_t build1,
                         std::uint32_t version, std::uint32_t entryFlags, const void* data, std::uint32_t size);
    void CreateGroup(const Group* group, const Group* parent);
    Player GetOwnPlayer();
    bool GetPatchInfos(const GameVersion& version, PatchInfos* infos);
    Player GetPrivateChatPartner(const SocketAddress* id);
    PrivateChats GetPrivateChats();
    bool GetTextMessage(std::uint32_t id, std::string* text, TextVector* arguments);
    void IgnorePlayer(const std::string* name, const Group* group, bool ignore);
    std::uint32_t IsConnectionLost();
    void JoinGroup(const Group* group, const std::string* a2);
    void LeaveGroup(const Group* group);
    std::uint32_t Logon(const SocketAddressVector& addresses, const std::string* user, const std::string* password,
                        std::uint32_t version, const std::string* serial);
    void Logout();
    void OpenPrivateChat(const Group* group, const Player* partner, std::uint32_t a3);
    void RemoveGroup(const Group* group, const Group* parent);
    void ReportConnectionError(framework::CException* error);
    void RunChatCommand(const Group* group, const std::string* text);
    LobbyServerVector GetLobbyServer();
    void SendChatMessage(const Group* group, const std::string* text);
    void SendGameStatus(const Group* group, const std::string* a2, const GameStatuses& a3, std::uint32_t a4,
                        std::uint32_t a5, std::uint32_t a6);
    void SendPrivateChatMessage(const PrivateChat* key, const std::string* text);
    void StopHelperThread();
    ChatMessages TakeChatMessages();
    std::uint32_t TakeStatusMessage(StatusMessage* message);
    void ToggleChatLog(const Group* group);
    void UpdateGroup(const Group* group, std::uint32_t a2, const std::string* a3, const std::string* a4,
                     const std::string* a5, std::uint32_t a6, std::uint32_t a7, const GroupRecord* a8, const void* a9,
                     std::uint32_t a10);

    void SetIndexServers(const SocketAddressVector& addresses);
};
inline LobbySession* CLMMessageHandler::Session() { return static_cast<LobbySession*>(this); }
inline constexpr std::uint32_t kSessionHandlerAt = 0x48;

// The thread that serves the session's socket.
struct CHelperThread : framework::CMessagedThread {
    CHelperThread(lobby_protocol::LobbyProtocol* frameHandler, LobbySession* servedSession,
                  framework::CCriticalSection* sessionLock);  // 0x5c43c0
    ~CHelperThread() noexcept(false) override;                // 0x5c44a0
    void OnStart() override;                                  // 0x5c44f0
    std::uint32_t Main() override;                            // 0x5c4510
    void OnExit() override {}                                 // 0x59f200
    void OnIdle() override;                                   // 0x5c4520

    // the protocol handler the frames go to
    lobby_protocol::LobbyProtocol* protocol;
    LobbySession* session;              // the LobbyClient::priv::CLobbySession whose socket it serves
    framework::CCriticalSection* lock;  // the session's critical section (Win32::CLock)
};

}  // namespace s3re::game::lobby

#include "game/net/lobby_group_access.h"

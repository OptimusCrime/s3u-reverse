#pragma once

// What the lobby protocol hands its messages to (Dirk\Lobby.cpp); the lobby session derives from it.

#include <cstdint>

namespace s3re::game::framework {
struct CLMGeneric;
struct CLMMessageBlock;
}  // namespace s3re::game::framework

namespace s3re::game::lobby {

struct LobbySession;
struct SocketAddress;

struct CLMMessageHandler {
    virtual void Send(const framework::CLMMessageBlock* block) = 0;
    // The filters of a received block (LobbyProtocol::FilterReceivedBlock).
    virtual bool FilterMessageBegin(framework::CLMMessageBlock* block);  // 0x5eec30
    // 0x5eec40
    virtual bool FilterMessage(framework::CLMMessageBlock* block, framework::CLMGeneric* message);
    virtual bool FilterMessageEnd(framework::CLMMessageBlock* block);                          // 0x5eec30
    virtual void Dispatch(framework::CLMMessageBlock* block, framework::CLMGeneric* message);  // 0x5eec50
    // 0x5eef60
    virtual void OnConnectionClosed(SocketAddress* player, bool lost, std::uint32_t kind);
    // The connection timeout a player asks for (CLMAdjustTimeout's value).
    virtual void AdjustTimeout(SocketAddress* player, std::uint32_t value);  // 0x45c380 (does nothing)
    // The handlers of the server's messages (received: lobby_received.h); the ones only a server gets are named by the
    // message's id. This class's own are assertions that throw.
    virtual void OnAddGroupToGroup(SocketAddress* sender, framework::CLMGeneric* message);        // 0x005f16c0
    virtual void OnAddGroupToGroup2(SocketAddress* sender, framework::CLMGeneric* message);       // 0x005f18f0
    virtual void OnAddPlayerToGroup(SocketAddress* sender, framework::CLMGeneric* message);       // 0x005f09a0
    virtual void OnAddPlayerToGroup2(SocketAddress* sender, framework::CLMGeneric* message);      // 0x005f0bd0
    virtual void OnAddPlayerToGroup3(SocketAddress* sender, framework::CLMGeneric* message);      // 0x005f0e00
    virtual void OnMessage23(SocketAddress* sender, framework::CLMGeneric* message);              // 0x005f2840
    virtual void OnMessage24(SocketAddress* sender, framework::CLMGeneric* message);              // 0x005f2a70
    virtual void OnMessage17(SocketAddress* sender, framework::CLMGeneric* message);              // 0x005f1d50
    virtual void OnChatMessage(SocketAddress* sender, framework::CLMGeneric* message);            // 0x005f00e0
    virtual void OnChatMessage2(SocketAddress* sender, framework::CLMGeneric* message);           // 0x005f0310
    virtual void OnMessage34(SocketAddress* sender, framework::CLMGeneric* message);              // 0x005f0540
    virtual void OnChatResponse(SocketAddress* sender, framework::CLMGeneric* message);           // 0x005f0770
    virtual void OnMessage05(SocketAddress* sender, framework::CLMGeneric* message);              // 0x005ef3c0
    virtual void OnMessage22(SocketAddress* sender, framework::CLMGeneric* message);              // 0x005f2610
    virtual void OnPlayerCounts(SocketAddress* sender, framework::CLMGeneric* message);           // 0x005f3100
    virtual void OnServerList(SocketAddress* sender, framework::CLMGeneric* message);             // 0x005ef5f0
    virtual void OnMessage07(SocketAddress* sender, framework::CLMGeneric* message);              // 0x005ef820
    virtual void OnMessage08(SocketAddress* sender, framework::CLMGeneric* message);              // 0x005efa50
    virtual void OnMessage10(SocketAddress* sender, framework::CLMGeneric* message);              // 0x005efeb0
    virtual void OnMessage04(SocketAddress* sender, framework::CLMGeneric* message);              // 0x005ef190
    virtual void OnRemoveGroup(SocketAddress* sender, framework::CLMGeneric* message);            // 0x005f1b20
    virtual void OnRemovePlayerFromGroup(SocketAddress* sender, framework::CLMGeneric* message);  // 0x005f1030
    virtual void OnPatchInfos(SocketAddress* sender, framework::CLMGeneric* message);             // 0x005f1f80
    virtual void OnResult(SocketAddress* sender, framework::CLMGeneric* message);                 // 0x005efc80
    virtual void OnServerNumbers(SocketAddress* sender, framework::CLMGeneric* message);          // 0x005f3330
    virtual void OnOwnPlayer(SocketAddress* sender, framework::CLMGeneric* message);              // 0x005f1260
    virtual void OnClanLogon(SocketAddress* sender, framework::CLMGeneric* message);              // 0x005f1490
    virtual void OnText(SocketAddress* sender, framework::CLMGeneric* message);                   // 0x005f23e0
    virtual void OnGroupTextIds(SocketAddress* sender, framework::CLMGeneric* message);           // 0x005f21b0
    virtual void OnUpdateGroup(SocketAddress* sender, framework::CLMGeneric* message);            // 0x005f2ca0
    virtual void OnUpdateGroup2(SocketAddress* sender, framework::CLMGeneric* message);           // 0x005f2ed0
    virtual void OnMessage29(SocketAddress* sender, framework::CLMGeneric* message);              // 0x005f3560
    virtual void OnGroupImages(SocketAddress* sender, framework::CLMGeneric* message);            // 0x005f3790
    virtual void OnMessage31(SocketAddress* sender, framework::CLMGeneric* message);              // 0x005f39c0

    // An id nobody knows: throws the lobby's data error.
    static void OnInvalidMessage(framework::CLMGeneric* message);  // 0x603c20

    LobbySession* Session();  // the session this is a part of
};

}  // namespace s3re::game::lobby

// LobbyClient::priv::CLobbySession's virtual functions of its message handler
// part (+0x48, vtable 0x65d01c; re/classes.json): each is one of the hooked
// handlers, which get that part as their `this`. The slots the class doesn't
// override are Lobby::CLMMessageHandler's (lobby_message_handler.cpp).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"

#include <cstdint>

namespace s3re::game {

void LobbyClient_CLobbySession_OnAddGroupToGroup(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                                 framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnAddGroupToGroup2(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                                  framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnAddPlayerToGroup(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                                  framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnMessage37(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                           framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnMessage38(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                           framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnChatMessage(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                             framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnChatMessage2(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                              framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnChatResponse(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                              framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnPlayerCounts(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                              framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnServerList(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                            framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnRemoveGroup(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                             framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnRemovePlayerFromGroup(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                                       framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnPatchInfos(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                            framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnResult(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                        framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnServerNumbers(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                               framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnMessage14(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                           framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnClanLogon(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                           framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnText(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                      framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnGroupTextIds(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                              framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnUpdateGroup(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                             framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnUpdateGroup2(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                              framework::CLMGeneric* message);
void LobbyClient_CLobbySession_OnGroupImages(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                             framework::CLMGeneric* message);

void lobby::LobbySession::OnMessage15(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnAddGroupToGroup(this, sender, message);
}

void lobby::LobbySession::OnMessage32(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnAddGroupToGroup2(this, sender, message);
}

void lobby::LobbySession::OnMessage12(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnAddPlayerToGroup(this, sender, message);
}

void lobby::LobbySession::OnMessage37(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnMessage37(this, sender, message);
}

void lobby::LobbySession::OnMessage38(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnMessage38(this, sender, message);
}

void lobby::LobbySession::OnMessage11(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnChatMessage(this, sender, message);
}

void lobby::LobbySession::OnMessage30(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnChatMessage2(this, sender, message);
}

void lobby::LobbySession::OnMessage35(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnChatResponse(this, sender, message);
}

void lobby::LobbySession::OnMessage26(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnPlayerCounts(this, sender, message);
}

void lobby::LobbySession::OnMessage06(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnServerList(this, sender, message);
}

void lobby::LobbySession::OnMessage16(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnRemoveGroup(this, sender, message);
}

void lobby::LobbySession::OnMessage13(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnRemovePlayerFromGroup(this, sender, message);
}

void lobby::LobbySession::OnMessage18(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnPatchInfos(this, sender, message);
}

void lobby::LobbySession::OnMessage09(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnResult(this, sender, message);
}

void lobby::LobbySession::OnMessage27(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnServerNumbers(this, sender, message);
}

void lobby::LobbySession::OnMessage14(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnMessage14(this, sender, message);
}

void lobby::LobbySession::OnMessage36(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnClanLogon(this, sender, message);
}

void lobby::LobbySession::OnMessage21(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnText(this, sender, message);
}

void lobby::LobbySession::OnMessage20(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnGroupTextIds(this, sender, message);
}

void lobby::LobbySession::OnMessage25(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnUpdateGroup(this, sender, message);
}

void lobby::LobbySession::OnMessage33(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnUpdateGroup2(this, sender, message);
}

void lobby::LobbySession::OnMessage28(SocketAddress* sender, framework::CLMGeneric* message) {
    LobbyClient_CLobbySession_OnGroupImages(this, sender, message);
}

}  // namespace s3re::game

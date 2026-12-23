// LobbyClient::priv::CLobbySession's virtual functions of its message handler
// part (+0x48, vtable 0x65d01c; re/classes.json): each is one of the hooked
// handlers, which get that part as their `this`. The slots the class doesn't
// override are Lobby::CLMMessageHandler's (lobby_message_handler.cpp).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t __fastcall LobbyClient_CLobbySession_vf00_sub48(lobby::CLMMessageHandler* self, void* edx,
                                                              framework::CLMMessageBlock* message);
void __fastcall LobbyClient_CLobbySession_OnConnectionClosed(lobby::CLMMessageHandler* self, void* edx,
                                                             lobby::SocketAddress* address, std::uint32_t byLocal,
                                                             std::uint32_t reason);
void __fastcall LobbyClient_CLobbySession_OnAddGroupToGroup(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnAddGroupToGroup2(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnAddPlayerToGroup(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnMessage37(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnMessage38(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnChatMessage(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnChatMessage2(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_vf18_sub48(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_vf21_sub48(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_vf22_sub48(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_vf27_sub48(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnRemovePlayerFromGroup(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_vf29_sub48(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnResult(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_vf31_sub48(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnMessage14(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnClanLogon(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_vf34_sub48(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_vf35_sub48(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_vf36_sub48(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_vf37_sub48(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_vf39_sub48(lobby::CLMMessageHandler* self, void* edx,
    lobby::SocketAddress* sender, framework::CLMGeneric* message);

std::uint32_t lobby::LobbySession::Send(const framework::CLMMessageBlock* block) {
    return S3RE_CALL(0x005cbad0, LobbyClient_CLobbySession_vf00_sub48)(
        this, nullptr, const_cast<framework::CLMMessageBlock*>(block));
}

void lobby::LobbySession::OnConnectionClosed(SocketAddress* player, std::uint32_t lost, std::uint32_t kind) {
    S3RE_CALL(0x005cc840, LobbyClient_CLobbySession_OnConnectionClosed)(this, nullptr, player, lost, kind);
}

void lobby::LobbySession::OnMessage15(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d2790, LobbyClient_CLobbySession_OnAddGroupToGroup)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage32(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d3b50, LobbyClient_CLobbySession_OnAddGroupToGroup2)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage12(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d5990, LobbyClient_CLobbySession_OnAddPlayerToGroup)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage37(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d5f60, LobbyClient_CLobbySession_OnMessage37)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage38(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d6520, LobbyClient_CLobbySession_OnMessage38)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage11(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d0800, LobbyClient_CLobbySession_OnChatMessage)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage30(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d1610, LobbyClient_CLobbySession_OnChatMessage2)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage35(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d2420, LobbyClient_CLobbySession_vf18_sub48)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage26(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d8580, LobbyClient_CLobbySession_vf21_sub48)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage06(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005cd310, LobbyClient_CLobbySession_vf22_sub48)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage16(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d5360, LobbyClient_CLobbySession_vf27_sub48)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage13(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d6af0, LobbyClient_CLobbySession_OnRemovePlayerFromGroup)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage18(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005ccc50, LobbyClient_CLobbySession_vf29_sub48)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage09(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005cd820, LobbyClient_CLobbySession_OnResult)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage27(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d96b0, LobbyClient_CLobbySession_vf31_sub48)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage14(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d7300, LobbyClient_CLobbySession_OnMessage14)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage36(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d7830, LobbyClient_CLobbySession_OnClanLogon)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage21(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d8270, LobbyClient_CLobbySession_vf34_sub48)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage20(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d7d60, LobbyClient_CLobbySession_vf35_sub48)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage25(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d8a50, LobbyClient_CLobbySession_vf36_sub48)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage33(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d9090, LobbyClient_CLobbySession_vf37_sub48)(this, nullptr, sender, message);
}

void lobby::LobbySession::OnMessage28(SocketAddress* sender, framework::CLMGeneric* message) {
    S3RE_CALL(0x005d4e50, LobbyClient_CLobbySession_vf39_sub48)(this, nullptr, sender, message);
}

}  // namespace s3re::game

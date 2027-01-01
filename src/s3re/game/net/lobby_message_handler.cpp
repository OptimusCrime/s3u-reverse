// The handler of the lobby server's messages (Dirk\Lobby.cpp): one virtual function per message id. The class itself
// handles none of them: each is an assertion that throws the lobby's data error.

#include "game/debug_log.h"
#include "game/framework/win32_exceptions.h"
#include "game/net/lobby_message_handler.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/message_handler.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "system/compiler.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace s3re::game {

constexpr std::int32_t kLineInvalidMessage = 821;  // Dirk\protocol.cpp

// A failed ASSERT(condition) at Dirk\Lobby.cpp `line` (`condition`: the
// expression's text): throws the lobby's data error.
[[noreturn]] void LobbyAssertFailed(const GameText& condition, std::int32_t line) {
    const std::string file = texts::kLobbyFile.c_str();
    const std::string text = condition.c_str();
    Lobby_ThrowDataError(&text, &file, line);
    S3RE_UNREACHABLE();  // ThrowDataError never returns
}

// ASSERT(false) at Dirk\Lobby.cpp `line`: throws the lobby's data error.
[[noreturn]] void LobbyAssertFalse(std::int32_t line) { LobbyAssertFailed(texts::kFalse, line); }

// A lobby message the client doesn't expect: an assertion that throws (the lobby session then reports the error and
// closes).
#define S3RE_LOBBY_UNHANDLED(slot, line)                                                                        \
    void lobby::CLMMessageHandler::slot(lobby::SocketAddress* /*sender*/, framework::CLMGeneric* /*message*/) { \
        LobbyAssertFalse(line);                                                                                 \
    }

// The same for a closed connection.
void lobby::CLMMessageHandler::OnConnectionClosed(lobby::SocketAddress* /*player*/, bool /*lost*/,
                                                  std::uint32_t /*kind*/) {
    LobbyAssertFalse(0xa8f);
}

// The filters accept everything, and a timeout request is ignored.
bool lobby::CLMMessageHandler::FilterMessageBegin(framework::CLMMessageBlock* /*block*/) { return true; }
bool lobby::CLMMessageHandler::FilterMessage(framework::CLMMessageBlock* /*block*/,
                                             framework::CLMGeneric* /*message*/) {
    return true;
}
bool lobby::CLMMessageHandler::FilterMessageEnd(framework::CLMMessageBlock* /*block*/) { return true; }
void lobby::CLMMessageHandler::AdjustTimeout(lobby::SocketAddress* /*player*/, std::uint32_t /*value*/) {}

// clang-format off
S3RE_LOBBY_UNHANDLED(OnMessage04, 0xa96)
S3RE_LOBBY_UNHANDLED(OnMessage05, 0xa9d)
S3RE_LOBBY_UNHANDLED(OnServerList, 0xaa4)
S3RE_LOBBY_UNHANDLED(OnMessage07, 0xaab)
S3RE_LOBBY_UNHANDLED(OnMessage08, 0xab2)
S3RE_LOBBY_UNHANDLED(OnResult, 0xab9)
S3RE_LOBBY_UNHANDLED(OnMessage10, 0xabe)
S3RE_LOBBY_UNHANDLED(OnChatMessage, 0xac5)
S3RE_LOBBY_UNHANDLED(OnChatMessage2, 0xaca)
S3RE_LOBBY_UNHANDLED(OnMessage34, 0xacf)
S3RE_LOBBY_UNHANDLED(OnChatResponse, 0xad4)
S3RE_LOBBY_UNHANDLED(OnAddPlayerToGroup, 0xad9)
S3RE_LOBBY_UNHANDLED(OnAddPlayerToGroup2, 0xade)
S3RE_LOBBY_UNHANDLED(OnAddPlayerToGroup3, 0xae3)
S3RE_LOBBY_UNHANDLED(OnRemovePlayerFromGroup, 0xaea)
S3RE_LOBBY_UNHANDLED(OnOwnPlayer, 0xaef)
S3RE_LOBBY_UNHANDLED(OnClanLogon, 0xaf4)
S3RE_LOBBY_UNHANDLED(OnAddGroupToGroup, 0xaf9)
S3RE_LOBBY_UNHANDLED(OnAddGroupToGroup2, 0xafe)
S3RE_LOBBY_UNHANDLED(OnRemoveGroup, 0xb05)
S3RE_LOBBY_UNHANDLED(OnMessage17, 0xb0c)
S3RE_LOBBY_UNHANDLED(OnPatchInfos, 0xb13)
S3RE_LOBBY_UNHANDLED(OnGroupTextIds, 0xb18)
S3RE_LOBBY_UNHANDLED(OnText, 0xb1d)
S3RE_LOBBY_UNHANDLED(OnMessage22, 0xb22)
S3RE_LOBBY_UNHANDLED(OnMessage23, 0xb27)
S3RE_LOBBY_UNHANDLED(OnMessage24, 0xb2c)
S3RE_LOBBY_UNHANDLED(OnUpdateGroup, 0xb31)
S3RE_LOBBY_UNHANDLED(OnUpdateGroup2, 0xb36)
S3RE_LOBBY_UNHANDLED(OnPlayerCounts, 0xb3b)
S3RE_LOBBY_UNHANDLED(OnServerNumbers, 0xb40)
S3RE_LOBBY_UNHANDLED(OnMessage29, 0xb45)
S3RE_LOBBY_UNHANDLED(OnGroupImages, 0xb4a)
S3RE_LOBBY_UNHANDLED(OnMessage31, 0xb4f)

S3RE_METHOD(0x005ef190, lobby::CLMMessageHandler::OnMessage04);
S3RE_METHOD(0x005ef3c0, lobby::CLMMessageHandler::OnMessage05);
S3RE_METHOD(0x005ef5f0, lobby::CLMMessageHandler::OnServerList);
S3RE_METHOD(0x005ef820, lobby::CLMMessageHandler::OnMessage07);
S3RE_METHOD(0x005efa50, lobby::CLMMessageHandler::OnMessage08);
S3RE_METHOD(0x005efc80, lobby::CLMMessageHandler::OnResult);
S3RE_METHOD(0x005efeb0, lobby::CLMMessageHandler::OnMessage10);
S3RE_METHOD(0x005f00e0, lobby::CLMMessageHandler::OnChatMessage);
S3RE_METHOD(0x005f0310, lobby::CLMMessageHandler::OnChatMessage2);
S3RE_METHOD(0x005f0540, lobby::CLMMessageHandler::OnMessage34);
S3RE_METHOD(0x005f0770, lobby::CLMMessageHandler::OnChatResponse);
S3RE_METHOD(0x005f09a0, lobby::CLMMessageHandler::OnAddPlayerToGroup);
S3RE_METHOD(0x005f0bd0, lobby::CLMMessageHandler::OnAddPlayerToGroup2);
S3RE_METHOD(0x005f0e00, lobby::CLMMessageHandler::OnAddPlayerToGroup3);
S3RE_METHOD(0x005f1030, lobby::CLMMessageHandler::OnRemovePlayerFromGroup);
S3RE_METHOD(0x005f1260, lobby::CLMMessageHandler::OnOwnPlayer);
S3RE_METHOD(0x005f1490, lobby::CLMMessageHandler::OnClanLogon);
S3RE_METHOD(0x005f16c0, lobby::CLMMessageHandler::OnAddGroupToGroup);
S3RE_METHOD(0x005f18f0, lobby::CLMMessageHandler::OnAddGroupToGroup2);
S3RE_METHOD(0x005f1b20, lobby::CLMMessageHandler::OnRemoveGroup);
S3RE_METHOD(0x005f1d50, lobby::CLMMessageHandler::OnMessage17);
S3RE_METHOD(0x005f1f80, lobby::CLMMessageHandler::OnPatchInfos);
S3RE_METHOD(0x005f21b0, lobby::CLMMessageHandler::OnGroupTextIds);
S3RE_METHOD(0x005f23e0, lobby::CLMMessageHandler::OnText);
S3RE_METHOD(0x005f2610, lobby::CLMMessageHandler::OnMessage22);
S3RE_METHOD(0x005f2840, lobby::CLMMessageHandler::OnMessage23);
S3RE_METHOD(0x005f2a70, lobby::CLMMessageHandler::OnMessage24);
S3RE_METHOD(0x005f2ca0, lobby::CLMMessageHandler::OnUpdateGroup);
S3RE_METHOD(0x005f2ed0, lobby::CLMMessageHandler::OnUpdateGroup2);
S3RE_METHOD(0x005f3100, lobby::CLMMessageHandler::OnPlayerCounts);
S3RE_METHOD(0x005f3330, lobby::CLMMessageHandler::OnServerNumbers);
S3RE_METHOD(0x005f3560, lobby::CLMMessageHandler::OnMessage29);
S3RE_METHOD(0x005f3790, lobby::CLMMessageHandler::OnGroupImages);
S3RE_METHOD(0x005f39c0, lobby::CLMMessageHandler::OnMessage31);
// clang-format on

// Hands a message from the lobby server to the handler for its id; an unknown id is an invalid message.
void lobby::CLMMessageHandler::Dispatch(framework::CLMMessageBlock* block, framework::CLMGeneric* message) {
    lobby::SocketAddress* const sender = block->GetAddress();
    const std::uint32_t id = static_cast<std::uint8_t>(message->GetId());
    // clang-format off
    switch (id) {  // ids 4..38 except 19
    case 4: OnMessage04(sender, message); return;
    case 5: OnMessage05(sender, message); return;
    case 6: OnServerList(sender, message); return;
    case 7: OnMessage07(sender, message); return;
    case 8: OnMessage08(sender, message); return;
    case 9: OnResult(sender, message); return;
    case 10: OnMessage10(sender, message); return;
    case 11: OnChatMessage(sender, message); return;
    case 12: OnAddPlayerToGroup(sender, message); return;
    case 13: OnRemovePlayerFromGroup(sender, message); return;
    case 14: OnOwnPlayer(sender, message); return;
    case 15: OnAddGroupToGroup(sender, message); return;
    case 16: OnRemoveGroup(sender, message); return;
    case 17: OnMessage17(sender, message); return;
    case 18: OnPatchInfos(sender, message); return;
    case 20: OnGroupTextIds(sender, message); return;
    case 21: OnText(sender, message); return;
    case 22: OnMessage22(sender, message); return;
    case 23: OnMessage23(sender, message); return;
    case 24: OnMessage24(sender, message); return;
    case 25: OnUpdateGroup(sender, message); return;
    case 26: OnPlayerCounts(sender, message); return;
    case 27: OnServerNumbers(sender, message); return;
    case 28: OnGroupImages(sender, message); return;
    case 29: OnMessage29(sender, message); return;
    case 30: OnChatMessage2(sender, message); return;
    case 31: OnMessage31(sender, message); return;
    case 32: OnAddGroupToGroup2(sender, message); return;
    case 33: OnUpdateGroup2(sender, message); return;
    case 34: OnMessage34(sender, message); return;
    case 35: OnChatResponse(sender, message); return;
    case 36: OnClanLogon(sender, message); return;
    case 37: OnAddPlayerToGroup2(sender, message); return;
    case 38: OnAddPlayerToGroup3(sender, message); return;
    default: break;
    }
    // clang-format on
    OnInvalidMessage(message);
}

void lobby::CLMMessageHandler::OnInvalidMessage(framework::CLMGeneric* message) {
    DebugLog(texts::kInvalidMessage, message->GetId() & 0xFF);
    const std::string file = texts::kProtocolFile.c_str();
    const std::string expression = texts::kFalse.c_str();
    Lobby_ThrowDataError(&expression, &file, kLineInvalidMessage);
}

S3RE_METHOD(0x005eec50, lobby::CLMMessageHandler::Dispatch);
S3RE_METHOD(0x00603c20, lobby::CLMMessageHandler::OnInvalidMessage);

}  // namespace s3re::game

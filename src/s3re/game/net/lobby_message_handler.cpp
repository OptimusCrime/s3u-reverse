// The handler of the lobby server's messages (Dirk\Lobby.cpp): one virtual function per message id. The class itself
// handles none of them: each is an assertion that throws the lobby's data error.

#include "game/framework/win32_exceptions.h"
#include "game/net/lobby_invalid_message.h"
#include "game/net/lobby_message_handler.h"
#include "game/call.h"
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

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {}  // namespace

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
void lobby::CLMMessageHandler::OnConnectionClosed(lobby::SocketAddress* /*player*/, std::uint32_t /*lost*/,
                                                  std::uint32_t /*kind*/) {
    LobbyAssertFalse(0xa8f);
}

// The filters accept everything, and a timeout request is ignored.
std::uint32_t lobby::CLMMessageHandler::FilterMessageBegin(framework::CLMMessageBlock* /*block*/) { return 1; }
std::uint32_t lobby::CLMMessageHandler::FilterMessage(framework::CLMMessageBlock* /*block*/,
                                                      framework::CLMGeneric* /*message*/) {
    return 1;
}
std::uint32_t lobby::CLMMessageHandler::FilterMessageEnd(framework::CLMMessageBlock* /*block*/) { return 1; }
void lobby::CLMMessageHandler::AdjustTimeout(lobby::SocketAddress* /*player*/, std::uint32_t /*value*/) {}

// clang-format off
S3RE_LOBBY_UNHANDLED(OnMessage04, 0xa96)
S3RE_LOBBY_UNHANDLED(OnMessage05, 0xa9d)
S3RE_LOBBY_UNHANDLED(OnMessage06, 0xaa4)
S3RE_LOBBY_UNHANDLED(OnMessage07, 0xaab)
S3RE_LOBBY_UNHANDLED(OnMessage08, 0xab2)
S3RE_LOBBY_UNHANDLED(OnMessage09, 0xab9)
S3RE_LOBBY_UNHANDLED(OnMessage10, 0xabe)
S3RE_LOBBY_UNHANDLED(OnMessage11, 0xac5)
S3RE_LOBBY_UNHANDLED(OnMessage30, 0xaca)
S3RE_LOBBY_UNHANDLED(OnMessage34, 0xacf)
S3RE_LOBBY_UNHANDLED(OnMessage35, 0xad4)
S3RE_LOBBY_UNHANDLED(OnMessage12, 0xad9)
S3RE_LOBBY_UNHANDLED(OnMessage37, 0xade)
S3RE_LOBBY_UNHANDLED(OnMessage38, 0xae3)
S3RE_LOBBY_UNHANDLED(OnMessage13, 0xaea)
S3RE_LOBBY_UNHANDLED(OnMessage14, 0xaef)
S3RE_LOBBY_UNHANDLED(OnMessage36, 0xaf4)
S3RE_LOBBY_UNHANDLED(OnMessage15, 0xaf9)
S3RE_LOBBY_UNHANDLED(OnMessage32, 0xafe)
S3RE_LOBBY_UNHANDLED(OnMessage16, 0xb05)
S3RE_LOBBY_UNHANDLED(OnMessage17, 0xb0c)
S3RE_LOBBY_UNHANDLED(OnMessage18, 0xb13)
S3RE_LOBBY_UNHANDLED(OnMessage20, 0xb18)
S3RE_LOBBY_UNHANDLED(OnMessage21, 0xb1d)
S3RE_LOBBY_UNHANDLED(OnMessage22, 0xb22)
S3RE_LOBBY_UNHANDLED(OnMessage23, 0xb27)
S3RE_LOBBY_UNHANDLED(OnMessage24, 0xb2c)
S3RE_LOBBY_UNHANDLED(OnMessage25, 0xb31)
S3RE_LOBBY_UNHANDLED(OnMessage33, 0xb36)
S3RE_LOBBY_UNHANDLED(OnMessage26, 0xb3b)
S3RE_LOBBY_UNHANDLED(OnMessage27, 0xb40)
S3RE_LOBBY_UNHANDLED(OnMessage29, 0xb45)
S3RE_LOBBY_UNHANDLED(OnMessage28, 0xb4a)
S3RE_LOBBY_UNHANDLED(OnMessage31, 0xb4f)

S3RE_METHOD(0x005ef190, lobby::CLMMessageHandler::OnMessage04);
S3RE_METHOD(0x005ef3c0, lobby::CLMMessageHandler::OnMessage05);
S3RE_METHOD(0x005ef5f0, lobby::CLMMessageHandler::OnMessage06);
S3RE_METHOD(0x005ef820, lobby::CLMMessageHandler::OnMessage07);
S3RE_METHOD(0x005efa50, lobby::CLMMessageHandler::OnMessage08);
S3RE_METHOD(0x005efc80, lobby::CLMMessageHandler::OnMessage09);
S3RE_METHOD(0x005efeb0, lobby::CLMMessageHandler::OnMessage10);
S3RE_METHOD(0x005f00e0, lobby::CLMMessageHandler::OnMessage11);
S3RE_METHOD(0x005f0310, lobby::CLMMessageHandler::OnMessage30);
S3RE_METHOD(0x005f0540, lobby::CLMMessageHandler::OnMessage34);
S3RE_METHOD(0x005f0770, lobby::CLMMessageHandler::OnMessage35);
S3RE_METHOD(0x005f09a0, lobby::CLMMessageHandler::OnMessage12);
S3RE_METHOD(0x005f0bd0, lobby::CLMMessageHandler::OnMessage37);
S3RE_METHOD(0x005f0e00, lobby::CLMMessageHandler::OnMessage38);
S3RE_METHOD(0x005f1030, lobby::CLMMessageHandler::OnMessage13);
S3RE_METHOD(0x005f1260, lobby::CLMMessageHandler::OnMessage14);
S3RE_METHOD(0x005f1490, lobby::CLMMessageHandler::OnMessage36);
S3RE_METHOD(0x005f16c0, lobby::CLMMessageHandler::OnMessage15);
S3RE_METHOD(0x005f18f0, lobby::CLMMessageHandler::OnMessage32);
S3RE_METHOD(0x005f1b20, lobby::CLMMessageHandler::OnMessage16);
S3RE_METHOD(0x005f1d50, lobby::CLMMessageHandler::OnMessage17);
S3RE_METHOD(0x005f1f80, lobby::CLMMessageHandler::OnMessage18);
S3RE_METHOD(0x005f21b0, lobby::CLMMessageHandler::OnMessage20);
S3RE_METHOD(0x005f23e0, lobby::CLMMessageHandler::OnMessage21);
S3RE_METHOD(0x005f2610, lobby::CLMMessageHandler::OnMessage22);
S3RE_METHOD(0x005f2840, lobby::CLMMessageHandler::OnMessage23);
S3RE_METHOD(0x005f2a70, lobby::CLMMessageHandler::OnMessage24);
S3RE_METHOD(0x005f2ca0, lobby::CLMMessageHandler::OnMessage25);
S3RE_METHOD(0x005f2ed0, lobby::CLMMessageHandler::OnMessage33);
S3RE_METHOD(0x005f3100, lobby::CLMMessageHandler::OnMessage26);
S3RE_METHOD(0x005f3330, lobby::CLMMessageHandler::OnMessage27);
S3RE_METHOD(0x005f3560, lobby::CLMMessageHandler::OnMessage29);
S3RE_METHOD(0x005f3790, lobby::CLMMessageHandler::OnMessage28);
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
    case 6: OnMessage06(sender, message); return;
    case 7: OnMessage07(sender, message); return;
    case 8: OnMessage08(sender, message); return;
    case 9: OnMessage09(sender, message); return;
    case 10: OnMessage10(sender, message); return;
    case 11: OnMessage11(sender, message); return;
    case 12: OnMessage12(sender, message); return;
    case 13: OnMessage13(sender, message); return;
    case 14: OnMessage14(sender, message); return;
    case 15: OnMessage15(sender, message); return;
    case 16: OnMessage16(sender, message); return;
    case 17: OnMessage17(sender, message); return;
    case 18: OnMessage18(sender, message); return;
    case 20: OnMessage20(sender, message); return;
    case 21: OnMessage21(sender, message); return;
    case 22: OnMessage22(sender, message); return;
    case 23: OnMessage23(sender, message); return;
    case 24: OnMessage24(sender, message); return;
    case 25: OnMessage25(sender, message); return;
    case 26: OnMessage26(sender, message); return;
    case 27: OnMessage27(sender, message); return;
    case 28: OnMessage28(sender, message); return;
    case 29: OnMessage29(sender, message); return;
    case 30: OnMessage30(sender, message); return;
    case 31: OnMessage31(sender, message); return;
    case 32: OnMessage32(sender, message); return;
    case 33: OnMessage33(sender, message); return;
    case 34: OnMessage34(sender, message); return;
    case 35: OnMessage35(sender, message); return;
    case 36: OnMessage36(sender, message); return;
    case 37: OnMessage37(sender, message); return;
    case 38: OnMessage38(sender, message); return;
    default: break;
    }
    // clang-format on
    Lobby_CLMMessageHandler_OnInvalidMessage(this, block, message);
}

S3RE_METHOD(0x005eec50, lobby::CLMMessageHandler::Dispatch);

}  // namespace s3re::game

#pragma once

// Lobby::CLMMessageHandler (Dirk\Lobby.cpp; vtable 0x65d108, 41 slots): what
// the lobby protocol hands its messages to. A real C++ virtual class
// (docs/history/virtual_classes_plan.md); LobbyClient::priv::CLobbySession derives
// from it. Its own base Lobby::CMessageHandler has no vtable and no data.

#include <cstdint>

namespace s3re::game::framework {
struct CLMGeneric;
struct CLMMessageBlock;
}  // namespace s3re::game::framework

namespace s3re::game::lobby {

struct LobbySession;
struct SocketAddress;

struct CLMMessageHandler {
    virtual std::uint32_t Send(const framework::CLMMessageBlock* block) = 0;  // +0x00
    // The filters of a received block (AL: accepted; CLobbyProtocol::FilterReceivedBlock).
    virtual std::uint32_t FilterMessageBegin(framework::CLMMessageBlock* block);  // +0x04: 0x5eec30
    // +0x08: 0x5eec40
    virtual std::uint32_t FilterMessage(framework::CLMMessageBlock* block, framework::CLMGeneric* message);
    virtual std::uint32_t FilterMessageEnd(framework::CLMMessageBlock* block);                 // +0x0c: 0x5eec30
    virtual void Dispatch(framework::CLMMessageBlock* block, framework::CLMGeneric* message);  // +0x10: 0x5eec50
    // +0x14: 0x5eef60
    virtual void OnConnectionClosed(SocketAddress* player, std::uint32_t lost, std::uint32_t kind);
    // The connection timeout a player asks for (CLMAdjustTimeout's value).
    virtual void AdjustTimeout(SocketAddress* player, std::uint32_t value);  // +0x18: 0x45c380 (does nothing)
    // The handlers of the server's messages, named by message id (Dispatch's
    // switch, jump table 0x5eeed4). CLMMessageHandler's own are assertions
    // that throw.
    virtual void OnMessage15(SocketAddress* sender, framework::CLMGeneric* message);  // +0x1c: 0x005f16c0
    virtual void OnMessage32(SocketAddress* sender, framework::CLMGeneric* message);  // +0x20: 0x005f18f0
    virtual void OnMessage12(SocketAddress* sender, framework::CLMGeneric* message);  // +0x24: 0x005f09a0
    virtual void OnMessage37(SocketAddress* sender, framework::CLMGeneric* message);  // +0x28: 0x005f0bd0
    virtual void OnMessage38(SocketAddress* sender, framework::CLMGeneric* message);  // +0x2c: 0x005f0e00
    virtual void OnMessage23(SocketAddress* sender, framework::CLMGeneric* message);  // +0x30: 0x005f2840
    virtual void OnMessage24(SocketAddress* sender, framework::CLMGeneric* message);  // +0x34: 0x005f2a70
    virtual void OnMessage17(SocketAddress* sender, framework::CLMGeneric* message);  // +0x38: 0x005f1d50
    virtual void OnMessage11(SocketAddress* sender, framework::CLMGeneric* message);  // +0x3c: 0x005f00e0
    virtual void OnMessage30(SocketAddress* sender, framework::CLMGeneric* message);  // +0x40: 0x005f0310
    virtual void OnMessage34(SocketAddress* sender, framework::CLMGeneric* message);  // +0x44: 0x005f0540
    virtual void OnMessage35(SocketAddress* sender, framework::CLMGeneric* message);  // +0x48: 0x005f0770
    virtual void OnMessage05(SocketAddress* sender, framework::CLMGeneric* message);  // +0x4c: 0x005ef3c0
    virtual void OnMessage22(SocketAddress* sender, framework::CLMGeneric* message);  // +0x50: 0x005f2610
    virtual void OnMessage26(SocketAddress* sender, framework::CLMGeneric* message);  // +0x54: 0x005f3100
    virtual void OnMessage06(SocketAddress* sender, framework::CLMGeneric* message);  // +0x58: 0x005ef5f0
    virtual void OnMessage07(SocketAddress* sender, framework::CLMGeneric* message);  // +0x5c: 0x005ef820
    virtual void OnMessage08(SocketAddress* sender, framework::CLMGeneric* message);  // +0x60: 0x005efa50
    virtual void OnMessage10(SocketAddress* sender, framework::CLMGeneric* message);  // +0x64: 0x005efeb0
    virtual void OnMessage04(SocketAddress* sender, framework::CLMGeneric* message);  // +0x68: 0x005ef190
    virtual void OnMessage16(SocketAddress* sender, framework::CLMGeneric* message);  // +0x6c: 0x005f1b20
    virtual void OnMessage13(SocketAddress* sender, framework::CLMGeneric* message);  // +0x70: 0x005f1030
    virtual void OnMessage18(SocketAddress* sender, framework::CLMGeneric* message);  // +0x74: 0x005f1f80
    virtual void OnMessage09(SocketAddress* sender, framework::CLMGeneric* message);  // +0x78: 0x005efc80
    virtual void OnMessage27(SocketAddress* sender, framework::CLMGeneric* message);  // +0x7c: 0x005f3330
    virtual void OnMessage14(SocketAddress* sender, framework::CLMGeneric* message);  // +0x80: 0x005f1260
    virtual void OnMessage36(SocketAddress* sender, framework::CLMGeneric* message);  // +0x84: 0x005f1490
    virtual void OnMessage21(SocketAddress* sender, framework::CLMGeneric* message);  // +0x88: 0x005f23e0
    virtual void OnMessage20(SocketAddress* sender, framework::CLMGeneric* message);  // +0x8c: 0x005f21b0
    virtual void OnMessage25(SocketAddress* sender, framework::CLMGeneric* message);  // +0x90: 0x005f2ca0
    virtual void OnMessage33(SocketAddress* sender, framework::CLMGeneric* message);  // +0x94: 0x005f2ed0
    virtual void OnMessage29(SocketAddress* sender, framework::CLMGeneric* message);  // +0x98: 0x005f3560
    virtual void OnMessage28(SocketAddress* sender, framework::CLMGeneric* message);  // +0x9c: 0x005f3790
    virtual void OnMessage31(SocketAddress* sender, framework::CLMGeneric* message);  // +0xa0: 0x005f39c0

    LobbySession* Session();  // the session this is a part of
};
static_assert(sizeof(void*) != 4 || sizeof(CLMMessageHandler) == 4);

}  // namespace s3re::game::lobby

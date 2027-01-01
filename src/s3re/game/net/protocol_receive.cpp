// The receiving side of the lobby protocol: takes a block of messages a player sent, checks it with the message handler
// and hands its messages out (Dirk\protocol.cpp).

#include "game/net/protocol_player_state.h"
#include "game/net/lobby_errors_layout.h"
#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "game/net/protocol.h"
#include "game/texts.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/net/socket_address.h"
#include "game/tables.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {}  // namespace s3re::game
namespace s3re::game {

namespace {

using lobby_protocol::IdVector;
using lobby_protocol::MessageVector;

// Message ids (the first header byte).
constexpr std::uint8_t kIdAcknowledge = 0;       // CLMAcknowledgeMessages
constexpr std::uint8_t kIdMinMissing = 1;        // CLMMinMissingAcknowledge
constexpr std::uint8_t kIdCloseConnection = 3;   // CLMCloseConnection
constexpr std::uint8_t kIdAdjustTimeout = 254;   // CLMAdjustConnectionTimeout
constexpr std::uint8_t kIdOpenConnection = 255;  // CLMOpenConnection
constexpr std::uint32_t kGuaranteedFirstId = 1;  // the message id an open connection must come with

constexpr std::int32_t kLineNotClosed = 1979;
constexpr std::int32_t kLineFilterBegin = 1983;
constexpr std::int32_t kLineNeedsProtocol = 2010;
constexpr std::int32_t kLineFilter = 2013;
constexpr std::int32_t kLineFilterEnd = 2017;
constexpr std::int32_t kLineGuaranteed = 1910;
constexpr std::int32_t kLineFirstIdIs1 = 1911;

bool Low(std::uint32_t al) { return static_cast<std::uint8_t>(al) != 0; }

bool KnowsPlayer(lobby_protocol::LobbyProtocol* self, lobby::SocketAddress* key) { return Low(self->HasPlayer(key)); }

// vMsgs[i], checked.
framework::CLMGeneric* MessageAt(MessageVector* messages, std::uint32_t i) {
    return &messages->At(static_cast<std::int32_t>(i));
}

std::uint8_t IdAt(MessageVector* messages, std::uint32_t i) {
    return static_cast<std::uint8_t>((MessageAt(messages, i))->GetId());
}

// The block's messages.
void TakeMessages(framework::CLMMessageBlock* msg, MessageVector* messages) { *messages = msg->GetMessages(); }

// An acknowledgement's id list, read and dropped.
void ReadIdList(framework::CLMGeneric* message) { message->ReadDwordList(); }

}  // namespace

// Checks a block of messages a lobby player sent before it is processed: the player's connection must be open, the
// message handler must accept the block and each message, and a player without a protocol may not send acknowledgements
// or a close; the block's messages are stored in `messages`.
void lobby_protocol::LobbyProtocol::FilterReceivedBlock(s3re::game::lobby::SocketAddress* key,
                                                        framework::CLMMessageBlock* msg,
                                                        s3re::game::lobby_protocol::MessageVector* messages) {
    const auto* const p = this;
    if (KnowsPlayer(this, key) && Low(GetPlayer(key)->IsClosedOrIdle())) {
        protocol::CheckFailed(texts::kProtocolNotClosed, kLineNotClosed);
    }
    if (!Low(p->listener->FilterMessageBegin(msg))) {
        protocol::CheckFailed(texts::kFilterMessageBegin, kLineFilterBegin);
    }
    TakeMessages(msg, messages);
    for (std::uint32_t i = 0; i < messages->size(); ++i) {
        if (!KnowsPlayer(this, key)) {
            // Ids 0 and 3 need the player's protocol.
            const bool refused = IdAt(messages, i) == kIdAcknowledge || IdAt(messages, i) == kIdCloseConnection;
            if (refused) {
                if (IdAt(messages, i) == kIdAcknowledge) {
                    ReadIdList(MessageAt(messages, i));
                }
                protocol::CheckFailedFormatted(texts::kFalse, kLineNeedsProtocol, texts::kNeedsExistingProtocol,
                                               IdAt(messages, i));
            }
        }
        if (!Low(p->listener->FilterMessage(msg, MessageAt(messages, i)))) {
            protocol::CheckFailed(texts::kFilterMessage, kLineFilter);
        }
    }
    const std::uint32_t ended = p->listener->FilterMessageEnd(msg);
    if (!Low(ended)) {
        protocol::CheckFailed(texts::kFilterMessageEnd, kLineFilterEnd);
    }
}

S3RE_METHOD(0x006081b0, lobby_protocol::LobbyProtocol::FilterReceivedBlock);

namespace {

// The block's messages.
void CopyMessages(framework::CLMMessageBlock* msg, MessageVector* messages) { *messages = msg->GetMessages(); }

}  // namespace

// Hands the messages of a block received from a lobby player to the protocol (acknowledgements, close and open
// requests) or, when delivering, to the message handler; afterwards the player's protocol learns the block's sequence
// number and acknowledgement.
void lobby_protocol::LobbyProtocol::HandleBlockMessages(s3re::game::lobby::SocketAddress* key,
                                                        s3re::game::framework::CLMMessageBlock* msg,
                                                        s3re::game::lobby_protocol::MessageVector* messages,
                                                        std::uint32_t haveMessages, std::uint32_t updatePlayer,
                                                        std::uint32_t* index, std::uint32_t deliver) {
    const auto* const p = this;
    const bool delivering = Low(deliver);
    bool minMissingSeen = false;
    std::uint32_t minMissing = 0;  // (read only after an id 1 message set it)
    if (!Low(haveMessages)) {
        CopyMessages(msg, messages);
    }
    const std::uint32_t firstId = msg->FirstMessageId();
    for (*index = 0; *index < messages->size(); ++*index) {
        switch (IdAt(messages, *index)) {
        case kIdMinMissing:
            OnMinMissingAcknowledge(key, MessageAt(messages, *index));
            minMissing = (MessageAt(messages, *index))->GetDwordPayload();
            minMissingSeen = true;
            break;
        case kIdAcknowledge: AcknowledgeMessageIds(key, MessageAt(messages, *index)); break;
        case kIdCloseConnection:
            if (delivering) {
                OnCloseConnection(key, MessageAt(messages, *index));
            }
            break;
        case kIdAdjustTimeout:
            if (delivering) {
                framework::CLMGeneric* const message = MessageAt(messages, *index);
                const std::uint32_t value = message->FirstDword();
                p->listener->AdjustTimeout(key, value);
            }
            break;
        case kIdOpenConnection:
            if (firstId == 0) {
                protocol::CheckFailed(texts::kMsgIdGuaranteed, kLineGuaranteed);
            }
            if (firstId != kGuaranteedFirstId) {
                protocol::CheckFailedFormatted(texts::kMsgIdIs1, kLineFirstIdIs1, texts::kOpenConnectionNeedsId1,
                                               firstId);
            }
            OnOpenConnection(key, MessageAt(messages, *index), deliver);
            break;
        default:
            if (delivering) {
                p->listener->Dispatch(msg, MessageAt(messages, *index));
            }
            break;
        }
    }
    if (Low(updatePlayer) && KnowsPlayer(this, key)) {
        if (firstId != 0) {
            GetPlayer(key)->TakeInSequence(firstId);
        }
        if (minMissingSeen) {
            GetPlayer(key)->AcknowledgeUpTo(minMissing);
        }
    }
}

S3RE_METHOD(0x006079d0, lobby_protocol::LobbyProtocol::HandleBlockMessages);

namespace {

// PlayerProtocol::GetState: still opening, not closed on errors
constexpr std::int32_t kStateOpening = 1;
constexpr std::uint32_t kWithPort = 1;

// The locals of ReceiveData.
struct ReceiveFrame {
    lobby_protocol::LobbyProtocol* self;
    lobby::SocketAddress* key;
    MessageVector* messages;
    framework::CLMMessageBlock* block;  // the received block
    framework::CLMMessageBlock* held;   // a held-back block taken from the player's protocol
    std::uint32_t index;                // the message being handled (HandleBlockMessages' *i)
    bool tookBlock;                     // the player's protocol took the block (0x6076bd)
};

std::uint32_t PlayerState(lobby_protocol::LobbyProtocol* self, lobby::SocketAddress* key) {
    return self->GetPlayer(key)->GetState();
}

// Closes the player's protocol unless it is still opening.
void CloseUnlessOpening(lobby_protocol::LobbyProtocol* self, lobby::SocketAddress* key) {
    if (static_cast<std::int32_t>(PlayerState(self, key)) != kStateOpening) {
        self->GetPlayer(key)->SetClosed();
    }
}

void HandleMessages(ReceiveFrame* f, framework::CLMMessageBlock* block, bool haveMessages, bool updatePlayer,
                    std::uint8_t deliver) {
    f->self->HandleBlockMessages(f->key, block, f->messages, haveMessages ? 1u : 0u, updatePlayer ? 1u : 0u, &f->index,
                                 deliver);
}

// One try.
void ReceiveOnce(ReceiveFrame* f) {
    f->self->FilterReceivedBlock(f->key, f->block, f->messages);
    const auto onlyAcks = static_cast<std::uint8_t>(Lobby_MessagesHaveOnlyIds0And1(f->self, f->messages));
    const bool takeSequence = !KnowsPlayer(f->self, f->key) && onlyAcks == 0;
    std::uint8_t deliver = 1;
    if (KnowsPlayer(f->self, f->key)) {
        deliver = static_cast<std::uint8_t>(f->self->GetPlayer(f->key)->ReceiveBlock(f->block, onlyAcks));
        f->tookBlock = true;
        while (Low(f->self->GetPlayer(f->key)->TakeNextBlock(f->held))) {
            HandleMessages(f, f->held, false, false, 1);
        }
        f->index = 0;
        f->tookBlock = false;
    }
    HandleMessages(f, f->block, true, takeSequence, deliver);
}

// Malformed data.
void OnDataError(ReceiveFrame* f) {
    lobby::SocketAddress* const address = f->key;
    const std::string text = address->GetText(kWithPort);
    DebugLog(texts::kGotDataError, text.c_str(), f->index);
    if (KnowsPlayer(f->self, f->key)) {
        DebugLog(texts::kIntFormat, PlayerState(f->self, f->key));
    }
    if (KnowsPlayer(f->self, f->key)) {
        CloseUnlessOpening(f->self, f->key);
    }
}

// Data out of sync.
void OnSyncError(ReceiveFrame* f) {
    if (!KnowsPlayer(f->self, f->key)) {
        return;
    }
    if (!f->tookBlock && !Low(f->self->GetPlayer(f->key)->IsIdle_606550())) {
        f->self->GetPlayer(f->key)->HoldBackMessagesFrom(f->block, f->index);
        return;
    }
    CloseUnlessOpening(f->self, f->key);
}

// One pass of the loop; true when a CReparseError asks for another one.
bool ReceivePass(ReceiveFrame* f) {
    try {
        ReceiveOnce(f);
    } catch (lobby::CDataError* exception) {
        OnDataError(f);
        delete exception;
    } catch (lobby::CSyncError* exception) {
        OnSyncError(f);
        delete exception;
    } catch (lobby::CReparseError* exception) {
        delete exception;
        return true;
    }
    return false;
}

}  // namespace

// Takes a datagram a lobby player sent: the block of messages is checked and handed out (held-back blocks first when
// the player's protocol has them); a data error closes the player's protocol, a sync error holds the block back or
// closes it, and a reparse request runs it again.
void lobby_protocol::LobbyProtocol::ReceiveData(s3re::game::lobby::SocketAddress* key, const void* data,
                                                std::uint32_t size) {
    MessageVector messages;
    framework::CLMMessageBlock block(key, data, size);
    framework::CLMMessageBlock held(nullptr, 0);
    ReceiveFrame frame{this, key, &messages, &block, &held, 0, false};
    while (ReceivePass(&frame)) {
    }
}

S3RE_METHOD(0x006075b0, lobby_protocol::LobbyProtocol::ReceiveData);

}  // namespace s3re::game

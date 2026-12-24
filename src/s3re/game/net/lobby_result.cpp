// CLobbySession::OnResult (0x005cd820, was vf30_sub48; Dirk\lobbyclient.cpp;
// r21-part3): (sender, message) ret 8 on the CLMMessageHandler base
// (+0x48), the handler of Lobby::CLMResult (the result codes of logon,
// logoff and private chat requests). Session fields (offsets from the
// session): +0x54 the protocol, +0x58 the server, +0x7e
// bProtocolAnswerReceived, +0x80 the last result, +0x114 bIndexServer,
// +0x115 bLobbyServer, +0x118 LogonRetval (3: LogonPending), +0x138 the
// private chats, +0x18c the status list.
//
// - found: whether a private chat's address (CPrivateChat::GetAddress
//   0x5dc770, on the element at base_index_check 0x44db00 (i)) is the
//   sender (the count re-read; stops at the first). ASSERT(found ||
//   (lpServer == NULL) || (lpServer == lpFrom)) (line 1540; both strings
//   by _Tidy(false); ThrowDataError).
// - result = CLMResult::GetDword4 (0x5e1e30); +0x80 = result;
//   DebugLog("LOB: Result %i", result); then by result:
//   - the logon answers 1, 2, 3, 5, 6, 7, 103, 104, 105, 109, 102:
//     ASSERT(bLobbyServer) and ASSERT(LogonRetval == LogonPending) (for 102
//     in the other order), LogonRetval = 1, 4, 5, 6, 7, 8, 9, 10, 11, 12,
//     0 (the lines and string recipes in kLogonResults), then the tail;
//   - 8 and 9: ASSERT(bIndexServer) (lines 1616 / 1621), +0x7e = 1, the tail;
//   - 100 (a private chat accepted): DebugLog("LOB: Accept private chat
//     %i", GetDword8 0x5e2080); index = the private chats' index
//     (0x5dfca0) of a temporary CPrivateChat (GetDword8) (0x5dc5f0,
//     destroyed by 0x5dc6f0); ASSERT(index != -1) (1629, ThrowSyncError);
//     ASSERT(vPrivateChats [index].GetAddress () == lpFrom) (1630);
//     ASSERT(! vPrivateChats [index].Accepted ()) (+0x174; 1631); the chat
//     accepted (SetFlag174 0x5dc800); a status message (4, 0, the
//     partner's id (GetPartner 0x5dc760, Folded_GetMember4 0x618250));
//   - 101 (a private chat refused): the same without DebugLog and accepting
//     (lines 1637..1639); status messages (4, 3, the partner's id) and (1,
//     4, GetDword8);
//   - 10, 12, 98, 11, 106, 108: a status message (1, 4), (1, 0), (2, 6), (2,
//     5), (7, 3), (7, 0) with GetDword8;
//   - else DebugLog("Unknown result %i", result).
//   The status messages: CStatusMessage (0x5dc820) appended to +0x18c
//   (0x5dfef0).
// - The tail: +0x58 = the sender; with bLobbyServer, for each player of the
//   protocol (GetPlayerCount 0x608f70, re-read; signed) unless LogonRetval
//   is 0 and the player's key (GetPlayerKeyAt 0x608f80) is the sender:
//   Update_608ea0 (key); with bIndexServer the same, the sender skipped
//   unless the result is 8.
// EAX: the last status append's, else in the paths through the tail the
// last GetPlayerCount, or result - 1 with its low byte the last flag byte
// read (bIndexServer, 0 there); the unknown result: result - 1.
// Unwinding (EH handler 0x6494aa): the temporary CPrivateChat, the assertion
// strings by stage.
//
// Known difference (uninitialized stack data): the assertion strings' and
// the temporaries' allocator bytes are uninitialized frame bytes in the
// original, 0 in ours; the status messages are built in reused frame slots
// in the original (only their addresses reach the callees).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "watcom/vector_base.h"
#include "game/net/lobby_group_access.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
namespace s3re::game {
std::uint32_t __fastcall Lobby_CLMResult_GetDword4(s3re::game::framework::CLMGeneric* self, void*);  // 0x5e1e30
std::uint32_t __fastcall Lobby_CLMResult_GetDword8(s3re::game::framework::CLMGeneric* self, void*);  // 0x5e2080
}  // namespace s3re::game

namespace s3re::game {
s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_Construct(
    s3re::game::lobby::StatusMessage* self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c);  // game/net/lobby_client_records.cpp
void __fastcall LobbyClient_CPrivateChat_Destroy(s3re::game::lobby::PrivateChat* self, void*);  // game/net/lobby_private_chat.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);           // game/framework/folded_getters.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall StatusList_Append(WCValSList<game::lobby::StatusMessage>* self, void*, game::lobby::StatusMessage* value);  // watcom/lobby_containers.cpp
std::uint32_t __fastcall LobbyPrivateChatVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                         std::uint32_t index);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall SortedVector_Index_5dfca0(s3re::watcom::VectorBase* self, void*,
                                                   const void* value);  // watcom/lobby_containers.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using namespace lobby_handlers;

S3RE_CODE_CONSTANT std::uintptr_t kGetResult = S3RE_CODE(0x005e1e30, Lobby_CLMResult_GetDword4);      // Lobby::CLMResult::GetDword4
S3RE_CODE_CONSTANT std::uintptr_t kGetResultValue = S3RE_CODE(0x005e2080, Lobby_CLMResult_GetDword8);  // Lobby::CLMResult::GetDword8
constexpr std::uintptr_t kChatIndexCheck = 0x0044db00;  // WCValOrderedVector<CPrivateChat>::base_index_check
constexpr std::uintptr_t kChatFromId = 0x005dc5f0;      // CPrivateChat(id)
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x005dc6f0, LobbyClient_CPrivateChat_Destroy);     // ~CPrivateChat
constexpr std::uintptr_t kChatsIndex = 0x005dfca0;      // WCValSortedVector<CPrivateChat>::index
constexpr std::uintptr_t kStatusConstruct = 0x005dc820;  // CStatusMessage(category, code, value)
constexpr std::uintptr_t kStatusAppend = 0x005dfef0;     // WCValSList<CStatusMessage>::append
constexpr std::uintptr_t kPlayerCount = 0x00608f70;      // Lobby::CLobbyProtocol::GetPlayerCount
constexpr std::uintptr_t kPlayerKeyAt = 0x00608f80;      // Lobby::CLobbyProtocol::GetPlayerKeyAt
constexpr std::uintptr_t kProtocolUpdatePlayer = 0x00608ea0;  // Lobby::CLobbyProtocol::Update_608ea0
constexpr std::uint32_t kPrivateChatBytes = 0x17c;
constexpr std::uint32_t kLogonPending = 3;    // LogonRetval while the logon runs
constexpr std::uint32_t kResultUpdatesAll = 8;  // after it the index server's players are all updated
constexpr std::int32_t kFoundLine = 1540;

// The logon answers: two ASSERTs, then the new LogonRetval.
struct LogonResult {
    std::uint32_t result;
    bool retvalFirst;  // ASSERT(LogonRetval == LogonPending) before ASSERT(bLobbyServer)
    StringRecipe lobbyFile, lobbyCondition;
    std::int32_t lobbyLine;
    StringRecipe retvalFile, retvalCondition;
    std::int32_t retvalLine;
    std::uint32_t newRetval;
};

constexpr LogonResult kLogonResults[] = {
    {1, false, kTidyTemps, kTidyTemps, 1556, kTidyTemps, kDefaultTemps, 1557, 1},
    {2, false, kDefaultTemps, kDefaultTemps, 1562, kDefaultTemps, kDefaultTemps, 1563, 4},
    {3, false, kDefaultTemps, kDefaultTemps, 1568, kDefaultTemps, kDefaultTemps, 1569, 5},
    {5, false, kDefaultTemps, kDefaultTemps, 1574, kDefaultTemps, kDefaultTemps, 1575, 6},
    {6, false, kDefaultTemps, kDefaultTemps, 1580, kDefaultTemps, kDefaultTemps, 1581, 7},
    {7, false, kDefaultTemps, kDefaultTemps, 1586, kDefaultTemps, kDefaultTemps, 1587, 8},
    {103, false, kDefaultTemps, kDefaultTemps, 1592, kDefaultTemps, kDefaultTemps, 1593, 9},
    {104, false, kDefaultTemps, kDefaultTemps, 1598, kDefaultTemps, kDefaultTemps, 1599, 10},
    {105, false, kDefaultTemps, kDefaultTemps, 1604, kFromChars, kFromChars, 1605, 11},
    {109, false, kFromChars, kFromChars, 1610, kFromChars, kFromChars, 1611, 12},
    {102, true, kTidyTemps, kTidyTemps, 1551, kTidyTemps, kTidyTemps, 1550, 0},
};

// The results that only append a status message (category, code, GetDword8).
struct StatusResult {
    std::uint32_t result;
    std::uint32_t category;
    std::uint32_t code;
};

constexpr StatusResult kStatusResults[] = {
    {10, 1, 4}, {12, 1, 0}, {98, 2, 6}, {11, 2, 5}, {106, 7, 3}, {108, 7, 0},
};

constexpr std::uint32_t kAcceptPrivateChat = 100;
constexpr std::uint32_t kRefusePrivateChat = 101;
constexpr std::uint32_t kIndexServerResults[] = {8, 9};
constexpr std::int32_t kIndexServerLines[] = {1616, 1621};
constexpr std::uint32_t kStatusPrivateChat = 4;
constexpr std::uint32_t kStatusChatAccepted = 0;
constexpr std::uint32_t kStatusChatRefused = 3;
constexpr StatusResult kRefuseFollowUp = {kRefusePrivateChat, 1, 4};

struct Options {
    bool wrongRetval = false;  // the wrong implementation of the tests
};

void Assert(const StringRecipe& fileRecipe, const GameText& condition, const StringRecipe& conditionRecipe,
            ThrowFn thrower, std::int32_t line) {
    AssertFailed({texts::kLobbyClientSourceFile.c_str(), fileRecipe, condition.c_str(), conditionRecipe, thrower,
                  line});
}

std::uint32_t AppendStatus(LobbySession* session, std::uint32_t category, std::uint32_t code, std::uint32_t value) {
    lobby::StatusMessage status{};
    lobby::StatusMessage* const made =
        S3RE_CALL(kStatusConstruct, LobbyClient_CStatusMessage_Construct)(&status, nullptr, category, code, value);
    return S3RE_CALL(kStatusAppend, watcom::StatusList_Append)(session->statusList.get(), nullptr, made);
}

lobby::PrivateChatVector* ChatsOf(LobbySession* session) { return &session->privateChats; }

lobby::PrivateChat* ChatAt(LobbySession* session, std::uint32_t index) {
    lobby::PrivateChatVector* const chats = ChatsOf(session);
    const std::uint32_t at =
        S3RE_CALL(kChatIndexCheck, watcom::LobbyPrivateChatVector_FixIndex)(chats, nullptr, index);
    return &(*chats)[at];
}

lobby::SocketAddress* ChatAddress(LobbySession* session, std::uint32_t index) {
    return *ChatAt(session, index)->GetAddress();
}

// Whether the sender is one of our private chat partners.
bool FromChatPartner(LobbySession* session, s3re::game::lobby::SocketAddress* sender) {
    bool found = false;
    for (std::uint32_t i = 0; i < ChatsOf(session)->length && !found; ++i) {
        if (ChatAddress(session, i) == sender) {
            found = true;
        }
    }
    return found;
}

// The protocol's players updated (all but the sender when `keepSender`).
void UpdatePlayers(LobbySession* session, s3re::game::lobby::SocketAddress* sender, bool keepSender) {
    auto* const protocol = session->connection;
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(protocol->GetPlayerCount()); ++i) {
        if (!keepSender || protocol->GetPlayerKeyAt(i) != sender) {
            protocol->Update_608ea0(protocol->GetPlayerKeyAt(i));
        }
    }
}

// After a logon or index server answer: the sender is the server now.
void TakeServer(LobbySession* session, s3re::game::lobby::SocketAddress* sender) {
    session->server = sender;
    if (session->lobbyServer != 0) {
        UpdatePlayers(session, sender, session->logonRetval == 0);
    }
    if (session->indexServer != 0) {
        UpdatePlayers(session, sender, session->answerCode != kResultUpdatesAll);
    }
}

// Results 100 and 101: the private chat of GetDword8's player, checked;
// returns its partner's id.
std::uint32_t AnsweredChat(Cleanups& c, LobbySession* session, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message,
                           std::int32_t firstLine, bool accept) {
    msvc6::ObjectBytes<lobby::PrivateChat> key{};
    key->ConstructWithId(S3RE_CALL(kGetResultValue, Lobby_CLMResult_GetDword8)(message, nullptr));
    c.Push(S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy), key.get());
    const std::uint32_t index =
        S3RE_CALL(kChatsIndex, watcom::SortedVector_Index_5dfca0)(ChatsOf(session), nullptr, key.get());
    c.Pop();
    key->Destroy();
    if (index == kNotFound) {
        Assert(kFromChars, texts::kIndexFound, kFromChars, S3RE_CALL(kThrowSyncError, Lobby_ThrowSyncError), firstLine);
    }
    if (ChatAddress(session, index) != sender) {
        Assert(kFromChars, texts::kChatIndexAddressIsSender, kFromChars, S3RE_CALL(kThrowDataError, Lobby_ThrowDataError), firstLine + 1);
    }
    if ((ChatAt(session, index)->IsFlag174() & 0xff) != 0) {
        Assert(kFromChars, texts::kChatIndexNotAccepted, kFromChars, S3RE_CALL(kThrowDataError, Lobby_ThrowDataError), firstLine + 2);
    }
    if (accept) {
        ChatAt(session, index)->SetFlag174();
    }
    return ChatAt(session, index)->GetPartner()->GetId();
}

void HandleResult(Cleanups& c, LobbySession* session, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message,
                  const Options& options) {
    if (!FromChatPartner(session, sender) && session->server != 0 && session->server != sender) {
        Assert(kTidyTemps, texts::kFoundOrNoServerOrServer, kTidyTemps, S3RE_CALL(kThrowDataError, Lobby_ThrowDataError), kFoundLine);
    }
    const std::uint32_t result = S3RE_CALL(kGetResult, Lobby_CLMResult_GetDword4)(message, nullptr);
    session->answerCode = result;
    GameDebugLog(texts::kLogResult, result);

    for (const LogonResult& r : kLogonResults) {
        if (r.result != result) {
            continue;
        }
        auto checkLobby = [&] {
            if (session->lobbyServer == 0) {
                Assert(r.lobbyFile, texts::kLobbyServer, r.lobbyCondition, S3RE_CALL(kThrowDataError, Lobby_ThrowDataError), r.lobbyLine);
            }
        };
        auto checkRetval = [&] {
            if (session->logonRetval != kLogonPending) {
                Assert(r.retvalFile, texts::kLogonRetvalPending, r.retvalCondition, S3RE_CALL(kThrowDataError, Lobby_ThrowDataError), r.retvalLine);
            }
        };
        if (r.retvalFirst) {
            checkRetval();
            checkLobby();
        } else {
            checkLobby();
            checkRetval();
        }
        session->logonRetval = r.newRetval + (options.wrongRetval && r.result == 2 ? 1 : 0);
        TakeServer(session, sender);
        return;
    }
    for (int k = 0; k < 2; ++k) {
        if (kIndexServerResults[k] == result) {
            if (session->indexServer == 0) {
                Assert(kFromChars, texts::kIndexServer, kFromChars, S3RE_CALL(kThrowDataError, Lobby_ThrowDataError), kIndexServerLines[k]);
            }
            session->answerReceived = 1;
            TakeServer(session, sender);
            return;
        }
    }
    if (result == kAcceptPrivateChat) {
        GameDebugLog(texts::kLogAcceptPrivateChat, S3RE_CALL(kGetResultValue, Lobby_CLMResult_GetDword8)(message, nullptr));
        const std::uint32_t partner = AnsweredChat(c, session, sender, message, 1629, true);
        AppendStatus(session, kStatusPrivateChat, kStatusChatAccepted, partner);
        return;
    }
    if (result == kRefusePrivateChat) {
        const std::uint32_t partner = AnsweredChat(c, session, sender, message, 1637, false);
        AppendStatus(session, kStatusPrivateChat, kStatusChatRefused, partner);
        AppendStatus(session, kRefuseFollowUp.category, kRefuseFollowUp.code,
                            S3RE_CALL(kGetResultValue, Lobby_CLMResult_GetDword8)(message, nullptr));
        return;
    }
    for (const StatusResult& r : kStatusResults) {
        if (r.result == result) {
            AppendStatus(session, r.category, r.code, S3RE_CALL(kGetResultValue, Lobby_CLMResult_GetDword8)(message, nullptr));
            return;
        }
    }
    GameDebugLog(texts::kLogUnknownResult, result);
}

void Handle(s3re::game::lobby::CLMMessageHandler* self, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message, const Options& options) {
    LobbySession* const session = self->Session();
    Cleanups c;
    Guarded(c, [&] { HandleResult(c, session, sender, message, options); });
}

}  // namespace

using HandlerFn = std::uint32_t(__fastcall*)(s3re::game::lobby::CLMMessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message);

void __fastcall LobbyClient_CLobbySession_OnResult(s3re::game::lobby::CLMMessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender,
                                                            s3re::game::framework::CLMGeneric* message);

S3RE_HOOK(0x005cd820, LobbyClient_CLobbySession_OnResult, decltype(&LobbyClient_CLobbySession_OnResult), Original_LobbyClient_CLobbySession_OnResult,
          LobbyClient_CLobbySession_OnResult);

// Purpose: a result code from the lobby or index server or from a chat
// partner: logon answers set the logon state and make the sender our
// server; private chat answers accept or refuse the chat; others become
// status messages for the lobby screen (probably).
void __fastcall LobbyClient_CLobbySession_OnResult(s3re::game::lobby::CLMMessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender,
                                                            s3re::game::framework::CLMGeneric* message) {
    Handle(self, sender, message, Options{});
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the handler on a random session in the scene kit's scene (self =
// scene +0x48); the private chats (+0x138, records at 0x1800; the sender is
// one of their addresses a third of the time, the server another third),
// random flags and LogonRetval (mostly pending). Stubs: GetDword4 (every
// result code of the switch and some others), GetDword8, the index checks
// (below 4), the private chats' index (-1 a quarter of the time),
// CPrivateChat(id) and its destructor, the status messages, the protocol's
// players (counts -1..3; keys the sender a third of the time), both
// throwers (always throw). The CPrivateChat getters, Folded_GetMember4 and
// the string members run for real. Any stub may throw (one throw per run).
// Compared: EAX, the exception, the stub calls, the DebugLog calls, the
// heap log and arena, the scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

constexpr std::size_t kChatsAt = 0x1800;
constexpr std::uint32_t kResultCodes[] = {0,  1,  2,  3,   4,   5,   6,   7,   8,   9,   10,  11,  12,
                                          13, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109,
                                          110};

lobby::SocketAddress* g_sender = nullptr;

void InstallStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    auto self = [](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        return Address(w) + s;
    };
    auto thrower = [](CGameData*, std::uint32_t, A) -> std::uint32_t {
        ++g_calls;
        ThrowGameException();
        return 0;
    };
    auto below4 = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Below(4);
    };
    stubs.Install<1, kThrowDataErrorAddress>(thrower);
    stubs.Install<1, kThrowSyncErrorAddress>(thrower);
    stubs.Install<0, kGetResult>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        if (rng.Chance(1, 20)) {
            return rng.Next32();
        }
        return kResultCodes[rng.Below(sizeof(kResultCodes) / sizeof(kResultCodes[0]))];
    });
    stubs.Install<0, kGetResultValue>(plain);
    stubs.Install<1, kChatIndexCheck>(below4);
    stubs.Install<1, kChatFromId>(self);
    stubs.Install<0, kChatDestroy>(plain);
    stubs.Install<1, kChatsIndex>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return rng.Chance(1, 4) ? kNotFound : rng.Below(4);
    });
    stubs.Install<3, kStatusConstruct>(self);
    stubs.Install<1, kStatusAppend>(plain);
    stubs.Install<0, kPlayerCount>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Below(5) - 1;
    });
    stubs.Install<1, kPlayerKeyAt>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return rng.Chance(1, 3) ? static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_sender)) : rng.Next32();
    });
    stubs.Install<1, kProtocolUpdatePlayer>(plain);
}

void Compare(test::Context& ctx, HandlerFn original, HandlerFn ours, int cases) {
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        auto* const chats = &session->privateChats;
        chats->data = test::scene::ScenePtr(kChatsAt);
        chats->length = rng.Chance(1, 5) ? 0 : 1 + rng.Below(4);
        if (rng.Chance(1, 4)) {
            session->server = 0;
        }
        if (rng.Chance(1, 3)) {
            session->indexServer = 0;
        }
        if (rng.Chance(1, 3)) {
            session->lobbyServer = 0;
        }
        if (rng.Chance(2, 3)) {
            session->logonRetval = kLogonPending;
        } else if (rng.Chance(1, 2)) {
            session->logonRetval = 0;
        }
        for (std::uint32_t k = 0; k < 4; ++k) {
            std::uint8_t* const chat = initial.data() + kChatsAt + k * kPrivateChatBytes;
            chat[0x174] = rng.Chance(2, 3) ? 0 : static_cast<std::uint8_t>(rng.Next32());
        }
        lobby::SocketAddress* sender = test::AnyPointer(rng.Next32());
        if (rng.Chance(1, 3)) {
            sender = session->server;
        } else if (rng.Chance(1, 2)) {
            std::memcpy(&sender, initial.data() + kChatsAt + rng.Below(4) * kPrivateChatBytes + 0x178, 4);
        }
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(20) : 0;
        auto run = [&](HandlerFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            g_sender = sender;
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            return test::scene::Run(initial.data(), options, [&] {
                test::ZeroStackBelow();
                return f(reinterpret_cast<lobby::CLMMessageHandler*>(test::scene::ScenePtr(lobby::kSessionHandlerAt)), nullptr, sender,
                         reinterpret_cast<s3re::game::framework::CLMGeneric*>(test::scene::SceneAt(kMessageAt)));
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "result", i)) {
            return;
        }
    }
}

// Wrong: result 2 sets LogonRetval 5 instead of 4.
std::uint32_t __fastcall WrongResult(s3re::game::lobby::CLMMessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message) {
    Options options;
    options.wrongRetval = true;
    Handle(self, sender, message, options);
    return 0;
}

}  // namespace

S3RE_TEST(LobbyResult_MatchOriginal) {
    Compare(ctx, test::AnyFunction(Original_LobbyClient_CLobbySession_OnResult), test::AnyFunction(&LobbyClient_CLobbySession_OnResult), 12000);
}

S3RE_TEST(LobbyResult_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, test::AnyFunction(Original_LobbyClient_CLobbySession_OnResult), &WrongResult, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

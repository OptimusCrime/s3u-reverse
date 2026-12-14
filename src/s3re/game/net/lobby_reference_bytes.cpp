// Reference bytes for our lobby server (tools/lobby_server, Go): the
// datagrams the client builds, made here with the client's own message and
// block writers (Lobby::CLM* constructors, CLMMessageBlock 0x601370 /
// AppendMessage 0x6017f0 / AppendMessageId 0x601d10, Dirk\protocol.cpp and
// Dirk\Lobby.cpp; all verified, re/lobby_protocol.md) and compared against
// hex constants. The Go tests (tools/lobby_server/protocol/reference_test.go)
// use the same constants, so both sides agree on the bytes.
//
// No hook and no inventory row: this file only tests. The values (nonces,
// version, names) are made up for the test; the serial and password are
// placeholders, not real ones.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);  // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Construct(
    void* self, void*, std::uint32_t key, std::uint32_t messageId);         // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Destroy(void* self, void*);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_AppendMessage(
    void* self, void*, const void* message);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_AppendMessageId(
    void* self, void*, std::uint32_t id);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMOpenConnection_Construct(void* self, void* edx,
                                                           std::uint32_t value);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMCloseConnection_Construct(void* self, void* edx);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMAcknowledgeMessages_Construct(void* self,
                                                                void* edx);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMinMissingAcknowledge_Construct(
    void* self, void* edx, std::uint32_t value);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_WriteDword(void* self, void*,
                                                     std::uint32_t value);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMGetLobbyServerList_Construct(void* self,
                                                               void* edx);  // game/net/lobby_client_objects.cpp
void* __fastcall Lobby_CLMCheckFileVersion_Construct(void* self, void*, std::uint32_t a, std::uint32_t b,
                                                     std::uint32_t c);  // game/net/lobby_messages.cpp
void* __fastcall Lobby_CLMLogon_Construct(void* self, void*, const ::s3re::msvc6::String* user,
                                          const ::s3re::msvc6::String* password, std::uint32_t version,
                                          const ::s3re::msvc6::String* serial);  // game/net/lobby_messages.cpp
void* __fastcall Lobby_CLMResult_Construct(void* self, void*, std::uint32_t a,
                                           std::uint32_t b);  // game/net/lobby_messages.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kBlockConstruct = 0x00601370;        // CLMMessageBlock(key, messageId)
constexpr std::uintptr_t kBlockDestroy = 0x006014b0;          // ~CLMMessageBlock
constexpr std::uintptr_t kBlockAppendMessage = 0x006017f0;    // CLMMessageBlock::AppendMessage
constexpr std::uintptr_t kBlockAppendMessageId = 0x00601d10;  // CLMMessageBlock::AppendMessageId
constexpr std::uintptr_t kGenericDestroy = 0x00602190;        // ~CLMGeneric
constexpr std::uintptr_t kWriteDword = 0x006038e0;            // CLMGeneric::WriteDword
constexpr std::uintptr_t kOpenConnection = 0x00603b60;        // CLMOpenConnection(nonce)
constexpr std::uintptr_t kCloseConnection = 0x00603b40;       // CLMCloseConnection()
constexpr std::uintptr_t kAcknowledge = 0x00603560;           // CLMAcknowledgeMessages()
constexpr std::uintptr_t kMinMissing = 0x00603880;            // CLMMinMissingAcknowledge(v)
constexpr std::uintptr_t kCheckFileVersion = 0x005e8380;      // CLMCheckFileVersion(version, edition, language)
constexpr std::uintptr_t kGetLobbyServerList = 0x005e16f0;    // CLMGetLobbyServerList()
constexpr std::uintptr_t kLogonConstruct = 0x005e1d50;                // CLMLogon(name, password, flags, serial)
constexpr std::uintptr_t kResult = 0x005e1dd0;                // CLMResult(code, value)

// A CLMGeneric (vtable, CMemoryBlock) and a CLMMessageBlock (0x24 bytes).
using Generic = framework::CLMGeneric;
using Block = framework::CLMMessageBlock;

struct Message {
    Generic object{};
    ~Message() { S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(&object, nullptr); }
};

struct BlockObject {
    Block object{};
    explicit BlockObject(std::uint32_t messageId) {
        S3RE_CALL(kBlockConstruct, Lobby_CLMMessageBlock_Construct)(&object, nullptr, 0, messageId);
    }
    ~BlockObject() { S3RE_CALL(kBlockDestroy, Lobby_CLMMessageBlock_Destroy)(&object, nullptr); }
    void Append(Message& m) {
        S3RE_CALL(kBlockAppendMessage, Lobby_CLMMessageBlock_AppendMessage)(
            &object, nullptr, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(Addr(&m.object))));
    }
    void AppendId(std::uint32_t id) {
        S3RE_CALL(kBlockAppendMessageId, Lobby_CLMMessageBlock_AppendMessageId)(&object, nullptr, id);
    }
    static std::uintptr_t Addr(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }
};

msvc6::String Text(const char* s) {
    msvc6::String text{};
    text.ptr = const_cast<char*>(s);
    text.len = static_cast<std::uint32_t>(std::strlen(s));
    text.res = text.len;
    return text;
}

bool SameBytes(test::Context& ctx, const char* what, const Block& block, const std::uint8_t* want, std::uint32_t size) {
    const std::uint32_t used = block.block.used;
    bool same = S3RE_EXPECT_EQ(used, size);
    if (same) {
        same = S3RE_EXPECT_MEM_EQ(reinterpret_cast<const std::uint8_t*>(block.block.data), want, size);
    }
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "  %s", what);
    }
    return same;
}

// The constants below are repeated in tools/lobby_server/protocol/reference_test.go.

// Block 1 to the index server: MessageId(1), OpenConnection(42),
// CheckFileVersion(271, 1, 2).
constexpr std::uint8_t kIndexOpen[] = {
    0x02, 0x00, 0x08, 0x00, 0x01, 0x00, 0x00, 0x00,  // MessageId(1)
    0xff, 0x00, 0x08, 0x00, 0x2a, 0x00, 0x00, 0x00,  // OpenConnection(42)
    0x11, 0x00, 0x10, 0x00, 0x0f, 0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00};

// Block 2: GetLobbyServerList.
constexpr std::uint8_t kGetServers[] = {0x02, 0x00, 0x08, 0x00, 0x02, 0x00, 0x00, 0x00,  // MessageId(2)
                                        0x05, 0x00, 0x04, 0x00};

// Block 3: CloseConnection.
constexpr std::uint8_t kClose[] = {0x02, 0x00, 0x08, 0x00, 0x03, 0x00, 0x00, 0x00,  // MessageId(3)
                                   0x03, 0x00, 0x04, 0x00};

// The acknowledgement block (as SendAcknowledgements 0x604e70 builds it):
// MessageId(3) (the last block sent), Acknowledge([1, 2]), MinMissingAck(4).
constexpr std::uint8_t kAcks[] = {
    0x02, 0x00, 0x08, 0x00, 0x03, 0x00, 0x00, 0x00,                                      // MessageId(3)
    0x00, 0x00, 0x0c, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,              // Acknowledge
    0x01, 0x00, 0x08, 0x00, 0x04, 0x00, 0x00, 0x00};                                     // MinMissingAck(4)

// Block 1 to the lobby server: MessageId(1), OpenConnection(43),
// Logon(14, "Tester", "pw", 5, "0000").
constexpr std::uint8_t kLogonBlock[] = {
    0x02, 0x00, 0x08, 0x00, 0x01, 0x00, 0x00, 0x00,  // MessageId(1)
    0xff, 0x00, 0x08, 0x00, 0x2b, 0x00, 0x00, 0x00,  // OpenConnection(43)
    0x07, 0x00, 0x1b, 0x00, 0x0e, 0x00, 0x00, 0x00,  // Logon, 27 bytes: dword 14
    'T',  'e',  's',  't',  'e',  'r',  0x00,        // name
    'p',  'w',  0x00,                                // password
    0x05, 0x00, 0x00, 0x00,                          // flags
    '0',  '0',  '0',  '0',  0x00};                   // serial

// A Result(9, 0) message (the layout the index server answers with; the
// client builds the same class for private chats), in an unguaranteed block.
constexpr std::uint8_t kResult9[] = {0x09, 0x00, 0x0c, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

}  // namespace

S3RE_TEST(LobbyServer_ReferenceBytes) {
    {
        BlockObject block(1);
        Message open, check;
        S3RE_CALL(kOpenConnection, Lobby_CLMOpenConnection_Construct)(&open.object, nullptr, 42);
        S3RE_CALL(kCheckFileVersion, Lobby_CLMCheckFileVersion_Construct)(&check.object, nullptr, 271, 1, 2);
        block.Append(open);
        block.Append(check);
        SameBytes(ctx, "index block 1", block.object, kIndexOpen, sizeof(kIndexOpen));
    }
    {
        BlockObject block(2);
        Message request;
        S3RE_CALL(kGetLobbyServerList, Lobby_CLMGetLobbyServerList_Construct)(&request.object, nullptr);
        block.Append(request);
        SameBytes(ctx, "server list request", block.object, kGetServers, sizeof(kGetServers));
    }
    {
        BlockObject block(3);
        Message close;
        S3RE_CALL(kCloseConnection, Lobby_CLMCloseConnection_Construct)(&close.object, nullptr);
        block.Append(close);
        SameBytes(ctx, "close", block.object, kClose, sizeof(kClose));
    }
    {
        BlockObject block(0);
        block.AppendId(3);
        Message acks, minMissing;
        S3RE_CALL(kAcknowledge, Lobby_CLMAcknowledgeMessages_Construct)(&acks.object, nullptr);
        S3RE_CALL(kWriteDword, Lobby_CLMGeneric_WriteDword)(&acks.object, nullptr, 1);
        S3RE_CALL(kWriteDword, Lobby_CLMGeneric_WriteDword)(&acks.object, nullptr, 2);
        S3RE_CALL(kMinMissing, Lobby_CLMMinMissingAcknowledge_Construct)(&minMissing.object, nullptr, 0);
        S3RE_CALL(kWriteDword, Lobby_CLMGeneric_WriteDword)(&minMissing.object, nullptr, 4);
        block.Append(acks);
        block.Append(minMissing);
        SameBytes(ctx, "acknowledgements", block.object, kAcks, sizeof(kAcks));
    }
    {
        BlockObject block(1);
        Message open, logon;
        msvc6::String name = Text("Tester");
        msvc6::String password = Text("pw");
        msvc6::String serial = Text("0000");
        S3RE_CALL(kOpenConnection, Lobby_CLMOpenConnection_Construct)(&open.object, nullptr, 43);
        S3RE_CALL(kLogonConstruct, Lobby_CLMLogon_Construct)(&logon.object, nullptr, &name, &password, 5, &serial);
        block.Append(open);
        block.Append(logon);
        SameBytes(ctx, "lobby block 1", block.object, kLogonBlock, sizeof(kLogonBlock));
    }
    {
        BlockObject block(0);
        Message result;
        S3RE_CALL(kResult, Lobby_CLMResult_Construct)(&result.object, nullptr, 9, 0);
        block.Append(result);
        SameBytes(ctx, "result", block.object, kResult9, sizeof(kResult9));
    }
}

}  // namespace s3re::game

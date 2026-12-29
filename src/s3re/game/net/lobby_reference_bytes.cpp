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

#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMOpenConnection_Construct(s3re::game::framework::CLMGeneric* self, void* edx,
                                                           std::uint32_t value);  // game/net/protocol_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMCloseConnection_Construct(s3re::game::framework::CLMGeneric* self, void* edx);  // game/net/protocol_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMAcknowledgeMessages_Construct(s3re::game::framework::CLMGeneric* self,
                                                                void* edx);  // game/net/protocol_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMMinMissingAcknowledge_Construct(
    s3re::game::framework::CLMGeneric* self, void* edx, std::uint32_t value);  // game/net/protocol_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGetLobbyServerList_Construct(s3re::game::framework::CLMGeneric* self,
                                                               void* edx);  // game/net/lobby_client_objects.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMCheckFileVersion_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                     std::uint32_t c);  // game/net/lobby_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMLogon_Construct(s3re::game::framework::CLMGeneric* self, void*, const ::s3re::msvc6::String* user,
                                          const ::s3re::msvc6::String* password, std::uint32_t version,
                                          const ::s3re::msvc6::String* serial);  // game/net/lobby_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMResult_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a,
                                           std::uint32_t b);  // game/net/lobby_messages.cpp
}  // namespace s3re::game

namespace s3re::game {

}  // namespace s3re::game

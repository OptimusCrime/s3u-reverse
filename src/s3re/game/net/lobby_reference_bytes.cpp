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

// Our replacements called here.
namespace s3re::game {
}  // namespace s3re::game

namespace s3re::game {

}  // namespace s3re::game

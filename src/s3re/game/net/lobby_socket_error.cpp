// The exception for a failed socket call of the lobby, and the lookup of a host name, which throws it (Dirk\Lobby.cpp).

#include "game/net/lobby_socket_error.h"
#include "game/net/lobby_winsock.h"
#include "game/strings.h"
#include "game/framework/thread_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/net/socket_address.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "system/compiler.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {}  // namespace s3re::game
namespace s3re::game {

namespace {

constexpr std::int32_t kLineResolve = 2348;  // Dirk\Lobby.cpp, ASSERT(host != NULL)

}  // namespace

void Lobby_ThrowSocketError(const char* condition, const char* file, std::int32_t line, std::int32_t code);

S3RE_METHOD(0x005ed800, lobby::CSocketError::CSocketError);
S3RE_METHOD(0x005ed990, CSocketError::~CSocketError);
S3RE_METHOD(0x005eda90, lobby::CSocketError::Describe);
S3RE_FUNCTION(0x005edd80, Lobby_ThrowSocketError);
S3RE_METHOD(0x005ed710, lobby::SocketAddress::Resolve);

// Constructor of the exception thrown when a WinSock call of the lobby fails (keeps the message and the WinSock error
// code).
lobby::CSocketError::CSocketError(const std::string& text, std::int32_t code_) : CRunTimeError(text), code(code_) {}

// The error report's text of the lobby's WinSock exception: "Winsock Error #<code> at <message>".
std::string lobby::CSocketError::Describe() {
    return std::string(texts::kWinsockError.c_str()) + std::to_string(static_cast<std::uint32_t>(code)) +
           texts::kSpaceAt.c_str() + message;
}

// Throws the lobby's WinSock exception with a message naming the failed condition, the source file and line, and the
// WinSock error code.
void Lobby_ThrowSocketError(const char* condition, const char* file, std::int32_t line, std::int32_t code) {
    throw new lobby::CSocketError(std::string(OrEmpty(condition)) + texts::kCommaFile.c_str() + OrEmpty(file) +
                                      texts::kCommaLine.c_str() + std::to_string(line),
                                  code);
}

// Resolves the host name of a lobby network address (a name given instead of an IP address) with gethostbyname, once,
// before the address is used; throws the WinSock exception when the name is unknown.
void lobby::SocketAddress::Resolve() {
    auto* address = this;
    if (address->host.empty()) {
        return;  // nothing to resolve
    }
    const char* name = address->host.c_str();
    const lobby::HostEnt* const host = Lobby_Winsock_gethostbyname(name);
    if (host == nullptr) {
        const auto error = static_cast<std::int32_t>(Lobby_Winsock_WSAGetLastError());
        Lobby_ThrowSocketError(texts::kHostNotNull.c_str(), texts::kLobbyFile.c_str(), kLineResolve, error);
    }
    std::memcpy(&address->address, host->addresses[0], static_cast<std::size_t>(host->length));
    address->host.clear();
}

}  // namespace s3re::game

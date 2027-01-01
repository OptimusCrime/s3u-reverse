// Members the exceptions with a code or a location share.

#include "game/framework/exceptions.h"
#include "game/net/lobby_client_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using framework::CException;

}  // namespace

framework::CException::CException(const CException& other) : CObject(other), message(other.message) {}

framework::CRunTimeError::CRunTimeError(const CRunTimeError& other) : CException(other) {}

// The error code of a caught exception.
std::uint32_t framework::CException::GetCode() const { return static_cast<const framework::CHResult*>(this)->code; }

}  // namespace s3re::game

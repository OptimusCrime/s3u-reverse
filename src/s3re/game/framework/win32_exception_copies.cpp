// The copies of exceptions.

#include "game/framework/exceptions.h"
#include "game/net/lobby_client_layout.h"
#include "registration.h"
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

}  // namespace s3re::game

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

framework::CException::CException(const CException& other) = default;

framework::CRunTimeError::CRunTimeError(const CRunTimeError& other) = default;

}  // namespace s3re::game

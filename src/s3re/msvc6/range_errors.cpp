#include "msvc6/range_errors.h"

#include "game/texts.h"
#include "registration.h"

#include <stdexcept>

namespace s3re::msvc6 {

void ThrowBitsetPosition() { throw std::out_of_range(game::texts::kInvalidBitsetPosition.c_str()); }

}  // namespace s3re::msvc6

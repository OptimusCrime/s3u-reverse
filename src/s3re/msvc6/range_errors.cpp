#include "msvc6/range_errors.h"

#include "game/texts.h"
#include "registration.h"

#include <stdexcept>

namespace s3re::msvc6 {

S3RE_FUNCTION(0x0061e4fa, Std_Xlen);
S3RE_FUNCTION(0x0061e646, Std_Xran);

void ThrowBitsetPosition() { throw std::out_of_range(game::texts::kInvalidBitsetPosition.c_str()); }
void Std_Xlen() { throw std::length_error(game::texts::kStdStringTooLong.c_str()); }
void Std_Xran() { throw std::out_of_range(game::texts::kStdInvalidStringPosition.c_str()); }

}  // namespace s3re::msvc6

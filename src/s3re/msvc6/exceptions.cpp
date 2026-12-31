// The error of std::bitset for a position past its end: std::out_of_range("invalid bitset<N> position"). (std::bitset::_Xran,
// compiled into three object files of S3.EXE; the program's threads report it, framework/win32_thread_execute.cpp.)

#include "game/texts.h"
#include "registration.h"

#include <stdexcept>

namespace s3re::msvc6 {

namespace {

[[noreturn]] void ThrowInvalidBitsetPosition() { throw std::out_of_range(game::texts::kInvalidBitsetPosition.c_str()); }

}  // namespace

void Bitset_Xran(const void* self);
void Bitset_Xran_58b520(const void* self);
void Bitset_Xran_596570(const void* self);

S3RE_FUNCTION(0x00559550, Bitset_Xran);
S3RE_FUNCTION(0x0058b520, Bitset_Xran_58b520);
S3RE_FUNCTION(0x00596570, Bitset_Xran_596570);

void Bitset_Xran(const void* /*self*/) { ThrowInvalidBitsetPosition(); }
void Bitset_Xran_58b520(const void* /*self*/) { ThrowInvalidBitsetPosition(); }
void Bitset_Xran_596570(const void* /*self*/) { ThrowInvalidBitsetPosition(); }

}  // namespace s3re::msvc6

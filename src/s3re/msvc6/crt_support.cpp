// _CxxThrowException (0x0061f027), what `throw object;` compiles to: ours throws an object of the same type.

#include "common/word_size.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "registration.h"
#include "msvc6/exception_data.h"
#include "msvc6/exception_record.h"

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

void Crt_CxxThrowException(void* object, const void* throwInfo);

S3RE_FUNCTION(0x0061f027, Crt_CxxThrowException);

// Purpose: Throws a C++ exception (`throw object;` compiles to this): raises
// the Microsoft C++ exception with the object and its type information.
void Crt_CxxThrowException(void* object, const void* throwInfo) {
    static_cast<const ThrowInfo*>(throwInfo)->raise(object);  // a C++ throw of the object's type
}

}  // namespace s3re::msvc6

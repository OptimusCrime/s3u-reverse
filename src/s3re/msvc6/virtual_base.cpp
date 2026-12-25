// The 64-bit build's side of msvc6/virtual_base.h.

#include "common/word_size.h"

#if S3RE_64BIT()

#include "msvc6/virtual_base.h"

#include "log.h"

#include <cstdlib>

namespace s3re::msvc6 {

void BuiltAsPartOfAnotherObject(const char* part) {
    S3RE_LOG("%s: called for a part of a larger object, which this build never does", part);
    std::abort();
}

void OwnPartDestroyed(const char* part) {
    S3RE_LOG("%s: called for an object's own part alone, which this build never does", part);
    std::abort();
}

}  // namespace s3re::msvc6

#endif  // S3RE_64BIT()

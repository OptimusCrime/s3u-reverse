#pragma once

// dynamic_cast as the original's code makes it: the C runtime's
// __RTDynamicCast (msvc6/crt_rtti.cpp) with the type descriptors of the
// two classes (game::type_descriptor, game/vtables.h).

#include "common/word_size.h"
#include "game/call.h"

#include <cstdint>
#include <type_traits>

namespace s3re::msvc6 {

namespace rtti {
struct TypeDescriptor;
}

void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const rtti::TypeDescriptor* srcType,
                               const rtti::TypeDescriptor* targetType, std::int32_t isReference);  // crt_rtti.cpp

// The object as a T when it is one, else null (also for null). `source` is
// the type descriptor of the pointer's class, `target` T's.
// (In 64 bits the compiler's own dynamic_cast.)
template <typename T, typename Source>
T* DynamicCast(Source* object, [[maybe_unused]] const rtti::TypeDescriptor* source,
               [[maybe_unused]] const rtti::TypeDescriptor* target) {
    return dynamic_cast<T*>(const_cast<std::remove_const_t<Source>*>(object));
}

}  // namespace s3re::msvc6

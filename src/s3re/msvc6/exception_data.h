#pragma once

// The tables MSVC 6.0 writes for a throw (_ThrowInfo and what it points
// at): which types can catch the thrown object, and where in it each one's
// subobject is (msvc6/catch_match.cpp; the records' addresses are
// throw_info in game/vtables.h).

#include "msvc6/rtti.h"

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {

#pragma pack(push, 4)
struct CatchableType {
    std::uint32_t properties;          // +0x00
    const rtti::TypeDescriptor* type;  // +0x04
    rtti::Pmd where;                   // +0x08 the subobject in the thrown object
    std::int32_t size;                 // +0x14
    void* copy;                        // +0x18 its copy constructor
};
struct CatchableTypeArray {
    std::int32_t count;             // +0x00
    const CatchableType* types[1];  // +0x04
};
struct ThrowInfo {
    std::uint32_t attributes;             // +0x00
    void* unwind;                         // +0x04 the thrown object's destructor
    void* forwardCompat;                  // +0x08
    const CatchableTypeArray* catchable;  // +0x0c
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(CatchableType) == 0x1c);
static_assert(sizeof(void*) != 4 || offsetof(CatchableType, size) == 0x14);
static_assert(sizeof(void*) != 4 || sizeof(ThrowInfo) == 0x10);

}  // namespace s3re::msvc6

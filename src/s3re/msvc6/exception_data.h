#pragma once

// The tables MSVC 6.0 writes for a throw (_ThrowInfo and what it points
// at): which types can catch the thrown object, and where in it each one's
// subobject is (msvc6/catch_match.cpp; the records' addresses are
// throw_info in game/vtables.h). Today's compiler writes the same tables; in
// 64 bits a pointer between them is an offset from the start of the program
// (or DLL) that threw, which the exception carries as its fourth parameter.

#include "common/word_size.h"
#include "msvc6/rtti.h"

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {

// A pointer from one of these tables to another; At(imageBase) is what it
// points at (`imageBase`: ThrowImageBase of the exception's record).
template <typename T>
struct TablePointer {
#if S3RE_64BIT()
    std::int32_t offset;  // 0: null
    const T* At(std::uintptr_t imageBase) const {
        return offset != 0 ? reinterpret_cast<const T*>(imageBase + static_cast<std::uint32_t>(offset)) : nullptr;
    }
#else
    const T* pointer;
    const T* At(std::uintptr_t /*imageBase*/) const { return pointer; }
#endif
};
static_assert(sizeof(TablePointer<char>) == 4);

#pragma pack(push, 4)
struct CatchableType {
    std::uint32_t properties;                 // +0x00
    TablePointer<rtti::TypeDescriptor> type;  // +0x04
    rtti::Pmd where;                          // +0x08 the subobject in the thrown object
    std::int32_t size;                        // +0x14
    TablePointer<void> copy;                  // +0x18 its copy constructor
};
struct CatchableTypeArray {
    std::int32_t count;                    // +0x00
    TablePointer<CatchableType> types[1];  // +0x04
};
#if S3RE_64BIT()
// What a throw needs in standard C++: a function that throws the object at
// `object` as its own type (msvc6/class_data.cpp; ThrowObject calls it).
struct ThrowInfo {
    void (*raise)(void* object);
};
#else
struct ThrowInfo {
    std::uint32_t attributes;                    // +0x00
    TablePointer<void> unwind;                   // +0x04 the thrown object's destructor
    TablePointer<void> forwardCompat;            // +0x08
    TablePointer<CatchableTypeArray> catchable;  // +0x0c
};
#endif
#pragma pack(pop)
static_assert(sizeof(CatchableType) == 0x1c);
static_assert(offsetof(CatchableType, size) == 0x14);
static_assert(sizeof(void*) != 4 || sizeof(ThrowInfo) == 0x10);

}  // namespace s3re::msvc6

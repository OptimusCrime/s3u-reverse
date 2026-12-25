#pragma once

// The run-time type information MSVC 6.0 writes for a class with virtual
// functions (the slot before a vtable points at its CompleteObjectLocator),
// as S3.EXE has it and msvc6/class_data.cpp copies it. Read by the C
// runtime's dynamic_cast and typeid (msvc6/crt_rtti.cpp); the type
// descriptors also name the types in the exception tables
// (msvc6/exception_data.h).

#include "common/word_size.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <typeinfo>

namespace s3re::msvc6 {

// type_info, the class typeid gives a reference to. The game builds none: the
// compiler's type descriptors (rtti::TypeDescriptor) have its layout and are
// read as data, by address and by name, never through this class's vtable.
#pragma pack(push, 1)
struct TypeInfo {
    S3RE_GAME_HEAP_OPERATORS
    virtual ~TypeInfo() noexcept(false);  // 0x61efc7; slot 0: 0x61eff0

    char* undecoratedName;  // +0x04 type_info::name()'s cached text (heap), or null
    char decoratedName[1];  // +0x08
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || (offsetof(TypeInfo, undecoratedName) == 4 && offsetof(TypeInfo, decoratedName) == 8));

namespace rtti {

#pragma pack(push, 1)
struct TypeDescriptor {
    std::uintptr_t vtable;  // +0x00 type_info's
    std::uintptr_t spare;   // +0x04
    char name[1];           // +0x08 decorated name, null-terminated
};
#pragma pack(pop)
struct Pmd {
    std::int32_t mdisp;  // +0x00 member displacement
    std::int32_t pdisp;  // +0x04 vbtable pointer's displacement (-1: no virtual base)
    std::int32_t vdisp;  // +0x08 displacement inside the vbtable
};
#if !S3RE_64BIT()
// (In 64 bits these hold offsets in the program instead of pointers, and only
// the compiler's own dynamic_cast reads them: msvc6/crt_rtti.cpp.)
struct BaseClassDescriptor {
    const TypeDescriptor* type;      // +0x00
    std::uint32_t numContainedBases;  // +0x04
    Pmd where;                        // +0x08
    std::uint32_t attributes;         // +0x14
};
struct ClassHierarchyDescriptor {
    std::uint32_t signature;                  // +0x00
    std::uint32_t attributes;                 // +0x04
    std::uint32_t numBaseClasses;             // +0x08
    const BaseClassDescriptor* const* bases;  // +0x0c
};
struct CompleteObjectLocator {
    std::uint32_t signature;                    // +0x00
    std::int32_t offset;                        // +0x04
    std::int32_t cdOffset;                      // +0x08
    const TypeDescriptor* type;                 // +0x0c
    const ClassHierarchyDescriptor* hierarchy;  // +0x10
};
static_assert(sizeof(BaseClassDescriptor) == 0x18);
static_assert(sizeof(ClassHierarchyDescriptor) == 0x10);
static_assert(sizeof(CompleteObjectLocator) == 0x14);
#endif
#if S3RE_64BIT()
// Purpose: a class record (game/vtables.h) as the C++ runtime's type_info. In
// 64 bits the records are the compiler's own (msvc6/virtual_class.h): what the
// original calls a type descriptor is there a std::type_info.
__forceinline const std::type_info& TypeInfoOf(const TypeDescriptor* descriptor) noexcept {
    return *reinterpret_cast<const std::type_info*>(descriptor);
}
#endif
static_assert(sizeof(Pmd) == 0xc);
static_assert(offsetof(TypeDescriptor, name) == 2 * sizeof(void*));

// ClassHierarchyDescriptor::attributes
inline constexpr std::uint32_t kMultipleInheritance = 1;
inline constexpr std::uint32_t kVirtualInheritance = 2;
// BaseClassDescriptor::attributes
inline constexpr std::uint32_t kBaseNotVisible = 1;
inline constexpr std::uint32_t kBaseAmbiguous = 2;

// Documented exceptions (docs/reimplementation_notes.md): what the runtime
// type information gives as displacements, in an object whose class is only
// known from that information. One helper per kind of place, each reads just
// that.

#if !S3RE_64BIT()
// Purpose: the record of an object's class: the slot before the vtable the
// object points at.
inline const CompleteObjectLocator* CompleteObjectLocatorOf(const void* object) {
    return (*static_cast<const CompleteObjectLocator* const* const*>(object))[-1];
}
#endif

// Purpose: a virtual base's offset in the object: the place of the vbtable
// pointer plus the displacement stored in that vbtable (where.pdisp >= 0).
inline std::int32_t VirtualBaseOffset(const std::uint8_t* object, const Pmd& where) {
    const std::uint8_t* const vbtable = *reinterpret_cast<const std::uint8_t* const*>(object + where.pdisp);
    return where.pdisp + *reinterpret_cast<const std::int32_t*>(vbtable + where.vdisp);
}

// Purpose: the displacement the compiler stores in front of a virtual base
// while the object is being constructed or destroyed (the vtordisp).
inline std::int32_t ConstructionDisplacement(const std::uint8_t* object, std::int32_t cdOffset) {
    return *reinterpret_cast<const std::int32_t*>(object - cdOffset);
}

}  // namespace rtti

}  // namespace s3re::msvc6

// The MSVC 6.0 C runtime's RTTI support (rtti.cpp of the CRT, libs-r12):
// what `dynamic_cast` and `typeid` compile to. All cdecl.
//
// The run-time type information MSVC stores for a polymorphic class
// (tools/rtti.py has the same layout):
//   vtable[-1]  -> CompleteObjectLocator {signature, offset of this vtable's
//                  subobject in the complete object, cdOffset (constructor
//                  displacement, 0 unless a vtordisp), TypeDescriptor*,
//                  ClassHierarchyDescriptor*}
//   TypeDescriptor {type_info vtable, spare, decorated name ".?AVName@@"}
//   ClassHierarchyDescriptor {signature, attributes (1 multiple, 2 virtual
//                  inheritance), number of bases, BaseClassDescriptor*[]}
//                  (entry 0 is the class itself, each base followed by the
//                  bases it contains)
//   BaseClassDescriptor {TypeDescriptor*, numContainedBases, PMD where
//                  {mdisp, pdisp, vdisp}, attributes (1 not visible, 2
//                  ambiguous, ...)}
//
//   0x0061fb53 FindCompleteObject(inptr): the complete object (locator's
//              offset, plus the constructor displacement's value when set).
//   0x0061fdf8 PMDtoOffset(complete, where): mdisp, plus the virtual base's
//              offset from the vbtable when pdisp >= 0.
//   0x0061fb6d FindSITargetTypeInstance, 0x0061fbc7 FindMITargetTypeInstance,
//   0x0061fcc0 FindVITargetTypeInstance(complete, locator, src type, src
//              offset, target type): the target's base class descriptor
//              (null if none or ambiguous). Types are equal when the
//              descriptors are the same or their names compare equal
//              (strcmp 0x624ab0, called through its address).
//   0x0061f9f0 __RTDynamicCast(inptr, VfDelta, SrcType, TargetType,
//              isReference): null for null; otherwise inside __try: the
//              complete object, the SI/MI/VI search by the hierarchy's
//              attributes, the result; a failed reference cast throws
//              bad_cast("Bad dynamic_cast!"). An access violation in the
//              __try throws __non_rtti_object("Access violation - no RTTI
//              data!").
//   0x0061f911 __RTtypeid(inptr): null throws bad_typeid("Attempted a
//              typeid of NULL pointer!") (outside the __try); the locator's
//              type descriptor, IsBadReadPtr(type, 8) set throws
//              __non_rtti_object("Bad read pointer - no RTTI data!"); an
//              access violation the same as in __RTDynamicCast.
//   0x0061f9d7 bad_typeid(const char* what) ret 4: exception(&what),
//              vtable 0x65dc00; EAX = this.
// The errors are thrown by value (_CxxThrowException 0x61f027) from the
// thrower's frame, as in the original.

#include "common/word_size.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/exception.h"
#include "msvc6/not_in_64bit.h"
#include "msvc6/rtti.h"
#include "msvc6/throw.h"
#include "system/compiler.h"

#include <cstdint>
#include <cstring>
#include <typeinfo>

namespace s3re::msvc6 {

using rtti::TypeDescriptor;

void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const TypeDescriptor* srcType,
                               const TypeDescriptor* targetType, std::int32_t isReference);
const TypeDescriptor* __cdecl Rtti_Typeid(const void* inptr);
BadTypeid* __fastcall BadTypeid_Construct(BadTypeid* self, void* edx, const char* what);

using DynamicCastFn = decltype(&Rtti_DynamicCast);
S3RE_HOOK(0x0061f9f0, Rtti_DynamicCast, DynamicCastFn, Original_Rtti_DynamicCast, Rtti_DynamicCast);
using TypeidFn = decltype(&Rtti_Typeid);
S3RE_HOOK(0x0061f911, Rtti_Typeid, TypeidFn, Original_Rtti_Typeid, Rtti_Typeid);
using BadTypeidFn = decltype(&BadTypeid_Construct);
S3RE_HOOK(0x0061f9d7, BadTypeid_Construct, BadTypeidFn, Original_BadTypeid_Construct, BadTypeid_Construct);

// Our replacements called here (S3RE_CALL, game/call.h).
int __cdecl Crt_strcmp(const char* a, const char* b);                                 // msvc6/crt_strings.cpp
NonRttiObject* __fastcall NonRttiObject_Construct(NonRttiObject* self, void* edx, const char* what);  // msvc6/exception_classes.cpp
BadCast* __fastcall BadCast_Construct(BadCast* self, void* edx, const char* const* what);              // msvc6/exception_classes.cpp
void __fastcall Exception_Destroy(Exception* self, void* edx);                                          // msvc6/exception_classes.cpp

namespace {

const auto NonRttiObjectConstruct = S3RE_CALL(0x0061f8ba, NonRttiObject_Construct);
const auto BadCastConstruct = S3RE_CALL(0x0061fb07, BadCast_Construct);
const auto BadTypeidConstruct = S3RE_CALL(0x0061f9d7, BadTypeid_Construct);

[[noreturn]] void ThrowNonRttiObject(const char* what) {
    ObjectBytes<NonRttiObject> error;  // destroyed through the throw info, not by this frame
    NonRttiObjectConstruct(error.get(), nullptr, what);
    ThrowObject(error.get(), game::throw_info::kNonRttiObject);
    S3RE_UNREACHABLE();
}

[[noreturn]] void ThrowBadCast() {
    ObjectBytes<BadCast> error;  // destroyed through the throw info, not by this frame
    const char* what = game::texts::kBadDynamicCast.c_str();
    BadCastConstruct(error.get(), nullptr, &what);
    ThrowObject(error.get(), game::throw_info::kBadCast);
    S3RE_UNREACHABLE();
}

[[noreturn]] void ThrowBadTypeid() {
    ObjectBytes<BadTypeid> error;  // destroyed through the throw info, not by this frame
    BadTypeidConstruct(error.get(), nullptr, game::texts::kTypeidOfNull.c_str());
    ThrowObject(error.get(), game::throw_info::kBadTypeid);
    S3RE_UNREACHABLE();
}

}  // namespace

// Purpose: dynamic_cast: the pointer to the target type's subobject of the
// object, null (or bad_cast for a reference) if there is none.
// (In 64 bits the callers use the compiler's own dynamic_cast and typeid: msvc6/dynamic_cast.h.)
void* __cdecl Rtti_DynamicCast(void*, std::int32_t, const TypeDescriptor*, const TypeDescriptor*, std::int32_t) {
    msvc6::NotIn64Bit("__RTDynamicCast");
}

// Purpose: typeid of a polymorphic object: its type descriptor.
const TypeDescriptor* __cdecl Rtti_Typeid(const void*) {
    msvc6::NotIn64Bit("__RTtypeid");
}

BadTypeid::BadTypeid(const char* text) : Exception(text) {
    S3RE_ORIGINAL_VTABLE(this, kBadTypeid);
}

// Purpose: Constructor of the error typeid of a null pointer throws
// (bad_typeid).
BadTypeid* __fastcall BadTypeid_Construct(BadTypeid* self, void* /*edx*/, const char* what) {
    return ::new (self) BadTypeid(what);
}

}  // namespace s3re::msvc6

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

#include "game/call.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/exception.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <typeinfo>

namespace s3re::msvc6 {

namespace rtti {

#pragma pack(push, 1)
struct TypeDescriptor {
    std::uint32_t vtable;  // +0x00 type_info's
    std::uint32_t spare;   // +0x04
    char name[1];          // +0x08 decorated name, null-terminated
};
struct Pmd {
    std::int32_t mdisp;  // +0x00 member displacement
    std::int32_t pdisp;  // +0x04 vbtable pointer's displacement (-1: no virtual base)
    std::int32_t vdisp;  // +0x08 displacement inside the vbtable
};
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
#pragma pack(pop)
static_assert(sizeof(Pmd) == 0xc);
static_assert(sizeof(BaseClassDescriptor) == 0x18);
static_assert(sizeof(ClassHierarchyDescriptor) == 0x10);
static_assert(sizeof(CompleteObjectLocator) == 0x14);

// ClassHierarchyDescriptor::attributes
inline constexpr std::uint32_t kMultipleInheritance = 1;
inline constexpr std::uint32_t kVirtualInheritance = 2;
// BaseClassDescriptor::attributes
inline constexpr std::uint32_t kBaseNotVisible = 1;
inline constexpr std::uint32_t kBaseAmbiguous = 2;

}  // namespace rtti

using rtti::BaseClassDescriptor;
using rtti::CompleteObjectLocator;
using rtti::Pmd;
using rtti::TypeDescriptor;

using FindTargetFn = const BaseClassDescriptor*(__cdecl*)(std::uintptr_t complete, const CompleteObjectLocator* locator,
                                                           const TypeDescriptor* srcType, std::int32_t srcOffset,
                                                           const TypeDescriptor* targetType);

std::uintptr_t __cdecl Rtti_FindCompleteObject(const void* inptr);
std::int32_t __cdecl Rtti_PmdToOffset(std::uintptr_t complete, const Pmd* where);
const BaseClassDescriptor* __cdecl Rtti_FindSITargetTypeInstance(std::uintptr_t complete,
                                                                  const CompleteObjectLocator* locator,
                                                                  const TypeDescriptor* srcType, std::int32_t srcOffset,
                                                                  const TypeDescriptor* targetType);
const BaseClassDescriptor* __cdecl Rtti_FindMITargetTypeInstance(std::uintptr_t complete,
                                                                  const CompleteObjectLocator* locator,
                                                                  const TypeDescriptor* srcType, std::int32_t srcOffset,
                                                                  const TypeDescriptor* targetType);
const BaseClassDescriptor* __cdecl Rtti_FindVITargetTypeInstance(std::uintptr_t complete,
                                                                  const CompleteObjectLocator* locator,
                                                                  const TypeDescriptor* srcType, std::int32_t srcOffset,
                                                                  const TypeDescriptor* targetType);
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const TypeDescriptor* srcType,
                               const TypeDescriptor* targetType, std::int32_t isReference);
const TypeDescriptor* __cdecl Rtti_Typeid(const void* inptr);
BadTypeid* __fastcall BadTypeid_Construct(BadTypeid* self, void* edx, const char* what);

using FindCompleteObjectFn = decltype(&Rtti_FindCompleteObject);
S3RE_HOOK(0x0061fb53, Rtti_FindCompleteObject, FindCompleteObjectFn, Original_Rtti_FindCompleteObject,
          Rtti_FindCompleteObject);
using PmdToOffsetFn = decltype(&Rtti_PmdToOffset);
S3RE_HOOK(0x0061fdf8, Rtti_PmdToOffset, PmdToOffsetFn, Original_Rtti_PmdToOffset, Rtti_PmdToOffset);
S3RE_HOOK(0x0061fb6d, Rtti_FindSITargetTypeInstance, decltype(&Rtti_FindSITargetTypeInstance), Original_Rtti_FindSITargetTypeInstance,
          Rtti_FindSITargetTypeInstance);
S3RE_HOOK(0x0061fbc7, Rtti_FindMITargetTypeInstance, decltype(&Rtti_FindMITargetTypeInstance), Original_Rtti_FindMITargetTypeInstance,
          Rtti_FindMITargetTypeInstance);
S3RE_HOOK(0x0061fcc0, Rtti_FindVITargetTypeInstance, decltype(&Rtti_FindVITargetTypeInstance), Original_Rtti_FindVITargetTypeInstance,
          Rtti_FindVITargetTypeInstance);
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
Exception* __fastcall Exception_FromText(Exception* self, void* edx, const char* const* what);          // msvc6/exception_classes.cpp
void __fastcall Exception_Destroy(Exception* self, void* edx);                                          // msvc6/exception_classes.cpp
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);            // msvc6/crt_support.cpp

namespace {

const auto CrtStrcmp = S3RE_CALL(0x00624ab0, Crt_strcmp);
const auto FindCompleteObject = S3RE_CALL(0x0061fb53, Rtti_FindCompleteObject);
const auto PmdToOffset = S3RE_CALL(0x0061fdf8, Rtti_PmdToOffset);
const auto FindSITargetTypeInstance = S3RE_CALL(0x0061fb6d, Rtti_FindSITargetTypeInstance);
const auto FindMITargetTypeInstance = S3RE_CALL(0x0061fbc7, Rtti_FindMITargetTypeInstance);
const auto FindVITargetTypeInstance = S3RE_CALL(0x0061fcc0, Rtti_FindVITargetTypeInstance);
const auto NonRttiObjectConstruct = S3RE_CALL(0x0061f8ba, NonRttiObject_Construct);
const auto BadCastConstruct = S3RE_CALL(0x0061fb07, BadCast_Construct);
const auto BadTypeidConstruct = S3RE_CALL(0x0061f9d7, BadTypeid_Construct);
const auto CxxThrowException = S3RE_CALL(0x0061f027, Crt_CxxThrowException);
constexpr std::uintptr_t kExceptionFromText = 0x006215c3;

const CompleteObjectLocator* LocatorOf(const void* inptr) {
    const auto vtable = *static_cast<const CompleteObjectLocator* const* const*>(inptr);
    return vtable[-1];
}

// The same type: the same descriptor, or descriptors with equal names.
bool SameType(const TypeDescriptor* a, const TypeDescriptor* b) {
    return a == b || CrtStrcmp(a->name, b->name) == 0;
}

// The descriptor entry `index` of the locator's base class array.
const BaseClassDescriptor* BaseAt(const CompleteObjectLocator* locator, std::uint32_t index) {
    return locator->hierarchy->bases[index];
}

// A base the target can be reached through without a choice: visible
// (SI), or neither hidden nor ambiguous (MI, VI).
const BaseClassDescriptor* FirstPlainTarget(const CompleteObjectLocator* locator, const TypeDescriptor* targetType,
                                            std::uint32_t excluded) {
    for (std::uint32_t i = 0; i < locator->hierarchy->numBaseClasses; ++i) {
        const BaseClassDescriptor* base = BaseAt(locator, i);
        if (SameType(base->type, targetType) && (base->attributes & excluded) == 0) {
            return base;
        }
    }
    return nullptr;
}

// Whether the source subobject (type and offset) lies inside the target
// base at entry `index` (the entries after it are the bases it contains).
bool ContainsSource(std::uintptr_t complete, const CompleteObjectLocator* locator, std::uint32_t index,
                    const TypeDescriptor* srcType, std::int32_t srcOffset, std::uint32_t j) {
    const BaseClassDescriptor* contained = BaseAt(locator, index + 1 + j);
    return SameType(contained->type, srcType) && PmdToOffset(complete, &contained->where) == srcOffset;
}

[[noreturn]] void ThrowNonRttiObject(const char* what) {
    NonRttiObject error;
    NonRttiObjectConstruct(&error, nullptr, what);
    CxxThrowException(&error, reinterpret_cast<const void*>(game::throw_info::kNonRttiObject));
    __assume(0);
}

[[noreturn]] void ThrowBadCast() {
    BadCast error;
    const char* what = game::texts::kBadDynamicCast.c_str();
    BadCastConstruct(&error, nullptr, &what);
    CxxThrowException(&error, reinterpret_cast<const void*>(game::throw_info::kBadCast));
    __assume(0);
}

[[noreturn]] void ThrowBadTypeid() {
    BadTypeid error;
    BadTypeidConstruct(&error, nullptr, game::texts::kTypeidOfNull.c_str());
    CxxThrowException(&error, reinterpret_cast<const void*>(game::throw_info::kBadTypeid));
    __assume(0);
}

int IsAccessViolation(unsigned long code) {
    return code == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;
}

// 0x61fa2e..0x61fad4: the body of __RTDynamicCast's __try.
void* DynamicCastBody(void* inptr, std::int32_t vfDelta, const TypeDescriptor* srcType,
                      const TypeDescriptor* targetType, std::int32_t isReference) {
    const std::uintptr_t complete = FindCompleteObject(inptr);
    const CompleteObjectLocator* locator = LocatorOf(inptr);
    const std::int32_t srcOffset =
        static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(inptr) - static_cast<std::uint32_t>(vfDelta) - complete);
    const std::uint32_t attributes = locator->hierarchy->attributes;
    const BaseClassDescriptor* target;
    if ((attributes & rtti::kMultipleInheritance) == 0) {
        target = FindSITargetTypeInstance(complete, locator, srcType, srcOffset, targetType);
    } else if ((attributes & rtti::kVirtualInheritance) == 0) {
        target = FindMITargetTypeInstance(complete, locator, srcType, srcOffset, targetType);
    } else {
        target = FindVITargetTypeInstance(complete, locator, srcType, srcOffset, targetType);
    }
    if (target != nullptr) {
        return reinterpret_cast<void*>(complete + PmdToOffset(complete, &target->where));
    }
    if (isReference != 0) {
        ThrowBadCast();
    }
    return nullptr;
}

// 0x61f959..0x61f9a4: the body of __RTtypeid's __try.
const TypeDescriptor* TypeidBody(const void* inptr) {
    const CompleteObjectLocator* locator = LocatorOf(inptr);
    if (IsBadReadPtr(locator->type, 8)) {
        ThrowNonRttiObject(game::texts::kBadReadPointerNoRtti.c_str());
    }
    return locator->type;
}

}  // namespace

// Purpose: Finds the complete object a pointer to a polymorphic subobject
// belongs to (dynamic_cast's start).
std::uintptr_t __cdecl Rtti_FindCompleteObject(const void* inptr) {
    const CompleteObjectLocator* locator = LocatorOf(inptr);
    const auto object = reinterpret_cast<std::uintptr_t>(inptr);
    std::uintptr_t complete = object - static_cast<std::uint32_t>(locator->offset);
    if (locator->cdOffset != 0) {
        complete += *reinterpret_cast<const std::uint32_t*>(object - static_cast<std::uint32_t>(locator->cdOffset));
    }
    return complete;
}

// Purpose: The offset of a base class inside the complete object (through
// the vbtable for a virtual base).
std::int32_t __cdecl Rtti_PmdToOffset(std::uintptr_t complete, const Pmd* where) {
    std::int32_t offset = 0;
    if (where->pdisp >= 0) {
        offset = where->pdisp;
        const auto vbtable = *reinterpret_cast<const std::uintptr_t*>(complete + static_cast<std::uint32_t>(where->pdisp));
        offset += *reinterpret_cast<const std::int32_t*>(vbtable + static_cast<std::uint32_t>(where->vdisp));
    }
    return where->mdisp + offset;
}

// Purpose: dynamic_cast's search in a single-inheritance hierarchy: the
// first visible base of the target type.
const BaseClassDescriptor* __cdecl Rtti_FindSITargetTypeInstance(std::uintptr_t /*complete*/,
                                                                  const CompleteObjectLocator* locator,
                                                                  const TypeDescriptor* /*srcType*/,
                                                                  std::int32_t /*srcOffset*/,
                                                                  const TypeDescriptor* targetType) {
    return FirstPlainTarget(locator, targetType, rtti::kBaseNotVisible);
}

// Purpose: dynamic_cast's search with multiple inheritance: the target
// base that contains the source subobject, else the first unambiguous
// visible one.
const BaseClassDescriptor* __cdecl Rtti_FindMITargetTypeInstance(std::uintptr_t complete,
                                                                  const CompleteObjectLocator* locator,
                                                                  const TypeDescriptor* srcType, std::int32_t srcOffset,
                                                                  const TypeDescriptor* targetType) {
    for (std::uint32_t i = 0; i < locator->hierarchy->numBaseClasses; ++i) {
        const BaseClassDescriptor* base = BaseAt(locator, i);
        if (!SameType(base->type, targetType)) {
            continue;
        }
        for (std::uint32_t j = 0; j < base->numContainedBases; ++j) {
            if (ContainsSource(complete, locator, i, srcType, srcOffset, j)) {
                return base;
            }
        }
    }
    return FirstPlainTarget(locator, targetType, rtti::kBaseNotVisible | rtti::kBaseAmbiguous);
}

// Purpose: dynamic_cast's search with virtual inheritance: like the MI
// search, but every target base containing the source must be the same
// subobject (otherwise the cast is ambiguous: null).
const BaseClassDescriptor* __cdecl Rtti_FindVITargetTypeInstance(std::uintptr_t complete,
                                                                  const CompleteObjectLocator* locator,
                                                                  const TypeDescriptor* srcType, std::int32_t srcOffset,
                                                                  const TypeDescriptor* targetType) {
    const BaseClassDescriptor* found = nullptr;
    for (std::uint32_t i = 0; i < locator->hierarchy->numBaseClasses; ++i) {
        const BaseClassDescriptor* base = BaseAt(locator, i);
        if (!SameType(base->type, targetType)) {
            continue;
        }
        for (std::uint32_t j = 0; j < base->numContainedBases; ++j) {
            if (!ContainsSource(complete, locator, i, srcType, srcOffset, j)) {
                continue;
            }
            // 0x61fd49: a second match must be the same subobject (this
            // base's offset first, then the earlier one's).
            if (found != nullptr) {
                const std::int32_t offset = PmdToOffset(complete, &base->where);
                if (PmdToOffset(complete, &found->where) != offset) {
                    return nullptr;
                }
            }
            found = base;
        }
    }
    if (found != nullptr) {
        return found;
    }
    return FirstPlainTarget(locator, targetType, rtti::kBaseNotVisible | rtti::kBaseAmbiguous);
}

// Purpose: dynamic_cast: the pointer to the target type's subobject of the
// object, null (or bad_cast for a reference) if there is none.
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const TypeDescriptor* srcType,
                               const TypeDescriptor* targetType, std::int32_t isReference) {
    if (inptr == nullptr) {
        return nullptr;
    }
    void* result;
    __try {
        result = DynamicCastBody(inptr, vfDelta, srcType, targetType, isReference);
    } __except (IsAccessViolation(GetExceptionCode())) {
        ThrowNonRttiObject(game::texts::kAccessViolationNoRtti.c_str());
    }
    return result;
}

// Purpose: typeid of a polymorphic object: its type descriptor.
const TypeDescriptor* __cdecl Rtti_Typeid(const void* inptr) {
    if (inptr == nullptr) {
        ThrowBadTypeid();
    }
    const TypeDescriptor* type;
    __try {
        type = TypeidBody(inptr);
    } __except (IsAccessViolation(GetExceptionCode())) {
        ThrowNonRttiObject(game::texts::kAccessViolationNoRtti.c_str());
    }
    return type;
}

// Purpose: Constructor of the error typeid of a null pointer throws
// (bad_typeid).
BadTypeid* __fastcall BadTypeid_Construct(BadTypeid* self, void* /*edx*/, const char* what) {
    S3RE_CALL(kExceptionFromText, Exception_FromText)(self, nullptr, &what);
    self->vtable = game::vtables::kBadTypeid;
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests. Three kinds of input, each run through the original and ours:
//  - the game's own RTTI: every vtable of S3.EXE (found by scanning .rdata
//    for complete object locators) as an object, cast to every type
//    descriptor of the hierarchies and a few others;
//  - made-up hierarchies (random attributes, contained-base counts,
//    duplicate names in distinct descriptors, virtual bases through
//    vbtables, constructor displacements), to reach the MI and VI paths and
//    the ambiguity check;
//  - objects whose vtable pointer is unreadable (access violation) or
//    null pointers: the thrown errors are caught with SEH and compared by
//    contents (vtable, text, flag), plus the throw info.

namespace {

struct Thrown {
    bool thrown = false;
    std::uintptr_t info = 0;
    std::uint32_t vtable = 0;
    char what[64] = {};
};

int CaptureThrown(const EXCEPTION_POINTERS* pointers, Thrown* out) {
    const EXCEPTION_RECORD* record = pointers->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const auto* error = reinterpret_cast<const Exception*>(record->ExceptionInformation[1]);
    out->thrown = true;
    out->info = record->ExceptionInformation[2];
    out->vtable = error->vtable;
    if (error->what != nullptr) {
        strncpy_s(out->what, error->what, sizeof(out->what) - 1);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

struct CastResult {
    void* pointer = nullptr;
    Thrown thrown;
};

CastResult CallCast(DynamicCastFn cast, void* inptr, std::int32_t vfDelta, const TypeDescriptor* src,
                    const TypeDescriptor* target, std::int32_t isReference) {
    CastResult result;
    __try {
        result.pointer = cast(inptr, vfDelta, src, target, isReference);
    } __except (CaptureThrown(GetExceptionInformation(), &result.thrown)) {
    }
    return result;
}

struct TypeidResult {
    const TypeDescriptor* type = nullptr;
    Thrown thrown;
};

TypeidResult CallTypeid(TypeidFn typeidFn, const void* inptr) {
    TypeidResult result;
    __try {
        result.type = typeidFn(inptr);
    } __except (CaptureThrown(GetExceptionInformation(), &result.thrown)) {
    }
    return result;
}

bool SameThrown(test::Context& ctx, const Thrown& a, const Thrown& b) {
    bool same = S3RE_EXPECT_EQ(a.thrown, b.thrown);
    if (same && a.thrown) {
        same &= S3RE_EXPECT_EQ(a.info, b.info) && S3RE_EXPECT_EQ(a.vtable, b.vtable) &&
                S3RE_EXPECT_EQ(std::strcmp(a.what, b.what), 0);
    }
    return same;
}

struct RttiOps {
    FindCompleteObjectFn findComplete;
    PmdToOffsetFn pmdToOffset;
    FindTargetFn si;
    FindTargetFn mi;
    FindTargetFn vi;
    DynamicCastFn cast;
    TypeidFn typeidFn;
};

RttiOps OriginalRtti() {
    return {Original_Rtti_FindCompleteObject,      Original_Rtti_PmdToOffset,
            Original_Rtti_FindSITargetTypeInstance, Original_Rtti_FindMITargetTypeInstance,
            Original_Rtti_FindVITargetTypeInstance, Original_Rtti_DynamicCast,
            Original_Rtti_Typeid};
}

constexpr RttiOps kOurRtti{&Rtti_FindCompleteObject,       &Rtti_PmdToOffset, &Rtti_FindSITargetTypeInstance,
                           &Rtti_FindMITargetTypeInstance, &Rtti_FindVITargetTypeInstance, &Rtti_DynamicCast,
                           &Rtti_Typeid};

// One cast through all entry points: the complete object, each search,
// the cast itself (also as a reference) and typeid.
bool CompareCast(test::Context& ctx, const RttiOps& ours, void* inptr, std::int32_t vfDelta, const TypeDescriptor* src,
                 const TypeDescriptor* target, std::int32_t isReference, bool searches) {
    const RttiOps original = OriginalRtti();
    bool same = true;
    if (searches) {
        const std::uintptr_t complete = original.findComplete(inptr);
        same &= S3RE_EXPECT_EQ(complete, ours.findComplete(inptr));
        const CompleteObjectLocator* locator = LocatorOf(inptr);
        const auto srcOffset =
            static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(inptr) - static_cast<std::uint32_t>(vfDelta) - complete);
        same &= S3RE_EXPECT_EQ(original.si(complete, locator, src, srcOffset, target),
                               ours.si(complete, locator, src, srcOffset, target));
        same &= S3RE_EXPECT_EQ(original.mi(complete, locator, src, srcOffset, target),
                               ours.mi(complete, locator, src, srcOffset, target));
        same &= S3RE_EXPECT_EQ(original.vi(complete, locator, src, srcOffset, target),
                               ours.vi(complete, locator, src, srcOffset, target));
        const std::uint32_t count = locator->hierarchy->numBaseClasses;
        for (std::uint32_t i = 0; i < count; ++i) {
            const Pmd* where = &locator->hierarchy->bases[i]->where;
            same &= S3RE_EXPECT_EQ(original.pmdToOffset(complete, where), ours.pmdToOffset(complete, where));
        }
    }
    const CastResult a = CallCast(original.cast, inptr, vfDelta, src, target, isReference);
    const CastResult b = CallCast(ours.cast, inptr, vfDelta, src, target, isReference);
    same &= S3RE_EXPECT_EQ(a.pointer, b.pointer) && SameThrown(ctx, a.thrown, b.thrown);
    const TypeidResult c = CallTypeid(original.typeidFn, inptr);
    const TypeidResult d = CallTypeid(ours.typeidFn, inptr);
    same &= S3RE_EXPECT_EQ(c.type, d.type) && SameThrown(ctx, c.thrown, d.thrown);
    return same;
}

// The game's vtables: dwords of .rdata/.data that point at a complete
// object locator (signature 0, type descriptor and hierarchy inside the
// image, the descriptor's first dword the type_info vtable of a known one).
struct GameRtti {
    std::uintptr_t vtables[1200];
    int vtableCount = 0;
    const TypeDescriptor* types[1200];
    int typeCount = 0;
};

// The image's data sections (.rdata to the end of .data): a range, not a
// game global.
constexpr std::uintptr_t kDataStart = 0x0063a000;  // raw-ok: section bounds
constexpr std::uintptr_t kDataEnd = 0x007ed000;    // raw-ok: section bounds

bool InImage(std::uintptr_t p) {
    return p >= kDataStart && p < kDataEnd;
}

void ScanGameRtti(GameRtti& out) {
    const auto typeInfoVtable = *reinterpret_cast<const std::uint32_t*>(game::type_descriptor::kCDropdown);
    for (std::uintptr_t slot = kDataStart; slot + 8 <= kDataEnd; slot += 4) {
        const std::uintptr_t col = *reinterpret_cast<const std::uint32_t*>(slot);
        if (!InImage(col) || (col & 3) != 0 || !InImage(col + 0x14)) {
            continue;
        }
        const auto* locator = reinterpret_cast<const CompleteObjectLocator*>(col);
        const auto type = reinterpret_cast<std::uintptr_t>(locator->type);
        const auto hierarchy = reinterpret_cast<std::uintptr_t>(locator->hierarchy);
        if (locator->signature != 0 || !InImage(type) || !InImage(hierarchy) ||
            *reinterpret_cast<const std::uint32_t*>(type) != typeInfoVtable) {
            continue;
        }
        if (out.vtableCount < 1200) {
            out.vtables[out.vtableCount++] = slot + 4;
        }
        for (std::uint32_t i = 0; i < locator->hierarchy->numBaseClasses && out.typeCount < 1200; ++i) {
            out.types[out.typeCount++] = locator->hierarchy->bases[i]->type;
        }
    }
}

// A made-up hierarchy and an object of it, all inside one buffer.
struct FakeHierarchy {
    alignas(8) std::uint8_t typeBytes[8][24];
    BaseClassDescriptor bases[8];
    const BaseClassDescriptor* baseArray[8];
    rtti::ClassHierarchyDescriptor hierarchy;
    CompleteObjectLocator locator;
    const CompleteObjectLocator* vtable[2];  // [0] the locator, [1] the vtable's first slot
    std::int32_t vbtable[8];
    std::uint32_t object[16];  // +0x00..0x1f vbtable pointers, +0x20.. the subobject
    std::uint32_t guard;

    const TypeDescriptor* Type(std::uint32_t k) const {
        return reinterpret_cast<const TypeDescriptor*>(typeBytes[k]);
    }
};

const char* const kFakeNames[] = {".?AVA@@", ".?AVB@@", ".?AVC@@", ".?AVD@@", ".?AVA@@"};

// inptr: the subobject at object + offset; *vfDelta and *src picked so that
// the source often lies at a base's computed offset.
void BuildFake(test::Rng& rng, FakeHierarchy& h, void** inptr, std::int32_t* vfDelta,
               const TypeDescriptor** src, const TypeDescriptor** target) {
    std::memset(&h, 0, sizeof(h));
    for (int k = 0; k < 8; ++k) {
        std::memcpy(h.typeBytes[k] + 8, kFakeNames[rng.Below(5)], 8);
    }
    const std::uint32_t count = rng.Below(7);
    for (std::uint32_t i = 0; i < count; ++i) {
        BaseClassDescriptor& base = h.bases[i];
        base.type = h.Type(rng.Below(8));
        base.numContainedBases = rng.Below(count - i);
        base.where.mdisp = static_cast<std::int32_t>(4 * rng.Below(6));
        base.where.pdisp = rng.Chance(1, 2) ? -1 : static_cast<std::int32_t>(4 * rng.Below(4));
        base.where.vdisp = static_cast<std::int32_t>(4 * rng.Below(8));
        base.attributes = rng.Below(8);
        h.baseArray[i] = &base;
    }
    h.hierarchy.attributes = rng.Below(4);
    h.hierarchy.numBaseClasses = count;
    h.hierarchy.bases = h.baseArray;
    for (int k = 0; k < 8; ++k) {
        h.vbtable[k] = static_cast<std::int32_t>(4 * rng.Below(4));
    }
    const std::uint32_t offset = rng.Chance(1, 2) ? 0x20 : 0x30;
    const std::uint32_t cdOffset = rng.Chance(2, 3) ? 0 : 4 * (1 + rng.Below(2));
    h.locator.offset = static_cast<std::int32_t>(offset);
    h.locator.cdOffset = static_cast<std::int32_t>(cdOffset);
    h.locator.type = h.Type(0);
    h.locator.hierarchy = &h.hierarchy;
    h.vtable[0] = &h.locator;
    auto* bytes = reinterpret_cast<std::uint8_t*>(h.object);
    const std::uint32_t displacement = 4 * rng.Below(3);  // keeps the complete object's vbtable pointers in range
    for (int k = 0; k < 6; ++k) {
        h.object[k] = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(h.vbtable));
    }
    *reinterpret_cast<const void**>(bytes + offset) = &h.vtable[1];
    if (cdOffset != 0) {
        *reinterpret_cast<std::uint32_t*>(bytes + offset - cdOffset) = displacement;
    }
    *inptr = bytes + offset;
    // The complete object as the original finds it, and the base offsets.
    const std::uintptr_t complete =
        reinterpret_cast<std::uintptr_t>(bytes) + (cdOffset != 0 ? displacement : 0);
    std::int32_t srcOffset = static_cast<std::int32_t>(rng.Below(16) * 4);
    *src = h.Type(rng.Below(8));
    if (count > 0 && rng.Chance(3, 4)) {
        const BaseClassDescriptor& base = h.bases[rng.Below(count)];
        srcOffset = Original_Rtti_PmdToOffset(complete, &base.where);
        *src = rng.Chance(3, 4) ? base.type : *src;
    }
    *vfDelta = static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(*inptr) - complete) - srcOffset;
    *target = rng.Chance(1, 8) ? h.Type(rng.Below(8)) : (count > 0 ? h.bases[rng.Below(count)].type : h.Type(0));
}

void CompareRtti(test::Context& ctx, const RttiOps& ours, int fakeCases) {
    static GameRtti game;  // large: not on the stack
    if (game.vtableCount == 0) {
        ScanGameRtti(game);
    }
    S3RE_EXPECT(game.vtableCount > 500);
    test::Rng& rng = ctx.rng();
    // The game's RTTI: every vtable, a few targets each.
    for (int v = 0; v < game.vtableCount; ++v) {
        // Every word a pointer to a zeroed vbtable, so that a virtual base's
        // PMD reads stay valid.
        static std::uint32_t zeros[64];
        std::uint32_t object[64];
        for (auto& word : object) {
            word = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(zeros));
        }
        object[0] = static_cast<std::uint32_t>(game.vtables[v]);
        const auto* locator = LocatorOf(object);
        if (locator->offset != 0 || locator->cdOffset != 0) {
            continue;  // a vtable of a subobject: needs the whole object (made-up cases cover the arithmetic)
        }
        for (int t = 0; t < 4; ++t) {
            const TypeDescriptor* target = game.types[rng.Below(static_cast<std::uint32_t>(game.typeCount))];
            if (t == 0 && locator->hierarchy->numBaseClasses > 0) {
                target = locator->hierarchy->bases[rng.Below(locator->hierarchy->numBaseClasses)]->type;
            }
            const TypeDescriptor* src = t == 1 ? target : locator->type;
            if (!CompareCast(ctx, ours, object, 0, src, target, rng.Chance(1, 4) ? 1 : 0, true)) {
                return;
            }
        }
    }
    // Made-up hierarchies.
    for (int i = 0; i < fakeCases; ++i) {
        FakeHierarchy h;
        void* inptr;
        std::int32_t vfDelta;
        const TypeDescriptor* src;
        const TypeDescriptor* target;
        BuildFake(rng, h, &inptr, &vfDelta, &src, &target);
        const std::int32_t isReference = rng.Chance(1, 3) ? static_cast<std::int32_t>(rng.Below(3)) : 0;
        if (!CompareCast(ctx, ours, inptr, vfDelta, src, target, isReference, true)) {
            return;
        }
    }
    // Null and unreadable objects.
    std::uint32_t badObject[2] = {0x00000010, 0};
    const TypeDescriptor* someType = game.types[0];
    for (int i = 0; i < 4; ++i) {
        void* inptr = i < 2 ? static_cast<void*>(badObject) : nullptr;
        if (!CompareCast(ctx, ours, inptr, 0, someType, someType, i & 1, false)) {
            return;
        }
    }
}

// A deliberately wrong SI search: ignores the "not visible" attribute.
const BaseClassDescriptor* __cdecl WrongRttiFindSI(std::uintptr_t /*complete*/, const CompleteObjectLocator* locator,
                                                   const TypeDescriptor* /*srcType*/, std::int32_t /*srcOffset*/,
                                                   const TypeDescriptor* targetType) {
    return FirstPlainTarget(locator, targetType, 0);
}

}  // namespace

S3RE_TEST(CrtRtti_MatchOriginal) {
    CompareRtti(ctx, kOurRtti, 20000);
}

S3RE_TEST(CrtRtti_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x5E240001, true);
    RttiOps wrong = kOurRtti;
    wrong.si = &WrongRttiFindSI;
    CompareRtti(probe, wrong, 20000);
    S3RE_EXPECT(probe.failures() > 0);
}

// Real C++ virtual classes in a half-converted hierarchy
// (docs/virtual_classes_plan.md section 4): the converted base has the
// compiler's RTTI and type descriptor; a derived class not yet converted has
// MSVC 6 data as tools/class_data.py writes it, with the base's descriptor
// the compiler's (&typeid). The original's __RTDynamicCast and ours cast
// between them both ways, and a real derived object (the compiler's
// locator, hierarchy and base class descriptors) too. A second descriptor
// of the base (the original's name) matches nothing: why each class must
// have one.
struct ConvertedBase {
    virtual ~ConvertedBase() = default;
    std::uint32_t field = 1;
};
struct ConvertedDerived : ConvertedBase {
    std::uint32_t more = 2;
};
struct ConvertedOther {
    virtual ~ConvertedOther() = default;
};

S3RE_TEST(CrtRtti_CompilerDescriptorsInMixedHierarchy) {
    const auto descriptor = [](const std::type_info& type) { return reinterpret_cast<const TypeDescriptor*>(&type); };
    const TypeDescriptor* const base = descriptor(typeid(ConvertedBase));
    struct NamedDescriptor {
        std::uint32_t vtable;
        std::uint32_t spare;
        char name[28];
    };
    std::uint32_t typeInfoVtable;  // type_info's vtable (the descriptors' first word)
    std::memcpy(&typeInfoVtable, &typeid(ConvertedBase), sizeof(typeInfoVtable));
    static NamedDescriptor derivedName{0, 0, ".?AVUnconvertedDerived@@"};
    static NamedDescriptor baseCopy{0, 0, ".?AVConvertedBase@@"};  // a second descriptor of the base
    derivedName.vtable = typeInfoVtable;
    baseCopy.vtable = typeInfoVtable;
    const auto* const derived = reinterpret_cast<const TypeDescriptor*>(&derivedName);
    const auto* const copy = reinterpret_cast<const TypeDescriptor*>(&baseCopy);
    static BaseClassDescriptor derivedBase{};
    static BaseClassDescriptor baseBase{};
    derivedBase = BaseClassDescriptor{derived, 1, {0, -1, 0}, 0};
    baseBase = BaseClassDescriptor{base, 0, {0, -1, 0}, 0};
    static const BaseClassDescriptor* const bases[] = {&derivedBase, &baseBase};
    static const rtti::ClassHierarchyDescriptor hierarchy{0, 0, 2, bases};
    static CompleteObjectLocator locator{};
    locator = CompleteObjectLocator{0, 0, 0, derived, &hierarchy};
    static std::uint32_t vtable[2] = {};
    vtable[0] = reinterpret_cast<std::uint32_t>(&locator);
    std::uint32_t unconverted[3] = {reinterpret_cast<std::uint32_t>(&vtable[1]), 1, 2};
    ConvertedDerived real;
    struct Case {
        void* object;
        const TypeDescriptor* source;
        const TypeDescriptor* target;
        void* expected;
    };
    const Case cases[] = {
        {unconverted, base, derived, unconverted},       // down from the converted base
        {unconverted, derived, base, unconverted},       // up to it
        {unconverted, base, descriptor(typeid(ConvertedOther)), nullptr},
        {unconverted, derived, copy, nullptr},           // the base's second descriptor
        {&real, base, descriptor(typeid(ConvertedDerived)), &real},
        {&real, descriptor(typeid(ConvertedDerived)), base, &real},
        {&real, base, derived, nullptr},
        {&real, base, copy, nullptr},
    };
    for (const Case& c : cases) {
        S3RE_EXPECT_EQ(Original_Rtti_DynamicCast(c.object, 0, c.source, c.target, 0), c.expected);
        S3RE_EXPECT_EQ(Rtti_DynamicCast(c.object, 0, c.source, c.target, 0), c.expected);
    }
}

S3RE_TEST(BadTypeid_MatchOriginal) {
    const char* const texts[] = {"", "Attempted a typeid of NULL pointer!", "x"};
    // The object and a guard dword after it.
#pragma pack(push, 1)
    struct Guarded {
        BadTypeid error;
        std::uint32_t after;
    };
#pragma pack(pop)
    for (int i = 0; i < 60; ++i) {
        Guarded a;
        Guarded b;
        ctx.rng().Fill(&a, sizeof(a));
        std::memcpy(&b, &a, sizeof(a));
        const char* text = texts[i % 3];
        S3RE_EXPECT(Original_BadTypeid_Construct(&a.error, nullptr, text) == &a.error);
        S3RE_EXPECT(BadTypeid_Construct(&b.error, nullptr, text) == &b.error);
        S3RE_EXPECT_EQ(a.error.vtable, b.error.vtable);
        S3RE_EXPECT_EQ(a.error.owned, b.error.owned);
        S3RE_EXPECT_EQ(a.after, b.after);
        S3RE_EXPECT_EQ(std::strcmp(a.error.what, b.error.what), 0);
        const auto destroy = S3RE_CALL(0x0062164a, Exception_Destroy);  // ~exception
        destroy(&a.error, nullptr);
        destroy(&b.error, nullptr);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6

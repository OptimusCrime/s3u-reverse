// The Watcom vector members compiled for the UI's element types (Dirk\dialog.cpp's
// unit, wip/dialog-r9): CListView's column vector (CColumn, 0x20 bytes),
// its line vector (CLine, 0x14 bytes) and a vector of strings. Layout of
// the vectors: watcom/vector_base.h. All thiscall. The library's error
// hooks are the empty function 0x59f200, so their calls are left out.
//
// IndexCheck (the checked operator[]'s index; (index) ret 4, EAX = the
//   index to use): String 0x00428c80, CColumn 0x00429180, CLine 0x00429510,
//   the same code with their own resize. In range (0 <= index <= length -
//   1, signed): index. A non-empty vector: 0 for a negative index, else
//   length - 1. An empty one: with capacity 0 the bare vector's resize(1)
//   (String: WCValVector<String>::resize 0x40a580; CColumn 0x429a80; CLine
//   0x429b50), on failure EAX 0 at once, else a length above 1 (unsigned)
//   is clamped to 1 (it is 0 here); then the vector's slot 1 (offset 4)
//   with 0, length = 1, EAX 0.
// WCBareVectorBase<CColumn>::resize (0x00429a80) / <CLine> (0x00429b50):
//   (n) ret 4: keep = min(filled, n) (signed). n != 0: a block of n
//   elements (32-bit product) from operator new; null: EAX 0, nothing
//   changed. The first `keep` elements are copy-constructed into it (each
//   destination null-checked; CColumn 0x4275a0, CLine 0x4277a0). n == 0:
//   no block. Then the `filled` old elements are destroyed (filled re-read;
//   ~CColumn 0x4275e0, ~CLine 0x4277d0), the old block freed (also a null
//   one), filled = keep, data = the new block, capacity = n. EAX = 1.
// WCValOrderedVector<CColumn>::insertAt (0x00429210): (index, const CColumn&
//   value) ret 8. The index is clamped to 0..length (signed). A full vector
//   (length == capacity) grows by its step (+0x18; 0: EAX 0) the way resize
//   does, inlined, except that the old elements are destroyed through the
//   scalar deleting destructor 0x429730 with flag 0, and length is clamped
//   to the new capacity (unsigned). At the end (index == length): the new
//   element copy-constructed from value (unless its address is null).
//   Otherwise the last element is copy-constructed into the slot after it
//   (null-checked), the elements length-2 down to index assigned one up
//   (CColumn::operator= 0x427600, data re-read), and value assigned to
//   `index`. length and filled grow by one. EAX = 1.
// WCOrderedVectorBase<CLine-sized>::base_find (0x004295a0): (value, unused,
//   int* index) ret 0xc: from *index up to length - 1 (signed, length
//   re-read), the vector's slot 2 (offset 8; equality) with (element,
//   value); at the first non-zero result *index = its position, EAX 1;
//   none: EAX 0, *index unchanged. Elements of 0x14 bytes.

#include "game/call.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/deleting_destructors.cpp
std::uintptr_t __fastcall ScalarDeletingDestructor_429730(std::uintptr_t self, void*, std::uint32_t flags);
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using watcom::VectorBase;

S3RE_CODE_CONSTANT std::uintptr_t kStringVectorResize = S3RE_CODE(0x0040a580, StringVector_Resize);   // WCValVector<String>::resize (ours)
S3RE_CODE_CONSTANT std::uintptr_t kColumnBareResize = S3RE_CODE(0x00429a80, WCBareVectorBase_CColumn_resize);     // WCBareVectorBase<CColumn>::resize (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineBareResize = S3RE_CODE(0x00429b50, WCBareVectorBase_CLine_resize);       // WCBareVectorBase<CLine>::resize (ours)
S3RE_CODE_CONSTANT std::uintptr_t kColumnCopy = S3RE_CODE(0x004275a0, CColumn_CopyConstruct);           // CColumn::CColumn(const&) (ours)
S3RE_CODE_CONSTANT std::uintptr_t kColumnDestroy = S3RE_CODE(0x004275e0, CColumn_Destroy);        // CColumn::~CColumn (ours)
constexpr std::uintptr_t kColumnAssign = 0x00427600;         // CColumn::operator= (ours)
constexpr std::uintptr_t kColumnDeletingDestroy = 0x00429730;  // CColumn's scalar deleting destructor (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineCopy = S3RE_CODE(0x004277a0, CLine_CopyConstruct);             // CLine::CLine(const&) (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineDestroy = S3RE_CODE(0x004277d0, CLine_Destroy);          // CLine::~CLine (ours)

constexpr std::uint32_t kColumnBytes = 0x20;
constexpr std::uint32_t kLineBytes = 0x14;
constexpr std::uint32_t kLengthChangedSlot = 1;  // vtable slot (offset 4)
constexpr std::uint32_t kEqualsSlot = 2;         // vtable slot (offset 8)

using Thiscall0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Thiscall2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);

template <typename Fn>
Fn VirtualSlot(const VectorBase* vector, std::uint32_t slot) {
    return reinterpret_cast<Fn>(reinterpret_cast<const std::uint32_t*>(vector->vtable)[slot]);
}

std::uint32_t AddressOf(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

// The shared body of the IndexCheck copies (see the header).
std::uint32_t CheckIndex(VectorBase* self, std::int32_t index, std::uintptr_t bareResize) {
    const auto last = static_cast<std::int32_t>(self->length - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (self->length != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (self->capacity == 0) {
        if (reinterpret_cast<Thiscall1>(bareResize)(AddressOf(self), nullptr, 1) == 0) {
            return 0;
        }
        if (self->length > 1) {
            self->length = 1;
        }
    }
    VirtualSlot<Thiscall1>(self, kLengthChangedSlot)(AddressOf(self), nullptr, 0);
    self->length = 1;
    return 0;
}

// A new block of `count` elements holding copies of the first `keep` old
// ones; false when operator new fails (the shared part of the bare resize
// and the inlined growth of insertAt).
bool CopyIntoNewBlock(const VectorBase* self, std::uint32_t count, std::int32_t keep, std::uint32_t elementBytes,
                      std::uintptr_t copy, std::uint32_t* block) {
    *block = 0;
    if (count == 0) {
        return true;
    }
    *block = AddressOf(msvc6::GameOperatorNew(count * elementBytes));
    if (*block == 0) {
        return false;
    }
    for (std::int32_t i = 0; i < keep; ++i) {
        const std::uint32_t to = *block + static_cast<std::uint32_t>(i) * elementBytes;
        if (to != 0) {
            reinterpret_cast<Thiscall1>(copy)(to, nullptr, self->data + static_cast<std::uint32_t>(i) * elementBytes);
        }
    }
    return true;
}

std::int32_t Keep(const VectorBase* self, std::uint32_t count) {
    return self->filled < static_cast<std::int32_t>(count) ? self->filled : static_cast<std::int32_t>(count);
}

std::uint32_t BareResize(VectorBase* self, std::uint32_t n, std::uint32_t elementBytes, std::uintptr_t copy,
                         std::uintptr_t destroy) {
    const std::int32_t keep = Keep(self, n);
    std::uint32_t block = 0;
    if (!CopyIntoNewBlock(self, n, keep, elementBytes, copy, &block)) {
        return 0;
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        reinterpret_cast<Thiscall0>(destroy)(self->data + static_cast<std::uint32_t>(i) * elementBytes, nullptr);
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(self->data)));
    self->filled = keep;
    self->data = block;
    self->capacity = n;
    return 1;
}

// A CColumn at a vector slot's address.
ListColumn* ColumnAt(std::uint32_t address) {
    return reinterpret_cast<ListColumn*>(static_cast<std::uintptr_t>(address));
}

}  // namespace

using IndexCheckFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::int32_t index);
using ResizeFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t n);
using InsertAtFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::int32_t index, std::uint32_t value);
using BaseFindFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t value, std::uint32_t unused,
                                              std::int32_t* index);

// Purpose: The checked index of a vector of strings' operator[] (clamps it,
// makes an empty vector one long).
std::uint32_t __fastcall WCValOrderedVector_String_IndexCheck(VectorBase* self, void*, std::int32_t index) {
    return CheckIndex(self, index, kStringVectorResize);
}

// Purpose: The checked index of the list view's column vector.
std::uint32_t __fastcall WCValOrderedVector_CColumn_IndexCheck(VectorBase* self, void*, std::int32_t index) {
    return CheckIndex(self, index, kColumnBareResize);
}

// Purpose: The checked index of the list view's line vector.
std::uint32_t __fastcall WCValOrderedVector_CLine_IndexCheck(VectorBase* self, void*, std::int32_t index) {
    return CheckIndex(self, index, kLineBareResize);
}

// Purpose: Reallocates the list view's column storage to n entries.
std::uint32_t __fastcall WCBareVectorBase_CColumn_resize(VectorBase* self, void*, std::uint32_t n) {
    return BareResize(self, n, kColumnBytes, kColumnCopy, kColumnDestroy);
}

// Purpose: Reallocates the list view's line storage to n entries.
std::uint32_t __fastcall WCBareVectorBase_CLine_resize(VectorBase* self, void*, std::uint32_t n) {
    return BareResize(self, n, kLineBytes, kLineCopy, kLineDestroy);
}

// Purpose: Inserts a column into the list view's column vector at a
// position (growing it by its step when full).
std::uint32_t __fastcall WCValOrderedVector_CColumn_insertAt(VectorBase* self, void*, std::int32_t index,
                                                             std::uint32_t value) {
    if (index > static_cast<std::int32_t>(self->length)) {
        index = static_cast<std::int32_t>(self->length);
    } else if (index < 0) {
        index = 0;
    }
    if (self->length == self->capacity) {
        if (self->grow == 0) {
            return 0;
        }
        const std::uint32_t capacity = self->grow + self->capacity;
        const std::int32_t keep = Keep(self, capacity);
        std::uint32_t block = 0;
        if (!CopyIntoNewBlock(self, capacity, keep, kColumnBytes, kColumnCopy, &block)) {
            return 0;
        }
        for (std::int32_t i = 0; i < self->filled; ++i) {
            S3RE_CALL(kColumnDeletingDestroy, msvc6::ScalarDeletingDestructor_429730)(
                self->data + static_cast<std::uint32_t>(i) * kColumnBytes, nullptr, 0);
        }
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(self->data)));
        self->data = block;
        self->filled = keep;
        self->capacity = capacity;
        if (self->length > capacity) {
            self->length = capacity;
        }
    }
    const auto at = static_cast<std::uint32_t>(index);
    if (at == self->length) {
        const std::uint32_t slot = self->data + at * kColumnBytes;
        if (slot != 0) {
            S3RE_CALL(kColumnCopy, CColumn_CopyConstruct)(ColumnAt(slot), nullptr, ColumnAt(value));
        }
    } else {
        const std::uint32_t end = self->data + self->length * kColumnBytes;
        if (end != 0) {
            S3RE_CALL(kColumnCopy, CColumn_CopyConstruct)(ColumnAt(end), nullptr, ColumnAt(end - kColumnBytes));
        }
        for (std::int32_t k = static_cast<std::int32_t>(self->length) - 2; k >= index; --k) {
            const std::uint32_t from = self->data + static_cast<std::uint32_t>(k) * kColumnBytes;
            S3RE_CALL(kColumnAssign, CColumn_Assign)(ColumnAt(from + kColumnBytes), nullptr, ColumnAt(from));
        }
        S3RE_CALL(kColumnAssign, CColumn_Assign)(ColumnAt(self->data + at * kColumnBytes), nullptr, ColumnAt(value));
    }
    ++self->length;
    ++self->filled;
    return 1;
}

// Purpose: Finds the next element equal to a value from a start position
// on (the vector's own equality slot).
std::uint32_t __fastcall WCOrderedVectorBase_base_find(VectorBase* self, void*, std::uint32_t value, std::uint32_t,
                                                       std::int32_t* index) {
    for (std::int32_t i = *index; i < static_cast<std::int32_t>(self->length); ++i) {
        const std::uint32_t element = self->data + static_cast<std::uint32_t>(i) * kLineBytes;
        if (VirtualSlot<Thiscall2>(self, kEqualsSlot)(AddressOf(self), nullptr, element, value) != 0) {
            *index = i;
            return 1;
        }
    }
    return 0;
}

S3RE_HOOK(0x00428c80, WCValOrderedVector_String_IndexCheck, IndexCheckFn,
          Original_WCValOrderedVector_String_IndexCheck, WCValOrderedVector_String_IndexCheck);
S3RE_HOOK(0x00429180, WCValOrderedVector_CColumn_IndexCheck, IndexCheckFn,
          Original_WCValOrderedVector_CColumn_IndexCheck, WCValOrderedVector_CColumn_IndexCheck);
S3RE_HOOK(0x00429510, WCValOrderedVector_CLine_IndexCheck, IndexCheckFn, Original_WCValOrderedVector_CLine_IndexCheck,
          WCValOrderedVector_CLine_IndexCheck);
S3RE_HOOK(0x00429a80, WCBareVectorBase_CColumn_resize, ResizeFn, Original_WCBareVectorBase_CColumn_resize,
          WCBareVectorBase_CColumn_resize);
S3RE_HOOK(0x00429b50, WCBareVectorBase_CLine_resize, ResizeFn, Original_WCBareVectorBase_CLine_resize,
          WCBareVectorBase_CLine_resize);
S3RE_HOOK(0x00429210, WCValOrderedVector_CColumn_insertAt, InsertAtFn, Original_WCValOrderedVector_CColumn_insertAt,
          WCValOrderedVector_CColumn_insertAt);
S3RE_HOOK(0x004295a0, WCOrderedVectorBase_base_find, BaseFindFn, Original_WCOrderedVectorBase_base_find,
          WCOrderedVectorBase_base_find);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the vector at kThis with the fake
// vtable, its data in the buffer; operator new / delete, the element
// members and the resizes are recording stubs (new returns a block in the
// buffer or 0).
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kData = 0x2000;   // the old block
constexpr std::size_t kBlock = 0x2800;  // what operator new returns
constexpr std::size_t kValue = 0x3000;  // an element to insert
constexpr std::size_t kVectorVtable = 0x3a00;  // slot 1: 1 argument, slot 2: 2 arguments
constexpr std::uint32_t kLengthChangedId = 0xc0000004u;
constexpr std::uint32_t kEqualsId = 0xc0000008u;

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    hash ^= call.self;
    if (call.callee == msvc6::kOperatorNew) {
        return hash % 4 == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kBlock);
    }
    if (call.callee == kStringVectorResize || call.callee == kColumnBareResize || call.callee == kLineBareResize) {
        return hash % 3 == 0 ? 0 : 1;
    }
    return hash ^ (hash >> 9);
}

std::int32_t SmallSigned(test::Rng& r) {
    return r.Chance(1, 8) ? static_cast<std::int32_t>(r.Next32()) : r.Range(-2, 9);
}

void VectorSetup(test::Rng& r, std::uint8_t* b) {
    kit::Put(b, kVectorVtable + 4, AddressOf(kit::ThisStubFor<kLengthChangedId>(std::make_index_sequence<1>{})));
    kit::Put(b, kVectorVtable + 8, AddressOf(kit::ThisStubFor<kEqualsId>(std::make_index_sequence<2>{})));
    kit::Link(b, kThis, kVectorVtable);
    kit::Link(b, kThis + 8, kData);
    kit::Put(b, kThis + 0x0c, r.Chance(1, 3) ? 0 : r.Below(8));
    kit::Put(b, kThis + 0x10, static_cast<std::uint32_t>(r.Chance(1, 8) ? -r.Range(1, 3) : r.Below(8)));
    kit::Put(b, kThis + 0x14, r.Chance(1, 3) ? 0 : r.Chance(1, 8) ? r.Next32() : r.Below(8));
    kit::Put(b, kThis + 0x18, r.Chance(1, 4) ? 0 : r.Below(4));
    if (r.Chance(1, 3)) {  // a full vector
        kit::Put(b, kThis + 0x14, r.Below(8));
        std::memcpy(b + kThis + 0x0c, b + kThis + 0x14, 4);
    }
}

struct Members {
    IndexCheckFn indexChecks[3] = {&WCValOrderedVector_String_IndexCheck, &WCValOrderedVector_CColumn_IndexCheck,
                                   &WCValOrderedVector_CLine_IndexCheck};
    ResizeFn resizes[2] = {&WCBareVectorBase_CColumn_resize, &WCBareVectorBase_CLine_resize};
    InsertAtFn insertAt = &WCValOrderedVector_CColumn_insertAt;
    BaseFindFn baseFind = &WCOrderedVectorBase_base_find;
};

VectorBase* Self(std::uintptr_t base) {
    return reinterpret_cast<VectorBase*>(base + kThis);
}

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    const IndexCheckFn originalChecks[3] = {Original_WCValOrderedVector_String_IndexCheck,
                                            Original_WCValOrderedVector_CColumn_IndexCheck,
                                            Original_WCValOrderedVector_CLine_IndexCheck};
    {
        kit::Stubs stubs;
        stubs.This<kStringVectorResize, 1>().This<kColumnBareResize, 1>().This<kLineBareResize, 1>();
        for (int k = 0; k < 3; ++k) {
            kit::Compare(
                ctx, "IndexCheck", cases, VectorSetup,
                [&](std::uintptr_t base, test::Rng& r) {
                    return originalChecks[k](Self(base), nullptr, SmallSigned(r));
                },
                [&](std::uintptr_t base, test::Rng& r) { return ours.indexChecks[k](Self(base), nullptr, SmallSigned(r)); },
                0xffffffffu, &Effect);
        }
    }
    kit::Stubs stubs;
    stubs.Cdecl<msvc6::kOperatorNew, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>()
        .This<kColumnCopy, 1>()
        .This<kColumnDestroy, 0>()
        .This<kColumnAssign, 1>()
        .This<kColumnDeletingDestroy, 1>()
        .This<kLineCopy, 1>()
        .This<kLineDestroy, 0>();
    const ResizeFn originalResizes[2] = {Original_WCBareVectorBase_CColumn_resize,
                                         Original_WCBareVectorBase_CLine_resize};
    for (int k = 0; k < 2; ++k) {
        kit::Compare(
            ctx, "BareResize", cases, VectorSetup,
            [&](std::uintptr_t base, test::Rng& r) {
                return originalResizes[k](Self(base), nullptr, r.Chance(1, 4) ? 0 : r.Below(10));
            },
            [&](std::uintptr_t base, test::Rng& r) {
                return ours.resizes[k](Self(base), nullptr, r.Chance(1, 4) ? 0 : r.Below(10));
            },
            0xffffffffu, &Effect);
    }
    // insertAt: a small length (the assignment loop runs length - index times).
    kit::Compare(
        ctx, "InsertAt", cases,
        [](test::Rng& r, std::uint8_t* b) {
            VectorSetup(r, b);
            kit::Put(b, kThis + 0x14, r.Below(8));
            if (r.Chance(1, 2)) {
                std::memcpy(b + kThis + 0x0c, b + kThis + 0x14, 4);
            }
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::int32_t index = SmallSigned(r);
            return Original_WCValOrderedVector_CColumn_insertAt(Self(base), nullptr, index, kit::At(base, kValue));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::int32_t index = SmallSigned(r);
            return ours.insertAt(Self(base), nullptr, index, kit::At(base, kValue));
        },
        0xffffffffu, &Effect);
    // base_find: the start index in the buffer, the length small; the
    // equality slot's results fixed by the call.
    kit::Compare(
        ctx, "BaseFind", cases,
        [](test::Rng& r, std::uint8_t* b) {
            VectorSetup(r, b);
            kit::Put(b, kThis + 0x14, r.Below(9));
            kit::Put(b, kValue, static_cast<std::uint32_t>(r.Range(-2, 9)));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t value = r.Next32();
            return Original_WCOrderedVectorBase_base_find(Self(base), nullptr, value, r.Next32(),
                                                          reinterpret_cast<std::int32_t*>(base + kValue));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t value = r.Next32();
            return ours.baseFind(Self(base), nullptr, value, r.Next32(), reinterpret_cast<std::int32_t*>(base + kValue));
        },
        0xffffffffu, [](const kit::Call& call, const std::uint32_t* raw) -> std::uint32_t {
            return call.callee == kEqualsId ? ((call.args[0] * 2654435761u) >> 29) == 0
                                                                    : Effect(call, raw);
        });
}

std::uint32_t __fastcall WrongIndexCheck(VectorBase* self, void* edx, std::int32_t index) {
    const std::uint32_t result = WCValOrderedVector_CLine_IndexCheck(self, edx, index);
    return index > static_cast<std::int32_t>(self->length) ? result + 1 : result;  // past the end not clamped
}
std::uint32_t __fastcall WrongResize(VectorBase* self, void* edx, std::uint32_t n) {
    const std::int32_t filled = self->filled;
    const std::uint32_t result = WCBareVectorBase_CColumn_resize(self, edx, n);
    if (result != 0 && filled > static_cast<std::int32_t>(n)) {
        self->filled = filled;  // filled not clamped
    }
    return result;
}
std::uint32_t __fastcall WrongInsertAt(VectorBase* self, void* edx, std::int32_t index, std::uint32_t value) {
    return WCValOrderedVector_CColumn_insertAt(self, edx, index < 0 ? 1 : index, value);
}
std::uint32_t __fastcall WrongBaseFind(VectorBase* self, void* edx, std::uint32_t value, std::uint32_t unused,
                                       std::int32_t* index) {
    const std::uint32_t found = WCOrderedVectorBase_base_find(self, edx, value, unused, index);
    if (found == 0) {
        *index = -1;
    }
    return found;
}

}  // namespace

S3RE_TEST(UiListVectors_MatchOriginal) {
    CompareAll(ctx, Members{}, 800);
}

S3RE_TEST(UiListVectors_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 4; ++k) {
        Members wrong;
        if (k == 0) {
            wrong.indexChecks[2] = &WrongIndexCheck;
        } else if (k == 1) {
            wrong.resizes[0] = &WrongResize;
        } else if (k == 2) {
            wrong.insertAt = &WrongInsertAt;
        } else {
            wrong.baseFind = &WrongBaseFind;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 300);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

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
#include "game/ui/ui_control_fields.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/deleting_destructors.cpp
s3re::game::ListColumn* __fastcall ScalarDeletingDestructor_429730(s3re::game::ListColumn* self, void*, std::uint32_t flags);
}  // namespace s3re::msvc6

namespace s3re::game {

// ui/ui_list_vectors.cpp
std::uint32_t __fastcall WCBareVectorBase_CColumn_resize(ColumnVector* self, void*, std::uint32_t n);
std::uint32_t __fastcall WCBareVectorBase_CLine_resize(LineVector* self, void*, std::uint32_t n);

namespace {

using watcom::VectorBase;

S3RE_CODE_CONSTANT std::uintptr_t kStringVectorResize = S3RE_CODE(0x0040a580, StringVector_Resize);   // WCValVector<String>::resize (ours)
S3RE_CODE_CONSTANT std::uintptr_t kColumnBareResize = S3RE_CODE(0x00429a80, WCBareVectorBase_CColumn_resize);     // WCBareVectorBase<CColumn>::resize (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineBareResize = S3RE_CODE(0x00429b50, WCBareVectorBase_CLine_resize);       // WCBareVectorBase<CLine>::resize (ours)
constexpr std::uintptr_t kColumnDeletingDestroy = 0x00429730;  // CColumn's scalar deleting destructor (ours)
// The elements' members (called as ListColumn's and ListLine's methods).
S3RE_CODE_CONSTANT std::uintptr_t kColumnCopy = S3RE_CODE(0x004275a0, CColumn_CopyConstruct);           // CColumn::CColumn(const&) (ours)
S3RE_CODE_CONSTANT std::uintptr_t kColumnDestroy = S3RE_CODE(0x004275e0, CColumn_Destroy);        // CColumn::~CColumn (ours)
constexpr std::uintptr_t kColumnAssign = 0x00427600;         // CColumn::operator= (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineCopy = S3RE_CODE(0x004277a0, CLine_CopyConstruct);             // CLine::CLine(const&) (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineDestroy = S3RE_CODE(0x004277d0, CLine_Destroy);          // CLine::~CLine (ours)

constexpr std::uint32_t kColumnBytes = 0x20;
constexpr std::uint32_t kLineBytes = sizeof(ListLine);  // 0x14
static_assert(sizeof(void*) != 4 || sizeof(ListColumn) == kColumnBytes);
static_assert(sizeof(void*) != 4 || kLineBytes == 0x14);

// A new block of `count` elements holding copies of the first `keep` old
// ones; false when operator new fails (the shared part of the bare resize
// and the inlined growth of insertAt).
template <typename T>
bool CopyIntoNewBlock(const watcom::WCBareVectorBase<T>* self, std::uint32_t count, std::int32_t keep, T** block) {
    *block = nullptr;
    if (count == 0) {
        return true;
    }
    *block = static_cast<T*>(msvc6::GameOperatorNew(count * sizeof(T)));
    if (*block == nullptr) {
        return false;
    }
    for (std::int32_t i = 0; i < keep; ++i) {
        T* const to = *block + i;
        if (to != nullptr) {
            to->CopyConstruct(self->data + i);
        }
    }
    return true;
}

template <typename T>
std::int32_t Keep(const watcom::WCBareVectorBase<T>* self, std::uint32_t count) {
    return self->filled < static_cast<std::int32_t>(count) ? self->filled : static_cast<std::int32_t>(count);
}

template <typename T>
std::uint32_t BareResize(watcom::WCBareVectorBase<T>* self, std::uint32_t n) {
    const std::int32_t keep = Keep(self, n);
    T* block = nullptr;
    if (!CopyIntoNewBlock(self, n, keep, &block)) {
        return 0;
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        (self->data + i)->Destroy();
    }
    msvc6::GameOperatorDelete(self->data);
    self->filled = keep;
    self->data = block;
    self->capacity = n;
    return 1;
}

}  // namespace

using IndexCheckFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::int32_t index);
using ResizeFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t n);

// Purpose: The checked index of a vector of strings' operator[] (clamps it,
// makes an empty vector one long).
std::uint32_t __fastcall WCValOrderedVector_String_IndexCheck(VectorBase* self, void*, std::int32_t index) {
    return watcom::CheckedIndex(
        self, index, [&] { return S3RE_CALL(kStringVectorResize, watcom::StringVector_Resize)(self, nullptr, 1); });
}

// Purpose: The checked index of the list view's column vector.
std::uint32_t __fastcall WCValOrderedVector_CColumn_IndexCheck(ColumnVector* self, void*, std::int32_t index) {
    return watcom::CheckedIndex(self->Plain(), index, [&] {
        return S3RE_CALL(kColumnBareResize, WCBareVectorBase_CColumn_resize)(self, nullptr, 1);
    });
}

// Purpose: The checked index of the list view's line vector.
std::uint32_t __fastcall WCValOrderedVector_CLine_IndexCheck(LineVector* self, void*, std::int32_t index) {
    return watcom::CheckedIndex(self->Plain(), index, [&] {
        return S3RE_CALL(kLineBareResize, WCBareVectorBase_CLine_resize)(self, nullptr, 1);
    });
}

// Purpose: Reallocates the list view's column storage to n entries.
std::uint32_t __fastcall WCBareVectorBase_CColumn_resize(ColumnVector* self, void*, std::uint32_t n) {
    return BareResize<ListColumn>(self, n);
}

// Purpose: Reallocates the list view's line storage to n entries.
std::uint32_t __fastcall WCBareVectorBase_CLine_resize(LineVector* self, void*, std::uint32_t n) {
    return BareResize<ListLine>(self, n);
}

// Purpose: Inserts a column into the list view's column vector at a
// position (growing it by its step when full).
std::uint32_t __fastcall WCValOrderedVector_CColumn_insertAt(ColumnVector* self, void*, std::int32_t index,
                                                             ListColumn* value) {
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
        ListColumn* block = nullptr;
        if (!CopyIntoNewBlock(self, capacity, keep, &block)) {
            return 0;
        }
        for (std::int32_t i = 0; i < self->filled; ++i) {
            S3RE_CALL(kColumnDeletingDestroy, msvc6::ScalarDeletingDestructor_429730)(
                self->data + i, nullptr, 0);
        }
        msvc6::GameOperatorDelete(self->data);
        self->data = block;
        self->filled = keep;
        self->capacity = capacity;
        if (self->length > capacity) {
            self->length = capacity;
        }
    }
    const auto at = static_cast<std::uint32_t>(index);
    if (at == self->length) {
        ListColumn* const slot = self->data + at;
        if (slot != nullptr) {
            slot->CopyConstruct(value);
        }
    } else {
        ListColumn* const end = self->data + self->length;
        if (end != nullptr) {
            end->CopyConstruct(end - 1);
        }
        for (std::int32_t k = static_cast<std::int32_t>(self->length) - 2; k >= index; --k) {
            ListColumn* const from = self->data + k;
            (from + 1)->Assign(from);
        }
        (self->data + at)->Assign(value);
    }
    ++self->length;
    ++self->filled;
    return 1;
}

// Purpose: Finds the next element equal to a value from a start position
// on (the vector's own equality slot).
std::uint32_t __fastcall WCOrderedVectorBase_base_find(VectorBase* self, void*, const void* value, std::uint32_t,
                                                       std::int32_t* index) {
    for (std::int32_t i = *index; i < static_cast<std::int32_t>(self->length); ++i) {
        if (self->EqualElements(self->BytesAt(static_cast<std::uint32_t>(i), kLineBytes), value) != 0) {
            *index = i;
            return 1;
        }
    }
    return 0;
}

S3RE_HOOK(0x00428c80, WCValOrderedVector_String_IndexCheck, decltype(&WCValOrderedVector_String_IndexCheck),
          Original_WCValOrderedVector_String_IndexCheck, WCValOrderedVector_String_IndexCheck);
S3RE_HOOK(0x00429180, WCValOrderedVector_CColumn_IndexCheck, decltype(&WCValOrderedVector_CColumn_IndexCheck),
          Original_WCValOrderedVector_CColumn_IndexCheck, WCValOrderedVector_CColumn_IndexCheck);
S3RE_HOOK(0x00429510, WCValOrderedVector_CLine_IndexCheck, decltype(&WCValOrderedVector_CLine_IndexCheck), Original_WCValOrderedVector_CLine_IndexCheck,
          WCValOrderedVector_CLine_IndexCheck);
S3RE_HOOK(0x00429a80, WCBareVectorBase_CColumn_resize, decltype(&WCBareVectorBase_CColumn_resize), Original_WCBareVectorBase_CColumn_resize,
          WCBareVectorBase_CColumn_resize);
S3RE_HOOK(0x00429b50, WCBareVectorBase_CLine_resize, decltype(&WCBareVectorBase_CLine_resize), Original_WCBareVectorBase_CLine_resize,
          WCBareVectorBase_CLine_resize);
using InsertAtFn = decltype(&WCValOrderedVector_CColumn_insertAt);
S3RE_HOOK(0x00429210, WCValOrderedVector_CColumn_insertAt, InsertAtFn, Original_WCValOrderedVector_CColumn_insertAt,
          WCValOrderedVector_CColumn_insertAt);
using BaseFindFn = decltype(&WCOrderedVectorBase_base_find);
S3RE_HOOK(0x004295a0, WCOrderedVectorBase_base_find, BaseFindFn, Original_WCOrderedVectorBase_base_find,
          WCOrderedVectorBase_base_find);

}  // namespace s3re::game

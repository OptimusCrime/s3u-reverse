// Watcom value vector of std::string (WCValVector<String>): resize. Same
// layout as the pointer vector (ptr_vector.h), with 16-byte MSVC 6.0
// strings as entries.
//
// StringVector_Resize (0x0040a580; Dirk\Console.cpp's unit, 23 callers):
//   (n) ret 4. keep = min(filled, n) (signed). n == 0: no new block.
//   Otherwise a block of n * 16 bytes from operator new; if that is null,
//   the library's empty error hook 0x59f200 is called and 0 returned with
//   nothing changed. The first `keep` strings are copy-constructed into the
//   new block (each null-checked, placement new): allocator byte = the low
//   byte of n (the compiler let the empty allocator object share the stack
//   slot of the argument), then assign(old, 0, npos), so the copies share
//   the old buffers. Then every old string (0..filled-1) is destroyed
//   inline (split if shared, erase, release), the old block is freed, and
//   filled = keep, data = the new block, capacity = n. `length` (+0x14) is
//   left alone. EAX = 1.
//
// Destructors of vectors of strings (session 56; thiscall, no arguments):
// vtable = WCBareVectorBase<String> 0x655454; if data: the empty error
// hook 0x59f200, each of the `filled` strings destroyed inline (as
// ~string 0x401b60 does: erase, release the buffer; filled and data re-read
// per element), operator delete(data); vtable = WCExcept 0x655438. EAX =
// operator delete's, or 0 without a block. Four copies of the same code:
//   0x00409d50 WCValOrderedVector<String>  0x0044c980 WCValSortedVector<String>
//   0x0040a280, 0x0044cf50 (WCBareVectorBase<String> bodies, callers' classes not named)
//   and (wip/watcom-r6) 0x005df310 (the same bytes) and 0x00414770 (11
//   callers; its ~string has the buffer split inlined too); 0x004583d0
//   destroys such a vector at +4 of its object.
//
// WCValOrderedVector<String>::insertAt (0x004148a0; 18 callers):
//   (index, const String* value) ret 8. The index is clamped to 0..length.
//   A full vector (length == capacity) grows by its step (+0x18; 0: EAX 0)
//   through StringVector_Resize 0x40a580 (0: EAX 0), then length is clamped
//   to the new capacity. At the end: the new element is copy-constructed
//   from value (allocator byte = the low byte of the clamped index, whose
//   stack slot it shares; _Tidy(false) 0x402170, assign(value, 0, npos)),
//   unless its address is null. Otherwise the last element is
//   copy-constructed into the slot after it (allocator byte = the low byte
//   of that slot's address, which the compiler kept in the same stack slot;
//   skipped if the address is null), elements length-2..index are assigned
//   one up (assign 0x401d60), and value is assigned to `index` (inlined
//   operator=). length and filled grow by one. EAX = 1.
// WCValOrderedVector<String> copy constructor (0x00409c40): (const& from)
//   ret 4: CopyVector (vector_base.h) with vtable 0x655440 and each string
//   copy-constructed: allocator byte = the low byte of its index (the loop
//   counter's stack slot), cleared, assign(from[i], 0, npos) 0x401d60.
// WCBareVectorBase<String>::base_copy (0x0040a380; Dirk\Console.cpp's unit,
//   12 callers): (const& from) ret 4, EAX not meaningful (no caller uses
//   it): copies +4, filled and capacity (not the vtable, the length or the
//   step); a capacity that is not positive gives no block (data 0);
//   otherwise a block of capacity * 16 bytes (operator new; null: filled
//   and capacity 0, the library's empty error hook) and the `filled`
//   strings copy-constructed into it (each null-checked; allocator byte =
//   the low byte of `from`, whose stack slot the empty allocator shares;
//   cleared, then assign(from[i], 0, npos) inlined). Was App_sub_40a380.
// WCValOrderedVector<String>::removeAt (0x00429750): (index) ret 4: no
//   bounds check; elements index+1..length-1 are assigned one down (the
//   inlined operator=, length re-read each time), the last one destroyed
//   (~string 0x401b60), length and filled shrink by one. EAX = the new
//   filled.

#include "msvc6/allocator_byte.h"
#include "watcom/ptr_vector.h"
#include "watcom/skip_list.h"
#include "watcom/skip_list_nodes.h"
#include "watcom/vector_base.h"

#include "game/call.h"
#include "game/vtables.h"

#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/vector_lifetime.h"

#include <cstring>

namespace s3re::watcom {

namespace {

using msvc6::String;

void* GameNew(std::uint32_t size) {
    return msvc6::GameOperatorNew(size);
}

void GameDelete(void* block) {
    msvc6::GameOperatorDelete(block);
}

String* Entries(PtrVector* self) {
    return static_cast<String*>(self->data);
}

}  // namespace

std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void* edx, std::uint32_t n);

S3RE_HOOK(0x0040a580, StringVector_Resize, PtrVectorResizeFn, Original_StringVector_Resize, StringVector_Resize);

// Purpose: Changes the number of strings a string vector has room for,
// keeping the ones that fit (used by the console/menu code for lists of
// texts).
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void* /*edx*/, std::uint32_t n) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    String* block = nullptr;
    if (n != 0) {
        block = static_cast<String*>(GameNew(static_cast<std::uint32_t>(n * sizeof(String))));
        if (block == nullptr) {
            return 0;  // (the original calls the empty error hook 0x59f200 here)
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            String* const to = block + i;
            if (to != nullptr) {
                to->allocator = static_cast<std::uint8_t>(n);
                msvc6::detail::Clear(to);
                msvc6::String_AssignSubstr(to, nullptr, &Entries(self)[i], 0, 0xFFFFFFFFu);
            }
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        msvc6::String_Destroy(&Entries(self)[i], nullptr);
    }
    GameDelete(self->Words());
    self->filled = keep;
    self->data = block;
    self->capacity = n;
    return 1;
}

using StringVectorDestructorFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx);

// Purpose: Destructors of the console's and menus' vectors of strings:
// destroy each string, then free the block.
std::uint32_t __fastcall StringVectorDestructor_409d50(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<String>>(self);
}
std::uint32_t __fastcall StringVectorDestructor_44c980(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<String>>(self);
}
std::uint32_t __fastcall StringVectorDestructor_40a280(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<String>>(self);
}
std::uint32_t __fastcall StringVectorDestructor_44cf50(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<String>>(self);
}
std::uint32_t __fastcall StringVectorDestructor_5df310(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<String>>(self);
}
std::uint32_t __fastcall StringVectorDestructor_414770(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<String>>(self);
}
// (0x4583d0 destroys the vector at +4 of its object: an object's member
// destructor that is only this.)
std::uint32_t __fastcall StringVectorDestructor_4583d0(s3re::watcom::KeyValue<s3re::watcom::VectorBase>* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<String>>(&self->value);
}
// (0x459550 is the same for the menus' dictionary pairs <key, vector of
// strings>: the pair's destructor, the value at +4.)
std::uint32_t __fastcall StringVectorDestructor_459550(s3re::watcom::KeyValue<s3re::watcom::VectorBase>* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<String>>(&self->value);
}

namespace {

constexpr std::uintptr_t kStringVectorResize = 0x0040a580;  // StringVector_Resize (ours)

// The copy constructor as the vector code inlines it.
void CopyConstruct(String* to, std::uint8_t allocator, const String* from) {
    to->allocator = allocator;
    msvc6::String_Tidy(to, nullptr, 0);
    msvc6::String_AssignSubstr(to, nullptr, from, 0, 0xFFFFFFFFu);  // (a literal npos here)
}

}  // namespace

// Purpose: Inserts a copy of a string into a string vector at a position
// (the console's history, the menus' text lists), growing it when full.
std::uint32_t __fastcall StringVector_InsertAt(PtrVector* self, void* /*edx*/, std::int32_t index, const String* value) {
    if (index > static_cast<std::int32_t>(self->length)) {
        index = static_cast<std::int32_t>(self->length);
    } else if (index < 0) {
        index = 0;
    }
    if (self->length == self->capacity) {
        const std::uint32_t grow = static_cast<VectorBase*>(self)->grow;
        if (grow == 0) {
            return 0;
        }
        const std::uint32_t capacity = self->capacity + grow;
        if (S3RE_CALL(kStringVectorResize, StringVector_Resize)(self, nullptr, capacity) == 0) {
            return 0;
        }
        if (self->length > capacity) {
            self->length = capacity;
        }
    }
    const auto at = static_cast<std::uint32_t>(index);
    String* const entries = Entries(self);
    if (at == self->length) {
        String* const slot = entries + at;
        if (slot != nullptr) {
            CopyConstruct(slot, static_cast<std::uint8_t>(index), value);  // (index's stack slot)
        }
    } else {
        String* const last = entries + self->length;
        if (last != nullptr) {
            // (the allocator byte: the low byte of the slot's own address)
            last->allocator = msvc6::AllocatorByteFrom(last);
            msvc6::detail::Clear(last);
            msvc6::String_AssignSubstr(last, nullptr, last - 1, 0, 0xFFFFFFFFu);
        }
        for (std::int32_t k = static_cast<std::int32_t>(self->length) - 2; k >= index; --k) {
            msvc6::String_AssignSubstr(&Entries(self)[k + 1], nullptr, &Entries(self)[k], 0, msvc6::detail::Npos());
        }
        msvc6::String_AssignSubstr(&Entries(self)[at], nullptr, value, 0, msvc6::detail::Npos());
    }
    ++self->length;
    ++self->filled;
    return 1;
}

// Purpose: Removes the string at a position from a string vector (the
// later ones move down).
std::uint32_t __fastcall StringVector_RemoveAt(PtrVector* self, void* /*edx*/, std::int32_t index) {
    for (std::int32_t i = index; i < static_cast<std::int32_t>(self->length - 1); ++i) {
        msvc6::String_AssignSubstr(&Entries(self)[i], nullptr, &Entries(self)[i + 1], 0, msvc6::detail::Npos());
    }
    (&Entries(self)[self->length - 1])->Destroy();
    --self->length;
    return static_cast<std::uint32_t>(--self->filled);
}

// Purpose: Copy constructor of a vector of strings (the console's command
// list, the lobby's chat lines).
namespace {
VectorBase* CopyStrings(VectorBase* self, const VectorBase* from) {
    CopyConstructVectorOf<WCValOrderedVector<String>>(self, from);
    for (std::int32_t i = 0; self->data != nullptr && i < self->filled; ++i) {
        Entries(self)[i].allocator = static_cast<std::uint8_t>(i);  // (the loop counter's slot)
    }
    return self;
}
}  // namespace

VectorBase* __fastcall StringVector_CopyConstruct(VectorBase* self, void* /*edx*/, const VectorBase* from) {
    return CopyStrings(self, from);
}

// Purpose: Copies the contents of a vector of strings into another one's
// base (the derived classes' copy constructors and assignments call it).
void __fastcall StringVector_BaseCopy(VectorBase* self, void* /*edx*/, const s3re::watcom::VectorBase* from) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = 0;
        return;
    }
    self->data = msvc6::GameOperatorNew(self->capacity * sizeof(String));
    if (self->data == 0) {
        self->filled = 0;
        self->capacity = 0;  // (then the library's empty error hook 0x59f200)
        return;
    }
    const auto allocator = msvc6::AllocatorByteFrom(from);
    for (std::int32_t i = 0; i < self->filled; ++i) {
        String* const to = static_cast<String*>(self->data) + i;
        if (to == nullptr) {
            continue;
        }
        to->allocator = allocator;
        msvc6::detail::Clear(to);
        msvc6::String_AssignSubstr(to, nullptr,
                                   static_cast<const String*>(from->data) + i,
                                   0, msvc6::detail::Npos());
    }
}

using StringVectorBaseCopyFn = decltype(&StringVector_BaseCopy);
S3RE_HOOK(0x0040a380, StringVector_BaseCopy, StringVectorBaseCopyFn, Original_StringVector_BaseCopy,
          StringVector_BaseCopy);

// Purpose: Constructor of the menus' dictionary pairs of a key and a vector
// of strings (copies both; the vector as the copy constructor above, whose
// loop counter again gives each string's allocator byte).
KeyedStringVector* __fastcall KeyedStringVector_Construct(KeyedStringVector* self, void* /*edx*/,
                                                          const std::uint32_t* key, const VectorBase* value) {
    self->key = *key;
    CopyStrings(&self->value, value);
    return self;
}

using KeyedCopyFn = decltype(&KeyedStringVector_Construct);
S3RE_HOOK(0x004582b0, KeyedStringVector_Construct, KeyedCopyFn, Original_KeyedStringVector_Construct,
          KeyedStringVector_Construct);
using StringVectorCopyFn = decltype(&StringVector_CopyConstruct);
S3RE_HOOK(0x00409c40, StringVector_CopyConstruct, StringVectorCopyFn, Original_StringVector_CopyConstruct,
          StringVector_CopyConstruct);
using StringInsertAtFn = decltype(&StringVector_InsertAt);
S3RE_HOOK(0x004148a0, StringVector_InsertAt, StringInsertAtFn, Original_StringVector_InsertAt,
          StringVector_InsertAt);
using StringRemoveAtFn = decltype(&StringVector_RemoveAt);
S3RE_HOOK(0x00429750, StringVector_RemoveAt, StringRemoveAtFn, Original_StringVector_RemoveAt,
          StringVector_RemoveAt);

S3RE_HOOK(0x00409d50, StringVectorDestructor_409d50, decltype(&StringVectorDestructor_409d50),
          Original_StringVectorDestructor_409d50, StringVectorDestructor_409d50);
S3RE_HOOK(0x0044c980, StringVectorDestructor_44c980, decltype(&StringVectorDestructor_44c980),
          Original_StringVectorDestructor_44c980, StringVectorDestructor_44c980);
S3RE_HOOK(0x0040a280, StringVectorDestructor_40a280, decltype(&StringVectorDestructor_40a280),
          Original_StringVectorDestructor_40a280, StringVectorDestructor_40a280);
S3RE_HOOK(0x0044cf50, StringVectorDestructor_44cf50, decltype(&StringVectorDestructor_44cf50),
          Original_StringVectorDestructor_44cf50, StringVectorDestructor_44cf50);
S3RE_HOOK(0x005df310, StringVectorDestructor_5df310, decltype(&StringVectorDestructor_5df310),
          Original_StringVectorDestructor_5df310, StringVectorDestructor_5df310);
S3RE_HOOK(0x00414770, StringVectorDestructor_414770, decltype(&StringVectorDestructor_414770),
          Original_StringVectorDestructor_414770, StringVectorDestructor_414770);
S3RE_HOOK(0x004583d0, StringVectorDestructor_4583d0, decltype(&StringVectorDestructor_4583d0),
          Original_StringVectorDestructor_4583d0, StringVectorDestructor_4583d0);
S3RE_HOOK(0x00459550, StringVectorDestructor_459550, decltype(&StringVectorDestructor_459550),
          Original_StringVectorDestructor_459550, StringVectorDestructor_459550);

}  // namespace s3re::watcom

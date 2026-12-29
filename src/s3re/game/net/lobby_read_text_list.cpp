// Lobby::CLMGeneric::ReadTextList (0x00602e40, Dirk\protocol.cpp; was
// Lobby_sub_602e40; r18-part7): (hidden result WCValOrderedVector<String>*,
// int* cursor) ret 8, on a CLMGeneric message.
//
// A local WCValOrderedVector<String>: WCBareVectorBase<String>(10) 0x428c10,
// length (+0x14) = 0, grow (+0x18) = 5, vtable 0x655440. n = ReadDword
// (cursor) 0x602e20; n > 0 times: ReadString(temp, cursor) 0x602af0,
// appended (insertAt(length, &text) 0x4148a0), the temporary destroyed
// (erase(0, npos) and _Tidy(true) inlined). The result:
// WCBareVectorBase<String>(0) 0x428c10, length = grow = 0, vtable 0x655440,
// base copy 0x40a380 from the local vector, grow = its grow, length = its
// length when the result has a block, else 0. The local vector destroyed
// inline: vtable 0x655454 (WCBareVectorBase<String>); with a block: NoOp
// 0x59f200, each of its `filled` strings destroyed with the deleting
// destructor 0x44e300 (0), the block freed (operator delete). EAX = result.
// The base copy gives each copied string the low byte of `from` (the local
// vector's address) as allocator byte; the original's local vector lies at
// 0x28 below its return address slot, so ours sets that byte afterwards
// (as lobby_message_readers.cpp does).
// When a read throws (a malformed message: CheckFailed), the original's
// unwinding destroys the temporary once read (~string 0x401b60), a result
// whose construction had begun (0x40a280) and the local vector (0x409d50);
// ours does the same in a __finally block (compared by the test).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/vtables.h"
#include "msvc6/allocator_byte.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "system/compiler.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
::s3re::watcom::VectorBase* __fastcall BareVectorConstructor_428c10(
    ::s3re::watcom::VectorBase* self, void*, std::uint32_t capacity);  // watcom/vectors_values.cpp
std::uint32_t __fastcall StringVector_InsertAt(::s3re::watcom::PtrVector* self, void*, std::int32_t index,
                                               const ::s3re::msvc6::String* value);  // watcom/string_vector.cpp
void __fastcall StringVector_BaseCopy(::s3re::watcom::VectorBase* self, void*,
                                      const s3re::watcom::VectorBase* from);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_40a280(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_409d50(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
}  // namespace s3re::watcom
namespace s3re::game {
void NoOp();  // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
s3re::msvc6::String* __fastcall ScalarDeletingDestructor_44e300(s3re::msvc6::String* self, void*,
                                                          std::uint32_t flags);  // msvc6/deleting_destructors.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kStringVectorCopy = 0x0040a380;      // its base copy
constexpr std::uintptr_t kStringVectorInsertAt = 0x004148a0;  // WCValOrderedVector<String>::insertAt
constexpr std::uintptr_t kListUnwind = 0x00409d50;            // the local vector's destructor (unwinding)
constexpr std::uintptr_t kResultUnwind = 0x0040a280;          // the result's (unwinding)

constexpr std::uint32_t kListCapacity = 10;
constexpr std::uint32_t kListGrow = 5;
constexpr std::uintptr_t kListBelowReturnSlot = 0x28;  // the original's local vector: return slot - 0x28

}  // namespace

using ReadTextListFn = VectorBase*(__fastcall*)(framework::CLMGeneric* self, void* edx, VectorBase* result, std::int32_t* cursor);

// Purpose: Reads a counted list of texts out of a lobby message at the
// cursor (a dword count, then the texts).
VectorBase* __fastcall Lobby_CLMGeneric_ReadTextList(framework::CLMGeneric* self, void* /*edx*/, VectorBase* result,
                                                     std::int32_t* cursor) {
    VectorBase list;
    String temp;
    bool tempLive = false;
    bool resultBegun = false;
    bool done = false;
    watcom::ConstructVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&list, kListCapacity, kListGrow);
    S3RE_TRY {
        const auto count = static_cast<std::int32_t>(self->ReadDword(cursor));
        for (std::int32_t i = count; i > 0; --i) {
            const msvc6::String* const read = self->ReadString(&temp, cursor);
            tempLive = true;
            S3RE_CALL(kStringVectorInsertAt, watcom::StringVector_InsertAt)(
                &list, nullptr, list.length,
                read);
            tempLive = false;
            msvc6::detail::Erase(&temp, 0, msvc6::detail::Npos());
            msvc6::String_Tidy(&temp, nullptr, 1);
        }
        resultBegun = true;
        watcom::ConstructVectorOf<watcom::WCValOrderedVector<msvc6::String>>(result, 0, 0);
        S3RE_CALL(kStringVectorCopy, watcom::StringVector_BaseCopy)(
            result, nullptr,
            &list);
        result->grow = list.grow;
        result->length = result->data != 0 ? list.length : 0;
        const auto allocator = msvc6::AllocatorByteFrom(static_cast<const char*>(S3RE_RETURN_ADDRESS_SLOT()) -
                                                         kListBelowReturnSlot);
        for (std::int32_t i = 0; result->data != 0 && i < result->filled; ++i) {
            (*watcom::VectorOf<watcom::WCValOrderedVector<msvc6::String>>(result))[i].allocator = allocator;
        }
        done = true;
    } S3RE_FINALLY {
        if (done) {
            watcom::DestroyVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&list);
        } else {
            // The original's unwinding (FuncInfo 0x68ca28).
            if (tempLive) {
                msvc6::String_Destroy(&temp, nullptr);
            }
            if (resultBegun) {
                S3RE_CALL(kResultUnwind, watcom::StringVectorDestructor_40a280)(
                    result, nullptr);
            }
            S3RE_CALL(kListUnwind, watcom::StringVectorDestructor_409d50)(
                &list, nullptr);
        }
    } S3RE_END;
    return result;
}

S3RE_HOOK(0x00602e40, Lobby_CLMGeneric_ReadTextList, decltype(&Lobby_CLMGeneric_ReadTextList), Original_Lobby_CLMGeneric_ReadTextList,
          Lobby_CLMGeneric_ReadTextList);

}  // namespace s3re::game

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
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <intrin.h>
#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
::s3re::watcom::VectorBase* __fastcall BareVectorConstructor_428c10(
    ::s3re::watcom::VectorBase* self, void*, std::uint32_t capacity);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall StringVector_InsertAt(::s3re::watcom::PtrVector* self, void*, std::int32_t index,
                                               const ::s3re::msvc6::String* value);  // watcom/string_vector.cpp
void __fastcall StringVector_BaseCopy(::s3re::watcom::VectorBase* self, void*,
                                      const ::s3re::watcom::VectorBase* from);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_40a280(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_409d50(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
}  // namespace s3re::watcom
namespace s3re::game {
void NoOp();  // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_ReadDword(void* self, void*,
                                                    std::int32_t* offset);  // game/net/protocol_messages.cpp
::s3re::msvc6::String* __fastcall Lobby_CLMGeneric_ReadString(
    void* self, void*, ::s3re::msvc6::String* result, std::int32_t* offset);  // game/net/protocol_messages.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
std::uintptr_t __fastcall ScalarDeletingDestructor_44e300(std::uintptr_t self, void*,
                                                          std::uint32_t flags);  // msvc6/deleting_destructors.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kReadDword = 0x00602e20;             // Lobby::CLMGeneric::ReadDword(&cursor)
constexpr std::uintptr_t kReadString = 0x00602af0;            // Lobby::CLMGeneric::ReadString(result, &cursor)
constexpr std::uintptr_t kBareStringVector = 0x00428c10;      // WCBareVectorBase<String>(capacity)
constexpr std::uintptr_t kStringVectorCopy = 0x0040a380;      // its base copy
constexpr std::uintptr_t kStringVectorInsertAt = 0x004148a0;  // WCValOrderedVector<String>::insertAt
constexpr std::uintptr_t kListUnwind = 0x00409d50;            // the local vector's destructor (unwinding)
constexpr std::uintptr_t kResultUnwind = 0x0040a280;          // the result's (unwinding)
constexpr std::uintptr_t kNoOp = 0x0059f200;                  // the inlined destructor's empty call
constexpr std::uintptr_t kStringDeletingDestructor = 0x0044e300;  // String's (flags)

constexpr std::uint32_t kListCapacity = 10;
constexpr std::uint32_t kListGrow = 5;
constexpr std::uintptr_t kListBelowReturnSlot = 0x28;  // the original's local vector: return slot - 0x28

using Fn0 = std::uint32_t(__fastcall*)(void* self, void* edx);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

// WCBareVectorBase<String>(capacity), length and grow, the vtable.
void ConstructList(VectorBase* v, std::uint32_t capacity, std::uint32_t grow) {
    S3RE_CALL(kBareStringVector, watcom::BareVectorConstructor_428c10)(reinterpret_cast<watcom::VectorBase*>(v),
                                                                       nullptr, capacity);
    v->length = 0;
    v->grow = grow;
    v->vtable = vtables::kWCValOrderedVector_String;
}

// The local vector's inlined destructor.
void DestroyListInline(VectorBase* v) {
    v->vtable = vtables::kWCBareVectorBase_String;
    if (v->data == 0) {
        return;
    }
    S3RE_CALL_AS(kNoOp, NoOp, Fn0)(v, nullptr);
    for (std::int32_t i = 0; i < v->filled; ++i) {
        S3RE_CALL(kStringDeletingDestructor, msvc6::ScalarDeletingDestructor_44e300)(
            static_cast<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(reinterpret_cast<void*>(
                static_cast<std::uintptr_t>(v->data + static_cast<std::uint32_t>(i) * 16)))),
            nullptr, 0);
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(v->data)));
}

}  // namespace

using ReadTextListFn = VectorBase*(__fastcall*)(void* self, void* edx, VectorBase* result, std::uint32_t* cursor);

// Purpose: Reads a counted list of texts out of a lobby message at the
// cursor (a dword count, then the texts).
VectorBase* __fastcall Lobby_CLMGeneric_ReadTextList(void* self, void* /*edx*/, VectorBase* result,
                                                     std::uint32_t* cursor) {
    VectorBase list;
    String temp;
    bool tempLive = false;
    bool resultBegun = false;
    bool done = false;
    ConstructList(&list, kListCapacity, kListGrow);
    __try {
        const auto count = static_cast<std::int32_t>(S3RE_CALL(kReadDword, Lobby_CLMGeneric_ReadDword)(
            self, nullptr, reinterpret_cast<std::int32_t*>(cursor)));
        for (std::int32_t i = count; i > 0; --i) {
            const std::uint32_t read = Word(S3RE_CALL(kReadString, Lobby_CLMGeneric_ReadString)(
                self, nullptr, reinterpret_cast<msvc6::String*>(&temp), reinterpret_cast<std::int32_t*>(cursor)));
            tempLive = true;
            S3RE_CALL(kStringVectorInsertAt, watcom::StringVector_InsertAt)(
                reinterpret_cast<watcom::PtrVector*>(&list), nullptr, list.length,
                reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(read)));
            tempLive = false;
            msvc6::detail::Erase(&temp, 0, msvc6::detail::Npos());
            msvc6::String_Tidy(&temp, nullptr, 1);
        }
        resultBegun = true;
        ConstructList(result, 0, 0);
        S3RE_CALL(kStringVectorCopy, watcom::StringVector_BaseCopy)(
            reinterpret_cast<watcom::VectorBase*>(result), nullptr,
            reinterpret_cast<const watcom::VectorBase*>(&list));
        result->grow = list.grow;
        result->length = result->data != 0 ? list.length : 0;
        const auto allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress()) -
                                                         kListBelowReturnSlot);
        for (std::int32_t i = 0; result->data != 0 && i < result->filled; ++i) {
            reinterpret_cast<String*>(static_cast<std::uintptr_t>(result->data + static_cast<std::uint32_t>(i) * 16))
                ->allocator = allocator;
        }
        done = true;
    } __finally {
        if (done) {
            DestroyListInline(&list);
        } else {
            // The original's unwinding (FuncInfo 0x68ca28).
            if (tempLive) {
                msvc6::String_Destroy(&temp, nullptr);
            }
            if (resultBegun) {
                S3RE_CALL(kResultUnwind, watcom::StringVectorDestructor_40a280)(
                    reinterpret_cast<watcom::VectorBase*>(result), nullptr);
            }
            S3RE_CALL(kListUnwind, watcom::StringVectorDestructor_409d50)(
                reinterpret_cast<watcom::VectorBase*>(&list), nullptr);
        }
    }
    return result;
}

S3RE_HOOK(0x00602e40, Lobby_CLMGeneric_ReadTextList, ReadTextListFn, Original_Lobby_CLMGeneric_ReadTextList,
          Lobby_CLMGeneric_ReadTextList);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h heap): a CLMGeneric message at scene 0x100 whose block
// (+4: CMemoryBlock) holds a buffer at 0x400: the header, 0..5 skipped
// bytes, a dword n (-1..5) at the cursor, then n zero-terminated texts of
// 0..9 random non-zero bytes. Both run on the same
// message; compared: EAX (relative), the cursor, the scene and heap (the
// result at 0x200) and the heap log. Malformed messages (whose reads throw)
// are not generated.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kMessage = 0x100;
constexpr std::size_t kResult = 0x200;
constexpr std::size_t kCursor = 0x300;
constexpr std::size_t kBuffer = 0x400;

void Compare(test::Context& ctx, ReadTextListFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        std::memset(initial.data(), 0, initial.size());
        rng.Fill(initial.data() + kResult, 0x1c);
        // The message: a header (id, 0, the size word), a few skipped
        // bytes, the count and the texts.
        std::vector<std::uint8_t> bytes = {static_cast<std::uint8_t>(rng.Next32()), 0, 0, 0};
        const std::uint32_t skipped = rng.Below(6);
        for (std::uint32_t k = 0; k < skipped; ++k) {
            bytes.push_back(static_cast<std::uint8_t>(rng.Next32()));
        }
        const std::uint32_t start = 4 + skipped;
        const std::int32_t count = rng.Chance(1, 8) ? -1 : static_cast<std::int32_t>(rng.Below(6));
        for (int k = 0; k < 4; ++k) {
            bytes.push_back(static_cast<std::uint8_t>(static_cast<std::uint32_t>(count) >> (8 * k)));
        }
        for (std::int32_t i = 0; i < count; ++i) {
            const std::uint32_t length = rng.Below(10);
            for (std::uint32_t k = 0; k < length; ++k) {
                bytes.push_back(static_cast<std::uint8_t>(1 + rng.Below(255)));
            }
            bytes.push_back(0);
        }
        bytes[2] = static_cast<std::uint8_t>(bytes.size());
        bytes[3] = static_cast<std::uint8_t>(bytes.size() >> 8);
        std::memcpy(initial.data() + kBuffer, bytes.data(), bytes.size());
        auto run = [&](ReadTextListFn f) {
            test::scene::RunOptions options;
            return test::scene::Run(initial.data(), options, [&] {
                // CLMGeneric: +4 the CMemoryBlock {vtable, data, reserved, used}.
                test::scene::Put32(kMessage + 8, test::scene::SceneAt(kBuffer));
                test::scene::Put32(kMessage + 0xc, static_cast<std::uint32_t>(bytes.size()));
                test::scene::Put32(kMessage + 0x10, static_cast<std::uint32_t>(bytes.size()));
                test::scene::Put32(kCursor, start);
                return Word(f(test::scene::ScenePtr(kMessage), nullptr,
                              reinterpret_cast<VectorBase*>(test::scene::ScenePtr(kResult)),
                              reinterpret_cast<std::uint32_t*>(test::scene::ScenePtr(kCursor)))) -
                       test::scene::SceneAt(0);
            });
        };
        const test::scene::Result a = run(Original_Lobby_CLMGeneric_ReadTextList);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, "ReadTextList", n)) {
            return;
        }
    }
}

// Wrong: the result's length ignores whether it got a block.
VectorBase* __fastcall WrongReadTextList(void* self, void* edx, VectorBase* result, std::uint32_t* cursor) {
    Lobby_CLMGeneric_ReadTextList(self, edx, result, cursor);
    result->grow = 0;
    return result;
}

}  // namespace

S3RE_TEST(LobbyReadTextList_MatchOriginal) {
    Compare(ctx, &Lobby_CLMGeneric_ReadTextList, 2000);
}

S3RE_TEST(LobbyReadTextList_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongReadTextList, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

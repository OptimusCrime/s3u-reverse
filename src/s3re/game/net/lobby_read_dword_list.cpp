// Lobby::CLMGeneric::ReadDwordList (0x00603580, Dirk\protocol.cpp; was
// Lobby_sub_603580; r18-part7): (hidden result WCValSortedVector<unsigned
// int>*) ret 4, on a CLMGeneric message whose payload is a list of dwords.
//
// A local WCValSortedVector<unsigned int>: WCVectorBase<unsigned int>(10, 5)
// 0x44ce10, vtable 0x6571b8, +4 = 0x6a. The check "(GetSize () - sizeof
// (MsgHeader)) % sizeof (unsigned int) == 0" (line 693: GetSize 0x6021b0 & 3;
// a failure throws through ThrowDataError). GetSize once more (unused), then
// for pos = 4 while pos < GetSize(), pos += 4: v = *CheckedAt(GetData(),
// pos) (0x602580, 0x600f10); index = 0, and when the vector's length is not
// 0 its slot 3 (+0xc; (&v, 3, &index): the sorted insert position); insertAt
// (index, &v) 0x428d10. The result: WCVectorBase<unsigned int>(0, 0)
// 0x44ce10, vtable 0x6571b8, assigned from the local (0x463ab0). The local
// destroyed: vtable 0x657170, ~WCBareVectorBase<unsigned int> 0x458590.
// EAX = result.
// When something throws, the original's unwinding (FuncInfo 0x68cb80)
// destroys a result whose construction had begun (0x5de2d0) and the local
// (0x457a10); ours does the same in a __finally block. The failed check's
// two strings leak in ours (as in the other protocol checks,
// known-differences.md); the test does not generate that case.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_CLMGeneric_GetSize(void* self, void*);  // game/net/protocol_messages.cpp
::s3re::game::framework::CMemoryBlock* __fastcall Lobby_CLMGeneric_GetData(
    void* self, void*);  // game/net/protocol_messages.cpp
std::uint8_t* __fastcall Lobby_MemoryBlock_CheckedAt(void* self, void*,
                                                     std::uint32_t index);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall WCUIntVector_Destroy(void* self, void*);           // game/framework/framework_small.cpp
}  // namespace s3re::game
namespace s3re::watcom {
::s3re::watcom::VectorBase* __fastcall VectorConstructor_44ce10(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            std::uint32_t value);  // watcom/vector_insert.cpp
std::uint32_t __fastcall DwordVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                            const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t __fastcall VectorDestructor_5de2d0(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_457a10(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kGetSize = 0x006021b0;          // CLMGeneric::GetSize
constexpr std::uintptr_t kGetData = 0x00602580;          // CLMGeneric::GetData
constexpr std::uintptr_t kCheckedAt = 0x00600f10;        // CMemoryBlock::CheckedAt(index)
constexpr std::uintptr_t kUIntVectorConstruct = 0x0044ce10;  // WCVectorBase<unsigned int>(capacity, grow)
constexpr std::uintptr_t kUIntVectorInsertAt = 0x00428d10;   // insertAt(index, &value)
constexpr std::uintptr_t kUIntVectorAssign = 0x00463ab0;     // operator= (DwordVector_Assign)
constexpr std::uintptr_t kUIntVectorDestroy = 0x00458590;    // ~WCBareVectorBase<unsigned int>
constexpr std::uintptr_t kResultUnwind = 0x005de2d0;         // the result's destructor (unwinding)
constexpr std::uintptr_t kListUnwind = 0x00457a10;           // the local's destructor (unwinding)

constexpr std::uint32_t kListCapacity = 10;
constexpr std::uint32_t kListGrow = 5;
constexpr std::uint32_t kSortedTag = 0x6a;  // the local's +4
constexpr std::uint32_t kHeaderBytes = 4;   // sizeof (MsgHeader)
constexpr std::int32_t kLineSizeIsDwords = 693;
constexpr std::uint32_t kSlotFindInsert = 3;  // +0xc: (const T*, mode, int* index)
constexpr std::uint32_t kFindMode = 3;

using Fn3 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::uint32_t GetSize(void* message) {
    return S3RE_CALL(kGetSize, Lobby_CLMGeneric_GetSize)(message, nullptr);
}

}  // namespace

using ReadDwordListFn = VectorBase*(__fastcall*)(void* self, void* edx, VectorBase* result);

// Purpose: Reads a lobby message whose payload is a list of dwords (ids,
// probably) into a sorted vector.
VectorBase* __fastcall Lobby_CLMGeneric_ReadDwordList(void* self, void* /*edx*/, VectorBase* result) {
    VectorBase list;
    bool resultBegun = false;
    bool done = false;
    S3RE_CALL(kUIntVectorConstruct, watcom::VectorConstructor_44ce10)(reinterpret_cast<watcom::VectorBase*>(&list),
                                                                      nullptr, kListCapacity, kListGrow);
    list.vtable = vtables::kWCValSortedVector_uint;
    list.unk04 = kSortedTag;
    __try {
        if ((GetSize(self) & 3) != 0) {
            protocol::CheckFailed(texts::kSizeIsDwords, kLineSizeIsDwords);
        }
        GetSize(self);
        for (std::uint32_t pos = kHeaderBytes; static_cast<std::int32_t>(pos) < static_cast<std::int32_t>(GetSize(self));
             pos += 4) {
            void* const data = reinterpret_cast<void*>(
                static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetData, Lobby_CLMGeneric_GetData)(self, nullptr))));
            std::uint32_t value = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(
                Word(S3RE_CALL(kCheckedAt, Lobby_MemoryBlock_CheckedAt)(data, nullptr, pos))));
            std::uint32_t index = 0;
            if (list.length != 0) {
                const auto* vtable = reinterpret_cast<const Fn3*>(static_cast<std::uintptr_t>(list.vtable));
                vtable[kSlotFindInsert](&list, nullptr, Word(&value), kFindMode, Word(&index));
            }
            S3RE_CALL(kUIntVectorInsertAt, watcom::WordVectorInsertAt)(
                reinterpret_cast<watcom::VectorBase*>(&list), nullptr, index, Word(&value));
        }
        resultBegun = true;
        S3RE_CALL(kUIntVectorConstruct, watcom::VectorConstructor_44ce10)(
            reinterpret_cast<watcom::VectorBase*>(result), nullptr, 0, 0);
        result->vtable = vtables::kWCValSortedVector_uint;
        S3RE_CALL(kUIntVectorAssign, watcom::DwordVector_Assign)(
            reinterpret_cast<watcom::VectorBase*>(result), nullptr,
            reinterpret_cast<const watcom::VectorBase*>(&list));
        done = true;
    } __finally {
        if (done) {
            list.vtable = vtables::kWCVectorBase_uint;
            S3RE_CALL(kUIntVectorDestroy, WCUIntVector_Destroy)(&list, nullptr);
        } else {
            if (resultBegun) {
                S3RE_CALL(kResultUnwind, watcom::VectorDestructor_5de2d0)(
                    reinterpret_cast<watcom::VectorBase*>(result), nullptr);
            }
            S3RE_CALL(kListUnwind, watcom::VectorDestructor_457a10)(reinterpret_cast<watcom::VectorBase*>(&list),
                                                                    nullptr);
        }
    }
    return result;
}

S3RE_HOOK(0x00603580, Lobby_CLMGeneric_ReadDwordList, ReadDwordListFn, Original_Lobby_CLMGeneric_ReadDwordList,
          Lobby_CLMGeneric_ReadDwordList);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h heap): a CLMGeneric message at scene 0x100 whose block
// (+4: CMemoryBlock {vtable, data, reserved, used}) holds a buffer at 0x400:
// the header (id, 0, the size word) and 0..12 dwords (often small and
// repeated, so the sorted insert sees equal values); sometimes the block is
// shorter than the header's size (CheckedAt throws). Compared: EAX
// (relative), the scene and heap (the result at 0x200), the heap log and a
// thrown exception.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kMessage = 0x100;
constexpr std::size_t kResult = 0x200;
constexpr std::size_t kBuffer = 0x400;

void Compare(test::Context& ctx, ReadDwordListFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        std::memset(initial.data(), 0, initial.size());
        rng.Fill(initial.data() + kResult, 0x1c);
        std::vector<std::uint8_t> bytes = {static_cast<std::uint8_t>(rng.Next32()), 0, 0, 0};
        const std::uint32_t count = rng.Below(13);
        for (std::uint32_t i = 0; i < count; ++i) {
            const std::uint32_t v = rng.Chance(1, 2) ? rng.Below(5) : rng.Next32();
            for (int k = 0; k < 4; ++k) {
                bytes.push_back(static_cast<std::uint8_t>(v >> (8 * k)));
            }
        }
        bytes[2] = static_cast<std::uint8_t>(bytes.size());
        bytes[3] = static_cast<std::uint8_t>(bytes.size() >> 8);
        std::uint32_t used = static_cast<std::uint32_t>(bytes.size());
        if (count > 0 && rng.Chance(1, 8)) {
            used -= 1 + rng.Below(4);  // the last dword runs past the block
        }
        std::memcpy(initial.data() + kBuffer, bytes.data(), bytes.size());
        auto run = [&](ReadDwordListFn f) {
            test::scene::RunOptions options;
            return test::scene::Run(initial.data(), options, [&] {
                test::scene::Put32(kMessage + 8, test::scene::SceneAt(kBuffer));
                test::scene::Put32(kMessage + 0xc, used);
                test::scene::Put32(kMessage + 0x10, used);
                return Word(f(test::scene::ScenePtr(kMessage), nullptr,
                              reinterpret_cast<VectorBase*>(test::scene::ScenePtr(kResult)))) -
                       test::scene::SceneAt(0);
            });
        };
        const test::scene::Result a = run(Original_Lobby_CLMGeneric_ReadDwordList);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, a.caught.threw ? 0 : 0xffffffffu, "ReadDwordList", n)) {
            return;
        }
    }
}

// Wrong: the result's +4 differs.
VectorBase* __fastcall WrongReadDwordList(void* self, void* edx, VectorBase* result) {
    Lobby_CLMGeneric_ReadDwordList(self, edx, result);
    result->unk04 ^= 1;
    return result;
}

}  // namespace

S3RE_TEST(LobbyReadDwordList_MatchOriginal) {
    Compare(ctx, &Lobby_CLMGeneric_ReadDwordList, 2000);
}

S3RE_TEST(LobbyReadDwordList_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongReadDwordList, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

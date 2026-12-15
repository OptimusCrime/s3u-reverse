// Lobby::CLMIdList::GetIds (0x005e9b70, Dirk\Lobby.cpp; was Lobby_sub_5e9b70;
// r18-part7; our name): (hidden result WCValSortedVector<unsigned int>*)
// ret 4, on a lobby server message holding a counted list of dwords.
//
// A local WCValSortedVector<unsigned int> (0x44ce10(10, 5), vtable
// 0x6571b8). Checks (Lobby.cpp; ThrowDataError 0x5ffcc0 with the two strings
// of a failed check, each built as string(string(text)) through two
// temporaries; the original's unwinding destroys the expression, the file
// (~string 0x401b60) and the local vector (0x457a10)):
//   GetSize () >= 12 (line 1337, text 0x7a280c);
//   n = the dword at CheckedAt(GetData(), 8);
//   GetSize () == n * 4 + 12 (line 1340, text 0x7a27a0).
// For n > 0 (signed) dwords from offset 12: the sorted insert 0x5f3fc0
// (&value). The result: copy constructed from the local (0x5f3cc0); the
// local destroyed (vtable 0x6571b8, 0x5de2d0). EAX = result.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
::s3re::game::framework::CMemoryBlock* __fastcall Lobby_CLMGeneric_GetData(
    void* self, void*);  // game/net/protocol_messages.cpp
std::uint8_t* __fastcall Lobby_MemoryBlock_CheckedAt(void* self, void*,
                                                     std::uint32_t index);  // game/net/protocol_messages.cpp
void __fastcall Lobby_ThrowDataError(const ::s3re::msvc6::String* text, const ::s3re::msvc6::String* file,
                                     std::int32_t line);               // game/framework/win32_exceptions.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_GetSize(void* self, void*);  // game/net/protocol_messages.cpp
}  // namespace s3re::game
namespace s3re::watcom {
::s3re::watcom::VectorBase* __fastcall VectorConstructor_44ce10(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall DwordSortedVectorInsert(::s3re::watcom::VectorBase* self, void*,
                                                 const std::uint32_t* value);  // watcom/vector_insert.cpp
::s3re::watcom::VectorBase* __fastcall VectorCopy_5f3cc0(
    ::s3re::watcom::VectorBase* self, void*, const ::s3re::watcom::VectorBase* from);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_5de2d0(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_457a10(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kGetSize = 0x006021b0;          // CLMGeneric::GetSize
constexpr std::uintptr_t kGetData = 0x00602580;          // CLMGeneric::GetData
constexpr std::uintptr_t kCheckedAt = 0x00600f10;        // CMemoryBlock::CheckedAt(index)
constexpr std::uintptr_t kUIntVectorConstruct = 0x0044ce10;  // WCVectorBase<unsigned int>(capacity, grow)
constexpr std::uintptr_t kSortedInsert = 0x005f3fc0;     // WCValSortedVector<unsigned int>::insert(&v)
constexpr std::uintptr_t kVectorCopy = 0x005f3cc0;       // its copy constructor
constexpr std::uintptr_t kVectorDestroy = 0x005de2d0;    // its destructor
constexpr std::uintptr_t kListUnwind = 0x00457a10;       // the local's destructor (unwinding)
constexpr std::uintptr_t kFromText = 0x00407a50;         // string(const char*, allocator)
constexpr std::uintptr_t kFromSubstr = 0x004078a0;       // string(x, pos, n, allocator)
constexpr std::uintptr_t kThrowDataError = 0x005ffcc0;   // Lobby::ThrowDataError(text, file; line)

constexpr std::uint32_t kListCapacity = 10;
constexpr std::uint32_t kListGrow = 5;
constexpr std::uint32_t kCountOffset = 8;
constexpr std::uint32_t kFirstId = 12;
constexpr std::int32_t kLineHasCount = 1337;
constexpr std::int32_t kLineSizeMatches = 1340;


std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::uint32_t DwordAt(void* message, std::uint32_t offset) {
    void* const data = reinterpret_cast<void*>(
        static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetData, Lobby_CLMGeneric_GetData)(message, nullptr))));
    return *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(
        Word(S3RE_CALL(kCheckedAt, Lobby_MemoryBlock_CheckedAt)(data, nullptr, offset))));
}

// target = string(string(text)) (the allocator bytes are uninitialized
// stack bytes in the original; 0 here).
void BuildCheckString(String* target, const char* text) {
    const std::uint8_t allocator = 0;
    target->allocator = allocator;
    msvc6::String_Tidy(target, nullptr, 0);
    String fromText{};
    String copy{};
    const String* made = S3RE_CALL(kFromText, msvc6::String_FromText)(&fromText, nullptr, text, &allocator);
    made = S3RE_CALL(kFromSubstr, msvc6::String_FromSubstr)(&copy, nullptr, made, 0, 0xFFFFFFFFu, &allocator);
    msvc6::String_AssignSubstr(target, nullptr, made, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

void FailCheck(const GameText& expressionText, std::int32_t line) {
    String file{};
    String expression{};
    BuildCheckString(&file, texts::kLobbyFile.c_str());
    BuildCheckString(&expression, expressionText.c_str());
    __try {
        S3RE_CALL(kThrowDataError, Lobby_ThrowDataError)(&expression, &file, line);
    } __finally {
        msvc6::String_Destroy(&expression, nullptr);
        msvc6::String_Destroy(&file, nullptr);
    }
}

}  // namespace

using GetIdsFn = VectorBase*(__fastcall*)(void* self, void* edx, VectorBase* result);

// Purpose: Reads the ids listed in a lobby server message into a sorted
// vector (which list this message carries is not known yet).
VectorBase* __fastcall Lobby_CLMIdList_GetIds(void* self, void* /*edx*/, VectorBase* result) {
    VectorBase list;
    bool done = false;
    S3RE_CALL(kUIntVectorConstruct, watcom::VectorConstructor_44ce10)(reinterpret_cast<watcom::VectorBase*>(&list),
                                                                      nullptr, kListCapacity, kListGrow);
    list.vtable = vtables::kWCValSortedVector_uint;
    __try {
        if (S3RE_CALL(kGetSize, Lobby_CLMGeneric_GetSize)(self, nullptr) < kFirstId) {
            FailCheck(texts::kIdListHasCount, kLineHasCount);
        }
        const std::uint32_t count = DwordAt(self, kCountOffset);
        if (S3RE_CALL(kGetSize, Lobby_CLMGeneric_GetSize)(self, nullptr) != count * 4 + kFirstId) {
            FailCheck(texts::kIdListSizeMatches, kLineSizeMatches);
        }
        std::uint32_t offset = kFirstId;
        for (auto left = static_cast<std::int32_t>(count); left > 0; --left) {
            std::uint32_t value = DwordAt(self, offset);
            S3RE_CALL(kSortedInsert, watcom::DwordSortedVectorInsert)(
                reinterpret_cast<watcom::VectorBase*>(&list), nullptr,
                reinterpret_cast<const std::uint32_t*>(&value));
            offset += 4;
        }
        S3RE_CALL(kVectorCopy, watcom::VectorCopy_5f3cc0)(reinterpret_cast<watcom::VectorBase*>(result), nullptr,
                                                          reinterpret_cast<const watcom::VectorBase*>(&list));
        done = true;
    } __finally {
        if (done) {
            list.vtable = vtables::kWCValSortedVector_uint;
            S3RE_CALL(kVectorDestroy, watcom::VectorDestructor_5de2d0)(
                reinterpret_cast<watcom::VectorBase*>(&list), nullptr);
        } else {
            S3RE_CALL(kListUnwind, watcom::VectorDestructor_457a10)(reinterpret_cast<watcom::VectorBase*>(&list),
                                                                    nullptr);
        }
    }
    return result;
}

S3RE_HOOK(0x005e9b70, Lobby_CLMIdList_GetIds, GetIdsFn, Original_Lobby_CLMIdList_GetIds, Lobby_CLMIdList_GetIds);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h heap): a message at scene 0x100 whose block (+4:
// CMemoryBlock {vtable, data, reserved, used}) holds a buffer at 0x400: the
// header (id, 0, the size word), a dword, the count and the ids (often
// small and repeated); sometimes the size word or the count disagree (the
// checks fail) or the block is shorter (CheckedAt throws). Compared: EAX
// (relative), the scene, the heap, the logs and the exception.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kMessage = 0x100;
constexpr std::size_t kResult = 0x200;
constexpr std::size_t kBuffer = 0x400;

void Compare(test::Context& ctx, GetIdsFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        std::memset(initial.data(), 0, initial.size());
        rng.Fill(initial.data() + kResult, 0x1c);
        std::vector<std::uint8_t> bytes = {static_cast<std::uint8_t>(rng.Next32()), 0, 0, 0};
        auto put = [&](std::uint32_t v) {
            for (int k = 0; k < 4; ++k) {
                bytes.push_back(static_cast<std::uint8_t>(v >> (8 * k)));
            }
        };
        put(rng.Next32());
        const std::uint32_t count = rng.Below(10);
        put(rng.Chance(1, 10) ? count + 1 : count);
        for (std::uint32_t i = 0; i < count; ++i) {
            put(rng.Chance(1, 2) ? rng.Below(5) : rng.Next32());
        }
        std::uint32_t size = static_cast<std::uint32_t>(bytes.size());
        if (rng.Chance(1, 12)) {
            size = 4 + rng.Below(8);  // too short for the count
        }
        bytes[2] = static_cast<std::uint8_t>(size);
        bytes[3] = static_cast<std::uint8_t>(size >> 8);
        std::uint32_t used = static_cast<std::uint32_t>(bytes.size());
        if (count > 0 && rng.Chance(1, 10)) {
            used -= 1 + rng.Below(4);
        }
        std::memcpy(initial.data() + kBuffer, bytes.data(), bytes.size());
        auto run = [&](GetIdsFn f) {
            return test::scene::Run(initial.data(), test::scene::RunOptions{}, [&] {
                test::scene::Put32(kMessage + 8, test::scene::SceneAt(kBuffer));
                test::scene::Put32(kMessage + 0xc, used);
                test::scene::Put32(kMessage + 0x10, used);
                return Word(f(test::scene::ScenePtr(kMessage), nullptr,
                              reinterpret_cast<VectorBase*>(test::scene::ScenePtr(kResult)))) -
                       test::scene::SceneAt(0);
            });
        };
        const test::scene::Result a = run(Original_Lobby_CLMIdList_GetIds);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, a.caught.threw ? 0 : 0xffffffffu, "GetIds", n)) {
            return;
        }
    }
}

// Wrong: the last id is left out.
VectorBase* __fastcall WrongGetIds(void* self, void* edx, VectorBase* result) {
    Lobby_CLMIdList_GetIds(self, edx, result);
    if (result->length > 0) {
        --result->length;
    }
    return result;
}

}  // namespace

S3RE_TEST(LobbyGetIds_MatchOriginal) {
    Compare(ctx, &Lobby_CLMIdList_GetIds, 2000);
}

S3RE_TEST(LobbyGetIds_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongGetIds, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

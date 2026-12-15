// The value of a WCValSkipListDictIter<int, String> (Dirk\netdialogs.cpp;
// netdialogs-r17).
//
// WCValSkipListDictIter<int, String>::value (0x00499e40): (String* result)
//   ret 4 -> result, thiscall. With a current node (+0xc, pointing 0x10
//   bytes past the node's String value): result = a copy of that value
//   (fields zeroed, assign(value, 0, npos) 0x401d60). Without one: the
//   iterator's error hook (an empty function, 0x59f200), then an empty
//   String built through two locals: a = empty (_Tidy(false) 0x402170),
//   b = empty, b.assign(a, 0, -1), a.erase(0, npos) 0x407b10 + _Tidy(true);
//   result = empty, result.assign(b, 0, -1), b destroyed with erase
//   inlined + _Tidy(true). Every allocator byte (the result's and the
//   locals') is the low byte of `result` (the argument's stack slot).

#include "game/call.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstdint>
#include <cstring>
#include <functional>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();

namespace {

using msvc6::String;
using EmptyFn = void(__fastcall*)(std::uintptr_t self, void* edx);

constexpr std::uintptr_t kAssignSubstr = 0x00401d60;  // assign(x, pos, n) (ours)
constexpr std::uintptr_t kErase = 0x00407b10;         // erase(pos, n) (ours)
constexpr std::uintptr_t kTidy = 0x00402170;          // _Tidy(built) (ours)
constexpr std::uintptr_t kEmptyHook = 0x0059f200;     // NoOp: the iterator's error hook
constexpr std::uint32_t kAll = 0xffffffffu;           // the literal -1 the original pushes as n
constexpr std::uint32_t kValueBeforeLink = 0x10;      // the node's value lies 0x10 bytes before +0xc's target

#pragma pack(push, 1)
struct DictIter {
    std::uint8_t unk00[0xc];
    std::uint32_t current;  // 0x0c: the current node's link (0: none)
};
#pragma pack(pop)

void Tidy(String* s, bool built) { S3RE_CALL(kTidy, msvc6::String_Tidy)(s, nullptr, built ? 1 : 0); }

void Assign(String* to, const String* from, std::uint32_t n) {
    S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(to, nullptr, from, 0, n);
}

}  // namespace

// Purpose: Returns a copy of the string the dictionary iterator stands on
// (an empty string when it stands on nothing).
String* __fastcall StringDictIter_Value(std::uintptr_t self, void*, String* result) {
    const auto allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(result));
    const auto* iter = reinterpret_cast<const DictIter*>(self);
    if (iter->current != 0) {
        result->allocator = allocator;
        result->ptr = nullptr;
        result->len = 0;
        result->res = 0;
        Assign(result, reinterpret_cast<const String*>(iter->current - kValueBeforeLink), kAll);
        return result;
    }
    S3RE_CALL_AS(kEmptyHook, NoOp, EmptyFn)(self, nullptr);
    String empty;
    empty.allocator = allocator;
    Tidy(&empty, false);
    String copy;
    copy.allocator = allocator;
    Tidy(&copy, false);
    Assign(&copy, &empty, kAll);
    S3RE_CALL(kErase, msvc6::String_Erase)(&empty, nullptr, 0, msvc6::detail::Npos());
    Tidy(&empty, true);
    result->allocator = allocator;
    Tidy(result, false);
    Assign(result, &copy, kAll);
    msvc6::detail::Erase(&copy, 0, msvc6::detail::Npos());
    Tidy(&copy, true);
    return result;
}

using ValueFn = String*(__fastcall*)(std::uintptr_t self, void* edx, String* result);
S3RE_HOOK(0x00499e40, StringDictIter_Value, ValueFn, Original_StringDictIter_Value, StringDictIter_Value);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the iterator and the result in the scene, the
// current link 0 or pointing past a random String (empty, shared, frozen
// buffers). Compared: EAX, the scene, the heap log and arena.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kIter = 0x40;
constexpr std::size_t kResult = 0x80;
constexpr std::size_t kValue = 0x100;
constexpr std::size_t kValueBuffer = 0x200;

void Compare(test::Context& ctx, ValueFn ours, int cases) {
    static std::uint8_t initial[test::scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* scene = test::scene::Current().scene;
        fill.Fill(scene, test::scene::kSceneBytes);
        test::scene::PutRandomString(fill, kValue, kValueBuffer);
        test::scene::Put32(kIter + 0xc, fill.Chance(1, 3) ? 0 : test::scene::SceneAt(kValue + kValueBeforeLink));
        std::memcpy(initial, scene, sizeof(initial));
        const std::uint32_t self = test::scene::SceneAt(kIter);
        auto* result = reinterpret_cast<String*>(test::scene::SceneAt(kResult));
        test::scene::RunOptions options;
        const test::scene::Result a = test::scene::Run(initial, options, [&] {
            return test::scene::Norm(
                static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Original_StringDictIter_Value(self, nullptr, result))));
        });
        const test::scene::Result b = test::scene::Run(initial, options, [&] {
            return test::scene::Norm(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(ours(self, nullptr, result))));
        });
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, "StringDictIter_Value", i)) {
            return;
        }
    }
}

// Wrong: another allocator byte.
String* __fastcall WrongValue(std::uintptr_t self, void*, String* result) {
    StringDictIter_Value(self, nullptr, result);
    result->allocator ^= 1;
    return result;
}

}  // namespace

S3RE_TEST(StringDictIterValue_MatchOriginal) {
    Compare(ctx, &StringDictIter_Value, 500);
}

S3RE_TEST(StringDictIterValue_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongValue, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

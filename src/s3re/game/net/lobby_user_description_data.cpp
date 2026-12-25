// The user description data getters of two lobby messages (Dirk\Lobby.cpp;
// r18-part7; our names): () ret 0, EAX = a pointer into the message's data
// or null.
//   0x005eae00 CLMUpdateGroup::GetUserDescriptionData (was Lobby_sub_5eae00;
//     texts 0x5ea450 / 0x5ea580 / 0x5ea720, the size GetCount 0x5eac10,
//     fixed bytes 0x47, line 1603);
//   0x005ebbb0 CLMMessage33::GetUserDescriptionData (was Lobby_sub_5ebbb0;
//     0x5eb1c0 / 0x5eb2f0 / 0x5eb490, 0x5eb9c0, 0x4f, line 1709).
// pos = fixed + the lengths of the three texts (each read into a temporary:
// the first two destroyed with erase(0, npos) 0x407b10 and _Tidy(true)
// (third, then second), the first with erase and the inlined release). The
// check "GetSize () >= pos + GetUserDescriptionDatasize ()" (signed;
// GetSize 0x6021b0): its two strings are built through temporaries (the
// file "E:\Siedler3\Dirk\Lobby.cpp", then the expression; _Tidy, assign
// 0x4021c0, a substring copy 0x4078a0, assign 0x401d60, both temporaries
// _Tidy(true)) and Lobby::ThrowDataError 0x5ffcc0 throws; the original's
// unwinding destroys them (~string 0x401b60, the expression first). Then:
// with a non-zero size, CheckedAt(GetData(), pos) (0x602580, 0x600f10),
// else null.
// The check strings' allocator bytes are uninitialized stack bytes in the
// original (0 in ours); they are stack objects, and ThrowDataError builds
// its own copies (reimplementation_notes.md, uninitialized stack data).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void __fastcall Lobby_ThrowDataError(const ::s3re::msvc6::String* text, const ::s3re::msvc6::String* file,
                                     std::int32_t line);               // game/framework/win32_exceptions.cpp
// game/net/lobby_message_fields.cpp
::s3re::msvc6::String* __fastcall Lobby_CLMUpdateGroup_GetText1(framework::CLMGeneric* self, void*, ::s3re::msvc6::String* result);
::s3re::msvc6::String* __fastcall Lobby_CLMUpdateGroup_GetText2(framework::CLMGeneric* self, void*, ::s3re::msvc6::String* result);
::s3re::msvc6::String* __fastcall Lobby_CLMUpdateGroup_GetText3(framework::CLMGeneric* self, void*, ::s3re::msvc6::String* result);
std::uint32_t __fastcall Lobby_CLMUpdateGroup_GetCount(framework::CLMGeneric* self, void*);
::s3re::msvc6::String* __fastcall Lobby_CLMMessage33_GetText1(framework::CLMGeneric* self, void*, ::s3re::msvc6::String* result);
::s3re::msvc6::String* __fastcall Lobby_CLMMessage33_GetText2(framework::CLMGeneric* self, void*, ::s3re::msvc6::String* result);
::s3re::msvc6::String* __fastcall Lobby_CLMMessage33_GetText3(framework::CLMGeneric* self, void*, ::s3re::msvc6::String* result);
std::uint32_t __fastcall Lobby_CLMMessage33_GetCount(framework::CLMGeneric* self, void*);
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::String;

using TextFn = decltype(&Lobby_CLMUpdateGroup_GetText1);
using CountFn = decltype(&Lobby_CLMUpdateGroup_GetCount);

// The message's own getters (the original calls them out of line).
struct Layout {
    TextFn text1;
    TextFn text2;
    TextFn text3;
    CountFn size;
    std::uint32_t fixedBytes;
    std::int32_t line;
};

Layout UpdateGroupLayout() {
    return {S3RE_CALL(0x005ea450, Lobby_CLMUpdateGroup_GetText1), S3RE_CALL(0x005ea580, Lobby_CLMUpdateGroup_GetText2), S3RE_CALL(0x005ea720, Lobby_CLMUpdateGroup_GetText3), S3RE_CALL(0x005eac10, Lobby_CLMUpdateGroup_GetCount), 0x47, 1603};
}
Layout Message33Layout() {
    return {S3RE_CALL(0x005eb1c0, Lobby_CLMMessage33_GetText1), S3RE_CALL(0x005eb2f0, Lobby_CLMMessage33_GetText2), S3RE_CALL(0x005eb490, Lobby_CLMMessage33_GetText3), S3RE_CALL(0x005eb9c0, Lobby_CLMMessage33_GetCount), 0x4f, 1709};
}

constexpr std::uintptr_t kGetSize = 0x006021b0;         // CLMGeneric::GetSize
constexpr std::uintptr_t kGetData = 0x00602580;         // CLMGeneric::GetData
constexpr std::uintptr_t kCheckedAt = 0x00600f10;       // CMemoryBlock::CheckedAt(index)
constexpr std::uintptr_t kThrowDataError = 0x005ffcc0;  // Lobby::ThrowDataError(text, file; line)

std::uint32_t TextLength(framework::CLMGeneric* self, TextFn getter, String* temp) {
    return getter(self, nullptr, temp)->len;
}

void EraseAll(String* s) {
    s->Erase(0, msvc6::detail::Npos());
}

// One string of the failed check: target = string(string(text)).
void BuildCheckString(String* target, const char* text) {
    target->allocator = 0;
    msvc6::String_Tidy(target, nullptr, 0);
    String fromText{};
    msvc6::String_Tidy(&fromText, nullptr, 0);
    msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
    const std::uint8_t copyAllocator = 0;
    String copy{};
    const String* made = copy.FromSubstr(&fromText, 0,
                                                                          0xFFFFFFFFu, &copyAllocator);
    msvc6::String_AssignSubstr(target, nullptr, made, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

void FailCheck(std::int32_t line) {
    String file{};
    String expression{};
    BuildCheckString(&file, texts::kLobbyFile.c_str());
    BuildCheckString(&expression, texts::kUserDescriptionFits.c_str());
    S3RE_TRY {
        S3RE_CALL(kThrowDataError, Lobby_ThrowDataError)(&expression, &file, line);
    } S3RE_FINALLY {
        msvc6::String_Destroy(&expression, nullptr);
        msvc6::String_Destroy(&file, nullptr);
    } S3RE_END;
}

const void* GetUserDescriptionData(framework::CLMGeneric* self, const Layout& layout) {
    String first{};
    String second{};
    String third{};
    const std::uint32_t length1 = TextLength(self, layout.text1, &first);
    const std::uint32_t length2 = TextLength(self, layout.text2, &second);
    const std::uint32_t length3 = TextLength(self, layout.text3, &third);
    const std::uint32_t pos = length3 + length2 + length1 + layout.fixedBytes;
    EraseAll(&third);
    msvc6::String_Tidy(&third, nullptr, 1);
    EraseAll(&second);
    msvc6::String_Tidy(&second, nullptr, 1);
    EraseAll(&first);
    if (first.ptr != nullptr) {
        msvc6::detail::Release(first.ptr);
    }
    const std::uint32_t needed = layout.size(self, nullptr) + pos;
    if (static_cast<std::int32_t>((self)->GetSize()) <
        static_cast<std::int32_t>(needed)) {
        FailCheck(layout.line);
    }
    if (layout.size(self, nullptr) == 0) {
        return 0;
    }
    return self->GetData()->CheckedAt(pos);
}

}  // namespace

using GetterFn = const void*(__fastcall*)(framework::CLMGeneric* self, void* edx);

// Purpose: The user description bytes of a lobby group update message
// (after its three texts and fixed fields), or null without any.
const void* __fastcall Lobby_CLMUpdateGroup_GetUserDescriptionData(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return GetUserDescriptionData(self, UpdateGroupLayout());
}

// Purpose: The same for lobby message 33 (another group/user description
// message, probably).
const void* __fastcall Lobby_CLMMessage33_GetUserDescriptionData(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return GetUserDescriptionData(self, Message33Layout());
}

S3RE_HOOK(0x005eae00, Lobby_CLMUpdateGroup_GetUserDescriptionData, decltype(&Lobby_CLMUpdateGroup_GetUserDescriptionData),
          Original_Lobby_CLMUpdateGroup_GetUserDescriptionData, Lobby_CLMUpdateGroup_GetUserDescriptionData);
S3RE_HOOK(0x005ebbb0, Lobby_CLMMessage33_GetUserDescriptionData, decltype(&Lobby_CLMMessage33_GetUserDescriptionData),
          Original_Lobby_CLMMessage33_GetUserDescriptionData, Lobby_CLMMessage33_GetUserDescriptionData);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the message at scene 0x100; the three text getters
// are stubs that fill their result with a string of random length whose
// buffer is in the scene (count byte 0, shared or frozen); the size, GetSize,
// GetData and CheckedAt are stubs with random results (the check fails in
// about a third of the cases); ThrowDataError is the real one. Compared:
// EAX, the scene, the heap, the logs and the exception.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kMessage = 0x100;
constexpr std::size_t kBuffers = 0x800;

struct Plan {
    std::uint32_t lengths[3];
    std::uint8_t counts[3];
    std::uint32_t size;
    std::uint32_t total;
    std::uint32_t checked;
};
Plan g_plan{};

template <int I>
std::uint32_t FillText(CGameData*, std::uint32_t, const std::uint32_t* args) {
    auto* result = reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[0]));
    const std::size_t at = kBuffers + I * 0x80;
    test::scene::ScenePtr(at)[0] = g_plan.counts[I];
    result->allocator = 0;
    result->ptr = reinterpret_cast<char*>(test::scene::ScenePtr(at + 1));
    result->len = g_plan.lengths[I];
    result->res = g_plan.lengths[I] | 31;
    return args[0];
}

template <std::uintptr_t Text1, std::uintptr_t Text2, std::uintptr_t Text3, std::uintptr_t Size>
void Compare(test::Context& ctx, std::uint32_t fixedBytes, GetterFn original, GetterFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        rng.Fill(initial.data(), 0xc00);
        for (int i = 0; i < 3; ++i) {
            g_plan.lengths[i] = rng.Below(40);
            g_plan.counts[i] = rng.Chance(2, 3) ? 0 : static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0xFF : 1);
        }
        g_plan.size = rng.Chance(1, 4) ? 0 : rng.Below(64);
        const std::uint32_t pos = g_plan.lengths[0] + g_plan.lengths[1] + g_plan.lengths[2] + fixedBytes;
        g_plan.total = rng.Chance(1, 3) ? rng.Below(pos + g_plan.size + 1) : pos + g_plan.size + rng.Below(8);
        g_plan.checked = rng.Next32();
        auto run = [&](GetterFn f) {
            test::CalleeStubs stubs;
            stubs.Install<1, Text1>(&FillText<0>);
            stubs.Install<1, Text2>(&FillText<1>);
            stubs.Install<1, Text3>(&FillText<2>);
            stubs.Install<0, Size>([](CGameData*, std::uint32_t, const std::uint32_t*) { return g_plan.size; });
            stubs.Install<0, kGetSize>([](CGameData*, std::uint32_t, const std::uint32_t*) { return g_plan.total; });
            stubs.Install<0, kGetData>([](CGameData*, std::uint32_t, const std::uint32_t*) {
                return test::scene::SceneAt(0x40);
            });
            stubs.Install<1, kCheckedAt>([](CGameData*, std::uint32_t, const std::uint32_t*) { return g_plan.checked; });
            return test::scene::Run(
                initial.data(), test::scene::RunOptions{},
                [&] { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                    f(reinterpret_cast<framework::CLMGeneric*>(test::scene::ScenePtr(kMessage)), nullptr))); }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, a.caught.threw ? 0 : 0xffffffffu, "GetUserDescriptionData", n)) {
            return;
        }
    }
}

// Wrong: the fixed part is one byte longer.
const void* __fastcall WrongGet(framework::CLMGeneric* self, void* /*edx*/) {
    Layout layout = UpdateGroupLayout();
    ++layout.fixedBytes;
    return GetUserDescriptionData(self, layout);
}

void CompareBoth(test::Context& ctx, GetterFn updateGroup, int cases) {
    Compare<0x005ea450, 0x005ea580, 0x005ea720, 0x005eac10>(
        ctx, UpdateGroupLayout().fixedBytes, test::AnyFunction(Original_Lobby_CLMUpdateGroup_GetUserDescriptionData), updateGroup, cases);
    Compare<0x005eb1c0, 0x005eb2f0, 0x005eb490, 0x005eb9c0>(ctx, Message33Layout().fixedBytes,
                                                            test::AnyFunction(Original_Lobby_CLMMessage33_GetUserDescriptionData),
                                                            test::AnyFunction(&Lobby_CLMMessage33_GetUserDescriptionData), cases);
}

}  // namespace

S3RE_TEST(LobbyUserDescriptionData_MatchOriginal) {
    CompareBoth(ctx, test::AnyFunction(&Lobby_CLMUpdateGroup_GetUserDescriptionData), 2000);
}

S3RE_TEST(LobbyUserDescriptionData_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareBoth(probe, &WrongGet, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

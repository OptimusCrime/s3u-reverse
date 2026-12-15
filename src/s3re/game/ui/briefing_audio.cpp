// The spoken mission briefing (Dirk\netdialogs.cpp; netdialogs-r17): an
// MCI device with the alias "siedler3briefing".
//
// Menus::PlayBriefingAudio (0x004977c0): (const String* file) ret 4,
//   stdcall. open = ("open " + file (0x408e50)) + " alias
//   siedler3briefing" (0x401c70), taken over by a local (assign 0x401d60;
//   the two temporaries erased 0x407b10 and freed 0x402170); play = a local
//   built from "play siedler3briefing" (assign 0x4021c0), taken over the
//   same way. mciSendStringA(open), mciSendStringA(play) (no return
//   buffer, no window; an empty string as the static empty text 0x6553a0),
//   then both locals are destroyed (play: erase 0x407b10 + _Tidy(true);
//   open: the same erase inlined + _Tidy(true)). The locals' allocator
//   bytes are the low byte of `file` (the argument's stack slot) in the
//   original; they never leave the function.
// Menus::StopBriefingAudio (0x004979e0): () cdecl. The same with "stop
//   siedler3briefing" and "close siedler3briefing", both built through a
//   temporary (assign 0x4021c0, taken over by assign 0x401d60, freed); both
//   destroyed with the erase inlined, "close" first. The allocator bytes are uninitialized
//   stack bytes in the original (0 in ours); they never leave the function
//   (docs/reimplementation_notes.md, "Uninitialized stack data in
//   general").
// The null checks of the constant texts (always taken) are left out.

#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_AssignChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatCharsLeft(String* self, const char* left, const String* right);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uintptr_t kConcatTextLeft = 0x00408e50;  // string = text + string (ours)
constexpr std::uintptr_t kConcatChars = 0x00401c70;     // string = string + text (ours)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;    // assign(x, pos, n) (ours)
constexpr std::uintptr_t kAssignChars = 0x004021c0;     // assign(s, n) (ours)
constexpr std::uintptr_t kErase = 0x00407b10;           // erase(pos, n) (ours)
constexpr std::uintptr_t kTidy = 0x00402170;            // _Tidy(built) (ours)

void Tidy(String* s, bool built) { S3RE_CALL(kTidy, msvc6::String_Tidy)(s, nullptr, built ? 1 : 0); }

void Erase(String* s) { S3RE_CALL(kErase, msvc6::String_Erase)(s, nullptr, 0, msvc6::detail::Npos()); }

// An empty local string with the given allocator byte (_Tidy(false)).
void Empty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    Tidy(s, false);
}

// The local `to` takes over `from` (assign(from, 0, npos)).
void TakeOver(String* to, const String* from) {
    S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(to, nullptr, from, 0, msvc6::detail::Npos());
}

// A local built from a constant text through a temporary, taken over by
// `to` (0x4978a2.. / 0x497a36..).
void BuildFromText(String* to, const char* text, std::uint8_t allocator) {
    String temporary;
    Empty(&temporary, allocator);
    S3RE_CALL(kAssignChars, msvc6::String_AssignChars)(&temporary, nullptr, text, msvc6::detail::Length(text));
    TakeOver(to, &temporary);
    Tidy(&temporary, true);
}

void SendString(const String* command) {
    g_importMciSendStringA.get()(msvc6::detail::CStr(command), nullptr, 0, nullptr);
}

// The destructor as the compiler inlined it: erase(), then _Tidy(true).
void DestroyInline(String* s) {
    msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
    Tidy(s, true);
}

}  // namespace

// Purpose: Starts playing a mission's spoken briefing (an audio file opened
// as an MCI device) when the briefing dialog opens.
void __stdcall Menus_PlayBriefingAudio(const String* file) {
    const auto allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(file));
    String open;
    Empty(&open, allocator);
    String play;
    Empty(&play, allocator);
    {
        String withFile;
        S3RE_CALL(kConcatTextLeft, msvc6::String_ConcatCharsLeft)(&withFile, texts::kMciOpen.c_str(), file);
        String withAlias;
        TakeOver(&open, S3RE_CALL(kConcatChars, msvc6::String_ConcatChars)(&withAlias, &withFile,
                                                                           texts::kMciAliasBriefing.c_str()));
        Erase(&withAlias);
        Tidy(&withAlias, true);
        Erase(&withFile);
        Tidy(&withFile, true);
    }
    BuildFromText(&play, texts::kMciPlayBriefing.c_str(), allocator);
    SendString(&open);
    SendString(&play);
    Erase(&play);
    Tidy(&play, true);
    DestroyInline(&open);
}

// Purpose: Stops and closes the spoken briefing when the briefing dialog
// closes.
void __cdecl Menus_StopBriefingAudio() {
    constexpr std::uint8_t kAllocator = 0;  // uninitialized stack bytes in the original (header)
    String stop;
    Empty(&stop, kAllocator);
    String close;
    Empty(&close, kAllocator);
    BuildFromText(&stop, texts::kMciStopBriefing.c_str(), kAllocator);
    BuildFromText(&close, texts::kMciCloseBriefing.c_str(), kAllocator);
    SendString(&stop);
    SendString(&close);
    DestroyInline(&close);
    DestroyInline(&stop);
}

using PlayBriefingFn = void(__stdcall*)(const String* file);
using StopBriefingFn = void(__cdecl*)();
S3RE_HOOK(0x004977c0, Menus_PlayBriefingAudio, PlayBriefingFn, Original_Menus_PlayBriefingAudio,
          Menus_PlayBriefingAudio);
S3RE_HOOK(0x004979e0, Menus_StopBriefingAudio, StopBriefingFn, Original_Menus_StopBriefingAudio,
          Menus_StopBriefingAudio);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h: the heap is a logged bump allocator): the file a
// random string in the scene (empty, short, long, shared or frozen
// buffers), mciSendStringA a recording stub in the import table (the
// command text, the other arguments). Compared: the heap log and arena,
// the scene, the MCI calls.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kFile = 0x100;
constexpr std::size_t kFileBuffer = 0x200;

std::vector<std::uint32_t>* g_mciLog = nullptr;

std::uint32_t __stdcall MciStub(const char* command, char* returned, std::uint32_t length, void* window) {
    if (g_mciLog != nullptr) {
        g_mciLog->push_back(static_cast<std::uint32_t>(std::strlen(command)));
        for (const char* c = command; *c != 0; ++c) {
            g_mciLog->push_back(static_cast<std::uint8_t>(*c));
        }
        g_mciLog->push_back(command == g_stringNullBuffer.get() ? 1u : 0u);
        g_mciLog->push_back(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(returned)));
        g_mciLog->push_back(length);
        g_mciLog->push_back(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(window)));
    }
    return 0x263;
}

template <typename Call>
bool CompareOne(test::Context& ctx, const char* name, int index, const std::uint8_t* initial, std::uint64_t seed,
                Call original, Call ours) {
    std::vector<std::uint32_t> mciA, mciB;
    test::scene::RunOptions options;
    options.seed = seed;
    g_mciLog = &mciA;
    const test::scene::Result a = test::scene::Run(initial, options, [&] {
        original();
        return 0u;
    });
    g_mciLog = &mciB;
    const test::scene::Result b = test::scene::Run(initial, options, [&] {
        ours();
        return 0u;
    });
    g_mciLog = nullptr;
    const bool same = test::scene::Same(ctx, a, b, 0, name, index);
    if (!S3RE_EXPECT(mciA == mciB)) {
        ctx.Fail(__FILE__, __LINE__, "  %s case %d: MCI calls differ", name, index);
        return false;
    }
    return same;
}

void ComparePlay(test::Context& ctx, PlayBriefingFn ours, int cases) {
    const std::uint32_t stub = reinterpret_cast<std::uint32_t>(&MciStub);
    test::PatchBytes(g_importMciSendStringA.address(), &stub, 4);
    static std::uint8_t initial[test::scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* scene = test::scene::Current().scene;
        fill.Fill(scene, test::scene::kSceneBytes);
        test::scene::PutRandomString(fill, kFile, kFileBuffer);
        std::memcpy(initial, scene, sizeof(initial));
        const auto* file = reinterpret_cast<const String*>(test::scene::SceneAt(kFile));
        const bool ok = CompareOne(
            ctx, "PlayBriefingAudio", i, initial, fill.Next64(),
            std::function<void()>([&] { Original_Menus_PlayBriefingAudio(file); }),
            std::function<void()>([&] { ours(file); }));
        if (!ok) {
            break;
        }
    }
    test::UnpatchBytes(g_importMciSendStringA.address());
}

void CompareStop(test::Context& ctx, StopBriefingFn ours, int cases) {
    const std::uint32_t stub = reinterpret_cast<std::uint32_t>(&MciStub);
    test::PatchBytes(g_importMciSendStringA.address(), &stub, 4);
    static std::uint8_t initial[test::scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        if (!CompareOne(ctx, "StopBriefingAudio", i, initial, fill.Next64(),
                        std::function<void()>([] { Original_Menus_StopBriefingAudio(); }),
                        std::function<void()>([&] { ours(); }))) {
            break;
        }
    }
    test::UnpatchBytes(g_importMciSendStringA.address());
}

// Wrong: the commands in the other order.
void __stdcall WrongPlay(const String* file) {
    String play;
    Empty(&play, 0);
    BuildFromText(&play, texts::kMciPlayBriefing.c_str(), 0);
    SendString(&play);
    DestroyInline(&play);
    (void)file;
}

void __cdecl WrongStop() {
    String close;
    Empty(&close, 0);
    BuildFromText(&close, texts::kMciCloseBriefing.c_str(), 0);
    SendString(&close);
    DestroyInline(&close);
}

}  // namespace

S3RE_TEST(BriefingAudio_MatchOriginal) {
    ComparePlay(ctx, &Menus_PlayBriefingAudio, 300);
    CompareStop(ctx, &Menus_StopBriefingAudio, 20);
}

S3RE_TEST(BriefingAudio_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    ComparePlay(probe, &WrongPlay, 20);
    const int afterPlay = probe.failures();
    CompareStop(probe, &WrongStop, 20);
    S3RE_EXPECT(afterPlay > 0);
    S3RE_EXPECT(probe.failures() > afterPlay);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

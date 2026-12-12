// A lobby dialog member that shows a fixed message (between
// Dirk\GameParams.cpp and Dirk\LobbyDialogs.cpp; netdialogs-r17).
//
// Lobby_sub_439f40 (0x00439f40): (sender) ret 4, thiscall; no callers, so
//   probably a button functor of a lobby dialog. The text 0x90159
//   (CGraphicsData::TextAddress 0x5faaa0 on the graphics data at +0xc4,
//   all variants) is copied into a local String through two temporaries
//   (assign 0x4021c0; the second takes the first over with assign(x, 0,
//   -1) 0x401d60, the local the second with assign(x, 0, npos); the
//   second freed by _Tidy(true) 0x402170, the first by the inlined
//   release); no text: the local stays empty. The menu thread (+0xc8)
//   shows it (Menus::CDrawThread::ShowMessageBox 0x496d50 (&text, 1)), then
//   the local is destroyed inline (_Split, erase(0, npos), release). EAX:
//   what the inlined release leaves (0, the decremented count over the
//   buffer address, or operator delete's).
//   The allocator bytes of the local and the temporaries are uninitialized
//   stack bytes in the original (0 in ours); they never leave the function
//   (ShowMessageBox gets the string by reference and does not read the
//   allocator; docs/reimplementation_notes.md, "Uninitialized stack data in
//   general").

#include "game/call.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_AssignChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t c);

namespace {

using msvc6::String;
using TextAddressFn = const char*(__fastcall*)(std::uintptr_t graphics, void* edx, std::uint32_t id,
                                               std::int32_t variant);
using ShowMessageBoxFn = std::uint32_t(__fastcall*)(std::uintptr_t thread, void* edx, const String* text,
                                                    std::uint32_t flag);
using AssignCharsFn = String*(__fastcall*)(String* self, void* edx, const char* s, std::uint32_t n);

constexpr std::uintptr_t kTextAddress = 0x005faaa0;     // CGraphicsData::TextAddress (ours)
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;  // Menus::CDrawThread::ShowMessageBox (ours)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;    // assign(x, pos, n) (ours)
constexpr std::uintptr_t kAssignChars = 0x004021c0;     // assign(s, n) (ours)
constexpr std::uintptr_t kTidy = 0x00402170;            // _Tidy(built) (ours)
constexpr std::uint32_t kMessageText = 0x90159;  // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::int32_t kAllVariants = -1;
constexpr std::uint32_t kAll = 0xffffffffu;             // the literal -1 the original pushes as n
constexpr std::uint32_t kShowFlag = 1;                  // ShowMessageBox's second argument
constexpr std::uint8_t kAllocator = 0;                  // uninitialized stack bytes in the original

#pragma pack(push, 1)
struct LobbyMessageOwner {
    std::uint8_t unk000[0xc4];
    std::uintptr_t graphics;    // 0xc4: CGraphicsData
    std::uintptr_t drawThread;  // 0xc8: the menu thread (Menus::CDrawThread)
};
#pragma pack(pop)
static_assert(offsetof(LobbyMessageOwner, graphics) == 0xc4);
static_assert(offsetof(LobbyMessageOwner, drawThread) == 0xc8);

void Tidy(String* s, bool built) { S3RE_CALL(kTidy, msvc6::String_Tidy)(s, nullptr, built ? 1 : 0); }

void Empty(String* s) {
    s->allocator = kAllocator;
    Tidy(s, false);
}

}  // namespace

// Purpose: Probably a lobby dialog button that shows a fixed message box
// (text 0x90159) through the menu thread.
std::uint32_t __fastcall Lobby_ShowMessage90159(std::uintptr_t self, void*, std::uint32_t) {
    auto* owner = reinterpret_cast<LobbyMessageOwner*>(self);
    const char* text = reinterpret_cast<const char*>(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress)(
        reinterpret_cast<void*>(owner->graphics), nullptr, kMessageText, static_cast<std::uint32_t>(kAllVariants)));
    String message;
    Empty(&message);
    if (text != nullptr) {
        String first;
        Empty(&first);
        S3RE_CALL(kAssignChars, msvc6::String_AssignChars)(&first, nullptr, text, msvc6::detail::Length(text));
        String second;
        Empty(&second);
        S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(&second, nullptr, &first, 0, kAll);
        S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(&message, nullptr, &second, 0, msvc6::detail::Npos());
        Tidy(&second, true);
        msvc6::detail::TidyFreeReturningEax(&first);
    }
    S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox)(owner->drawThread, nullptr,
                                                              reinterpret_cast<std::uint32_t>(&message), kShowFlag);
    msvc6::detail::Erase(&message, 0, msvc6::detail::Npos());
    return msvc6::detail::TidyFreeReturningEax(&message);
}

using FunctorFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t sender);
S3RE_HOOK(0x00439f40, Lobby_ShowMessage90159, FunctorFn, Original_Lobby_ShowMessage90159, Lobby_ShowMessage90159);

// ---------------------------------------------------------------------------
// Tests (test/scene.h): the owner in the scene, TextAddress a stub
// returning null or a random text in the scene (empty or not),
// ShowMessageBox a recording stub (the string's length and text; it may
// share or freeze the buffer: count byte changed at random). Compared: EAX,
// the scene, the heap and the call log.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kGraphics = 0x200;
constexpr std::size_t kThread = 0x300;
constexpr std::size_t kText = 0x600;

const char* __fastcall TextStub(std::uintptr_t graphics, void*, std::uint32_t id, std::int32_t variant) {
    scene::Log({static_cast<std::uint32_t>(kTextAddress), scene::Norm(static_cast<std::uint32_t>(graphics)), id,
                static_cast<std::uint32_t>(variant)});
    if (scene::Current().rng.Chance(1, 5)) {
        return nullptr;
    }
    return reinterpret_cast<const char*>(scene::SceneAt(kText));
}

std::uint32_t __fastcall ShowStub(std::uintptr_t thread, void*, String* text, std::uint32_t flag) {
    scene::Log({static_cast<std::uint32_t>(kShowMessageBox), scene::Norm(static_cast<std::uint32_t>(thread)),
                scene::Norm(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(text))), flag, text->len,
                text->ptr == nullptr ? 0u : 1u});
    for (std::uint32_t i = 0; text->ptr != nullptr && i < text->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(text->ptr[i])});
    }
    test::Rng& rng = scene::Current().rng;
    if (text->ptr != nullptr && rng.Chance(1, 3)) {
        // As if the box kept a copy (shared) or froze the buffer.
        text->ptr[-1] = static_cast<char>(rng.Chance(1, 2) ? 0xff : 1 + rng.Below(3));
    }
    return 0x5b0c0000u ^ flag;
}

void Compare(test::Context& ctx, FunctorFn ours, int cases) {
    test::ScopedJump textAddress(kTextAddress, reinterpret_cast<const void*>(&TextStub));
    test::ScopedJump show(kShowMessageBox, reinterpret_cast<const void*>(&ShowStub));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + 0xc4, scene::SceneAt(kGraphics));
        scene::Put32(kThis + 0xc8, scene::SceneAt(kThread));
        if (fill.Chance(1, 5)) {
            s[kText] = 0;
        } else {
            scene::PutText(fill, kText);
        }
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(initial, options, [&] {
            return scene::Norm(Original_Lobby_ShowMessage90159(self, nullptr, sender));
        });
        const scene::Result b =
            scene::Run(initial, options, [&] { return scene::Norm(ours(self, nullptr, sender)); });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "Lobby_ShowMessage90159", i)) {
            return;
        }
    }
}

// Wrong: the message shown with flag 0.
std::uint32_t __fastcall WrongFunctor(std::uintptr_t self, void*, std::uint32_t) {
    auto* owner = reinterpret_cast<LobbyMessageOwner*>(self);
    const char* text = reinterpret_cast<TextAddressFn>(kTextAddress)(owner->graphics, nullptr, kMessageText,
                                                                     kAllVariants);
    String message;
    Empty(&message);
    if (text != nullptr) {
        reinterpret_cast<AssignCharsFn>(kAssignChars)(&message, nullptr, text, msvc6::detail::Length(text));
    }
    reinterpret_cast<ShowMessageBoxFn>(kShowMessageBox)(owner->drawThread, nullptr, &message, 0);
    msvc6::detail::Erase(&message, 0, msvc6::detail::Npos());
    return msvc6::detail::TidyFreeReturningEax(&message);
}

}  // namespace

S3RE_TEST(LobbyMessageFunctor_MatchOriginal) {
    Compare(ctx, &Lobby_ShowMessage90159, 1000);
}

S3RE_TEST(LobbyMessageFunctor_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongFunctor, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game

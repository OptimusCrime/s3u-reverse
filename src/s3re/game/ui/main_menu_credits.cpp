// The main menu's "Credits" button (Dirk\netdialogs.cpp; netdialogs-r17).
//
// Menus::priv::CMainMenu::OnCredits (0x00476770): (sender) ret 4, thiscall,
//   the button's functor. Asks the menu thread (+0xc0) for the CD
//   (Menus::CDrawThread::PromptForCD 0x497040 (result, 6, 1), a String);
//   the answer counts when it differs from the empty text 0x7a7868 (the
//   inlined compare(const char*): memcmp of the shorter length, then the
//   lengths). The answer is destroyed inline (_Split, erase(0, npos),
//   _Tidy(true) with its EAX). When it counted, the dialog's CScreenElement
//   part (vbptr +4) ends the dialog with result 0x18 (0x416140(0x18, 0);
//   the menu thread then opens the credits) and EAX is that call's;
//   otherwise EAX is what the inlined _Tidy(true) left (0, the decremented
//   count over the buffer address, or operator delete's).

#include "game/call.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall CDrawThread_PromptForCD(std::uintptr_t self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t b);

namespace {

using msvc6::String;
using PromptForCDFn = String*(__fastcall*)(std::uintptr_t thread, void* edx, String* result, std::uint32_t cd,
                                           std::uint32_t flag);
using EndDialogFn = std::uint32_t(__fastcall*)(std::uintptr_t element, void* edx, std::uint32_t result,
                                               std::uint32_t argument);

constexpr std::uintptr_t kPromptForCD = 0x00497040;  // Menus::CDrawThread::PromptForCD
constexpr std::uintptr_t kEndDialog = 0x00416140;    // CScreenElement member (result, 0): ends the dialog (ours)
constexpr std::uint32_t kCreditsCD = 6;              // PromptForCD's first argument here
constexpr std::uint32_t kCreditsPromptFlag = 1;      // and its second
constexpr std::uint32_t kResultCredits = 0x18;       // the menu thread's "open the credits"

#pragma pack(push, 1)
struct MainMenuFields {
    std::uint8_t unk000[4];
    const std::int32_t* vbptr;  // 0x04: vbtable, entry [1]: the CScreenElement part
    std::uint8_t unk008[0xc0 - 0x08];
    std::uintptr_t drawThread;  // 0xc0: the menu thread (Menus::CDrawThread)
};
#pragma pack(pop)
static_assert(offsetof(MainMenuFields, vbptr) == 0x04);
static_assert(offsetof(MainMenuFields, drawThread) == 0xc0);

// 0x4767a4..0x47681c: s.compare(text) != 0, as inlined.
bool DiffersFrom(const String* s, const char* text) {
    const std::uint32_t textLength = msvc6::detail::Length(text);
    const std::uint32_t shorter = s->len < textLength ? s->len : textLength;
    int order = shorter == 0 ? 0 : std::memcmp(s->ptr, text, shorter);
    if (order == 0) {
        order = s->len < textLength ? -1 : (s->len != textLength ? 1 : 0);
    }
    return order != 0;
}

}  // namespace

// Purpose: Opens the credits from the main menu, once the CD the menu
// thread asks for is there.
std::uint32_t __fastcall MainMenu_OnCredits(std::uintptr_t self, void*, std::uint32_t) {
    auto* menu = reinterpret_cast<MainMenuFields*>(self);
    String answer;
    S3RE_CALL(kPromptForCD, CDrawThread_PromptForCD)(menu->drawThread, nullptr, &answer, kCreditsCD,
                                                     kCreditsPromptFlag);
    const bool counts = DiffersFrom(&answer, texts::kEmpty.c_str());
    msvc6::detail::Erase(&answer, 0, msvc6::detail::Npos());
    const std::uint32_t eax = msvc6::detail::TidyFreeReturningEax(&answer);
    if (!counts) {
        return eax;
    }
    const std::uintptr_t element = reinterpret_cast<std::uintptr_t>(&menu->vbptr) + menu->vbptr[1];
    return S3RE_CALL(kEndDialog, CScreenElement_PostCommand)(element, nullptr, kResultCredits, 0);
}

using OnCreditsFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t sender);
S3RE_HOOK(0x00476770, MainMenu_OnCredits, OnCreditsFn, Original_MainMenu_OnCredits, MainMenu_OnCredits);

// ---------------------------------------------------------------------------
// Tests (test/scene.h): the menu in the scene, PromptForCD a stub building
// a random answer on the fake heap (no buffer, an empty or a short text;
// count 0, shared or frozen), the end call a recording stub. Compared:
// EAX, the scene, the heap and the call log.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kVbTable = 0x40;
constexpr std::size_t kThread = 0x400;

String* __fastcall PromptStub(std::uintptr_t thread, void*, String* result, std::uint32_t cd, std::uint32_t flag) {
    scene::Log({static_cast<std::uint32_t>(kPromptForCD), scene::Norm(static_cast<std::uint32_t>(thread)), cd, flag});
    test::Rng& rng = scene::Current().rng;
    result->allocator = static_cast<std::uint8_t>(rng.Next32());
    if (rng.Chance(1, 5)) {
        result->ptr = nullptr;
        result->len = 0;
        result->res = 0;
        return result;
    }
    const std::uint32_t length = rng.Chance(1, 3) ? 0 : 1 + rng.Below(8);
    const std::uint32_t capacity = length | 31;
    auto* block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(capacity + 2));
    const std::uint32_t pick = rng.Below(6);
    block[0] = pick < 3 ? 0 : pick == 3 ? 0xff : pick == 4 ? 0xfe : static_cast<std::uint8_t>(1 + rng.Below(3));
    for (std::uint32_t i = 0; i < length; ++i) {
        block[1 + i] = static_cast<std::uint8_t>(rng.Chance(1, 4) ? 0 : 1 + rng.Below(255));
    }
    block[1 + length] = 0;
    result->ptr = reinterpret_cast<char*>(block + 1);
    result->len = length;
    result->res = capacity;
    return result;
}

std::uint32_t __fastcall EndDialogStub(std::uintptr_t element, void*, std::uint32_t result, std::uint32_t argument) {
    scene::Log({static_cast<std::uint32_t>(kEndDialog), scene::Norm(static_cast<std::uint32_t>(element)), result,
                argument});
    return 0x5e1d0000u ^ static_cast<std::uint32_t>(element);
}

void Compare(test::Context& ctx, OnCreditsFn ours, int cases) {
    test::ScopedJump prompt(kPromptForCD, reinterpret_cast<const void*>(&PromptStub));
    test::ScopedJump endDialog(kEndDialog, reinterpret_cast<const void*>(&EndDialogStub));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + 4, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, static_cast<std::uint32_t>(-0x400 + 4 * static_cast<std::int32_t>(fill.Below(64))));
        scene::Put32(kThis + 0xc0, scene::SceneAt(kThread));
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(initial, options, [&] {
            return scene::Norm(Original_MainMenu_OnCredits(self, nullptr, sender));
        });
        const scene::Result b =
            scene::Run(initial, options, [&] { return scene::Norm(ours(self, nullptr, sender)); });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "MainMenu_OnCredits", i)) {
            return;
        }
    }
}

// Wrong: an empty answer counts too.
std::uint32_t __fastcall WrongOnCredits(std::uintptr_t self, void*, std::uint32_t) {
    auto* menu = reinterpret_cast<MainMenuFields*>(self);
    String answer;
    reinterpret_cast<PromptForCDFn>(kPromptForCD)(menu->drawThread, nullptr, &answer, kCreditsCD, kCreditsPromptFlag);
    msvc6::detail::Erase(&answer, 0, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(&answer);
    const std::uintptr_t element = reinterpret_cast<std::uintptr_t>(&menu->vbptr) + menu->vbptr[1];
    return reinterpret_cast<EndDialogFn>(kEndDialog)(element, nullptr, kResultCredits, 0);
}

}  // namespace

S3RE_TEST(MainMenuCredits_MatchOriginal) {
    Compare(ctx, &MainMenu_OnCredits, 1000);
}

S3RE_TEST(MainMenuCredits_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnCredits, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game

// The OK button of the menu message box (Dirk\netdialogs.cpp;
// netdialogs-r17).
//
// Menus::priv::CMessageBox::OnOk (0x00492d40): (sender) ret 4, thiscall,
//   the functor of the OK button. With an input field (+0xd0, a
//   CEditControl): its text (CEditControl::GetText 0x418a10 into a
//   temporary) is assigned to the caller's string (+0xc0) by the inlined
//   assign(x, 0, npos) (the same steps as 0x401d60: share the buffer when
//   its count allows, otherwise copy), then the temporary is destroyed
//   (its inlined _Split, erase(0, npos) and _Tidy(true)). The original's
//   path for "the caller's string is the temporary" is dead. Then the
//   dialog's CScreenElement part (vbptr +4) ends the dialog with result 1
//   (0x416140(1, 0)). EAX = that call's.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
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
// ui/ui_group_children.cpp
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(ui::CEditControl* self, void*, msvc6::String* result);

namespace {

using msvc6::String;

constexpr std::uintptr_t kEditGetText = 0x00418a10;  // CEditControl::GetText (ours)
constexpr std::uintptr_t kEndDialog = 0x00416140;    // CScreenElement member (result, 0): ends the dialog (ours)
constexpr std::uint32_t kResultOk = 1;

}  // namespace

// Purpose: Closes the menu message box with "OK", handing the text typed
// into its input field (if it has one) back to the caller.
void __fastcall CMessageBox_OnOk(CMessageBox* self, void*, std::uintptr_t) {
    if (self->input_field != nullptr) {
        String text;
        self->input_field->GetText(&text);
        msvc6::String_AssignSubstr(self->text, nullptr, &text, 0, msvc6::detail::Npos());
        msvc6::String_Destroy(&text, nullptr);
    }
    self->Element()->PostCommand(kResultOk, 0);
}

using OnOkFn = std::uint32_t(__fastcall*)(CMessageBox* self, void* edx, std::uint32_t sender);
S3RE_HOOK(0x00492d40, CMessageBox_OnOk,decltype(&CMessageBox_OnOk), Original_CMessageBox_OnOk, CMessageBox_OnOk);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in the scene, the input field 0 or a
// scene address, the caller's string a random string in the scene (its
// buffer shared, frozen or not). GetText a stub that builds a random text
// on the fake heap (count 0, shared or frozen, or no buffer); the end call
// a recording stub. Compared: EAX, the scene, the heap and the call log.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kVbTable = 0x40;
constexpr std::size_t kTarget = 0x100;
constexpr std::size_t kTargetBuffer = 0x200;
constexpr std::size_t kEdit = 0x400;

String* __fastcall GetTextStub(std::uintptr_t edit, void*, String* result) {
    scene::Log({static_cast<std::uint32_t>(kEditGetText), scene::Norm(static_cast<std::uint32_t>(edit))});
    test::Rng& rng = scene::Current().rng;
    result->allocator = static_cast<std::uint8_t>(rng.Next32());
    if (rng.Chance(1, 5)) {
        result->ptr = nullptr;
        result->len = 0;
        result->res = 0;
        return result;
    }
    const std::uint32_t length = rng.Chance(1, 6) ? 0 : rng.Below(40);
    const std::uint32_t capacity = length | 31;
    auto* block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(capacity + 2));
    const std::uint32_t pick = rng.Below(6);
    block[0] = pick < 3 ? 0 : pick == 3 ? 0xff : pick == 4 ? 0xfe : static_cast<std::uint8_t>(1 + rng.Below(3));
    for (std::uint32_t i = 0; i < length; ++i) {
        block[1 + i] = static_cast<std::uint8_t>(1 + rng.Below(255));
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

void Compare(test::Context& ctx, OnOkFn ours, int cases) {
    test::ScopedJump getText(kEditGetText, reinterpret_cast<const void*>(&GetTextStub));
    test::ScopedJump endDialog(kEndDialog, reinterpret_cast<const void*>(&EndDialogStub));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + 4, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, static_cast<std::uint32_t>(-0x400 + 4 * static_cast<std::int32_t>(fill.Below(64))));
        scene::Put32(kThis + 0xd0, fill.Chance(1, 4) ? 0 : scene::SceneAt(kEdit));
        scene::Put32(kThis + 0xc0, scene::SceneAt(kTarget));
        scene::PutRandomString(fill, kTarget, kTargetBuffer);
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(initial, options, [&] {
            Original_CMessageBox_OnOk(reinterpret_cast<CMessageBox*>(self), nullptr, sender);
            return 0u;
        });
        const scene::Result b = scene::Run(initial, options, [&] { return scene::Norm(ours(reinterpret_cast<CMessageBox*>(self), nullptr, sender)); });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CMessageBox_OnOk", i)) {
            return;
        }
    }
}

// Wrong: the text copied even when the buffer could be shared.
std::uint32_t __fastcall WrongOnOk(CMessageBox* self, void*, std::uint32_t) {
    if (self->input_field != nullptr) {
        String text;
        S3RE_CALL(kEditGetText, CEditControl_GetText)(self->input_field, nullptr,
                                                      &text);
        msvc6::String_AssignChars(self->text, nullptr, msvc6::detail::CStr(&text), text.len);
        msvc6::String_Destroy(&text, nullptr);
    }
    return self->Element()->PostCommand(kResultOk, 0);
}

}  // namespace

S3RE_TEST(MessageBoxOnOk_MatchOriginal) {
    Compare(ctx, test::AnyFunction(&CMessageBox_OnOk), 1000);
}

S3RE_TEST(MessageBoxOnOk_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnOk, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

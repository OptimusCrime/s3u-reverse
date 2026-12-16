// Menus::priv::CCreateGroupDialog::CCreateGroupDialog (0x0043d9a0;
// Dirk\LobbyDialogs.cpp, r20-part1). thiscall (graphics, owner,
// mostDerived) ret 0xc. EAX = this. The lobby's "create group" dialog:
// three edit lines with captions and three buttons.
//
//   most derived: vbptrs +4 = 0x656f5c, +0x3c = 0x656f54, the virtual base
//     CScreenElement() 0x415610 at +0x534;
//   CDialog(ScaleBy4(50, 40, 150, 90), background GuiImagePointer(0x2001a)
//     0x5fac70 (its result written into the mostDerived argument's slot),
//     not most derived) 0x427850;
//   +0xc0 owner, +0xc4 graphics;
//   three CEditControls 0x418820 (rect by value, "" by value through
//     string(const char*, -1) 0x401a10, most derived 1) at +0xc8
//     ScaleBy4(87, 45, 145, 51), +0x158 (87, 53, 145, 59), +0x1e8 (87, 61,
//     145, 67);
//   three captions CStaticText(&rect, const string& text, 0x24) 0x41c3e0 at
//     +0x278 ScaleBy4(55, 45, 85, 51), +0x2bc (55, 53, 85, 59), +0x300 (55,
//     61, 85, 67), their texts 0x90024..0x90026 (TextAddress 0x5faaa0 (id,
//     -1)) in a local string (empty when there is none; the original
//     copies through two temporaries sharing one buffer), destroyed after
//     (the destructor inlined: _Split 0x4020a0, erase, _Tidy(true));
//   three CTextButtons 0x41b640 (&rect, id, 0, 0x20001, 1): +0x344
//     ScaleBy4(120, 79, 145, 85) 0x90021, +0x3d8 (90, 79, 115, 85)
//     0x90022, +0x46c (55, 79, 80, 85) 0x90023;
//   member functors (vtable 0x656f50): +0x500 {this, 0x43e510}, +0x518
//     {this, 0x43e770}; the vtables (+0 0x656f48, +0x38 0x656f3c, the
//     element 0x656eb8), the vtordisp (displacement - 0x530);
//   the actions: +0x37c (the first button) = &functor 0x500, +0x4a4 (the
//     third) = &functor 0x518; +0x41c = 1 (the second button); +0x10d = 1
//     (the first edit);
//   SetMaxLength 0x418e50 20, 50, 30 and each edit's element slot 6 (1);
//   AddChild 0x416f10: the first two edits' elements, the first two
//     captions, the three buttons' elements (the third edit and caption are
//     not added, as in the original);
//   SetDefaultButton(+0x344) 0x427920, SetCancelButton(+0x3d8) 0x427930.
//
// Differences from the original (docs/todo/known-differences.md): the
// captions' strings take their allocator byte from the low byte of a stack
// address (ours 0; never read); the EH unwinding (funcinfo 0x634a99,
// states 0..0x1f) of a throwing callee is not mirrored.

#include "game/ui/dialog_construct_kit.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_scene_stubs.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {

namespace {

using msvc6::String;

namespace cgd {
S3RE_CODE_CONSTANT std::uint32_t kMember43e510 = S3RE_CODE(0x0043e510, CCreateGroupDialog_OnConfirm);      // functor member (+0x500; probably OK)
S3RE_CODE_CONSTANT std::uint32_t kMember43e770 = S3RE_CODE(0x0043e770, CCreateGroupDialog_OnThirdButton);      // functor member (+0x518)
constexpr std::uint32_t kCaptionIds[] = {0x90024, 0x90025, 0x90026};
constexpr std::uint32_t kMaxLengths[] = {20, 50, 30};
constexpr std::uint32_t kButtonIds[] = {0x90021, 0x90022, 0x90023};
constexpr std::uint32_t kBackground = 0x2001a;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kAllChars = 0xffffffffu;
}  // namespace cgd

// 0x43db92..0x43e013 (per caption): the text in a local string (allocator
// byte `allocator`), the caption built from it, the local destroyed.
void ConstructCaption(CCreateGroupDialog* dialog, ui::CStaticText* control, int k, std::uint8_t allocator,
                      RECT* local) {
    const char* const text = build::As<const char>(dialog->graphics->TextAddress(cgd::kCaptionIds[k], cgd::kAllChars));
    String caption;
    caption.allocator = allocator;
    msvc6::String_Tidy(&caption, nullptr, 0);
    if (text != nullptr) {
        // Through two temporaries: assign(text, n), a copy, the assignment
        // (the caption shares the copy's buffer), the first destroyed inline.
        String first;
        first.allocator = allocator;
        msvc6::String_Tidy(&first, nullptr, 0);
        msvc6::String_AssignChars(&first, nullptr, text, msvc6::detail::Length(text));
        String second;
        second.allocator = allocator;
        msvc6::String_Tidy(&second, nullptr, 0);
        msvc6::String_AssignSubstr(&second, nullptr, &first, 0, cgd::kAllChars);
        msvc6::String_AssignSubstr(&caption, nullptr, &second, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&second, nullptr, 1);
        if (first.ptr != nullptr) {
            msvc6::detail::Release(first.ptr);
        }
        msvc6::detail::Clear(&first);
    }
    const std::uint32_t top = 45 + 8 * static_cast<std::uint32_t>(k);
    control->Construct(build::ScaledRect(local, 55, top, 85, top + 6), &caption, cgd::kTextFlags);
    msvc6::String_Destroy(&caption, nullptr);
}

}  // namespace

// Purpose: Builds the lobby's "create group" dialog: input lines for the
// group's name and description (and its password on the larger view) and
// three buttons: OK, Cancel and the one that switches to the larger view.
s3re::game::CCreateGroupDialog* __fastcall CCreateGroupDialog_Construct(CCreateGroupDialog* dialog, void*, gfx::CGraphicsData* graphics,
                                                       std::uint32_t owner, std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        build::StartMostDerived(dialog, vbtables::kCCreateGroupDialog, vbtables::kCCreateGroupDialog_group);
    }
    // 0x43d9f5..0x43da45: the dialog base with its background.
    RECT local{};
    const std::uint32_t background = build::GuiImage(graphics, cgd::kBackground);
    dialog->ui::CDialog::Construct(*build::ScaledRect(&local, 50, 40, 150, 90), background, 0);
    dialog->owner = owner;
    dialog->graphics = graphics;

    ui::WithElement<ui::CEditControl>* const edits[] = {&dialog->name_edit, &dialog->description_edit,
                                                        &dialog->password_edit};
    ui::CStaticText* const captions[] = {&dialog->name_caption, &dialog->description_caption,
                                         &dialog->password_caption};
    ui::WithElement<ui::CTextButton>* const buttons[] = {&dialog->ok_button, &dialog->cancel_button,
                                                         &dialog->third_button};
    // 0x43da4e..0x43db8d: the three edit lines (an empty string by value each).
    for (std::uint32_t k = 0; k < 3; ++k) {
        String text;
        text.FromChars(texts::kEmpty.c_str(), cgd::kAllChars);
        const std::uint32_t top = 45 + 8 * k;
        build::ConstructEdit(edits[k], *build::ScaledRect(&local, 87, top, 145, top + 6), text);
    }
    // 0x43db92..0x43e013: the captions. Their strings' allocator byte is
    // the low byte of the mostDerived argument's slot, which by then holds
    // a stack address (stored there by 0x43dad2 / 0x43db38); ours 0.
    const std::uint8_t allocator = 0;
    for (int k = 0; k < 3; ++k) {
        ConstructCaption(dialog, captions[k], k, allocator, &local);
    }
    // 0x43e018..0x43e0b3: the buttons.
    static constexpr std::uint32_t kLefts[] = {120, 90, 55};
    for (int k = 0; k < 3; ++k) {
        buttons[k]->ConstructTextId(build::ScaledRect(&local, kLefts[k], 79, kLefts[k] + 25, 85), cgd::kButtonIds[k], 0,
                                    cgd::kButtonStyle, 1);
    }

    // 0x43e0b8..0x43e14b: the functors, the vtables, the actions.
    dialog->ok_functor.Bind(vtables::kCCreateGroupDialog_functor, dialog, cgd::kMember43e510);
    dialog->third_functor.Bind(vtables::kCCreateGroupDialog_functor, dialog, cgd::kMember43e770);
    StoreOwnVtables(dialog, vtables::kCCreateGroupDialog, vtables::kCCreateGroupDialog_group,
                        vtables::kCCreateGroupDialog_element);
    dialog->third_button.click_functor = &dialog->third_functor;
    dialog->ok_button.click_functor = &dialog->ok_functor;
    dialog->cancel_button.command_id = 1;
    dialog->name_edit.ascii_only = 1;

    // 0x43e152..0x43e1c4: the edits' lengths.
    for (int k = 0; k < 3; ++k) {
        edits[k]->SetMaxLength(cgd::kMaxLengths[k]);
        edits[k]->Element()->Virtual().SetFlag1F(1);
    }

    // 0x43e1c7..0x43e29c: the children, the default and cancel buttons.
    dialog->AddChild(dialog->name_edit.Element());
    dialog->AddChild(dialog->description_edit.Element());
    dialog->AddChild(&dialog->name_caption);
    dialog->AddChild(&dialog->description_caption);
    for (auto* const button : buttons) {
        dialog->AddChild(button->Element());
    }
    dialog->SetDefaultButton(build::Address(&dialog->ok_button));
    dialog->SetCancelButton(build::Address(&dialog->cancel_button));
    return dialog;
}

using CreateGroupConstructFn = s3re::game::CCreateGroupDialog*(__fastcall*)(s3re::game::CCreateGroupDialog* self, void* edx, gfx::CGraphicsData* graphics,
                                                           std::uint32_t owner, std::uint32_t mostDerived);

S3RE_HOOK(0x0043d9a0, CCreateGroupDialog_Construct, CreateGroupConstructFn, Original_CCreateGroupDialog_Construct,
          CCreateGroupDialog_Construct);

#if S3RE_WITH_TESTS
// ---- tests: the scene kit (test/scene.h) with the dialog stubs
// (dialog_scene_stubs.h); the string members are ours, on the scene heap.

namespace {

namespace cgd {
S3RE_CODE_CONSTANT std::uint32_t kAddChild = S3RE_CODE(0x00416f10, CScreenGroup_AddChild);          // CScreenGroup::AddChild
constexpr std::int32_t kElementVbPtr = 0x4;
constexpr std::int32_t kGroupPart = 0x38;
constexpr std::int32_t kEdits[] = {0xc8, 0x158, 0x1e8};
constexpr std::int32_t kCaptions[] = {0x278, 0x2bc, 0x300};
constexpr std::int32_t kButtons[] = {0x344, 0x3d8, 0x46c};
constexpr std::int32_t kVtorDispBase = 0x530;
constexpr std::int32_t kVbPtr = 4;        // the controls' vbptr
constexpr std::int32_t kSlotEnable = 6;     // element slot 6 (1): probably enable/show
}  // namespace cgd

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

namespace scene = test::scene;
namespace ds = dialog_stubs;

constexpr std::size_t kThis = 0x400;  // the dialog (0x554 bytes)
constexpr std::size_t kVbTable = 0x100;
constexpr std::size_t kControlVbTables = 0x110;  // 8 bytes each
constexpr std::size_t kGraphicsAt = 0x200;

void ConstructCompare(test::Context& ctx, CreateGroupConstructFn ours, int cases) {
    test::ScopedJump j1(ds::kElementConstruct, reinterpret_cast<const void*>(&ds::ElementStub));
    test::ScopedJump j2(ds::kGuiImage, reinterpret_cast<const void*>(&ds::ImageStub));
    test::ScopedJump j3(ds::kScaleRect, reinterpret_cast<const void*>(&ds::ScaleStub));
    test::ScopedJump j4(ds::kDialogConstruct, reinterpret_cast<const void*>(&ds::DialogStub));
    test::ScopedJump j5(ds::kTextConstructString, reinterpret_cast<const void*>(&ds::TextStringStub));
    test::ScopedJump j6(ds::kButtonConstruct, reinterpret_cast<const void*>(&ds::ButtonStub));
    test::ScopedJump j7(ds::kEditConstruct, reinterpret_cast<const void*>(&ds::EditStub));
    test::ScopedJump j8(ds::kAddChild, reinterpret_cast<const void*>(&ds::AddChildStub));
    test::ScopedJump j9(ds::kSetMaxLength, reinterpret_cast<const void*>(&ds::MaxLengthStub));
    test::ScopedJump j10(ds::kSetDefaultButton, reinterpret_cast<const void*>(&ds::DefaultStub));
    test::ScopedJump j11(ds::kSetCancelButton, reinterpret_cast<const void*>(&ds::CancelStub));
    test::ScopedJump j12(ds::kTextAddress, reinterpret_cast<const void*>(&ds::TextAddressStub));
    scene::ThisSlot(4 * cgd::kSlotEnable, 1);
    ds::g_textStringAllocatorKnown = false;
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + cgd::kElementVbPtr, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, cgd::kVtorDispBase + 4 * fill.Below(16));
        std::size_t table = kControlVbTables;
        for (const std::int32_t control : {cgd::kEdits[0], cgd::kEdits[1], cgd::kEdits[2], cgd::kButtons[0],
                                           cgd::kButtons[1], cgd::kButtons[2]}) {
            ds::VbPtr(kThis + control + cgd::kVbPtr, table, 0x50 + 4 * static_cast<std::int32_t>(fill.Below(4)));
            table += 8;
        }
        scene::PutText(fill, ds::kTextAt);
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t owner = fill.Next32();
        const std::uint32_t mostDerived = fill.Chance(1, 4) ? 0 : 1 + fill.Below(0x300);
        scene::RunOptions options;
        options.seed = fill.Next64();
        auto run = [&](CreateGroupConstructFn fn) {
            return scene::Run(initial, options, [&] {
                return ds::Norm(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                    fn(reinterpret_cast<s3re::game::CCreateGroupDialog*>(scene::SceneAt(kThis)), nullptr, reinterpret_cast<s3re::game::gfx::CGraphicsData*>(scene::SceneAt(kGraphicsAt)), owner, mostDerived))));
            });
        };
        const scene::Result a = run(Original_CCreateGroupDialog_Construct);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CCreateGroupDialog_Construct", i)) {
            break;
        }
    }
    ds::g_textStringAllocatorKnown = true;
}

// Wrong: the third caption is added to the group too.
std::uintptr_t __fastcall WrongConstruct(CCreateGroupDialog* self, void* edx, gfx::CGraphicsData* graphics, std::uint32_t owner,
                                         std::uint32_t mostDerived) {
    CCreateGroupDialog_Construct(self, edx, graphics, owner, mostDerived);
    CallThis(cgd::kAddChild, reinterpret_cast<std::uintptr_t>(self) + cgd::kGroupPart, reinterpret_cast<std::uintptr_t>(self) + cgd::kCaptions[2]);
    return reinterpret_cast<std::uintptr_t>(self);
}

}  // namespace

S3RE_TEST(LobbyCreateGroupDialog_MatchOriginal) {
    ConstructCompare(ctx, &CCreateGroupDialog_Construct, 1500);
}

S3RE_TEST(LobbyCreateGroupDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    ConstructCompare(probe, test::AnyFunction(&WrongConstruct), 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

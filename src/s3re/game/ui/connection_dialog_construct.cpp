// Menus::priv::CConnectionDialog::CConnectionDialog (0x0047bf20;
// Dirk\netdialogs.cpp, r20-part4). thiscall (graphicsData, drawThread, sharedData,
// mostDerived) ret 0x10. EAX = this.
//
//   most derived: vbptrs +4 = 0x657f48, +0x3c = 0x657f40, the virtual base
//     CScreenElement() 0x415610 at +0x224 (flag bit 0, EH state 0);
//   CDialog({0, 0, 800, 600}, background 0x20009, 0) 0x427850; +0xc0 =
//     sharedData (CMenuSharedData), +0xc4 = drawThread, +0xc8 = graphicsData
//     (state 1); CStaticImage +0xcc (ScaleBy4(0, 0, 200, 150), 0x2000a) (2);
//     CStaticText (text id) +0xf0 (ScaleBy4(78, 7, 129, 13), 0x900e4, 0x25)
//     (3); the child pointers +0x134..+0x14c and +0x16c cleared; six
//     functors {vtable, this, member, 0, 0}: CFunctor2 0x657f3c +0x170
//     OnProviderSelected 0x47db90, +0x188 OnGameSelected 0x47ecc0; CFunctor1
//     0x657f34 +0x1a0 OnIdle 0x47e270, +0x1b8 0x47df70, +0x1d0 0x47efd0,
//     +0x1e8 OnJoinGame 0x47f480; the running sessions' vector +0x200
//     (0x499690(10), +0x214 = 0, +0x218 = 5, vtable 0x657384) (4); the
//     vtables (+0 0x657f2c, +0x38 0x657f20, element 0x657e9c, vtordisp
//     displacement - 0x220); SetFontType(7) on +0xf0;
//   on the heap (operator new; a failed one leaves the pointer 0): CListBox
//     0x41ea20 (rect by value, a, 1) +0x144 (32, 30, 98, 55; 0), +0x148 (32,
//     79, 98, 110; 0), +0x14c (114, 79, 180, 110; 4); CTextButtons 0x41b470
//     (rect, &text, 0, 0x20001, 1) +0x134 0x90005 (32, 57, 57, 63), +0x138
//     0x90006 (170, 139, 195, 145), +0x13c 0x90007 (140, 139, 165, 145),
//     +0x140 0x90008 (110, 139, 135, 145); CEditControls 0x418820 (rect,
//     string by value, 1) +0x150 (114, 30, 180, 36; GameConfig::String14's
//     copy), +0x154 (114, 49, 180, 55; ""); CStaticTexts 0x41c3e0 (rect,
//     &text, 0x24) +0x158 0x90009, +0x15c 0x9000a, +0x160 0x9000b, +0x164
//     0x9000c, +0x168 0x9000d, +0x16c 0x90010; each text built as
//     string(string(TextAddress)) (allocator bytes: the low byte of the
//     original's argument slot esp+0x6c at the time), then (bit 1..10 of
//     the frame's flags) destroyed by an inlined erase(0, npos) and _Tidy
//     (the last one by erase 0x407b10 and an inlined release);
//   +0x140's +0x44 = 1; slot 6 (Show) with 1 on the elements of +0x154 and
//     +0x150, SetMaxLength(32) on +0x150, slot 6 on +0x144, +0x148, +0x14c;
//     the controls' functors (+0x144's / +0x148's +0xb4, +0x148's +8, the
//     buttons' +0x38); AddChild 0x416f10 of +0xcc, +0xf0, the elements of
//     +0x144, +0x134, +0x148, +0x14c, +0x138, +0x13c, +0x140, the static
//     texts +0x158..+0x164, +0x16c, the element of +0x150;
//   under the shared data's lock (CLock 0x60da00 on GetLock 0x4672d0;
//     state 82): its +0xc = 1 while +8 is 0; +0x154's text = shared +0xbc;
//     PulseEvent on the events [[shared]+8] and [[shared+4]+8], each failure
//     reported by ThrowWin32Error 0x610de0 ("PulseEvent (hHandle)",
//     "Win32\synchronize.ipp", 289, GetLastError, an empty string; flags
//     0x800 / 0x1000).
// The local strings' allocator bytes are never read; ours are 0.
// Unwinding (funcinfo 0x677950, 89 states): the lock, the local strings, the
// memory of a control whose constructor threw, the members in reverse order,
// the CDialog part and (most derived) the element, as the C++ compiler does
// for ours. The controls already on the heap stay there.

#include "game/ui/connection_dialog_methods.h"
#include "game/call.h"
#include "game/framework/critical_section.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/texts.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

namespace build = ui::build;

constexpr std::uint32_t kBackgroundImage = 0x20009;
constexpr std::uint32_t kPicture = 0x2000a;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kTitleText = 0x900e4;  // raw-ok: a text id
constexpr std::uint32_t kTitleFont = 0x25;
constexpr std::uint32_t kFont = 0x24;
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kPlayerListFlags = 4;
constexpr std::uint32_t kCancelResult = 1;
constexpr std::uint32_t kNameLength = 32;
constexpr RECT kScreen{0, 0, 800, 600};

// A button or label with one of the game's texts; null without memory.
ui::CTextButton* NewButton(gfx::CGraphicsData* graphics, std::uint32_t textId, RECT place) {
    return new ui::CTextButton(Place{place}, TextCopy(graphics->TextAddress(textId, kAnyVariant)).get(), 0,
                               kButtonStyle);
}
ui::CStaticText* NewLabel(gfx::CGraphicsData* graphics, std::uint32_t textId, RECT place) {
    return new ui::CStaticText(Place{place}, TextCopy(graphics->TextAddress(textId, kAnyVariant)).get(), kFont);
}

// 0x47d5d4: under the shared data's lock: a net thread that does nothing yet
// is asked to become idle, the address text is taken over, and both of the
// net thread's events are pulsed.
void WakeNetThread(CConnectionDialog* dialog) {
    MenuSharedData* const shared = dialog->shared;
    const GameLock lock(shared->GetLock());
    if (shared->net_state == static_cast<std::int32_t>(MenuNetState::kNone)) {
        shared->requested_state = static_cast<std::int32_t>(MenuNetState::kIdle);
    }
    dialog->address_edit->SetText(&shared->text_bc);
    shared->net_to_event->Pulse();
    shared->net_from_event->Pulse();
}

}  // namespace

CConnectionDialog::CConnectionDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                     MenuSharedData* sharedData)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCConnectionDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCConnectionDialog))),
      CDialog(kScreen, build::GuiImage(graphicsData, kBackgroundImage)),
      shared(sharedData),
      draw_thread(drawThread),
      graphics(graphicsData),
      background(Place{Scaled(0, 0, 200, 150)}, kPicture),
      title(Place{Scaled(78, 7, 129, 13)}, kTitleText, kTitleFont),
      search_button(nullptr),
      new_game_button(nullptr),
      join_button(nullptr),
      cancel_button(nullptr),
      provider_list(nullptr),
      game_list(nullptr),
      player_list(nullptr),
      status_text(nullptr),
      provider_functor(this, S3RE_CALL(0x0047db90, CConnectionDialog_OnProviderSelected)),
      game_functor(this, S3RE_CALL(0x0047ecc0, CConnectionDialog_OnGameSelected)),
      idle_functor(this, S3RE_CALL(0x0047e270, CConnectionDialog_OnIdle)),
      search_functor(this, S3RE_CALL(0x0047df70, CConnectionDialog_OnSearchGames)),
      new_game_functor(this, S3RE_CALL(0x0047efd0, CConnectionDialog_OnNewGame)),
      join_functor(this, S3RE_CALL(0x0047f480, CConnectionDialog_OnJoinGame)) {
    S3RE_PART_FUNCTION("@CConnectionDialog_ConstructPart@24");
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCConnectionDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCConnectionDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCConnectionDialog_element);
    title.SetFontType(7);

    // 0x47c194: the children on the heap.
    provider_list = new ui::CListBox(Scaled(32, 30, 98, 55), 0);
    search_button = NewButton(graphics, 0x90005, Scaled(32, 57, 57, 63));
    game_list = new ui::CListBox(Scaled(32, 79, 98, 110), 0);
    player_list = new ui::CListBox(Scaled(114, 79, 180, 110), kPlayerListFlags);
    new_game_button = NewButton(graphics, 0x90006, Scaled(170, 139, 195, 145));
    join_button = NewButton(graphics, 0x90007, Scaled(140, 139, 165, 145));
    cancel_button = NewButton(graphics, 0x90008, Scaled(110, 139, 135, 145));
    name_edit = new ui::CEditControl(Scaled(114, 30, 180, 36),
                                     StringCopy(build::As<const msvc6::String>(g_config.get().String14())).get());
    address_edit = new ui::CEditControl(Scaled(114, 49, 180, 55), &kNoCaption);
    captions[0] = NewLabel(graphics, 0x90009, Scaled(32, 22, 98, 28));
    captions[1] = NewLabel(graphics, 0x9000a, Scaled(32, 71, 98, 77));
    captions[2] = NewLabel(graphics, 0x9000b, Scaled(114, 71, 180, 77));
    captions[3] = NewLabel(graphics, 0x9000c, Scaled(114, 22, 180, 28));
    address_label = NewLabel(graphics, 0x9000d, Scaled(114, 41, 180, 47));
    status_text = NewLabel(graphics, 0x90010, Scaled(32, 123, 98, 129));

    // 0x47d37c: the children's settings.
    cancel_button->command_id = kCancelResult;
    address_edit->Element()->SetFlag1F(1);
    name_edit->Element()->SetFlag1F(1);
    name_edit->SetMaxLength(kNameLength);
    provider_list->Element()->SetFlag1F(1);
    game_list->Element()->SetFlag1F(1);
    player_list->Element()->SetFlag1F(1);
    provider_list->listener = &provider_functor;
    game_list->listener = &game_functor;
    game_list->timer_functor = &idle_functor;
    search_button->click_functor = &search_functor;
    new_game_button->click_functor = &new_game_functor;
    join_button->click_functor = &join_functor;

    // 0x47d474: the group's children.
    CScreenGroup::AddChild(&background);
    CScreenGroup::AddChild(&title);
    CScreenGroup::AddChild(provider_list->Element());
    CScreenGroup::AddChild(search_button->Element());
    CScreenGroup::AddChild(game_list->Element());
    CScreenGroup::AddChild(player_list->Element());
    CScreenGroup::AddChild(new_game_button->Element());
    CScreenGroup::AddChild(join_button->Element());
    CScreenGroup::AddChild(cancel_button->Element());
    for (ui::CStaticText* const caption : captions) {
        CScreenGroup::AddChild(caption);
    }
    CScreenGroup::AddChild(status_text);
    CScreenGroup::AddChild(name_edit->Element());
    WakeNetThread(this);
}

extern "C" CConnectionDialog* __fastcall CConnectionDialog_ConstructPart(CConnectionDialog* self, void* edx,
                                                                         gfx::CGraphicsData* graphicsData,
                                                                         menus::CDrawThread* drawThread,
                                                                         MenuSharedData* sharedData,
                                                                         std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the multiplayer connection screen: the provider, game and
// player lists, the join / create / back buttons, the name and address
// fields and their captions; then signals the network side through the
// shared data's events.
CConnectionDialog* __fastcall CConnectionDialog_Construct(CConnectionDialog* dialog, void*, gfx::CGraphicsData* graphicsData,
                                                          menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                                                          std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CConnectionDialog_ConstructPart(dialog, nullptr, graphicsData, drawThread, sharedData, mostDerived);
    });
}

S3RE_HOOK(0x0047bf20, CConnectionDialog_Construct, decltype(&CConnectionDialog_Construct),
          Original_CConnectionDialog_Construct, CConnectionDialog_Construct);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/built_dialog_test_kit.h): the bases, the members and the
// controls on the heap are built for real, now and then without memory for
// the labels (the other controls are used without a check). The lock is
// recorded, PulseEvent (failing at random) and GetLastError are patched;
// ThrowWin32Error returns.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;

constexpr std::size_t kGraphics = 0x0100;  // the graphics data and the draw thread (only passed on)
constexpr std::size_t kConfigName = 0x0120;
constexpr std::size_t kEvents = 0x0140;
constexpr std::size_t kSharedData = 0x0600;

msvc6::String* ConfigName() { return reinterpret_cast<msvc6::String*>(kit::Current().base + kConfigName); }
msvc6::String* __fastcall ConfigNameStub(std::uint32_t self, void*) {
    kit::Record(0x00412120, self, nullptr, 0);
    return ConfigName();
}

int __stdcall PulseEventStub(void* handle) {
    const auto value = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(handle));
    return static_cast<int>(kit::Record(0x6550d4, 0, &value, 1));  // raw-ok: the import slot as the id
}
std::uint32_t __stdcall GetLastErrorStub() {
    return kit::Record(0x6550e8, 0, nullptr, 0);  // raw-ok: the import slot as the id
}
std::uint32_t __fastcall ThrowStub(const char* expression, const char* file, std::uint32_t line, std::uint32_t code,
                                   const msvc6::String* location) {
    const std::uint32_t values[4] = {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(expression)),
                                     static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(file)), line, code};
    kit::Record(0x00610de0, 0, values, 4, false);
    return kit::RecordText(0x00610de0, 0, *location);
}
// (~CLock never throws: the planned exception comes at another call)
std::uint32_t __fastcall UnlockStub(std::uint32_t self, void*) {
    const int throwAt = kit::g_dialogRun.throwAt;
    kit::g_dialogRun.throwAt = -1;
    const std::uint32_t result = kit::Record(0x0060da20, self, nullptr, 0);
    kit::g_dialogRun.throwAt = throwAt;
    return result;
}

void Compare(test::Context& ctx, decltype(&CConnectionDialog_Construct) ours, int cases) {
    const kit::ListBoxFontStubs font;
    kit::Stubs stubs;
    stubs.This<0x004672d0, 0>()   // CMenuSharedData::GetLock
        .This<0x0060da00, 1>();   // Win32::CLock::CLock
    const test::ScopedJump name(0x00412120, reinterpret_cast<const void*>(&ConfigNameStub));
    const test::ScopedJump unlock(0x0060da20, reinterpret_cast<const void*>(&UnlockStub));
    const test::ScopedJump thrower(0x00610de0, reinterpret_cast<const void*>(&ThrowStub));
    const void* const pulse = reinterpret_cast<const void*>(&PulseEventStub);
    const void* const lastError = reinterpret_cast<const void*>(&GetLastErrorStub);
    test::PatchBytes(g_importPulseEvent.address(), &pulse, sizeof(pulse));
    test::PatchBytes(g_importGetLastError.address(), &lastError, sizeof(lastError));
    const auto with = [](decltype(&CConnectionDialog_Construct) fn) {
        return [fn](CConnectionDialog* dialog, test::Rng& r, std::uint32_t mostDerived) {
            const std::uintptr_t base = kit::Current().base;
            auto* const buffer = reinterpret_cast<std::uint8_t*>(base);
            kit::MakeString(r, buffer, *ConfigName(), 0);
            auto* const shared = reinterpret_cast<MenuSharedData*>(base + kSharedData);
            kit::MakeString(r, buffer, shared->text_bc, 1);
            shared->net_to_event = reinterpret_cast<framework::CEvent*>(base + kEvents);
            shared->net_from_event = reinterpret_cast<framework::CEvent*>(base + kEvents + 0x10);
            if (r.Chance(1, 2)) {
                shared->net_state = 0;
            }
            if (r.Chance(1, 8)) {
                kit::g_dialogRun.failingSize = sizeof(ui::CStaticText);
            }
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(base + kGraphics),
                      reinterpret_cast<menus::CDrawThread*>(base + kGraphics + 0x10), shared, mostDerived);
        };
    };
    kit::CompareDialogConstructors<CConnectionDialog>(
        ctx, "CConnectionDialog", cases, 110, vbtables::kCConnectionDialog, vbtables::kCConnectionDialog_group,
        with(Original_CConnectionDialog_Construct), with(ours),
        [](CConnectionDialog* dialog) {
            // The labels' allocator bytes: the low byte of a stack address.
            dialog->title.text.allocator = 0;
            for (ui::CStaticText* const label :
                 {dialog->captions[0], dialog->captions[1], dialog->captions[2], dialog->captions[3],
                  dialog->address_label, dialog->status_text,
                  reinterpret_cast<ui::CStaticText*>(kit::g_dialogRun.lastLabel)}) {
                if (kit::InBuffer(label)) {
                    label->text.allocator = 0;
                }
            }
        });
    test::UnpatchBytes(g_importGetLastError.address());
    test::UnpatchBytes(g_importPulseEvent.address());
}

// Wrong: the cancel button's result not set.
CConnectionDialog* __fastcall WrongConstruct(CConnectionDialog* self, void* edx, gfx::CGraphicsData* graphicsData,
                                             menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                                             std::uint32_t mostDerived) {
    CConnectionDialog* const result =
        CConnectionDialog_Construct(self, edx, graphicsData, drawThread, sharedData, mostDerived);
    self->cancel_button->command_id = 0;
    return result;
}

}  // namespace

S3RE_TEST(ConnectionDialogConstruct_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CConnectionDialog_Construct, 1500);
    S3RE_EXPECT(kit::g_dialogsThrown > 100);
}

S3RE_TEST(ConnectionDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

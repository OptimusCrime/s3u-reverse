// Menus::priv::CGameSetupDialog::OnGameTypeButton (0x004871f0;
// Dirk\netdialogs.cpp; a start Ghidra missed, wip/b1-part3:
// re/extra_functions.tsv). thiscall (sender) ret 4: the functor of four
// buttons of the game setup dialog (the team setup choices).
//
// While updating (+0x3250): AL = the flag (the rest of EAX the caller's).
// Otherwise ReadControls 0x488ac0, then by sender (control elements with
// the null check on the control's address):
// - +0x115c: setup 2 / variant 4 (+0x31b8 / +0x31bc), +0x31e2 = 0,
//   ApplyTeamSetup 0x48a150; then the other comparisons still run;
// - +0x13ac (the goods objective's button): value = the minutes +0x31e4 as "%i"
//   (sprintf 0x61f27e; the string built inline: _Tidy(false),
//   string(const char*) 0x407a50, string(x, 0, -1) 0x4078a0,
//   assign_substr(x, 0, npos) 0x401d60, the temporaries _Tidy(true)); the
//   question 0x90174 (TextAddress 0x5faaa0 on +0xc8, (id, -1); null: an
//   empty string) built the same way; ShowMessageBox3 0x496f20 on +0xc0
//   (&question, &value, 5) lets the player edit the value; the question
//   erased (0x407b10) and _Tidy(true); +0x31e4 = atoi 0x61f39d (value, or
//   "" without a buffer); outside 15..120 it becomes 60 and the text
//   0x90175 is shown (ShowMessageBox 0x496d50 (&text, 1)); then setup 2 /
//   variant 0, or variant 4 with B[0] = B[1] = 0 when there are two teams
//   (+0x31c8) of equal size (A[0] == A[1]; PtrVector::IndexCheck
//   0x428ee0); ApplyTeamSetup; +0x31c4 = +0x31c5 = 0, +0x31e2 = 1; value
//   erased and released inline (as _Tidy(true));
// - +0x11f0: setup 1 / variant 0, +0x31e2 = 0, ApplyTeamSetup;
// - +0x1284: setup 2 / variant 0, or variant 4 with B[0] = B[1] = 0 when
//   there are two teams of equal size of at least 2 players (the inline
//   index checks growing with resize_437fe0); ApplyTeamSetup; +0x31c4 =
//   +0x31c5 = 1, +0x31e2 = 0.
// Then UpdateControls 0x488dc0 (EAX = its).
// The strings' allocator bytes are uninitialized frame bytes (ours 0).
// Unwinding (funcinfo 0x678fb8): value, the question / message and their
// temporaries (_Tidy_free 0x401d20 while being built or destroyed,
// ~string 0x401b60 when complete).

#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/game_setup_inline_index.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
void __cdecl Crt_sprintf();
// msvc6/crt_misc.cpp
std::int32_t __cdecl Crt_atoi(const char* text);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/graphics_helpers.cpp
// ui/game_setup_apply_teams.cpp
// ui/game_setup_read_controls.cpp
// ui/game_setup_update_controls.cpp
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, std::uint32_t a, std::uint32_t c);
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox3(menus::CDrawThread* self, void*, std::uint32_t a, std::uint32_t b,
                                                        std::uint32_t c);

namespace {

using namespace ui::dialog;
using msvc6::String;
using ui::setup::Grow;
using ui::setup::InlineAt;
using watcom::PtrVector;

constexpr std::uintptr_t kReadControls = 0x00488ac0;     // CGameSetupDialog::ReadControls
constexpr std::uintptr_t kApplyTeamSetup = 0x0048a150;   // CGameSetupDialog::ApplyTeamSetup
constexpr std::uintptr_t kUpdateControls = 0x00488dc0;   // CGameSetupDialog::UpdateControls
constexpr std::uintptr_t kSprintf = 0x0061f27e;          // sprintf
constexpr std::uintptr_t kAtoi = 0x0061f39d;             // atoi
constexpr std::uintptr_t kTextAddress = 0x005faaa0;      // CGraphicsData::TextAddress
S3RE_CODE_CONSTANT std::uintptr_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);   // Menus::CDrawThread::ShowMessageBox
S3RE_CODE_CONSTANT std::uintptr_t kShowMessageBox3 = S3RE_CODE(0x00496f20, MenuDrawThread_ShowMessageBox3);  // Menus::CDrawThread::ShowMessageBox3

constexpr std::size_t kFixedSetupButton = 0x115c;  // setup 2 / variant 4 at once
constexpr std::size_t kGoodsObjectiveButton = 0x13ac;
constexpr std::size_t kDuelButton = 0x11f0;       // setup 1 / variant 0
constexpr std::size_t kClanButton = 0x1284;
constexpr std::size_t kTeamCount = 0x31c8;
constexpr std::size_t kNgoMinutes = 0x31e4;  // the goods objective's time-out
constexpr std::size_t kVectorA = 0x31e8;
constexpr std::size_t kVectorB = 0x3204;
constexpr std::size_t kUpdating = 0x3250;

constexpr std::uint32_t kSetupTeams = 1;
constexpr std::uint32_t kSetupFixed = 2;
constexpr std::uint32_t kVariantPairs = 4;  // the variant chosen for two equal teams
constexpr std::uint32_t kTextNgoQuestion = 0x90174;  // raw-ok: a text id
constexpr std::uint32_t kTextNgoRange = 0x90175;     // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::uint32_t kAllChars = 0xffffffffu;  // the literal -1 of the inlined copy
constexpr std::uint32_t kAskValue = 5;            // ShowMessageBox3's kind: probably a value input
constexpr std::uint32_t kMessageBoxOk = 1;
constexpr std::int32_t kMinMinutes = 15;
constexpr std::int32_t kMaxMinutes = 120;
constexpr std::uint32_t kDefaultMinutes = 60;
constexpr std::uint32_t kPairTeams = 2;
constexpr std::int32_t kMinPairSize = 2;
constexpr std::size_t kFormatBytes = 0xd0;  // the original's sprintf buffer

PtrVector* Vector(std::uintptr_t self, std::size_t offset) { return reinterpret_cast<PtrVector*>(self + offset); }

std::uint32_t& At(PtrVector* v, std::int32_t index) {
    const std::uint32_t i = v->Index(index);
    return v->data[i];
}

void TidyFree(String* s) { s->TidyFree(); }

// s (empty, freed by the caller's frame) = string(string(text), 0, -1):
// the temporaries freed by _Tidy_free when this throws.
void AssignViaCopies(String* s, const char* text) {
    const std::uint8_t allocator = 0;  // uninitialized frame bytes in the original
    String held;
    msvc6::String_FromText(&held, nullptr, text, &allocator);
    __try {
        String copy;
        msvc6::String_FromSubstr(&copy, nullptr, &held, 0, kAllChars, &allocator);
        __try {
            msvc6::String_AssignSubstr(s, nullptr, &copy, 0, g_stringNpos.get());
            msvc6::String_Tidy(&copy, nullptr, 1);
            msvc6::String_Tidy(&held, nullptr, 1);
        } __finally {
            if (AbnormalTermination()) {
                TidyFree(&copy);
            }
        }
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(&held);
        }
    }
}

void StartEmpty(String* s) {
    s->allocator = 0;
    msvc6::String_Tidy(s, nullptr, 0);
}

// A game text in a message box (the question with the value, or a plain
// message): built, shown, erased and freed with the original's states.
void ShowText(CGameSetupDialog* self, std::uint32_t textId, String* value) {
    const char* text = reinterpret_cast<const char*>(
        self->graphics->TextAddress(textId, kAnyRace));
    String message;
    StartEmpty(&message);
    __try {
        if (text != nullptr) {
            AssignViaCopies(&message, text);
        }
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(&message);
        }
    }
    __try {
        if (value != nullptr) {
            CallThis(S3RE_CALL(kShowMessageBox3, MenuDrawThread_ShowMessageBox3), static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->draw_thread)), &message,
                     value, kAskValue);
        } else {
            CallThis(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox), static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->draw_thread)), &message,
                     kMessageBoxOk);
        }
    } __finally {
        if (AbnormalTermination()) {
            message.Destroy();
        }
    }
    __try {
        msvc6::String_Erase(&message, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(&message);
        }
    }
    msvc6::String_Tidy(&message, nullptr, 1);
}

void SetSetup(CGameSetupDialog* self, std::uint32_t setup, std::uint32_t variant) {
    self->team_setup = setup;
    self->team_variant = variant;
}

// The goods objective's team setup (0x487510..0x4875b6).
void ChooseGoodsObjectiveTeams(CGameSetupDialog* self) {
    if (static_cast<std::uint32_t>(self->team_count) != kPairTeams) {
        SetSetup(self, kSetupFixed, 0);
        return;
    }
    PtrVector* a = Vector(reinterpret_cast<std::uintptr_t>(self), kVectorA);
    const std::uint32_t* first = &At(a, 0);
    const std::uint32_t second = At(a, 1);  // the first entry is read after this check, as in the original
    if (*first != second) {
        SetSetup(self, kSetupFixed, 0);
        return;
    }
    PtrVector* b = Vector(reinterpret_cast<std::uintptr_t>(self), kVectorB);
    At(b, 0) = 0;
    At(b, 1) = 0;
    SetSetup(self, kSetupFixed, kVariantPairs);
}

// The goods objective's button (0x487294..0x48762a), while `value` is live.
void AskNgoMinutes(CGameSetupDialog* self, String* value) {
    ShowText(self, kTextNgoQuestion, value);
    const char* digits = value->ptr != nullptr ? value->ptr : reinterpret_cast<const char*>(g_stringNullBuffer.address());
    const std::uint32_t minutes = CallCdecl(S3RE_CALL(kAtoi, msvc6::Crt_atoi), digits);
    self->ngo_minutes = minutes;
    if (static_cast<std::int32_t>(minutes) < kMinMinutes || static_cast<std::int32_t>(minutes) > kMaxMinutes) {
        self->ngo_minutes = kDefaultMinutes;
        ShowText(self, kTextNgoRange, nullptr);
    }
    ChooseGoodsObjectiveTeams(self);
    reinterpret_cast<CGameSetupDialog*>(reinterpret_cast<std::uintptr_t>(self))->ApplyTeamSetup();
    self->ladder = 0;
    self->by_clan = 0;
    self->goods_objective = 1;
}

void OnGoodsObjective(CGameSetupDialog* self) {
    char number[kFormatBytes];
    CallCdecl(S3RE_CALL(kSprintf, msvc6::Crt_sprintf), number, texts::kIntFormat.c_str(), self->ngo_minutes);
    String value;
    StartEmpty(&value);
    __try {
        AssignViaCopies(&value, number);
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(&value);
        }
    }
    __try {
        AskNgoMinutes(self, &value);
    } __finally {
        if (AbnormalTermination()) {
            value.Destroy();
        }
    }
    __try {
        msvc6::String_Erase(&value, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(&value);
        }
    }
    msvc6::String_Tidy(&value, nullptr, 1);  // released inline in the original, the same steps
}

// Two equal teams of at least two players (0x4876b3..0x487851).
void OnEvenTeams(CGameSetupDialog* self) {
    if (static_cast<std::uint32_t>(self->team_count) != kPairTeams) {
        SetSetup(self, kSetupFixed, 0);
    } else {
        PtrVector* a = Vector(reinterpret_cast<std::uintptr_t>(self), kVectorA);
        const std::uint32_t* first = &At(a, 0);
        bool pairs = false;
        const std::uint32_t second = InlineAt(a, 1, Grow::kResizeClamp);  // read before the first, as in the original
        if (*first == second &&
            static_cast<std::int32_t>(InlineAt(a, 0, Grow::kResizeClamp)) >= kMinPairSize) {
            PtrVector* b = Vector(reinterpret_cast<std::uintptr_t>(self), kVectorB);
            InlineAt(b, 0, Grow::kResizeClamp) = 0;
            InlineAt(b, 1, Grow::kResizeClamp) = 0;
            SetSetup(self, kSetupFixed, kVariantPairs);
            pairs = true;
        }
        if (!pairs) {
            SetSetup(self, kSetupFixed, 0);
        }
    }
    reinterpret_cast<CGameSetupDialog*>(reinterpret_cast<std::uintptr_t>(self))->ApplyTeamSetup();
    self->ladder = 1;
    self->by_clan = 1;
    self->goods_objective = 0;
}

bool IsSender(std::uintptr_t self, std::size_t control, std::uint32_t sender) {
    return sender == static_cast<std::uint32_t>(ElementOf(self, control));
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_OnGameTypeButton(CGameSetupDialog* self, void* edx, std::uint32_t sender);
using OnGameTypeButtonFn = decltype(&CGameSetupDialog_OnGameTypeButton);

S3RE_HOOK(0x004871f0, CGameSetupDialog_OnGameTypeButton, OnGameTypeButtonFn, Original_CGameSetupDialog_OnGameTypeButton,
          CGameSetupDialog_OnGameTypeButton);

// Purpose: One of the team setup buttons of the game setup dialog: sets
// the chosen setup; the goods objective's button first asks for its
// minutes (15..120), even teams only become pairs when both teams are
// equal.
std::uint32_t __fastcall CGameSetupDialog_OnGameTypeButton(CGameSetupDialog* self, void*, std::uint32_t sender) {
    const std::uint8_t updating = self->updating;
    if (updating != 0) {
        return updating;  // AL; the rest of EAX is the caller's in the original
    }
    self->ReadControls();
    if (IsSender(reinterpret_cast<std::uintptr_t>(self), kFixedSetupButton, sender)) {
        SetSetup(self, kSetupFixed, kVariantPairs);
        self->goods_objective = 0;
        self->ApplyTeamSetup();
    }
    if (IsSender(reinterpret_cast<std::uintptr_t>(self), kGoodsObjectiveButton, sender)) {
        OnGoodsObjective(self);
    } else if (IsSender(reinterpret_cast<std::uintptr_t>(self), kDuelButton, sender)) {
        SetSetup(self, kSetupTeams, 0);
        self->goods_objective = 0;
        self->ApplyTeamSetup();
    } else if (IsSender(reinterpret_cast<std::uintptr_t>(self), kClanButton, sender)) {
        OnEvenTeams(self);
    }
    return self->UpdateControls();
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog's fields in
// the scene, the four buttons' vbptrs leading to scene elements (the
// sender one of them or random), the vectors A and B with blocks in the
// scene (sometimes empty or without capacity; vtable the scene's fake one),
// A's first entries equal now and then, the team count 2 mostly.
// Recording stubs: ReadControls, ApplyTeamSetup, UpdateControls,
// TextAddress (null, "" or a scene text), ShowMessageBox (by contents),
// ShowMessageBox3 (both strings by contents; it puts a random number text
// into the value), NoOp; any stub may throw a game exception. sprintf,
// atoi, the string code and the vector functions run for real (the fake
// heap). Compared: EAX (its low byte while updating), the scene, the heap
// and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kBlockA = 0x3600;
constexpr std::size_t kBlockB = 0x3700;
constexpr std::size_t kVbTables = 0x3800;
constexpr std::size_t kElements = 0x3900;
constexpr std::size_t kText = 0x3c00;

void PutVector(test::Rng& fill, std::size_t at, std::size_t block) {
    scene::Put32(at, scene::ThisVtableAddress());
    const std::uint32_t capacity = fill.Chance(1, 6) ? 0 : fill.Below(4);
    scene::Put32(at + 8, scene::SceneAt(block));
    scene::Put32(at + 0xc, capacity);
    scene::Put32(at + 0x10, fill.Below(capacity + 1));
    scene::Put32(at + 0x14, fill.Chance(1, 6) ? 0 : fill.Below(capacity + 1));
    scene::Put32(at + 0x18, fill.Below(3));
    for (std::size_t k = 0; k < 4; ++k) {
        scene::Put32(block + 4 * k, fill.Below(4));
    }
}

void Compare(test::Context& ctx, OnGameTypeButtonFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kReadControls, 0>().This<kApplyTeamSetup, 0>().This<kUpdateControls, 0>();
    stubs.This<kTextAddress, 2>().This<kShowMessageBox, 2>().This<kShowMessageBox3, 3>();
    stubs.This<ui::setup::kVectorError, 0>();
    dt::Ctl().stringArgs[kShowMessageBox] = 1;
    dt::Ctl().stringArgs[kShowMessageBox3] = 3;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kTextAddress) {
            const std::uint32_t pick = rng.Below(4);
            *eax = pick == 0 ? 0 : pick == 1 ? texts::kEmpty.address() : scene::SceneAt(kText);
        } else if (id == kShowMessageBox3 && rng.Chance(3, 4)) {
            char digits[16];
            const int length = std::snprintf(digits, sizeof(digits), "%d%s",
                                             static_cast<int>(rng.Below(160)) - 10, rng.Chance(1, 5) ? "x" : "");
            msvc6::String_AssignChars(reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[1])), nullptr,
                                      digits, static_cast<std::uint32_t>(length));
        }
        return true;
    };
    scene::ThisSlot(4, 1);
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        s[kThis + kUpdating] = fill.Chance(1, 8) ? static_cast<std::uint8_t>(1 + fill.Below(255)) : 0;
        scene::Put32(kThis + kTeamCount, fill.Chance(3, 4) ? kPairTeams : fill.Below(4));
        scene::Put32(kThis + kNgoMinutes, fill.Chance(1, 4) ? fill.Next32() : fill.Below(200));
        PutVector(fill, kThis + kVectorA, kBlockA);
        PutVector(fill, kThis + kVectorB, kBlockB);
        if (fill.Chance(1, 2)) {
            scene::Put32(kBlockA + 4, scene::Get32(kBlockA));
        }
        const std::uint32_t length = fill.Below(30);
        for (std::uint32_t k = 0; k < length; ++k) {
            s[kText + k] = static_cast<std::uint8_t>('a' + fill.Below(26));
        }
        s[kText + length] = 0;
        const std::size_t controls[] = {kFixedSetupButton, kGoodsObjectiveButton, kDuelButton, kClanButton};
        std::uint32_t elements[4];
        for (int k = 0; k < 4; ++k) {
            const std::size_t table = kVbTables + 8 * k;
            const std::size_t vbptr = kThis + controls[k] + 4;
            scene::Put32(vbptr, scene::SceneAt(table));
            scene::Put32(table + 4, static_cast<std::uint32_t>(kElements + 0x40 * k - vbptr));
            elements[k] = scene::SceneAt(kElements + 0x40 * k);
        }
        std::memcpy(initial, s, sizeof(initial));
        auto* self = reinterpret_cast<CGameSetupDialog*>(scene::SceneAt(kThis));
        const std::uint32_t sender = fill.Chance(1, 8) ? fill.Next32() : elements[fill.Below(4)];
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 6) ? static_cast<int>(fill.Below(6)) : -1;
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(8)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt, [&] {
            return Original_CGameSetupDialog_OnGameTypeButton(self, nullptr, sender);
        });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, sender); });
        const std::uint32_t mask = s[kThis + kUpdating] != 0 ? 0xffu : 0xffffffffu;
        if (!scene::Same(ctx, r1, r2, mask, "OnGameTypeButton", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
}

// Wrong: the minutes are clamped to 15..120 instead of reset to 60.
std::uint32_t __fastcall WrongOnGameTypeButton(std::uintptr_t self, void* edx, std::uint32_t sender) {
    const std::uint32_t result = CGameSetupDialog_OnGameTypeButton(reinterpret_cast<CGameSetupDialog*>(self), edx, sender);
    if (Byte(self, kUpdating) == 0 && IsSender(self, kGoodsObjectiveButton, sender) &&
        Field(self, kNgoMinutes) == kDefaultMinutes) {
        Field(self, kNgoMinutes) = kMaxMinutes;
    }
    return result;
}

}  // namespace

S3RE_TEST(GameSetupTypeButton_MatchOriginal) {
    Compare(ctx, &CGameSetupDialog_OnGameTypeButton, 4000);
}

S3RE_TEST(GameSetupTypeButton_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, reinterpret_cast<OnGameTypeButtonFn>(&WrongOnGameTypeButton), 600);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

// Menus::priv::CGameSetupDialog::OnLadderButton (0x004871f0;
// Dirk\netdialogs.cpp; a start Ghidra missed, wip/b1-part3:
// re/extra_functions.tsv). thiscall (sender) ret 4: the functor of four
// buttons of the game setup dialog (the team setup choices).
//
// While updating (+0x3250): AL = the flag (the rest of EAX the caller's).
// Otherwise ReadControls 0x488ac0, then by sender (control elements with
// the null check on the control's address):
// - +0x115c: setup 2 / variant 4 (+0x31b8 / +0x31bc), +0x31e2 = 0,
//   ApplyTeamSetup 0x48a150; then the other comparisons still run;
// - +0x13ac (the ladder button): value = the minutes +0x31e4 as "%i"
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
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Index(PtrVector* self, void*, std::int32_t index);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/game_setup_apply_teams.cpp
std::uint32_t __fastcall CGameSetupDialog_ApplyTeamSetup(std::uintptr_t self, void*);
// ui/game_setup_read_controls.cpp
std::uint32_t __fastcall CGameSetupDialog_ReadControls(std::uintptr_t self, void*);
// ui/game_setup_update_controls.cpp
std::uint32_t __fastcall CGameSetupDialog_UpdateControls(std::uintptr_t self, void*);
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
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;       // watcom::PtrVector::IndexCheck
constexpr std::uintptr_t kSprintf = 0x0061f27e;          // sprintf
constexpr std::uintptr_t kAtoi = 0x0061f39d;             // atoi
constexpr std::uintptr_t kTextAddress = 0x005faaa0;      // CGraphicsData::TextAddress
S3RE_CODE_CONSTANT std::uintptr_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);   // Menus::CDrawThread::ShowMessageBox
S3RE_CODE_CONSTANT std::uintptr_t kShowMessageBox3 = S3RE_CODE(0x00496f20, MenuDrawThread_ShowMessageBox3);  // Menus::CDrawThread::ShowMessageBox3
constexpr std::uintptr_t kStringDestroy = 0x00401b60;    // ~string
constexpr std::uintptr_t kStringTidyFree = 0x00401d20;   // string::_Tidy_free

constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kGraphics = 0xc8;
constexpr std::size_t kFixedSetupButton = 0x115c;  // setup 2 / variant 4 at once
constexpr std::size_t kLadderButton = 0x13ac;
constexpr std::size_t kTeamsButton = 0x11f0;       // setup 1 / variant 0
constexpr std::size_t kEvenTeamsButton = 0x1284;
constexpr std::size_t kTeamSetup = 0x31b8;
constexpr std::size_t kTeamVariant = 0x31bc;
constexpr std::size_t kFlagC4 = 0x31c4;
constexpr std::size_t kFlagC5 = 0x31c5;
constexpr std::size_t kTeamCount = 0x31c8;
constexpr std::size_t kFlagE2 = 0x31e2;
constexpr std::size_t kLadderMinutes = 0x31e4;  // probably the ladder game's time limit
constexpr std::size_t kVectorA = 0x31e8;
constexpr std::size_t kVectorB = 0x3204;
constexpr std::size_t kUpdating = 0x3250;

constexpr std::uint32_t kSetupTeams = 1;
constexpr std::uint32_t kSetupFixed = 2;
constexpr std::uint32_t kVariantPairs = 4;  // the variant chosen for two equal teams
constexpr std::uint32_t kTextLadderQuestion = 0x90174;  // raw-ok: a text id
constexpr std::uint32_t kTextLadderRange = 0x90175;     // raw-ok: a text id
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
    const std::uint32_t i = CallThis(S3RE_CALL(kIndexCheck, watcom::PtrVector_Index), v, index);
    return v->data[i];
}

void TidyFree(String* s) { CallThis(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), s); }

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
void ShowText(std::uintptr_t self, std::uint32_t textId, String* value) {
    const char* text = reinterpret_cast<const char*>(
        CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), Field(self, kGraphics), textId, kAnyRace));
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
            CallThis(S3RE_CALL(kShowMessageBox3, MenuDrawThread_ShowMessageBox3), Field(self, kDrawThread), &message,
                     value, kAskValue);
        } else {
            CallThis(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox), Field(self, kDrawThread), &message,
                     kMessageBoxOk);
        }
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &message);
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

void SetSetup(std::uintptr_t self, std::uint32_t setup, std::uint32_t variant) {
    Field(self, kTeamSetup) = setup;
    Field(self, kTeamVariant) = variant;
}

// The ladder's team setup (0x487510..0x4875b6).
void ChooseLadderTeams(std::uintptr_t self) {
    if (Field(self, kTeamCount) != kPairTeams) {
        SetSetup(self, kSetupFixed, 0);
        return;
    }
    PtrVector* a = Vector(self, kVectorA);
    const std::uint32_t* first = &At(a, 0);
    const std::uint32_t second = At(a, 1);  // the first entry is read after this check, as in the original
    if (*first != second) {
        SetSetup(self, kSetupFixed, 0);
        return;
    }
    PtrVector* b = Vector(self, kVectorB);
    At(b, 0) = 0;
    At(b, 1) = 0;
    SetSetup(self, kSetupFixed, kVariantPairs);
}

// The ladder button (0x487294..0x48762a), while `value` is live.
void AskLadderMinutes(std::uintptr_t self, String* value) {
    ShowText(self, kTextLadderQuestion, value);
    const char* digits = value->ptr != nullptr ? value->ptr : reinterpret_cast<const char*>(g_stringNullBuffer.address());
    const std::uint32_t minutes = CallCdecl(S3RE_CALL(kAtoi, msvc6::Crt_atoi), digits);
    Field(self, kLadderMinutes) = minutes;
    if (static_cast<std::int32_t>(minutes) < kMinMinutes || static_cast<std::int32_t>(minutes) > kMaxMinutes) {
        Field(self, kLadderMinutes) = kDefaultMinutes;
        ShowText(self, kTextLadderRange, nullptr);
    }
    ChooseLadderTeams(self);
    CallThis(S3RE_CALL(kApplyTeamSetup, CGameSetupDialog_ApplyTeamSetup), self);
    Byte(self, kFlagC4) = 0;
    Byte(self, kFlagC5) = 0;
    Byte(self, kFlagE2) = 1;
}

void OnLadder(std::uintptr_t self) {
    char number[kFormatBytes];
    CallCdecl(S3RE_CALL(kSprintf, msvc6::Crt_sprintf), number, texts::kIntFormat.c_str(), Field(self, kLadderMinutes));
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
        AskLadderMinutes(self, &value);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &value);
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
void OnEvenTeams(std::uintptr_t self) {
    if (Field(self, kTeamCount) != kPairTeams) {
        SetSetup(self, kSetupFixed, 0);
    } else {
        PtrVector* a = Vector(self, kVectorA);
        const std::uint32_t* first = &At(a, 0);
        bool pairs = false;
        const std::uint32_t second = InlineAt(a, 1, Grow::kResizeClamp);  // read before the first, as in the original
        if (*first == second &&
            static_cast<std::int32_t>(InlineAt(a, 0, Grow::kResizeClamp)) >= kMinPairSize) {
            PtrVector* b = Vector(self, kVectorB);
            InlineAt(b, 0, Grow::kResizeClamp) = 0;
            InlineAt(b, 1, Grow::kResizeClamp) = 0;
            SetSetup(self, kSetupFixed, kVariantPairs);
            pairs = true;
        }
        if (!pairs) {
            SetSetup(self, kSetupFixed, 0);
        }
    }
    CallThis(S3RE_CALL(kApplyTeamSetup, CGameSetupDialog_ApplyTeamSetup), self);
    Byte(self, kFlagC4) = 1;
    Byte(self, kFlagC5) = 1;
    Byte(self, kFlagE2) = 0;
}

bool IsSender(std::uintptr_t self, std::size_t control, std::uint32_t sender) {
    return sender == static_cast<std::uint32_t>(ElementOf(self, control));
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_OnLadderButton(std::uintptr_t self, void* edx, std::uint32_t sender);
using OnLadderButtonFn = decltype(&CGameSetupDialog_OnLadderButton);

S3RE_HOOK(0x004871f0, CGameSetupDialog_OnLadderButton, OnLadderButtonFn, Original_CGameSetupDialog_OnLadderButton,
          CGameSetupDialog_OnLadderButton);

// Purpose: One of the team setup buttons of the game setup dialog: sets
// the chosen setup; the ladder button first asks for the ladder game's
// minutes (15..120), even teams only become pairs when both teams are
// equal.
std::uint32_t __fastcall CGameSetupDialog_OnLadderButton(std::uintptr_t self, void*, std::uint32_t sender) {
    const std::uint8_t updating = Byte(self, kUpdating);
    if (updating != 0) {
        return updating;  // AL; the rest of EAX is the caller's in the original
    }
    CallThis(S3RE_CALL(kReadControls, CGameSetupDialog_ReadControls), self);
    if (IsSender(self, kFixedSetupButton, sender)) {
        SetSetup(self, kSetupFixed, kVariantPairs);
        Byte(self, kFlagE2) = 0;
        CallThis(S3RE_CALL(kApplyTeamSetup, CGameSetupDialog_ApplyTeamSetup), self);
    }
    if (IsSender(self, kLadderButton, sender)) {
        OnLadder(self);
    } else if (IsSender(self, kTeamsButton, sender)) {
        SetSetup(self, kSetupTeams, 0);
        Byte(self, kFlagE2) = 0;
        CallThis(S3RE_CALL(kApplyTeamSetup, CGameSetupDialog_ApplyTeamSetup), self);
    } else if (IsSender(self, kEvenTeamsButton, sender)) {
        OnEvenTeams(self);
    }
    return CallThis(S3RE_CALL(kUpdateControls, CGameSetupDialog_UpdateControls), self);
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

void Compare(test::Context& ctx, OnLadderButtonFn ours, int cases) {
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
        scene::Put32(kThis + kLadderMinutes, fill.Chance(1, 4) ? fill.Next32() : fill.Below(200));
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
        const std::size_t controls[] = {kFixedSetupButton, kLadderButton, kTeamsButton, kEvenTeamsButton};
        std::uint32_t elements[4];
        for (int k = 0; k < 4; ++k) {
            const std::size_t table = kVbTables + 8 * k;
            const std::size_t vbptr = kThis + controls[k] + 4;
            scene::Put32(vbptr, scene::SceneAt(table));
            scene::Put32(table + 4, static_cast<std::uint32_t>(kElements + 0x40 * k - vbptr));
            elements[k] = scene::SceneAt(kElements + 0x40 * k);
        }
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Chance(1, 8) ? fill.Next32() : elements[fill.Below(4)];
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 6) ? static_cast<int>(fill.Below(6)) : -1;
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(8)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt, [&] {
            return Original_CGameSetupDialog_OnLadderButton(self, nullptr, sender);
        });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, sender); });
        const std::uint32_t mask = s[kThis + kUpdating] != 0 ? 0xffu : 0xffffffffu;
        if (!scene::Same(ctx, r1, r2, mask, "OnLadderButton", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
}

// Wrong: the ladder's minutes are clamped to 15..120 instead of reset to 60.
std::uint32_t __fastcall WrongOnLadderButton(std::uintptr_t self, void* edx, std::uint32_t sender) {
    const std::uint32_t result = CGameSetupDialog_OnLadderButton(self, edx, sender);
    if (Byte(self, kUpdating) == 0 && IsSender(self, kLadderButton, sender) &&
        Field(self, kLadderMinutes) == kDefaultMinutes) {
        Field(self, kLadderMinutes) = kMaxMinutes;
    }
    return result;
}

}  // namespace

S3RE_TEST(GameSetupLadderButton_MatchOriginal) {
    Compare(ctx, &CGameSetupDialog_OnLadderButton, 4000);
}

S3RE_TEST(GameSetupLadderButton_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnLadderButton, 600);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

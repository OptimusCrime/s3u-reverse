// Menus::priv::CGameSetupDialog::ReadControls (0x00488ac0;
// Dirk\netdialogs.cpp; b3-part4). thiscall, no arguments: copies the game
// setup dialog's controls into its settings fields.
//
// - dropdown selections (the adjustor thunk 0x422110 to
//   CListBox::GetSelection): +0x400 -> +0x31d8, +0xad0 -> +0x31dc;
// - check buttons (CButton::IsChecked 0x41a9a0, AL): +0x1318 -> byte
//   +0x31e0, +0x13ac -> byte +0x31e2;
// - dropdowns +0x14c8 -> +0x31b8, +0x1b58 -> +0x31bc;
// - up-downs (CUpDown::GetValue 0x422b80): +0x2270 -> +0x31c8 (the team
//   count), +0x24f8 -> +0x31d0, +0x2780 -> +0x31d4;
// - the game name: CEditControl::GetText 0x418a10 (edit +0x154) into a
//   local string, +0x3240 = it (assign_substr 0x401d60 (text, 0, npos)),
//   then the local erased inline (_Split 0x4020a0, memmove, _Grow
//   0x401f80, _Eos 0x401f60: msvc6 detail::Erase) and freed (_Tidy(true)
//   0x402170);
// - the per-team vector A (+0x31e8): resize(0) (0x429a00, its result
//   ignored), length = 0; the vector B (+0x3204) emptied inline: its block
//   freed (operator delete, also when null), filled = min(filled, 0)
//   (signed), data, capacity and length 0;
// - for each team row i from 0 up to +0x31cc (signed, read each time): A
//   gets the up-down value of the list view +0x2a08's cell
//   (CListView::GetCellUpDown 0x425030(TeamRow 0x488ab0(i), 1); the
//   original pushes the column before calling TeamRow) appended
//   (PtrVector::insertAt 0x428d10 at A's length), B gets the value of the
//   cell (i, 2) appended inline (the same inline append as
//   OnTeamCountChanged's, game_setup_team_count.cpp);
// - byte +0x31c4 = IsChecked(+0x11f0) || IsChecked(+0x1284) (the second
//   only read when the first is clear), byte +0x31c5 = IsChecked(+0x1284).
//   EAX: that last IsChecked's.
// Unwinding (funcinfo 0x679188, 2 states): only the local string, mirrored
// in a __finally (ReadGameName). The inlined erase is msvc6::detail::Erase
// (same effect).

#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/tables.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/string.cpp
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Resize(PtrVector* self, void*, std::uint32_t n);
// watcom/vector_insert.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// ui/menu_dialog_members.cpp
std::uint32_t __fastcall GameSetupDialog_TeamRow(std::uintptr_t, void*, std::uint32_t team);
// ui/ui_dialog_setters.cpp
std::uint8_t __fastcall CButton_IsChecked(ButtonFields* self, void*);
// ui/ui_list_selection.cpp
std::uint32_t __fastcall CListView_GetCellUpDown(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column);
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(std::uintptr_t self, void*, msvc6::String* result);

namespace {

using namespace ui::dialog;
using msvc6::String;
using watcom::PtrVector;

S3RE_CODE_CONSTANT std::uintptr_t kGetSelectionThunk = S3RE_CODE(0x00422110, AdjustorThunk_422110);  // adjustor thunk to CListBox::GetSelection
constexpr std::uintptr_t kIsChecked = 0x0041a9a0;          // CButton::IsChecked
S3RE_CODE_CONSTANT std::uintptr_t kUpDownGetValue = S3RE_CODE(0x00422b80, CUpDown_GetValue);     // CUpDown::GetValue
S3RE_CODE_CONSTANT std::uintptr_t kGetText = S3RE_CODE(0x00418a10, CEditControl_GetText);            // CEditControl::GetText(result)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;       // std::string::assign(x, pos, n)
constexpr std::uintptr_t kTidy = 0x00402170;               // std::string::_Tidy(built)
constexpr std::uintptr_t kTidyBuilt = 0x00401d20;          // std::string::_Tidy(true), no argument (unwind)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;      // std::string::~string (unwind)
constexpr std::uintptr_t kTeamRow = 0x00488ab0;            // CGameSetupDialog::TeamRow(team) ret 4
constexpr std::uintptr_t kGetCellUpDown = 0x00425030;      // CListView::GetCellUpDown(row, column) ret 8
constexpr std::uintptr_t kResize = 0x00429a00;             // watcom::PtrVector::resize
constexpr std::uintptr_t kInsertAt = 0x00428d10;           // watcom::PtrVector::insertAt
constexpr std::uintptr_t kVectorError = 0x0059f200;        // NoOp (the library's error hook)

// The controls (elements of the dialog; only passed on as `this`).
constexpr std::size_t kNameEdit = 0x154;
constexpr std::size_t kDropdown400 = 0x400;
constexpr std::size_t kDropdownAd0 = 0xad0;
constexpr std::size_t kCheckEither1 = 0x11f0;
constexpr std::size_t kCheckEither2 = 0x1284;
constexpr std::size_t kCheck1318 = 0x1318;
constexpr std::size_t kCheck13ac = 0x13ac;
constexpr std::size_t kDropdown14c8 = 0x14c8;
constexpr std::size_t kDropdown1b58 = 0x1b58;
constexpr std::size_t kTeamCountUpDown = 0x2270;
constexpr std::size_t kUpDown24f8 = 0x24f8;
constexpr std::size_t kUpDown2780 = 0x2780;
constexpr std::size_t kTeamList = 0x2a08;  // CListView
constexpr std::uint32_t kColumnA = 1;
constexpr std::uint32_t kColumnB = 2;

#pragma pack(push, 1)
struct SetupSettingsFields {
    std::uint8_t unk0000[0x31b8];
    std::uint32_t dropdown14c8;  // +0x31b8
    std::uint32_t dropdown1b58;  // +0x31bc
    std::uint8_t unk31c0[4];
    std::uint8_t eitherChecked;  // +0x31c4 +0x11f0 or +0x1284 checked
    std::uint8_t checked1284;    // +0x31c5
    std::uint8_t unk31c6[2];
    std::uint32_t teamCount;     // +0x31c8 the team count up-down
    std::int32_t teamRows;       // +0x31cc the rows the per-team loop reads
    std::uint32_t upDown24f8;    // +0x31d0
    std::uint32_t upDown2780;    // +0x31d4
    std::uint32_t dropdown400;   // +0x31d8
    std::uint32_t dropdownAd0;   // +0x31dc
    std::uint8_t checked1318;    // +0x31e0
    std::uint8_t unk31e1;
    std::uint8_t checked13ac;    // +0x31e2
    std::uint8_t unk31e3[5];
    PtrVector teamsA;            // +0x31e8
    std::uint32_t stepA;         // +0x3200 A's growth step
    PtrVector teamsB;            // +0x3204
    std::uint32_t stepB;         // +0x321c B's growth step
    std::uint8_t unk3220[0x20];
    String gameName;             // +0x3240
};
#pragma pack(pop)
static_assert(offsetof(SetupSettingsFields, dropdown14c8) == 0x31b8);
static_assert(offsetof(SetupSettingsFields, eitherChecked) == 0x31c4);
static_assert(offsetof(SetupSettingsFields, teamCount) == 0x31c8);
static_assert(offsetof(SetupSettingsFields, dropdown400) == 0x31d8);
static_assert(offsetof(SetupSettingsFields, checked13ac) == 0x31e2);
static_assert(offsetof(SetupSettingsFields, teamsA) == 0x31e8);
static_assert(offsetof(SetupSettingsFields, teamsB) == 0x3204);
static_assert(offsetof(SetupSettingsFields, stepB) == 0x321c);
static_assert(offsetof(SetupSettingsFields, gameName) == 0x3240);

std::uintptr_t Entry(const PtrVector* v, std::int32_t index) {
    return reinterpret_cast<std::uintptr_t>(v->data) + static_cast<std::uint32_t>(index) * 4u;
}
std::uint32_t& Word(std::uintptr_t address) { return *reinterpret_cast<std::uint32_t*>(address); }

// The inlined clear of B (0x488c1d).
void ClearInline(PtrVector* v) {
    const std::int32_t keep = v->filled < 0 ? v->filled : 0;
    CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), v->data);
    v->filled = keep;
    v->data = nullptr;
    v->capacity = 0;
    v->length = 0;
}

// The inlined append of B (0x488cb0), as OnTeamCountChanged's 0x48711f.
void AppendInline(PtrVector* v, const std::uint32_t& step, std::uint32_t value) {
    std::int32_t at = static_cast<std::int32_t>(v->length);
    if (at < 0) {
        CallThis(S3RE_CALL(kVectorError, NoOp), v);
        at = 0;
    }
    if (v->length == v->capacity) {
        CallThis(S3RE_CALL(kVectorError, NoOp), v);
        if (step == 0) {
            return;
        }
        const std::uint32_t grown = v->capacity + step;
        if (CallThis(S3RE_CALL(kResize, watcom::PtrVector_Resize), v, grown) == 0) {
            return;
        }
        if (v->length > grown) {
            v->length = grown;
        }
    }
    const std::int32_t length = static_cast<std::int32_t>(v->length);
    if (at == length) {
        const std::uintptr_t to = Entry(v, at);
        if (to != 0) {
            Word(to) = value;
        }
    } else {
        const std::uintptr_t last = Entry(v, length);
        if (last != 0) {
            Word(last) = Word(last - 4);
        }
        for (std::int32_t k = length - 2; k >= at; --k) {
            Word(Entry(v, k + 1)) = Word(Entry(v, k));
        }
        Word(Entry(v, at)) = value;
    }
    v->length += 1;
    v->filled += 1;
}

// The game name (0x488b77), with the original's EH states (funcinfo
// 0x679188): an exception in the assign (state 0) destroys the local
// (~string 0x401b60), one in the inlined erase (state 1) frees it
// (_Tidy(true) 0x401d20).
void ReadGameName(std::uintptr_t self, SetupSettingsFields* dialog) {
    String text;
    std::memset(&text, 0, sizeof(text));
    volatile int state = -1;
    __try {
        const std::uint32_t got = CallThis(S3RE_CALL(kGetText, CEditControl_GetText), self + kNameEdit, &text);
        state = 0;
        CallThis(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), &dialog->gameName, got, 0u,
                 msvc6::detail::Npos());
        state = 1;
        msvc6::detail::Erase(&text, 0, msvc6::detail::Npos());
        state = -1;
        CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), &text, 1u);
    } __finally {
        if (AbnormalTermination()) {
            if (state == 0) {
                CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &text);  // 0x63e780
            } else if (state == 1) {
                CallThis(S3RE_CALL(kTidyBuilt, msvc6::String_TidyFree), &text);  // 0x63e788
            }
        }
    }
}

std::uint32_t CellValue(std::uintptr_t self, std::int32_t team, std::uint32_t column) {
    const std::uint32_t row = CallThis(S3RE_CALL(kTeamRow, GameSetupDialog_TeamRow), self, team);
    const std::uint32_t cell =
        CallThis(S3RE_CALL(kGetCellUpDown, CListView_GetCellUpDown), self + kTeamList, row, column);
    return CallThis(kUpDownGetValue, cell);
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_ReadControls(std::uintptr_t self, void* edx);
using ReadControlsFn = decltype(&CGameSetupDialog_ReadControls);

S3RE_HOOK(0x00488ac0, CGameSetupDialog_ReadControls, ReadControlsFn, Original_CGameSetupDialog_ReadControls,
          CGameSetupDialog_ReadControls);

// Purpose: reads everything the player set in the game setup dialog
// (dropdowns, check boxes, up-downs, the game name and the per-team list)
// into the dialog's settings, before they are checked or used.
std::uint32_t __fastcall CGameSetupDialog_ReadControls(std::uintptr_t self, void*) {
    auto* dialog = reinterpret_cast<SetupSettingsFields*>(self);
    dialog->dropdown400 = CallThis(kGetSelectionThunk, self + kDropdown400);
    dialog->dropdownAd0 = CallThis(kGetSelectionThunk, self + kDropdownAd0);
    dialog->checked1318 =
        static_cast<std::uint8_t>(CallThis(S3RE_CALL(kIsChecked, CButton_IsChecked), self + kCheck1318));
    dialog->checked13ac =
        static_cast<std::uint8_t>(CallThis(S3RE_CALL(kIsChecked, CButton_IsChecked), self + kCheck13ac));
    dialog->dropdown14c8 = CallThis(kGetSelectionThunk, self + kDropdown14c8);
    dialog->dropdown1b58 = CallThis(kGetSelectionThunk, self + kDropdown1b58);
    dialog->teamCount = CallThis(kUpDownGetValue, self + kTeamCountUpDown);
    dialog->upDown24f8 = CallThis(kUpDownGetValue, self + kUpDown24f8);
    dialog->upDown2780 = CallThis(kUpDownGetValue, self + kUpDown2780);

    ReadGameName(self, dialog);

    // The per-team values (0x488c0c).
    CallThis(S3RE_CALL(kResize, watcom::PtrVector_Resize), &dialog->teamsA, 0u);
    dialog->teamsA.length = 0;
    ClearInline(&dialog->teamsB);
    for (std::int32_t team = 0; team < dialog->teamRows; ++team) {
        std::uint32_t valueA = CellValue(self, team, kColumnA);
        CallThis(S3RE_CALL(kInsertAt, watcom::WordVectorInsertAt), &dialog->teamsA, dialog->teamsA.length, &valueA);
        AppendInline(&dialog->teamsB, dialog->stepB, CellValue(self, team, kColumnB));
    }

    // The two check boxes (0x488d63).
    const bool either =
        static_cast<std::uint8_t>(CallThis(S3RE_CALL(kIsChecked, CButton_IsChecked), self + kCheckEither1)) != 0 ||
        static_cast<std::uint8_t>(CallThis(S3RE_CALL(kIsChecked, CButton_IsChecked), self + kCheckEither2)) != 0;
    dialog->eitherChecked = either ? 1 : 0;
    const std::uint32_t result = CallThis(S3RE_CALL(kIsChecked, CButton_IsChecked), self + kCheckEither2);
    dialog->checked1284 = static_cast<std::uint8_t>(result);
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h; b3-part4): the dialog's settings fields, the two vectors and the name
// string in the scene; every control getter, TeamRow and GetCellUpDown are
// recording stubs (hash results), GetText fills its result with a scene
// text (empty, or letters with reference count 0, 1..3 or frozen); resize,
// insertAt and the string functions run for real on the fake heap.
// Compared: EAX, the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;  // the fields +0x31b8..+0x3250: scene 0x32b8..0x3350
constexpr std::size_t kBlockA = 0x3600;
constexpr std::size_t kBlockB = 0x3700;
constexpr std::size_t kTextBuffers = 0x3d00;  // four 32-byte buffers

void PutVector(test::Rng& fill, std::size_t at, std::size_t block) {
    scene::Put32(at, scene::ThisVtableAddress());
    const std::uint32_t capacity = fill.Below(6);
    scene::Put32(at + 8, fill.Chance(1, 8) ? 0 : scene::SceneAt(block));
    scene::Put32(at + 0xc, capacity);
    scene::Put32(at + 0x10, fill.Chance(1, 8) ? fill.Next32() : fill.Below(capacity + 1));
    scene::Put32(at + 0x14, fill.Chance(1, 3) ? capacity : fill.Below(capacity + 1));
    scene::Put32(at + 0x18, fill.Chance(1, 4) ? 0 : fill.Below(4));
}

void Compare(test::Context& ctx, ReadControlsFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kGetSelectionThunk, 0>().This<kIsChecked, 0>().This<kUpDownGetValue, 0>().This<kGetText, 1>();
    stubs.This<kTeamRow, 1>().This<kGetCellUpDown, 2>().This<kVectorError, 0>();
    dt::Ctl().outputArgs[kGetText] = 1;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kGetText) {
            auto* s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[0]));
            std::memset(s, 0, sizeof(String));
            const std::uint32_t length = rng.Chance(1, 3) ? 0 : 1 + rng.Below(11);
            if (length != 0) {
                std::uint8_t* buffer = scene::ScenePtr(kTextBuffers + 0x20 * rng.Below(4));
                buffer[0] = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : rng.Chance(1, 4) ? 0xff : 1 + rng.Below(3));
                for (std::uint32_t k = 0; k < length; ++k) {
                    buffer[1 + k] = static_cast<std::uint8_t>('a' + rng.Below(26));
                }
                buffer[1 + length] = 0;
                s->ptr = reinterpret_cast<char*>(buffer + 1);
                s->len = length;
                s->res = length + rng.Below(3);
            }
            *eax = args[0];
            return true;
        }
        if (id == kIsChecked) {
            *eax = (rng.Next32() & 0xffffff00u) | (rng.Chance(1, 2) ? 1u : 0u);
            return true;
        }
        return false;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + 0x31cc, fill.Chance(1, 10) ? fill.Below(3) - 2 : fill.Below(6));
        PutVector(fill, kThis + 0x31e8, kBlockA);
        PutVector(fill, kThis + 0x3204, kBlockB);
        std::memset(s + kThis + 0x3240, 0, sizeof(String));  // the game name: empty
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 5) ? static_cast<int>(fill.Below(4)) : -1;
        const int throwAt = fill.Chance(1, 8) ? static_cast<int>(fill.Below(30)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt, [&] {
            return Original_CGameSetupDialog_ReadControls(self, nullptr);
        });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr); });
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "ReadControls", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().outputArgs.clear();
}

// Wrong: +0x31c4 from the second check box only.
std::uint32_t __fastcall WrongReadControls(std::uintptr_t self, void* edx) {
    const std::uint32_t result = CGameSetupDialog_ReadControls(self, edx);
    auto* dialog = reinterpret_cast<SetupSettingsFields*>(self);
    dialog->eitherChecked = dialog->checked1284;
    return result;
}

}  // namespace

S3RE_TEST(GameSetupReadControls_MatchOriginal) {
    Compare(ctx, &CGameSetupDialog_ReadControls, 3000);
}

S3RE_TEST(GameSetupReadControls_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongReadControls, 400);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

// Menus::priv::CLoadGameDialog::FillCampaignList (0x0047ad90;
// Dirk\netdialogs.cpp, b3-part2). thiscall, no arguments; EAX = the
// number of missions looked at (the loop counter at its end).
//
//   The list view (+0x120): Clear 0x423a20, a column (0x900e6, 0, 400,
//   32, 0) 0x423d30. The mission index vector (+0x100, a Watcom int
//   vector: data +0x108, +0x10c, +0x110, count +0x114) cleared inline:
//   operator delete(data) 0x61e4ef, +0x110 = min(+0x110, 0) (as the
//   original computes it: kept when negative, else 0), the others 0.
//   Missions: 24 (three campaigns of 8), 48 with the second mission CD
//   (GameConfig 0x7a7af0, 0x413bc0), 72 with the Amazons (0x413bd0: two
//   campaigns of 12). For each mission i that the configuration has
//   unlocked (0x413ee0 (i)): a list row (0x4240f0 (-1, 0)), the index i
//   inserted at the vector's end (0x428d10 (count, &i)), the label
//   sprintf("%i. %s", number in its campaign, campaign name (TextAddress
//   (id, -1) on +0xc4)) 0x61f27e into a 1 KB buffer, the label string
//   built inline (inline_message_kit.h BuildMessage: states 0..2), the
//   row's cell 0 set (0x4245c0 (row, 0, &label); state 3: ~string), the
//   label erased (state 4: _Tidy_free) and _Tidy(true).
// The label string's allocator byte is an uninitialized frame byte of the
// original; ours 0.

#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/texts.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/inline_message_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
void __cdecl Crt_sprintf();
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/string.cpp
void __fastcall String_Destroy(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/vector_insert.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config.cpp
std::uint32_t __fastcall GameConfig_HasAmazons(const GameConfig* self, void*);
std::uint32_t __fastcall GameConfig_HasMissionCD(const GameConfig* self, void*);
// framework/game_config_members.cpp
std::uint32_t __fastcall GameConfig_HasCampaignId(GameConfig* self, void*, std::int32_t id);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CListView_Clear(std::uintptr_t self, void*);
// ui/ui_list_view_columns.cpp
void __fastcall CListView_AddColumnWithTextId(std::uintptr_t self, void*, std::uint32_t textId, std::uint32_t type,
                                              std::uint32_t width, std::uint32_t a, std::uint32_t listener);
// ui/ui_list_view_lines.cpp
std::uint32_t __fastcall CListView_AddLine(std::uintptr_t self, void*, std::uint32_t height, std::uint32_t flag);
// ui/ui_list_view_setters.cpp
void __fastcall CListView_SetCellText(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column,
                                      const msvc6::String* text);

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kListClear = 0x00423a20;       // CListView::Clear (ours)
constexpr std::uintptr_t kListAddColumn = 0x00423d30;   // CListView::AddColumnWithTextId (ours)
constexpr std::uintptr_t kListAddRow = 0x004240f0;      // CListView::AddLine (ours)
S3RE_CODE_CONSTANT std::uintptr_t kListSetCell = S3RE_CODE(0x004245c0, CListView_SetCellText);     // CListView::SetCellText (ours)
constexpr std::uintptr_t kHasMissionCd = 0x00413bc0;    // GameConfig::HasMissionCD (ours)
constexpr std::uintptr_t kHasAmazons = 0x00413bd0;      // GameConfig::HasAmazons (ours)
constexpr std::uintptr_t kMissionUnlocked = 0x00413ee0; // GameConfig::HasCampaignId (ours): mission i unlocked
S3RE_CODE_CONSTANT std::uintptr_t kVectorInsert = S3RE_CODE(0x00428d10, WordVectorInsertAt);    // watcom::PtrVector::insertAt (ours)
constexpr std::uintptr_t kSprintf = 0x0061f27e;         // the CRT's sprintf
constexpr std::uintptr_t kStringDestroy = 0x00401b60;   // std::string::~string (ours)

constexpr std::size_t kGraphics = 0xc4;
constexpr std::size_t kMissionVector = 0x100;
constexpr std::size_t kVectorData = 0x108;
constexpr std::size_t kVectorField10c = 0x10c;
constexpr std::size_t kVectorField110 = 0x110;
constexpr std::size_t kVectorCount = 0x114;
constexpr std::size_t kListView = 0x120;

constexpr std::uint32_t kColumnTitle = 0x900e6;  // raw-ok: a text id
constexpr std::uint32_t kColumnWidth = 400;
constexpr std::uint32_t kColumnHeight = 32;
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::uint32_t kAppendRow = 0xffffffffu;

constexpr std::int32_t kMissionsBase = 24;
constexpr std::int32_t kMissionsWithCd = 48;
constexpr std::int32_t kMissionsWithAmazons = 72;

// The campaigns: the first mission index after each, its name's text id
// and the number of its first mission minus one.
struct Campaign {
    std::int32_t end;
    std::uint32_t text;
    std::int32_t first;
};
constexpr Campaign kCampaigns[] = {
    {8, 0x900d7, 0},  {16, 0x900d8, 8},  {24, 0x900d9, 16},  // I. Roman / Egyptian / Asian
    {32, 0x9011f, 24}, {40, 0x90120, 32}, {48, 0x90121, 40},  // II.
    {60, 0x9015b, 48}, {72, 0x9015c, 60},                     // Amazon, 3 Gods
};

void ClearMissionVector(std::uintptr_t self) {
    const std::int32_t field110 = Int(self, kVectorField110);
    const std::int32_t kept = field110 >= 0 ? 0 : field110;
    CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), Field(self, kVectorData));
    Int(self, kVectorField110) = kept;
    Field(self, kVectorData) = 0;
    Field(self, kVectorField10c) = 0;
    Field(self, kVectorCount) = 0;
}

void AddMission(std::uintptr_t self, std::int32_t row, std::int32_t* mission) {
    CallThis(S3RE_CALL(kListAddRow, CListView_AddLine), self + kListView, kAppendRow, 0u);
    CallThis(S3RE_CALL(kVectorInsert, watcom::WordVectorInsertAt), self + kMissionVector, Field(self, kVectorCount),
             mission);
    char label[1024];  // the original's frame buffer (unwritten past the last campaign: unreachable)
    for (const Campaign& c : kCampaigns) {
        if (*mission < c.end) {
            const std::uint32_t name = CallThis(S3RE_CALL(ui::message::kTextAddress, CGraphicsData_TextAddress),
                                                Field(self, kGraphics), c.text, kAnyRace);
            CallCdecl(S3RE_CALL(kSprintf, msvc6::Crt_sprintf), label, texts::kMissionLabelFormat.c_str(),
                      *mission - c.first + 1, name);
            break;
        }
    }
    const std::uint8_t allocator = 0;
    String text;
    ui::message::StartEmpty(&text, allocator);
    __try {
        ui::message::BuildMessage(&text, label, allocator);
    } __finally {
        if (AbnormalTermination()) {
            ui::message::TidyFree(&text);
        }
    }
    __try {
        CallThis(S3RE_CALL(kListSetCell, CListView_SetCellText), self + kListView, row, 0u, &text);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &text);
        }
    }
    __try {
        msvc6::String_Erase(&text, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            ui::message::TidyFree(&text);
        }
    }
    msvc6::String_Tidy(&text, nullptr, 1);
}

}  // namespace

std::uint32_t __fastcall CLoadGameDialog_FillCampaignList(std::uintptr_t self, void* edx);
using FillCampaignListFn = decltype(&CLoadGameDialog_FillCampaignList);

S3RE_HOOK(0x0047ad90, CLoadGameDialog_FillCampaignList, FillCampaignListFn,
          Original_CLoadGameDialog_FillCampaignList, CLoadGameDialog_FillCampaignList);

// Purpose: Fills the load dialog's list with the campaign missions the
// player has unlocked, labelled "number. campaign".
std::uint32_t __fastcall CLoadGameDialog_FillCampaignList(std::uintptr_t self, void*) {
    std::int32_t missions = kMissionsBase;
    CallThis(S3RE_CALL(kListClear, CListView_Clear), self + kListView);
    CallThis(S3RE_CALL(kListAddColumn, CListView_AddColumnWithTextId), self + kListView, kColumnTitle, 0u, kColumnWidth,
             kColumnHeight, 0u);
    ClearMissionVector(self);
    if ((CallThis(S3RE_CALL(kHasMissionCd, GameConfig_HasMissionCD), g_config.address()) & 0xff) != 0) {
        missions = kMissionsWithCd;
    }
    if ((CallThis(S3RE_CALL(kHasAmazons, GameConfig_HasAmazons), g_config.address()) & 0xff) != 0) {
        missions = kMissionsWithAmazons;
    }
    std::int32_t mission = 0;
    std::int32_t row = -1;
    for (; mission < missions; ++mission) {
        if ((CallThis(S3RE_CALL(kMissionUnlocked, GameConfig_HasCampaignId), g_config.address(), mission) & 0xff) !=
            0) {
            ++row;
            AddMission(self, row, &mission);
        }
    }
    return static_cast<std::uint32_t>(mission);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene (the vector's data a scene address or null). Recording stubs: the
// list view calls (the cell's string by contents), the configuration's
// three questions, the vector insert (its value read), TextAddress (a
// scene text), operator delete; any stub may throw a game exception. The
// string code and sprintf run. Compared: EAX, the scene, the heap and the
// calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::uint32_t kAccessViolation = 0xc0000005;
constexpr std::size_t kThis = 0x100;
constexpr std::size_t kText = 0x3c00;

void Compare(test::Context& ctx, FillCampaignListFn ours, FillCampaignListFn original, int cases) {
    dt::Stubs stubs;
    stubs.This<kListClear, 0>().This<kListAddColumn, 5>().This<kListAddRow, 2>().This<kListSetCell, 3>();
    stubs.This<kHasMissionCd, 0>().This<kHasAmazons, 0>().This<kMissionUnlocked, 1>().This<kVectorInsert, 2>();
    stubs.This<ui::message::kTextAddress, 2>();  // operator delete: the scene's
    dt::Ctl().stringArgs[kListSetCell] = 4;
    // The vector insert's value pointer: the stub logs the long it points
    // to (the effect below), not the 16 bytes behind it. Those are the
    // callers' frame neighbours of the loop counter (in the original an
    // uninitialized dword holding the label's allocator byte, the mission
    // count and the row), not data the callee reads.
    dt::Ctl().outputArgs[kVectorInsert] = 2;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kHasMissionCd || id == kHasAmazons || id == kMissionUnlocked) {
            *eax = (rng.Next32() & 0xffffff00u) | (rng.Chance(1, 2) ? 1u : 0u);
        } else if (id == kVectorInsert) {
            scene::Log({*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(args[1]))});
        } else if (id == ui::message::kTextAddress) {
            *eax = scene::SceneAt(kText);
        }
        return true;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + kVectorData, fill.Chance(1, 3) ? 0 : scene::SceneAt(0x2000));
        const std::uint32_t length = fill.Below(30);
        for (std::uint32_t k = 0; k < length; ++k) {
            s[kText + k] = static_cast<std::uint8_t>('a' + fill.Below(26));
        }
        s[kText + length] = 0;
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 8) ? static_cast<int>(fill.Below(20)) : -1;
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(60)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt, [&] { return original(self, nullptr); });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr); });
        if (options.failAllocation >= 0 &&
            (r1.caught.code == kAccessViolation || r2.caught.code == kAccessViolation)) {
            continue;  // a failed fake allocation inside the MSVC 6 string code (see connection_search_new_game.cpp)
        }
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "FillCampaignList", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            ++failures;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
}

// Wrong: an extra logged step after the original work.
std::uint32_t __fastcall WrongFillCampaignList(std::uintptr_t self, void* edx) {
    const std::uint32_t result = CLoadGameDialog_FillCampaignList(self, edx);
    scene::Log({0xbadu});
    return result;
}

}  // namespace

S3RE_TEST(LoadGameCampaignList_MatchOriginal) {
    Compare(ctx, &CLoadGameDialog_FillCampaignList, Original_CLoadGameDialog_FillCampaignList, 800);
}

S3RE_TEST(LoadGameCampaignList_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongFillCampaignList, Original_CLoadGameDialog_FillCampaignList, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

// CLobbyDialog::FillGameList (0x0044aeb0, Dirk\LobbyDialogs.cpp; r20-part2;
// was Lobby_sub_44aeb0). thiscall (CListView* list) ret 4; EAX is
// ScrollTo's (not used: the one caller, 0x449b40, ignores it). Called with
// the games list view (+0x1fb8).
//   top = list's first line (0x425140); RemoveAllLines 0x423a70;
//   no games (+0x5dd8 == 0): one line (AddLine(-1, 0) 0x4240f0) whose
//   cell (0, 0) holds text 0x9001f when the lobby manager's state group
//   (GetStateGroup 0x452390, destroyed right away) has byte +0x28 set,
//   else 0x9016d (CGraphicsData::TextAddress 0x5faaa0 on +0xc4);
//   else for every game k (the CGroup vector at +0x5dc4, 0x11c bytes an
//   entry, indexed through base_index_check 0x44d600 each time):
//     desc = CLMGameDescription(data 0x5dc1b0, size 0x5dc1a0) (0x450560);
//     AddLine(-1, 0);
//     cell (k, 0): the name (CGroup::GetName 0x5db130): when the group's
//       values 0x413b60 / 0x49f540 are g_buildInfo (0x7a8000, 0x7a8004):
//       "%s %s" (name, text 0x9016b) when bit 0 of 0x49dec0 is set, else
//       "%s"; otherwise "%s (%i.%2i)" (name, 0x49f510 / 100, 0x49f510 %
//       100);
//     cell (k, 1): desc.GetName 0x450590;
//     cell (k, 2): "%i" of Lobby::ReadMessageDword(desc) 0x5e9b60;
//     cell (k, 3): "%i/%i" (0x5db4f0, 0x412320; the second read first);
//     cell (k, 4): by 0x412300: 0 "", 1 "Liga", 2 "Clanliga" (none else);
//     when 0x5db520: SetCellTextColor(k, 3, 0xff) 0x424780;
//     ~CLMGeneric(desc) 0x602190;
//   ScrollTo(clamp(top, 0, lines - fully visible lines)) 0x425110.
// The cell texts are built inline (_Tidy, then from the char buffer or the
// literal through two temporaries) and destroyed by erase + _Tidy(true).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0). Not mirrored: the unwinding (funcinfo of 0x636d9b).

#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"
#include "msvc6/format.h"
#include "msvc6/virtual_class.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

// The functions called here.
namespace s3re::game {
s3re::game::framework::CLMGeneric* __fastcall CLMGameDescription_ConstructFromData(s3re::game::framework::CLMGeneric* self, void*, const void* data, std::uint32_t size);  // 0x450560
s3re::msvc6::String* __fastcall CLMGameDescription_GetName(s3re::game::framework::CLMGeneric* self, void*, s3re::msvc6::String* result);  // 0x450590
}  // namespace s3re::game
namespace s3re::game::framework {
struct CLMGeneric;
}  // namespace s3re::game::framework
namespace s3re::msvc6 {
struct String;
void __cdecl AdjustorThunk_425140();  // 0x425140
void __cdecl AdjustorThunk_5dc1a0();  // 0x5dc1a0
void __cdecl AdjustorThunk_5dc1b0();  // 0x5dc1b0
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace gl {
constexpr Dword kTextNoGames = 0x9016d;  // raw-ok: a text id
constexpr Dword kTextNoSavedGames = 0x9001f;  // raw-ok: a text id; probably: the state group is a savegame group
constexpr Dword kTextFull = 0x9016b;  // raw-ok: a text id; appended to the name (probably "full" / running)
constexpr Dword kNoLine = 0xffffffffu;

S3RE_CODE_CONSTANT std::uintptr_t kTopLine = S3RE_CODE(0x00425140, AdjustorThunk_425140);
S3RE_CODE_CONSTANT std::uintptr_t kGroupDataSize = S3RE_CODE(0x005dc1a0, AdjustorThunk_5dc1a0);
S3RE_CODE_CONSTANT std::uintptr_t kGroupData = S3RE_CODE(0x005dc1b0, AdjustorThunk_5dc1b0);
S3RE_CODE_CONSTANT std::uintptr_t kDescriptionFromData = S3RE_CODE(0x00450560, CLMGameDescription_ConstructFromData);
S3RE_CODE_CONSTANT std::uintptr_t kDescriptionName = S3RE_CODE(0x00450590, CLMGameDescription_GetName);
S3RE_CODE_CONSTANT std::uintptr_t kDescriptionDword = S3RE_CODE(0x005e9b60, Lobby_ReadMessageDword);
S3RE_CODE_CONSTANT std::uintptr_t kSprintf = S3RE_CODE(0x0061f27e, Crt_sprintf);
constexpr Dword kHighlight = 0xff;
}  // namespace gl


// Three getters the linker folded with others; the original calls their
// thunks (`add ecx, offset; jmp`).
std::int32_t __fastcall CListView_GetTopLine(const ui::CListView* self, void*) {
    return static_cast<std::int32_t>(self->scroll_bar.GetPosition());
}
S3RE_FOLDED(0x00425140, msvc6::AdjustorThunk_425140, CListView_GetTopLine);
std::uint32_t __fastcall CGroup_GetUserDataSize(Group* self, void*) { return self->user_data->Size(); }
S3RE_FOLDED(0x005dc1a0, msvc6::AdjustorThunk_5dc1a0, CGroup_GetUserDataSize);
const void* __fastcall CGroup_GetUserData(Group* self, void*) { return self->user_data->GetData(); }
S3RE_FOLDED(0x005dc1b0, msvc6::AdjustorThunk_5dc1b0, CGroup_GetUserData);

Group* Game(GroupVector& games, Dword k) {
    Group* const elements = games.Elements();
    return elements + games.FixIndex(k);
}

const char* PtrOrEmpty(const String& s) {
    return s.ptr != nullptr ? s.ptr : g_stringNullBuffer.get();
}

void SetCell(ui::CListView* list, Dword line, Dword column, const char* text, TextTemp temp) {
    String cell;
    BuildText(&cell, text, EmptyStart::kTidy, temp);
    list->SetCellText(line, column, &cell);
    EraseAndTidy(&cell);
}

void FormatName(CLobbyDialog* self, GroupVector& games, Dword k, char* buffer) {
    const auto sprintf = S3RE_CALL(gl::kSprintf, msvc6::Crt_sprintf);
    const GroupRecord& entry = Game(games, k)->entry;
    const bool sameVersion = entry.build[0] == g_buildInfo[0] && Game(games, k)->entry.build[1] == g_buildInfo[1];
    String name;
    if (sameVersion) {
        if ((Game(games, k)->entry.flags & 1) != 0) {
            Game(games, k)->GetName(&name);
            const char* text = PtrOrEmpty(name);
            const char* const extra = self->graphics->TextAddress(gl::kTextFull, kAllChars);
            sprintf(buffer, texts::kTwoStrings.c_str(), text, extra);
        } else {
            Game(games, k)->GetName(&name);
            sprintf(buffer, texts::kPercentS.c_str(), PtrOrEmpty(name));
        }
    } else {
        const Group* const first = Game(games, k);
        const Group* const second = Game(games, k);
        Game(games, k)->GetName(&name);
        const char* text = PtrOrEmpty(name);
        const std::int32_t low = static_cast<std::int32_t>(first->entry.version) % 100;
        const std::int32_t high = static_cast<std::int32_t>(second->entry.version) / 100;
        sprintf(buffer, texts::kNameAndVersion.c_str(), text, high, low);
    }
    EraseAndTidy(&name);
}

void FillGame(CLobbyDialog* self, ui::CListView* list, Dword k) {
    const auto sprintf = S3RE_CALL(gl::kSprintf, msvc6::Crt_sprintf);
    GroupVector& games = ListOf(self->games);
    msvc6::ObjectBytes<framework::CLMGeneric> description;
    {
        Group* const sizeOf = Game(games, k);
        Group* const dataOf = Game(games, k);
        const std::uint32_t size = S3RE_CALL(gl::kGroupDataSize, CGroup_GetUserDataSize)(sizeOf, nullptr);
        const void* const data = S3RE_CALL(gl::kGroupData, CGroup_GetUserData)(dataOf, nullptr);
        S3RE_CALL(gl::kDescriptionFromData, CLMGameDescription_ConstructFromData)(description.get(), nullptr, data, size);
    }
    list->AddLine(gl::kNoLine, 0);
    char buffer[1024];
    FormatName(self, games, k, buffer);
    SetCell(list, k, 0, buffer, TextTemp::kConstruct);
    {
        String name;
        list->SetCellText(
            k, 1, S3RE_CALL(gl::kDescriptionName, CLMGameDescription_GetName)(description.get(), nullptr, &name));
        EraseAndTidy(&name);
    }
    char number[128];
    sprintf(number, texts::kIntFormat.c_str(), description->FirstDword());
    SetCell(list, k, 2, number, TextTemp::kConstruct);
    {
        const Group* const first = Game(games, k);
        Group* const second = Game(games, k);
        const Dword total = first->max_players;
        const Dword count = second->GetPlayerCount();
        char players[128];
        sprintf(players, texts::kIntSlashInt.c_str(), count, total);
        SetCell(list, k, 3, players, TextTemp::kConstruct);
    }
    if (Game(games, k)->entry.league == 0) {
        SetCell(list, k, 4, texts::kEmpty.c_str(), TextTemp::kConstruct);
    }
    if (Game(games, k)->entry.league == 1) {
        SetCell(list, k, 4, texts::kLeague.c_str(), TextTemp::kAssign);
    }
    if (Game(games, k)->entry.league == 2) {
        SetCell(list, k, 4, texts::kClanLeague.c_str(), TextTemp::kAssign);
    }
    if ((Game(games, k)->GetFlag80() & 0xff) != 0) {
        list->SetCellTextColor(k, 3, gl::kHighlight);
    }
    description->Destroy();
}

void FillNoGames(CLobbyDialog* self, ui::CListView* list) {
    msvc6::ObjectBytes<Group> group;
    const Group* const got = self->shared->lobby_manager->GetStateGroup(group.get(), 0);
    const bool flag = got->joined != 0;
    group->Destroy();
    list->AddLine(gl::kNoLine, 0);
    const char* const text = self->graphics->TextAddress(flag ? gl::kTextNoSavedGames : gl::kTextNoGames, kAllChars);
    SetCell(list, 0, 0, text, TextTemp::kConstruct);
}

}  // namespace

void __fastcall CLobbyDialog_FillGameList(CLobbyDialog* self, void* edx, ui::CListView* list);
using FillGameListFn = decltype(&CLobbyDialog_FillGameList);

S3RE_HOOK(0x0044aeb0, CLobbyDialog_FillGameList, decltype(&CLobbyDialog_FillGameList), Original_CLobbyDialog_FillGameList,
          CLobbyDialog_FillGameList);

// Purpose: Refills the lobby's list of games on offer (name, description,
// a number, players and league per game) and keeps the scroll position.
void __fastcall CLobbyDialog_FillGameList(CLobbyDialog* self, void*, ui::CListView* list) {
    std::int32_t top = S3RE_CALL(gl::kTopLine, CListView_GetTopLine)(list, nullptr);
    list->RemoveAllLines();
    if (self->games.length == 0) {
        FillNoGames(self, list);
    } else {
        for (Dword k = 0; k < self->games.length; ++k) {
            FillGame(self, list, k);
        }
    }
    const auto visible = static_cast<std::int32_t>(list->GetFullyVisibleLineCount());
    if (static_cast<std::int32_t>(list->GetLineCount()) - visible < top) {
        const auto visibleAgain =
            static_cast<std::int32_t>(list->GetFullyVisibleLineCount());
        top = static_cast<std::int32_t>(list->GetLineCount()) - visibleAgain;
    }
    if (top < 0) {
        top = 0;
    }
    list->ScrollTo(static_cast<Dword>(top));
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in a separate buffer with the games
// vector (+0x5dc4: data in the scene, 0..3 games of random bytes, the
// values the getters read set to small numbers; count +0x14 = +0x5dd8),
// the list at scene +0x40. Faked: the list view calls (logged; lines and
// visible lines random), TextAddress (a scene text), GetStateGroup (byte
// +0x28), ~CGroup, CGroup::GetName (a 0..3-character string), the
// description members (constructor logs its arguments; GetName a string;
// ReadMessageDword a number; destructor), sprintf (logged, vsprintf). The
// getters and the vector's index check run. Compared: scene, heap, calls,
// EAX.
// ---------------------------------------------------------------------------

namespace {

namespace gl {
constexpr std::uint32_t kGroupCount = 0x005db4f0;  // CGroup::GetPlayerCount
}  // namespace gl

namespace gl {
S3RE_CODE_CONSTANT std::uintptr_t kGroupName = S3RE_CODE(0x005db130, LobbyClient_CGroup_GetName);
}  // namespace gl

namespace gl {
S3RE_CODE_CONSTANT std::uintptr_t kGroupValue64 = S3RE_CODE(0x0049f510, GetMemberDword64);
}  // namespace gl

namespace gl {
S3RE_CODE_CONSTANT std::uintptr_t kDescriptionDestroy = S3RE_CODE(0x00602190, Lobby_CLMGeneric_Destroy);
}  // namespace gl

namespace gl {
S3RE_CODE_CONSTANT std::uintptr_t kGetStateGroup = S3RE_CODE(0x00452390, CLobbyManager_GetStateGroup);
}  // namespace gl

namespace gl {
S3RE_CODE_CONSTANT std::uintptr_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);
}  // namespace gl

namespace gl {
S3RE_CODE_CONSTANT std::uintptr_t kScrollTo = S3RE_CODE(0x00425110, CListView_ScrollTo);
}  // namespace gl

namespace gl {
S3RE_CODE_CONSTANT std::uintptr_t kLineCount = S3RE_CODE(0x00424580, CListView_GetLineCount);
}  // namespace gl

namespace gl {
S3RE_CODE_CONSTANT std::uintptr_t kVisibleLines = S3RE_CODE(0x00424570, CListView_GetFullyVisibleLineCount);
}  // namespace gl

namespace gl {
S3RE_CODE_CONSTANT std::uintptr_t kSetCellTextColor = S3RE_CODE(0x00424780, CListView_SetCellTextColor);
}  // namespace gl

namespace gl {
S3RE_CODE_CONSTANT std::uintptr_t kSetCellText = S3RE_CODE(0x004245c0, CListView_SetCellText);
}  // namespace gl

namespace gl {
S3RE_CODE_CONSTANT std::uintptr_t kAddLine = S3RE_CODE(0x004240f0, CListView_AddLine);
}  // namespace gl

namespace gl {
S3RE_CODE_CONSTANT std::uintptr_t kRemoveAllLines = S3RE_CODE(0x00423a70, CListView_RemoveAllLines);
}  // namespace gl

namespace gl {
constexpr std::uint32_t kSharedData = 0xc8;
constexpr std::uint32_t kGames = 0x5dc4;      // WCValOrderedVector<LobbyClient::CGroup>
constexpr std::uint32_t kGameCount = 0x5dd8;  // its count (+0x14)
constexpr std::uint32_t kVectorData = 8;
constexpr std::uint32_t kDescriptionBytes = 0x14;
}  // namespace gl

namespace scene = test::scene;

constexpr std::size_t kDialogBytes = 0x5de0;
constexpr std::size_t kList = 0x40;
constexpr std::size_t kTexts = 0x80;
constexpr std::size_t kGamesData = 0x400;
static_assert(kGamesData + 3 * kGroupBytes <= test::scene::kSceneBytes);

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];

void LogText(Dword address) {
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(address));
    scene::Log({s->len, s->ptr == nullptr ? 0u : 1u});
    for (Dword i = 0; s->ptr != nullptr && i < s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
}

Dword Next(Dword below) { return scene::Current().rng.Below(below); }

Dword __fastcall FakeTop(std::uintptr_t self, void*) {
    scene::Log({0x425140u, scene::Norm(static_cast<Dword>(self))});
    return Next(6) - 1;
}
Dword __fastcall FakeList0(std::uintptr_t self, void*) {
    scene::Log({0x423a70u, scene::Norm(static_cast<Dword>(self))});
    return 0;
}
Dword __fastcall FakeAddLine(std::uintptr_t, void*, Dword line, Dword flag) {
    scene::Log({0x4240f0u, line, flag});
    return 0;
}
Dword __fastcall FakeSetCell(std::uintptr_t, void*, Dword line, Dword column, Dword text) {
    scene::Log({0x4245c0u, line, column});
    LogText(text);
    return 0;
}
Dword __fastcall FakeColor(std::uintptr_t, void*, Dword line, Dword column, Dword color) {
    scene::Log({0x424780u, line, column, color});
    return 0;
}
Dword __fastcall FakeVisible(std::uintptr_t, void*) {
    scene::Log({0x424570u});
    return Next(4);
}
Dword __fastcall FakeLines(std::uintptr_t, void*) {
    scene::Log({0x424580u});
    return Next(6);
}
Dword __fastcall FakeScroll(std::uintptr_t, void*, Dword line) {
    scene::Log({0x425110u, line});
    return 0x51;
}
Dword __fastcall FakeTextAddress(std::uintptr_t, void*, Dword id, Dword n) {
    scene::Log({0x5faaa0u, id, n});
    char* text = reinterpret_cast<char*>(static_cast<std::uintptr_t>(scene::SceneAt(kTexts)));
    std::strcpy(text, Next(2) != 0 ? "full" : "x");
    return scene::SceneAt(kTexts);
}
Dword __fastcall FakeStateGroup(std::uintptr_t self, void*, Dword result, Dword which) {
    scene::Log({0x452390u, scene::Norm(static_cast<Dword>(self)), which});
    reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(result))[0x28] = Next(2) ? 1 : 0;
    return result;
}
Dword __fastcall FakeGroupDestroy(std::uintptr_t, void*) {
    scene::Log({0x5dac50u});
    return 0;
}
Dword __fastcall FakeGroupName(std::uintptr_t self, void*, Dword result) {
    scene::Log({0x5db130u, static_cast<Dword>(self - Addr(g_dialog))});
    msvc6::String_FromChars(reinterpret_cast<String*>(static_cast<std::uintptr_t>(result)), nullptr, "Hof", Next(4));
    return result;
}
Dword __fastcall FakeFromData(std::uintptr_t self, void*, Dword data, Dword size) {
    scene::Log({0x450560u, data, size});
    std::memset(reinterpret_cast<void*>(self), 0x5a, gl::kDescriptionBytes);
    return static_cast<Dword>(self);
}
Dword __fastcall FakeDescriptionName(std::uintptr_t, void*, Dword result) {
    scene::Log({0x450590u});
    msvc6::String_FromChars(reinterpret_cast<String*>(static_cast<std::uintptr_t>(result)), nullptr, "Karte", Next(6));
    return result;
}
Dword __fastcall FakeDescriptionDword(std::uintptr_t, void*) {
    scene::Log({0x5e9b60u});
    return Next(20);
}
Dword __fastcall FakeDescriptionDestroy(std::uintptr_t, void*) {
    scene::Log({0x602190u});
    return 0;
}
int __cdecl FakeSprintf(char* buffer, const char* format, ...) {
    scene::Log({0x61f27eu, static_cast<Dword>(Addr(format))});
    va_list list;
    va_start(list, format);
    const int n = std::vsprintf(buffer, format, list);
    va_end(list);
    return n;
}

int Compare(test::Context& ctx, FillGameListFn ours, int cases) {
    test::ScopedJump j1(gl::kTopLine, reinterpret_cast<const void*>(&FakeTop));
    test::ScopedJump j2(gl::kRemoveAllLines, reinterpret_cast<const void*>(&FakeList0));
    test::ScopedJump j3(gl::kAddLine, reinterpret_cast<const void*>(&FakeAddLine));
    test::ScopedJump j4(gl::kSetCellText, reinterpret_cast<const void*>(&FakeSetCell));
    test::ScopedJump j5(gl::kSetCellTextColor, reinterpret_cast<const void*>(&FakeColor));
    test::ScopedJump j6(gl::kVisibleLines, reinterpret_cast<const void*>(&FakeVisible));
    test::ScopedJump j7(gl::kLineCount, reinterpret_cast<const void*>(&FakeLines));
    test::ScopedJump j8(gl::kScrollTo, reinterpret_cast<const void*>(&FakeScroll));
    test::ScopedJump j9(gl::kTextAddress, reinterpret_cast<const void*>(&FakeTextAddress));
    test::ScopedJump j10(gl::kGetStateGroup, reinterpret_cast<const void*>(&FakeStateGroup));
    test::ScopedJump j11(fn::kGroupDestroy, reinterpret_cast<const void*>(&FakeGroupDestroy));
    test::ScopedJump j12(gl::kGroupName, reinterpret_cast<const void*>(&FakeGroupName));
    test::ScopedJump j13(gl::kDescriptionFromData, reinterpret_cast<const void*>(&FakeFromData));
    test::ScopedJump j14(gl::kDescriptionName, reinterpret_cast<const void*>(&FakeDescriptionName));
    test::ScopedJump j15(gl::kDescriptionDword, reinterpret_cast<const void*>(&FakeDescriptionDword));
    test::ScopedJump j16(gl::kDescriptionDestroy, reinterpret_cast<const void*>(&FakeDescriptionDestroy));
    test::ScopedJump j17(gl::kSprintf, reinterpret_cast<const void*>(&FakeSprintf));
    static std::uint8_t initial[scene::kSceneBytes];
    static std::uint8_t games[3 * kGroupBytes];
    static std::uint8_t dialogAfter[kDialogBytes];
    const Dword version = g_buildInfo[0];
    const Dword build = g_buildInfo[1];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        fill.Fill(games, sizeof(games));
        const Dword count = fill.Chance(1, 4) ? 0 : 1 + fill.Below(3);
        for (Dword k = 0; k < 3; ++k) {
            const std::uintptr_t game = Addr(games) + k * kGroupBytes;
            const bool same = fill.Chance(1, 2);
            Field<Dword>(game, 0x68) = same ? version : version + 1;  // 0x413b60
            Field<Dword>(game, 0x6c) = same || fill.Chance(1, 3) ? build : build + 1;  // 0x49f540
            Field<Dword>(game, 0x70) = fill.Below(4);                                    // 0x49dec0
            Field<Dword>(game, 0x64) = fill.Below(2000) - 300;                           // 0x49f510
            Field<Dword>(game, 0x74) = fill.Below(4);                                    // 0x412300 (league)
            Field<Dword>(game, 0x7c) = fill.Below(9);                                    // 0x412320
            Field<Dword>(game, 0x78) = fill.Below(9);                                    // 0x5db4f0 ...
            Field<Dword>(game, 0xb0) = fill.Chance(1, 2) ? 0 : fill.Below(9);            // ... unless +0xb0
            Field<Dword>(game, 0x80) = fill.Below(4);                                    // 0x5db520 (bit 0)
        }
        std::memcpy(initial + kGamesData, games, sizeof(games));
        const auto put = [](std::size_t offset, Dword value) { std::memcpy(g_dialogInitial + offset, &value, 4); };
        put(gl::kSharedData, scene::SceneAt(0x100));
        put(gl::kGames + gl::kVectorData, scene::SceneAt(kGamesData));
        put(gl::kGameCount, count);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](FillGameListFn f) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            return scene::Run(initial, options, [&] { return f(reinterpret_cast<CLobbyDialog*>(Addr(g_dialog)), nullptr,
                                                                 reinterpret_cast<ui::CListView*>(static_cast<std::uintptr_t>(scene::SceneAt(kList)))); });
        };
        const scene::Result a = run(Original_CLobbyDialog_FillGameList);
        std::memcpy(dialogAfter, g_dialog, sizeof(dialogAfter));
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "FillGameList", i)) {
            ++failures;
        } else if (std::memcmp(dialogAfter, g_dialog, sizeof(dialogAfter)) != 0) {
            ctx.Fail(__FILE__, __LINE__, "FillGameList case %d: the dialog differs", i);
            ++failures;
        }
    }
    return failures;
}

}  // namespace

// Wrong: another player count.
std::uint32_t __fastcall WrongFillGameList(CLobbyDialog* self, void* edx, ui::CListView* list) {
    test::ScopedJump swap(gl::kGroupCount, reinterpret_cast<const void*>(&FakeDescriptionDword));
    CLobbyDialog_FillGameList(self, edx, list);
    return 0;
}

S3RE_TEST(LobbyFillGameList_MatchOriginal) { S3RE_EXPECT_EQ(Compare(ctx, test::AnyFunction(&CLobbyDialog_FillGameList), 2000), 0); }

S3RE_TEST(LobbyFillGameList_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, test::AnyFunction(&WrongFillGameList), 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

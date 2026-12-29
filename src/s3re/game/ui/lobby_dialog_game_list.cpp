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

}  // namespace s3re::game::ui

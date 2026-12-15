// CLobbyDialog::Refresh (0x00449b40, Dirk\LobbyDialogs.cpp; r20-part2; was
// Lobby_sub_449b40). thiscall (WCValOrderedVector<CChatMessage>* messages)
// ret 4; EAX = the messages' count (the loop's last read). Called once, by
// the lobby dialog's update, with the chat messages that came in.
//   selected = +0x5e48, firstShown = +0x5e4c, shownOffset = +0x5e50 (read
//   before anything else); LayoutChatZone 0x44bb50;
//   the title (+0x32b4, CStaticText::SetText 0x41c810 with a string by
//   value): text 0x900f4 + " " + the group name (+0x5e38);
//   the players list (+0x2b70): RemoveAllLines; for every player i (the
//   CPlayer vector +0x5dfc, 0x54 bytes a player; count +0x5e10): AddLine,
//   cell (i, 0) the name (0x5da3b0), cell (i, 1) the string +0x1c
//   (0x613910); when bit 0 of +0x50 (0x5da4f0): both cells coloured
//   0xff00, and 0xff3300 when the string +0x1c is "BB";
//   the selection: the line of player `selected` (the vector's find,
//   vtable slot 3, on CPlayer(id)), or -1; the top line: 0 when all fit,
//   else the line of `firstShown`, or max(0, selection - shownOffset),
//   at most players - visible lines (unsigned); ScrollTo, SelectLine(sel,
//   1);
//   FillGameList(+0x1fb8) 0x44aeb0; UpdatePrivateChatSlots 0x44a590; the
//   button +0x322c checked when +0x5e94 != 0 (SetChecked 0x41aa20: the
//   flag in the low byte, the upper bytes those of +0x5e94, as setne
//   leaves them);
//   every message (0x20 bytes, index check 0x44ddb0) into the chat view
//   (+0x2608, AppendLine(line, 1)): sender (+8) 0: "[Server]: " + text;
//   a sender in the players list: name + " [whispered]: " + text when bit
//   0 of +0x1c, else name + ": " + text; other senders: nothing.
// Every temporary string is destroyed as erase(0, npos) + _Tidy(true) (the
// original inlines some of them).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0). Not mirrored: the unwinding (funcinfo of 0x636a0c).

#include "game/graphics/gfx_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "msvc6/string.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstring>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);
}  // namespace s3re::game

namespace s3re::game::ui {

std::uint32_t __fastcall CLobbyDialog_FillGameList(CLobbyDialog* self, void* edx, std::uintptr_t list);

namespace {

using namespace lobby;

namespace rf {
constexpr std::uint32_t kGraphics = 0xc4;
constexpr std::uint32_t kGameList = 0x1fb8;
constexpr std::uint32_t kChatView = 0x2608;     // CTextView
constexpr std::uint32_t kPlayerList = 0x2b70;   // CListView
constexpr std::uint32_t kPrivateButton = 0x322c;  // CButton
constexpr std::uint32_t kTitle = 0x32b4;        // CStaticText
constexpr std::uint32_t kGroupName = 0x5e38;    // string
constexpr std::uint32_t kPlayers = 0x5dfc;      // WCValOrderedVector<CPlayer>
constexpr std::uint32_t kPlayerCount = 0x5e10;
constexpr std::uint32_t kSelected = 0x5e48;
constexpr std::uint32_t kFirstShown = 0x5e4c;
constexpr std::uint32_t kShownOffset = 0x5e50;
constexpr std::uint32_t kPrivateChats = 0x5e94;
constexpr std::uint32_t kVectorData = 8;
constexpr std::uint32_t kVectorCount = 0x14;
constexpr std::uint32_t kFindSlot = 0xc;  // vtable slot 3: find(const T&, n, unsigned* index)
constexpr std::uint32_t kPlayerBytes = 0x54;
constexpr std::uint32_t kMessageBytes = 0x20;
constexpr Dword kTitleText = 0x900f4;  // raw-ok: a text id
constexpr Dword kHighlight = 0xff00;  // raw-ok: a colour
constexpr Dword kBbHighlight = 0xff3300;  // raw-ok: a colour
constexpr Dword kNone = 0xffffffffu;

S3RE_CODE_CONSTANT std::uint32_t kLayoutChatZone = S3RE_CODE(0x0044bb50, CLobbyDialog_LayoutChatZone);
S3RE_CODE_CONSTANT std::uint32_t kAppendLine = S3RE_CODE(0x00420a40, CTextView_AppendLine);  // CTextView::AppendLine
S3RE_CODE_CONSTANT std::uint32_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);
constexpr std::uint32_t kSetStaticText = 0x0041c810;
S3RE_CODE_CONSTANT std::uint32_t kRemoveAllLines = S3RE_CODE(0x00423a70, CListView_RemoveAllLines);
S3RE_CODE_CONSTANT std::uint32_t kAddLine = S3RE_CODE(0x004240f0, CListView_AddLine);
S3RE_CODE_CONSTANT std::uint32_t kSetCellText = S3RE_CODE(0x004245c0, CListView_SetCellText);
S3RE_CODE_CONSTANT std::uint32_t kSetCellTextColor = S3RE_CODE(0x00424780, CListView_SetCellTextColor);
S3RE_CODE_CONSTANT std::uint32_t kVisibleLines = S3RE_CODE(0x00424570, CListView_GetFullyVisibleLineCount);
S3RE_CODE_CONSTANT std::uint32_t kScrollTo = S3RE_CODE(0x00425110, CListView_ScrollTo);
S3RE_CODE_CONSTANT std::uint32_t kSelectLine = S3RE_CODE(0x00425090, CListView_SelectLine);
S3RE_CODE_CONSTANT std::uint32_t kPlayerIndex = S3RE_CODE(0x0044d200, LobbyPlayerVector_FixIndex);
S3RE_CODE_CONSTANT std::uint32_t kPlayerName = S3RE_CODE(0x005da3b0, LobbyClient_CPlayer_GetName);     // also the messages' text
S3RE_CODE_CONSTANT std::uint32_t kPlayerString1c = S3RE_CODE(0x00613910, GetMemberString1c);
S3RE_CODE_CONSTANT std::uint32_t kPlayerFlags = S3RE_CODE(0x005da4f0, LobbyClient_CPlayer_GetUnk50);
S3RE_CODE_CONSTANT std::uint32_t kPlayerWithId = S3RE_CODE(0x005d9ec0, LobbyClient_CPlayer_ConstructWithId);
S3RE_CODE_CONSTANT std::uint32_t kPlayerDestroy = S3RE_CODE(0x005da200, LobbyClient_CPlayer_Destroy);
S3RE_CODE_CONSTANT std::uint32_t kCompareText = S3RE_CODE(0x0040a0e0, String_CompareText);
S3RE_CODE_CONSTANT std::uint32_t kFillGameList = S3RE_CODE(0x0044aeb0, CLobbyDialog_FillGameList);
S3RE_CODE_CONSTANT std::uint32_t kUpdatePrivateChats = S3RE_CODE(0x0044a590, CLobbyDialog_UpdatePrivateChatSlots);
S3RE_CODE_CONSTANT std::uint32_t kSetChecked = S3RE_CODE(0x0041aa20, CButton_SetChecked);
S3RE_CODE_CONSTANT std::uint32_t kMessageIndex = S3RE_CODE(0x0044ddb0, LobbyChatMessageVector_FixIndex);
S3RE_CODE_CONSTANT std::uint32_t kMessageSender = S3RE_CODE(0x00451100, Folded_GetMember8);
S3RE_CODE_CONSTANT std::uint32_t kMessageFlags = S3RE_CODE(0x005dc4d0, LobbyClient_CChatMessage_GetUnk1c);
}  // namespace rf

std::uintptr_t Player(std::uintptr_t self, Dword i) {
    const std::uintptr_t players = self + rf::kPlayers;
    const Dword index = CallThis(rf::kPlayerIndex, players, i);
    return Field<Dword>(players, rf::kVectorData) + index * rf::kPlayerBytes;
}

// The players-list line of player `id` (the vector's find), or -1.
Dword FindPlayer(std::uintptr_t self, Dword id) {
    alignas(4) std::uint8_t player[rf::kPlayerBytes];
    CallThis(rf::kPlayerWithId, Addr(player), id);
    Dword line = 0;
    Dword result = rf::kNone;
    if (Field<Dword>(self, rf::kPlayerCount) != 0) {
        const std::uintptr_t players = self + rf::kPlayers;
        const Dword slot = Field<Dword>(Field<Dword>(players, 0), rf::kFindSlot);
        if (CallThis(slot, players, Addr(player), 1, Addr(&line)) != 0) {
            result = line;
        }
    }
    CallThis(rf::kPlayerDestroy, Addr(player));
    return result;
}

void SetTitle(std::uintptr_t self) {
    const Dword text = reinterpret_cast<gfx::CGraphicsData*>(Field<Dword>(self, rf::kGraphics))
                           ->TextAddress(rf::kTitleText, kAllChars);
    String label;
    CallThis(fn::kStringFromChars, Addr(&label), text, kAllChars);
    String spaced;
    msvc6::String_ConcatChars(&spaced, &label, texts::kSpace.c_str());
    String title;
    msvc6::String_ConcatString(&title, &spaced, &Field<String>(self, rf::kGroupName));
    // The argument by value: a copy (title, 0, -1), destroyed by the callee.
    String argument;
    const std::uint8_t allocator = 0;
    msvc6::String_FromSubstr(&argument, nullptr, &title, 0, kAllChars, &allocator);
    S3RE_CALL(rf::kSetStaticText, CStaticText_SetText)(reinterpret_cast<ui::CStaticText*>(self + rf::kTitle), nullptr, argument);
    EraseAndTidy(&title);
    EraseAndTidy(&spaced);
    EraseAndTidy(&label);
}

void FillPlayers(std::uintptr_t self) {
    const std::uintptr_t list = self + rf::kPlayerList;
    reinterpret_cast<ui::CListView*>(list)->RemoveAllLines();
    for (Dword i = 0; i < Field<Dword>(self, rf::kPlayerCount); ++i) {
        reinterpret_cast<ui::CListView*>(list)->AddLine(rf::kNone, 0);
        {
            String name;
            CallThis(rf::kSetCellText, list, i, 0, CallThis(rf::kPlayerName, Player(self, i), Addr(&name)));
            EraseAndTidy(&name);
        }
        {
            String extra;
            CallThis(rf::kSetCellText, list, i, 1, CallThis(rf::kPlayerString1c, Player(self, i), Addr(&extra)));
            EraseAndTidy(&extra);
        }
        if ((CallThis(rf::kPlayerFlags, Player(self, i)) & 1) != 0) {
            reinterpret_cast<ui::CListView*>(list)->SetCellTextColor(i, 0, rf::kHighlight);
            reinterpret_cast<ui::CListView*>(list)->SetCellTextColor(i, 1, rf::kHighlight);
        }
        if ((CallThis(rf::kPlayerFlags, Player(self, i)) & 1) != 0) {
            String extra;
            const Dword got = CallThis(rf::kPlayerString1c, Player(self, i), Addr(&extra));
            const bool bb = CallThis(rf::kCompareText, got, texts::kBb.address()) == 0;
            EraseAndTidy(&extra);
            if (bb) {
                reinterpret_cast<ui::CListView*>(list)->SetCellTextColor(i, 0, rf::kBbHighlight);
                reinterpret_cast<ui::CListView*>(list)->SetCellTextColor(i, 1, rf::kBbHighlight);
            }
        }
    }
}

void PlaceSelection(std::uintptr_t self, Dword selected, Dword firstShown, Dword shownOffset) {
    auto* list = reinterpret_cast<ui::CListView*>(self + rf::kPlayerList);
    const Dword selection = FindPlayer(self, selected);
    Dword top = 0;
    if (Field<Dword>(self, rf::kPlayerCount) >= list->GetFullyVisibleLineCount()) {
        top = FindPlayer(self, firstShown);
        if (top == rf::kNone) {
            const auto back = static_cast<std::int32_t>(selection - shownOffset);
            top = back < 0 ? 0 : static_cast<Dword>(back);
        }
        const Dword count = Field<Dword>(self, rf::kPlayerCount);
        if (top >= count - list->GetFullyVisibleLineCount()) {
            const Dword countAgain = Field<Dword>(self, rf::kPlayerCount);
            top = countAgain - list->GetFullyVisibleLineCount();
        }
    }
    list->ScrollTo(top);
    list->SelectLine(selection, 1);
}

void AppendMessage(std::uintptr_t self, std::uintptr_t messages, Dword k) {
    const auto message = [&] {
        return Field<Dword>(messages, rf::kVectorData) + CallThis(rf::kMessageIndex, messages, k) * rf::kMessageBytes;
    };
    auto* view = reinterpret_cast<ui::CTextView*>(self + rf::kChatView);
    if (CallThis(rf::kMessageSender, message()) == 0) {
        String text;
        const Dword got = CallThis(rf::kPlayerName, message(), Addr(&text));
        String line;
        msvc6::String_ConcatCharsLeft(&line, texts::kServerPrefix.c_str(), reinterpret_cast<const String*>(got));
        view->AppendLine(&line, 1);
        EraseAndTidy(&line);
        EraseAndTidy(&text);
        return;
    }
    const Dword line = FindPlayer(self, CallThis(rf::kMessageSender, message()));
    if (static_cast<std::int32_t>(line) < 0) {
        return;
    }
    const bool whispered = (CallThis(rf::kMessageFlags, message()) & 1) != 0;
    String text;
    const auto* got = reinterpret_cast<const String*>(
        static_cast<std::uintptr_t>(CallThis(rf::kPlayerName, message(), Addr(&text))));
    String who;
    const auto* name = reinterpret_cast<const String*>(
        static_cast<std::uintptr_t>(CallThis(rf::kPlayerName, Player(self, line), Addr(&who))));
    String prefix;
    msvc6::String_ConcatChars(&prefix, name, whispered ? texts::kWhispered.c_str() : texts::kColonSpace.c_str());
    String full;
    msvc6::String_ConcatString(&full, &prefix, got);
    view->AppendLine(&full, 1);
    EraseAndTidy(&full);
    EraseAndTidy(&prefix);
    EraseAndTidy(&who);
    EraseAndTidy(&text);
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_Refresh(std::uintptr_t self, void* edx, std::uintptr_t messages);
using RefreshFn = decltype(&CLobbyDialog_Refresh);

S3RE_HOOK(0x00449b40, CLobbyDialog_Refresh, RefreshFn, Original_CLobbyDialog_Refresh, CLobbyDialog_Refresh);

// Purpose: Redraws the lobby dialog after news from the lobby server: the
// title, the players list (keeping selection and scroll position), the
// games list, the private chat slots, and appends the new chat messages.
std::uint32_t __fastcall CLobbyDialog_Refresh(std::uintptr_t self, void*, std::uintptr_t messages) {
    const Dword selected = Field<Dword>(self, rf::kSelected);
    const Dword firstShown = Field<Dword>(self, rf::kFirstShown);
    const Dword shownOffset = Field<Dword>(self, rf::kShownOffset);
    reinterpret_cast<CLobbyDialog*>(self)->LayoutChatZone();
    SetTitle(self);
    FillPlayers(self);
    PlaceSelection(self, selected, firstShown, shownOffset);
    reinterpret_cast<CLobbyDialog*>(self)->FillGameList(self + rf::kGameList);
    reinterpret_cast<CLobbyDialog*>(self)->UpdatePrivateChatSlots();
    const Dword chats = Field<Dword>(self, rf::kPrivateChats);
    reinterpret_cast<ButtonFields*>(self + rf::kPrivateButton)
        ->SetChecked((chats & 0xffffff00u) | (chats != 0 ? 1u : 0u));
    Dword k = 0;
    for (; k < Field<Dword>(messages, rf::kVectorCount); ++k) {
        AppendMessage(self, messages, k);
    }
    return Field<Dword>(messages, rf::kVectorCount);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in a separate buffer: 0..4 players
// (records in the scene: flags +0x50 random; the vector's vtable a scene
// table whose find is faked: ids 100 + line for the players, -1 else),
// selected / firstShown / shownOffset ids and numbers around them; 0..4
// messages (sender +8: 0, a player's id or another; flags +0x1c). Faked:
// LayoutChatZone, TextAddress (a scene text), SetText (logs the by-value
// string, frees it), the list and text view calls, the vectors' index
// checks (the index), GetName / string +0x1c (a short string, by record),
// FillGameList, UpdatePrivateChatSlots, SetChecked. CPlayer(id) and
// ~CPlayer, the concatenations and compare run. Compared: scene, heap,
// calls, EAX.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kDialogBytes = 0x5ea0;
constexpr std::size_t kTextAt = 0x80;
constexpr std::size_t kVtable = 0xa0;
constexpr std::size_t kPlayersAt = 0x400;
constexpr std::size_t kMessagesAt = 0x800;  // the vector object
constexpr std::size_t kMessageData = 0x840;

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];

Dword Rel(std::uintptr_t p) {
    return p >= Addr(g_dialog) && p < Addr(g_dialog) + kDialogBytes ? static_cast<Dword>(p - Addr(g_dialog))
                                                                      : scene::Norm(static_cast<Dword>(p));
}
void LogText(Dword address) {
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(address));
    scene::Log({s->len, s->ptr == nullptr ? 0u : 1u});
    for (Dword i = 0; s->ptr != nullptr && i < s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
}

Dword __fastcall FakeSelf(std::uintptr_t self, void*) {
    scene::Log({0x44bb50u, Rel(self)});
    return 0;
}
Dword __fastcall FakeTextAddress(std::uintptr_t, void*, Dword id, Dword n) {
    scene::Log({0x5faaa0u, id, n});
    std::strcpy(reinterpret_cast<char*>(static_cast<std::uintptr_t>(scene::SceneAt(kTextAt))), "Raum");
    return scene::SceneAt(kTextAt);
}
Dword __fastcall FakeSetText(std::uintptr_t self, void*, String text) {
    scene::Log({0x41c810u, Rel(self)});
    LogText(static_cast<Dword>(Addr(&text)));
    msvc6::String_Tidy(&text, nullptr, 1);
    return 0;
}
Dword __fastcall FakeList0(std::uintptr_t self, void*) {
    scene::Log({0x423a70u, Rel(self)});
    return 0;
}
Dword __fastcall FakeList2(std::uintptr_t self, void*, Dword a, Dword b) {
    scene::Log({0x4240f0u, Rel(self), a, b});
    return 0;
}
Dword __fastcall FakeSetCell(std::uintptr_t self, void*, Dword line, Dword column, Dword text) {
    scene::Log({0x4245c0u, Rel(self), line, column});
    LogText(text);
    return 0;
}
Dword __fastcall FakeColor(std::uintptr_t self, void*, Dword line, Dword column, Dword color) {
    scene::Log({0x424780u, Rel(self), line, column, color});
    return 0;
}
Dword __fastcall FakeVisible(std::uintptr_t self, void*) {
    scene::Log({0x424570u, Rel(self)});
    return scene::Current().rng.Below(5);
}
Dword __fastcall FakeScroll(std::uintptr_t self, void*, Dword line) {
    scene::Log({0x425110u, Rel(self), line});
    return 0;
}
Dword __fastcall FakeSelect(std::uintptr_t self, void*, Dword line, Dword flag) {
    scene::Log({0x425090u, Rel(self), line, flag});
    return 0;
}
Dword __fastcall FakeIndex(std::uintptr_t self, void*, Dword index) {
    scene::Log({0x44d200u, Rel(self), index});
    return index;
}
Dword __fastcall FakeString(std::uintptr_t self, void*, Dword result) {
    scene::Log({0x5da3b0u, Rel(self)});
    static const char kChars[] = "BBxy";
    const Dword n = scene::Current().rng.Below(4);
    msvc6::String_FromChars(reinterpret_cast<String*>(static_cast<std::uintptr_t>(result)), nullptr,
                            kChars + (n == 2 ? 0 : 1), n == 2 ? 2 : n);
    return result;
}
Dword __fastcall FakeFind(std::uintptr_t self, void*, Dword player, Dword n, Dword line) {
    const Dword id = Field<Dword>(player, 4);
    scene::Log({0xf1d0u, Rel(self), id, n});
    const Dword count = Field<Dword>(self, rf::kVectorCount);
    if (id >= 100 && id < 100 + count) {
        Field<Dword>(line, 0) = id - 100;
        return 1;
    }
    return 0;
}
Dword __fastcall FakeFill(std::uintptr_t self, void*, Dword list) {
    scene::Log({0x44aeb0u, Rel(self), Rel(list)});
    return 0;
}
Dword __fastcall FakeChecked(std::uintptr_t self, void*, Dword flag) {
    scene::Log({0x41aa20u, Rel(self), flag});
    return 0;
}
Dword __fastcall FakeAppend(std::uintptr_t self, void*, Dword text, Dword flag) {
    scene::Log({0x420a40u, Rel(self), flag});
    LogText(text);
    return 0;
}

int Compare(test::Context& ctx, RefreshFn ours, int cases) {
    test::ScopedJump j1(rf::kLayoutChatZone, reinterpret_cast<const void*>(&FakeSelf));
    test::ScopedJump j2(rf::kTextAddress, reinterpret_cast<const void*>(&FakeTextAddress));
    test::ScopedJump j3(rf::kSetStaticText, reinterpret_cast<const void*>(&FakeSetText));
    test::ScopedJump j4(rf::kRemoveAllLines, reinterpret_cast<const void*>(&FakeList0));
    test::ScopedJump j5(rf::kAddLine, reinterpret_cast<const void*>(&FakeList2));
    test::ScopedJump j6(rf::kSetCellText, reinterpret_cast<const void*>(&FakeSetCell));
    test::ScopedJump j7(rf::kSetCellTextColor, reinterpret_cast<const void*>(&FakeColor));
    test::ScopedJump j8(rf::kVisibleLines, reinterpret_cast<const void*>(&FakeVisible));
    test::ScopedJump j9(rf::kScrollTo, reinterpret_cast<const void*>(&FakeScroll));
    test::ScopedJump j10(rf::kSelectLine, reinterpret_cast<const void*>(&FakeSelect));
    test::ScopedJump j11(rf::kPlayerIndex, reinterpret_cast<const void*>(&FakeIndex));
    test::ScopedJump j12(rf::kMessageIndex, reinterpret_cast<const void*>(&FakeIndex));
    test::ScopedJump j13(rf::kPlayerName, reinterpret_cast<const void*>(&FakeString));
    test::ScopedJump j14(rf::kPlayerString1c, reinterpret_cast<const void*>(&FakeString));
    test::ScopedJump j15(rf::kFillGameList, reinterpret_cast<const void*>(&FakeFill));
    test::ScopedJump j16(rf::kUpdatePrivateChats, reinterpret_cast<const void*>(&FakeSelf));
    test::ScopedJump j17(rf::kSetChecked, reinterpret_cast<const void*>(&FakeChecked));
    test::ScopedJump j18(rf::kAppendLine, reinterpret_cast<const void*>(&FakeAppend));
    static std::uint8_t initial[scene::kSceneBytes];
    static std::uint8_t dialogAfter[kDialogBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const auto putScene = [](std::size_t offset, Dword value) { std::memcpy(initial + offset, &value, 4); };
        const auto put = [](std::size_t offset, Dword value) { std::memcpy(g_dialogInitial + offset, &value, 4); };
        putScene(kVtable + rf::kFindSlot, static_cast<Dword>(Addr(&FakeFind)));
        const Dword players = fill.Below(5);
        put(rf::kPlayers, scene::SceneAt(kVtable));
        put(rf::kPlayers + rf::kVectorData, scene::SceneAt(kPlayersAt));
        put(rf::kPlayerCount, players);
        const auto pickId = [&] { return fill.Chance(1, 4) ? fill.Next32() : 100 + fill.Below(players + 2); };
        put(rf::kSelected, pickId());
        put(rf::kFirstShown, pickId());
        put(rf::kShownOffset, fill.Below(4) - 1);
        put(rf::kPrivateChats, fill.Chance(1, 2) ? 0 : fill.Next32());
        // The group name: empty (a string without buffer).
        put(rf::kGroupName + 4, 0);
        put(rf::kGroupName + 8, 0);
        put(rf::kGroupName + 12, 0);
        const Dword messages = fill.Below(5);
        putScene(kMessagesAt + rf::kVectorData, scene::SceneAt(kMessageData));
        putScene(kMessagesAt + rf::kVectorCount, messages);
        for (Dword k = 0; k < 4; ++k) {
            const Dword pick = fill.Below(4);
            putScene(kMessageData + k * rf::kMessageBytes + 8, pick == 0 ? 0 : pick == 1 ? fill.Next32()
                                                                                       : 100 + fill.Below(players + 1));
        }
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](RefreshFn f) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            return scene::Run(initial, options, [&] { return f(Addr(g_dialog), nullptr, scene::SceneAt(kMessagesAt)); });
        };
        const scene::Result a = run(Original_CLobbyDialog_Refresh);
        std::memcpy(dialogAfter, g_dialog, sizeof(dialogAfter));
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "Refresh", i)) {
            ++failures;
        } else if (std::memcmp(dialogAfter, g_dialog, sizeof(dialogAfter)) != 0) {
            ctx.Fail(__FILE__, __LINE__, "Refresh case %d: the dialog differs", i);
            ++failures;
        }
    }
    return failures;
}

}  // namespace

// Wrong: the scroll offset ignored.
std::uint32_t __fastcall WrongRefresh(std::uintptr_t self, void* edx, std::uintptr_t messages) {
    Field<Dword>(self, rf::kShownOffset) = 0;
    return CLobbyDialog_Refresh(self, edx, messages);
}

S3RE_TEST(LobbyRefresh_MatchOriginal) { S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_Refresh, 2000), 0); }

S3RE_TEST(LobbyRefresh_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongRefresh, 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

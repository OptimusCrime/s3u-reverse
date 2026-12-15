// CLobbyDialog::OnChatPlayerSelection (0x004449a0, Dirk\LobbyDialogs.cpp;
// a start Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall
// (a, index) ret 8: the action functor +0x2c2c of the chat player list.
//
// The dialog's player vector +0x5dfc (a WCValVector<LobbyClient::CPlayer>,
// entries of 0x54 bytes; data +8, length +0x14):
// - empty: +0x5e50 = 0, +0x5e4c = +0x5e48 = -1; EAX = -1;
// - otherwise the index is checked as the library does it inline: out of
//   range (signed) it becomes 0 (negative) or length - 1, after the error
//   hook NoOp 0x59f200 (the empty-vector branch of that check, 0x4449ed, is
//   dead: the length is not 0 here); +0x5e4c = that entry's id
//   (Folded_GetMember4 0x618250);
// - when the selected player +0x5e48 is -1: EAX = -1; otherwise a
//   CPlayer(+0x5e48) 0x5d9ec0 on the stack is looked up in the vector (its
//   virtual slot 0xc (&player, 1, &found), only when the length is not 0;
//   not found: -1), the player destroyed (~CPlayer 0x5da200; EAX = its) and
//   +0x5e50 = found - index (the unchecked argument), 0 when not found.
// Unwinding (funcinfo 0x635d18): state 0 destroys the player.

#include "game/call.h"
#include "game/tables.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
}  // namespace s3re::game

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace cs {
constexpr std::uint32_t kPlayers = 0x5dfc;         // WCValVector<CPlayer>
constexpr std::uint32_t kSelectedId = 0x5e48;      // the selected player's id (-1: none)
constexpr std::uint32_t kEntryId = 0x5e4c;         // the id of the entry at the index
constexpr std::uint32_t kSelectedOffset = 0x5e50;  // the selected player's position relative to the index
constexpr std::uint32_t kPlayerBytes = 0x54;       // sizeof(LobbyClient::CPlayer)
constexpr std::uint32_t kFindSlot = 0xc;           // WCValVector: index of (value, occurrence, &index)
constexpr Dword kNone = 0xffffffffu;

S3RE_CODE_CONSTANT std::uint32_t kVectorError = S3RE_CODE(0x0059f200, NoOp);  // NoOp (the library's error hook)
S3RE_CODE_CONSTANT std::uint32_t kPlayerWithId = S3RE_CODE(0x005d9ec0, LobbyClient_CPlayer_ConstructWithId);  // CPlayer(id)
S3RE_CODE_CONSTANT std::uint32_t kPlayerDestroy = S3RE_CODE(0x005da200, LobbyClient_CPlayer_Destroy);
}  // namespace cs

#pragma pack(push, 1)
struct PlayerVector {
    Dword vtable;
    Dword unknown04;
    Dword data;
    Dword capacity;
    Dword filled;
    Dword length;
};
#pragma pack(pop)

PlayerVector& Players(std::uintptr_t self) { return Field<PlayerVector>(self, cs::kPlayers); }

// The inlined index check (0x4449cc).
std::int32_t CheckedIndex(std::uintptr_t self, std::int32_t index) {
    PlayerVector& players = Players(self);
    const std::int32_t last = static_cast<std::int32_t>(players.length) - 1;
    if (index >= 0 && index <= last) {
        return index;
    }
    const std::int32_t checked = index < 0 ? 0 : last;
    CallThis(cs::kVectorError, Addr(&players));
    return checked;
}

// The selected player's position in the vector (-1: not found); EAX of
// ~CPlayer into `eax`.
std::int32_t FindSelected(std::uintptr_t self, Dword* eax) {
    alignas(4) std::uint8_t player[cs::kPlayerBytes];
    CallThis(cs::kPlayerWithId, Addr(player), Field<Dword>(self, cs::kSelectedId));
    std::int32_t position = -1;
    __try {
        PlayerVector& players = Players(self);
        Dword found = 0;
        if (players.length != 0) {
            using FindFn = Dword(__fastcall*)(std::uintptr_t, void*, Dword, Dword, Dword*);
            const auto find = *reinterpret_cast<const FindFn*>(players.vtable + cs::kFindSlot);
            if (find(Addr(&players), nullptr, Addr(player), 1, &found) != 0) {
                position = static_cast<std::int32_t>(found);
            }
        }
    } __finally {
        if (AbnormalTermination()) {
            CallThis(cs::kPlayerDestroy, Addr(player));
        }
    }
    *eax = CallThis(cs::kPlayerDestroy, Addr(player));
    return position;
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnChatPlayerSelection(CLobbyDialog* self, void* edx, Dword a, Dword index);
using OnChatPlayerSelectionFn = decltype(&CLobbyDialog_OnChatPlayerSelection);

S3RE_HOOK(0x004449a0, CLobbyDialog_OnChatPlayerSelection, OnChatPlayerSelectionFn,
          Original_CLobbyDialog_OnChatPlayerSelection, CLobbyDialog_OnChatPlayerSelection);

// Purpose: The chat player list's selection moved: remembers the id of the
// player at the new position and where the selected chat partner is
// relative to it (probably to keep the selection on screen).
std::uint32_t __fastcall CLobbyDialog_OnChatPlayerSelection(CLobbyDialog* self, void*, Dword, Dword index) {
    if (Players(reinterpret_cast<std::uintptr_t>(self)).length == 0) {
        self->shown_offset = 0;
        self->first_shown = cs::kNone;
        self->selected = cs::kNone;
        return cs::kNone;
    }
    const std::int32_t at = CheckedIndex(reinterpret_cast<std::uintptr_t>(self), static_cast<std::int32_t>(index));
    self->first_shown =
        CallThis(fn::kGetMember4, Players(reinterpret_cast<std::uintptr_t>(self)).data + static_cast<Dword>(at) * cs::kPlayerBytes);
    if (self->selected == cs::kNone) {
        return cs::kNone;
    }
    Dword eax = 0;
    const std::int32_t position = FindSelected(reinterpret_cast<std::uintptr_t>(self), &eax);
    self->shown_offset = position == -1 ? 0 : static_cast<Dword>(position) - index;
    return eax;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in a buffer of its own (compared too),
// its player vector's entries in the scene (real CPlayer(id) objects, 0..5
// of them; length sometimes past them is not used: the entries read are
// only the checked one), the vector's vtable the scene's fake one with slot
// 0xc answering found / not found and an index, and throwing a game
// exception now and then (the player must be destroyed). The selected id
// -1 a quarter of the time. CPlayer code runs on the fake heap. Compared:
// EAX, the dialog, the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kDialogBytes = 0x5e60;
constexpr std::size_t kEntries = 0x200;
constexpr std::uint32_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];

std::uint32_t FindResult(int slot, std::uint32_t, std::uint32_t* args) {
    test::Rng& rng = scene::Current().rng;
    if (slot != static_cast<int>(cs::kFindSlot)) {
        return 0;
    }
    if (rng.Chance(1, 10)) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)("x", "y", 1);
    }
    *reinterpret_cast<Dword*>(static_cast<std::uintptr_t>(args[2])) = rng.Below(8);
    return rng.Chance(1, 3) ? 0 : 1 + rng.Below(3);
}

int Compare(test::Context& ctx, OnChatPlayerSelectionFn ours, int cases) {
    scene::ThisSlot(cs::kFindSlot, 3);
    scene::Current().thisResult = FindResult;
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const auto put = [](std::size_t offset, Dword value) { std::memcpy(g_dialogInitial + offset, &value, 4); };
        const Dword count = fill.Chance(1, 6) ? 0 : 1 + fill.Below(5);
        put(cs::kPlayers, scene::ThisVtableAddress());
        put(cs::kPlayers + 8, scene::SceneAt(kEntries));
        put(cs::kPlayers + 0xc, count + fill.Below(3));
        put(cs::kPlayers + 0x10, count);
        put(cs::kPlayers + 0x14, count);
        put(cs::kSelectedId, fill.Chance(1, 4) ? cs::kNone : fill.Below(10));
        const Dword index = fill.Chance(1, 4) ? fill.Next32() : fill.Below(count + 3) - 1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](OnChatPlayerSelectionFn f, std::vector<std::uint8_t>* dialog) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            scene::Result r = scene::Run(initial, options, [&] {
                // The entries: real players (their ids 0..9), built in the run's heap.
                for (Dword k = 0; k < count; ++k) {
                    CallThis(cs::kPlayerWithId, scene::SceneAt(kEntries + k * cs::kPlayerBytes), k * 3 % 10);
                }
                return f(reinterpret_cast<CLobbyDialog*>(Addr(g_dialog)), nullptr, 5, index);
            });
            dialog->assign(g_dialog, g_dialog + kDialogBytes);
            return r;
        };
        std::vector<std::uint8_t> da;
        std::vector<std::uint8_t> db;
        const scene::Result a = run(Original_CLobbyDialog_OnChatPlayerSelection, &da);
        const scene::Result b = run(ours, &db);
        bool same = scene::Same(ctx, a, b, 0xffffffffu, "OnChatPlayerSelection", i);
        same &= S3RE_EXPECT_MEM_EQ(da.data(), db.data(), kDialogBytes);
        if (!same) {
            ++failures;
        }
    }
    scene::Current().thisResult = nullptr;
    return failures;
}

// Wrong: the offset is taken from the checked index.
std::uint32_t __fastcall WrongOnChatPlayerSelection(std::uintptr_t self, void* edx, Dword a, Dword index) {
    const Dword length = Players(self).length;
    if (length != 0 && static_cast<std::int32_t>(index) < 0) {
        index = 0;
    }
    return CLobbyDialog_OnChatPlayerSelection(reinterpret_cast<CLobbyDialog*>(self), edx, a, index);
}

}  // namespace

S3RE_TEST(LobbyChatPlayerSelection_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_OnChatPlayerSelection, 3000), 0);
}

S3RE_TEST(LobbyChatPlayerSelection_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<OnChatPlayerSelectionFn>(&WrongOnChatPlayerSelection), 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

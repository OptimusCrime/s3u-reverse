// CLobbyDialog::OnPrivateChatButton (0x00444f50, Dirk\LobbyDialogs.cpp;
// r20-part2; was Lobby_sub_444f50). thiscall (unused) ret 4; EAX is
// ~CPlayer's (a handler slot, no direct callers).
//   CPlayer own (0x5d9e20); under the shared data's lock (+0xc8): own =
//   the lobby client's (+0x160) own player (GetOwnPlayer 0x5dd3b0 into a
//   temporary, operator= 0x5da500, the temporary destroyed 0x5da200);
//   selected = +0x5e48 (the player picked in the player list):
//   - -1: message box (1) "Zuerst muß ein Spieler für den Chat ausgewählt
//     werden";
//   - the own player (EqualField4 0x606ac0 against CPlayer(selected)
//     0x5d9ec0, destroyed): message box (2) "Willst Du wirklich mit dir
//     selber quatschen?";
//   - otherwise, unless a private chat slot already has that partner
//     (+0x5e70, +0x5e74, +0x5e78) or the last slot is empty (+0x5e78 ==
//     -1; sic, as the original tests it): under the lock again: the client's OpenPrivateChat 0x5dd650
//     (the manager's (+0x164) state group (GetStateGroup 0x452390 (&group,
//     0)), &CPlayer(selected), 0); the group and the player destroyed;
//     then CLobbyDialog_OpenPrivateChat 0x44aba0 (selected, 0).
//   ~own.
// The message box texts are built inline (_Tidy, then a temporary assigned
// the text with strlen and copied: (x, 0, -1) by assign 0x401d60 for the
// first, by the copy constructor 0x4078a0 for the second) and destroyed
// inline (_Split, erase, _Tidy(true)).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0). Not mirrored: the unwinding (funcinfo of 0x635e0b), but
// for ~CLock of the shared data's lock (struct Lock's destructor).

#include "game/framework/framework_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menus_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstring>

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace pc {
constexpr int kSlots = 3;
constexpr Dword kNone = 0xffffffffu;
S3RE_CODE_CONSTANT std::uintptr_t kAddChatSlot = S3RE_CODE(0x0044aba0, CLobbyDialog_OpenPrivateChat);      // CLobbyDialog_OpenPrivateChat
constexpr Dword kBoxOk = 1;
constexpr Dword kBoxQuestion = 2;  // probably a yes/no box
}  // namespace pc

void ShowBox(CLobbyDialog* self, const char* text, TextTemp temp, Dword kind) {
    String message;
    BuildText(&message, text, EmptyStart::kTidy, temp);
    self->menu_thread->ShowMessageBox(&message, kind);
    EraseAndTidy(&message);
}

bool IsOwnPlayer(const Player& own, Dword selected) {
    msvc6::ObjectBytes<Player> player;
    player->ConstructWithId(selected);
    const bool same = own.IsSame(player.get());
    player->Destroy();
    return same;
}

void StartChat(CLobbyDialog* self) {
    WithSharedLock(self->shared, [&] {
        msvc6::ObjectBytes<Player> player;
        player->ConstructWithId(self->selected);
        msvc6::ObjectBytes<Group> group;
        const Group* const got = self->shared->lobby_manager->GetStateGroup(group.get(), 0);
        self->shared->lobby_client->OpenPrivateChat(got, player.get(), 0);
        group->Destroy();
        player->Destroy();
        self->OpenPrivateChat(self->selected, 0);
    });
}

}  // namespace

void __fastcall CLobbyDialog_OnPrivateChatButton(CLobbyDialog* self, void* edx, std::uintptr_t unused);
using OnPrivateChatFn = decltype(&CLobbyDialog_OnPrivateChatButton);

S3RE_HOOK(0x00444f50, CLobbyDialog_OnPrivateChatButton, decltype(&CLobbyDialog_OnPrivateChatButton), Original_CLobbyDialog_OnPrivateChatButton,
          CLobbyDialog_OnPrivateChatButton);

// Purpose: Starts a private chat with the player selected in the lobby's
// player list (in a free chat slot), or tells the player to pick someone
// else first.
void __fastcall CLobbyDialog_OnPrivateChatButton(CLobbyDialog* self, void*, std::uintptr_t) {
    msvc6::ObjectBytes<Player> own;
    own->Construct();
    WithSharedLock(self->shared, [&] {
        msvc6::ObjectBytes<Player> mine;
        own->Assign(self->shared->lobby_client->GetOwnPlayer(mine.get()));
        mine->Destroy();
    });
    const Dword selected = self->selected;
    if (selected == pc::kNone) {
        ShowBox(self, texts::kLobbyPickChatPartner.c_str(), TextTemp::kAssignCopy, pc::kBoxOk);
    } else if (IsOwnPlayer(*own.get(), selected)) {
        ShowBox(self, texts::kLobbyChatWithYourself.c_str(), TextTemp::kAssign, pc::kBoxQuestion);
    } else {
        bool open = false;
        for (int k = 0; k < pc::kSlots; ++k) {
            open |= self->slot_ids[k] == selected;
            if (open) {
                break;
            }
        }
        if (!open && self->slot_ids[pc::kSlots - 1] != pc::kNone) {
            StartChat(self);
        }
    }
    own->Destroy();
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in a separate buffer (selected -1, one
// of the slots' ids, the own player's id or random; slots -1 or random),
// the shared data at scene +0x100. Faked: the lock, GetOwnPlayer (a real
// CPlayer(id 7)), ShowMessageBox (by contents), GetStateGroup (a real
// CGroup()), OpenPrivateChat (the player's id) and OpenPrivateChat slot
// (0x44aba0, its arguments). CPlayer code and the strings run. Compared:
// scene, heap, calls, EAX.
// ---------------------------------------------------------------------------

namespace {

namespace pc {
constexpr std::uint32_t kSharedData = 0xc8;
constexpr std::uint32_t kSelectedPlayer = 0x5e48;
constexpr std::uint32_t kSlotIds = 0x5e70;
S3RE_CODE_CONSTANT std::uintptr_t kPlayerWithId = S3RE_CODE(0x005d9ec0, LobbyClient_CPlayer_ConstructWithId);   // CPlayer(id)
S3RE_CODE_CONSTANT std::uintptr_t kGetOwnPlayer = S3RE_CODE(0x005dd3b0, LobbyClient_CLobbyClient_GetOwnPlayer);
S3RE_CODE_CONSTANT std::uintptr_t kOpenPrivateChat = S3RE_CODE(0x005dd650, LobbyClient_CLobbyClient_OpenPrivateChat);  // CLobbyClient::OpenPrivateChat
S3RE_CODE_CONSTANT std::uintptr_t kGetStateGroup = S3RE_CODE(0x00452390, CLobbyManager_GetStateGroup);
S3RE_CODE_CONSTANT std::uintptr_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);
S3RE_CODE_CONSTANT std::uintptr_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);
}  // namespace pc

namespace scene = test::scene;

constexpr std::size_t kDialogBytes = 0x5e80;
constexpr std::size_t kShared = 0x100;
constexpr Dword kOwnId = 7;

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];

Dword __fastcall FakeGetLock(std::uintptr_t self, void*) {
    scene::Log({0x4672d0u, scene::Norm(static_cast<Dword>(self))});
    return 0x1234;
}
Dword __fastcall FakeLock(std::uintptr_t, void*, Dword section) {
    scene::Log({0x60da00u, section});
    return 0;
}
Dword __fastcall FakeUnlock(std::uintptr_t, void*) {
    scene::Log({0x60da20u});
    return 0x77;
}
Dword __fastcall FakeOwnPlayer(std::uintptr_t self, void*, Dword result) {
    scene::Log({0x5dd3b0u, scene::Norm(static_cast<Dword>(self))});
    CallThis(pc::kPlayerWithId, result, kOwnId);
    return result;
}
Dword __fastcall FakeShow(std::uintptr_t self, void*, Dword text, Dword kind) {
    scene::Log({0x496d50u, scene::Norm(static_cast<Dword>(self)), kind});
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(text));
    scene::Log({s->len, s->ptr == nullptr ? 0u : 1u});
    for (Dword i = 0; s->ptr != nullptr && i < s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
    return 0;
}
Dword __fastcall FakeStateGroup(std::uintptr_t self, void*, Dword result, Dword which) {
    scene::Log({0x452390u, scene::Norm(static_cast<Dword>(self)), which});
    CallThis(fn::kGroupDefault, result);
    return result;
}
Dword __fastcall FakeOpenChat(std::uintptr_t self, void*, Dword group, Dword player, Dword zero) {
    scene::Log({0x5dd650u, scene::Norm(static_cast<Dword>(self)), Field<Dword>(player, 4), zero});
    (void)group;
    return 0;
}
Dword __fastcall FakeAddSlot(std::uintptr_t self, void*, Dword id, Dword zero) {
    scene::Log({0x44aba0u, static_cast<Dword>(self - Addr(g_dialog)), id, zero});
    return 0;
}

int Compare(test::Context& ctx, OnPrivateChatFn ours, int cases) {
    test::ScopedJump j1(pc::kGetLock, reinterpret_cast<const void*>(&FakeGetLock));
    test::ScopedJump j2(pc::kLockConstruct, reinterpret_cast<const void*>(&FakeLock));
    test::ScopedJump j3(pc::kLockDestroy, reinterpret_cast<const void*>(&FakeUnlock));
    test::ScopedJump j4(pc::kGetOwnPlayer, reinterpret_cast<const void*>(&FakeOwnPlayer));
    test::ScopedJump j5(pc::kShowMessageBox, reinterpret_cast<const void*>(&FakeShow));
    test::ScopedJump j6(pc::kGetStateGroup, reinterpret_cast<const void*>(&FakeStateGroup));
    test::ScopedJump j7(pc::kOpenPrivateChat, reinterpret_cast<const void*>(&FakeOpenChat));
    test::ScopedJump j8(pc::kAddChatSlot, reinterpret_cast<const void*>(&FakeAddSlot));
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const auto put = [](std::size_t offset, Dword value) { std::memcpy(g_dialogInitial + offset, &value, 4); };
        put(pc::kSharedData, scene::SceneAt(kShared));
        Dword slots[3];
        for (int k = 0; k < 3; ++k) {
            slots[k] = fill.Chance(1, 3) ? pc::kNone : 100 + fill.Below(4);
            put(pc::kSlotIds + 4 * k, slots[k]);
        }
        const Dword pick = fill.Below(5);
        put(pc::kSelectedPlayer, pick == 0 ? pc::kNone : pick == 1 ? kOwnId : pick == 2 ? slots[fill.Below(3)]
                                                                                        : 100 + fill.Below(6));
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](OnPrivateChatFn f) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            return scene::Run(initial, options, [&] { return f(reinterpret_cast<CLobbyDialog*>(Addr(g_dialog)), nullptr, 3); });
        };
        const scene::Result a = run(test::AnyFunction(Original_CLobbyDialog_OnPrivateChatButton));
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "OnPrivateChatButton", i)) {
            ++failures;
        }
    }
    return failures;
}

}  // namespace

// Wrong: a chat is started even when the last slot is empty.
std::uint32_t __fastcall WrongOnPrivateChatButton(CLobbyDialog* self, void* edx, Dword unused) {
    Dword& last = Field<Dword>(reinterpret_cast<std::uintptr_t>(self), pc::kSlotIds + 8);
    const Dword saved = last;
    if (saved == pc::kNone) {
        last = 12345;
    }
    CLobbyDialog_OnPrivateChatButton(self, edx, unused);
    const std::uint32_t result = 0;
    last = saved;
    return result;
}

S3RE_TEST(LobbyOnPrivateChatButton_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, test::AnyFunction(&CLobbyDialog_OnPrivateChatButton), 2000), 0);
}

S3RE_TEST(LobbyOnPrivateChatButton_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<OnPrivateChatFn>(&WrongOnPrivateChatButton), 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

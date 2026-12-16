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
//     then LobbyDialog_OpenPrivateChat 0x44aba0 (selected, 0).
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
constexpr std::uint32_t kSharedData = 0xc8;
constexpr std::uint32_t kSharedClient = 0x160;
constexpr std::uint32_t kSharedManager = 0x164;
constexpr std::uint32_t kSelectedPlayer = 0x5e48;
constexpr std::uint32_t kSlotIds = 0x5e70;
constexpr int kSlots = 3;
constexpr Dword kNone = 0xffffffffu;
constexpr std::uint32_t kPlayerBytes = 0x54;  // sizeof(LobbyClient::CPlayer)

S3RE_CODE_CONSTANT std::uint32_t kPlayerDefault = S3RE_CODE(0x005d9e20, LobbyClient_CPlayer_Construct);  // CPlayer()
S3RE_CODE_CONSTANT std::uint32_t kPlayerWithId = S3RE_CODE(0x005d9ec0, LobbyClient_CPlayer_ConstructWithId);   // CPlayer(id)
S3RE_CODE_CONSTANT std::uint32_t kPlayerAssign = S3RE_CODE(0x005da500, LobbyClient_CPlayer_Assign);
S3RE_CODE_CONSTANT std::uint32_t kPlayerDestroy = S3RE_CODE(0x005da200, LobbyClient_CPlayer_Destroy);
S3RE_CODE_CONSTANT std::uint32_t kGetOwnPlayer = S3RE_CODE(0x005dd3b0, LobbyClient_CLobbyClient_GetOwnPlayer);
S3RE_CODE_CONSTANT std::uint32_t kOpenPrivateChat = S3RE_CODE(0x005dd650, LobbyClient_CLobbyClient_OpenPrivateChat);  // CLobbyClient::OpenPrivateChat
S3RE_CODE_CONSTANT std::uint32_t kGetStateGroup = S3RE_CODE(0x00452390, CLobbyManager_GetStateGroup);
S3RE_CODE_CONSTANT std::uint32_t kAddChatSlot = S3RE_CODE(0x0044aba0, LobbyDialog_OpenPrivateChat);      // LobbyDialog_OpenPrivateChat
S3RE_CODE_CONSTANT std::uint32_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);
S3RE_CODE_CONSTANT std::uint32_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);
S3RE_CODE_CONSTANT std::uint32_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);
S3RE_CODE_CONSTANT std::uint32_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);
constexpr Dword kBoxOk = 1;
constexpr Dword kBoxQuestion = 2;  // probably a yes/no box
}  // namespace pc

struct Lock {
    alignas(4) std::uint8_t bytes[0x10];
    bool held = true;
    explicit Lock(std::uintptr_t shared) {
        CallThis(pc::kLockConstruct, Addr(bytes), CallThis(pc::kGetLock, shared));
    }
    void Release() {
        held = false;
        reinterpret_cast<framework::CLock*>(bytes)->Unlock();
    }
    ~Lock() {
        if (held) {  // ~CLock on the unwind, as the original's EH states 1 and 14
            reinterpret_cast<framework::CLock*>(bytes)->Unlock();
        }
    }
    Lock(const Lock&) = delete;
    Lock& operator=(const Lock&) = delete;
};

void ShowBox(CLobbyDialog* self, const char* text, TextTemp temp, Dword kind) {
    String message;
    BuildText(&message, text, EmptyStart::kTidy, temp);
    self->menu_thread->ShowMessageBox(Addr(&message), kind);
    EraseAndTidy(&message);
}

bool IsOwnPlayer(const std::uint8_t* own, Dword selected) {
    alignas(4) std::uint8_t player[pc::kPlayerBytes];
    CallThis(pc::kPlayerWithId, Addr(player), selected);
    const bool same = (CallThis(fn::kGroupEquals, Addr(own), Addr(player)) & 0xff) != 0;
    CallThis(pc::kPlayerDestroy, Addr(player));
    return same;
}

void StartChat(CLobbyDialog* self, Dword selected) {
    const std::uintptr_t shared = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->shared));
    Lock lock(shared);
    alignas(4) std::uint8_t player[pc::kPlayerBytes];
    CallThis(pc::kPlayerWithId, Addr(player), self->selected);
    alignas(4) std::uint8_t group[kGroupBytes];
    const Dword got =
        reinterpret_cast<CLobbyManager*>(Field<Dword>(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->shared)), pc::kSharedManager))
            ->GetStateGroup(Addr(group), 0);
    CallThis(pc::kOpenPrivateChat, Field<Dword>(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->shared)), pc::kSharedClient), got,
             Addr(player), 0);
    CallThis(fn::kGroupDestroy, Addr(group));
    CallThis(pc::kPlayerDestroy, Addr(player));
    CallThis(pc::kAddChatSlot, reinterpret_cast<std::uintptr_t>(self), self->selected, 0);
    lock.Release();
    (void)selected;
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnPrivateChatButton(CLobbyDialog* self, void* edx, Dword unused);
using OnPrivateChatFn = decltype(&CLobbyDialog_OnPrivateChatButton);

S3RE_HOOK(0x00444f50, CLobbyDialog_OnPrivateChatButton, OnPrivateChatFn, Original_CLobbyDialog_OnPrivateChatButton,
          CLobbyDialog_OnPrivateChatButton);

// Purpose: Starts a private chat with the player selected in the lobby's
// player list (in a free chat slot), or tells the player to pick someone
// else first.
std::uint32_t __fastcall CLobbyDialog_OnPrivateChatButton(CLobbyDialog* self, void*, Dword) {
    alignas(4) std::uint8_t own[pc::kPlayerBytes];
    CallThis(pc::kPlayerDefault, Addr(own));
    {
        Lock lock(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->shared)));
        alignas(4) std::uint8_t mine[pc::kPlayerBytes];
        const std::uintptr_t shared = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->shared));
        const Dword got = CallThis(pc::kGetOwnPlayer, Field<Dword>(shared, pc::kSharedClient), Addr(mine));
        CallThis(pc::kPlayerAssign, Addr(own), got);
        CallThis(pc::kPlayerDestroy, Addr(mine));
        lock.Release();
    }
    const Dword selected = self->selected;
    if (selected == pc::kNone) {
        ShowBox(self, texts::kLobbyPickChatPartner.c_str(), TextTemp::kAssignCopy, pc::kBoxOk);
    } else if (IsOwnPlayer(own, selected)) {
        ShowBox(self, texts::kLobbyChatWithYourself.c_str(), TextTemp::kAssign, pc::kBoxQuestion);
    } else {
        bool open = false;
        for (int k = 0; k < pc::kSlots; ++k) {
            open |= Field<Dword>(reinterpret_cast<std::uintptr_t>(self), pc::kSlotIds + 4 * k) == selected;
            if (open) {
                break;
            }
        }
        if (!open && Field<Dword>(reinterpret_cast<std::uintptr_t>(self), pc::kSlotIds + 4 * (pc::kSlots - 1)) != pc::kNone) {
            StartChat(self, selected);
        }
    }
    return CallThis(pc::kPlayerDestroy, Addr(own));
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
        const scene::Result a = run(Original_CLobbyDialog_OnPrivateChatButton);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "OnPrivateChatButton", i)) {
            ++failures;
        }
    }
    return failures;
}

}  // namespace

// Wrong: a chat is started even when the last slot is empty.
std::uint32_t __fastcall WrongOnPrivateChatButton(std::uintptr_t self, void* edx, Dword unused) {
    Dword& last = Field<Dword>(self, pc::kSlotIds + 8);
    const Dword saved = last;
    if (saved == pc::kNone) {
        last = 12345;
    }
    const std::uint32_t result = CLobbyDialog_OnPrivateChatButton(reinterpret_cast<CLobbyDialog*>(self), edx, unused);
    last = saved;
    return result;
}

S3RE_TEST(LobbyOnPrivateChatButton_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_OnPrivateChatButton, 2000), 0);
}

S3RE_TEST(LobbyOnPrivateChatButton_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<OnPrivateChatFn>(&WrongOnPrivateChatButton), 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

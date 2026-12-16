// CLobbyDialog::OnSendChat (0x00443de0, Dirk\LobbyDialogs.cpp; r20-part2;
// was Lobby_sub_443de0). thiscall (unused) ret 4; EAX is what the final
// _Tidy left (not used: a handler slot, no direct callers).
//   string text (_Tidy(false));
//   under the menu shared data's lock (+0xc8: GetLock 0x4672d0, CLock):
//     when the lobby manager's (+0xc8 -> +0x164) state group
//     (GetStateGroup 0x452390 (&group, 0), destroyed 0x5dac50 right away)
//     has its byte +0x28 set (folded getter 0x4373c0):
//       text = the chat edit control's (+0x2a5c) text (GetText 0x418a10
//       into a temporary, assign(x, 0, npos), the temporary destroyed
//       inline); when text is not empty (compare(0, len, "", 0)
//       0x40a140): manager->SendGroupChat(&text) 0x454140;
//       the edit control gets an empty text (built inline from "":
//       _Tidy, assign("", 0), copy, assign) (SetText 0x418b40);
//   text destroyed inline (_Split, erase(0, npos), _Tidy(true)).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0). Not mirrored: the unwinding (funcinfo of 0x635b89) of
// the group and the strings (only out-of-memory could throw); the lock's
// ~CLock is (EH state 1).

#include "game/framework/framework_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/lobby_manager_layout.h"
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

namespace sc {
constexpr std::uint32_t kSharedData = 0xc8;
constexpr std::uint32_t kSharedManager = 0x164;
constexpr std::uint32_t kChatEdit = 0x2a5c;  // CEditControl
S3RE_CODE_CONSTANT std::uint32_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);
S3RE_CODE_CONSTANT std::uint32_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);
S3RE_CODE_CONSTANT std::uint32_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);
S3RE_CODE_CONSTANT std::uint32_t kGetStateGroup = S3RE_CODE(0x00452390, CLobbyManager_GetStateGroup);  // CLobbyManager::GetStateGroup
S3RE_CODE_CONSTANT std::uint32_t kGroupByte28 = S3RE_CODE(0x004373c0, GameSettings_IsSavegame);    // folded getter: AL = byte +0x28
S3RE_CODE_CONSTANT std::uint32_t kEditGetText = S3RE_CODE(0x00418a10, CEditControl_GetText);
S3RE_CODE_CONSTANT std::uint32_t kEditSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);
S3RE_CODE_CONSTANT std::uint32_t kComparePosChars = S3RE_CODE(0x0040a140, String_CompareChars);  // compare(pos, n, const char*, count)
S3RE_CODE_CONSTANT std::uint32_t kSendGroupChat = S3RE_CODE(0x00454140, CLobbyManager_SendGroupChat);    // CLobbyManager::SendGroupChat
}  // namespace sc

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnSendChat(CLobbyDialog* self, void* edx, Dword unused);
using OnSendChatFn = decltype(&CLobbyDialog_OnSendChat);

S3RE_HOOK(0x00443de0, CLobbyDialog_OnSendChat, OnSendChatFn, Original_CLobbyDialog_OnSendChat, CLobbyDialog_OnSendChat);

// Purpose: Sends the text typed into the lobby's chat line to the current
// group (when the lobby is in a group) and empties the chat line.
std::uint32_t __fastcall CLobbyDialog_OnSendChat(CLobbyDialog* self, void*, Dword) {
    String text;
    text.allocator = 0;  // an uninitialized frame byte in the original
    msvc6::String_Tidy(&text, nullptr, 0);
    const std::uintptr_t shared = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->shared));
    alignas(4) std::uint8_t lock[0x10];
    CallThis(sc::kLockConstruct, Addr(lock), CallThis(sc::kGetLock, shared));
    __try {
        auto* manager = reinterpret_cast<CLobbyManager*>(Field<Dword>(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->shared)), sc::kSharedManager));
        alignas(4) std::uint8_t group[kGroupBytes];
        const Dword got = manager->GetStateGroup(Addr(group), 0);
        const bool inGroup = (CallThis(sc::kGroupByte28, got) & 0xff) != 0;
        CallThis(fn::kGroupDestroy, Addr(group));
        if (inGroup) {
            const std::uintptr_t edit = reinterpret_cast<std::uintptr_t>(self) + sc::kChatEdit;
            String typed;
            const Dword typedAt = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(reinterpret_cast<ui::CEditControl*>(edit)->GetText(&typed)));
            msvc6::String_AssignSubstr(&text, nullptr, reinterpret_cast<const String*>(typedAt), 0,
                                       msvc6::detail::Npos());
            EraseAndTidy(&typed);
            if (CallThis(sc::kComparePosChars, Addr(&text), 0, text.len, texts::kEmpty.address(), 0) != 0) {
                reinterpret_cast<CLobbyManager*>(Field<Dword>(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->shared)), sc::kSharedManager))
                    ->SendGroupChat(Addr(&text));
            }
            String empty;
            BuildText(&empty, texts::kEmpty.c_str(), EmptyStart::kTidy, TextTemp::kAssign);
            reinterpret_cast<ui::CEditControl*>(edit)->SetText(Addr(&empty));
            EraseAndTidy(&empty);
        }
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 1
            reinterpret_cast<framework::CLock*>(lock)->Unlock();
        }
    }
    reinterpret_cast<framework::CLock*>(lock)->Unlock();
    EraseAndTidy(&text);
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in a separate buffer, the shared data at
// scene +0x100 (manager +0x164). Faked: the lock, GetStateGroup (writes the
// byte +0x28 of the result: 0 or 1; the result's other bytes untouched),
// ~CGroup, the edit control's GetText (a text of 0..5 characters) and
// SetText (by contents) and SendGroupChat (by contents). Compared: scene,
// heap, calls (EAX not).
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kDialogBytes = 0x2b00;
constexpr std::size_t kShared = 0x100;

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];

void LogText(Dword address) {
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(address));
    scene::Log({s->len, s->ptr == nullptr ? 0u : 1u});
    for (Dword i = 0; s->ptr != nullptr && i < s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
}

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
Dword __fastcall FakeStateGroup(std::uintptr_t self, void*, Dword result, Dword which) {
    scene::Log({0x452390u, scene::Norm(static_cast<Dword>(self)), which});
    reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(result))[0x28] =
        scene::Current().rng.Chance(2, 3) ? 1 : 0;
    return result;
}
Dword __fastcall FakeGroupDestroy(std::uintptr_t, void*) {
    scene::Log({0x5dac50u});
    return 0;
}
Dword __fastcall FakeGetText(std::uintptr_t self, void*, Dword result) {
    scene::Log({0x418a10u, static_cast<Dword>(self - Addr(g_dialog))});
    static const char kTexts[] = "hallo";
    const Dword n = scene::Current().rng.Below(6);
    msvc6::String_FromChars(reinterpret_cast<String*>(static_cast<std::uintptr_t>(result)), nullptr, kTexts, n);
    return result;
}
Dword __fastcall FakeSetText(std::uintptr_t self, void*, Dword text) {
    scene::Log({0x418b40u, static_cast<Dword>(self - Addr(g_dialog))});
    LogText(text);
    return 0;
}
Dword __fastcall FakeSend(std::uintptr_t self, void*, Dword text) {
    scene::Log({0x454140u, scene::Norm(static_cast<Dword>(self))});
    LogText(text);
    return 0;
}

int Compare(test::Context& ctx, OnSendChatFn ours, int cases) {
    test::ScopedJump j1(sc::kGetLock, reinterpret_cast<const void*>(&FakeGetLock));
    test::ScopedJump j2(sc::kLockConstruct, reinterpret_cast<const void*>(&FakeLock));
    test::ScopedJump j3(sc::kLockDestroy, reinterpret_cast<const void*>(&FakeUnlock));
    test::ScopedJump j4(sc::kGetStateGroup, reinterpret_cast<const void*>(&FakeStateGroup));
    test::ScopedJump j5(fn::kGroupDestroy, reinterpret_cast<const void*>(&FakeGroupDestroy));
    test::ScopedJump j6(sc::kEditGetText, reinterpret_cast<const void*>(&FakeGetText));
    test::ScopedJump j7(sc::kEditSetText, reinterpret_cast<const void*>(&FakeSetText));
    test::ScopedJump j8(sc::kSendGroupChat, reinterpret_cast<const void*>(&FakeSend));
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const Dword shared = scene::SceneAt(kShared);
        std::memcpy(g_dialogInitial + sc::kSharedData, &shared, 4);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](OnSendChatFn f) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            return scene::Run(initial, options, [&] {
                f(reinterpret_cast<CLobbyDialog*>(Addr(g_dialog)), nullptr, 3);
                return 0u;
            });
        };
        const scene::Result a = run(Original_CLobbyDialog_OnSendChat);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0, "OnSendChat", i)) {
            ++failures;
        }
    }
    return failures;
}

}  // namespace

// Wrong: an empty chat line is sent too (no compare).
std::uint32_t __fastcall WrongOnSendChat(std::uintptr_t self, void*, Dword) {
    String text;
    text.allocator = 0;
    msvc6::String_Tidy(&text, nullptr, 0);
    const std::uintptr_t shared = Field<Dword>(self, sc::kSharedData);
    alignas(4) std::uint8_t lock[0x10];
    CallThis(sc::kLockConstruct, Addr(lock), CallThis(sc::kGetLock, shared));
    const std::uintptr_t manager = Field<Dword>(shared, sc::kSharedManager);
    alignas(4) std::uint8_t group[kGroupBytes];
    const bool inGroup = (CallThis(sc::kGroupByte28, CallThis(sc::kGetStateGroup, manager, Addr(group), 0)) & 0xff) != 0;
    CallThis(fn::kGroupDestroy, Addr(group));
    if (inGroup) {
        String typed;
        const Dword typedAt = CallThis(sc::kEditGetText, self + sc::kChatEdit, Addr(&typed));
        msvc6::String_AssignSubstr(&text, nullptr, reinterpret_cast<const String*>(typedAt), 0, msvc6::detail::Npos());
        EraseAndTidy(&typed);
        CallThis(sc::kSendGroupChat, manager, Addr(&text));
        String empty;
        BuildText(&empty, texts::kEmpty.c_str(), EmptyStart::kTidy, TextTemp::kAssign);
        CallThis(sc::kEditSetText, self + sc::kChatEdit, Addr(&empty));
        EraseAndTidy(&empty);
    }
    CallThis(sc::kLockDestroy, Addr(lock));
    EraseAndTidy(&text);
    return 0;
}

S3RE_TEST(LobbyOnSendChat_MatchOriginal) { S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_OnSendChat, 2000), 0); }

S3RE_TEST(LobbyOnSendChat_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<OnSendChatFn>(&WrongOnSendChat), 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

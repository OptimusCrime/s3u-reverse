// CLobbyDialog::OnPrivateChatSend (0x00445700, Dirk\LobbyDialogs.cpp;
// r20-part2; was Lobby_sub_445700). thiscall (sender) ret 4; EAX is what
// the final _Tidy left (a handler slot, no direct callers; not compared).
//   string text (_Tidy(false));
//   the private chat slot k whose send button (+0x43b4, +0x4434, +0x44b4;
//   the element through the button's vbptr) is `sender` (else
//   Win32::ThrowAssertmentFailed 0x6119b0 ("Invalid sender",
//   LobbyDialogs.cpp, 1625), which throws): partner = the slot's id
//   (+0x5e70 + 4k); text = the slot's edit control's (+0x4204, +0x4294,
//   +0x4324) text (GetText 0x418a10 into a temporary, assign(x, 0, npos),
//   the temporary destroyed inline); the edit control gets an empty text
//   (built inline from "") (SetText 0x418b40);
//   when text is not "" (compare 0x40a0e0): under the shared data's lock
//   (+0xc8): the lobby client's (+0x160) SendPrivateChatMessage 0x5dd6b0
//   (&CPrivateChat(partner) 0x5dc5f0, &text), the chat destroyed 0x5dc6f0;
//   text destroyed inline (erase, _Tidy(true)).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0). Not mirrored: the unwinding (funcinfo of 0x635fa3), but
// for ~CLock of the shared data's lock (EH state 22); the assert's throw
// leaves only the empty text behind (no allocation).

#include "game/framework/framework_layout.h"
#include "game/ui/controls_layout.h"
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

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
}  // namespace s3re::game

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace cs {
constexpr std::int32_t kInvalidSenderLine = 1625;
S3RE_CODE_CONSTANT std::uintptr_t kCompareText = S3RE_CODE(0x0040a0e0, String_CompareText);
constexpr std::uint32_t kThrowAssert = 0x006119b0;      // Win32::ThrowAssertmentFailed
}  // namespace cs

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnPrivateChatSend(CLobbyDialog* self, void* edx, ui::CScreenElement* sender);
using OnChatSendFn = decltype(&CLobbyDialog_OnPrivateChatSend);

S3RE_HOOK(0x00445700, CLobbyDialog_OnPrivateChatSend, OnChatSendFn, Original_CLobbyDialog_OnPrivateChatSend,
          CLobbyDialog_OnPrivateChatSend);

// Purpose: Sends the line typed into one of the three private chat windows
// to that chat's partner and empties the line.
std::uint32_t __fastcall CLobbyDialog_OnPrivateChatSend(CLobbyDialog* self, void*, ui::CScreenElement* sender) {
    String text;
    StartEmpty(&text);
    int slot = 0;
    while (slot < 3 && self->private_send_buttons[slot].Element() != sender) {
        ++slot;
    }
    if (slot == 3) {
        S3RE_CALL(cs::kThrowAssert, Win32_ThrowAssertmentFailed)(texts::kInvalidSender, texts::kLobbyDialogsFile,
                                                                 cs::kInvalidSenderLine);
        return 0;  // not reached: the assert throws
    }
    const Dword partner = self->slot_ids[slot];
    ui::CEditControl& edit = self->private_edits[slot];
    String typed;
    text.AssignSubstr(edit.GetText(&typed), 0, msvc6::detail::Npos());
    EraseAndTidy(&typed);
    String empty;
    BuildEmpty(&empty, EmptyStart::kTidy);
    edit.SetText(&empty);
    EraseAndTidy(&empty);
    if (static_cast<std::uint32_t>(S3RE_CALL(cs::kCompareText, msvc6::String_CompareText)(&text, nullptr, texts::kEmpty.c_str())) != 0) {
        WithSharedLock(self->shared, [&] {
            msvc6::ObjectBytes<PrivateChat> chat;
            chat->ConstructWithId(partner);
            self->shared->lobby_client->SendPrivateChatMessage(chat.get(), &text);
            chat->Destroy();
        });
    }
    EraseAndTidy(&text);
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in a separate buffer (the three buttons'
// vbptrs lead to vbtables in the buffer; slot ids random), the shared data
// at scene +0x100; the sender one of the buttons' elements or another
// address (the assert throws; caught by the scene). Faked: the lock, the
// edit controls' GetText (0..4 characters) and SetText (by contents) and
// SendPrivateChatMessage (the chat's partner id, the text by contents).
// CPrivateChat code and the strings run. Compared: scene, heap, calls,
// the throw.
// ---------------------------------------------------------------------------

namespace {

namespace cs {
constexpr std::uint32_t kSharedData = 0xc8;
constexpr std::uint32_t kSendButtons[] = {0x43b4, 0x4434, 0x44b4};
constexpr std::uint32_t kButtonVbPtr = 0x4;
S3RE_CODE_CONSTANT std::uintptr_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);
S3RE_CODE_CONSTANT std::uintptr_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kEditGetText = S3RE_CODE(0x00418a10, CEditControl_GetText);
S3RE_CODE_CONSTANT std::uintptr_t kEditSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);
S3RE_CODE_CONSTANT std::uintptr_t kSendPrivateChat = S3RE_CODE(0x005dd6b0, LobbyClient_CLobbyClient_SendPrivateChatMessage);  // CLobbyClient::SendPrivateChatMessage
}  // namespace cs

namespace scene = test::scene;

constexpr std::size_t kDialogBytes = 0x5ec0;
constexpr std::size_t kVbTables = 0x5e90;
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
Dword __fastcall FakeGetText(std::uintptr_t self, void*, Dword result) {
    scene::Log({0x418a10u, static_cast<Dword>(self - Addr(g_dialog))});
    const Dword n = scene::Current().rng.Below(5);
    msvc6::String_FromChars(reinterpret_cast<String*>(static_cast<std::uintptr_t>(result)), nullptr, "moin", n);
    return result;
}
Dword __fastcall FakeSetText(std::uintptr_t self, void*, Dword text) {
    scene::Log({0x418b40u, static_cast<Dword>(self - Addr(g_dialog))});
    LogText(text);
    return 0;
}
Dword __fastcall FakeSend(std::uintptr_t self, void*, Dword chat, Dword text) {
    scene::Log({0x5dd6b0u, scene::Norm(static_cast<Dword>(self)), Field<Dword>(chat, 0x124)});
    LogText(text);
    return 0;
}

int Compare(test::Context& ctx, OnChatSendFn ours, int cases) {
    test::ScopedJump j1(cs::kGetLock, reinterpret_cast<const void*>(&FakeGetLock));
    test::ScopedJump j2(cs::kLockConstruct, reinterpret_cast<const void*>(&FakeLock));
    test::ScopedJump j3(cs::kLockDestroy, reinterpret_cast<const void*>(&FakeUnlock));
    test::ScopedJump j4(cs::kEditGetText, reinterpret_cast<const void*>(&FakeGetText));
    test::ScopedJump j5(cs::kEditSetText, reinterpret_cast<const void*>(&FakeSetText));
    test::ScopedJump j6(cs::kSendPrivateChat, reinterpret_cast<const void*>(&FakeSend));
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const auto put = [](std::size_t offset, Dword value) { std::memcpy(g_dialogInitial + offset, &value, 4); };
        put(cs::kSharedData, scene::SceneAt(kShared));
        for (int k = 0; k < 3; ++k) {
            put(cs::kSendButtons[k] + cs::kButtonVbPtr, Addr(g_dialog + kVbTables + 8 * k));
            put(kVbTables + 8 * k + 4, 0x10 + 8 * k);
        }
        const Dword pick = fill.Below(7);
        const Dword sender = pick < 6 ? Addr(g_dialog) + cs::kSendButtons[pick / 2] + cs::kButtonVbPtr + 0x10 +
                                            8 * (pick / 2)
                                      : Addr(g_dialog) + 0x30;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](OnChatSendFn f) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            return scene::Run(initial, options, [&] {
                f(reinterpret_cast<CLobbyDialog*>(Addr(g_dialog)), nullptr, reinterpret_cast<ui::CScreenElement*>(sender));
                return 0u;
            });
        };
        const scene::Result a = run(Original_CLobbyDialog_OnPrivateChatSend);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0, "OnPrivateChatSend", i)) {
            ++failures;
        }
    }
    return failures;
}

}  // namespace

// Wrong: the first and second slots swapped.
std::uint32_t __fastcall WrongOnPrivateChatSend(CLobbyDialog* self, void* edx, ui::CScreenElement* sender) {
    ui::CScreenElement* const first = self->private_send_buttons[0].Element();
    ui::CScreenElement* const second = self->private_send_buttons[1].Element();
    return CLobbyDialog_OnPrivateChatSend(self, edx,
                                          sender == first ? second : sender == second ? first : sender);
}

S3RE_TEST(LobbyOnPrivateChatSend_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_OnPrivateChatSend, 2000), 0);
}

S3RE_TEST(LobbyOnPrivateChatSend_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<OnChatSendFn>(&WrongOnPrivateChatSend), 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

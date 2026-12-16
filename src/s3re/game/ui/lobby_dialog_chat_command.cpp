// CLobbyDialog::OnChatCommandButton (0x00446270, Dirk\LobbyDialogs.cpp;
// r20-part2). thiscall (sender) ret 4; EAX is what the final _Tidy left
// (a handler slot, no direct callers; not compared).
//   string text (_Tidy(false));
//   the sender (the element through the button's vbptr) is
//   - the /help button (+0x3340): text = "/help", and it is sent;
//   - the /whisper button (+0x33d4): text = "/whisper ";
//   - the /ignore button (+0x3468): text = "/ignore";
//   (each assigned through one temporary: _Tidy, assign(chars, strlen)
//   0x4021c0, text.assign(temporary, 0, npos), _Tidy(true));
//   the chat edit (+0x2a5c) gets the text (CEditControl::SetText 0x418b40),
//   the players list (+0x2b70) loses its selection (SelectLine(-1, 1)
//   0x425090), the edit's virtual base gets virtual slot 3 (0) (probably
//   the focus); for /help: OnSendChat 0x443de0 (the dialog's element);
//   text destroyed (erase, _Tidy(true)).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0).
// Unwinding (EH map 0x671410, handler 0x636078, 5 states): the text
// destroyed (~string, state 0) while complete; a temporary's _Tidy_free
// (states 1..3) during its assign; the text's _Tidy_free (state 4) during
// the final erase; ours: framework::UndoOnUnwind per state (c5).

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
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

namespace cc {
constexpr std::uint32_t kHelpButton = 0x3340;
constexpr std::uint32_t kWhisperButton = 0x33d4;
constexpr std::uint32_t kIgnoreButton = 0x3468;
constexpr std::uint32_t kButtonVbPtr = 4;
constexpr std::uint32_t kChatEdit = 0x2a5c;
constexpr std::uint32_t kEditVbPtr = 0x2a60;
constexpr std::uint32_t kDialogVbPtr = 4;
constexpr std::uint32_t kFocusSlot = 0xc;  // virtual slot 3 of the edit's base
constexpr Dword kNoLine = 0xffffffffu;

S3RE_CODE_CONSTANT std::uint32_t kEditSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);
S3RE_CODE_CONSTANT std::uint32_t kSelectLine = S3RE_CODE(0x00425090, CListView_SelectLine);
S3RE_CODE_CONSTANT std::uint32_t kOnSendChat = S3RE_CODE(0x00443de0, CLobbyDialog_OnSendChat);
}  // namespace cc

// The virtual base behind the vbptr at `vbptr`.
std::uintptr_t VirtualBase(std::uintptr_t vbptr) {
    return vbptr + Field<std::int32_t>(Field<std::uintptr_t>(vbptr, 0), 4);
}

void AssignText(String* text, const char* chars) {
    String held;
    held.allocator = 0;  // an uninitialized frame byte in the original
    msvc6::String_Tidy(&held, nullptr, 0);
    msvc6::String_AssignChars(&held, nullptr, chars, static_cast<std::uint32_t>(std::strlen(chars)));
    framework::UndoOnUnwind(  // states 1..3
        [&] { msvc6::String_AssignSubstr(text, nullptr, &held, 0, msvc6::detail::Npos()); },
        [&] { msvc6::String_TidyFree(&held, nullptr); });
    msvc6::String_Tidy(&held, nullptr, 1);
}

}  // namespace

namespace {
void ChatCommandBody(CLobbyDialog* self, Dword sender, String* text);
}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnChatCommandButton(CLobbyDialog* self, void* edx, Dword sender);
using OnChatCommandFn = decltype(&CLobbyDialog_OnChatCommandButton);

S3RE_HOOK(0x00446270, CLobbyDialog_OnChatCommandButton, OnChatCommandFn, Original_CLobbyDialog_OnChatCommandButton,
          CLobbyDialog_OnChatCommandButton);

// Purpose: Puts a chat command (/help, /whisper, /ignore) into the lobby's
// chat line when its button is pressed; /help is sent right away.
std::uint32_t __fastcall CLobbyDialog_OnChatCommandButton(CLobbyDialog* self, void*, Dword sender) {
    String text;
    text.allocator = 0;  // an uninitialized frame byte in the original
    msvc6::String_Tidy(&text, nullptr, 0);
    framework::UndoOnUnwind([&] { ChatCommandBody(self, sender, &text); },  // state 0
                            [&] { Destroy(&text); });
    framework::UndoOnUnwind([&] { msvc6::String_Erase(&text, nullptr, 0, msvc6::detail::Npos()); },  // state 4
                            [&] { msvc6::String_TidyFree(&text, nullptr); });
    msvc6::String_Tidy(&text, nullptr, 1);
    return 0;
}

namespace {

// The body under state 0: the text chosen and put into the chat edit.
void ChatCommandBody(CLobbyDialog* self, Dword sender, String* textPtr) {
    String& text = *textPtr;
    bool send = false;
    if (VirtualBase(reinterpret_cast<std::uintptr_t>(self) + cc::kHelpButton + cc::kButtonVbPtr) == sender) {
        AssignText(&text, texts::kChatHelp.c_str());
        send = true;
    } else if (VirtualBase(reinterpret_cast<std::uintptr_t>(self) + cc::kWhisperButton + cc::kButtonVbPtr) == sender) {
        AssignText(&text, texts::kChatWhisper.c_str());
    } else if (VirtualBase(reinterpret_cast<std::uintptr_t>(self) + cc::kIgnoreButton + cc::kButtonVbPtr) == sender) {
        AssignText(&text, texts::kChatIgnore.c_str());
    }
    reinterpret_cast<ui::CEditControl*>(reinterpret_cast<std::uintptr_t>(self) + cc::kChatEdit)->SetText(Addr(&text));
    self->player_list.SelectLine(cc::kNoLine, 1);
    const std::uintptr_t base = VirtualBase(reinterpret_cast<std::uintptr_t>(self) + cc::kEditVbPtr);
    CallThis(Field<Dword>(Field<Dword>(base, 0), cc::kFocusSlot), base, 0);
    if (send) {
        CallThis(cc::kOnSendChat, reinterpret_cast<std::uintptr_t>(self), reinterpret_cast<std::uintptr_t>(self) != 0 ? VirtualBase(reinterpret_cast<std::uintptr_t>(self) + cc::kDialogVbPtr) : 0);
    }
}

}  // namespace

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in a separate buffer: the vbptrs of the
// three buttons, the edit and the dialog lead to vbtables in the buffer;
// the edit's base has a scene vtable whose slot 3 is faked; the sender one
// of the buttons' elements or another address. Faked: SetText (contents),
// SelectLine, the focus slot, OnSendChat. Compared: scene, heap, calls,
// the dialog.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kDialogBytes = 0x3500;
constexpr std::size_t kVbTables = 0x3480;
constexpr std::size_t kVtable = 0x40;

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];

Dword Rel(std::uintptr_t p) { return static_cast<Dword>(p - Addr(g_dialog)); }

Dword __fastcall FakeSetText(std::uintptr_t self, void*, Dword text) {
    scene::Log({0x418b40u, Rel(self)});
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(text));
    scene::Log({s->len, s->ptr == nullptr ? 0u : 1u});
    for (Dword i = 0; s->ptr != nullptr && i < s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
    return 0;
}
Dword __fastcall FakeSelect(std::uintptr_t self, void*, Dword line, Dword flag) {
    scene::Log({0x425090u, Rel(self), line, flag});
    return 0;
}
Dword __fastcall FakeFocus(std::uintptr_t self, void*, Dword x) {
    scene::Log({0xf0c5u, Rel(self), x});
    return 0;
}
Dword __fastcall FakeSend(std::uintptr_t self, void*, Dword element) {
    scene::Log({0x443de0u, Rel(self), Rel(element)});
    return 0;
}

int Compare(test::Context& ctx, OnChatCommandFn ours, int cases) {
    test::ScopedJump j1(cc::kEditSetText, reinterpret_cast<const void*>(&FakeSetText));
    test::ScopedJump j2(cc::kSelectLine, reinterpret_cast<const void*>(&FakeSelect));
    test::ScopedJump j3(cc::kOnSendChat, reinterpret_cast<const void*>(&FakeSend));
    static std::uint8_t initial[scene::kSceneBytes];
    static std::uint8_t dialogAfter[kDialogBytes];
    constexpr std::uint32_t kButtons[] = {cc::kHelpButton, cc::kWhisperButton, cc::kIgnoreButton};
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const Dword focus = static_cast<Dword>(Addr(&FakeFocus));
        std::memcpy(initial + kVtable + cc::kFocusSlot, &focus, 4);
        const auto put = [](std::size_t offset, Dword value) { std::memcpy(g_dialogInitial + offset, &value, 4); };
        const std::uint32_t vbptrs[] = {cc::kHelpButton + 4, cc::kWhisperButton + 4, cc::kIgnoreButton + 4,
                                        cc::kEditVbPtr, cc::kDialogVbPtr};
        for (int k = 0; k < 5; ++k) {
            put(vbptrs[k], static_cast<Dword>(Addr(g_dialog) + kVbTables + 8 * k));
            put(kVbTables + 8 * k + 4, 0x10 + 4 * k);
        }
        put(cc::kEditVbPtr + 0x10 + 12, scene::SceneAt(kVtable));  // the edit base's vtable
        const Dword pick = fill.Below(4);
        const Dword sender = pick < 3 ? static_cast<Dword>(Addr(g_dialog) + kButtons[pick] + 4 + 0x10 + 4 * pick)
                                      : static_cast<Dword>(Addr(g_dialog) + 0x30);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](OnChatCommandFn f) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            return scene::Run(initial, options, [&] {
                f(reinterpret_cast<CLobbyDialog*>(Addr(g_dialog)), nullptr, sender);
                return 0u;
            });
        };
        const scene::Result a = run(Original_CLobbyDialog_OnChatCommandButton);
        std::memcpy(dialogAfter, g_dialog, sizeof(dialogAfter));
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0, "OnChatCommandButton", i)) {
            ++failures;
        } else if (std::memcmp(dialogAfter, g_dialog, sizeof(dialogAfter)) != 0) {
            ctx.Fail(__FILE__, __LINE__, "OnChatCommandButton case %d: the dialog differs", i);
            ++failures;
        }
    }
    return failures;
}

}  // namespace

// Wrong: /whisper is sent too.
std::uint32_t __fastcall WrongOnChatCommandButton(std::uintptr_t self, void* edx, Dword sender) {
    const Dword result = CLobbyDialog_OnChatCommandButton(reinterpret_cast<CLobbyDialog*>(self), edx, sender);
    if (VirtualBase(self + cc::kWhisperButton + cc::kButtonVbPtr) == sender) {
        CallThis(cc::kOnSendChat, self, VirtualBase(self + cc::kDialogVbPtr));
    }
    return result;
}

S3RE_TEST(LobbyOnChatCommandButton_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_OnChatCommandButton, 2000), 0);
}

S3RE_TEST(LobbyOnChatCommandButton_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<OnChatCommandFn>(&WrongOnChatCommandButton), 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

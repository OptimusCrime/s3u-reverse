// CLobbyDialog::ProcessStatusMessages (0x004482d0, Dirk\LobbyDialogs.cpp;
// r20-part2; was Lobby_sub_4482d0). thiscall () -> AL: 0 when the lobby
// connection was lost (kind 6), else 1. Called from the lobby dialog's
// update.
// A loop over the lobby manager's status messages: a message {kind, value,
// id} (Lobby::ZeroThreeDwords_5dc810), then under the menu shared data's
// lock (+0xc8: GetLock 0x4672d0, CLock 0x60da00 / 0x60da20)
// CLobbyManager::TakeStatusMessage 0x452510 on the manager (+0xc8 ->
// +0x164); ends when it returns false. By kind (NetPlayer 0x49fbb0) and
// value (Folded_GetMember4 0x618250), id (Folded_GetMember8 0x451100):
//   2: value 6: message box "Das Passwort stimmte nicht"; other value != 0:
//      "Der Wechsel in die Gruppe hat nicht geklappt";
//   3: value 0: the message appended to the dialog's vector +0x5e80
//      (WCValOrderedVector_Record12::insertAt 0x44e080 (length +0x5e94,
//      &message));
//   4: value 3: "Der angewählte Spieler wollte nicht quatschen"; other value
//      != 0: "Es gab Probleme mit dem Aufbau des PrivateChat"; value 0: the
//      first private chat slot whose id (+0x5e70 + 4k) is the message's id
//      gets its flag (+0x5e7c + k) cleared;
//   6: value != 0: message box with text 0x900a7 (CGraphicsData::
//      TextAddress 0x5faaa0 on +0xc4, language -1; empty when null), +0x5ea4
//      = 1, the result 0, PostCommand(1, 0) (0x416140) to the dialog's
//      element (the virtual base through the vbptr at +4);
//   5, others: nothing.
// The message boxes: the menu thread (+0xc0) ShowMessageBox 0x496d50
// (&text, 1); the text built inline as string(string(text), 0, -1) (the
// temporaries per message as in the original: constructed from the text,
// or assigned with strlen for "wollte nicht quatschen" and the 0x900a7
// text) and destroyed by erase(0, npos) 0x407b10 and _Tidy(true).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0). Not mirrored: the unwinding (funcinfo of 0x636539, 26
// states) of the strings; only an out-of-memory could throw. The lock's
// ~CLock is (EH state 0).

#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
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

namespace dlg {
constexpr std::uint32_t kElementVbPtr = 0x4;
constexpr std::uint32_t kMenuThread = 0xc0;   // Menus::CDrawThread*
constexpr std::uint32_t kGraphics = 0xc4;     // CGraphicsData*
constexpr std::uint32_t kSharedData = 0xc8;   // CMenuSharedData*
constexpr std::uint32_t kSharedManager = 0x164;
constexpr std::uint32_t kSlotIds = 0x5e70;
constexpr std::uint32_t kSlotFlags = 0x5e7c;
constexpr int kSlots = 3;
constexpr std::uint32_t kMessages = 0x5e80;   // WCValOrderedVector of 12-byte records
constexpr std::uint32_t kMessagesLength = 0x5e94;
constexpr std::uint32_t kConnectionLost = 0x5ea4;
}  // namespace dlg

namespace fn3 {
S3RE_CODE_CONSTANT std::uint32_t kMessageConstruct = S3RE_CODE(0x005dc810, Lobby_ZeroThreeDwords_5dc810);  // Lobby::ZeroThreeDwords_5dc810
S3RE_CODE_CONSTANT std::uint32_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);
S3RE_CODE_CONSTANT std::uint32_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);
S3RE_CODE_CONSTANT std::uint32_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);
S3RE_CODE_CONSTANT std::uint32_t kTakeStatusMessage = S3RE_CODE(0x00452510, CLobbyManager_TakeStatusMessage);  // CLobbyManager::TakeStatusMessage
S3RE_CODE_CONSTANT std::uint32_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);     // Menus::CDrawThread::ShowMessageBox
S3RE_CODE_CONSTANT std::uint32_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);        // CGraphicsData::TextAddress
S3RE_CODE_CONSTANT std::uint32_t kInsertAt = S3RE_CODE(0x0044e080, LobbyRecord12Vector_InsertAt);           // WCValOrderedVector_Record12::insertAt
S3RE_CODE_CONSTANT std::uint32_t kPostCommand = S3RE_CODE(0x00416140, CScreenElement_PostCommand);        // CScreenElement::PostCommand
}  // namespace fn3

// Status message kinds (Dirk::CPlayer::NetPlayer of the message).
constexpr Dword kKindGroupRequest = 2;
constexpr Dword kKindMessage = 3;
constexpr Dword kKindPrivateChat = 4;
constexpr Dword kKindDisconnected = 6;
constexpr Dword kValueWrongPassword = 6;
constexpr Dword kValueChatRefused = 3;
constexpr Dword kConnectionLostText = 0x900a7;  // raw-ok: a text id
constexpr Dword kAnyLanguage = 0xffffffffu;
constexpr Dword kMessageBoxOk = 1;
constexpr Dword kCommandLeave = 1;  // PostCommand(1, 0)

void ShowMessage(std::uintptr_t self, const char* text, TextTemp temp) {
    String message;
    BuildText(&message, text, EmptyStart::kTidy, temp);
    reinterpret_cast<menus::CDrawThread*>(Field<Dword>(self, dlg::kMenuThread))
        ->ShowMessageBox(Addr(&message), kMessageBoxOk);
    EraseAndTidy(&message);
}

std::uintptr_t Element(std::uintptr_t self) {
    const std::uintptr_t vbptr = self + dlg::kElementVbPtr;
    return vbptr + Field<std::int32_t>(Field<std::uintptr_t>(vbptr, 0), 4);
}

bool TakeMessage(std::uintptr_t self, Dword message) {
    alignas(4) std::uint8_t lock[0x10];
    const std::uintptr_t shared = Field<Dword>(self, dlg::kSharedData);
    CallThis(fn3::kLockConstruct, Addr(lock), CallThis(fn3::kGetLock, shared));
    Dword taken = 0;
    __try {
        taken = CallThis(fn3::kTakeStatusMessage, Field<Dword>(shared, dlg::kSharedManager), message);
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 0
            reinterpret_cast<framework::CLock*>(lock)->Unlock();
        }
    }
    reinterpret_cast<framework::CLock*>(lock)->Unlock();
    return (taken & 0xff) != 0;
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_ProcessStatusMessages(CLobbyDialog* self, void* edx);
using ProcessStatusFn = decltype(&CLobbyDialog_ProcessStatusMessages);

S3RE_HOOK(0x004482d0, CLobbyDialog_ProcessStatusMessages, ProcessStatusFn,
          Original_CLobbyDialog_ProcessStatusMessages, CLobbyDialog_ProcessStatusMessages);

// Purpose: Handles the lobby's pending status messages in the lobby
// dialog: tells the player about refused passwords, group changes and
// private chats, collects chat messages and leaves the lobby when the
// connection is lost.
std::uint32_t __fastcall CLobbyDialog_ProcessStatusMessages(CLobbyDialog* self, void*) {
    alignas(4) std::uint8_t message[12];
    CallThis(fn3::kMessageConstruct, Addr(message));
    std::uint8_t result = 1;
    while (TakeMessage(reinterpret_cast<std::uintptr_t>(self), Addr(message))) {
        const Dword kind = reinterpret_cast<DirkPlayer*>(message)->NetPlayer();
        if (kind == kKindGroupRequest) {
            const Dword value = CallThis(fn::kGetMember4, Addr(message));
            if (value == kValueWrongPassword) {
                ShowMessage(reinterpret_cast<std::uintptr_t>(self), texts::kLobbyWrongPassword.c_str(), TextTemp::kConstruct);
            } else if (CallThis(fn::kGetMember4, Addr(message)) != 0) {
                ShowMessage(reinterpret_cast<std::uintptr_t>(self), texts::kLobbyGroupChangeFailed.c_str(), TextTemp::kConstruct);
            }
        } else if (kind == kKindMessage) {
            if (CallThis(fn::kGetMember4, Addr(message)) == 0) {
                CallThis(fn3::kInsertAt, reinterpret_cast<std::uintptr_t>(self) + dlg::kMessages, self->messages.length, Addr(message));
            }
        } else if (kind == kKindPrivateChat) {
            const Dword value = CallThis(fn::kGetMember4, Addr(message));
            if (value == kValueChatRefused) {
                ShowMessage(reinterpret_cast<std::uintptr_t>(self), texts::kLobbyChatRefused.c_str(), TextTemp::kAssign);
            } else if (CallThis(fn::kGetMember4, Addr(message)) != 0) {
                ShowMessage(reinterpret_cast<std::uintptr_t>(self), texts::kLobbyChatFailed.c_str(), TextTemp::kConstruct);
            } else {
                for (int k = 0; k < dlg::kSlots; ++k) {
                    if (CallThis(fn::kGetMember8, Addr(message)) == Field<Dword>(reinterpret_cast<std::uintptr_t>(self), dlg::kSlotIds + 4 * k)) {
                        Field<std::uint8_t>(reinterpret_cast<std::uintptr_t>(self), dlg::kSlotFlags + k) = 0;
                        break;
                    }
                }
            }
        } else if (kind == kKindDisconnected) {
            if (CallThis(fn::kGetMember4, Addr(message)) != 0) {
                const Dword text = reinterpret_cast<gfx::CGraphicsData*>(self->graphics)
                                       ->TextAddress(kConnectionLostText, kAnyLanguage);
                ShowMessage(reinterpret_cast<std::uintptr_t>(self), reinterpret_cast<const char*>(static_cast<std::uintptr_t>(text)), TextTemp::kAssign);
                Field<std::uint8_t>(reinterpret_cast<std::uintptr_t>(self), dlg::kConnectionLost) = 1;
                result = 0;
                reinterpret_cast<ui::CScreenElement*>(Element(reinterpret_cast<std::uintptr_t>(self)))
                    ->PostCommand(kCommandLeave, 0);
            }
        }
    }
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in a separate buffer (fields up to
// +0x5ea4; its vbptr leads to a vbtable in the buffer), the shared data at
// scene +0x100 (manager pointer +0x164). Faked: GetLock, the CLock pair,
// TakeStatusMessage (0..5 messages: kind 1..7, value 0, 3, 6 or random, id
// one of the slots' or random; then false), ShowMessageBox (the text by
// contents), TextAddress (a text or null), insertAt (index, message) and
// PostCommand. Compared: scene, heap, calls, EAX (AL) and the dialog
// buffer.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kDialogBytes = 0x5ec0;
constexpr std::size_t kShared = 0x100;
constexpr std::size_t kVbTable = 0x5eb0;
constexpr std::size_t kElementOffset = 0x40;

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];
int g_messagesLeft = 0;
constexpr char kSomeText[] = "Verbindung weg";

Dword DialogOffset(std::uintptr_t p) { return static_cast<Dword>(p - Addr(g_dialog)); }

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
Dword __fastcall FakeTake(std::uintptr_t self, void*, Dword message) {
    scene::Log({0x452510u, scene::Norm(static_cast<Dword>(self))});
    test::Rng& rng = scene::Current().rng;
    if (g_messagesLeft-- <= 0) {
        return 0x100;
    }
    auto* words = reinterpret_cast<Dword*>(static_cast<std::uintptr_t>(message));
    words[0] = 1 + rng.Below(7);
    static constexpr Dword kValues[] = {0, 0, 3, 6, 1};
    words[1] = rng.Chance(1, 5) ? rng.Next32() : kValues[rng.Below(5)];
    words[2] = rng.Chance(2, 3) ? *reinterpret_cast<const Dword*>(g_dialog + dlg::kSlotIds + 4 * rng.Below(3))
                                : rng.Next32();
    return 0x101;
}
Dword __fastcall FakeShow(std::uintptr_t self, void*, Dword text, Dword ok) {
    scene::Log({0x496d50u, scene::Norm(static_cast<Dword>(self)), ok});
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(text));
    scene::Log({s->len, s->ptr == nullptr ? 0u : 1u});
    for (Dword i = 0; s->ptr != nullptr && i < s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
    return 0;
}
Dword __fastcall FakeTextAddress(std::uintptr_t self, void*, Dword id, Dword language) {
    scene::Log({0x5faaa0u, scene::Norm(static_cast<Dword>(self)), id, language});
    return scene::Current().rng.Chance(1, 3) ? 0 : Addr(kSomeText);
}
Dword __fastcall FakeInsertAt(std::uintptr_t self, void*, Dword index, Dword record) {
    const auto* words = reinterpret_cast<const Dword*>(static_cast<std::uintptr_t>(record));
    scene::Log({0x44e080u, DialogOffset(self), index, words[0], words[1], words[2]});
    return 1;
}
Dword __fastcall FakePostCommand(std::uintptr_t self, void*, Dword a, Dword b) {
    scene::Log({0x416140u, DialogOffset(self), a, b});
    return 0;
}

int Compare(test::Context& ctx, ProcessStatusFn ours, int cases) {
    test::ScopedJump j1(fn3::kGetLock, reinterpret_cast<const void*>(&FakeGetLock));
    test::ScopedJump j2(fn3::kLockConstruct, reinterpret_cast<const void*>(&FakeLock));
    test::ScopedJump j3(fn3::kLockDestroy, reinterpret_cast<const void*>(&FakeUnlock));
    test::ScopedJump j4(fn3::kTakeStatusMessage, reinterpret_cast<const void*>(&FakeTake));
    test::ScopedJump j5(fn3::kShowMessageBox, reinterpret_cast<const void*>(&FakeShow));
    test::ScopedJump j6(fn3::kTextAddress, reinterpret_cast<const void*>(&FakeTextAddress));
    test::ScopedJump j7(fn3::kInsertAt, reinterpret_cast<const void*>(&FakeInsertAt));
    test::ScopedJump j8(fn3::kPostCommand, reinterpret_cast<const void*>(&FakePostCommand));
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const auto put = [](std::size_t offset, Dword value) { std::memcpy(g_dialogInitial + offset, &value, 4); };
        put(dlg::kSharedData, scene::SceneAt(kShared));
        put(dlg::kElementVbPtr, Addr(g_dialog + kVbTable));
        put(kVbTable + 4, kElementOffset);
        const int messages = static_cast<int>(fill.Below(6));
        scene::RunOptions options;
        options.seed = fill.Next64();
        std::vector<std::uint8_t> after[2];
        const auto run = [&](ProcessStatusFn f, std::vector<std::uint8_t>* out) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            g_messagesLeft = messages;
            scene::Result result = scene::Run(initial, options, [&] { return f(reinterpret_cast<CLobbyDialog*>(Addr(g_dialog)), nullptr) & 0xff; });
            out->assign(g_dialog, g_dialog + sizeof(g_dialog));
            return result;
        };
        const scene::Result a = run(Original_CLobbyDialog_ProcessStatusMessages, &after[0]);
        const scene::Result b = run(ours, &after[1]);
        bool same = scene::Same(ctx, a, b, 0xff, "ProcessStatusMessages", i);
        same &= S3RE_EXPECT(after[0] == after[1]);
        if (!same) {
            ++failures;
        }
    }
    return failures;
}

}  // namespace

// Wrong: the slot flags are not cleared for the third slot.
std::uint32_t __fastcall WrongProcessStatusMessages(std::uintptr_t self, void* edx) {
    const std::uint8_t flag = Field<std::uint8_t>(self, dlg::kSlotFlags + 2);
    const std::uint32_t result = CLobbyDialog_ProcessStatusMessages(reinterpret_cast<CLobbyDialog*>(self), edx);
    Field<std::uint8_t>(self, dlg::kSlotFlags + 2) = flag;
    return result;
}

S3RE_TEST(LobbyProcessStatus_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_ProcessStatusMessages, 2000), 0);
}

S3RE_TEST(LobbyProcessStatus_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<ProcessStatusFn>(&WrongProcessStatusMessages), 800) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

// CLobbyDialog::OnMoveSelectionButton (0x00445f90, Dirk\LobbyDialogs.cpp;
// a start Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall
// (sender) ret 4: the functor of three buttons of the lobby dialog.
//
// The sender is compared with the elements (virtual bases, a null check
// on the control's address as everywhere) of the buttons +0x5c20 (mask 1),
// +0x5b8c (2) and +0x5cb4 (4); another sender: ThrowAssertmentFailed
// 0x6119b0 ("Invalid sender", LobbyDialogs.cpp, 1675).
// - The mask allowed in +0x5e34: under the shared data's (+0xc8) lock
//   (GetLock 0x4672d0, CLock 0x60da00) the manager's (shared +0x164)
//   CLobbyManager::MoveSelection 0x457330 (mask); ~CLock 0x60da20, EAX =
//   its.
// - Otherwise the text 0x9008b (CGraphicsData::TextAddress 0x5faaa0 on
//   +0xc4, (id, -1)) in a message box: message = string(string(text), 0,
//   -1) inline (the strings' allocator bytes: the sender's low byte, the
//   argument slot; _Tidy(false) 0x402170, assign_cstr_n 0x4021c0 with
//   strlen, assign_substr 0x401d60 (x, 0, -1) into the copy and (x, 0,
//   npos) into the message, the copy _Tidy(true), the text's temporary
//   released inline); ShowMessageBox 0x496d50 on +0xc0 (&message, 1); the
//   message erased inline (_Split inlined, memmove, _Grow) and released
//   inline: EAX = 0 without a buffer, the decremented reference count in
//   the buffer address's low byte (a shared buffer), or operator delete's.
// Unwinding (funcinfo 0x6713c0): the lock (state 0); the message
// (_Tidy_free 0x401d20 while built, ~string 0x401b60 around the message
// box, _Tidy_free while destroyed), the temporaries (_Tidy_free; the text's
// from its copy's start on, the copy from the message's assignment on).

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/inline_message_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_members.cpp
std::uint32_t __fastcall CLobbyManager_MoveSelection(std::uintptr_t self, void*, std::uint32_t direction);
}  // namespace s3re::game::ui

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kGetLock = 0x004672d0;         // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;   // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;     // Win32::CLock::~CLock
constexpr std::uintptr_t kMoveSelection = 0x00457330;   // CLobbyManager::MoveSelection
constexpr std::uintptr_t kTextAddress = 0x005faaa0;     // CGraphicsData::TextAddress
S3RE_CODE_CONSTANT std::uintptr_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);  // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kThrowAssert = 0x006119b0;     // Win32::ThrowAssertmentFailed

constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kGraphics = 0xc4;
constexpr std::size_t kSharedData = 0xc8;
constexpr std::size_t kSharedManager = 0x164;
constexpr std::size_t kAllowedMoves = 0x5e34;  // the masks of the buttons that may be used
constexpr std::int32_t kInvalidSenderLine = 1675;
constexpr std::uint32_t kTextCantMove = 0x9008b;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;   // TextAddress's second argument

struct MoveButton {
    std::size_t control;
    std::uint32_t mask;
};
constexpr MoveButton kButtons[] = {{0x5c20, 1}, {0x5b8c, 2}, {0x5cb4, 4}};

std::uint32_t ShowCantMove(std::uintptr_t self, std::uint8_t allocator) {
    ui::message::MessageForm form;
    form.end = ui::message::End::kRelease;
    return ui::message::ShowTextMessage(Field(self, kGraphics), Field(self, kDrawThread), kTextCantMove, kAnyRace,
                                        allocator, form);
}

std::uint32_t MoveUnderLock(std::uintptr_t self, std::uint32_t mask) {
    std::uint32_t lock = 0;  // a Win32::CLock: the critical section's address
    CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), &lock,
             CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Field(self, kSharedData)));
    __try {
        CallThis(S3RE_CALL(kMoveSelection, game::ui::CLobbyManager_MoveSelection),
                 Field(Field(self, kSharedData), kSharedManager), mask);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
        }
    }
    return CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnMoveSelectionButton(std::uintptr_t self, void* edx, std::uint32_t sender);
using OnMoveSelectionFn = decltype(&CLobbyDialog_OnMoveSelectionButton);

S3RE_HOOK(0x00445f90, CLobbyDialog_OnMoveSelectionButton, OnMoveSelectionFn,
          Original_CLobbyDialog_OnMoveSelectionButton, CLobbyDialog_OnMoveSelectionButton);

// Purpose: One of the three buttons of the lobby dialog that move a
// selection (probably the player or group list's) was pressed: the lobby
// manager makes the move when it is allowed, otherwise a message says it
// can't be done.
std::uint32_t __fastcall CLobbyDialog_OnMoveSelectionButton(std::uintptr_t self, void*, std::uint32_t sender) {
    std::uint32_t mask = 0;
    for (const MoveButton& button : kButtons) {
        if (sender == static_cast<std::uint32_t>(ElementOf(self, button.control))) {
            mask = button.mask;
            break;
        }
    }
    if (mask == 0) {
        S3RE_CALL(kThrowAssert, Win32_ThrowAssertmentFailed)(texts::kInvalidSender.c_str(),
                                                             texts::kLobbyDialogsFile.c_str(), kInvalidSenderLine);
        mask = sender;  // not reached: the assert throws
    }
    if ((Field(self, kAllowedMoves) & mask) != 0) {
        return MoveUnderLock(self, mask);
    }
    return ShowCantMove(self, static_cast<std::uint8_t>(sender));
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in a buffer
// of its own (compared too), the three buttons' vbptrs leading to scene
// elements, the sender one of them or another value (the assert throws a
// game exception), the allowed mask random. Recording stubs: the lock,
// MoveSelection, TextAddress (null, "" or a scene text), ShowMessageBox
// (the message by contents; it marks the buffer shared now and then so the
// final release only decrements); any stub may throw a game exception. The
// string code runs on the fake heap. Compared: EAX, the dialog, the scene,
// the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kDialogBytes = 0x5e40;
constexpr std::size_t kText = 0x200;

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];

int Compare(test::Context& ctx, OnMoveSelectionFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kGetLock, 0>().This<kLockConstruct, 1>().This<kLockDestroy, 0>().This<kMoveSelection, 1>();
    stubs.This<kTextAddress, 2>().This<kShowMessageBox, 2>();
    dt::Ctl().stringArgs[kShowMessageBox] = 1;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t self, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kLockConstruct) {
            *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(self)) = args[0];
            *eax = self;
        } else if (id == kTextAddress) {
            const std::uint32_t pick = rng.Below(4);
            *eax = pick == 0 ? 0 : pick == 1 ? texts::kEmpty.address() : scene::SceneAt(kText);
        } else if (id == kShowMessageBox) {
            const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[0]));
            if (s->ptr != nullptr && rng.Chance(1, 3)) {
                s->ptr[-1] = static_cast<char>(rng.Chance(1, 4) ? 0xff : 1 + rng.Below(3));
            }
        }
        return true;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const auto put = [](std::size_t offset, std::uint32_t value) {
            std::memcpy(g_dialogInitial + offset, &value, 4);
        };
        const std::uintptr_t dialog = reinterpret_cast<std::uintptr_t>(g_dialog);
        std::uint32_t elements[3];
        for (int k = 0; k < 3; ++k) {
            // vbptr at control + 4 -> a vbtable in the scene whose [1] leads to scene 0x40 * (k + 1).
            const std::size_t table = 0x100 + 8 * k;
            const std::uint32_t element = scene::SceneAt(0x40 * (k + 1));
            put(kButtons[k].control + 4, scene::SceneAt(table));
            const std::uint32_t displacement =
                element - static_cast<std::uint32_t>(dialog + kButtons[k].control + 4);
            std::memcpy(initial + table + 4, &displacement, 4);
            elements[k] = element;
        }
        const std::uint32_t length = fill.Below(30);
        for (std::uint32_t k = 0; k < length; ++k) {
            initial[kText + k] = static_cast<std::uint8_t>('A' + fill.Below(26));
        }
        initial[kText + length] = 0;
        put(kAllowedMoves, fill.Next32() & 7);
        put(kSharedData, scene::SceneAt(0x400));  // its manager +0x164 random
        const std::uint32_t sender = fill.Chance(1, 10) ? fill.Next32() : elements[fill.Below(3)];
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 8) ? static_cast<int>(fill.Below(3)) : -1;
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(5)) : -1;
        const auto run = [&](OnMoveSelectionFn f, std::vector<std::uint8_t>* out) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            scene::Result r = dt::RunCase(initial, options, throwAt, [&] { return f(dialog, nullptr, sender); });
            out->assign(g_dialog, g_dialog + kDialogBytes);
            return r;
        };
        std::vector<std::uint8_t> da;
        std::vector<std::uint8_t> db;
        const scene::Result a = run(Original_CLobbyDialog_OnMoveSelectionButton, &da);
        const scene::Result b = run(ours, &db);
        bool same = scene::Same(ctx, a, b, 0xffffffffu, "OnMoveSelectionButton", i);
        same &= S3RE_EXPECT_MEM_EQ(da.data(), db.data(), kDialogBytes);
        if (!same) {
            dt::ReportLogDifference(ctx, a, b);
            ++failures;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    return failures;
}

// Wrong: the second button moves with the mask 4.
std::uint32_t __fastcall WrongOnMoveSelection(std::uintptr_t self, void* edx, std::uint32_t sender) {
    if (sender == static_cast<std::uint32_t>(ElementOf(self, 0x5b8c)) && (Field(self, kAllowedMoves) & 2) != 0) {
        return MoveUnderLock(self, 4);
    }
    return CLobbyDialog_OnMoveSelectionButton(self, edx, sender);
}

}  // namespace

S3RE_TEST(LobbyMoveSelectionButton_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_OnMoveSelectionButton, 3000), 0);
}

S3RE_TEST(LobbyMoveSelectionButton_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongOnMoveSelection, 400) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

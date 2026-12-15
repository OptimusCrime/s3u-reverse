// CLogonDialog::OnPoll (0x00439c20; Dirk\LobbyDialogs.cpp; a start Ghidra
// missed, wip/b1-part3: re/extra_functions.tsv). thiscall (a) ret 4: the
// logon dialog's poll functor (+0x578, the action slot +0x378): handles the
// requests the dialog's other handlers left in two flags.
//
// - +0xcc set: the question 0x9010d (TextAddress 0x5faaa0 on +0xc4 (id,
//   -1)) in a message box (ShowMessageBox 0x496d50 on +0xc8, (&message,
//   3)), built and destroyed inline (inline_message_kit.h; the allocator
//   bytes are an uninitialized frame byte, ours 0); answer 1: LogOn
//   0x43a130 with the element of the button +0x2dc (vbptr +0x2e0, null
//   check on the control's address);
// - +0xcd set:
//   - with the shared data's (+0xc0) flag +0x15c, under its lock (GetLock
//     0x4672d0, CLock 0x60da00 / 0x60da20): its string +0x13c =
//     the text of the edit control +0x1bc (embedded; CEditControl::GetText
//     0x418a10, assign_substr 0x401d60(x, 0, npos)), the text erased
//     (erase(0, npos) inlined: the same steps as 0x407b10) and freed; the
//     dialog's element (vbptr +4) gets PostCommand 0x416140 (2, 0);
//   - otherwise LogOn with the dialog's element (null check on the dialog).
// Then both flags cleared (not on unwinding: the EH map has no state for
// them). EAX: ~CLock's or LogOn's when +0xcd was set; otherwise its low
// byte is 0 and the rest is left over (ours 0).
// Unwinding (funcinfo 0x66f910): the message as in the kit, the lock, the
// text (~string 0x401b60 while live, _Tidy_free 0x401d20 while erased).

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// ui/lobby_logon.cpp
void __fastcall CLogonDialog_LogOn(void* self, void*, std::uint32_t arg);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(ui::CScreenElement* self, void*, std::uint32_t a, std::uint32_t b);
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(std::uintptr_t self, void*, msvc6::String* result);

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kLogOn = 0x0043a130;          // CLogonDialog::LogOn
constexpr std::uintptr_t kGetLock = 0x004672d0;        // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;  // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;    // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uintptr_t kGetText = S3RE_CODE(0x00418a10, CEditControl_GetText);        // CEditControl::GetText
constexpr std::uintptr_t kPostCommand = 0x00416140;    // CScreenElement::PostCommand
constexpr std::uintptr_t kStringDestroy = 0x00401b60;  // ~string
constexpr std::uintptr_t kStringTidy = 0x00402170;     // string::_Tidy

constexpr std::size_t kShared = 0xc0;
constexpr std::size_t kGraphics = 0xc4;
constexpr std::size_t kDrawThread = 0xc8;
constexpr std::size_t kAskLogOn = 0xcc;    // the question 0x9010d is pending
constexpr std::size_t kLogOnNow = 0xcd;    // a log on (or a name change) is pending
constexpr std::size_t kElementVbPtr = 4;
constexpr std::size_t kNameEdit = 0x1bc;    // an embedded CEditControl
constexpr std::size_t kLogOnButton = 0x2dc;
constexpr std::size_t kSharedLoggedOn = 0x15c;  // probably "logged on already"
constexpr std::size_t kSharedName = 0x13c;      // std::string
constexpr std::uint32_t kTextAskLogOn = 0x9010d;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::uint32_t kMessageBoxQuestion = 3;
constexpr std::uint32_t kAnswerYes = 1;
constexpr std::uint32_t kCommandNameChanged = 2;  // PostCommand's command

std::uint32_t AskLogOn(std::uintptr_t self) {
    std::uint32_t answer = 0;
    ui::message::MessageForm form;
    form.mode = kMessageBoxQuestion;
    form.answer = &answer;
    std::uint32_t eax =
        ui::message::ShowTextMessage(Field(self, kGraphics), Field(self, kDrawThread), kTextAskLogOn, kAnyRace, 0, form);
    if (answer == kAnswerYes) {
        eax = CallThis(S3RE_CALL(kLogOn, CLogonDialog_LogOn), self, ElementOf(self, kLogOnButton));
    }
    return eax;
}

// Under the lock (0x439df7..0x439ed1).
void StoreName(std::uintptr_t self) {
    String text;
    CallThis(S3RE_CALL(kGetText, CEditControl_GetText), self + kNameEdit, &text);
    __try {
        msvc6::String_AssignSubstr(reinterpret_cast<String*>(Field(self, kShared) + kSharedName), nullptr, &text, 0,
                                   g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &text);
        }
    }
    __try {
        msvc6::String_Erase(&text, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            ui::message::TidyFree(&text);
        }
    }
    CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &text, 1u);
    CallThis(S3RE_CALL(kPostCommand, CScreenElement_PostCommand), ElementAt(self + kElementVbPtr), kCommandNameChanged,
             0u);
}

std::uint32_t LogOnNow(std::uintptr_t self) {
    if (Byte(Field(self, kShared), kSharedLoggedOn) == 0) {
        const std::uintptr_t element = self != 0 ? ElementAt(self + kElementVbPtr) : 0;
        return CallThis(S3RE_CALL(kLogOn, CLogonDialog_LogOn), self, element);
    }
    std::uint32_t lock = 0;  // a Win32::CLock
    CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), &lock,
             CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Field(self, kShared)));
    __try {
        StoreName(self);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
        }
    }
    return CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
}

}  // namespace

std::uint32_t __fastcall CLogonDialog_OnPoll(std::uintptr_t self, void* edx, std::uint32_t a);
using OnPollFn = decltype(&CLogonDialog_OnPoll);

S3RE_HOOK(0x00439c20, CLogonDialog_OnPoll, OnPollFn, Original_CLogonDialog_OnPoll, CLogonDialog_OnPoll);

// Purpose: The logon dialog's regular poll: asks whether to log on when a
// handler asked for that, and logs on (or, when already logged on, stores
// the new player name) when one was requested.
std::uint32_t __fastcall CLogonDialog_OnPoll(std::uintptr_t self, void*, std::uint32_t) {
    if (Byte(self, kAskLogOn) != 0) {
        AskLogOn(self);
    }
    std::uint32_t eax = 0;
    if (Byte(self, kLogOnNow) != 0) {
        eax = LogOnNow(self);
    }
    *reinterpret_cast<std::uint8_t*>(self + kLogOnNow) = 0;
    *reinterpret_cast<std::uint8_t*>(self + kAskLogOn) = 0;
    return eax;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene (both flags random), its shared data in the scene (the flag
// random, its string empty or a scene string), the button's and the
// dialog's vbptrs leading to scene elements. Recording stubs: TextAddress
// (null, "" or a scene text), ShowMessageBox (by contents; answers 0..2,
// marks the buffer shared now and then), LogOn, the lock, GetText (a real
// string on the fake heap, shared now and then), PostCommand; any stub may
// throw a game exception. Compared: EAX (low byte only without +0xcd),
// the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::uint32_t kAccessViolation = 0xc0000005;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kSharedAt = 0x800;
constexpr std::size_t kVbTables = 0x3800;
constexpr std::size_t kElements = 0x3900;
constexpr std::size_t kText = 0x3c00;
constexpr std::size_t kTextBuffers = 0x3d00;  // four 32-byte buffers

void Compare(test::Context& ctx, OnPollFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<ui::message::kTextAddress, 2>().This<ui::message::kShowMessageBox, 2>().This<kLogOn, 1>();
    stubs.This<kGetLock, 0>().This<kLockConstruct, 1>().This<kLockDestroy, 0>().This<kGetText, 1>();
    stubs.This<kPostCommand, 2>();
    dt::Ctl().stringArgs[ui::message::kShowMessageBox] = 1;
    dt::Ctl().outputArgs[kGetText] = 1;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == ui::message::kTextAddress) {
            const std::uint32_t pick = rng.Below(4);
            *eax = pick == 0 ? 0 : pick == 1 ? texts::kEmpty.address() : scene::SceneAt(kText);
        } else if (id == ui::message::kShowMessageBox) {
            const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[0]));
            if (s->ptr != nullptr && rng.Chance(1, 3)) {
                s->ptr[-1] = static_cast<char>(rng.Chance(1, 4) ? 0xff : 1 + rng.Below(3));
            }
            *eax = rng.Below(3);
        } else if (id == kGetText) {
            // The text in a scene buffer (no allocation: a failing one
            // would be the stub's): empty, or letters with the reference
            // count 0, 1..3 or frozen.
            auto* s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[0]));
            std::memset(s, 0, sizeof(String));
            const std::uint32_t length = rng.Chance(1, 3) ? 0 : 1 + rng.Below(11);
            if (length != 0) {
                std::uint8_t* buffer = scene::ScenePtr(kTextBuffers + 0x20 * rng.Below(4));
                buffer[0] = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : rng.Chance(1, 4) ? 0xff : 1 + rng.Below(3));
                for (std::uint32_t k = 0; k < length; ++k) {
                    buffer[1 + k] = static_cast<std::uint8_t>('a' + rng.Below(26));
                }
                buffer[1 + length] = 0;
                s->ptr = reinterpret_cast<char*>(buffer + 1);
                s->len = length;
                s->res = length + rng.Below(3);
            }
            *eax = args[0];
        }
        return true;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        s[kThis + kAskLogOn] = fill.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(1 + fill.Below(255));
        s[kThis + kLogOnNow] = fill.Chance(1, 3) ? 0 : static_cast<std::uint8_t>(1 + fill.Below(255));
        scene::Put32(kThis + kShared, scene::SceneAt(kSharedAt));
        s[kSharedAt + kSharedLoggedOn] = fill.Chance(1, 2) ? 0 : 1;
        if (fill.Chance(1, 2)) {
            std::memset(s + kSharedAt + kSharedName, 0, sizeof(String));
        } else {
            scene::PutRandomString(fill, kSharedAt + kSharedName, 0x3a00);
        }
        const std::size_t vbptrs[] = {kThis + kLogOnButton + 4, kThis + kElementVbPtr};
        for (int k = 0; k < 2; ++k) {
            const std::size_t table = kVbTables + 8 * k;
            scene::Put32(vbptrs[k], scene::SceneAt(table));
            scene::Put32(table + 4, static_cast<std::uint32_t>(kElements + 0x40 * k - vbptrs[k]));
        }
        const std::uint32_t length = fill.Below(30);
        for (std::uint32_t k = 0; k < length; ++k) {
            s[kText + k] = static_cast<std::uint8_t>('a' + fill.Below(26));
        }
        s[kText + length] = 0;
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t a = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 8) ? static_cast<int>(fill.Below(4)) : -1;
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(8)) : -1;
        const scene::Result r1 =
            dt::RunCase(initial, options, throwAt, [&] { return Original_CLogonDialog_OnPoll(self, nullptr, a); });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, a); });
        if (options.failAllocation >= 0 &&
            (r1.caught.code == kAccessViolation || r2.caught.code == kAccessViolation)) {
            // A failed fake allocation: the MSVC 6 string code writes
            // through the null block (the game's operator new never returns
            // null here); how far that fault unwinds is not the handler's.
            continue;
        }
        const std::uint32_t mask = initial[kThis + kLogOnNow] != 0 ? 0xffffffffu : 0xffu;
        if (!scene::Same(ctx, r1, r2, mask, "OnPoll", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
}

// Wrong: the flags are cleared in the other order before the work, so a
// throwing callee leaves them cleared.
std::uint32_t __fastcall WrongOnPoll(std::uintptr_t self, void*, std::uint32_t) {
    const bool ask = Byte(self, kAskLogOn) != 0;
    const bool now = Byte(self, kLogOnNow) != 0;
    *reinterpret_cast<std::uint8_t*>(self + kLogOnNow) = 0;
    *reinterpret_cast<std::uint8_t*>(self + kAskLogOn) = 0;
    if (ask) {
        AskLogOn(self);
    }
    return now ? LogOnNow(self) : 0;
}

}  // namespace

S3RE_TEST(LobbyLogonPoll_MatchOriginal) {
    Compare(ctx, &CLogonDialog_OnPoll, 4000);
}

S3RE_TEST(LobbyLogonPoll_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnPoll, 600);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

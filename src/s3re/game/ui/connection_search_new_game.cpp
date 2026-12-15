// CConnectionDialog::OnSearchGames (0x0047df70) and OnNewGame (0x0047efd0),
// Dirk\netdialogs.cpp; starts Ghidra missed (wip/b1-part3:
// re/extra_functions.tsv). thiscall (sender) ret 4: the functors of the
// connection dialog's "search games" and "new game" buttons.
//
// The dialog: the shared data (CMenuSharedData) +0xc0 (its busy flag +0x14,
// net state +0xc, the game name string +0x13c), the draw thread +0xc4, the
// graphics data +0xc8; the connection list +0x144 (a CListBox*), the
// player name edit +0x150 and the address edit +0x154 (CEditControl*).
// The messages (TextAddress 0x5faaa0 (id, -1), ShowMessageBox 0x496d50
// (&message, 1) on the draw thread) are built and destroyed inline
// (inline_message_kit.h; the allocator bytes are uninitialized frame bytes,
// ours 0):
// OnSearchGames:
// - busy: the text 0x900b3 (temporaries by _Tidy(false) + assign), the
//   message erased (0x407b10) and released inline: EAX as that release;
// - no connection selected (CListBox::GetSelection 0x41f3a0 == -1): the
//   text 0x90018 (the copy by string(x, 0, -1) 0x4078a0), erase and
//   _Tidy(true) 0x402170 (EAX = its);
// - otherwise CMenuSharedData::RequestOpenConnection 0x467390 (selection,
//   &address) with the address edit's text (CEditControl::GetText
//   0x418a10); the text erased and released inline (EAX as that release).
// OnNewGame:
// - busy: the text 0x900b3; no connection: 0x90018 (both temporaries by
//   their constructors 0x407a50 / 0x4078a0; erase, _Tidy(true): EAX);
// - an empty player name (compare_cstr 0x40a0e0 with ""): the text 0x90070;
// - otherwise, under the shared data's lock (GetLock 0x4672d0, CLock
//   0x60da00): in net state 1 RequestOpenConnection as above; the
//   configuration's player name (g_config, SetStringMember14_412130
//   0x412130) and the shared data's string +0x13c (assign_substr 0x401d60)
//   = the name edit's text (each read by its own GetText); the dialog's
//   element (vbptr +4) gets PostCommand 0x416140 (12, 0); ~CLock 0x60da20,
//   EAX = its.
// Unwinding (funcinfos 0x677d48 / 0x677f88): the lock, each live string by
// ~string 0x401b60, _Tidy_free 0x401d20 while one is built or erased.

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/globals.h"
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
std::int32_t __fastcall String_CompareText(const String* self, void*, const char* s);
void __fastcall String_Destroy(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/string_members.cpp
void __fastcall SetStringMember14_412130(void* self, void*, const msvc6::String* x);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// net/menu_shared_requests.cpp
std::uint32_t __fastcall CMenuSharedData_RequestOpenConnection(MenuSharedData* self, void*, std::uint32_t providerIndex,
                                                               const msvc6::String* address);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CListBox_GetSelection(std::uintptr_t self, void*);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(ui::CScreenElement* self, void*, std::uint32_t a, std::uint32_t b);
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(std::uintptr_t self, void*, msvc6::String* result);

namespace {

using namespace ui::dialog;
using msvc6::String;
using ui::message::CopyBy;
using ui::message::End;
using ui::message::HeldBy;
using ui::message::MessageForm;

constexpr std::uintptr_t kGetSelection = 0x0041f3a0;      // CListBox::GetSelection
S3RE_CODE_CONSTANT std::uintptr_t kGetText = S3RE_CODE(0x00418a10, CEditControl_GetText);           // CEditControl::GetText
S3RE_CODE_CONSTANT std::uintptr_t kOpenConnection = S3RE_CODE(0x00467390, CMenuSharedData_RequestOpenConnection);    // CMenuSharedData::RequestOpenConnection
constexpr std::uintptr_t kCompareChars = 0x0040a0e0;      // string::compare_cstr
S3RE_CODE_CONSTANT std::uintptr_t kSetPlayerName = S3RE_CODE(0x00412130, SetStringMember14_412130);     // SetStringMember14_412130 (the string +0x14)
constexpr std::uintptr_t kPostCommand = 0x00416140;       // CScreenElement::PostCommand
constexpr std::uintptr_t kGetLock = 0x004672d0;           // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;     // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;       // Win32::CLock::~CLock
constexpr std::uintptr_t kStringDestroy = 0x00401b60;     // ~string
constexpr std::uintptr_t kStringTidy = 0x00402170;        // string::_Tidy

constexpr std::size_t kShared = 0xc0;
constexpr std::size_t kDrawThread = 0xc4;
constexpr std::size_t kGraphics = 0xc8;
constexpr std::size_t kConnectionList = 0x144;
constexpr std::size_t kNameEdit = 0x150;
constexpr std::size_t kAddressEdit = 0x154;
constexpr std::size_t kElementVbPtr = 4;
constexpr std::size_t kSharedBusy = 0x14;    // a DirectPlay task is running
constexpr std::size_t kSharedNetState = 0xc;
constexpr std::size_t kSharedGameName = 0x13c;  // std::string
constexpr std::uint32_t kNetStateConnecting = 1;  // probably: no connection opened yet
constexpr std::uint32_t kTextBusy = 0x900b3;        // raw-ok: a text id
constexpr std::uint32_t kTextNoConnection = 0x90018;  // raw-ok: a text id
constexpr std::uint32_t kTextNoName = 0x90070;      // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::uint32_t kNoSelection = 0xffffffffu;
constexpr std::uint32_t kCommandNewGame = 12;  // PostCommand's command: probably "continue to the game setup"

void TidyFree(String* s) { ui::message::TidyFree(s); }
void Destroy(String* s) { CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), s); }

std::uint32_t ShowText(std::uintptr_t self, std::uint32_t textId, std::uint32_t race, MessageForm form) {
    return ui::message::ShowTextMessage(Field(self, kGraphics), Field(self, kDrawThread), textId, race, 0, form);
}

bool Busy(std::uintptr_t self) { return Byte(Field(self, kShared), kSharedBusy) != 0; }

std::uint32_t Selection(std::uintptr_t self) {
    return CallThis(S3RE_CALL(kGetSelection, CListBox_GetSelection), Field(self, kConnectionList));
}

// `body` while the edit's text is live (~string on unwinding), then the
// text erased (_Tidy_free on unwinding).
template <typename F>
void WithText(std::uintptr_t self, std::size_t edit, String* text, F&& body) {
    CallThis(S3RE_CALL(kGetText, CEditControl_GetText), Field(self, edit), text);
    __try {
        body();
    } __finally {
        if (AbnormalTermination()) {
            Destroy(text);
        }
    }
    __try {
        msvc6::String_Erase(text, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(text);
        }
    }
}

void OpenConnection(std::uintptr_t self, String* address) {
    CallThis(S3RE_CALL(kOpenConnection, CMenuSharedData_RequestOpenConnection), Field(self, kShared), Selection(self),
             address);
}

// OnNewGame's part under the lock (0x47f33e..0x47f453).
void StartNewGame(std::uintptr_t self) {
    if (Field(Field(self, kShared), kSharedNetState) == kNetStateConnecting) {
        String address;
        WithText(self, kAddressEdit, &address, [&] { OpenConnection(self, &address); });
        msvc6::String_Tidy(&address, nullptr, 1);
    }
    String name;
    WithText(self, kNameEdit, &name,
             [&] { CallThis(S3RE_CALL(kSetPlayerName, SetStringMember14_412130), g_config.address(), &name); });
    msvc6::String_Tidy(&name, nullptr, 1);
    String again;
    WithText(self, kNameEdit, &again, [&] {
        msvc6::String_AssignSubstr(reinterpret_cast<String*>(Field(self, kShared) + kSharedGameName), nullptr, &again,
                                   0, g_stringNpos.get());
    });
    msvc6::String_Tidy(&again, nullptr, 1);
    CallThis(S3RE_CALL(kPostCommand, CScreenElement_PostCommand), ElementAt(self + kElementVbPtr), kCommandNewGame, 0u);
}

}  // namespace

std::uint32_t __fastcall CConnectionDialog_OnSearchGames(std::uintptr_t self, void* edx, std::uint32_t sender);
std::uint32_t __fastcall CConnectionDialog_OnNewGame(std::uintptr_t self, void* edx, std::uint32_t sender);
using ConnectionButtonFn = decltype(&CConnectionDialog_OnSearchGames);

S3RE_HOOK(0x0047df70, CConnectionDialog_OnSearchGames, ConnectionButtonFn, Original_CConnectionDialog_OnSearchGames,
          CConnectionDialog_OnSearchGames);
S3RE_HOOK(0x0047efd0, CConnectionDialog_OnNewGame, ConnectionButtonFn, Original_CConnectionDialog_OnNewGame,
          CConnectionDialog_OnNewGame);

// Purpose: The connection dialog's "search games" button: opens the chosen
// connection (with the address typed in) so that the running games can be
// listed; refused while another network task runs or without a connection.
std::uint32_t __fastcall CConnectionDialog_OnSearchGames(std::uintptr_t self, void*, std::uint32_t) {
    if (Busy(self)) {
        MessageForm form;
        form.end = End::kRelease;
        return ShowText(self, kTextBusy, kAnyRace, form);
    }
    const std::uint32_t selection = Selection(self);
    if (selection == kNoSelection) {
        MessageForm form;
        form.copy = CopyBy::kConstruct;
        return ShowText(self, kTextNoConnection, selection, form);
    }
    String address;
    WithText(self, kAddressEdit, &address, [&] { OpenConnection(self, &address); });
    return ui::message::ReleaseInline(&address);
}

// Purpose: The connection dialog's "new game" button: with a connection
// and a player name, stores the name, opens the connection if needed and
// moves on to the game setup.
std::uint32_t __fastcall CConnectionDialog_OnNewGame(std::uintptr_t self, void*, std::uint32_t) {
    MessageForm form;
    form.held = HeldBy::kConstruct;
    form.copy = CopyBy::kConstruct;
    if (Busy(self)) {
        return ShowText(self, kTextBusy, kAnyRace, form);
    }
    const std::uint32_t selection = Selection(self);
    if (selection == kNoSelection) {
        return ShowText(self, kTextNoConnection, selection, form);
    }
    String name;
    bool empty = false;
    WithText(self, kNameEdit, &name, [&] {
        empty = CallThis(S3RE_CALL(kCompareChars, msvc6::String_CompareText), &name, texts::kEmpty.c_str()) == 0;
    });
    msvc6::String_Tidy(&name, nullptr, 1);
    if (empty) {
        return ShowText(self, kTextNoName, kAnyRace, form);
    }
    std::uint32_t lock = 0;  // a Win32::CLock
    CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), &lock,
             CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Field(self, kShared)));
    __try {
        StartNewGame(self);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
        }
    }
    return CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene, its shared data in the scene (busy now and then, net state 1 or
// random, its string +0x13c empty or a scene string), the edits' texts
// kept by the stubs. Recording stubs: GetSelection (-1 now and then),
// GetText (a real string on the fake heap: empty, or random letters),
// RequestOpenConnection and SetStringMember14 (the string by contents),
// TextAddress (null, "" or a scene text), ShowMessageBox (by contents;
// marks the buffer shared now and then), the lock, PostCommand; any stub
// may throw a game exception. The string code runs (compare too).
// Compared: EAX, the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::uint32_t kAccessViolation = 0xc0000005;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kSharedAt = 0x800;
constexpr std::size_t kVbTable = 0x3800;
constexpr std::size_t kElement = 0x3900;
constexpr std::size_t kText = 0x3c00;
constexpr std::size_t kTextBuffers = 0x3d00;  // four 32-byte buffers

void Compare(test::Context& ctx, ConnectionButtonFn ours, ConnectionButtonFn original, int cases) {
    dt::Stubs stubs;
    stubs.This<kGetSelection, 0>().This<kGetText, 1>().This<kOpenConnection, 2>().This<kSetPlayerName, 1>();
    stubs.This<ui::message::kTextAddress, 2>().This<ui::message::kShowMessageBox, 2>();
    stubs.This<kGetLock, 0>().This<kLockConstruct, 1>().This<kLockDestroy, 0>().This<kPostCommand, 2>();
    dt::Ctl().stringArgs[ui::message::kShowMessageBox] = 1;
    dt::Ctl().stringArgs[kOpenConnection] = 2;
    dt::Ctl().stringArgs[kSetPlayerName] = 1;
    dt::Ctl().outputArgs[kGetText] = 1;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kGetSelection) {
            *eax = rng.Chance(1, 4) ? kNoSelection : rng.Below(4);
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
        } else if (id == ui::message::kTextAddress) {
            const std::uint32_t pick = rng.Below(4);
            *eax = pick == 0 ? 0 : pick == 1 ? texts::kEmpty.address() : scene::SceneAt(kText);
        } else if (id == ui::message::kShowMessageBox) {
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
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + kShared, scene::SceneAt(kSharedAt));
        s[kSharedAt + kSharedBusy] = fill.Chance(1, 5) ? 1 : 0;
        scene::Put32(kSharedAt + kSharedNetState, fill.Chance(1, 2) ? kNetStateConnecting : fill.Below(4));
        if (fill.Chance(1, 2)) {
            std::memset(s + kSharedAt + kSharedGameName, 0, sizeof(String));
        } else {
            scene::PutString(fill, kSharedAt + kSharedGameName, 0x3a00, fill.Below(20), 0);
        }
        scene::Put32(kThis + kElementVbPtr, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, static_cast<std::uint32_t>(kElement - (kThis + kElementVbPtr)));
        const std::uint32_t length = fill.Below(30);
        for (std::uint32_t k = 0; k < length; ++k) {
            s[kText + k] = static_cast<std::uint8_t>('a' + fill.Below(26));
        }
        s[kText + length] = 0;
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 8) ? static_cast<int>(fill.Below(4)) : -1;
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(10)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt, [&] { return original(self, nullptr, sender); });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, sender); });
        if (options.failAllocation >= 0 &&
            (r1.caught.code == kAccessViolation || r2.caught.code == kAccessViolation)) {
            // A failed fake allocation: the MSVC 6 string code writes
            // through the null block (the game's operator new never returns
            // null here); how far that fault unwinds is not the handler's.
            continue;
        }
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "ConnectionButton", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            ++failures;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
    return;
}

// Wrong: a new game is started even without a player name.
std::uint32_t __fastcall WrongOnNewGame(std::uintptr_t self, void* edx, std::uint32_t sender) {
    if (Busy(self) || Field(Field(self, kShared), kSharedNetState) == kNetStateConnecting) {
        return CConnectionDialog_OnNewGame(self, edx, sender);
    }
    if (Selection(self) == kNoSelection) {
        return CConnectionDialog_OnNewGame(self, edx, sender);
    }
    std::uint32_t lock = 0;
    CallThis(kLockConstruct, &lock, CallThis(kGetLock, Field(self, kShared)));
    StartNewGame(self);
    return CallThis(kLockDestroy, &lock);
}

}  // namespace

S3RE_TEST(ConnectionSearchNewGame_MatchOriginal) {
    Compare(ctx, &CConnectionDialog_OnSearchGames, Original_CConnectionDialog_OnSearchGames, 3000);
    Compare(ctx, &CConnectionDialog_OnNewGame, Original_CConnectionDialog_OnNewGame, 3000);
}

S3RE_TEST(ConnectionSearchNewGame_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnNewGame, Original_CConnectionDialog_OnNewGame, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

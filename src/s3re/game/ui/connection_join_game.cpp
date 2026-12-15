// CConnectionDialog::OnJoinGame (0x0047f480; Dirk\netdialogs.cpp;
// b3-part8): thiscall (sender) ret 4, the functor (+0x1e8) of the "Join
// Game" button (+0x13c).
//
// The dialog: the shared data (CMenuSharedData) +0xc0, the draw thread
// +0xc4, the graphics data +0xc8, the game list +0x148 (CListBox*), the
// player name edit +0x150 (CEditControl*).
// A local CRunningSession (0x5bb040; 0x60 bytes: the description, its name
// string +0x50) lives through the whole function.
// - The configuration's player name (g_config, SetStringMember14_412130
//   0x412130) = the name edit's text (GetText 0x418a10; erased 0x407b10,
//   _Tidy(true)).
// - busy (shared +0x14): the text 0x900b3 in a message box (the messages:
//   inline_message_kit.h, text and copy by their constructors 0x407a50 /
//   0x4078a0, erase and _Tidy(true)).
// - Under the shared data's lock (GetLock 0x4672d0, CLock 0x60da00): the
//   local session = the shared data's (+0xcc, 0x50 bytes copied, its name
//   +0x11c assigned 0x401d60); the shared data's player name +0x13c = the
//   name edit's text (a second GetText). ~CLock.
// - No game selected (CListBox::GetSelection 0x41f3a0 on +0x148 == -1): the
//   text 0x90019 (race argument: the selection, -1).
// - Unless g_debugSwitch: the session's build values (+0x40, +0x44) must
//   be g_buildInfo, else the text 0x9001a ("other patch level").
// - An Amazons game (the session's flags +0x4c bit 0) without the Amazons
//   installed (GameConfig::HasAmazons 0x413bd0): the text 0x9015d.
// - An empty player name (a third GetText, compare_cstr 0x40a0e0 with ""):
//   the text 0x90070.
// - PromptForCD 0x497040 on the draw thread (CD 8, or 9 for an Amazons
//   game; 0) into a temporary; when it is not "" (compare 0x40a0e0): under
//   the lock again: requested state +0xc = 4 (join); the shared data's game
//   name +0x12c = the session's name (+0x30, char*; through a temporary
//   string(chars) 0x407a50, or "" assigned by assign(ptr, n) 0x4021c0 for a
//   null name); CEvent::Pulse 0x47fc80 on lpNetToEvent; PostCommand(9, 0)
//   on the dialog's element (vbptr +4); ~CLock.
// Then the session's name erased and freed (_Tidy(true): EAX).
// Unwinding (funcinfo 0x678068, 38 states): the session (~CRunningSession
// 0x45f060, state 0), each text by ~string 0x401b60 while used, _Tidy_free
// 0x401d20 while built or erased, the messages as the kit does, the locks
// (~CLock 0x60da20). The session's name _Tidy_free while erased (37).
// Known differences: the strings' allocator bytes and the session's bytes
// the default constructor leaves alone are uninitialized frame bytes in the
// original (ours 0; the description is overwritten before it is read).

#include "game/call.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
std::int32_t __fastcall String_CompareText(const String* self, void*, const char* s);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_helpers.cpp
std::uint32_t __fastcall NetSession_Init_5bb040(void* self, void*);
// framework/game_config.cpp
std::uint32_t __fastcall GameConfig_HasAmazons(const GameConfig* self, void*);
// framework/string_members.cpp
void __fastcall DestroyStringMember50_45f060(void* self, void*);
void __fastcall SetStringMember14_412130(void* self, void*, const msvc6::String* x);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// framework/win32_synchronize.cpp
std::uint32_t __fastcall Win32_CEvent_Pulse(void* self, void*);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall CDrawThread_PromptForCD(std::uintptr_t self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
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
using ui::message::HeldBy;
using ui::message::MessageForm;

constexpr std::uintptr_t kSessionDefault = 0x005bb040;   // CRunningSession() (NetSession::Init_5bb040)
constexpr std::uintptr_t kSessionDestroy = 0x0045f060;   // ~CRunningSession (DestroyStringMember50_45f060)
S3RE_CODE_CONSTANT std::uintptr_t kGetText = S3RE_CODE(0x00418a10, CEditControl_GetText);          // CEditControl::GetText
S3RE_CODE_CONSTANT std::uintptr_t kSetPlayerName = S3RE_CODE(0x00412130, SetStringMember14_412130);    // SetStringMember14_412130 (the string +0x14)
constexpr std::uintptr_t kGetLock = 0x004672d0;          // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;    // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;      // Win32::CLock::~CLock
constexpr std::uintptr_t kGetSelection = 0x0041f3a0;     // CListBox::GetSelection
constexpr std::uintptr_t kHasAmazons = 0x00413bd0;       // GameConfig::HasAmazons
constexpr std::uintptr_t kCompareChars = 0x0040a0e0;     // string::compare_cstr
S3RE_CODE_CONSTANT std::uintptr_t kPromptForCd = S3RE_CODE(0x00497040, CDrawThread_PromptForCD);      // Menus::CDrawThread::PromptForCD
constexpr std::uintptr_t kPulse = 0x0047fc80;            // Win32::CEvent::Pulse
constexpr std::uintptr_t kPostCommand = 0x00416140;      // CScreenElement::PostCommand
constexpr std::uintptr_t kStringDestroy = 0x00401b60;    // ~string
constexpr std::uintptr_t kStringTidy = 0x00402170;       // string::_Tidy

constexpr std::size_t kShared = 0xc0;
constexpr std::size_t kDrawThread = 0xc4;
constexpr std::size_t kGraphics = 0xc8;
constexpr std::size_t kGameList = 0x148;   // CListBox*
constexpr std::size_t kNameEdit = 0x150;   // CEditControl*
constexpr std::size_t kElementVbPtr = 4;
// The local CRunningSession.
constexpr std::size_t kSessionBytes = 0x60;
constexpr std::size_t kDescriptionBytes = 0x50;  // copied from the shared data +0xcc
constexpr std::size_t kSessionName = 0x50;       // its name (std::string)
constexpr std::size_t kSessionGameName = 0x30;   // char*: the game's name
constexpr std::size_t kSessionBuild = 0x40;      // two build values (g_buildInfo of the host)
constexpr std::size_t kSessionFlags = 0x4c;      // bit 0: an Amazons game
constexpr std::uint32_t kFlagAmazons = 1;

constexpr std::uint32_t kTextBusy = 0x900b3;         // raw-ok: a text id
constexpr std::uint32_t kTextNoGame = 0x90019;       // raw-ok: a text id
constexpr std::uint32_t kTextOtherBuild = 0x9001a;   // raw-ok: a text id
constexpr std::uint32_t kTextNoAmazons = 0x9015d;    // raw-ok: a text id
constexpr std::uint32_t kTextNoName = 0x90070;       // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::uint32_t kNoSelection = 0xffffffffu;
constexpr std::uint32_t kCdNormal = 8;              // PromptForCD's CD argument
constexpr std::uint32_t kCdAmazons = 9;
constexpr std::int32_t kRequestJoin = 4;            // the requested net state: join a game
constexpr std::uint32_t kCommandJoin = 9;           // PostCommand's command (probably "continue to the game launch")

MenuSharedData& Shared(std::uintptr_t self) {
    return *reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(Field(self, kShared)));
}

std::uint32_t ShowText(std::uintptr_t self, std::uint32_t textId, std::uint32_t race) {
    MessageForm form;
    form.held = HeldBy::kConstruct;
    form.copy = CopyBy::kConstruct;
    return ui::message::ShowTextMessage(Field(self, kGraphics), Field(self, kDrawThread), textId, race, 0, form);
}

// `body` while `text` is live (~string on unwinding), then the text erased
// (_Tidy_free on unwinding) and freed.
template <typename F>
void UseThenFree(String* text, F&& body) {
    __try {
        body();
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), text);
        }
    }
    __try {
        msvc6::String_Erase(text, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            ui::message::TidyFree(text);
        }
    }
    msvc6::String_Tidy(text, nullptr, 1);
}

// `body` with the name edit's text.
template <typename F>
void WithName(std::uintptr_t self, F&& body) {
    String text;
    const auto* got = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(
        CallThis(S3RE_CALL(kGetText, CEditControl_GetText), Field(self, kNameEdit), &text)));
    UseThenFree(&text, [&] { body(got); });
}

// `body` under the shared data's lock.
template <typename F>
void Locked(std::uintptr_t self, F&& body) {
    std::uint32_t lock = 0;  // a Win32::CLock
    CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), &lock,
             CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Field(self, kShared)));
    __try {
        body();
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
        }
    }
    CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
}

std::uint32_t SessionWord(const std::uint8_t* session, std::size_t offset) {
    std::uint32_t value;
    std::memcpy(&value, session + offset, 4);
    return value;
}

bool AmazonsGame(const std::uint8_t* session) { return (SessionWord(session, kSessionFlags) & kFlagAmazons) != 0; }

// The local session = the shared data's (0x47f5f7..0x47f630), the player name stored.
void TakeSession(std::uintptr_t self, std::uint8_t* session) {
    MenuSharedData& shared = Shared(self);
    std::memcpy(session, shared.session, kDescriptionBytes);
    msvc6::String_AssignSubstr(reinterpret_cast<String*>(session + kSessionName), nullptr, &shared.session_name, 0,
                               g_stringNpos.get());
    WithName(self, [&](const String* name) {
        msvc6::String_AssignSubstr(&Shared(self).player_name, nullptr, name, 0, g_stringNpos.get());
    });
}

bool CdPresent(std::uintptr_t self, const std::uint8_t* session) {
    const std::uint32_t cd = AmazonsGame(session) ? kCdAmazons : kCdNormal;
    String text;
    const auto* got = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(
        CallThis(S3RE_CALL(kPromptForCd, CDrawThread_PromptForCD), Field(self, kDrawThread), &text, cd, 0u)));
    bool present = false;
    UseThenFree(&text, [&] {
        present = CallThis(S3RE_CALL(kCompareChars, msvc6::String_CompareText), got, texts::kEmpty.c_str()) != 0;
    });
    return present;
}

// The join request (0x47fb6c..0x47fc16), under the lock.
void RequestJoin(std::uintptr_t self, const std::uint8_t* session) {
    MenuSharedData& shared = Shared(self);
    shared.requested_state = kRequestJoin;
    const auto* name = reinterpret_cast<const char*>(static_cast<std::uintptr_t>(SessionWord(session, kSessionGameName)));
    if (name != nullptr) {
        String temporary;
        const std::uint8_t allocator = 0;  // an uninitialized frame byte in the original
        msvc6::String_FromText(&temporary, nullptr, name, &allocator);
        __try {
            msvc6::String_AssignSubstr(&shared.game_name, nullptr, &temporary, 0, g_stringNpos.get());
        } __finally {
            if (AbnormalTermination()) {
                ui::message::TidyFree(&temporary);
            }
        }
        msvc6::String_Tidy(&temporary, nullptr, 1);
    } else {
        const char* empty = texts::kEmpty.c_str();
        msvc6::String_AssignChars(&shared.game_name, nullptr, empty, msvc6::detail::Length(empty));
    }
    CallThis(S3RE_CALL(kPulse, Win32_CEvent_Pulse), shared.net_to_event);
    CallThis(S3RE_CALL(kPostCommand, CScreenElement_PostCommand), ElementAt(self + kElementVbPtr), kCommandJoin, 0u);
}

// Everything between the session's construction and its destruction.
void JoinGame(std::uintptr_t self, std::uint8_t* session) {
    WithName(self, [&](const String* name) {
        CallThis(S3RE_CALL(kSetPlayerName, SetStringMember14_412130), g_config.address(), name);
    });
    if (Shared(self).busy != 0) {
        ShowText(self, kTextBusy, kAnyRace);
        return;
    }
    Locked(self, [&] { TakeSession(self, session); });
    const std::uint32_t selection = CallThis(S3RE_CALL(kGetSelection, CListBox_GetSelection), Field(self, kGameList));
    if (selection == kNoSelection) {
        ShowText(self, kTextNoGame, selection);
        return;
    }
    if (g_debugSwitch.get() == 0 && (SessionWord(session, kSessionBuild) != g_buildInfo.get()[0] ||
                                     SessionWord(session, kSessionBuild + 4) != g_buildInfo.get()[1])) {
        ShowText(self, kTextOtherBuild, kAnyRace);
        return;
    }
    if (AmazonsGame(session) &&
        (CallThis(S3RE_CALL(kHasAmazons, GameConfig_HasAmazons), g_config.address()) & 0xff) == 0) {
        ShowText(self, kTextNoAmazons, kAnyRace);
        return;
    }
    bool empty = false;
    WithName(self, [&](const String* name) {
        empty = CallThis(S3RE_CALL(kCompareChars, msvc6::String_CompareText), name, texts::kEmpty.c_str()) == 0;
    });
    if (empty) {
        ShowText(self, kTextNoName, kAnyRace);
        return;
    }
    if (!CdPresent(self, session)) {
        return;
    }
    Locked(self, [&] { RequestJoin(self, session); });
}

}  // namespace

// Purpose: The connection dialog's "Join Game" button: stores the player
// name, takes the selected game's session and, if the game can be joined
// (same build, the Amazons if the game uses them, a player name, the CD),
// asks the menu's net thread to join it.
std::uint32_t __fastcall CConnectionDialog_OnJoinGame(std::uintptr_t self, void* /*edx*/, std::uint32_t /*sender*/) {
    alignas(4) std::uint8_t session[kSessionBytes] = {};  // frame leftovers in the original (see the header)
    CallThis(S3RE_CALL(kSessionDefault, NetSession_Init_5bb040), reinterpret_cast<std::uintptr_t>(session));
    auto* name = reinterpret_cast<String*>(session + kSessionName);
    __try {
        JoinGame(self, session);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kSessionDestroy, DestroyStringMember50_45f060),
                     reinterpret_cast<std::uintptr_t>(session));
        }
    }
    __try {
        msvc6::String_Erase(name, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            ui::message::TidyFree(name);
        }
    }
    return CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), name, 1u);  // _Tidy(true) 0x402170: EAX
}

using JoinGameFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t sender);
S3RE_HOOK(0x0047f480, CConnectionDialog_OnJoinGame, JoinGameFn, Original_CConnectionDialog_OnJoinGame,
          CConnectionDialog_OnJoinGame);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h; as
// connection_search_new_game.cpp): the dialog and its shared data in the
// scene (busy now and then; the session description with the build values
// matching g_buildInfo in most runs, the Amazons flag at random, its name
// pointer null or a scene text). Recording stubs: GetText and PromptForCD
// (a scene string: empty or letters), SetPlayerName, GetSelection,
// HasAmazons, TextAddress, ShowMessageBox, the locks, Pulse, PostCommand;
// any stub may throw. The string code and the session's constructor and
// destructor run. Compared: EAX, the scene, the heap and the calls.
// Written in b3-part8, run in t5.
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

void FillText(String* s, test::Rng& rng) {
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
}

void Compare(test::Context& ctx, JoinGameFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kGetText, 1>().This<kSetPlayerName, 1>().This<kGetSelection, 0>().This<kHasAmazons, 0>();
    stubs.This<kPromptForCd, 3>().This<kPulse, 0>().This<kPostCommand, 2>();
    stubs.This<ui::message::kTextAddress, 2>().This<ui::message::kShowMessageBox, 2>();
    stubs.This<kGetLock, 0>().This<kLockConstruct, 1>().This<kLockDestroy, 0>();
    dt::Ctl().stringArgs[ui::message::kShowMessageBox] = 1;
    dt::Ctl().stringArgs[kSetPlayerName] = 1;
    dt::Ctl().outputArgs[kGetText] = 1;
    dt::Ctl().outputArgs[kPromptForCd] = 1;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kGetSelection) {
            *eax = rng.Chance(1, 5) ? kNoSelection : rng.Below(4);
        } else if (id == kHasAmazons) {
            *eax = rng.Chance(1, 3) ? 0u : 1u;
        } else if (id == kGetText || id == kPromptForCd) {
            FillText(reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[0])), rng);
            *eax = args[0];
        } else if (id == ui::message::kTextAddress) {
            const std::uint32_t pick = rng.Below(4);
            *eax = pick == 0 ? 0 : pick == 1 ? texts::kEmpty.address() : scene::SceneAt(kText);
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
        auto* shared = reinterpret_cast<MenuSharedData*>(s + kSharedAt);
        shared->busy = fill.Chance(1, 5) ? 1 : 0;
        if (fill.Chance(4, 5)) {
            std::memcpy(shared->session + kSessionBuild, &g_buildInfo.get()[0], 8);
        }
        const std::uint32_t namePtr = fill.Chance(1, 4) ? 0 : scene::SceneAt(kText);
        std::memcpy(shared->session + kSessionGameName, &namePtr, 4);
        std::memset(&shared->session_name, 0, sizeof(String));
        std::memset(&shared->player_name, 0, sizeof(String));
        std::memset(&shared->game_name, 0, sizeof(String));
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
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(12)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt,
                                             [&] { return Original_CConnectionDialog_OnJoinGame(self, nullptr, sender); });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, sender); });
        if (options.failAllocation >= 0 &&
            (r1.caught.code == kAccessViolation || r2.caught.code == kAccessViolation)) {
            continue;  // a failed fake allocation (see connection_search_new_game.cpp)
        }
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "CConnectionDialog_OnJoinGame", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            ++failures;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
}

// Wrong: joins without checking the player name and the CD.
std::uint32_t __fastcall WrongOnJoinGame(std::uintptr_t self, void* edx, std::uint32_t sender) {
    if (Shared(self).busy != 0) {
        return CConnectionDialog_OnJoinGame(self, edx, sender);
    }
    alignas(4) std::uint8_t session[kSessionBytes] = {};
    CallThis(kSessionDefault, reinterpret_cast<std::uintptr_t>(session));
    Locked(self, [&] { TakeSession(self, session); });
    Locked(self, [&] { RequestJoin(self, session); });
    return CallThis(kStringTidy, reinterpret_cast<String*>(session + kSessionName), 1u);
}

}  // namespace

S3RE_TEST(ConnectionJoinGame_MatchOriginal) {
    Compare(ctx, &CConnectionDialog_OnJoinGame, 3000);
}

S3RE_TEST(ConnectionJoinGame_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnJoinGame, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

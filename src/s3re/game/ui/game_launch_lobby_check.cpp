// Menus::priv::CGameLaunchDialog::CheckLobbyConnection (0x00490f30;
// Dirk\netdialogs.cpp, wip/r19-part5). thiscall, no arguments, called by
// OnIdle; EAX unused by the caller (ours leaves 0).
//
//   setup = {0, 0, 0} (0x5dc810); CLock(shared->GetLock()) (0x4672d0,
//   0x60da00; EH state 0). Unless the shared data's lobby flag (+0x15c) is
//   clear, loops while the lobby (shared +0x164) hands out a player setup
//   (Lobby_sub_452510(&setup), false: done) until one has NetPlayer
//   (0x49fbb0) 6 and a non-zero member 4 (0x618250). Then: the lobby
//   connection is gone:
//   - message = string(string(string(TextAddress(0x900a7)))) (the inlined
//     null check, assign, copy constructor 0x4078a0 and assign 0x401d60),
//     CDrawThread::ShowMessageBox(+0xc0)(&message, 1) 0x496d50, then the
//     message's erase(0, npos) and _Tidy(true) (its inlined destructor);
//   - a second CLock on the same lock (state 6), DisconnectFromLobby
//     0x467890, RequestLeaveSession 0x4672e0;
//   - two strings built the same way from "" (0x7a7868),
//     GameConfig::SetLobbyLogin(0, &name, &password, 0) 0x412380 (probably
//     forgets the stored login), both destroyed;
//   - the element (vbptr +4) PostCommand(13, 0) 0x416140; ~CLock.
//   ~CLock.
// The strings' allocator bytes are an uninitialized byte of the original's
// frame; ours use 0 (docs/reimplementation_notes.md, "Uninitialized stack
// data in general"): the strings are locals, the byte is copied between
// them and never read, so nothing observable depends on it.
// Unwinding (funcinfo 0x67a040, 17 states): reproduced as a table (state ->
// parent, action): the locks' ~CLock 0x60da20, the strings' _Tidy_free
// 0x401d20 or ~string 0x401b60, in the original's order.

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_status.cpp
std::uint32_t __fastcall CLobbyManager_TakeStatusMessage(std::uintptr_t self, void*, std::uint32_t message);
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);
// framework/framework_helpers.cpp
std::uint32_t __fastcall Lobby_ZeroThreeDwords_5dc810(void* self, void*);
// framework/game_config_lobby.cpp
void __fastcall GameConfig_SetLobbyLogin(GameConfig* self, void*, std::uint32_t flag, const msvc6::String* a,
                                         const msvc6::String* b, std::uint32_t c);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);
// net/menu_shared_data.cpp
void __fastcall CMenuSharedData_DisconnectFromLobby(MenuSharedData* self, void*);
void __fastcall CMenuSharedData_RequestLeaveSession(MenuSharedData* self, void*);
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// net/net_player_setup.cpp
std::uint32_t __fastcall DirkPlayer_NetPlayer(std::uintptr_t self, void*);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t c);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t b);

namespace {

using msvc6::String;

constexpr std::uintptr_t kSetupClear = 0x005dc810;      // Lobby::ZeroThreeDwords_5dc810 (ours)
constexpr std::uintptr_t kGetLock = 0x004672d0;         // CMenuSharedData::GetLock (ours)
constexpr std::uintptr_t kLockConstruct = 0x0060da00;   // Win32::CLock::CLock (ours)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;     // Win32::CLock::~CLock (ours)
constexpr std::uintptr_t kNextSetup = 0x00452510;       // Lobby_sub_452510 (original)
constexpr std::uintptr_t kNetPlayer = 0x0049fbb0;       // Dirk::CPlayer::NetPlayer (ours)
constexpr std::uintptr_t kGetMember4 = 0x00618250;      // Folded_GetMember4 (ours)
constexpr std::uintptr_t kTextAddress = 0x005faaa0;     // CGraphicsData::TextAddress (ours)
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;  // Menus::CDrawThread::ShowMessageBox (ours)
constexpr std::uintptr_t kDisconnect = 0x00467890;      // CMenuSharedData::DisconnectFromLobby (ours)
constexpr std::uintptr_t kLeaveSession = 0x004672e0;    // CMenuSharedData::RequestLeaveSession (ours)
constexpr std::uintptr_t kSetLobbyLogin = 0x00412380;   // GameConfig::SetLobbyLogin (ours)
constexpr std::uintptr_t kPostCommand = 0x00416140;     // CScreenElement::PostCommand (ours)
constexpr std::uintptr_t kStringTidyFree = 0x00401d20;  // std::string::_Tidy_free (ours)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;   // std::string::~string (ours)

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kShared = 0xc4;
constexpr std::size_t kGraphics = 0xc8;
constexpr std::size_t kSharedLobbyGame = 0x15c;  // CMenuSharedData: byte, a lobby game
constexpr std::size_t kSharedLobby = 0x164;      // CMenuSharedData: the lobby object

constexpr std::uint32_t kLobbyLostText = 0x900a7;  // raw-ok: a text id, not an offset
constexpr std::uint32_t kTextAnyLanguage = 0xffffffffu;
constexpr std::uint32_t kNetPlayerLost = 6;
constexpr std::uint32_t kCommandLobbyLost = 13;
constexpr std::uint32_t kAll = 0xffffffffu;  // the literal -1 of the inlined copy constructor

std::uint32_t Field(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<const std::uint32_t*>(self + offset);  // raw-ok: the dialog's and shared data's fields
}

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Thiscall2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);

template <typename F>
std::uint32_t Call0(F fn, std::uintptr_t self) {
    return reinterpret_cast<Thiscall0>(fn)(self, nullptr);
}
template <typename F>
std::uint32_t Call1(F fn, std::uintptr_t self, std::uintptr_t a) {
    return reinterpret_cast<Thiscall1>(fn)(self, nullptr, static_cast<std::uint32_t>(a));
}
template <typename F>
std::uint32_t Call2(F fn, std::uintptr_t self, std::uintptr_t a, std::uintptr_t b) {
    return reinterpret_cast<Thiscall2>(fn)(self, nullptr, static_cast<std::uint32_t>(a), static_cast<std::uint32_t>(b));
}
std::uintptr_t Addr(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }

// The locals (the original's frame slots).
struct Frame {
    std::uint32_t lock2;       // ebp-0x70
    std::uint32_t lock1;       // ebp-0x6c
    std::uint32_t setup[3];    // ebp-0x68
    String message;            // ebp-0x5c
    String password;           // ebp-0x4c (G)
    String name;               // ebp-0x3c (D)
    String text;               // ebp-0x2c (B, E)
    String copy;               // ebp-0x1c (C, F)
};

// The unwind map 0x67a040: parent and action per state.
enum class Undo { kLock1, kLock2, kTidyFree, kDestroy };
struct UnwindEntry {
    int parent;
    Undo action;
    String Frame::*string;
};
constexpr UnwindEntry kUnwind[17] = {
    {-1, Undo::kLock1, nullptr},              // 0
    {0, Undo::kTidyFree, &Frame::message},    // 1
    {1, Undo::kTidyFree, &Frame::text},       // 2
    {2, Undo::kTidyFree, &Frame::copy},       // 3
    {0, Undo::kDestroy, &Frame::message},     // 4
    {0, Undo::kTidyFree, &Frame::message},    // 5
    {0, Undo::kLock2, nullptr},               // 6
    {6, Undo::kTidyFree, &Frame::name},       // 7
    {7, Undo::kTidyFree, &Frame::text},       // 8
    {8, Undo::kTidyFree, &Frame::copy},       // 9
    {6, Undo::kDestroy, &Frame::name},        // 10
    {10, Undo::kTidyFree, &Frame::password},  // 11
    {11, Undo::kTidyFree, &Frame::text},      // 12
    {12, Undo::kTidyFree, &Frame::copy},      // 13
    {10, Undo::kDestroy, &Frame::password},   // 14
    {10, Undo::kTidyFree, &Frame::password},  // 15
    {6, Undo::kTidyFree, &Frame::name},       // 16
};

void Unwind(Frame& frame, int state) {
    for (int s = state; s >= 0; s = kUnwind[s].parent) {
        switch (kUnwind[s].action) {
        case Undo::kLock1:
            Call0(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), Addr(&frame.lock1));
            break;
        case Undo::kLock2:
            Call0(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), Addr(&frame.lock2));
            break;
        case Undo::kTidyFree:
            Call0(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), Addr(&(frame.*kUnwind[s].string)));
            break;
        case Undo::kDestroy:
            Call0(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), Addr(&(frame.*kUnwind[s].string)));
            break;
        }
    }
}

// The inlined string(string(string(chars))) into `target` (already empty):
// with chars, `text` = chars, `copy` = text (state `copyState`), target =
// copy (state copyState + 1), both temporaries destroyed.
void BuildString(String* target, String* text, String* copy, const char* chars, const std::uint8_t* allocator,
                 volatile int& state, int copyState) {
    if (chars == nullptr) {
        return;
    }
    text->allocator = *allocator;
    msvc6::String_Tidy(text, nullptr, 0);
    msvc6::String_AssignChars(text, nullptr, chars, msvc6::detail::Length(chars));
    state = copyState;
    msvc6::String_FromSubstr(copy, nullptr, text, 0, kAll, allocator);
    state = copyState + 1;
    msvc6::String_AssignSubstr(target, nullptr, copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(copy, nullptr, 1);
    msvc6::String_Tidy(text, nullptr, 1);
}

void EmptyString(String* target, const std::uint8_t* allocator) {
    target->allocator = *allocator;
    msvc6::String_Tidy(target, nullptr, 0);
}

}  // namespace

std::uint32_t __fastcall CGameLaunchDialog_CheckLobbyConnection(std::uintptr_t self, void* edx);
using CheckLobbyConnectionFn = decltype(&CGameLaunchDialog_CheckLobbyConnection);

S3RE_HOOK(0x00490f30, CGameLaunchDialog_CheckLobbyConnection, CheckLobbyConnectionFn,
          Original_CGameLaunchDialog_CheckLobbyConnection, CGameLaunchDialog_CheckLobbyConnection);

// Purpose: While the game launch screen waits for a lobby game, notices
// that the lobby server connection was lost: tells the player, leaves the
// lobby and the session, forgets the stored lobby login and ends the
// screen.
std::uint32_t __fastcall CGameLaunchDialog_CheckLobbyConnection(std::uintptr_t self, void*) {
    Frame frame;
    const std::uint8_t allocator = 0;  // the original's uninitialized byte (see the header)
    volatile int state = -1;
    __try {
        Call0(S3RE_CALL(kSetupClear, Lobby_ZeroThreeDwords_5dc810), Addr(frame.setup));
        Call1(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), Addr(&frame.lock1),
              Call0(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Field(self, kShared)));
        state = 0;
        if (*reinterpret_cast<const std::uint8_t*>(Field(self, kShared) + kSharedLobbyGame) == 0) {
            __leave;
        }
        for (;;) {  // 0x490f85
            const std::uint32_t found = Call1(S3RE_CALL(kNextSetup, game::ui::CLobbyManager_TakeStatusMessage),
                                              Field(Field(self, kShared), kSharedLobby), Addr(frame.setup)) &
                                        0xff;
            if (found == 0) {
                __leave;
            }
            if (Call0(S3RE_CALL(kNetPlayer, DirkPlayer_NetPlayer), Addr(frame.setup)) == kNetPlayerLost &&
                Call0(S3RE_CALL(kGetMember4, Folded_GetMember4), Addr(frame.setup)) != 0) {
                break;
            }
        }
        // 0x490fbe: the message.
        const auto* lost = reinterpret_cast<const char*>(
            static_cast<std::uintptr_t>(Call2(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress),
                                              Field(self, kGraphics), kLobbyLostText, kTextAnyLanguage)));
        EmptyString(&frame.message, &allocator);
        state = 1;
        BuildString(&frame.message, &frame.text, &frame.copy, lost, &allocator, state, 2);
        state = 4;
        Call2(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox), Field(self, kDrawThread), Addr(&frame.message),
              1);
        state = 5;
        msvc6::String_Erase(&frame.message, nullptr, 0, msvc6::detail::Npos());
        state = 0;
        msvc6::String_Tidy(&frame.message, nullptr, 1);
        // 0x4910ad: leave the lobby.
        Call1(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), Addr(&frame.lock2),
              Call0(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Field(self, kShared)));
        state = 6;
        Call0(S3RE_CALL(kDisconnect, CMenuSharedData_DisconnectFromLobby), Field(self, kShared));
        Call0(S3RE_CALL(kLeaveSession, CMenuSharedData_RequestLeaveSession), Field(self, kShared));
        EmptyString(&frame.name, &allocator);
        state = 7;
        BuildString(&frame.name, &frame.text, &frame.copy, texts::kEmpty.c_str(), &allocator, state, 8);
        EmptyString(&frame.password, &allocator);
        state = 11;
        BuildString(&frame.password, &frame.text, &frame.copy, texts::kEmpty.c_str(), &allocator, state, 12);
        state = 14;
        S3RE_CALL(kSetLobbyLogin, GameConfig_SetLobbyLogin)(
            reinterpret_cast<game::GameConfig*>(g_config.address()), nullptr, 0,
            reinterpret_cast<const msvc6::String*>(static_cast<std::uint32_t>(Addr(&frame.password))),
            reinterpret_cast<const msvc6::String*>(static_cast<std::uint32_t>(Addr(&frame.name))), 0);
        state = 15;
        msvc6::String_Erase(&frame.password, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&frame.password, nullptr, 1);
        state = 16;
        msvc6::String_Erase(&frame.name, nullptr, 0, msvc6::detail::Npos());
        state = 6;
        msvc6::String_Tidy(&frame.name, nullptr, 1);
        const std::uintptr_t vbptr = self + kElementVbPtr;
        const auto displacement = reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(Field(vbptr, 0)))[1];
        Call2(S3RE_CALL(kPostCommand, CScreenElement_PostCommand), vbptr + static_cast<std::intptr_t>(displacement),
              kCommandLobbyLost, 0);
        state = 0;
        Call0(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), Addr(&frame.lock2));
    } __finally {
        if (AbnormalTermination()) {
            Unwind(frame, state);
        } else if (state == 0) {  // 0x4912ad
            state = -1;
            Call0(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), Addr(&frame.lock1));
        }
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog, the shared data, the lobby and the
// text in the scene; every non-string callee a recording stub (results
// from the run's Rng), the string members ours on the scene heap. The
// strings passed to ShowMessageBox / SetLobbyLogin are recorded by
// contents (length, characters), not by their allocator byte. One case in
// three makes the n-th stub call throw a game exception (real
// Win32::ThrowOutOfMemory): the unwinding is compared through the
// ~CLock stub calls and the heap.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;
constexpr std::size_t kThis = 0x800;
constexpr std::size_t kVbTable = 0x40;
constexpr std::size_t kSharedAt = 0x1000;
constexpr std::size_t kLobbyAt = 0x1400;
constexpr std::size_t kText = 0x1800;
constexpr std::size_t kLockAt = 0x1900;

int g_stubCalls = 0;
int g_throwAt = -1;

void Step() {
    if (g_stubCalls++ == g_throwAt) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)("x", "y", 1);
    }
}

std::uint32_t Contents(const String* s) {
    std::uint32_t hash = 0x811c9dc5u ^ s->len;
    if (s->ptr != nullptr) {
        for (std::uint32_t i = 0; i < s->len; ++i) {
            hash = (hash ^ static_cast<std::uint8_t>(s->ptr[i])) * 16777619u;
        }
    }
    return hash;
}

std::uint32_t N(std::uintptr_t v) { return scene::Norm(static_cast<std::uint32_t>(v)); }

std::uint32_t __fastcall GetLockStub(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kGetLock), N(self)});
    Step();
    return scene::SceneAt(kLockAt);
}
bool g_skipLock2 = false;
int g_locks = 0;

std::uint32_t __fastcall LockStub(std::uintptr_t self, void*, std::uint32_t lock) {
    if (g_skipLock2 && g_locks++ == 1) {
        return static_cast<std::uint32_t>(self);
    }
    scene::Log({static_cast<std::uint32_t>(kLockConstruct), N(self), N(lock)});
    Step();
    *reinterpret_cast<std::uint32_t*>(self) = lock;
    return static_cast<std::uint32_t>(self);
}
std::uint32_t __fastcall UnlockStub(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kLockDestroy), N(self), N(*reinterpret_cast<std::uint32_t*>(self))});
    return 0;
}
std::uint32_t __fastcall NextSetupStub(std::uintptr_t self, void*, std::uint32_t setup) {
    scene::Log({static_cast<std::uint32_t>(kNextSetup), N(self), N(setup)});
    Step();
    return scene::Current().rng.Chance(3, 4) ? 0x100u | 1 : 0x2200u;
}
std::uint32_t __fastcall NetPlayerStub(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kNetPlayer), N(self)});
    Step();
    test::Rng& rng = scene::Current().rng;
    return rng.Chance(1, 2) ? kNetPlayerLost : rng.Below(8);
}
std::uint32_t __fastcall GetMember4Stub(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kGetMember4), N(self)});
    Step();
    test::Rng& rng = scene::Current().rng;
    return rng.Chance(1, 2) ? 0 : 1 + rng.Below(5);
}
std::uint32_t __fastcall TextAddressStub(std::uintptr_t self, void*, std::uint32_t id, std::uint32_t language) {
    scene::Log({static_cast<std::uint32_t>(kTextAddress), N(self), id, language});
    Step();
    return scene::Current().rng.Chance(1, 4) ? 0 : scene::SceneAt(kText);
}
std::uint32_t __fastcall ShowMessageBoxStub(std::uintptr_t self, void*, std::uint32_t text, std::uint32_t kind) {
    scene::Log({static_cast<std::uint32_t>(kShowMessageBox), N(self), N(text),
                Contents(reinterpret_cast<const String*>(static_cast<std::uintptr_t>(text))), kind});
    Step();
    return 0x5b0000u;
}
std::uint32_t __fastcall Shared0Stub(std::uintptr_t self, void*) {
    scene::Log({0x467000u, N(self)});
    Step();
    return 0;
}
std::uint32_t __fastcall Shared1Stub(std::uintptr_t self, void*) {
    scene::Log({0x467001u, N(self)});
    Step();
    return 0;
}
std::uint32_t __fastcall SetLobbyLoginStub(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t password,
                                           std::uint32_t name, std::uint32_t b) {
    scene::Log({static_cast<std::uint32_t>(kSetLobbyLogin), N(self), a, N(password),
                Contents(reinterpret_cast<const String*>(static_cast<std::uintptr_t>(password))), N(name),
                Contents(reinterpret_cast<const String*>(static_cast<std::uintptr_t>(name))), b});
    Step();
    return 0;
}
std::uint32_t __fastcall PostCommandStub(std::uintptr_t self, void*, std::uint32_t command, std::uint32_t argument) {
    scene::Log({static_cast<std::uint32_t>(kPostCommand), N(self), command, argument});
    Step();
    return 0;
}

void Compare(test::Context& ctx, CheckLobbyConnectionFn ours, int cases) {
    test::ScopedJump j1(kGetLock, reinterpret_cast<const void*>(&GetLockStub));
    test::ScopedJump j2(kLockConstruct, reinterpret_cast<const void*>(&LockStub));
    test::ScopedJump j3(kLockDestroy, reinterpret_cast<const void*>(&UnlockStub));
    test::ScopedJump j4(kNextSetup, reinterpret_cast<const void*>(&NextSetupStub));
    test::ScopedJump j5(kNetPlayer, reinterpret_cast<const void*>(&NetPlayerStub));
    test::ScopedJump j6(kGetMember4, reinterpret_cast<const void*>(&GetMember4Stub));
    test::ScopedJump j7(kTextAddress, reinterpret_cast<const void*>(&TextAddressStub));
    test::ScopedJump j8(kShowMessageBox, reinterpret_cast<const void*>(&ShowMessageBoxStub));
    test::ScopedJump j9(kDisconnect, reinterpret_cast<const void*>(&Shared0Stub));
    test::ScopedJump j10(kLeaveSession, reinterpret_cast<const void*>(&Shared1Stub));
    test::ScopedJump j11(kSetLobbyLogin, reinterpret_cast<const void*>(&SetLobbyLoginStub));
    test::ScopedJump j12(kPostCommand, reinterpret_cast<const void*>(&PostCommandStub));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + kElementVbPtr, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, static_cast<std::uint32_t>(-0x400 + 4 * static_cast<std::int32_t>(fill.Below(64))));
        scene::Put32(kThis + kShared, scene::SceneAt(kSharedAt));
        s[kSharedAt + kSharedLobbyGame] = fill.Chance(1, 6) ? 0 : static_cast<std::uint8_t>(1 + fill.Below(255));
        scene::Put32(kSharedAt + kSharedLobby, scene::SceneAt(kLobbyAt));
        scene::PutText(fill, kText);
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const int throwAt = fill.Chance(1, 3) ? static_cast<int>(fill.Below(16)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(initial, options, [&] {
            g_stubCalls = 0;
            g_throwAt = throwAt;
            Original_CGameLaunchDialog_CheckLobbyConnection(self, nullptr);
            return 0u;
        });
        const scene::Result b = scene::Run(initial, options, [&] {
            g_stubCalls = 0;
            g_throwAt = throwAt;
            g_locks = 0;
            ours(self, nullptr);
            return 0u;
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CheckLobbyConnection", i)) {
            return;
        }
    }
}

// Wrong: the second CLock left out (its ~CLock still runs).
std::uint32_t __fastcall WrongCheck(std::uintptr_t self, void* edx) {
    g_skipLock2 = true;
    const std::uint32_t result = CGameLaunchDialog_CheckLobbyConnection(self, edx);
    g_skipLock2 = false;
    return result;
}

}  // namespace

S3RE_TEST(CheckLobbyConnection_MatchOriginal) {
    Compare(ctx, &CGameLaunchDialog_CheckLobbyConnection, 1500);
}

S3RE_TEST(CheckLobbyConnection_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongCheck, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

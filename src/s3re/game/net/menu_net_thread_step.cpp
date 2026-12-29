// Menus::CNetThread::Step (0x0045f4c0, slot 9; was Menus::CNetThread::vf09;
// Dirk\MenuNetThread.cpp, r21-part1): thiscall () ret 0. The step of the
// network thread of the multiplayer menus (DirectX::CGameThread::Main
// 0x5b63d0 calls it in its loop; EAX not used). Thread fields in
// menu_net_thread.cpp (+0x44 the CMenuSharedData, layout in
// net/menu_shared_layout.h; +0x48 the CNetSession; +0x4c the local player;
// +0x50 the waitable bag).
//
//   Locals: a CConnectionShortcut S (0x5ba300), a CRunningSession R
//   (Init_5bb040 0x5bb040), three empty strings (game name, player name,
//   password). The bag waits (WaitFor 0x463100(500, 0)).
//   While there is a local player (+0x4c) with messages
//   (CLocalPlayer::HasMessages 0x5c1440): CNetSession::ReceiveSetupMessage
//   0x470e10 on +0x48: 1 -> net state kConnected under the shared lock
//   (GetLock 0x4672d0, CLock 0x60da00 / 0x60da20); 2 / 7 -> LeaveSession
//   0x461c00(1, 1) and SetNetError 0x468200(0x88770136 / 0x8877003c); 3, 4,
//   5, 6, 8 -> LeaveSession(1, 1) and SetNetError(the value itself).
//   Under the shared lock: the net state (+8) and the request (+0xc); S =
//   the current shortcut (+0x7c; operator= 0x5ba9c0); R = the chosen session
//   (+0xcc, 0x50 bytes, its name +0x11c); the error flag (+0x70), online
//   (+0x15c); the three strings = +0x12c, +0x13c, +0x14c; in kConnected
//   the status text (+0x78) = 0x900aa.
//   No error flag and not connected, request above the state (one step up,
//   by the request):
//     1 RefreshConnectionShortcuts 0x460120; 2 OpenConnection 0x4602d0(S by
//     value, copy 0x5ba5f0); 3 SelectSession 0x460420(R by value, its copy
//     inlined: allocator byte = the error flag, _Tidy(false), assign(R.name,
//     0, -1)); 4 offline: OpenSession 0x4605f0(R by value (0x45ffd0),
//     &player, &password, 0); online: OpenConnection(S), then OpenSession
//     (..., 1); 5 offline: below kConnectionOpen OpenConnection(S) first;
//     online: OpenConnection(a CTCPConnectionShortcut 0x5bacb0 made from
//     string("") (0x401a10(text, -1)), destroyed by ~CConnectionShortcut
//     0x5ba7b0); then CreateSession 0x4611e0(&player, &game, &password);
//     6 Menu_LeaveSessionState 0x4619d0; else ThrowAssertmentFailed(
//     "Invalid Netstate", MenuNetThread.cpp, 246).
//   Request below the state (by the request, unsigned): 0 / 1 LeaveSession
//     (1, 0) and ResetSessions 0x461a20(0 / 1); 2 / 3 LeaveSession(2 / 3,
//     0); 4 / 5 ThrowAssertmentFailed("was soll das?", 272 / 275); above 5
//     nothing.
//   After either: VERIFY(PulseEvent(the shared data's net_from_event
//     handle)) inlined (synchronize.ipp line 289; the location string as in
//     CMenuSharedData's requests; after the never-returning throw the
//     location is erased (0x407b10) and freed).
//   Request equal to the state, or after the pulse: without the error flag
//     (re-read) RefreshSessionLists 0x461f60.
//   Then (always): under the shared lock, online and the lobby client (+0x160)
//   logged in (IsLoggedIn 0x5dd3a0): CLobbyManager::Update 0x4532f0(1) on
//   +0x164. PollSession 0x4625e0, SendTypedKeys 0x462650; in kCreate
//   CNetSession::SetMaxPlayers 0x471850(GameSettings::HumanPlayerCount
//   0x435ac0). The strings and R's name destroyed (the inlined ~string:
//   split, erase(0, npos), _Tidy(true)), ~CConnectionShortcut(S). EAX: its.
//
// Known differences (uninitialized stack data, docs/reimplementation_notes.md):
// the three strings' allocator bytes are a never-written frame byte in the
// original (ours 0); the copy of R for OpenSession (0x45ffd0) takes the low
// byte of R's address, which differs with the frame. Allocator bytes are
// never read. When a callee throws, the original's EH frame destroys the
// locals; ours doesn't (their buffers stay allocated): only on the way to a
// fatal error.

#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/program.h"
#include "system/threads.h"
#include "game/framework/running_session.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game::ui {
}  // namespace s3re::game::ui
namespace s3re::game {
void __fastcall MenuCNetThread_OpenConnection(
    menus::CNetThread* self, void* edx, msvc6::ObjectBytes<framework::CConnectionShortcut> shortcut);  // game/net/menu_net_thread_requests.cpp
void __fastcall MenuCNetThread_SelectSession(menus::CNetThread* self, void* edx,
                                                      framework::CRunningSession session);  // menu_net_thread_requests.cpp
void __fastcall MenuCNetThread_OpenSession(menus::CNetThread* self, void* edx, framework::CRunningSession session,
                                                    const msvc6::String* playerName, const msvc6::String* password,
                                                    std::uint32_t lobby);  // game/net/menu_net_thread_open.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_HasMessages(s3re::game::framework::CLocalPlayer* self,
                                                          void*);  // game/framework/directx_play_players.cpp
s3re::game::framework::CRunningSession* __fastcall DirectX_CRunningSession_CopyConstruct(s3re::game::framework::CRunningSession* self, void*,
                                             const s3re::game::framework::CRunningSession* other);  // game/net/menu_net_thread.cpp
s3re::game::framework::CConnectionShortcut* __fastcall DirectX_CTCPConnectionShortcut_Construct(
    s3re::game::framework::CConnectionShortcut* self, void*, msvc6::String host);  // game/framework/directx_netsession_game.cpp
void __fastcall Menu_LeaveSessionState(s3re::game::menus::CNetThread* self, void*);  // game/net/net_small.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const ::s3re::msvc6::String* location);  // game/framework/win32_throwers.cpp
s3re::game::framework::CRunningSession* __fastcall DirectX_CRunningSession_ConstructEmpty(s3re::game::framework::CRunningSession* self, void*);  // game/framework/framework_helpers.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using framework::MakeEmpty;
using msvc6::String;

S3RE_CODE_CONSTANT std::uintptr_t kBagWaitFor = S3RE_CODE(0x00463100, Hooked_CWin32WaitableBag_WaitFor);          // CWin32WaitableBag<CWin32Waitable>::WaitFor(ms, throw)
constexpr std::uintptr_t kHasMessages = 0x005c1440;         // DirectX::CLocalPlayer::HasMessages
constexpr std::uintptr_t kReceiveSetupMessage = 0x00470e10;  // CNetSession::ReceiveSetupMessage
constexpr std::uintptr_t kGetLock = 0x004672d0;             // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;       // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;         // Win32::CLock::~CLock
constexpr std::uintptr_t kLeaveSession = 0x00461c00;        // Menus::CNetThread::LeaveSession(state, setRequest)
constexpr std::uintptr_t kSetNetError = 0x00468200;         // CMenuSharedData::SetNetError(hr)
constexpr std::uintptr_t kShortcutConstruct = 0x005ba300;   // CConnectionShortcut::CConnectionShortcut
constexpr std::uintptr_t kShortcutCopy = 0x005ba5f0;        // CConnectionShortcut(const CConnectionShortcut&)
constexpr std::uintptr_t kShortcutAssign = 0x005ba9c0;      // CConnectionShortcut::operator=
constexpr std::uintptr_t kShortcutDestroy = 0x005ba7b0;     // CConnectionShortcut::~CConnectionShortcut
constexpr std::uintptr_t kTcpShortcutConstruct = 0x005bacb0;  // CTCPConnectionShortcut(string address)
constexpr std::uintptr_t kRefreshShortcuts = 0x00460120;    // Menus::CNetThread::RefreshConnectionShortcuts
constexpr std::uintptr_t kOpenConnection = 0x004602d0;      // Menus::CNetThread::OpenConnection(shortcut)
constexpr std::uintptr_t kSelectSession = 0x00460420;       // Menus::CNetThread::SelectSession(session)
constexpr std::uintptr_t kOpenSession = 0x004605f0;         // Menus::CNetThread::OpenSession(session, ...)
constexpr std::uintptr_t kCreateSession = 0x004611e0;       // Menus::CNetThread::CreateSession(...)
constexpr std::uintptr_t kLeaveSessionState = 0x004619d0;   // Menu_LeaveSessionState
constexpr std::uintptr_t kResetSessions = 0x00461a20;       // Menus::CNetThread::ResetSessions(state)
constexpr std::uintptr_t kRefreshSessionLists = 0x00461f60;  // Menus::CNetThread::RefreshSessionLists
constexpr std::uintptr_t kPollSession = 0x004625e0;         // Menus::CNetThread::PollSession
constexpr std::uintptr_t kSendTypedKeys = 0x00462650;       // Menus::CNetThread::SendTypedKeys
constexpr std::uintptr_t kIsLoggedIn = 0x005dd3a0;          // LobbyClient::CLobbyClient::IsLoggedIn
constexpr std::uintptr_t kLobbyManagerUpdate = 0x004532f0;  // Menus::priv::CLobbyManager::Update(bool)
constexpr std::uintptr_t kHumanPlayerCount = 0x00435ac0;    // GameSettings::HumanPlayerCount
constexpr std::uintptr_t kSetMaxPlayers = 0x00471850;       // CNetSession::SetMaxPlayers(n)
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (fastcall)
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;     // Win32::ThrowWin32Error (fastcall)

constexpr std::uint32_t kWaitMs = 500;
constexpr std::uint32_t kLineInvalidNetstate = 246;  // MenuNetThread.cpp
constexpr std::uint32_t kLineJoinBelow = 272;        // "was soll das?" (request kJoin below the state)
constexpr std::uint32_t kLineCreateBelow = 275;      // (request kCreate below the state)
constexpr std::uint32_t kLinePulseEvent = 289;       // Win32\synchronize.ipp, CEvent::Pulse
constexpr std::uint32_t kAllChars = 0xffffffffu;     // the -1 the inlined copies pass as the count
constexpr std::uint32_t kStatusConnected = 0x900aa;  // raw-ok: text id
constexpr std::uint32_t kSessionLost = 0x88770136;    // DPERR_SESSIONLOST (setup message 2)
constexpr std::uint32_t kSessionFull = 0x8877003c;   // DPERR_CANTCREATEPLAYER (setup message 7)

// ReceiveSetupMessage's results.
enum SetupMessage : std::uint32_t {
    kSetupConnected = 1,
    kSetupNoSessions = 2,
    kSetupError3 = 3,
    kSetupError4 = 4,
    kSetupError5 = 5,
    kSetupError6 = 6,
    kSetupSessionFull = 7,
    kSetupError8 = 8,
};

// DirectX::CConnectionShortcut and DirectX::CRunningSession, as passed by
// value (no member points into the object, so a bitwise move is a move).
using Shortcut = msvc6::ObjectBytes<framework::CConnectionShortcut>;
using RunningSession = framework::CRunningSession;

using BagWaitForFn = framework::CWin32Waitable*(__fastcall*)(framework::CWaitableBag* self, void* edx, std::uint32_t timeout,
                                                        std::uint32_t throwOnTimeout);

void Assert(const GameText& text, std::uint32_t line) {
    S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(text.c_str(), texts::kMenuNetThreadFile.c_str(),
                                                                   line);
}

// What the step copies out of the shared data under its lock.
struct Snapshot {
    std::int32_t state;
    std::int32_t requested;
    std::uint8_t error_flag;
    std::uint8_t online;
};

// The step's locals.
struct Locals {
    Shortcut shortcut;
    RunningSession session;
    String game_name;    // shared +0x12c
    String player_name;  // shared +0x13c
    String password;     // shared +0x14c
};

// 0x45f56a..0x45f618: the setup messages that arrived for the local player.
void ReceiveSetupMessages(menus::CNetThread& thread) {
    while (thread.local_player != nullptr &&
           static_cast<std::uint8_t>(S3RE_CALL(kHasMessages, DirectX_CLocalPlayer_HasMessages)(
               thread.local_player, nullptr)) != 0) {
        const std::uint32_t message =
            thread.session->ReceiveSetupMessage();
        std::uint32_t error = 0;
        switch (message) {
        case kSetupConnected: {
            framework::CLock lock{};  // Win32::CLock (one dword)
            lock.Lock(thread.shared->GetLock());
            thread.shared->net_state = static_cast<std::int32_t>(MenuNetState::kConnected);
            lock.Unlock();
            continue;
        }
        case kSetupNoSessions: error = kSessionLost; break;
        case kSetupSessionFull: error = kSessionFull; break;
        case kSetupError3:
        case kSetupError4:
        case kSetupError5:
        case kSetupError6:
        case kSetupError8: error = message; break;
        default: continue;
        }
        thread.LeaveSession(1, 1);
        thread.shared->SetNetError(error);
    }
}

// 0x45f61e..0x45f703: the shared state copied under the lock.
Snapshot TakeSnapshot(menus::CNetThread& thread, Locals& l) {
    framework::CLock lock{};
    lock.Lock(thread.shared->GetLock());
    Snapshot s{};
    S3RE_TRY {
        MenuSharedData& shared = (*thread.shared);
        s.state = shared.net_state;
        s.requested = shared.requested_state;
        l.shortcut->Assign(shared.shortcut.get());
        l.session.desc = shared.session.desc;
        msvc6::String_AssignSubstr(&l.session.name, nullptr, &shared.session.name, 0, msvc6::detail::Npos());
        s.error_flag = shared.error_flag;
        s.online = shared.online;
        msvc6::String_AssignSubstr(&l.game_name, nullptr, &shared.game_name, 0, msvc6::detail::Npos());
        msvc6::String_AssignSubstr(&l.player_name, nullptr, &shared.player_name, 0, msvc6::detail::Npos());
        msvc6::String_AssignSubstr(&l.password, nullptr, &shared.password, 0, msvc6::detail::Npos());
        if (s.state == static_cast<std::int32_t>(MenuNetState::kConnected)) {
            shared.status_text = kStatusConnected;
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 5
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
    return s;
}

void OpenConnection(menus::CNetThread& thread, const framework::CConnectionShortcut& from) {
    Shortcut copy;
    copy->CopyConstruct(&from);
    S3RE_CALL(kOpenConnection, MenuCNetThread_OpenConnection)(&thread, nullptr, copy);
}

void OpenSession(menus::CNetThread& thread, Locals& l, std::uint32_t lobby) {
    RunningSession copy;
    copy.CopyConstruct(&l.session);
    S3RE_CALL(kOpenSession, MenuCNetThread_OpenSession)(&thread, nullptr, copy, &l.player_name,
                                                        &l.password, lobby);
}

// 0x45f729..0x45f8e8: one step up toward the request.
void StepUp(menus::CNetThread& thread, Locals& l, const Snapshot& s) {
    switch (s.requested) {
    case static_cast<std::int32_t>(MenuNetState::kIdle):
        thread.RefreshConnectionShortcuts();
        break;
    case static_cast<std::int32_t>(MenuNetState::kConnectionOpen):
        OpenConnection(thread, *l.shortcut);
        break;
    case static_cast<std::int32_t>(MenuNetState::kSessionSelected): {
        // The inlined copy constructor; the allocator byte is the error
        // flag's frame byte (0 here).
        RunningSession copy;
        copy.desc = l.session.desc;
        MakeEmpty(&copy.name, s.error_flag);
        msvc6::String_AssignSubstr(&copy.name, nullptr, &l.session.name, 0, kAllChars);
        S3RE_CALL(kSelectSession, MenuCNetThread_SelectSession)(&thread, nullptr, copy);
        break;
    }
    case static_cast<std::int32_t>(MenuNetState::kJoin):
        if (s.online == 0) {
            OpenSession(thread, l, 0);
        } else {
            OpenConnection(thread, *l.shortcut);
            OpenSession(thread, l, 1);
        }
        break;
    case static_cast<std::int32_t>(MenuNetState::kCreate):
        if (s.online == 0) {
            if (s.state < static_cast<std::int32_t>(MenuNetState::kConnectionOpen)) {
                OpenConnection(thread, *l.shortcut);
            }
        } else {
            // A TCP/IP connection with an empty address.
            String address;
            msvc6::String_FromChars(&address, nullptr, texts::kEmpty.c_str(), kAllChars);
            Shortcut tcp;
            const framework::CConnectionShortcut* const made = S3RE_CALL(
                kTcpShortcutConstruct, DirectX_CTCPConnectionShortcut_Construct)(tcp.get(), nullptr, address);
            OpenConnection(thread, *made);
            tcp->Destroy();
        }
        thread.CreateSession(&l.player_name, &l.game_name,
                            &l.password);
        break;
    case static_cast<std::int32_t>(MenuNetState::kConnected):
        S3RE_CALL(kLeaveSessionState, Menu_LeaveSessionState)(&thread, nullptr);
        break;
    default:
        Assert(texts::kInvalidNetstate, kLineInvalidNetstate);
        break;
    }
}

// 0x45fa39..0x45faa1: one step down toward the request (unsigned compare:
// a negative request does nothing).
void StepDown(menus::CNetThread& thread, const Snapshot& s) {
    switch (static_cast<std::uint32_t>(s.requested)) {
    case static_cast<std::uint32_t>(MenuNetState::kNone):
    case static_cast<std::uint32_t>(MenuNetState::kIdle):
        thread.LeaveSession(static_cast<std::uint32_t>(MenuNetState::kIdle), 0);
        thread.ResetSessions(static_cast<std::uint32_t>(s.requested));
        break;
    case static_cast<std::uint32_t>(MenuNetState::kConnectionOpen):
    case static_cast<std::uint32_t>(MenuNetState::kSessionSelected):
        thread.LeaveSession(static_cast<std::uint32_t>(s.requested), 0);
        break;
    case static_cast<std::uint32_t>(MenuNetState::kJoin):
        Assert(texts::kWasSollDas, kLineJoinBelow);
        break;
    case static_cast<std::uint32_t>(MenuNetState::kCreate):
        Assert(texts::kWasSollDas, kLineCreateBelow);
        break;
    default:
        break;
    }
}

// VERIFY(PulseEvent(hHandle)) of the shared data's net_from_event (the
// inlined CEvent::Pulse, 0x45f8ed..0x45fa2e and 0x45faa6..0x45fbe5): wakes
// the menu dialogs waiting for the net thread. `allocator` is the frame
// byte the original's strings take (the error flag, 0 on this path).
void PulseMenus(menus::CNetThread& thread, std::uint8_t allocator) {
    const framework::CEvent* const event = thread.shared->net_from_event;
    bool built = false;
    String location;
    if (PulseSignal(event->handle) == 0) {
        MakeEmpty(&location, allocator);
        String text;
        MakeEmpty(&text, allocator);
        msvc6::String_AssignChars(&text, nullptr, texts::kEmpty.c_str(), msvc6::detail::Length(texts::kEmpty.c_str()));
        String copy;
        msvc6::String_FromSubstr(&copy, nullptr, &text, 0, kAllChars, &allocator);
        msvc6::String_AssignSubstr(&location, nullptr, &copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&copy, nullptr, 1);
        msvc6::String_Tidy(&text, nullptr, 1);
        built = true;
        const std::uint32_t error = LastSystemError();
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
            texts::kVerifyPulseEvent.c_str(), texts::kSynchronizeIpp.c_str(), kLinePulseEvent, error, &location);
    }
    if (built) {  // only after ThrowWin32Error returned
        framework::CallEraseAndFree(&location);
    }
}

// 0x45fbfb..0x45fc7c: the lobby, the session's keep-alive and typed keys.
void UpdateSession(menus::CNetThread& thread) {
    framework::CLock lock{};
    lock.Lock(thread.shared->GetLock());
    S3RE_TRY {
        const MenuSharedData& shared = (*thread.shared);
        if (shared.online != 0 &&
            static_cast<std::uint8_t>(shared.lobby_client->IsLoggedIn()) !=
                0) {
            thread.shared->lobby_manager->Update(1);
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 17
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
    thread.PollSession();
    thread.SendTypedKeys();
    if (thread.shared->net_state == static_cast<std::int32_t>(MenuNetState::kCreate)) {
        const std::uint32_t humans = g_gameSettings->HumanPlayerCount();
        thread.session->SetMaxPlayers(humans);
    }
}

}  // namespace

void __fastcall MenuCNetThread_Step(menus::CNetThread* self, void* edx);
using StepFn = void(__fastcall*)(menus::CNetThread* self, void* edx);
S3RE_HOOK(0x0045f4c0, MenuCNetThread_Step,decltype(&MenuCNetThread_Step), Original_MenuCNetThread_Step, MenuCNetThread_Step);

// Purpose: One step of the multiplayer menus' network thread: takes the
// setup messages that arrived, moves the connection one level toward what
// the menu dialogs request (refresh the connections, open one, select,
// join or create a session, or leave), wakes the dialogs, refreshes the
// session lists and keeps the lobby and the joined session alive.
void __fastcall MenuCNetThread_Step(menus::CNetThread* self, void*) {
    self->CNetThread::Step();
}

void menus::CNetThread::Step() {
    auto& thread = *this;
    Locals l;
    l.shortcut->ConstructEmpty();
    l.session.ConstructEmpty();
    MakeEmpty(&l.game_name, 0);  // allocator bytes: see the header
    MakeEmpty(&l.player_name, 0);
    MakeEmpty(&l.password, 0);
    S3RE_CALL_TOOLED(0x00463100, Hooked_CWin32WaitableBag_WaitFor, BagWaitForFn)(thread.waits.get(), nullptr, kWaitMs, 0);
    ReceiveSetupMessages(thread);
    const Snapshot s = TakeSnapshot(thread, l);
    if (s.error_flag == 0 && s.state != static_cast<std::int32_t>(MenuNetState::kConnected)) {
        if (s.requested != s.state) {
            if (s.requested > s.state) {
                StepUp(thread, l, s);
            } else {
                StepDown(thread, s);
            }
            PulseMenus(thread, s.error_flag);
        }
        if (thread.shared->error_flag == 0) {
            thread.RefreshSessionLists();
        }
    }
    UpdateSession(thread);
    framework::EraseAndFree(&l.password);
    framework::EraseAndFree(&l.player_name);
    framework::EraseAndFree(&l.game_name);
    framework::EraseAndFree(&l.session.name);
    l.shortcut->Destroy();
}

}  // namespace s3re::game

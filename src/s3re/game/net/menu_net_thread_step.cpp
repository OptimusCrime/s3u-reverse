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
#include "game/framework/exception_strings.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game::ui {
std::uint32_t __fastcall CLobbyManager_Update(std::uintptr_t self, void* edx,
                                              std::uint32_t unused);  // game/ui/lobby_manager_update.cpp
}  // namespace s3re::game::ui
namespace s3re::game {
std::uint32_t __fastcall MenuCNetThread_OpenConnection(
    std::uint32_t self, void* edx, ConnectionShortcutArg shortcut);  // game/net/menu_net_thread_requests.cpp
std::uint32_t __fastcall MenuCNetThread_SelectSession(std::uint32_t self, void* edx,
                                                      RunningSessionArg session);  // menu_net_thread_requests.cpp
std::uint32_t __fastcall MenuCNetThread_OpenSession(std::uint32_t self, void* edx, RunningSessionArg session,
                                                    std::uint32_t playerName, const msvc6::String* password,
                                                    std::uint32_t lobby);  // game/net/menu_net_thread_open.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_HasMessages(void* self,
                                                          void*);  // game/framework/directx_play_players.cpp
std::uint32_t __fastcall CNetSession_ReceiveSetupMessage(std::uint32_t self,
                                                         void*);  // game/net/net_session_receive_setup.cpp
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);        // game/framework/win32_locks.cpp
void* __fastcall CMenuSharedData_GetLock(::s3re::game::MenuSharedData*, void*);  // game/net/menu_shared_data.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);                 // game/framework/win32_locks.cpp
std::uint32_t __fastcall MenuCNetThread_LeaveSession(
    std::uint32_t self, void*, std::uint32_t state,
    std::uint32_t setRequest);  // game/net/menu_net_thread_leave.cpp
std::uint32_t __fastcall CMenuSharedData_SetNetError(::s3re::game::MenuSharedData* self, void*,
                                                     std::int32_t code);  // game/net/menu_shared_data.cpp
void* __fastcall DirectX_CConnectionShortcut_Assign(
    void* self, void*,
    const ::s3re::game::framework::CConnectionShortcut* other);  // game/framework/directx_netsession.cpp
void* __fastcall DirectX_CConnectionShortcut_CopyConstruct(
    void* self, void*,
    const ::s3re::game::framework::CConnectionShortcut* other);  // game/framework/directx_netsession.cpp
std::uint32_t __fastcall RunningSession_Copy(std::uintptr_t self, void*,
                                             std::uint32_t other);  // game/net/menu_net_thread.cpp
std::uint32_t __fastcall MenuCNetThread_RefreshConnectionShortcuts(std::uint32_t self,
                                                                   void*);  // game/net/menu_net_thread_lists.cpp
void* __fastcall DirectX_CTCPConnectionShortcut_Construct(
    void* self, void*, msvc6::String host);  // game/framework/directx_netsession_game.cpp
std::uint32_t __fastcall DirectX_CConnectionShortcut_Destroy(void* self,
                                                             void*);  // game/framework/directx_netsession.cpp
std::uint32_t __fastcall MenuCNetThread_CreateSession(
    std::uint32_t self, void*, std::uint32_t playerName, const ::s3re::msvc6::String* sessionName,
    const ::s3re::msvc6::String* password);  // game/net/menu_net_thread_create.cpp
std::uint32_t __fastcall Menu_LeaveSessionState(std::uintptr_t self, void*);  // game/net/net_small.cpp
std::uint32_t __fastcall MenuCNetThread_ResetSessions(std::uint32_t self, void*,
                                                      std::uint32_t state);  // game/net/menu_net_thread_lists.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const ::s3re::msvc6::String* location);  // game/framework/win32_throwers.cpp
std::uint32_t __fastcall LobbyClient_CLobbyClient_IsLoggedIn(void* self, void*);  // game/net/lobby_client.cpp
std::uint32_t __fastcall MenuCNetThread_PollSession(std::uintptr_t self, void*);  // game/net/menu_net_thread.cpp
std::uint32_t __fastcall MenuCNetThread_SendTypedKeys(std::uint32_t self,
                                                      void*);  // game/net/menu_net_thread_lists.cpp
std::uint32_t __fastcall GameSettings_HumanPlayerCount(::s3re::game::GameSettings* self,
                                                       void*);  // game/ui/game_settings_counts.cpp
void __fastcall CNetSession_SetMaxPlayers(std::uintptr_t self, void*,
                                          std::uint32_t count);  // game/net/net_session_small.cpp
void* __fastcall DirectX_CConnectionShortcut_ConstructEmpty(void* self,
                                                            void*);  // game/framework/directx_netsession.cpp
std::uint32_t __fastcall NetSession_Init_5bb040(void* self, void*);  // game/framework/framework_helpers.cpp
std::uint32_t __fastcall MenuCNetThread_RefreshSessionLists(std::uint32_t self,
                                                            void*);  // game/net/menu_net_thread_sessions.cpp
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
constexpr std::uintptr_t kSessionInit = 0x005bb040;         // NetSession::Init_5bb040 (CRunningSession)
constexpr std::uintptr_t kSessionCopy = 0x0045ffd0;         // CRunningSession(const CRunningSession&)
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
constexpr std::uint32_t kNoSessions = 0x88770136;    // DPERR_NOSESSIONS (setup message 2)
constexpr std::uint32_t kSessionFull = 0x8877003c;   // DPERR_... (setup message 7)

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
using Shortcut = ConnectionShortcutArg;
using RunningSession = RunningSessionArg;

#pragma pack(push, 1)
struct MenuNetThread {
    std::uint8_t unk000[0x44];
    std::uint32_t shared;        // +0x44 the CMenuSharedData
    std::uint32_t session;       // +0x48 the CNetSession
    std::uint32_t local_player;  // +0x4c DirectX::CLocalPlayer (0: none)
    std::uint8_t bag[4];         // +0x50 CWin32WaitableBag<CWin32Waitable>
};
// Win32::CEvent: its CWin32Handle at +4, the handle at +8.
struct EventView {
    std::uint32_t vtable;
    std::uint32_t handle_vtable;
    void* handle;
};
#pragma pack(pop)
static_assert(offsetof(MenuNetThread, bag) == 0x50);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

MenuSharedData& SharedOf(const MenuNetThread& thread) {
    return *reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread.shared));
}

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
void ReceiveSetupMessages(MenuNetThread& thread) {
    while (thread.local_player != 0 &&
           static_cast<std::uint8_t>(S3RE_CALL(kHasMessages, DirectX_CLocalPlayer_HasMessages)(
               reinterpret_cast<void*>(static_cast<std::uintptr_t>(thread.local_player)), nullptr)) != 0) {
        const std::uint32_t message =
            S3RE_CALL(kReceiveSetupMessage, CNetSession_ReceiveSetupMessage)(thread.session, nullptr);
        std::uint32_t error = 0;
        switch (message) {
        case kSetupConnected: {
            std::uint32_t lock = 0;  // Win32::CLock (one dword)
            S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
                &lock, nullptr,
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetLock,
                                                                                   CMenuSharedData_GetLock)(
                    reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread.shared)), nullptr)))));
            SharedOf(thread).net_state = static_cast<std::int32_t>(MenuNetState::kConnected);
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
            continue;
        }
        case kSetupNoSessions: error = kNoSessions; break;
        case kSetupSessionFull: error = kSessionFull; break;
        case kSetupError3:
        case kSetupError4:
        case kSetupError5:
        case kSetupError6:
        case kSetupError8: error = message; break;
        default: continue;
        }
        S3RE_CALL(kLeaveSession, MenuCNetThread_LeaveSession)(Word(&thread), nullptr, 1, 1);
        S3RE_CALL(kSetNetError, CMenuSharedData_SetNetError)(
            reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread.shared)), nullptr, error);
    }
}

// 0x45f61e..0x45f703: the shared state copied under the lock.
Snapshot TakeSnapshot(MenuNetThread& thread, Locals& l) {
    std::uint32_t lock = 0;
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
        &lock, nullptr,
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetLock, CMenuSharedData_GetLock)(
            reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread.shared)), nullptr)))));
    Snapshot s{};
    __try {
        MenuSharedData& shared = SharedOf(thread);
        s.state = shared.net_state;
        s.requested = shared.requested_state;
        S3RE_CALL(kShortcutAssign, DirectX_CConnectionShortcut_Assign)(
            &l.shortcut, nullptr, reinterpret_cast<const framework::CConnectionShortcut*>(shared.shortcut));
        std::memcpy(l.session.desc, shared.session, sizeof(l.session.desc));
        msvc6::String_AssignSubstr(&l.session.name, nullptr, &shared.session_name, 0, msvc6::detail::Npos());
        s.error_flag = shared.error_flag;
        s.online = shared.online;
        msvc6::String_AssignSubstr(&l.game_name, nullptr, &shared.game_name, 0, msvc6::detail::Npos());
        msvc6::String_AssignSubstr(&l.player_name, nullptr, &shared.player_name, 0, msvc6::detail::Npos());
        msvc6::String_AssignSubstr(&l.password, nullptr, &shared.password, 0, msvc6::detail::Npos());
        if (s.state == static_cast<std::int32_t>(MenuNetState::kConnected)) {
            shared.status_text = kStatusConnected;
        }
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 5
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
        }
    }
    S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
    return s;
}

void OpenConnection(MenuNetThread& thread, const Shortcut& from) {
    Shortcut copy;
    S3RE_CALL(kShortcutCopy, DirectX_CConnectionShortcut_CopyConstruct)(
        &copy, nullptr, reinterpret_cast<const framework::CConnectionShortcut*>(&from));
    S3RE_CALL(kOpenConnection, MenuCNetThread_OpenConnection)(Word(&thread), nullptr, copy);
}

void OpenSession(MenuNetThread& thread, Locals& l, std::uint32_t lobby) {
    RunningSession copy;
    S3RE_CALL(kSessionCopy, RunningSession_Copy)(Word(&copy), nullptr, Word(&l.session));
    S3RE_CALL(kOpenSession, MenuCNetThread_OpenSession)(Word(&thread), nullptr, copy, Word(&l.player_name),
                                                        &l.password, lobby);
}

// 0x45f729..0x45f8e8: one step up toward the request.
void StepUp(MenuNetThread& thread, Locals& l, const Snapshot& s) {
    switch (s.requested) {
    case static_cast<std::int32_t>(MenuNetState::kIdle):
        S3RE_CALL(kRefreshShortcuts, MenuCNetThread_RefreshConnectionShortcuts)(Word(&thread), nullptr);
        break;
    case static_cast<std::int32_t>(MenuNetState::kConnectionOpen):
        OpenConnection(thread, l.shortcut);
        break;
    case static_cast<std::int32_t>(MenuNetState::kSessionSelected): {
        // The inlined copy constructor; the allocator byte is the error
        // flag's frame byte (0 here).
        RunningSession copy;
        std::memcpy(copy.desc, l.session.desc, sizeof(copy.desc));
        MakeEmpty(&copy.name, s.error_flag);
        msvc6::String_AssignSubstr(&copy.name, nullptr, &l.session.name, 0, kAllChars);
        S3RE_CALL(kSelectSession, MenuCNetThread_SelectSession)(Word(&thread), nullptr, copy);
        break;
    }
    case static_cast<std::int32_t>(MenuNetState::kJoin):
        if (s.online == 0) {
            OpenSession(thread, l, 0);
        } else {
            OpenConnection(thread, l.shortcut);
            OpenSession(thread, l, 1);
        }
        break;
    case static_cast<std::int32_t>(MenuNetState::kCreate):
        if (s.online == 0) {
            if (s.state < static_cast<std::int32_t>(MenuNetState::kConnectionOpen)) {
                OpenConnection(thread, l.shortcut);
            }
        } else {
            // A TCP/IP connection with an empty address.
            String address;
            msvc6::String_FromChars(&address, nullptr, texts::kEmpty.c_str(), kAllChars);
            Shortcut tcp;
            const std::uint32_t made = Word(S3RE_CALL(
                kTcpShortcutConstruct, DirectX_CTCPConnectionShortcut_Construct)(&tcp, nullptr, address));
            OpenConnection(thread, *reinterpret_cast<const Shortcut*>(static_cast<std::uintptr_t>(made)));
            S3RE_CALL(kShortcutDestroy, DirectX_CConnectionShortcut_Destroy)(&tcp, nullptr);
        }
        S3RE_CALL(kCreateSession, MenuCNetThread_CreateSession)(
            Word(&thread), nullptr, Word(&l.player_name), reinterpret_cast<const msvc6::String*>(&l.game_name),
            reinterpret_cast<const msvc6::String*>(&l.password));
        break;
    case static_cast<std::int32_t>(MenuNetState::kConnected):
        S3RE_CALL(kLeaveSessionState, Menu_LeaveSessionState)(Word(&thread), nullptr);
        break;
    default:
        Assert(texts::kInvalidNetstate, kLineInvalidNetstate);
        break;
    }
}

// 0x45fa39..0x45faa1: one step down toward the request (unsigned compare:
// a negative request does nothing).
void StepDown(MenuNetThread& thread, const Snapshot& s) {
    switch (static_cast<std::uint32_t>(s.requested)) {
    case static_cast<std::uint32_t>(MenuNetState::kNone):
    case static_cast<std::uint32_t>(MenuNetState::kIdle):
        S3RE_CALL(kLeaveSession, MenuCNetThread_LeaveSession)(Word(&thread), nullptr,
                                                              static_cast<std::uint32_t>(MenuNetState::kIdle), 0);
        S3RE_CALL(kResetSessions, MenuCNetThread_ResetSessions)(Word(&thread), nullptr,
                                                                static_cast<std::uint32_t>(s.requested));
        break;
    case static_cast<std::uint32_t>(MenuNetState::kConnectionOpen):
    case static_cast<std::uint32_t>(MenuNetState::kSessionSelected):
        S3RE_CALL(kLeaveSession, MenuCNetThread_LeaveSession)(Word(&thread), nullptr,
                                                              static_cast<std::uint32_t>(s.requested), 0);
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
void PulseMenus(MenuNetThread& thread, std::uint8_t allocator) {
    const auto* const event = reinterpret_cast<const EventView*>(static_cast<std::uintptr_t>(SharedOf(thread).net_from_event));
    bool built = false;
    String location;
    if (g_importPulseEvent.get()(event->handle) == 0) {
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
        const std::uint32_t error = g_importGetLastError.get()();
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
            texts::kVerifyPulseEvent.c_str(), texts::kSynchronizeIpp.c_str(), kLinePulseEvent, error, &location);
    }
    if (built) {  // only after ThrowWin32Error returned
        framework::CallEraseAndFree(&location);
    }
}

// 0x45fbfb..0x45fc7c: the lobby, the session's keep-alive and typed keys.
void UpdateSession(MenuNetThread& thread) {
    std::uint32_t lock = 0;
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
        &lock, nullptr,
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetLock, CMenuSharedData_GetLock)(
            reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread.shared)), nullptr)))));
    __try {
        const MenuSharedData& shared = SharedOf(thread);
        if (shared.online != 0 &&
            static_cast<std::uint8_t>(S3RE_CALL(kIsLoggedIn, LobbyClient_CLobbyClient_IsLoggedIn)(
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(shared.lobby_client)), nullptr)) != 0) {
            S3RE_CALL(kLobbyManagerUpdate, ui::CLobbyManager_Update)(SharedOf(thread).lobby_manager, nullptr, 1);
        }
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 17
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
        }
    }
    S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
    S3RE_CALL(kPollSession, MenuCNetThread_PollSession)(Word(&thread), nullptr);
    S3RE_CALL(kSendTypedKeys, MenuCNetThread_SendTypedKeys)(Word(&thread), nullptr);
    if (SharedOf(thread).net_state == static_cast<std::int32_t>(MenuNetState::kCreate)) {
        const std::uint32_t humans = S3RE_CALL(kHumanPlayerCount, GameSettings_HumanPlayerCount)(
            reinterpret_cast<GameSettings*>(
                static_cast<std::uintptr_t>(static_cast<std::uint32_t>(g_gameSettings.address()))),
            nullptr);
        S3RE_CALL(kSetMaxPlayers, CNetSession_SetMaxPlayers)(thread.session, nullptr, humans);
    }
}

}  // namespace

std::uint32_t __fastcall MenuCNetThread_Step(std::uint32_t self, void* edx);
using StepFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
S3RE_HOOK(0x0045f4c0, MenuCNetThread_Step, StepFn, Original_MenuCNetThread_Step, MenuCNetThread_Step);

// Purpose: One step of the multiplayer menus' network thread: takes the
// setup messages that arrived, moves the connection one level toward what
// the menu dialogs request (refresh the connections, open one, select,
// join or create a session, or leave), wakes the dialogs, refreshes the
// session lists and keeps the lobby and the joined session alive.
std::uint32_t __fastcall MenuCNetThread_Step(std::uint32_t self, void*) {
    auto& thread = *reinterpret_cast<MenuNetThread*>(static_cast<std::uintptr_t>(self));
    Locals l;
    S3RE_CALL(kShortcutConstruct, DirectX_CConnectionShortcut_ConstructEmpty)(&l.shortcut, nullptr);
    S3RE_CALL(kSessionInit, NetSession_Init_5bb040)(&l.session, nullptr);
    MakeEmpty(&l.game_name, 0);  // allocator bytes: see the header
    MakeEmpty(&l.player_name, 0);
    MakeEmpty(&l.password, 0);
    reinterpret_cast<Member2>(kBagWaitFor)(Word(thread.bag), nullptr, kWaitMs, 0);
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
        if (SharedOf(thread).error_flag == 0) {
            S3RE_CALL(kRefreshSessionLists, MenuCNetThread_RefreshSessionLists)(Word(&thread), nullptr);
        }
    }
    UpdateSession(thread);
    framework::EraseAndFree(&l.password);
    framework::EraseAndFree(&l.player_name);
    framework::EraseAndFree(&l.game_name);
    framework::EraseAndFree(&l.session.name);
    return S3RE_CALL(kShortcutDestroy, DirectX_CConnectionShortcut_Destroy)(&l.shortcut, nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the thread, its shared data, the event and the
// strings in the scene; the string members and Init_5bb040 /
// CRunningSession's copy run for real (ours) on the scene heap; every other
// callee is a fake that records into the scene log (results from the run's
// Rng; the shortcut constructor, copy and operator= write the shortcut's
// bytes, so the by-value arguments are compared by contents). PulseEvent
// and GetLastError go through patched import slots (PulseEvent fails in a
// quarter of the cases); the fake ThrowWin32Error and
// ThrowAssertmentFailed return. The by-value sessions are recorded without
// their name's allocator byte (see the header). No fake throws (the EH
// difference in the header).
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x100;     // the thread
constexpr std::size_t kShared = 0x400;   // the shared data (0x2dc bytes)
constexpr std::size_t kEvent = 0x700;    // net_from_event (a CEvent)
constexpr std::size_t kPlayer = 0x740;   // the local player
constexpr std::size_t kSession = 0x780;  // the CNetSession
constexpr std::size_t kLockObject = 0x7c0;
constexpr std::size_t kLobbyClient = 0x7e0;
constexpr std::size_t kLobbyManager = 0x800;
constexpr std::size_t kStrings = 0xa00;  // the string buffers (0x40 each)

std::uint32_t N(std::uintptr_t v) { return scene::Norm(static_cast<std::uint32_t>(v)); }
std::uint32_t Rand() { return scene::Current().rng.Next32(); }

std::uint32_t Hash(const void* p, std::size_t n) {
    std::uint32_t hash = 0x811c9dc5u;
    for (std::size_t i = 0; i < n; ++i) {
        hash = (hash ^ static_cast<const std::uint8_t*>(p)[i]) * 16777619u;
    }
    return hash;
}
std::uint32_t Contents(const String* s) {
    return Hash(s->ptr != nullptr ? s->ptr : "", s->ptr != nullptr ? s->len : 0) ^ s->len;
}

// Simple thiscall fakes: the callee, ECX and the arguments.
template <std::uintptr_t Address>
std::uint32_t __fastcall Fake0(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(Address), N(self)});
    return Rand();
}
template <std::uintptr_t Address>
std::uint32_t __fastcall Fake1(std::uintptr_t self, void*, std::uint32_t a) {
    scene::Log({static_cast<std::uint32_t>(Address), N(self), N(a)});
    return Rand();
}
template <std::uintptr_t Address>
std::uint32_t __fastcall Fake2(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t b) {
    scene::Log({static_cast<std::uint32_t>(Address), N(self), N(a), N(b)});
    return Rand();
}

std::uint32_t __fastcall FakeHasMessages(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kHasMessages), N(self)});
    return scene::Current().rng.Chance(1, 2) ? 0x1234500u | (1 + scene::Current().rng.Below(255)) : 0x1234500u;
}
std::uint32_t __fastcall FakeReceive(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kReceiveSetupMessage), N(self)});
    return scene::Current().rng.Below(10);
}
std::uint32_t __fastcall FakeLeaveSession(std::uintptr_t self, void*, std::uint32_t state, std::uint32_t set) {
    scene::Log({static_cast<std::uint32_t>(kLeaveSession), N(self), state, set});
    if (scene::Current().rng.Chance(1, 2)) {
        scene::Put32(kThis + offsetof(MenuNetThread, local_player), 0);
    }
    return Rand();
}
std::uint32_t __fastcall FakeGetLock(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kGetLock), N(self)});
    return scene::SceneAt(kLockObject);
}
std::uint32_t __fastcall FakeShortcutConstruct(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kShortcutConstruct), N(self)});
    std::memset(reinterpret_cast<void*>(self), 0x31, sizeof(Shortcut));
    return static_cast<std::uint32_t>(self);
}
std::uint32_t __fastcall FakeShortcutCopy(std::uintptr_t self, void*, std::uint32_t from) {
    scene::Log({static_cast<std::uint32_t>(kShortcutCopy), N(self), N(from)});
    std::memcpy(reinterpret_cast<void*>(self), reinterpret_cast<const void*>(static_cast<std::uintptr_t>(from)),
                sizeof(Shortcut));
    return static_cast<std::uint32_t>(self);
}
std::uint32_t __fastcall FakeShortcutAssign(std::uintptr_t self, void*, std::uint32_t from) {
    scene::Log({static_cast<std::uint32_t>(kShortcutAssign), N(self), N(from)});
    std::memcpy(reinterpret_cast<void*>(self), reinterpret_cast<const void*>(static_cast<std::uintptr_t>(from)),
                sizeof(Shortcut));
    return static_cast<std::uint32_t>(self);
}
std::uint32_t __fastcall FakeShortcutDestroy(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kShortcutDestroy), N(self), Hash(reinterpret_cast<void*>(self), 0x40)});
    return Rand();
}
std::uint32_t __fastcall FakeTcpShortcut(std::uintptr_t self, void*, String address) {
    scene::Log({static_cast<std::uint32_t>(kTcpShortcutConstruct), N(self), address.allocator, N(Word(address.ptr)),
                address.len, address.res, Contents(&address)});
    msvc6::String_Tidy(&address, nullptr, 1);  // the constructor owns its by-value argument
    std::memset(reinterpret_cast<void*>(self), 0x5c, sizeof(Shortcut));
    return static_cast<std::uint32_t>(self);
}
std::uint32_t __fastcall FakeOpenConnection(std::uintptr_t self, void*, Shortcut shortcut) {
    scene::Log({static_cast<std::uint32_t>(kOpenConnection), N(self), Hash(&shortcut, sizeof(shortcut))});
    return Rand();
}
void LogSession(RunningSession& session) {
    scene::Log({Hash(session.desc, sizeof(session.desc)), N(Word(session.name.ptr)), session.name.len,
                session.name.res, Contents(&session.name)});
    framework::EraseAndFree(&session.name);  // the callee owns its by-value argument
}
std::uint32_t __fastcall FakeSelectSession(std::uintptr_t self, void*, RunningSession session) {
    scene::Log({static_cast<std::uint32_t>(kSelectSession), N(self), session.name.allocator});
    LogSession(session);
    return Rand();
}
std::uint32_t __fastcall FakeOpenSession(std::uintptr_t self, void*, RunningSession session, const String* player,
                                         const String* password, std::uint32_t lobby) {
    scene::Log({static_cast<std::uint32_t>(kOpenSession), N(self), N(Word(player)), Contents(player),
                N(Word(password)), Contents(password), lobby});
    LogSession(session);
    return Rand();
}
std::uint32_t __fastcall FakeCreateSession(std::uintptr_t self, void*, const String* player, const String* game,
                                           const String* password) {
    scene::Log({static_cast<std::uint32_t>(kCreateSession), N(self), Contents(player), Contents(game),
                Contents(password)});
    return Rand();
}
std::uint32_t __fastcall FakeIsLoggedIn(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kIsLoggedIn), N(self)});
    return scene::Current().rng.Chance(1, 2) ? 0xabcd00u : 0xabcd01u;
}
std::uint32_t __fastcall FakeHumans(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kHumanPlayerCount), self});
    return scene::Current().rng.Below(9);
}
std::uint32_t __fastcall FakeAssert(const char* text, const char* file, std::uint32_t line) {
    scene::Log({static_cast<std::uint32_t>(kThrowAssertmentFailed), Word(text), Word(file), line});
    return 0;
}
std::uint32_t __fastcall FakeThrowWin32Error(const char* expression, const char* file, std::uint32_t line,
                                             std::uint32_t error, const String* location) {
    scene::Log({static_cast<std::uint32_t>(kThrowWin32Error), Word(expression), Word(file), line, error,
                location->allocator, N(Word(location->ptr)), location->len, location->res, Contents(location)});
    return 0;
}
int __stdcall FakePulseEvent(void* handle) {
    scene::Log({0x6550d4u, N(Word(handle))});
    return scene::Current().rng.Chance(1, 4) ? 0 : 1;
}
std::uint32_t __stdcall FakeGetLastError() {
    scene::Log({0x6550e8u});
    return scene::Current().rng.Below(200);
}

template <std::uintptr_t Address>
const void* F0() { return reinterpret_cast<const void*>(&Fake0<Address>); }
template <std::uintptr_t Address>
const void* F1() { return reinterpret_cast<const void*>(&Fake1<Address>); }
template <std::uintptr_t Address>
const void* F2() { return reinterpret_cast<const void*>(&Fake2<Address>); }
const void* P(const void* f) { return f; }

struct Fakes {
    test::ScopedJump j01{kBagWaitFor, F2<kBagWaitFor>()};
    test::ScopedJump j02{kHasMessages, P(reinterpret_cast<const void*>(&FakeHasMessages))};
    test::ScopedJump j03{kReceiveSetupMessage, P(reinterpret_cast<const void*>(&FakeReceive))};
    test::ScopedJump j04{kGetLock, P(reinterpret_cast<const void*>(&FakeGetLock))};
    test::ScopedJump j05{kLockConstruct, F1<kLockConstruct>()};
    test::ScopedJump j06{kLockDestroy, F0<kLockDestroy>()};
    test::ScopedJump j07{kLeaveSession, P(reinterpret_cast<const void*>(&FakeLeaveSession))};
    test::ScopedJump j08{kSetNetError, F1<kSetNetError>()};
    test::ScopedJump j09{kShortcutConstruct, P(reinterpret_cast<const void*>(&FakeShortcutConstruct))};
    test::ScopedJump j10{kShortcutCopy, P(reinterpret_cast<const void*>(&FakeShortcutCopy))};
    test::ScopedJump j11{kShortcutAssign, P(reinterpret_cast<const void*>(&FakeShortcutAssign))};
    test::ScopedJump j12{kShortcutDestroy, P(reinterpret_cast<const void*>(&FakeShortcutDestroy))};
    test::ScopedJump j13{kTcpShortcutConstruct, P(reinterpret_cast<const void*>(&FakeTcpShortcut))};
    test::ScopedJump j14{kRefreshShortcuts, F0<kRefreshShortcuts>()};
    test::ScopedJump j15{kOpenConnection, P(reinterpret_cast<const void*>(&FakeOpenConnection))};
    test::ScopedJump j16{kSelectSession, P(reinterpret_cast<const void*>(&FakeSelectSession))};
    test::ScopedJump j17{kOpenSession, P(reinterpret_cast<const void*>(&FakeOpenSession))};
    test::ScopedJump j18{kCreateSession, P(reinterpret_cast<const void*>(&FakeCreateSession))};
    test::ScopedJump j19{kLeaveSessionState, F0<kLeaveSessionState>()};
    test::ScopedJump j20{kResetSessions, F1<kResetSessions>()};
    test::ScopedJump j21{kRefreshSessionLists, F0<kRefreshSessionLists>()};
    test::ScopedJump j22{kPollSession, F0<kPollSession>()};
    test::ScopedJump j23{kSendTypedKeys, F0<kSendTypedKeys>()};
    test::ScopedJump j24{kIsLoggedIn, P(reinterpret_cast<const void*>(&FakeIsLoggedIn))};
    test::ScopedJump j25{kLobbyManagerUpdate, F1<kLobbyManagerUpdate>()};
    test::ScopedJump j26{kHumanPlayerCount, P(reinterpret_cast<const void*>(&FakeHumans))};
    test::ScopedJump j27{kSetMaxPlayers, F1<kSetMaxPlayers>()};
    test::ScopedJump j28{kThrowAssertmentFailed, P(reinterpret_cast<const void*>(&FakeAssert))};
    test::ScopedJump j29{kThrowWin32Error, P(reinterpret_cast<const void*>(&FakeThrowWin32Error))};
    Fakes() {
        const std::uint32_t pulse = Word(reinterpret_cast<const void*>(&FakePulseEvent));
        const std::uint32_t lastError = Word(reinterpret_cast<const void*>(&FakeGetLastError));
        test::PatchBytes(g_importPulseEvent.address(), &pulse, 4);
        test::PatchBytes(g_importGetLastError.address(), &lastError, 4);
    }
    ~Fakes() {
        test::UnpatchBytes(g_importGetLastError.address());
        test::UnpatchBytes(g_importPulseEvent.address());
    }
};

std::int32_t RandomState(test::Rng& rng) {
    return rng.Chance(1, 10) ? rng.Range(-2, 9) : rng.Range(0, 6);
}

void SetupScene(test::Rng& rng) {
    rng.Fill(scene::Current().scene, scene::kSceneBytes);
    auto& thread = *reinterpret_cast<MenuNetThread*>(scene::ScenePtr(kThis));
    thread.shared = scene::SceneAt(kShared);
    thread.session = scene::SceneAt(kSession);
    thread.local_player = rng.Chance(1, 3) ? 0 : scene::SceneAt(kPlayer);
    auto& shared = *reinterpret_cast<MenuSharedData*>(scene::ScenePtr(kShared));
    shared.net_from_event = scene::SceneAt(kEvent);
    shared.net_state = RandomState(rng);
    shared.requested_state = RandomState(rng);
    shared.error_flag = rng.Chance(1, 5) ? static_cast<std::uint8_t>(1 + rng.Below(255)) : 0;
    shared.online = rng.Chance(1, 2) ? static_cast<std::uint8_t>(1 + rng.Below(255)) : 0;
    shared.lobby_client = scene::SceneAt(kLobbyClient);
    shared.lobby_manager = scene::SceneAt(kLobbyManager);
    scene::PutRandomString(rng, kShared + offsetof(MenuSharedData, session_name), kStrings);
    scene::PutRandomString(rng, kShared + offsetof(MenuSharedData, game_name), kStrings + 0x40);
    scene::PutRandomString(rng, kShared + offsetof(MenuSharedData, player_name), kStrings + 0x80);
    scene::PutRandomString(rng, kShared + offsetof(MenuSharedData, password), kStrings + 0xc0);
    if (rng.Chance(1, 4)) {  // a frozen or nearly saturated count byte
        const std::size_t which = kStrings + 0x40 * rng.Below(4);
        *scene::ScenePtr(which) = rng.Chance(1, 2) ? 0xff : 0xfe;
    }
}

int Compare(test::Context& ctx, StepFn ours, int cases) {
    const int before = ctx.failures();
    Fakes fakes;
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        SetupScene(fill);
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](StepFn fn) {
            return scene::Run(initial, options, [&] { return fn(scene::SceneAt(kThis), nullptr); });
        };
        const scene::Result a = run(Original_MenuCNetThread_Step);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "MenuCNetThread_Step", i)) {
            break;
        }
    }
    return ctx.failures() - before;
}

// Wrong: a request below the idle state resets to idle instead of offline.
std::uint32_t __fastcall WrongStep(std::uint32_t self, void* edx) {
    auto& shared = SharedOf(*reinterpret_cast<MenuNetThread*>(static_cast<std::uintptr_t>(self)));
    if (shared.requested_state == 0 && shared.net_state > 1) {
        shared.requested_state = 1;
        const std::uint32_t result = MenuCNetThread_Step(self, edx);
        shared.requested_state = 0;
        return result;
    }
    return MenuCNetThread_Step(self, edx);
}

// Wrong: the error flag re-read before the session lists is ignored.
std::uint32_t __fastcall WrongStep2(std::uint32_t self, void* edx) {
    auto& thread = *reinterpret_cast<MenuNetThread*>(static_cast<std::uintptr_t>(self));
    if (SharedOf(thread).online != 0 && SharedOf(thread).net_state == 5) {
        SharedOf(thread).online = 0;
        const std::uint32_t result = MenuCNetThread_Step(self, edx);
        SharedOf(thread).online = 1;
        return result;
    }
    return MenuCNetThread_Step(self, edx);
}

}  // namespace

S3RE_TEST(MenuCNetThreadStep_MatchesOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &MenuCNetThread_Step, 4000), 0);
}

S3RE_TEST(MenuCNetThreadStep_ComparisonDetectsWrongImplementation) {
    for (StepFn wrong : {&WrongStep, &WrongStep2}) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        S3RE_EXPECT(Compare(probe, wrong, 1500) > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

// Menus::CNetThread::OpenSession (0x004605f0; Dirk\MenuNetThread.cpp,
// r20-part3): thiscall (CRunningSession session by value (0x60 bytes),
// const String* playerName, const String* password, bool lobby) ret 0x6c,
// called by Menus::CNetThread::Step 0x45f82f (EAX not used): joins a
// session. The rows 0x4609a9 and 0x460b2a are continuations after its
// catch blocks.
//
//   A local session list (0x462cf0(10, 5), vtable 0x657384; unused,
//   destroyed at the end: vtable 0x657370, 0x4633d0). DebugLog "NET:
//   OpenSession begin", ".1"; BeginNetOperation(0) 0x468270; ".2". The
//   password +0xe0 = "ein13password" (lobby) or `password`; ".3".
//   Lobby: the session looked up (FindSession 0x5bbed0(&desc, 2) on +0x48
//   with a DPSESSIONDESC2: size 0x50, the session's instance GUID
//   (GetInstance 0x5bb200), the application GUID 0x6970f8, the password):
//   not found: hr = 0x887700f0; found and the request not superseded
//   (0x4682d0): flags & 0x20 -> 0x8877014a; current players == max ->
//   0x8877003c. ".4".
//   hr >= 0 and not superseded: +0x70 = the session's description, +0xc0
//   its name, +0xd0 = ""; try: CNetSession::OpenGame 0x46ff80(&+0x70, &"",
//   &+0xe0, 0) on +0x48; catch (CDirectPlayException* e): hr = its
//   HRESULT, e deleted. ".5".
//   hr >= 0 and not superseded: try: lobby: the own lobby player's id and
//   name (as in CreateSession, DebugLog "CLAN-Create %i %s"), else the id
//   is the `lobby` argument itself; +0x4c = CreateLocalPlayer 0x470250
//   (playerName, id, &name); the list +0x54 gets its link; +0xf4 = 5.
//   catch (CDirectPlayException* e): hr = its HRESULT, e deleted. ".6".
//   hr >= 0: under the shared lock: net state 4; the session list resized
//   to 0 (0x463510), length 0; the player vector (+0x50) emptied; +0x74 =
//   +0x4c; last error = hr; status text 0x90012; online (shared +0x15c):
//   CLobbyManager::ChangeState 0x4520e0(5, &shared +0x168, &"") on +0x164;
//   ".7". hr < 0: LeaveSession 0x461c00(1, 1), SetNetError 0x468200(hr),
//   ".8". EndNetOperation(0) 0x4682a0; DebugLog "NET: Leave OpenSession
//   with result %x: %s" (ErrorCodeToString 0x5c0430). The strings, the
//   list and the session argument's name destroyed (the callee owns it).
//
// The local strings' allocator bytes are the top byte of the `lobby`
// argument (the original reads the argument's byte; the caller passes 1).
// Known differences: a temporary's allocator byte comes from a
// never-written frame byte (ours 0; no behaviour); other exceptions than
// CDirectPlayException* don't unwind.

#include "msvc6/allocator_byte.h"
#include "watcom/isv_slist.h"
#include "game/framework/waitable_bag.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "watcom/ptr_vector.h"
#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
namespace s3re::game {
s3re::msvc6::String* __fastcall LobbyPlayer_GetText1c(const lobby::Player* self, void*, s3re::msvc6::String* result);  // 0x613910
}  // namespace s3re::game
namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6
namespace s3re::watcom {
struct IsvSList;
struct SLink;
struct VectorBase;
std::uint32_t __fastcall RunningSessionVector_BareResize(s3re::watcom::VectorBase* self, void*, std::uint32_t n);  // 0x463510
s3re::watcom::SLink* __fastcall WCPtrListBase_NewLink(s3re::watcom::IsvSList* self, void*, void* const* value);  // 0x463b50
}  // namespace s3re::watcom

namespace s3re::game {
std::uint32_t __fastcall CNetSession_OpenGame(net::NetSession* self, void* edx, s3re::game::framework::CRunningSession* session,
                                              const msvc6::String* name, const msvc6::String* password,
                                              std::uint32_t isPrivate);  // game/net/net_session_open.cpp
msvc6::String* __fastcall DirectX_CDirectPlayException_ErrorCodeToString(
    msvc6::String* result, std::int32_t code);  // game/framework/directx_input.cpp
std::uint32_t __stdcall DirectX_ThrowIfDPFailed(std::int32_t hr,
                                                const char* where);  // game/graphics/directx_surface.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

S3RE_CODE_CONSTANT std::uintptr_t kFindSession = S3RE_CODE(0x005bbed0, DirectX_CGameNetSession_FindSession);        // DirectX::CGameNetSession::FindSession(desc*, flags)
constexpr std::uintptr_t kOpenGame = 0x0046ff80;           // CNetSession::OpenGame(session*, name*, password*, flag)
S3RE_CODE_CONSTANT std::uintptr_t kGetOwnPlayer = S3RE_CODE(0x005dd3b0, LobbyClient_CLobbyClient_GetOwnPlayer);       // LobbyClient::CLobbyClient::GetOwnPlayer(result*)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerName = S3RE_CODE(0x00613910, GetMemberString1c);         // GetMemberString1c(result*)
S3RE_CODE_CONSTANT std::uintptr_t kCreateLocalPlayer = S3RE_CODE(0x00470250, CNetSession_CreateLocalPlayer);  // CNetSession::CreateLocalPlayer(name*, id, lobbyName*)
S3RE_CODE_CONSTANT std::uintptr_t kNewLink = S3RE_CODE(0x00463b50, WCPtrListBase_NewLink);            // WCPtrListBase::base_new_link
S3RE_CODE_CONSTANT std::uintptr_t kListInsert = S3RE_CODE(0x0060b430, WCIsvList_Insert);         // WCIsvList::insert
S3RE_CODE_CONSTANT std::uintptr_t kSessionsResize = S3RE_CODE(0x00463510, RunningSessionVector_BareResize);     // WCBareVectorBase<CRunningSession>::resize
constexpr std::uintptr_t kErrorCodeToString = 0x005c0430;  // CDirectPlayException::ErrorCodeToString (fastcall)

constexpr std::uint32_t kFindFlags = 2;
constexpr std::uint32_t kJoinDisabledFlag = 0x20;  // DPSESSION_JOINDISABLED
constexpr std::int32_t kSessionNotFound = static_cast<std::int32_t>(0x887700f0u);  // DPERR_TIMEOUT
constexpr std::int32_t kNoNewPlayers = static_cast<std::int32_t>(0x8877014au);     // DPERR_NONEWPLAYERS
constexpr std::int32_t kSessionFull = static_cast<std::int32_t>(0x8877003cu);  // DPERR_CANTCREATEPLAYER
constexpr std::uint32_t kStatusJoined = 0x90012;  // raw-ok: text id
constexpr std::uint32_t kCountdown = 5;
constexpr std::uint32_t kLobbyStateJoined = 5;
constexpr const char* kDirectPlayExceptionName = ".PAVCDirectPlayException@DirectX@@";

using framework::SessionDescription;
using RunningSession = framework::CRunningSession;

using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
bool Superseded(const menus::CNetThread* thread) {
    return (thread->shared
                ->IsRequestSuperseded() &
            0xff) != 0;
}

void MakeString(String* s, std::uint8_t allocator) {
    *s = String{};
    s->allocator = allocator;
    s->Tidy(0);
}
void Assign(String* target, const msvc6::String* source) {
    target->AssignSubstr(source, 0, static_cast<std::uint32_t>(g_stringNpos.get()));
}
void DestroyString(String* s) {
    s->Erase(0, g_stringNpos.get());
    s->Tidy(1);
}
// A string made from the C string `text` (the inlined string(const char*):
// _Tidy(false), assign(text, strlen)).
void MakeFromText(String* s, std::uint8_t allocator, const char* text) {
    MakeString(s, allocator);
    s->AssignChars(text, static_cast<std::uint32_t>(std::strlen(text)));
}
const char* TextOrEmpty(const String* s) { return s->ptr != nullptr ? s->ptr : g_stringNullBuffer.get(); }

class SharedLock {
public:
    explicit SharedLock(const menus::CNetThread* thread) {
        lock_.Lock(thread->shared->GetLock());
    }
    ~SharedLock() { lock_.Unlock(); }
    SharedLock(const SharedLock&) = delete;
    SharedLock& operator=(const SharedLock&) = delete;

private:
    framework::CLock lock_{};
};

int CatchDirectPlay(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCDirectPlayExceptionPointer, kDirectPlayExceptionName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;  // a CDirectPlayException*
    return msvc6::kCaught;
}
std::int32_t TakeHResult(framework::CException* caught) {
    const auto hr = static_cast<std::int32_t>(caught->GetCode());
    msvc6::DeleteCaughtException(caught);
    return hr;
}

// 0x460730..0x460805: the session looked up in the lobby.
std::int32_t CheckLobbySession(const menus::CNetThread* thread, RunningSession* session) {
    const char* const password = thread->password.ptr;
    SessionDescription desc{};
    desc.size = sizeof(desc);
    desc.application = g_applicationGuid.get();
    desc.password = password != nullptr ? password : g_stringNullBuffer.get();
    desc.instance = *static_cast<const framework::Guid*>(session->GetInstance());
    if (S3RE_CALL(kFindSession, DirectX_CGameNetSession_FindSession)(thread->session, nullptr, &desc, kFindFlags) ==
        0) {
        return kSessionNotFound;
    }
    std::int32_t hr = 0;
    if (!Superseded(thread)) {
        if ((desc.flags & kJoinDisabledFlag) != 0) {
            hr = kNoNewPlayers;
        }
        if (desc.current_players == desc.max_players) {
            hr = kSessionFull;
        }
    }
    return hr;
}

// 0x460945..0x460985: OpenGame (the first try block).
std::int32_t OpenGame(menus::CNetThread* thread, const String* name) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        thread->session->OpenGame(&thread->chosen, name, &thread->password, 0);
        return 0;
    } S3RE_CATCH(CatchDirectPlay(S3RE_THROWN, &caught)) {
        return TakeHResult(caught);
    } S3RE_CATCH_END
}

// 0x46082d..0x46098a: the session taken over and opened.
std::int32_t OpenTheSession(menus::CNetThread* thread, const RunningSession* session, std::uint8_t allocator,
                            const std::uint8_t* passwordTopByte) {
    thread->chosen.desc = session->desc;
    Assign(&thread->chosen.name, &session->name);
    String empty;
    MakeFromText(&empty, allocator, texts::kEmpty.c_str());
    Assign(&thread->game_name, &empty);
    empty.Tidy(1);

    String name;
    MakeString(&name, allocator);
    String text;
    text.FromText(texts::kEmpty.c_str(), passwordTopByte);
    String copy;
    std::uint8_t frameByte = 0;  // the original's is a never-written frame byte
    const msvc6::String* const made = copy.FromSubstr(&text, 0, 0xffffffffu, &frameByte);
    Assign(&name, made);
    copy.Tidy(1);
    text.Tidy(1);
    const std::int32_t hr = OpenGame(thread, &name);
    DestroyString(&name);
    return hr;
}

// 0x4609d8..0x460b06: the local player (the second try block).
void AddLocalPlayerBody(menus::CNetThread* thread, const msvc6::String* playerName, std::uint32_t lobby, String* lobbyName) {
    std::uint32_t id = lobby;
    if ((lobby & 0xff) != 0) {
        msvc6::ObjectBytes<lobby::Player> player{};
        lobby::LobbyClient* const client = thread->shared->lobby_client;
        id = client->GetOwnPlayer(player.get())->GetClan();
        player->Destroy();
        String text{};
        lobby::Player* const owner = thread->shared->lobby_client->GetOwnPlayer(player.get());
        Assign(lobbyName,
               S3RE_CALL(kPlayerName, LobbyPlayer_GetText1c)(owner, nullptr, &text));
        DestroyString(&text);
        player->Destroy();
        GameDebugLog(texts::kNetClanCreate, id, TextOrEmpty(lobbyName));
    }
    thread->local_player = thread->session->CreateLocalPlayer(playerName, id, lobbyName);
    void* value = framework::CLocalPlayer::WaitableOf(thread->local_player);
    framework::AppendLink(thread->waits.get(),
                          S3RE_CALL(kNewLink, watcom::WCPtrListBase_NewLink)(thread->waits.get(), nullptr, &value));
    thread->poll_countdown = kCountdown;
}
std::int32_t AddLocalPlayer(menus::CNetThread* thread, const msvc6::String* playerName, std::uint32_t lobby,
                            String* lobbyName, std::int32_t hr) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        AddLocalPlayerBody(thread, playerName, lobby, lobbyName);
        return hr;
    } S3RE_CATCH(CatchDirectPlay(S3RE_THROWN, &caught)) {
        return TakeHResult(caught);
    } S3RE_CATCH_END
}

// 0x460b49..0x460cc7: the shared state under the lock.
void PublishJoined(menus::CNetThread* thread, std::int32_t hr, std::uint8_t allocator) {
    SharedLock lock(thread);
    MenuSharedData* const shared = thread->shared;
    shared->net_state = static_cast<std::int32_t>(MenuNetState::kJoin);
    S3RE_CALL(kSessionsResize, watcom::RunningSessionVector_BareResize)(shared->sessions->Plain(), nullptr, 0);
    shared->sessions->length = 0;
    watcom::WCPtrSortedVector<framework::CPlayer>* const players = thread->shared->players.get();
    for (std::uint32_t i = 0; i < players->length; ++i) {
        framework::CPlayer* const entry = players->At(i);
        delete entry;
    }
    players->Plain()->Resize(0);
    players->length = 0;
    thread->shared->unk074 = thread->local_player;
    thread->shared->last_error = hr;
    thread->shared->status_text = kStatusJoined;
    if (thread->shared->online != 0) {
        String text;
        MakeString(&text, allocator);
        String chars;
        MakeFromText(&chars, allocator, texts::kEmpty.c_str());
        String copy;
        std::uint8_t allocatorByte = allocator;
        const msvc6::String* const made = copy.FromSubstr(&chars, 0, 0xffffffffu, &allocatorByte);
        Assign(&text, made);
        copy.Tidy(1);
        chars.Tidy(1);
        thread->shared->lobby_manager
            ->ChangeState(kLobbyStateJoined, thread->shared->lobby_group.get(), &text);
        DestroyString(&text);
    }
    GameDebugLog(texts::kNetOpenSessionStep7);
}

}  // namespace

using OpenSessionFn = std::uint32_t(__fastcall*)(menus::CNetThread* self, void* edx, RunningSession session,
                                                 std::uint32_t playerName, const String* password,
                                                 std::uint32_t lobby);
void __fastcall MenuCNetThread_OpenSession(menus::CNetThread* self, void* edx, RunningSession session,
                                                    const msvc6::String* playerName, const String* password,
                                                    std::uint32_t lobby);

S3RE_HOOK(0x004605f0, MenuCNetThread_OpenSession,decltype(&MenuCNetThread_OpenSession), Original_MenuCNetThread_OpenSession,
          MenuCNetThread_OpenSession);

namespace {

// OpenSession but for its by-value argument's destructor: the original's
// local session list is destroyed before the argument is.
void JoinSession(menus::CNetThread* self, RunningSession* session, const msvc6::String* playerName,
                 const String* password, std::uint32_t lobby) {
    const auto allocator = static_cast<std::uint8_t>(lobby >> 24);
    const std::uint8_t passwordTopByte = msvc6::AllocatorByteFrom(password, msvc6::LeftoverByte::High);
    const bool viaLobby = (lobby & 0xff) != 0;

    watcom::WCValSortedVector<framework::CRunningSession> list;  // (never filled)
    String lobbyName;
    MakeString(&lobbyName, allocator);
    std::int32_t hr = 0;
    GameDebugLog(texts::kNetOpenSessionBegin);
    GameDebugLog(texts::kNetOpenSessionStep1);
    self->shared->BeginNetOperation(0);
    GameDebugLog(texts::kNetOpenSessionStep2);
    if (viaLobby) {
        String text;
        MakeFromText(&text, allocator, texts::kNetLobbyGamePassword.c_str());
        Assign(&self->password, &text);
        text.Tidy(1);
    } else {
        Assign(&self->password, password);
    }
    GameDebugLog(texts::kNetOpenSessionStep3);
    if (viaLobby) {
        hr = CheckLobbySession(self, session);
    }
    GameDebugLog(texts::kNetOpenSessionStep4);
    if (hr >= 0 && !Superseded(self)) {
        hr = OpenTheSession(self, session, allocator, &passwordTopByte);
    }
    GameDebugLog(texts::kNetOpenSessionStep5);
    if (hr >= 0 && !Superseded(self)) {
        hr = AddLocalPlayer(self, playerName, lobby, &lobbyName, hr);
    }
    GameDebugLog(texts::kNetOpenSessionStep6);
    if (hr >= 0) {
        PublishJoined(self, hr, allocator);
    } else {
        self->LeaveSession(1, 1);
        self->shared->SetNetError(static_cast<std::uint32_t>(hr));
        GameDebugLog(texts::kNetOpenSessionStep8);
    }
    self->shared->EndNetOperation(0);

    String result{};
    const auto* const text = S3RE_CALL(kErrorCodeToString, DirectX_CDirectPlayException_ErrorCodeToString)(&result, hr);
    GameDebugLog(texts::kNetLeaveOpenSession, hr, TextOrEmpty(text));
    DestroyString(&result);
    DestroyString(&lobbyName);
}

}  // namespace

// Purpose: In the network game menu, joins the chosen multiplayer session
// (checking it first when it comes from the lobby), adds the local player
// and tells the dialogs and the lobby the outcome.
void __fastcall MenuCNetThread_OpenSession(menus::CNetThread* self, void*, RunningSession session,
                                                    const msvc6::String* playerName, const String* password,
                                                    std::uint32_t lobby) {
    JoinSession(self, &session, playerName, password, lobby);
    DestroyString(&session.name);
}

}  // namespace s3re::game

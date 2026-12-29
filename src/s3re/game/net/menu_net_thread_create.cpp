// Menus::CNetThread::CreateSession (0x004611e0; was Menu_sub_4611e0;
// Dirk\MenuNetThread.cpp, r20-part3): thiscall (const String* playerName,
// const String* sessionName, const String* password) ret 0xc, called by
// Menus::CNetThread::Step 0x45f874 (EAX not used). The row 0x461410 is the
// continuation after its catch block.
//
//   DebugLog "NET: CreateSession begin"; BeginNetOperation(0) 0x468270.
//   The thread's session description (+0x70, 0x50 bytes, its name +0xc0) =
//   a fresh one (Init_5bb040 0x5bb040 on a stack temporary; words 1.. are
//   stack leftovers, see below). +0xd0 = sessionName; +0xe0 = the lobby
//   games' password "ein13password" when logged in to the lobby (shared
//   +0x15c), else `password`.
//   try: CNetSession::OpenGame 0x46ff80(0, &+0xd0, &+0xe0, byte +0xf0) on
//   the session (+0x48; its result not used). catch (CDirectPlayException*
//   e): "NET: Caught DPlay-Exception " + e->Describe() built and dropped,
//   hr = e's HRESULT (+0x18), e deleted.
//   hr >= 0: online: the own lobby player (CLobbyClient::GetOwnPlayer
//   0x5dd3b0 on shared +0x160, twice, each copy destroyed 0x5da200): its
//   id (+8, 0x451100) and name (+0x1c, 0x613910); DebugLog "CLAN-Create %i
//   %s". +0x4c = CreateLocalPlayer 0x470250(playerName, id, &name); the
//   list +0x54 gets its link (+0x2c) as in EnterSession; +0xf4 = 5; the
//   session's instance GUID (GetSessionDesc 0x5bbd10, GetInstance
//   0x5bb200) kept.
//   Under the shared lock: net state 5; the session list resize(0)
//   0x463510, length 0; the player vector (+0x50) emptied; +0x74 = +0x4c;
//   last error = hr; status text 0x90014. hr < 0: LeaveSession 0x461c00(1,
//   1), SetNetError 0x468200(hr). Else online with the lobby manager's
//   (+0x164) Size 0x601270 3 or 4: the map name (IsSavegame 0x4373c0 ?
//   "\" + "Saved Game" (0x7a8f38) : MapName 0x436a60), then
//   CLobbyManager::HostGame 0x454780(TeamLayoutKind, &+0xd0, &guid, &map,
//   HumanPlayerCount, ComputerPlayerCount, TeamCount, Option2A ? (ByClan ?
//   2 : 1) : 0, RandomRaceAmazons) (the GameSettings at 0x7a7a18).
//   EndNetOperation(0) 0x4682a0; DebugLog "NET: Leave CreateSession with
//   result %x: %s" (ErrorCodeToString 0x5c0430). The strings destroyed.
//
// The local strings' allocator bytes are the top byte of `sessionName` (the
// original reads the argument's byte). Known differences: the fresh
// description's words 1..19 (copied into +0x74..+0xbf) are the original's
// stack leftovers, ours zeros; OpenGame's flag argument has the flag byte
// in its low byte and register leftovers above (ours zeros); other
// exceptions than CDirectPlayException* don't unwind.

#include "msvc6/allocator_byte.h"
#include "watcom/isv_slist.h"
#include "game/framework/waitable_bag.h"
#include "game/framework/running_session.h"
#include "game/framework/netsession_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "watcom/ptr_vector.h"
#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/lobby_manager_layout.h"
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
msvc6::String* __fastcall DirectX_CDirectPlayException_ErrorCodeToString(
    msvc6::String* result, std::int32_t code);  // game/framework/directx_input.cpp
std::uint32_t __stdcall DirectX_ThrowIfDPFailed(std::int32_t hr,
                                                const char* where);  // game/graphics/directx_surface.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

S3RE_CODE_CONSTANT std::uintptr_t kGetOwnPlayer = S3RE_CODE(0x005dd3b0, LobbyClient_CLobbyClient_GetOwnPlayer);       // LobbyClient::CLobbyClient::GetOwnPlayer(result*)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerName = S3RE_CODE(0x00613910, GetMemberString1c);         // GetMemberString1c(result*)
S3RE_CODE_CONSTANT std::uintptr_t kCreateLocalPlayer = S3RE_CODE(0x00470250, CNetSession_CreateLocalPlayer);  // CNetSession::CreateLocalPlayer(name*, id, lobbyName*)
S3RE_CODE_CONSTANT std::uintptr_t kNewLink = S3RE_CODE(0x00463b50, WCPtrListBase_NewLink);            // WCPtrListBase::base_new_link
S3RE_CODE_CONSTANT std::uintptr_t kListInsert = S3RE_CODE(0x0060b430, WCIsvList_Insert);         // WCIsvList::insert
S3RE_CODE_CONSTANT std::uintptr_t kGetInstance = S3RE_CODE(0x005bb200, DirectX_CRunningSession_GetInstance);        // DirectX::CRunningSession::GetInstance
S3RE_CODE_CONSTANT std::uintptr_t kSessionsResize = S3RE_CODE(0x00463510, RunningSessionVector_BareResize);     // WCBareVectorBase<CRunningSession>::resize
S3RE_CODE_CONSTANT std::uintptr_t kIsSavegame = S3RE_CODE(0x004373c0, GameSettings_IsSavegame);         // GameSettings::IsSavegame
S3RE_CODE_CONSTANT std::uintptr_t kOption2A = S3RE_CODE(0x00435aa0, GameSettings_Option2A);           // GameSettings::Option2A
S3RE_CODE_CONSTANT std::uintptr_t kByClan = S3RE_CODE(0x00435ab0, GameSettings_ByClan);             // GameSettings::ByClan
S3RE_CODE_CONSTANT std::uintptr_t kRandomRaceAmazons = S3RE_CODE(0x00437450, GameSettings_RandomRaceAmazons);  // GameSettings::RandomRaceAmazons
S3RE_CODE_CONSTANT std::uintptr_t kTeamCount = S3RE_CODE(0x00435660, GameSettings_TeamCount);          // GameSettings::TeamCount
S3RE_CODE_CONSTANT std::uintptr_t kComputerCount = S3RE_CODE(0x00435ca0, GameSettings_ComputerPlayerCount);      // GameSettings::ComputerPlayerCount
S3RE_CODE_CONSTANT std::uintptr_t kHumanCount = S3RE_CODE(0x00435ac0, GameSettings_HumanPlayerCount);         // GameSettings::HumanPlayerCount
S3RE_CODE_CONSTANT std::uintptr_t kTeamLayoutKind = S3RE_CODE(0x00436b90, GameSettings_TeamLayoutKind);     // GameSettings::TeamLayoutKind
constexpr std::uintptr_t kErrorCodeToString = 0x005c0430;  // CDirectPlayException::ErrorCodeToString (fastcall)

constexpr std::uint32_t kStatusCreating = 0x90014;  // raw-ok: text id
constexpr std::uint32_t kCountdown = 5;
constexpr std::uint32_t kHostedLobbyState1 = 3;  // the lobby manager's states that host the game
constexpr std::uint32_t kHostedLobbyState2 = 4;
constexpr const char* kDirectPlayExceptionName = ".PAVCDirectPlayException@DirectX@@";

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
// A flag the settings return in AL.
bool IsSet(std::uint32_t flag) { return (flag & 0xff) != 0; }
// string() with the given allocator byte (_Tidy(false)).
void MakeString(String* s, std::uint8_t allocator) {
    *s = String{};
    s->allocator = allocator;
    s->Tidy(0);
}
void Assign(String* target, const msvc6::String* source) {
    target->AssignSubstr(source, 0, static_cast<std::uint32_t>(g_stringNpos.get()));
}
// erase(0, npos), _Tidy(true): the destructor as inlined.
void DestroyString(String* s) {
    s->Erase(0, g_stringNpos.get());
    s->Tidy(1);
}
// erase(0, npos) and the reference released (the other inlined form).
void ReleaseString(String* s) {
    s->Erase(0, g_stringNpos.get());
    if (s->ptr != nullptr) {
        std::uint8_t* const count = &s->ReferenceCount();
        if (*count == 0 || *count == 0xff) {
            msvc6::GameOperatorDelete(count);
        } else {
            --*count;
        }
    }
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

// 0x46138c: the catch block's message (built, never logged).
void DropDescription(framework::CException* caught) {
    String described{};
    String message{};
    const msvc6::String* const text = caught->Describe(&described);
    msvc6::Join(&message, texts::kNetCaughtDPlayException.c_str(),
                text);
    DestroyString(&message);
    DestroyString(&described);
}

// 0x46136a..0x461387: OpenGame (the try block); hr from the catch.
std::int32_t OpenGame(const menus::CNetThread* thread) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        thread->session
            ->OpenGame(0, &thread->game_name, &thread->password, thread->in_session);
        return 0;
    } S3RE_CATCH(CatchDirectPlay(S3RE_THROWN, &caught)) {
        DropDescription(caught);
        const auto hr = static_cast<std::int32_t>(caught->GetCode());
        msvc6::DeleteCaughtException(caught);
        return hr;
    } S3RE_CATCH_END
}

// 0x461433..0x4614e4: the own lobby player's id and name, logged.
std::uint32_t OwnLobbyPlayer(MenuSharedData* shared, String* name) {
    msvc6::ObjectBytes<lobby::Player> player{};
    const std::uint32_t id =
        shared->lobby_client->GetOwnPlayer(player.get())->GetClan();
    player->Destroy();
    String text{};
    lobby::Player* const owner = shared->lobby_client->GetOwnPlayer(player.get());
    Assign(name, S3RE_CALL(kPlayerName, LobbyPlayer_GetText1c)(owner, nullptr, &text));
    DestroyString(&text);
    player->Destroy();
    GameDebugLog(texts::kNetClanCreate, id, TextOrEmpty(name));
    return id;
}

// 0x4614ec..0x4615a3: the local player, its list link, the instance GUID.
void AddLocalPlayer(menus::CNetThread* thread, const msvc6::String* playerName, std::uint32_t id, String* lobbyName,
                    framework::Guid* guid) {
    thread->local_player = thread->session->CreateLocalPlayer(playerName, id, lobbyName);
    void* value = framework::CLocalPlayer::WaitableOf(thread->local_player);
    framework::AppendLink(thread->waits.get(),
                          S3RE_CALL(kNewLink, watcom::WCPtrListBase_NewLink)(thread->waits.get(), nullptr, &value));
    thread->poll_countdown = kCountdown;
    framework::CRunningSession desc{};
    framework::CRunningSession* const out = thread->session->GetSessionDesc(&desc);
    std::memcpy(guid, out->GetInstance(), 16);
    DestroyString(&desc.name);
}

// 0x46167a..0x4617fd: the lobby game's map name.
void LobbyMapName(String* map, std::uint8_t allocator) {
    if (!IsSet(g_gameSettings->IsSavegame())) {
        String name{};
        Assign(map, g_gameSettings.get().MapName(&name));
        DestroyString(&name);
        return;
    }
    String prefix;
    MakeString(&prefix, allocator);
    String chars;
    MakeString(&chars, allocator);
    const char* const backslash = texts::kBackslash.c_str();
    chars.AssignChars(backslash, static_cast<std::uint32_t>(std::strlen(backslash)));
    String copy;
    std::uint8_t allocatorByte = allocator;
    const msvc6::String* const made = copy.FromSubstr(&chars, 0, 0xffffffffu, &allocatorByte);
    Assign(&prefix, made);
    copy.Tidy(1);
    chars.Tidy(1);
    String sum{};
    const msvc6::String* const joined = msvc6::Join(&sum, &prefix, &g_savedGameName.get());
    Assign(map, joined);
    DestroyString(&sum);
    ReleaseString(&prefix);
}

// 0x461659..0x461872: the lobby game announced (online host).
void HostLobbyGame(menus::CNetThread* thread, String* map, const framework::Guid* guid,
                   std::uint8_t allocator) {
    if (thread->shared->lobby_manager->GetState() != kHostedLobbyState1 &&
        thread->shared->lobby_manager->GetState() != kHostedLobbyState2) {
        return;
    }
    LobbyMapName(map, allocator);
    std::uint32_t mode = 0;
    if (IsSet(g_gameSettings->Option2A())) {
        mode = IsSet(g_gameSettings->ByClan()) ? 2 : 1;
    }
    const std::uint32_t amazons = g_gameSettings->RandomRaceAmazons();
    const std::uint32_t teams = g_gameSettings->TeamCount();
    const std::uint32_t computers = g_gameSettings->ComputerPlayerCount();
    const std::uint32_t humans = g_gameSettings->HumanPlayerCount();
    const std::uint32_t layout = g_gameSettings->TeamLayoutKind();
    thread->shared->lobby_manager->HostGame(layout, &thread->game_name, guid, map, humans, computers, teams, mode,
                                            amazons);
}

// 0x4615a8..0x461877: the shared state under the lock.
void PublishCreated(menus::CNetThread* thread, std::int32_t hr, String* map, const framework::Guid* guid,
                    std::uint8_t allocator) {
    SharedLock lock(thread);
    MenuSharedData* const shared = thread->shared;
    shared->net_state = static_cast<std::int32_t>(MenuNetState::kCreate);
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
    thread->shared->status_text = kStatusCreating;
    if (hr < 0) {
        thread->LeaveSession(1, 1);
        thread->shared->SetNetError(static_cast<std::uint32_t>(hr));
    } else if (thread->shared->online != 0) {
        HostLobbyGame(thread, map, guid, allocator);
    }
}

}  // namespace

using CreateSessionFn = std::uint32_t(__fastcall*)(menus::CNetThread* self, void* edx, std::uint32_t playerName,
                                                   const String* sessionName, const String* password);
void __fastcall MenuCNetThread_CreateSession(menus::CNetThread* self, void* edx, const msvc6::String* playerName,
                                                      const String* sessionName, const String* password);

S3RE_HOOK(0x004611e0, MenuCNetThread_CreateSession,decltype(&MenuCNetThread_CreateSession), Original_MenuCNetThread_CreateSession,
          MenuCNetThread_CreateSession);

// Purpose: In the network game menu, creates (hosts) a new multiplayer
// session with the given name and password, adds the local player to it
// and, when playing through the lobby, announces the game there.
void __fastcall MenuCNetThread_CreateSession(menus::CNetThread* self, void*, const msvc6::String* playerName,
                                                      const String* sessionName, const String* password) {
    const auto allocator = msvc6::AllocatorByteFrom(sessionName, msvc6::LeftoverByte::High);
    String map;
    MakeString(&map, allocator);
    String lobbyName;
    MakeString(&lobbyName, allocator);
    std::uint32_t lobbyId = 0;
    GameDebugLog(texts::kNetCreateSessionBegin);
    self->shared->BeginNetOperation(0);

    framework::CRunningSession fresh{};
    fresh.ConstructEmpty();
    self->chosen.desc = fresh.desc;
    Assign(&self->chosen.name, &fresh.name);
    DestroyString(&fresh.name);
    Assign(&self->game_name, sessionName);
    if (self->shared->online != 0) {
        String text;
        MakeString(&text, allocator);
        const char* const lobbyPassword = texts::kNetLobbyGamePassword.c_str();
        text.AssignChars(lobbyPassword, static_cast<std::uint32_t>(std::strlen(lobbyPassword)));
        Assign(&self->password, &text);
        text.Tidy(1);
    } else {
        Assign(&self->password, password);
    }
    const std::int32_t hr = OpenGame(self);

    framework::Guid guid = {};
    if (hr >= 0) {
        if (self->shared->online != 0) {
            lobbyId = OwnLobbyPlayer(self->shared, &lobbyName);
        }
        AddLocalPlayer(self, playerName, lobbyId, &lobbyName, &guid);
    }
    PublishCreated(self, hr, &map, &guid, allocator);
    self->shared->EndNetOperation(0);

    String result{};
    const auto* const text = S3RE_CALL(kErrorCodeToString, DirectX_CDirectPlayException_ErrorCodeToString)(&result, static_cast<std::int32_t>(hr));
    GameDebugLog(texts::kNetLeaveCreateSession, hr, TextOrEmpty(text));
    DestroyString(&result);
    DestroyString(&lobbyName);
    ReleaseString(&map);
}

}  // namespace s3re::game

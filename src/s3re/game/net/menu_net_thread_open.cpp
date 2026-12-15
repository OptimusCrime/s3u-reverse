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

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall CNetSession_OpenGame(std::uint32_t self, void* edx, std::uint32_t session,
                                              const msvc6::String* name, const msvc6::String* password,
                                              std::uint32_t isPrivate);  // game/net/net_session_open.cpp
msvc6::String* __fastcall DirectX_CDirectPlayException_ErrorCodeToString(
    msvc6::String* result, std::int32_t code);  // game/framework/directx_input.cpp
std::uint32_t __stdcall DirectX_ThrowIfDPFailed(std::int32_t hr,
                                                const char* where);  // game/graphics/directx_surface.cpp
std::uint32_t __fastcall CMenuSharedData_IsRequestSuperseded(const ::s3re::game::MenuSharedData* self,
                                                             void*);  // game/net/menu_shared_data.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

S3RE_CODE_CONSTANT std::uintptr_t kSessionListCtor = S3RE_CODE(0x00462cf0, VectorConstructor_462cf0);    // WCVectorBase<CRunningSession>(n, grow)
S3RE_CODE_CONSTANT std::uintptr_t kSessionListDestroy = S3RE_CODE(0x004633d0, ElementVectorDestructor_4633d0);  // its destructor
S3RE_CODE_CONSTANT std::uintptr_t kBeginNetOperation = S3RE_CODE(0x00468270, CMenuSharedData_BeginNetOperation);  // CMenuSharedData::BeginNetOperation
S3RE_CODE_CONSTANT std::uintptr_t kEndNetOperation = S3RE_CODE(0x004682a0, CMenuSharedData_EndNetOperation);    // CMenuSharedData::EndNetOperation
constexpr std::uintptr_t kIsSuperseded = 0x004682d0;       // CMenuSharedData::IsRequestSuperseded
S3RE_CODE_CONSTANT std::uintptr_t kGetInstance = S3RE_CODE(0x005bb200, DirectX_CRunningSession_GetInstance);        // DirectX::CRunningSession::GetInstance
S3RE_CODE_CONSTANT std::uintptr_t kFindSession = S3RE_CODE(0x005bbed0, DirectX_CGameNetSession_FindSession);        // DirectX::CGameNetSession::FindSession(desc*, flags)
constexpr std::uintptr_t kOpenGame = 0x0046ff80;           // CNetSession::OpenGame(session*, name*, password*, flag)
S3RE_CODE_CONSTANT std::uintptr_t kHResultOf = S3RE_CODE(0x00613900, GetMemberDword18);          // GetMemberDword18
S3RE_CODE_CONSTANT std::uintptr_t kGetOwnPlayer = S3RE_CODE(0x005dd3b0, LobbyClient_CLobbyClient_GetOwnPlayer);       // LobbyClient::CLobbyClient::GetOwnPlayer(result*)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerId = S3RE_CODE(0x00451100, Folded_GetMember8);           // Folded_GetMember8
S3RE_CODE_CONSTANT std::uintptr_t kPlayerName = S3RE_CODE(0x00613910, GetMemberString1c);         // GetMemberString1c(result*)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerDestroy = S3RE_CODE(0x005da200, LobbyClient_CPlayer_Destroy);      // LobbyClient::CPlayer::~CPlayer
S3RE_CODE_CONSTANT std::uintptr_t kCreateLocalPlayer = S3RE_CODE(0x00470250, CNetSession_CreateLocalPlayer);  // CNetSession::CreateLocalPlayer(name*, id, lobbyName*)
S3RE_CODE_CONSTANT std::uintptr_t kNewLink = S3RE_CODE(0x00463b50, WCPtrListBase_NewLink);            // WCPtrListBase::base_new_link
S3RE_CODE_CONSTANT std::uintptr_t kListInsert = S3RE_CODE(0x0060b430, WCIsvList_Insert);         // WCIsvList::insert
S3RE_CODE_CONSTANT std::uintptr_t kEmptyHook = S3RE_CODE(0x0059f200, NoOp);          // NoOp
S3RE_CODE_CONSTANT std::uintptr_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);            // CMenuSharedData::GetLock
S3RE_CODE_CONSTANT std::uintptr_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);      // Win32::CLock::CLock
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);        // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uintptr_t kSessionsResize = S3RE_CODE(0x00463510, RunningSessionVector_BareResize);     // WCBareVectorBase<CRunningSession>::resize
S3RE_CODE_CONSTANT std::uintptr_t kPtrResize = S3RE_CODE(0x00429a00, PtrVector_Resize);          // watcom::PtrVector::resize
S3RE_CODE_CONSTANT std::uintptr_t kLeaveSession = S3RE_CODE(0x00461c00, MenuCNetThread_LeaveSession);       // Menus::CNetThread::LeaveSession(a, b)
S3RE_CODE_CONSTANT std::uintptr_t kSetNetError = S3RE_CODE(0x00468200, CMenuSharedData_SetNetError);        // CMenuSharedData::SetNetError(hr)
S3RE_CODE_CONSTANT std::uintptr_t kChangeState = S3RE_CODE(0x004520e0, CLobbyManager_ChangeState);        // Menus::priv::CLobbyManager::ChangeState(state, group*, text*)
constexpr std::uintptr_t kErrorCodeToString = 0x005c0430;  // CDirectPlayException::ErrorCodeToString (fastcall)
S3RE_CODE_CONSTANT std::uintptr_t kStringTidy = S3RE_CODE(0x00402170, String_Tidy);         // std::string::_Tidy(built)
S3RE_CODE_CONSTANT std::uintptr_t kStringAssignChars = S3RE_CODE(0x004021c0, String_AssignChars);  // std::string::assign(ptr, n)
S3RE_CODE_CONSTANT std::uintptr_t kStringFromText = S3RE_CODE(0x00407a50, String_FromText);     // string(const char*, allocator&)
constexpr std::uintptr_t kStringSubstr = 0x004078a0;       // string(x, pos, n, allocator&)
S3RE_CODE_CONSTANT std::uintptr_t kStringAssign = S3RE_CODE(0x00401d60, String_AssignSubstr);       // std::string::assign(x, pos, n)
S3RE_CODE_CONSTANT std::uintptr_t kStringErase = S3RE_CODE(0x00407b10, String_Erase);        // std::string::erase(pos, n)

constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrow = 5;
constexpr std::uint32_t kFindFlags = 2;
constexpr std::uint32_t kSessionDescBytes = 0x50;
constexpr std::uint32_t kPrivateFlag = 0x20;                                   // DPSESSION_PRIVATE
constexpr std::int32_t kSessionNotFound = static_cast<std::int32_t>(0x887700f0u);
constexpr std::int32_t kSessionPrivate = static_cast<std::int32_t>(0x8877014au);
constexpr std::int32_t kSessionFull = static_cast<std::int32_t>(0x8877003cu);  // DPERR_...: no room
constexpr std::uint32_t kStatusJoined = 0x90012;  // raw-ok: text id
constexpr std::uint32_t kCountdown = 5;
constexpr std::uint32_t kPlayerLinkOffset = 0x2c;
constexpr std::uint32_t kLobbyStateJoined = 5;
constexpr std::uint32_t kSlotDescribe = 1;
constexpr std::size_t kLobbyPlayerBytes = 0x80;  // room for a LobbyClient::CPlayer (0x54 bytes)
constexpr const char* kDirectPlayExceptionName = ".PAVCDirectPlayException@DirectX@@";

#pragma pack(push, 1)
struct MenuNetThreadOpenView {
    std::uint8_t unk000[0x44];
    std::uint32_t shared;        // +0x44 CMenuSharedData
    std::uint32_t session;       // +0x48 CNetSession
    std::uint32_t local_player;  // +0x4c
    std::uint8_t unk050[4];
    std::uint8_t players[0x10];  // +0x54 an intrusive list (+8 its last link)
    std::uint8_t unk064[0x70 - 0x64];
    std::uint8_t desc[0x50];     // +0x70 the session description
    String desc_name;            // +0xc0
    String name;                 // +0xd0
    String password;             // +0xe0
    std::uint8_t unk0f0[4];
    std::uint32_t countdown;     // +0xf4
};
// DirectX::CRunningSession: a DPSESSIONDESC2 and its name.
using RunningSession = RunningSessionArg;
static_assert(sizeof(RunningSession::desc) == kSessionDescBytes);
struct SessionDesc {  // DPSESSIONDESC2
    std::uint32_t size;
    std::uint32_t flags;
    std::uint32_t instance[4];
    std::uint32_t application[4];
    std::uint32_t max_players;      // +0x28
    std::uint32_t current_players;  // +0x2c
    std::uint32_t name;
    std::uint32_t password;         // +0x34
    std::uint32_t reserved[2];
    std::uint32_t user[4];
};
#pragma pack(pop)
static_assert(offsetof(MenuNetThreadOpenView, desc) == 0x70);
static_assert(offsetof(MenuNetThreadOpenView, password) == 0xe0);
static_assert(offsetof(MenuNetThreadOpenView, countdown) == 0xf4);
static_assert(sizeof(RunningSession) == 0x60);
static_assert(offsetof(SessionDesc, max_players) == 0x28);
static_assert(offsetof(SessionDesc, password) == 0x34);
static_assert(sizeof(SessionDesc) == kSessionDescBytes);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using Member4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);
using ErrorTextFn = std::uint32_t(__fastcall*)(std::uint32_t result, std::uint32_t code);

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
std::uint32_t Call0(std::uintptr_t fn, std::uint32_t self) { return reinterpret_cast<Member0>(fn)(self, nullptr); }
std::uint32_t Call1(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(fn)(self, nullptr, a);
}
std::uint32_t Call2(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Member2>(fn)(self, nullptr, a, b);
}
std::uint32_t Call3(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return reinterpret_cast<Member3>(fn)(self, nullptr, a, b, c);
}
MenuSharedData* Shared(const MenuNetThreadOpenView* thread) {
    return reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared));
}
bool Superseded(const MenuNetThreadOpenView* thread) {
    return (S3RE_CALL(kIsSuperseded, CMenuSharedData_IsRequestSuperseded)(
                reinterpret_cast<const MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr) &
            0xff) != 0;
}

void MakeString(String* s, std::uint8_t allocator) {
    *s = String{};
    s->allocator = allocator;
    Call1(kStringTidy, Word(s), 0);
}
void Assign(String* target, const void* source) { Call3(kStringAssign, Word(target), Word(source), 0, g_stringNpos.get()); }
void DestroyString(String* s) {
    Call2(kStringErase, Word(s), 0, g_stringNpos.get());
    Call1(kStringTidy, Word(s), 1);
}
// A string made from the C string `text` (the inlined string(const char*):
// _Tidy(false), assign(text, strlen)).
void MakeFromText(String* s, std::uint8_t allocator, const char* text) {
    MakeString(s, allocator);
    Call2(kStringAssignChars, Word(s), Word(text), static_cast<std::uint32_t>(std::strlen(text)));
}
const char* TextOrEmpty(const String* s) { return s->ptr != nullptr ? s->ptr : g_stringNullBuffer.get(); }

class SharedLock {
public:
    explicit SharedLock(const MenuNetThreadOpenView* thread) {
        Call1(kLockConstruct, Word(&lock_), Call0(kGetLock, thread->shared));
    }
    ~SharedLock() { Call0(kLockDestroy, Word(&lock_)); }
    SharedLock(const SharedLock&) = delete;
    SharedLock& operator=(const SharedLock&) = delete;

private:
    std::uint32_t lock_ = 0;
};

int CatchDirectPlay(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCDirectPlayExceptionPointer, kDirectPlayExceptionName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}
std::int32_t TakeHResult(void* caught) {
    const auto hr = static_cast<std::int32_t>(Call0(kHResultOf, Word(caught)));
    msvc6::DeleteCaughtException(caught);
    return hr;
}

// 0x460730..0x460805: the session looked up in the lobby.
std::int32_t CheckLobbySession(const MenuNetThreadOpenView* thread, RunningSession* session) {
    const char* const password = thread->password.ptr;
    SessionDesc desc{};
    desc.size = kSessionDescBytes;
    std::memcpy(desc.application, &g_applicationGuid, sizeof(desc.application));
    desc.password = password != nullptr ? Word(password) : Word(g_stringNullBuffer.get());
    std::memcpy(desc.instance, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(Call0(kGetInstance, Word(session)))),
                sizeof(desc.instance));
    if ((Call2(kFindSession, thread->session, Word(&desc), kFindFlags) & 0xff) == 0) {
        return kSessionNotFound;
    }
    std::int32_t hr = 0;
    if (!Superseded(thread)) {
        if ((desc.flags & kPrivateFlag) != 0) {
            hr = kSessionPrivate;
        }
        if (desc.current_players == desc.max_players) {
            hr = kSessionFull;
        }
    }
    return hr;
}

// 0x460945..0x460985: OpenGame (the first try block).
std::int32_t OpenGame(MenuNetThreadOpenView* thread, const String* name) {
    void* caught = nullptr;
    __try {
        S3RE_CALL_AS(kOpenGame, CNetSession_OpenGame, Member4)(thread->session, nullptr, Word(thread->desc),
                                                               Word(name), Word(&thread->password), 0);
        return 0;
    } __except (CatchDirectPlay(GetExceptionInformation()->ExceptionRecord, &caught)) {
        return TakeHResult(caught);
    }
}

// 0x46082d..0x46098a: the session taken over and opened.
std::int32_t OpenTheSession(MenuNetThreadOpenView* thread, const RunningSession* session, std::uint8_t allocator,
                            const std::uint8_t* passwordTopByte) {
    std::memcpy(thread->desc, session->desc, sizeof(thread->desc));
    Assign(&thread->desc_name, &session->name);
    String empty;
    MakeFromText(&empty, allocator, texts::kEmpty.c_str());
    Assign(&thread->name, &empty);
    Call1(kStringTidy, Word(&empty), 1);

    String name;
    MakeString(&name, allocator);
    String text;
    Call2(kStringFromText, Word(&text), Word(texts::kEmpty.c_str()), Word(passwordTopByte));
    String copy;
    std::uint8_t frameByte = 0;  // the original's is a never-written frame byte
    const std::uint32_t made = S3RE_CALL_AS(kStringSubstr, msvc6::String_FromSubstr, Member4)(
        Word(&copy), nullptr, Word(&text), 0, 0xffffffffu, Word(&frameByte));
    Assign(&name, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(made)));
    Call1(kStringTidy, Word(&copy), 1);
    Call1(kStringTidy, Word(&text), 1);
    const std::int32_t hr = OpenGame(thread, &name);
    DestroyString(&name);
    return hr;
}

// 0x4609d8..0x460b06: the local player (the second try block).
void AddLocalPlayerBody(MenuNetThreadOpenView* thread, std::uint32_t playerName, std::uint32_t lobby, String* lobbyName) {
    std::uint32_t id = lobby;
    if ((lobby & 0xff) != 0) {
        alignas(4) std::uint8_t player[kLobbyPlayerBytes] = {};
        const std::uint32_t client = Shared(thread)->lobby_client;
        id = Call0(kPlayerId, Call1(kGetOwnPlayer, client, Word(player)));
        Call0(kPlayerDestroy, Word(player));
        String text{};
        const std::uint32_t owner = Call1(kGetOwnPlayer, Shared(thread)->lobby_client, Word(player));
        Assign(lobbyName,
               reinterpret_cast<const void*>(static_cast<std::uintptr_t>(Call1(kPlayerName, owner, Word(&text)))));
        DestroyString(&text);
        Call0(kPlayerDestroy, Word(player));
        GameDebugLog(texts::kNetClanCreate, id, TextOrEmpty(lobbyName));
    }
    thread->local_player = Call3(kCreateLocalPlayer, thread->session, playerName, id, Word(lobbyName));
    std::uint32_t value = thread->local_player != 0 ? thread->local_player + kPlayerLinkOffset : 0;
    const std::uint32_t list = Word(thread->players);
    const std::uint32_t link = Call1(kNewLink, list, Word(&value));
    if (link != 0) {
        Call1(kListInsert, list, link);
        std::memcpy(thread->players + 8, &link, 4);
    } else {
        Call0(kEmptyHook, list);
    }
    thread->countdown = kCountdown;
}
std::int32_t AddLocalPlayer(MenuNetThreadOpenView* thread, std::uint32_t playerName, std::uint32_t lobby,
                            String* lobbyName, std::int32_t hr) {
    void* caught = nullptr;
    __try {
        AddLocalPlayerBody(thread, playerName, lobby, lobbyName);
        return hr;
    } __except (CatchDirectPlay(GetExceptionInformation()->ExceptionRecord, &caught)) {
        return TakeHResult(caught);
    }
}

// 0x460b49..0x460cc7: the shared state under the lock.
void PublishJoined(MenuNetThreadOpenView* thread, std::int32_t hr, std::uint8_t allocator) {
    SharedLock lock(thread);
    MenuSharedData* const shared = Shared(thread);
    shared->net_state = static_cast<std::int32_t>(MenuNetState::kJoin);
    Call1(kSessionsResize, Word(&shared->sessions), 0);
    shared->sessions.length = 0;
    VectorBase* const players = &Shared(thread)->players;
    for (std::uint32_t i = 0; i < players->length; ++i) {
        const std::uint32_t entry = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(players->data))[i];
        if (entry != 0) {
            const std::uint32_t destroy =
                reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(
                    *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(entry))))[0];
            reinterpret_cast<Member1>(destroy)(entry, nullptr, 1);
        }
    }
    Call1(kPtrResize, Word(players), 0);
    players->length = 0;
    Shared(thread)->unk074 = thread->local_player;
    Shared(thread)->last_error = hr;
    Shared(thread)->status_text = kStatusJoined;
    if (Shared(thread)->online != 0) {
        String text;
        MakeString(&text, allocator);
        String chars;
        MakeFromText(&chars, allocator, texts::kEmpty.c_str());
        String copy;
        std::uint8_t allocatorByte = allocator;
        const std::uint32_t made = S3RE_CALL_AS(kStringSubstr, msvc6::String_FromSubstr, Member4)(
            Word(&copy), nullptr, Word(&chars), 0, 0xffffffffu, Word(&allocatorByte));
        Assign(&text, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(made)));
        Call1(kStringTidy, Word(&copy), 1);
        Call1(kStringTidy, Word(&chars), 1);
        Call3(kChangeState, Shared(thread)->lobby_manager, kLobbyStateJoined, Word(Shared(thread)->lobby_group),
              Word(&text));
        DestroyString(&text);
    }
    GameDebugLog(texts::kNetOpenSessionStep7);
}

}  // namespace

using OpenSessionFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, RunningSession session,
                                                 std::uint32_t playerName, const String* password,
                                                 std::uint32_t lobby);
std::uint32_t __fastcall MenuCNetThread_OpenSession(std::uint32_t self, void* edx, RunningSession session,
                                                    std::uint32_t playerName, const String* password,
                                                    std::uint32_t lobby);

S3RE_HOOK(0x004605f0, MenuCNetThread_OpenSession, OpenSessionFn, Original_MenuCNetThread_OpenSession,
          MenuCNetThread_OpenSession);

// Purpose: In the network game menu, joins the chosen multiplayer session
// (checking it first when it comes from the lobby), adds the local player
// and tells the dialogs and the lobby the outcome.
std::uint32_t __fastcall MenuCNetThread_OpenSession(std::uint32_t self, void*, RunningSession session,
                                                    std::uint32_t playerName, const String* password,
                                                    std::uint32_t lobby) {
    auto* const thread = reinterpret_cast<MenuNetThreadOpenView*>(static_cast<std::uintptr_t>(self));
    const auto allocator = static_cast<std::uint8_t>(lobby >> 24);
    const std::uint8_t passwordTopByte = static_cast<std::uint8_t>(Word(password) >> 24);
    const bool viaLobby = (lobby & 0xff) != 0;

    VectorBase list{};
    Call2(kSessionListCtor, Word(&list), kVectorCapacity, kVectorGrow);
    list.vtable = vtables::kWCValSortedVector_CRunningSession;
    String lobbyName;
    MakeString(&lobbyName, allocator);
    std::int32_t hr = 0;
    GameDebugLog(texts::kNetOpenSessionBegin);
    GameDebugLog(texts::kNetOpenSessionStep1);
    Call1(kBeginNetOperation, thread->shared, 0);
    GameDebugLog(texts::kNetOpenSessionStep2);
    if (viaLobby) {
        String text;
        MakeFromText(&text, allocator, texts::kNetLobbyGamePassword.c_str());
        Assign(&thread->password, &text);
        Call1(kStringTidy, Word(&text), 1);
    } else {
        Assign(&thread->password, password);
    }
    GameDebugLog(texts::kNetOpenSessionStep3);
    if (viaLobby) {
        hr = CheckLobbySession(thread, &session);
    }
    GameDebugLog(texts::kNetOpenSessionStep4);
    if (hr >= 0 && !Superseded(thread)) {
        hr = OpenTheSession(thread, &session, allocator, &passwordTopByte);
    }
    GameDebugLog(texts::kNetOpenSessionStep5);
    if (hr >= 0 && !Superseded(thread)) {
        hr = AddLocalPlayer(thread, playerName, lobby, &lobbyName, hr);
    }
    GameDebugLog(texts::kNetOpenSessionStep6);
    if (hr >= 0) {
        PublishJoined(thread, hr, allocator);
    } else {
        Call2(kLeaveSession, self, 1, 1);
        Call1(kSetNetError, thread->shared, static_cast<std::uint32_t>(hr));
        GameDebugLog(texts::kNetOpenSessionStep8);
    }
    Call1(kEndNetOperation, thread->shared, 0);

    String result{};
    const auto* const text = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(
        S3RE_CALL_AS(kErrorCodeToString, DirectX_CDirectPlayException_ErrorCodeToString, ErrorTextFn)(
            Word(&result), static_cast<std::uint32_t>(hr))));
    GameDebugLog(texts::kNetLeaveOpenSession, hr, TextOrEmpty(text));
    DestroyString(&result);
    DestroyString(&lobbyName);
    list.vtable = vtables::kWCVectorBase_CRunningSession;
    Call0(kSessionListDestroy, Word(&list));
    DestroyString(&session.name);
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kShared = 0x2000;       // the CMenuSharedData (0x2dc bytes)
constexpr std::size_t kArgStrings = 0x2600;   // playerName, password (0x10 each)
constexpr std::size_t kPointerBlock = 0x2700;
constexpr std::size_t kObjects = 0x2800;      // objects with the fake vtable (8 bytes each)
constexpr std::size_t kLobbyPlayer = 0x2900;  // the own lobby player (its name at +0x1c)
constexpr std::size_t kLocalPlayer = 0x29a0;
constexpr std::size_t kSessionBytes = 0x2a00;  // the by-value session's bytes
constexpr std::uintptr_t kThrowIfDPFailed = 0x005bb890;  // DirectX::ThrowIfDPFailed(hr, where) stdcall
constexpr std::uintptr_t kDebugLog = 0x00428720;

using ThrowFn = std::uint32_t(__stdcall*)(std::uint32_t hr, const char* where);

struct CaseChoices {
    bool open_throws = false;
    bool create_throws = false;
    std::uint32_t hr = 0;
    std::uint32_t found = 0;
    std::uint32_t flags = 0;
    std::uint32_t max_players = 0;
    std::uint32_t current_players = 0;
    std::uint32_t lobby = 0;
    std::uint32_t salt = 0;
};
CaseChoices g_case;

std::uint32_t Mix(std::uint32_t h, std::uint32_t v) { return (h ^ v) * 0x9e3779b1u + (h >> 13); }
std::uint32_t TextHash(const char* text) {
    std::uint32_t h = 0x811c9dc5u;
    for (; text != nullptr && *text != 0; ++text) {
        h = (h ^ static_cast<std::uint8_t>(*text)) * 0x01000193u;
    }
    return h;
}
std::uint32_t StringHash(std::uint32_t address) {
    const auto* const s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(address));
    return Mix(TextHash(s->ptr), s->len);
}
[[noreturn]] void Throw() {
    S3RE_CALL_AS(kThrowIfDPFailed, DirectX_ThrowIfDPFailed, ThrowFn)(g_case.hr,
                                                                     texts::kNetCaughtDPlayException.c_str());
    std::abort();
}

std::uint32_t __cdecl DebugLogStub(std::uint32_t format, std::uint32_t a, std::uint32_t b) {
    std::uint32_t args[3] = {format, 0, 0};
    if (format == Word(texts::kNetClanCreate.c_str()) || format == Word(texts::kNetLeaveOpenSession.c_str())) {
        args[1] = a;
        args[2] = TextHash(reinterpret_cast<const char*>(static_cast<std::uintptr_t>(b)));
    }
    return kit::Record(static_cast<std::uint32_t>(kDebugLog), 0, args, 3, false);
}
// FindSession(desc, flags): the description hashed (its password pointer
// normalized); the found session's flags and player counts written.
std::uint32_t __fastcall FindStub(std::uint32_t self, void*, std::uint32_t descAddress, std::uint32_t flags) {
    auto* const desc = reinterpret_cast<SessionDesc*>(static_cast<std::uintptr_t>(descAddress));
    const auto* const words = reinterpret_cast<const std::uint32_t*>(desc);
    std::uint32_t h = 0;
    for (int i = 0; i < 20; ++i) {
        h = Mix(h, i == 13 ? TextHash(reinterpret_cast<const char*>(static_cast<std::uintptr_t>(words[i]))) : words[i]);
    }
    const std::uint32_t args[3] = {descAddress, flags, h};
    kit::Record(static_cast<std::uint32_t>(kFindSession), self, args, 3, false);
    desc->flags = g_case.flags;
    desc->max_players = g_case.max_players;
    desc->current_players = g_case.current_players;
    return g_case.found;
}
std::uint32_t __fastcall OpenGameStub(std::uint32_t self, void*, std::uint32_t session, std::uint32_t name,
                                      std::uint32_t password, std::uint32_t flag) {
    const std::uint32_t args[6] = {session, name, password, flag, StringHash(password), StringHash(name)};
    const std::uint32_t h = kit::Record(static_cast<std::uint32_t>(kOpenGame), self, args, 6, false);
    if (g_case.open_throws) {
        Throw();
    }
    return h;
}
std::uint32_t __fastcall OwnPlayerStub(std::uint32_t self, void*, std::uint32_t result) {
    const std::uint32_t args[1] = {result};
    kit::Record(static_cast<std::uint32_t>(kGetOwnPlayer), self, args, 1, false);
    return static_cast<std::uint32_t>(kit::Current().base + kLobbyPlayer);
}
std::uint32_t __fastcall CreateLocalStub(std::uint32_t self, void*, std::uint32_t name, std::uint32_t id,
                                         std::uint32_t lobbyName) {
    const std::uint32_t args[4] = {name, id, lobbyName, StringHash(lobbyName)};
    const std::uint32_t h = kit::Record(static_cast<std::uint32_t>(kCreateLocalPlayer), self, args, 4, false);
    if (g_case.create_throws) {
        Throw();
    }
    return h % 3 == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kLocalPlayer);
}
std::uint32_t __fastcall NewLinkStub(std::uint32_t self, void*, std::uint32_t valueAddress) {
    const std::uint32_t args[2] = {*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(valueAddress)), 0};
    const std::uint32_t h = kit::Record(static_cast<std::uint32_t>(kNewLink), self, args, 1, false);
    return h % 3 == 0 ? 0 : h;
}
std::uint32_t __fastcall ChangeStateStub(std::uint32_t self, void*, std::uint32_t state, std::uint32_t group,
                                         std::uint32_t text) {
    const std::uint32_t args[4] = {state, group, text, StringHash(text)};
    return kit::Record(static_cast<std::uint32_t>(kChangeState), self, args, 4, false);
}
std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t h = Mix(call.callee, g_case.salt);
    for (std::uint32_t i = 0; i < call.count; ++i) {
        h = Mix(h, call.args[i]);
    }
    if (call.callee == kIsSuperseded) {
        return h % 6 == 0 ? (h | 1) : (h & 0xffffff00u);
    }
    return h;
}

void PutEmptyString(std::uint8_t* b, std::size_t offset, std::uint8_t allocator) {
    b[offset] = allocator;
    kit::Put(b, offset + 4, 0);
    kit::Put(b, offset + 8, 0);
    kit::Put(b, offset + 12, 0);
}

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kThis + 0x44, kShared);
    for (std::size_t field : {0xc0u, 0xd0u, 0xe0u}) {
        PutEmptyString(b, kThis + field, static_cast<std::uint8_t>(r.Next32()));
    }
    for (std::size_t i = 0; i < 2; ++i) {
        PutEmptyString(b, kArgStrings + 0x10 * i, static_cast<std::uint8_t>(r.Next32()));
    }
    PutEmptyString(b, kSessionBytes + 0x50, static_cast<std::uint8_t>(r.Next32()));
    PutEmptyString(b, kLobbyPlayer + 0x1c, static_cast<std::uint8_t>(r.Next32()));
    b[kShared + 0x15c] = r.Chance(1, 2) ? static_cast<std::uint8_t>(1 + r.Below(255)) : 0;
    const std::size_t pointers = kShared + 0x50;
    kit::Link(b, pointers + 8, kPointerBlock);
    kit::Put(b, pointers + 0x14, r.Below(9));
    for (std::uint32_t i = 0; i < 8; ++i) {
        if (r.Chance(1, 4)) {
            kit::Put(b, kPointerBlock + 4 * i, 0);
        } else {
            kit::FakeObject(b, kObjects + 8 * i);
            kit::Link(b, kPointerBlock + 4 * i, kObjects + 8 * i);
        }
    }
    g_case.open_throws = r.Chance(1, 5);
    g_case.create_throws = r.Chance(1, 5);
    g_case.hr = 0x88770000u | r.Below(0x10000);
    g_case.found = r.Chance(1, 5) ? (r.Next32() & 0xffffff00u) : (r.Next32() | 1);
    g_case.flags = r.Chance(1, 4) ? 0x20 | r.Next32() : r.Next32() & ~0x20u;
    g_case.max_players = r.Below(8);
    g_case.current_players = r.Chance(1, 4) ? g_case.max_players : r.Below(8);
    g_case.lobby = r.Chance(1, 2) ? 1 : (r.Chance(1, 2) ? 0 : r.Next32());
    g_case.salt = r.Next32();
}

// After a run: heap texts of the thread's strings replaced by their hashes.
void Normalize(std::uintptr_t base) {
    auto* const thread = reinterpret_cast<MenuNetThreadOpenView*>(base + kThis);
    for (String* s : {&thread->desc_name, &thread->name, &thread->password}) {
        if (s->ptr != nullptr) {
            s->ptr = reinterpret_cast<char*>(static_cast<std::uintptr_t>(TextHash(s->ptr) | 1));
        }
    }
}

int CompareAll(test::Context& ctx, OpenSessionFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.ThisOut<kSessionListCtor, 2>()
        .This<kSessionListDestroy, 0>()
        .This<kBeginNetOperation, 1>()
        .This<kEndNetOperation, 1>()
        .This<kIsSuperseded, 0>()
        .This<kPlayerDestroy, 0>()
        .This<kListInsert, 1>()
        .This<kGetLock, 0>()
        .ThisOut<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kSessionsResize, 1>()
        .This<kPtrResize, 1>()
        .This<kLeaveSession, 2>()
        .This<kSetNetError, 1>();
    test::ScopedJump log(kDebugLog, reinterpret_cast<const void*>(&DebugLogStub));
    test::ScopedJump find(kFindSession, reinterpret_cast<const void*>(&FindStub));
    test::ScopedJump open(kOpenGame, reinterpret_cast<const void*>(&OpenGameStub));
    test::ScopedJump own(kGetOwnPlayer, reinterpret_cast<const void*>(&OwnPlayerStub));
    test::ScopedJump create(kCreateLocalPlayer, reinterpret_cast<const void*>(&CreateLocalStub));
    test::ScopedJump link(kNewLink, reinterpret_cast<const void*>(&NewLinkStub));
    test::ScopedJump state(kChangeState, reinterpret_cast<const void*>(&ChangeStateStub));
    auto run = [](OpenSessionFn fn, std::uintptr_t base) {
        RunningSession session;
        std::memcpy(&session, reinterpret_cast<const void*>(base + kSessionBytes), sizeof(session));
        const std::uint32_t eax =
            fn(static_cast<std::uint32_t>(base + kThis), nullptr, session, static_cast<std::uint32_t>(base + kArgStrings),
               reinterpret_cast<const String*>(base + kArgStrings + 0x10), g_case.lobby);
        Normalize(base);
        return eax;
    };
    kit::Compare(
        ctx, "OpenSession", cases, Setup,
        [&](std::uintptr_t base, test::Rng&) { return run(Original_MenuCNetThread_OpenSession, base); },
        [&](std::uintptr_t base, test::Rng&) { return run(ours, base); }, /*eaxMask=*/0, &Effect);
    return ctx.failures() - before;
}

// Wrong: the status text is not set.
std::uint32_t __fastcall WrongStatus(std::uint32_t self, void* edx, RunningSession session, std::uint32_t playerName,
                                     const String* password, std::uint32_t lobby) {
    const auto* const thread = reinterpret_cast<const MenuNetThreadOpenView*>(static_cast<std::uintptr_t>(self));
    const std::uint32_t status = Shared(thread)->status_text;
    const std::uint32_t result = MenuCNetThread_OpenSession(self, edx, session, playerName, password, lobby);
    Shared(thread)->status_text = status;
    return result;
}

}  // namespace

S3RE_TEST(MenuNetThreadOpen_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &MenuCNetThread_OpenSession, 2000), 0);
}

S3RE_TEST(MenuNetThreadOpen_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongStatus, 2000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

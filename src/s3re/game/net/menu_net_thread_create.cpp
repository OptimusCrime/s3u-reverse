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

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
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
std::uint32_t __fastcall CNetSession_OpenGame(net::NetSession* self, void* edx, std::uint32_t session,
                                              const msvc6::String* name, const msvc6::String* password,
                                              std::uint32_t isPrivate);  // game/net/net_session_open.cpp
msvc6::String* __fastcall DirectX_CDirectPlayException_ErrorCodeToString(
    msvc6::String* result, std::int32_t code);  // game/framework/directx_input.cpp
std::uint32_t __stdcall DirectX_ThrowIfDPFailed(std::int32_t hr,
                                                const char* where);  // game/graphics/directx_surface.cpp
}  // namespace s3re::game
namespace s3re::game::ui {
void __fastcall CLobbyManager_HostGame(std::uint8_t* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                       std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                       std::uint32_t a7, std::uint32_t a8,
                                       std::uint32_t a9);  // game/ui/lobby_manager_create_game.cpp
}  // namespace s3re::game::ui

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

S3RE_CODE_CONSTANT std::uintptr_t kBeginNetOperation = S3RE_CODE(0x00468270, CMenuSharedData_BeginNetOperation);  // CMenuSharedData::BeginNetOperation
S3RE_CODE_CONSTANT std::uintptr_t kEndNetOperation = S3RE_CODE(0x004682a0, CMenuSharedData_EndNetOperation);    // CMenuSharedData::EndNetOperation
S3RE_CODE_CONSTANT std::uintptr_t kFreshSessionDesc = S3RE_CODE(0x005bb040, NetSession_Init_5bb040);   // NetSession::Init_5bb040
constexpr std::uintptr_t kOpenGame = 0x0046ff80;           // CNetSession::OpenGame(session, name*, password*, flag)
S3RE_CODE_CONSTANT std::uintptr_t kHResultOf = S3RE_CODE(0x00613900, GetMemberDword18);          // GetMemberDword18
constexpr std::uintptr_t kConcatLeft = 0x00408e50;         // string(const char*, const string&) (fastcall)
S3RE_CODE_CONSTANT std::uintptr_t kGetOwnPlayer = S3RE_CODE(0x005dd3b0, LobbyClient_CLobbyClient_GetOwnPlayer);       // LobbyClient::CLobbyClient::GetOwnPlayer(result*)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerId = S3RE_CODE(0x00451100, Folded_GetMember8);           // Folded_GetMember8
S3RE_CODE_CONSTANT std::uintptr_t kPlayerName = S3RE_CODE(0x00613910, GetMemberString1c);         // GetMemberString1c(result*)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerDestroy = S3RE_CODE(0x005da200, LobbyClient_CPlayer_Destroy);      // LobbyClient::CPlayer::~CPlayer
S3RE_CODE_CONSTANT std::uintptr_t kCreateLocalPlayer = S3RE_CODE(0x00470250, CNetSession_CreateLocalPlayer);  // CNetSession::CreateLocalPlayer(name*, id, lobbyName*)
S3RE_CODE_CONSTANT std::uintptr_t kNewLink = S3RE_CODE(0x00463b50, WCPtrListBase_NewLink);            // WCPtrListBase::base_new_link
S3RE_CODE_CONSTANT std::uintptr_t kListInsert = S3RE_CODE(0x0060b430, WCIsvList_Insert);         // WCIsvList::insert
S3RE_CODE_CONSTANT std::uintptr_t kEmptyHook = S3RE_CODE(0x0059f200, NoOp);          // NoOp
S3RE_CODE_CONSTANT std::uintptr_t kGetSessionDesc = S3RE_CODE(0x005bbd10, DirectX_CGameNetSession_GetSessionDesc);     // DirectX::CGameNetSession::GetSessionDesc(out*)
S3RE_CODE_CONSTANT std::uintptr_t kGetInstance = S3RE_CODE(0x005bb200, DirectX_CRunningSession_GetInstance);        // DirectX::CRunningSession::GetInstance
S3RE_CODE_CONSTANT std::uintptr_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);            // CMenuSharedData::GetLock
S3RE_CODE_CONSTANT std::uintptr_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);      // Win32::CLock::CLock
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);        // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uintptr_t kSessionsResize = S3RE_CODE(0x00463510, RunningSessionVector_BareResize);     // WCBareVectorBase<CRunningSession>::resize
S3RE_CODE_CONSTANT std::uintptr_t kPtrResize = S3RE_CODE(0x00429a00, PtrVector_Resize);          // watcom::PtrVector::resize
S3RE_CODE_CONSTANT std::uintptr_t kLeaveSession = S3RE_CODE(0x00461c00, MenuCNetThread_LeaveSession);       // Menus::CNetThread::LeaveSession(a, b)
S3RE_CODE_CONSTANT std::uintptr_t kSetNetError = S3RE_CODE(0x00468200, CMenuSharedData_SetNetError);        // CMenuSharedData::SetNetError(hr)
S3RE_CODE_CONSTANT std::uintptr_t kMemoryBlockSize = S3RE_CODE(0x00601270, Lobby_MemoryBlock_Size);    // Lobby::CMemoryBlock::Size
S3RE_CODE_CONSTANT std::uintptr_t kIsSavegame = S3RE_CODE(0x004373c0, GameSettings_IsSavegame);         // GameSettings::IsSavegame
S3RE_CODE_CONSTANT std::uintptr_t kMapName = S3RE_CODE(0x00436a60, GameSettings_MapName);            // GameSettings::MapName(result*)
S3RE_CODE_CONSTANT std::uintptr_t kOption2A = S3RE_CODE(0x00435aa0, GameSettings_Option2A);           // GameSettings::Option2A
S3RE_CODE_CONSTANT std::uintptr_t kByClan = S3RE_CODE(0x00435ab0, GameSettings_ByClan);             // GameSettings::ByClan
S3RE_CODE_CONSTANT std::uintptr_t kRandomRaceAmazons = S3RE_CODE(0x00437450, GameSettings_RandomRaceAmazons);  // GameSettings::RandomRaceAmazons
S3RE_CODE_CONSTANT std::uintptr_t kTeamCount = S3RE_CODE(0x00435660, GameSettings_TeamCount);          // GameSettings::TeamCount
S3RE_CODE_CONSTANT std::uintptr_t kComputerCount = S3RE_CODE(0x00435ca0, GameSettings_ComputerPlayerCount);      // GameSettings::ComputerPlayerCount
S3RE_CODE_CONSTANT std::uintptr_t kHumanCount = S3RE_CODE(0x00435ac0, GameSettings_HumanPlayerCount);         // GameSettings::HumanPlayerCount
S3RE_CODE_CONSTANT std::uintptr_t kTeamLayoutKind = S3RE_CODE(0x00436b90, GameSettings_TeamLayoutKind);     // GameSettings::TeamLayoutKind
constexpr std::uintptr_t kHostGame = 0x00454780;           // Menus::priv::CLobbyManager::HostGame (9 arguments)
constexpr std::uintptr_t kErrorCodeToString = 0x005c0430;  // CDirectPlayException::ErrorCodeToString (fastcall)
S3RE_CODE_CONSTANT std::uintptr_t kStringTidy = S3RE_CODE(0x00402170, String_Tidy);         // std::string::_Tidy(built)
S3RE_CODE_CONSTANT std::uintptr_t kStringAssignChars = S3RE_CODE(0x004021c0, String_AssignChars);  // std::string::assign(ptr, n)
constexpr std::uintptr_t kStringSubstr = 0x004078a0;       // string(x, pos, n, allocator&)
S3RE_CODE_CONSTANT std::uintptr_t kStringAssign = S3RE_CODE(0x00401d60, String_AssignSubstr);       // std::string::assign(x, pos, n)
S3RE_CODE_CONSTANT std::uintptr_t kStringErase = S3RE_CODE(0x00407b10, String_Erase);        // std::string::erase(pos, n)
constexpr std::uintptr_t kConcatString = 0x004077f0;       // string(const string&, const string&) (fastcall)

constexpr std::uint32_t kStatusCreating = 0x90014;  // raw-ok: text id
constexpr std::uint32_t kCountdown = 5;
constexpr std::uint32_t kPlayerLinkOffset = 0x2c;
constexpr std::uint32_t kHostedLobbyState1 = 3;  // the lobby manager's states that host the game
constexpr std::uint32_t kHostedLobbyState2 = 4;
constexpr std::uint32_t kSlotDescribe = 1;
constexpr std::uint32_t kSessionDescBytes = 0x50;
constexpr std::size_t kLobbyPlayerBytes = 0x80;  // room for a LobbyClient::CPlayer (0x54 bytes)
constexpr const char* kDirectPlayExceptionName = ".PAVCDirectPlayException@DirectX@@";

#pragma pack(push, 1)
struct MenuNetThreadCreateView {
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
    std::uint8_t flag;           // +0xf0
    std::uint8_t unk0f1[3];
    std::uint32_t countdown;     // +0xf4
};
struct FreshDesc {  // what Init_5bb040 makes: a description and its name
    std::uint8_t desc[kSessionDescBytes];
    String name;
};
#pragma pack(pop)
static_assert(offsetof(MenuNetThreadCreateView, players) == 0x54);
static_assert(offsetof(MenuNetThreadCreateView, desc) == 0x70);
static_assert(offsetof(MenuNetThreadCreateView, desc_name) == 0xc0);
static_assert(offsetof(MenuNetThreadCreateView, name) == 0xd0);
static_assert(offsetof(MenuNetThreadCreateView, password) == 0xe0);
static_assert(offsetof(MenuNetThreadCreateView, countdown) == 0xf4);
static_assert(sizeof(FreshDesc) == 0x60);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using Member4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);
using Member9 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                           std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                           std::uint32_t a7, std::uint32_t a8, std::uint32_t a9);
using FastString = std::uint32_t(__fastcall*)(std::uint32_t result, std::uint32_t left, std::uint32_t right);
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
std::uint32_t Settings0(std::uintptr_t fn) { return Call0(fn, static_cast<std::uint32_t>(g_gameSettings.address())); }
bool SettingsFlag(std::uintptr_t fn) { return (Settings0(fn) & 0xff) != 0; }
MenuSharedData* Shared(const MenuNetThreadCreateView* thread) {
    return reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared));
}

// string() with the given allocator byte (_Tidy(false)).
void MakeString(String* s, std::uint8_t allocator) {
    *s = String{};
    s->allocator = allocator;
    Call1(kStringTidy, Word(s), 0);
}
void Assign(String* target, const void* source) { Call3(kStringAssign, Word(target), Word(source), 0, g_stringNpos.get()); }
// erase(0, npos), _Tidy(true): the destructor as inlined.
void DestroyString(String* s) {
    Call2(kStringErase, Word(s), 0, g_stringNpos.get());
    Call1(kStringTidy, Word(s), 1);
}
// erase(0, npos) and the reference released (the other inlined form).
void ReleaseString(String* s) {
    Call2(kStringErase, Word(s), 0, g_stringNpos.get());
    if (s->ptr != nullptr) {
        std::uint8_t* const count = reinterpret_cast<std::uint8_t*>(s->ptr) - 1;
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
    explicit SharedLock(const MenuNetThreadCreateView* thread) {
        lock_.Lock(reinterpret_cast<void*>(static_cast<std::uintptr_t>(Call0(kGetLock, thread->shared))));
    }
    ~SharedLock() { lock_.Unlock(); }
    SharedLock(const SharedLock&) = delete;
    SharedLock& operator=(const SharedLock&) = delete;

private:
    framework::CLock lock_{};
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

// 0x46138c: the catch block's message (built, never logged).
void DropDescription(void* caught) {
    String described{};
    String message{};
    const std::uint32_t text =
        reinterpret_cast<Member1>(reinterpret_cast<const std::uint32_t*>(
            static_cast<std::uintptr_t>(*static_cast<const std::uint32_t*>(caught)))[kSlotDescribe])(
            Word(caught), nullptr, Word(&described));
    S3RE_CALL_AS(kConcatLeft, msvc6::String_ConcatCharsLeft, FastString)(
        Word(&message), Word(texts::kNetCaughtDPlayException.c_str()), text);
    DestroyString(&message);
    DestroyString(&described);
}

// 0x46136a..0x461387: OpenGame (the try block); hr from the catch.
std::int32_t OpenGame(const MenuNetThreadCreateView* thread) {
    void* caught = nullptr;
    __try {
        S3RE_CALL_AS(kOpenGame, CNetSession_OpenGame, Member4)(thread->session, nullptr, 0, Word(&thread->name),
                                                               Word(&thread->password), thread->flag);
        return 0;
    } __except (CatchDirectPlay(GetExceptionInformation()->ExceptionRecord, &caught)) {
        DropDescription(caught);
        const auto hr = static_cast<std::int32_t>(Call0(kHResultOf, Word(caught)));
        msvc6::DeleteCaughtException(caught);
        return hr;
    }
}

// 0x461433..0x4614e4: the own lobby player's id and name, logged.
std::uint32_t OwnLobbyPlayer(MenuSharedData* shared, String* name) {
    alignas(4) std::uint8_t player[kLobbyPlayerBytes] = {};
    const std::uint32_t id = Call0(kPlayerId, Call1(kGetOwnPlayer, shared->lobby_client, Word(player)));
    Call0(kPlayerDestroy, Word(player));
    String text{};
    const std::uint32_t owner = Call1(kGetOwnPlayer, shared->lobby_client, Word(player));
    Assign(name, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(Call1(kPlayerName, owner, Word(&text)))));
    DestroyString(&text);
    Call0(kPlayerDestroy, Word(player));
    GameDebugLog(texts::kNetClanCreate, id, TextOrEmpty(name));
    return id;
}

// 0x4614ec..0x4615a3: the local player, its list link, the instance GUID.
void AddLocalPlayer(MenuNetThreadCreateView* thread, std::uint32_t playerName, std::uint32_t id, String* lobbyName,
                    std::uint32_t guid[4]) {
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
    FreshDesc desc{};
    const std::uint32_t out = Call1(kGetSessionDesc, thread->session, Word(&desc));
    std::memcpy(guid, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(Call0(kGetInstance, out))), 16);
    DestroyString(&desc.name);
}

// 0x46167a..0x4617fd: the lobby game's map name.
void LobbyMapName(String* map, std::uint8_t allocator) {
    if (!SettingsFlag(kIsSavegame)) {
        String name{};
        Assign(map, reinterpret_cast<const void*>(
                        static_cast<std::uintptr_t>(Call1(kMapName, static_cast<std::uint32_t>(g_gameSettings.address()), Word(&name)))));
        DestroyString(&name);
        return;
    }
    String prefix;
    MakeString(&prefix, allocator);
    String chars;
    MakeString(&chars, allocator);
    const char* const backslash = texts::kBackslash.c_str();
    Call2(kStringAssignChars, Word(&chars), Word(backslash), static_cast<std::uint32_t>(std::strlen(backslash)));
    String copy;
    std::uint8_t allocatorByte = allocator;
    const std::uint32_t made = S3RE_CALL_AS(kStringSubstr, msvc6::String_FromSubstr, Member4)(
        Word(&copy), nullptr, Word(&chars), 0, 0xffffffffu, Word(&allocatorByte));
    Assign(&prefix, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(made)));
    Call1(kStringTidy, Word(&copy), 1);
    Call1(kStringTidy, Word(&chars), 1);
    String sum{};
    const std::uint32_t joined =
        S3RE_CALL_AS(kConcatString, msvc6::String_ConcatString, FastString)(
            Word(&sum), Word(&prefix), static_cast<std::uint32_t>(g_savedGameName.address()));
    Assign(map, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(joined)));
    DestroyString(&sum);
    ReleaseString(&prefix);
}

// 0x461659..0x461872: the lobby game announced (online host).
void HostLobbyGame(MenuNetThreadCreateView* thread, String* map, const std::uint32_t guid[4],
                   std::uint8_t allocator) {
    const std::uint32_t manager = Shared(thread)->lobby_manager;
    if (Call0(kMemoryBlockSize, manager) != kHostedLobbyState1 &&
        Call0(kMemoryBlockSize, Shared(thread)->lobby_manager) != kHostedLobbyState2) {
        return;
    }
    LobbyMapName(map, allocator);
    std::uint32_t mode = 0;
    if (SettingsFlag(kOption2A)) {
        mode = SettingsFlag(kByClan) ? 2 : 1;
    }
    const std::uint32_t amazons = Settings0(kRandomRaceAmazons);
    const std::uint32_t teams = Settings0(kTeamCount);
    const std::uint32_t computers = Settings0(kComputerCount);
    const std::uint32_t humans = Settings0(kHumanCount);
    const std::uint32_t layout = Settings0(kTeamLayoutKind);
    S3RE_CALL_AS(kHostGame, ui::CLobbyManager_HostGame, Member9)(Shared(thread)->lobby_manager, nullptr, layout,
                                                                 Word(&thread->name), Word(guid), Word(map), humans,
                                                                 computers, teams, mode, amazons);
}

// 0x4615a8..0x461877: the shared state under the lock.
void PublishCreated(MenuNetThreadCreateView* thread, std::int32_t hr, String* map, const std::uint32_t guid[4],
                    std::uint8_t allocator) {
    SharedLock lock(thread);
    MenuSharedData* const shared = Shared(thread);
    shared->net_state = static_cast<std::int32_t>(MenuNetState::kCreate);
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
    Shared(thread)->status_text = kStatusCreating;
    if (hr < 0) {
        Call2(kLeaveSession, Word(thread), 1, 1);
        Call1(kSetNetError, thread->shared, static_cast<std::uint32_t>(hr));
    } else if (Shared(thread)->online != 0) {
        HostLobbyGame(thread, map, guid, allocator);
    }
}

}  // namespace

using CreateSessionFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t playerName,
                                                   const String* sessionName, const String* password);
std::uint32_t __fastcall MenuCNetThread_CreateSession(std::uint32_t self, void* edx, std::uint32_t playerName,
                                                      const String* sessionName, const String* password);

S3RE_HOOK(0x004611e0, MenuCNetThread_CreateSession, CreateSessionFn, Original_MenuCNetThread_CreateSession,
          MenuCNetThread_CreateSession);

// Purpose: In the network game menu, creates (hosts) a new multiplayer
// session with the given name and password, adds the local player to it
// and, when playing through the lobby, announces the game there.
std::uint32_t __fastcall MenuCNetThread_CreateSession(std::uint32_t self, void*, std::uint32_t playerName,
                                                      const String* sessionName, const String* password) {
    auto* const thread = reinterpret_cast<MenuNetThreadCreateView*>(static_cast<std::uintptr_t>(self));
    const auto allocator = static_cast<std::uint8_t>(Word(sessionName) >> 24);
    String map;
    MakeString(&map, allocator);
    String lobbyName;
    MakeString(&lobbyName, allocator);
    std::uint32_t lobbyId = 0;
    GameDebugLog(texts::kNetCreateSessionBegin);
    Call1(kBeginNetOperation, thread->shared, 0);

    FreshDesc fresh{};
    Call0(kFreshSessionDesc, Word(&fresh));
    std::memcpy(thread->desc, fresh.desc, sizeof(thread->desc));
    Assign(&thread->desc_name, &fresh.name);
    DestroyString(&fresh.name);
    Assign(&thread->name, sessionName);
    if (Shared(thread)->online != 0) {
        String text;
        MakeString(&text, allocator);
        const char* const lobbyPassword = texts::kNetLobbyGamePassword.c_str();
        Call2(kStringAssignChars, Word(&text), Word(lobbyPassword), static_cast<std::uint32_t>(std::strlen(lobbyPassword)));
        Assign(&thread->password, &text);
        Call1(kStringTidy, Word(&text), 1);
    } else {
        Assign(&thread->password, password);
    }
    const std::int32_t hr = OpenGame(thread);

    std::uint32_t guid[4] = {};
    if (hr >= 0) {
        if (Shared(thread)->online != 0) {
            lobbyId = OwnLobbyPlayer(Shared(thread), &lobbyName);
        }
        AddLocalPlayer(thread, playerName, lobbyId, &lobbyName, guid);
    }
    PublishCreated(thread, hr, &map, guid, allocator);
    Call1(kEndNetOperation, thread->shared, 0);

    String result{};
    const auto* const text = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(
        S3RE_CALL_AS(kErrorCodeToString, DirectX_CDirectPlayException_ErrorCodeToString, ErrorTextFn)(
            Word(&result), static_cast<std::uint32_t>(hr))));
    GameDebugLog(texts::kNetLeaveCreateSession, hr, TextOrEmpty(text));
    DestroyString(&result);
    DestroyString(&lobbyName);
    ReleaseString(&map);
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
constexpr std::size_t kArgStrings = 0x2600;   // playerName, sessionName, password (0x10 each)
constexpr std::size_t kPointerBlock = 0x2700;
constexpr std::size_t kObjects = 0x2800;      // objects with the fake vtable (8 bytes each)
constexpr std::size_t kLobbyPlayer = 0x2900;  // the own lobby player (its name at +0x1c)
constexpr std::size_t kGuid = 0x2980;
constexpr std::size_t kLocalPlayer = 0x29a0;
constexpr std::uintptr_t kThrowIfDPFailed = 0x005bb890;  // DirectX::ThrowIfDPFailed(hr, where) stdcall
constexpr std::uintptr_t kDebugLog = 0x00428720;

using ThrowFn = std::uint32_t(__stdcall*)(std::uint32_t hr, const char* where);

struct CaseChoices {
    bool open_throws = false;
    std::uint32_t hr = 0;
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

std::uint32_t __cdecl DebugLogStub(std::uint32_t format, std::uint32_t a, std::uint32_t b) {
    std::uint32_t args[3] = {format, 0, 0};
    if (format == Word(texts::kNetClanCreate.c_str()) || format == Word(texts::kNetLeaveCreateSession.c_str())) {
        args[1] = a;
        args[2] = TextHash(reinterpret_cast<const char*>(static_cast<std::uintptr_t>(b)));
    }
    return kit::Record(static_cast<std::uint32_t>(kDebugLog), 0, args, 3, false);
}
std::uint32_t __fastcall OpenGameStub(std::uint32_t self, void*, std::uint32_t session, std::uint32_t name,
                                      std::uint32_t password, std::uint32_t flag) {
    const std::uint32_t args[5] = {session, name, password, flag & 0xff, StringHash(password)};
    const std::uint32_t h = kit::Record(static_cast<std::uint32_t>(kOpenGame), self, args, 5, false);
    if (g_case.open_throws) {
        S3RE_CALL_AS(kThrowIfDPFailed, DirectX_ThrowIfDPFailed, ThrowFn)(g_case.hr,
                                                                         texts::kNetCaughtDPlayException.c_str());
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
    return h % 3 == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kLocalPlayer);
}
std::uint32_t __fastcall NewLinkStub(std::uint32_t self, void*, std::uint32_t valueAddress) {
    const std::uint32_t args[2] = {*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(valueAddress)), 0};
    const std::uint32_t h = kit::Record(static_cast<std::uint32_t>(kNewLink), self, args, 1, false);
    return h % 3 == 0 ? 0 : h;
}
// GetSessionDesc(out): a zero description with an empty name.
std::uint32_t __fastcall SessionDescStub(std::uint32_t self, void*, std::uint32_t out) {
    const std::uint32_t args[1] = {out};
    kit::Record(static_cast<std::uint32_t>(kGetSessionDesc), self, args, 1, false);
    std::memset(reinterpret_cast<void*>(static_cast<std::uintptr_t>(out)), 0, sizeof(FreshDesc));
    return out;
}
// MapName(result): an empty string.
std::uint32_t __fastcall MapNameStub(std::uint32_t self, void*, std::uint32_t result) {
    const std::uint32_t args[1] = {result};
    kit::Record(static_cast<std::uint32_t>(kMapName), self, args, 1, false);
    std::memset(reinterpret_cast<void*>(static_cast<std::uintptr_t>(result)), 0, sizeof(String));
    return result;
}
std::uint32_t __fastcall HostGameStub(std::uint32_t self, void*, std::uint32_t layout, std::uint32_t name,
                                      std::uint32_t guid, std::uint32_t map, std::uint32_t humans,
                                      std::uint32_t computers, std::uint32_t teams, std::uint32_t mode,
                                      std::uint32_t amazons) {
    const auto* const g = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(guid));
    const std::uint32_t args[8] = {layout, name, Mix(Mix(Mix(Mix(g[0], g[1]), g[2]), g[3]), amazons),
                                   StringHash(map), humans, computers, teams, mode};
    return kit::Record(static_cast<std::uint32_t>(kHostGame), self, args, 8, false);
}
std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t h = Mix(call.callee, g_case.salt);
    for (std::uint32_t i = 0; i < call.count; ++i) {
        h = Mix(h, call.args[i]);
    }
    switch (call.callee) {
    case kGetInstance:
        return static_cast<std::uint32_t>(kit::Current().base + kGuid);
    case kMemoryBlockSize:
        return 2 + h % 4;
    case kIsSavegame:
    case kOption2A:
    case kByClan:
        return (h >> 3) % 2 == 0 ? (h & 0xffffff00u) : h | 1;
    default:
        return h;
    }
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
    for (std::size_t i = 0; i < 3; ++i) {
        PutEmptyString(b, kArgStrings + 0x10 * i, static_cast<std::uint8_t>(r.Next32()));
    }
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
    g_case.open_throws = r.Chance(1, 4);
    g_case.hr = 0x88770000u | r.Below(0x10000);
    g_case.salt = r.Next32();
}

// After a run: the fresh description's leftovers (+0x74..+0xbf) cleared,
// heap texts of the thread's strings replaced by their hashes.
void Normalize(std::uintptr_t base) {
    auto* const thread = reinterpret_cast<MenuNetThreadCreateView*>(base + kThis);
    std::memset(thread->desc + 4, 0, sizeof(thread->desc) - 4);
    for (String* s : {&thread->desc_name, &thread->name, &thread->password}) {
        if (s->ptr != nullptr) {
            s->ptr = reinterpret_cast<char*>(static_cast<std::uintptr_t>(TextHash(s->ptr) | 1));
        }
    }
}

int CompareAll(test::Context& ctx, CreateSessionFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kBeginNetOperation, 1>()
        .This<kEndNetOperation, 1>()
        .This<kPlayerDestroy, 0>()
        .This<kListInsert, 1>()
        .This<kGetInstance, 0>()
        .This<kGetLock, 0>()
        .ThisOut<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kSessionsResize, 1>()
        .This<kPtrResize, 1>()
        .This<kLeaveSession, 2>()
        .This<kSetNetError, 1>()
        .This<kMemoryBlockSize, 0>()
        .This<kIsSavegame, 0>()
        .This<kOption2A, 0>()
        .This<kByClan, 0>()
        .This<kRandomRaceAmazons, 0>()
        .This<kTeamCount, 0>()
        .This<kComputerCount, 0>()
        .This<kHumanCount, 0>()
        .This<kTeamLayoutKind, 0>();
    test::ScopedJump log(kDebugLog, reinterpret_cast<const void*>(&DebugLogStub));
    test::ScopedJump open(kOpenGame, reinterpret_cast<const void*>(&OpenGameStub));
    test::ScopedJump own(kGetOwnPlayer, reinterpret_cast<const void*>(&OwnPlayerStub));
    test::ScopedJump create(kCreateLocalPlayer, reinterpret_cast<const void*>(&CreateLocalStub));
    test::ScopedJump link(kNewLink, reinterpret_cast<const void*>(&NewLinkStub));
    test::ScopedJump desc(kGetSessionDesc, reinterpret_cast<const void*>(&SessionDescStub));
    test::ScopedJump map(kMapName, reinterpret_cast<const void*>(&MapNameStub));
    test::ScopedJump host(kHostGame, reinterpret_cast<const void*>(&HostGameStub));
    auto run = [](CreateSessionFn fn, std::uintptr_t base) {
        const std::uint32_t eax = fn(static_cast<std::uint32_t>(base + kThis), nullptr,
                                     static_cast<std::uint32_t>(base + kArgStrings),
                                     reinterpret_cast<const String*>(base + kArgStrings + 0x10),
                                     reinterpret_cast<const String*>(base + kArgStrings + 0x20));
        Normalize(base);
        return eax;
    };
    kit::Compare(
        ctx, "CreateSession", cases, Setup,
        [&](std::uintptr_t base, test::Rng&) { return run(Original_MenuCNetThread_CreateSession, base); },
        [&](std::uintptr_t base, test::Rng&) { return run(ours, base); }, /*eaxMask=*/0, &Effect);
    return ctx.failures() - before;
}

// Wrong: the status text is not set.
std::uint32_t __fastcall WrongStatus(std::uint32_t self, void* edx, std::uint32_t playerName,
                                     const String* sessionName, const String* password) {
    const auto* const thread = reinterpret_cast<const MenuNetThreadCreateView*>(static_cast<std::uintptr_t>(self));
    const std::uint32_t status = Shared(thread)->status_text;
    const std::uint32_t result = MenuCNetThread_CreateSession(self, edx, playerName, sessionName, password);
    Shared(thread)->status_text = status;
    return result;
}

}  // namespace

S3RE_TEST(MenuNetThreadCreate_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &MenuCNetThread_CreateSession, 2000), 0);
}

S3RE_TEST(MenuNetThreadCreate_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongStatus, 2000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

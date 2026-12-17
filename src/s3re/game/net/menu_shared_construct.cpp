// CMenuSharedData::CMenuSharedData (0x00466dd0; Dirk\MenuShared.cpp;
// b3-part4). thiscall (lobbyClient, lobbyManager) ret 8, EAX = this
// (layout: game/net/menu_shared_layout.h). CConsoleThread::EnterMenus
// 0x405450 calls it on its new(0x2dc).
//
// - +0x0..+0xc = 0, the request being processed +0x10 = -1, busy +0x14 = 0;
// - the vectors: +0x18 (WCBareVectorBase 0x4683b0(10), length 0, step 5,
//   vtable 0x6574d0), +0x34 (0x462cf0(10, 5), vtable 0x657384), +0x50
//   (0x468330(10, 5), vtable 0x6573bc);
// - +0x6c = 0, +0x70 = 0 (byte), +0x74 = 0, status text +0x78 = 0x90010;
// - the connection shortcut +0x7c (CConnectionShortcut 0x5ba300);
// - the strings +0xbc, then the session description +0xcc (0x5bb040), then
//   the strings +0x12c, +0x13c, +0x14c: each gets as allocator byte the low
//   byte of the lobbyClient argument (the stack slot the compiler reuses for
//   the empty allocator) and _Tidy(false) 0x402170;
// - online / unlinked (+0x15c / +0x15d) = 0, +0x164 = lobbyManager, +0x160
//   = lobbyClient; the lobby group +0x168 (LobbyClient::CGroup 0x5da750);
// - the vectors +0x284 and +0x2a0 (0x428c10(10), length 0, step 5, vtables
//   0x656d04 / 0x655440) and +0x2bc (0x44ce10(10, 5), vtable 0x656d44);
// - the two events: new(0x14) and Win32::CEvent 0x60c510 (null when new
//   fails) into +0x0 / +0x4; null: Win32::ThrowOutOfMemory 0x610960
//   ("lpNetToEvent" line 27 / "lpNetFromEvent" line 31, MenuShared.cpp);
//   then CEvent::Create 0x60c530(0, 0, 0, 0);
// - with a lobby client whose IsConnected 0x5dd3a0 (AL) is set: the lobby
//   manager +0x164 gets CLobbyManager::Start 0x450e60(&player name +0x13c,
//   GameConfig::Dword28 0x4120a0 (g_config, no argument), 0) (ret 0xc; the
//   original pushes the 0 before calling Dword28), online = 1, and the
//   lobby group is reset 0x5dadf0.
// The EH states only unwind on an exception (out of memory); ours has no
// unwinding (known difference, as the other constructors).

#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
namespace s3re::watcom {
struct VectorBase;
s3re::watcom::VectorBase* __fastcall VectorConstructor_44ce10(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);  // 0x44ce10
s3re::watcom::VectorBase* __fastcall VectorConstructor_462cf0(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);  // 0x462cf0
s3re::watcom::VectorBase* __fastcall VectorConstructor_468330(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);  // 0x468330
}  // namespace s3re::watcom

namespace s3re::game {
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using ui::dialog::CallCdecl;
using ui::dialog::CallThis;

S3RE_CODE_CONSTANT std::uintptr_t kShortcutVectorConstruct = S3RE_CODE(0x004683b0, BareVectorConstructor_4683b0);  // WCBareVectorBase<CConnectionShortcut>(n)
S3RE_CODE_CONSTANT std::uintptr_t kSessionVectorConstruct = S3RE_CODE(0x00462cf0, VectorConstructor_462cf0);   // WCBareVectorBase<CRunningSession>(n, step)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerVectorConstruct = S3RE_CODE(0x00468330, VectorConstructor_468330);      // WCBareVectorBase<void*>(n, step)
S3RE_CODE_CONSTANT std::uintptr_t kShortcutConstruct = S3RE_CODE(0x005ba300, DirectX_CConnectionShortcut_ConstructEmpty);        // DirectX::CConnectionShortcut::CConnectionShortcut
S3RE_CODE_CONSTANT std::uintptr_t kStringTidy = S3RE_CODE(0x00402170, String_Tidy);               // std::string::_Tidy(built)
S3RE_CODE_CONSTANT std::uintptr_t kSessionDescConstruct = S3RE_CODE(0x005bb040, DirectX_CRunningSession_ConstructEmpty);     // the session description's constructor
S3RE_CODE_CONSTANT std::uintptr_t kGroupConstruct = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);           // LobbyClient::CGroup::CGroup
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorConstruct = S3RE_CODE(0x00428c10, BareVectorConstructor_428c10);    // WCBareVectorBase<String>(n)
S3RE_CODE_CONSTANT std::uintptr_t kUintVectorConstruct = S3RE_CODE(0x0044ce10, VectorConstructor_44ce10);      // WCBareVectorBase<unsigned int>(n, step)
S3RE_CODE_CONSTANT std::uintptr_t kOperatorNew = S3RE_CODE(0x0061efb9, Crt_OperatorNew);
S3RE_CODE_CONSTANT std::uintptr_t kEventConstruct = S3RE_CODE(0x0060c510, Win32_CEvent_Construct);           // Win32::CEvent::CEvent
S3RE_CODE_CONSTANT std::uintptr_t kEventCreate = S3RE_CODE(0x0060c530, Win32_CEvent_Create);              // Win32::CEvent::Create(security, manual, state, name)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;         // Win32::ThrowOutOfMemory (fastcall text, file; line)
S3RE_CODE_CONSTANT std::uintptr_t kLobbyIsConnected = S3RE_CODE(0x005dd3a0, LobbyClient_CLobbyClient_IsLoggedIn);         // the lobby client's connected test (AL)
S3RE_CODE_CONSTANT std::uintptr_t kConfigPlayerId = S3RE_CODE(0x004120a0, GameConfig_Dword28);           // GameConfig::Dword28 (no argument) on g_config
S3RE_CODE_CONSTANT std::uintptr_t kLobbyManagerLogon = S3RE_CODE(0x00450e60, CLobbyManager_Start);        // CLobbyManager::Start(name, value, offline) ret 0xc
S3RE_CODE_CONSTANT std::uintptr_t kGroupReset = S3RE_CODE(0x005dadf0, LobbyClient_CGroup_Clear);               // LobbyClient::CGroup reset

const std::uint32_t kShortcutVectorVtable = vtables::kConnectionShortcutVector;
const std::uint32_t kSessionVectorVtable = vtables::kWCValSortedVector_CRunningSession;
const std::uint32_t kPlayerVectorVtable = vtables::kWCPtrSortedVector_CPlayer;
const std::uint32_t kStringVector284Vtable = vtables::kWCValSortedVector_String;
const std::uint32_t kStringVector2a0Vtable = vtables::kWCValOrderedVector_String;
const std::uint32_t kUintVectorVtable = vtables::kUIntVector;

constexpr std::uint32_t kInitialCapacity = 10;
constexpr std::uint32_t kGrowStep = 5;
constexpr std::uint32_t kStatusTextNone = 0x90010;  // raw-ok: a text id, not an offset
constexpr std::uint32_t kEventBytes = 0x14;
constexpr std::int32_t kLineNetToEvent = 27;
constexpr std::int32_t kLineNetFromEvent = 31;
constexpr std::int32_t kNoRequestProcessed = -1;

void SetVtable(watcom::VectorBase* v, std::uint32_t vtable) { *reinterpret_cast<std::uint32_t*>(v) = vtable; }

// The one-argument base constructors, then length 0 and the step inline.
void ConstructStepVector(watcom::VectorBase* v, std::uintptr_t construct, std::uint32_t vtable) {
    CallThis(construct, v, kInitialCapacity);
    auto* words = reinterpret_cast<std::uint32_t*>(v);
    words[0x14 / 4] = 0;
    words[0x18 / 4] = kGrowStep;
    SetVtable(v, vtable);
}

void ConstructString(msvc6::String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    s->Tidy(0u);
}

// new(0x14) and the constructor; null when new fails.
framework::CEvent* NewEvent() {
    framework::CEvent* const block = reinterpret_cast<framework::CEvent *>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kEventBytes));
    return block != 0 ? block->Construct() : 0;
}

void CheckAndCreate(framework::CEvent* event, const char* name, std::int32_t line) {
    if (event == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(name, texts::kMenuSharedSourceFile.c_str(), line);
    }
    event->Create(0u, 0u, 0u, 0u);
}

}  // namespace

MenuSharedData* __fastcall CMenuSharedData_Construct(MenuSharedData* self, void* edx, s3re::game::lobby::LobbyClient* lobbyClient,
                                                     s3re::game::CLobbyManager* lobbyManager);
using MenuSharedConstructFn = decltype(&CMenuSharedData_Construct);

S3RE_HOOK(0x00466dd0, CMenuSharedData_Construct, MenuSharedConstructFn, Original_CMenuSharedData_Construct,
          CMenuSharedData_Construct);

// Purpose: builds the data the menus share with the menu net thread: empty
// lists and strings, the two thread events, and (when the game was started
// from the lobby) the logon to the lobby game.
MenuSharedData* __fastcall CMenuSharedData_Construct(MenuSharedData* self, void*, s3re::game::lobby::LobbyClient* lobbyClient,
                                                     s3re::game::CLobbyManager* lobbyManager) {
    self->net_to_event = nullptr;
    self->net_from_event = nullptr;
    self->net_state = 0;
    self->requested_state = 0;
    self->processing_request = kNoRequestProcessed;
    self->busy = 0;
    ConstructStepVector(&self->shortcuts, kShortcutVectorConstruct, kShortcutVectorVtable);
    S3RE_CALL(kSessionVectorConstruct, watcom::VectorConstructor_462cf0)(&self->sessions, nullptr, kInitialCapacity, kGrowStep);
    SetVtable(&self->sessions, kSessionVectorVtable);
    S3RE_CALL(kPlayerVectorConstruct, watcom::VectorConstructor_468330)(&self->players, nullptr, kInitialCapacity, kGrowStep);
    SetVtable(&self->players, kPlayerVectorVtable);
    self->last_error = 0;
    self->error_flag = 0;
    self->unk074 = 0;
    self->status_text = kStatusTextNone;
    self->shortcut.ConstructEmpty();

    const auto allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(lobbyClient));  // the reused argument slot's low byte
    ConstructString(&self->text_bc, allocator);
    self->session.ConstructEmpty();
    ConstructString(&self->game_name, allocator);
    ConstructString(&self->player_name, allocator);
    ConstructString(&self->password, allocator);
    self->online = 0;
    self->unlinked = 0;
    self->lobby_manager = lobbyManager;
    self->lobby_client = lobbyClient;
    reinterpret_cast<lobby::Group*>(self->lobby_group)->Construct();
    ConstructStepVector(&self->patch_servers, kStringVectorConstruct, kStringVector284Vtable);
    ConstructStepVector(&self->patch_files, kStringVectorConstruct, kStringVector2a0Vtable);
    S3RE_CALL(kUintVectorConstruct, watcom::VectorConstructor_44ce10)(&self->patch_versions, nullptr, kInitialCapacity, kGrowStep);
    SetVtable(&self->patch_versions, kUintVectorVtable);

    self->net_to_event = NewEvent();
    CheckAndCreate(self->net_to_event, texts::kLpNetToEvent.c_str(), kLineNetToEvent);
    self->net_from_event = NewEvent();
    CheckAndCreate(self->net_from_event, texts::kLpNetFromEvent.c_str(), kLineNetFromEvent);

    if (self->lobby_client != nullptr &&
        static_cast<std::uint8_t>(self->lobby_client->IsLoggedIn()) != 0) {
        const std::uint32_t value = g_config.get().Dword28();
        self->lobby_manager->Start(&self->player_name, value, 0u);
        self->online = 1;
        reinterpret_cast<lobby::Group*>(self->lobby_group)->Clear();
    }
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h; b3-part4; run and passed 2026-12-09, t6): the
// object at kThis in a random buffer; every callee a recording stub
// (operator new returns a buffer block or, now and then, 0; CEvent's
// constructor returns its `this`; ThrowOutOfMemory only records (a real
// throw would unwind the original's frame through stubbed members), so
// both go on to Create on null; IsConnected's AL random). Compared: EAX, the calls in order,
// the whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kBlocks = 0x3000;

std::uint32_t g_newCalls = 0;
std::uint32_t g_failNew = 0;  // bit i: the i-th new fails

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    hash ^= call.self;
    if (call.callee == kOperatorNew) {
        const std::uint32_t n = g_newCalls++;
        return (g_failNew >> n) & 1 ? 0u : static_cast<std::uint32_t>(kit::Current().base + kBlocks + 0x20 * n);
    }
    if (call.callee == kEventConstruct) {
        return call.self;
    }
    return hash ^ (hash >> 11);
}

void Compare(test::Context& ctx, MenuSharedConstructFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kShortcutVectorConstruct, 1>()
        .This<kSessionVectorConstruct, 2>()
        .This<kPlayerVectorConstruct, 2>()
        .This<kShortcutConstruct, 0>()
        .This<kStringTidy, 1>()
        .This<kSessionDescConstruct, 0>()
        .This<kGroupConstruct, 0>()
        .This<kStringVectorConstruct, 1>()
        .This<kUintVectorConstruct, 2>()
        .Cdecl<kOperatorNew, 1>()
        .This<kEventConstruct, 0>()
        .This<kEventCreate, 4>()
        .Fast<kThrowOutOfMemory, 1>()
        .This<kLobbyIsConnected, 0>()
        .This<kConfigPlayerId, 0>()
        .This<kLobbyManagerLogon, 3>()
        .This<kGroupReset, 0>();
    auto run = [](MenuSharedConstructFn fn, std::uintptr_t base, test::Rng& r) -> std::uint32_t {
        auto* const client = reinterpret_cast<lobby::LobbyClient*>(r.Chance(1, 3) ? 0 : r.Next32());
        CLobbyManager* const manager = reinterpret_cast<CLobbyManager*>(r.Next32());
        g_newCalls = 0;
        g_failNew = r.Chance(1, 6) ? (1u << r.Below(2)) : 0;
        return static_cast<std::uint32_t>(
            reinterpret_cast<std::uintptr_t>(fn(reinterpret_cast<MenuSharedData*>(base + kThis), nullptr, client, manager)));
    };
    kit::Compare(
        ctx, "MenuSharedConstruct", cases, [](test::Rng&, std::uint8_t*) {},
        [&](std::uintptr_t base, test::Rng& r) { return run(Original_CMenuSharedData_Construct, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return run(ours, base, r); }, 0xffffffffu, &Effect);
}

// Wrong: the status text left alone.
MenuSharedData* __fastcall WrongConstruct(MenuSharedData* self, void* edx, lobby::LobbyClient* client,
                                          s3re::game::CLobbyManager* manager) {
    const std::uint32_t saved = self->status_text;
    CMenuSharedData_Construct(self, edx, client, manager);
    self->status_text = saved;
    return self;
}

}  // namespace

S3RE_TEST(MenuSharedConstruct_MatchOriginal) {
    Compare(ctx, &CMenuSharedData_Construct, 2000);
}

S3RE_TEST(MenuSharedConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

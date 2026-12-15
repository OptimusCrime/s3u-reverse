// CNetThread::OnStart (0x0046a710, thread slot 4; Dirk\Net.cpp, b3-part3).
// thiscall, no arguments; EAX not read by Win32::CThread::Execute.
//
// A local WCValSortedVector<int> `ids` (0x4376b0(10, 5), vtable 0x655a0c).
//   InitCrcTable (0x46dc20). +0x98 = the session's local player (0x424580,
//   a folded getter of +0xf8), +0x9c = GameSettings::NetIdOfPlayer(its
//   +8) (0x434ec0). When the settings say host (0x470e00, a folded
//   IsHost): log "NET: Ich bin der TimeServer" (with +0x88), +0xa4 = 1,
//   +0xa0 = 0, the reported player is the local one; otherwise +0xa4 = 0,
//   +0xa0 = CNetSession::RemotePlayer (0x470df0), reported. +0xa8 =
//   NetIdOfPlayer(reported +8).
//   ids = GameSettings::SortedPlayerIdsOfType1 (0x434cd0 into a temporary;
//   unless it is `ids` itself: resize 0x437fe0(0) (result not read), assign
//   0x463ab0); the temporary destroyed (vtable 0x6559f8, 0x414590).
//   For each of the 20 players: +0x23d[i] = 0, +0xe20[i] = timeGetTime()
//   (the import read once). For each index i < ids.length (re-read):
//   operator[]'s index check 0x428ee0 before each of the three uses:
//   +0x23d[id] = 1, +0x268[id] = timeGetTime(), +0x2b8[id] = 0; then the
//   inlined operator[](i) (its out-of-range paths unreachable, left out):
//   +0x251[id] = 0.
//   Two links into the waitable bag's intrusive list (+0xb0; allocator
//   function +0xc0 called with ECX = 8, else operator new(8)): for the
//   local player's +0x2c (0 without one), then for the to-net queue
//   (+0x48): Net_LinkInit(link, &value) (0x473270), WCIsvList::insert
//   (0x60b430), list +8 = link; a failed allocation calls the list's empty
//   error hook (0x59f200, a bare ret).
//   +0x54..+0x87 (13 dwords) zeroed. -record (+0x89): the event file
//   (+0x94) opened for writing with the settings' map path (String18
//   0x431880); else -play (+0x8a): opened for reading, +0x8c = its header
//   value (0x49dec0). +0x308 = by GameSettings::ValueC8 (0x436f70): 1 ->
//   60000, 2 -> 240000, else 30000 (ms; probably the timeout for a silent
//   player). CNetThreadBase::OnStart (0x46a090). With +0x88: log
//   "NET: Spielerzahl: %i" (ids.length). `ids` destroyed inline (vtable
//   0x655a5c, the block freed when there is one, after the empty hook).
//
// EH map 0x675d78: while unwinding, `ids` is destroyed by 0x4143b0 (states
// 0..3; ours: the same) and the temporary by 0x4143b0 (state 1; ours: the
// same); the states around Net_LinkInit (2, 3) call a folded empty
// function (DebugLog 0x428720, a bare ret in this build) for the link:
// left out; state 4 (the inline destructor) calls 0x423a10.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "game/ui/member_test_kit.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall CNetThreadBase_OnStart(net::NetThreadBase* self, void*);  // game/net/net_thread_base.cpp
}  // namespace s3re::game
namespace s3re::game {
std::uint32_t __fastcall GameSettings_NetIdOfPlayer(::s3re::game::GameSettings* self, void*,
                                                    std::uint32_t id);  // game/ui/game_settings_player_update.cpp
std::uint32_t __fastcall CNetThread_InitCrcTable(std::uintptr_t self, void*);   // game/net/net_small.cpp
std::uint32_t __fastcall CListView_GetLineCount(std::uintptr_t self, void*);    // game/ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CNetSession_RemotePlayer(std::uintptr_t self, void*);  // game/net/net_small.cpp
watcom::VectorBase* __fastcall GameSettings_SortedPlayerIdsOfType1(
    ::s3re::game::GameSettings* self, void*, watcom::VectorBase* result);  // game/ui/game_settings_ids.cpp
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);           // game/framework/framework_small.cpp
void NoOp();                                                               // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall Net_LinkInit(std::uintptr_t self, void*, std::uint32_t source);  // game/net/net_small.cpp
std::uint32_t __fastcall WCIsvList_Insert(void* self, void*,
                                          std::uint32_t node);  // game/framework/framework_small.cpp
std::uint32_t __fastcall CEventFile_Open(std::uintptr_t self, void*, const msvc6::String* path,
                                         std::uint32_t mode);  // game/net/event_file_open.cpp
msvc6::String* __fastcall GameSettings_String18(::s3re::game::GameSettings* self,
                                                void*);        // game/ui/game_settings_access.cpp
std::uint32_t __fastcall GetMemberDword70(void* self, void*);  // game/framework/folded_getters.cpp
std::uint32_t __fastcall GameSettings_ValueC8(::s3re::game::GameSettings* self,
                                              void*);  // game/ui/game_settings_access.cpp
std::uint32_t __fastcall WCIntVector_Construct(void* self, void*, std::uint32_t capacity,
                                               std::uint32_t b);  // game/framework/framework_small.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
std::uint32_t __cdecl StaticInit_7a7a18_470e00();  // msvc6/static_stub_others.cpp
}  // namespace s3re::msvc6
namespace s3re::watcom {
std::uint32_t __fastcall DwordVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                            const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t __fastcall VectorDestructor_4143b0(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using net::NetThread;
using watcom::VectorBase;

constexpr std::uintptr_t kInitCrcTable = 0x0046dc20;       // CNetThread::InitCrcTable
constexpr std::uintptr_t kSessionLocalPlayer = 0x00424580;  // folded getter (+0xf8)
constexpr std::uintptr_t kNetIdOfPlayer = 0x00434ec0;      // GameSettings::NetIdOfPlayer(id)
constexpr std::uintptr_t kSettingsIsHost = 0x00470e00;     // folded: GameSettings::IsHost of the global settings
constexpr std::uintptr_t kRemotePlayer = 0x00470df0;       // CNetSession::RemotePlayer
constexpr std::uintptr_t kIntVectorConstruct = 0x004376b0;  // WCValVector<int>(capacity, grow)
constexpr std::uintptr_t kSortedPlayerIds = 0x00434cd0;    // GameSettings::SortedPlayerIdsOfType1(result)
constexpr std::uintptr_t kIntVectorResize = 0x00437fe0;    // watcom::PtrVector::resize_437fe0
constexpr std::uintptr_t kIntVectorAssign = 0x00463ab0;    // DwordVector_Assign
constexpr std::uintptr_t kIntVectorDestroy = 0x00414590;   // ~WCBareVectorBase<int>
constexpr std::uintptr_t kSortedVectorDestroy = 0x004143b0;  // ~WCValSortedVector<int> (unwinding)
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;         // operator[]'s index check
constexpr std::uintptr_t kEmptyHook = 0x0059f200;          // the containers' error hook (a bare ret)
constexpr std::uintptr_t kLinkInit = 0x00473270;           // Net_LinkInit(&value)
constexpr std::uintptr_t kListInsert = 0x0060b430;         // WCIsvList::insert(link)
constexpr std::uintptr_t kSettingsString18 = 0x00431880;   // GameSettings::String18 (the map path)
constexpr std::uintptr_t kEventFileOpen = 0x0049db10;      // CEventFile::Open(path, mode)
constexpr std::uintptr_t kEventFileHeaderValue = 0x0049dec0;  // GetMemberDword70 (the header's last step)
constexpr std::uintptr_t kSettingsValueC8 = 0x00436f70;    // GameSettings::ValueC8
constexpr std::uintptr_t kNetThreadBaseOnStart = 0x0046a090;  // CNetThreadBase::OnStart

constexpr std::uint32_t kIdsCapacity = 10;
constexpr std::uint32_t kIdsGrow = 5;
constexpr std::uint32_t kLinkBytes = 8;
constexpr std::uint32_t kLocalPlayerLink = 0x2c;  // the local player's waitable part
constexpr std::uint32_t kReadMode = 0;            // CEventFile::Open
constexpr std::uint32_t kWriteMode = 1;
constexpr std::uint32_t kTimeoutDefault = 30000;  // ms
constexpr std::uint32_t kTimeout1 = 60000;
constexpr std::uint32_t kTimeout2 = 240000;
constexpr std::size_t kClearedFirst = 0x54;       // +0x54..+0x87 zeroed
constexpr std::size_t kClearedDwords = 13;

#pragma pack(push, 1)
// The CNetThread fields this function touches beyond net::NetThread's names.
struct OnStartView {
    std::uint8_t unk000[0x8c];
    std::uint32_t play_header_value;  // +0x8c -play: the event file's header value (its last step)
    std::uint8_t unk090[0xb0 - 0x90];
    std::uint8_t waitables[0x10];     // +0xb0 the waitable bag's intrusive list (+8: last link)
    std::uint32_t link_allocator;     // +0xc0 its allocation function (ECX = size), or 0
    std::uint8_t unk0c4[0x308 - 0xc4];
    std::uint32_t silence_timeout;    // +0x308 ms, by GameSettings::ValueC8 (probably the silent-player timeout)
};
#pragma pack(pop)
static_assert(offsetof(OnStartView, play_header_value) == 0x8c);
static_assert(offsetof(OnStartView, waitables) == 0xb0);
static_assert(offsetof(OnStartView, link_allocator) == 0xc0);
static_assert(offsetof(OnStartView, silence_timeout) == 0x308);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using AllocateFn = std::uint32_t(__fastcall*)(std::uint32_t size);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Settings() {
    return static_cast<std::uint32_t>(g_gameSettings.address());
}
std::uint32_t PlayerNetId(std::uint32_t player) {
    return S3RE_CALL(kNetIdOfPlayer, GameSettings_NetIdOfPlayer)(
        reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr,
        *reinterpret_cast<const std::uint32_t*>(std::uintptr_t{player} + 8));
}
std::uint32_t& Element(const VectorBase& v, std::uint32_t index) {
    return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(v.data))[index];
}

// 0x46a749..0x46a7d7: the local player, which player is the time server.
void FindPlayers(NetThread* thread) {
    S3RE_CALL(kInitCrcTable, CNetThread_InitCrcTable)(Word(thread), nullptr);
    thread->local_player = S3RE_CALL(kSessionLocalPlayer, CListView_GetLineCount)(thread->session, nullptr);
    thread->local_index = PlayerNetId(thread->local_player);
    std::uint32_t reported;
    if ((S3RE_CALL_AS(kSettingsIsHost, msvc6::StaticInit_7a7a18_470e00, Member0)(thread->session, nullptr) &
         0xff) != 0) {
        if (thread->debug_log != 0) {
            GameDebugLog(texts::kNetTimeServer);
        }
        reported = thread->local_player;
        thread->status_zero = 1;
        thread->unk0a0 = 0;
    } else {
        thread->status_zero = 0;
        thread->unk0a0 = S3RE_CALL(kRemotePlayer, CNetSession_RemotePlayer)(thread->session, nullptr);
        reported = thread->unk0a0;
    }
    thread->status_player = PlayerNetId(reported);
}

// 0x46a7cb..0x46a816: ids = the settings' player ids of type 1.
void FetchIds(VectorBase* ids) {
    VectorBase fetched;  // filled by the callee
    const std::uint32_t from = Word(S3RE_CALL(kSortedPlayerIds, GameSettings_SortedPlayerIdsOfType1)(
        reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr,
        reinterpret_cast<watcom::VectorBase*>(&fetched)));
    framework::UndoOnUnwind(
        [&] {
            if (Word(ids) != from) {
                S3RE_CALL(kIntVectorResize, watcom::PtrVector_ResizeClampLength)(
                    reinterpret_cast<watcom::PtrVector*>(ids), nullptr, 0);
                S3RE_CALL(kIntVectorAssign, watcom::DwordVector_Assign)(
                    reinterpret_cast<watcom::VectorBase*>(ids), nullptr,
                    reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(from)));
            }
        },
        [&] {
            S3RE_CALL(kSortedVectorDestroy, watcom::VectorDestructor_4143b0)(
                reinterpret_cast<watcom::VectorBase*>(&fetched), nullptr);
        });
    fetched.vtable = vtables::kWCVectorBase_int;
    S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy)(&fetched, nullptr);
}

// 0x46a81b..0x46a927: the per-player times and marks.
void ResetPlayers(NetThread* thread, const VectorBase& ids) {
    const auto now = g_importTimeGetTime.get();
    for (int i = 0; i < net::kNetPlayers; ++i) {
        thread->player_active[i] = 0;
        thread->bad_packet_times[i] = now();
    }
    for (std::uint32_t i = 0; i < ids.length; ++i) {
        thread->player_active[Element(ids, S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
                                               const_cast<watcom::PtrVector*>(reinterpret_cast<const watcom::PtrVector*>(&ids)), nullptr, i))] = 1;
        const std::uint32_t timed = S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
            const_cast<watcom::PtrVector*>(reinterpret_cast<const watcom::PtrVector*>(&ids)), nullptr, i);
        const std::uint32_t time = now();
        thread->player_times[Element(ids, timed)] = time;
        thread->player_misses[Element(ids, S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
                                               const_cast<watcom::PtrVector*>(reinterpret_cast<const watcom::PtrVector*>(&ids)), nullptr, i))] = 0;
        thread->player_marks[Element(ids, i)] = 0;
    }
}

// 0x46a948..0x46a9f7: one link of the waitable bag's list for `value`.
void AddWaitable(OnStartView* view, std::uint32_t value) {
    const std::uint32_t list = Word(view->waitables);
    const std::uint32_t link = view->link_allocator != 0
                                   ? reinterpret_cast<AllocateFn>(static_cast<std::uintptr_t>(view->link_allocator))(
                                         kLinkBytes)
                                   : Word(msvc6::GameOperatorNew(kLinkBytes));
    if (link == 0) {
        S3RE_CALL_AS(kEmptyHook, NoOp, Member0)(list, nullptr);
        return;
    }
    S3RE_CALL(kLinkInit, Net_LinkInit)(link, nullptr, Word(&value));
    S3RE_CALL(kListInsert, WCIsvList_Insert)(reinterpret_cast<void*>(static_cast<std::uintptr_t>(list)), nullptr,
                                             link);
    *reinterpret_cast<std::uint32_t*>(std::uintptr_t{list} + 8) = link;
}

// 0x46aa09..0x46aa5b: the -record / -play event file.
void OpenEventFile(NetThread* thread, OnStartView* view) {
    if (thread->recording != 0) {
        S3RE_CALL(kEventFileOpen, CEventFile_Open)(
            thread->event_file, nullptr,
            reinterpret_cast<const msvc6::String*>(
                static_cast<std::uintptr_t>(Word(S3RE_CALL(kSettingsString18, GameSettings_String18)(
                    reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr)))),
            kWriteMode);
    } else if (thread->playing != 0) {
        S3RE_CALL(kEventFileOpen, CEventFile_Open)(
            thread->event_file, nullptr,
            reinterpret_cast<const msvc6::String*>(
                static_cast<std::uintptr_t>(Word(S3RE_CALL(kSettingsString18, GameSettings_String18)(
                    reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr)))),
            kReadMode);
        view->play_header_value = S3RE_CALL(kEventFileHeaderValue, GetMemberDword70)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(thread->event_file)), nullptr);
    }
}

std::uint32_t SilenceTimeout() {
    switch (S3RE_CALL(kSettingsValueC8, GameSettings_ValueC8)(
        reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr)) {
        case 1:
            return kTimeout1;
        case 2:
            return kTimeout2;
        default:
            return kTimeoutDefault;
    }
}

}  // namespace

// Purpose: Prepares the in-game network thread when it starts: finds the
// local player and the time server, resets every player's network times,
// makes the thread wait on its player and its message queue, opens the
// -record / -play event file and sets the timeout for silent players.
void __fastcall CNetThread_OnStart(std::uintptr_t self, void*) {
    auto* const thread = reinterpret_cast<NetThread*>(self);
    auto* const view = reinterpret_cast<OnStartView*>(self);
    VectorBase ids;
    S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct)(&ids, nullptr, kIdsCapacity, kIdsGrow);
    ids.vtable = vtables::kWCValSortedVector_int;
    framework::UndoOnUnwind(
        [&] {
            FindPlayers(thread);
            FetchIds(&ids);
            ResetPlayers(thread, ids);
            AddWaitable(view, thread->local_player != 0 ? thread->local_player + kLocalPlayerLink : 0);
            AddWaitable(view, thread->to_net_queue);
            auto* const cleared = reinterpret_cast<std::uint32_t*>(self + kClearedFirst);
            for (std::size_t i = 0; i < kClearedDwords; ++i) {
                cleared[i] = 0;
            }
            OpenEventFile(thread, view);
            view->silence_timeout = SilenceTimeout();
            S3RE_CALL_AS(kNetThreadBaseOnStart, CNetThreadBase_OnStart, Member0)(Word(thread), nullptr);
            if (thread->debug_log != 0) {
                GameDebugLog(texts::kNetPlayerCount, ids.length);
            }
        },
        [&] {
            S3RE_CALL(kSortedVectorDestroy, watcom::VectorDestructor_4143b0)(
                reinterpret_cast<watcom::VectorBase*>(&ids), nullptr);
        });
    ids.vtable = vtables::kWCBareVectorBase_int;
    if (ids.data != 0) {
        S3RE_CALL_AS(kEmptyHook, NoOp, Member0)(Word(&ids), nullptr);
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(ids.data)));
    }
}

using NetThreadOnStartFn = void(__fastcall*)(std::uintptr_t self, void* edx);
S3RE_HOOK(0x0046a710, CNetThread_OnStart, NetThreadOnStartFn, Original_CNetThread_OnStart,
          CNetThread_OnStart);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (b3-part3; run and passed 2026-12-09, t6): the thread at kThis in a random
// buffer (game/ui/member_test_kit.h). Every callee is a recording stub
// except the vector's constructor 0x4376b0 and the index check 0x428ee0
// (they run; operator new a stub giving a block in the buffer) and the
// empty hook 0x59f200 (a bare ret, too short to patch). The type-1 ids
// (0..19, 0..10 of them) come from SortedPlayerIdsOfType1's effect; assign
// copies them; the session's players lie in the buffer; ValueC8 0..3; the
// time server bit random; timeGetTime faked through the import. The bag's
// allocator (+0xc0) is left 0 (operator new path). Compared: the calls,
// the whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kNewBlock = 0x3000;
constexpr std::size_t kLocalPlayerAt = 0x3100;
constexpr std::size_t kRemotePlayerAt = 0x3140;
constexpr std::size_t kIdBlock = 0x3200;
constexpr std::uintptr_t kDebugLog = 0x00428720;

struct Choices {
    VectorBase list;
    std::uint32_t valueC8;
    std::uint32_t clock;
};
Choices g_on;

std::uint32_t __stdcall FakeTime() {
    return g_on.clock += 17;
}

std::uint32_t __fastcall AssignIdsStub(std::uint32_t self, void*, std::uint32_t source) {
    auto* const to = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(self));
    const auto* const from = reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(source));
    to->data = from->data;
    to->length = from->length;
    const std::uint32_t args[2] = {from->data, from->length};
    return kit::Record(kIntVectorAssign, self, args, 2, false);
}

// Net_LinkInit(&value) reads only the dword at its argument (net_small.cpp:
// +4 = *source). The generic stub would record 16 bytes from there, and in
// the original those are other locals of its frame (the link pointer kept
// at esp+0x14 / esp+0x18, then the vector `ids`), in ours the bytes behind
// AddWaitable's parameter: not part of the call. So the stub records the
// argument and the dword it reads (both normalized by Record).
std::uint32_t __fastcall LinkInitStub(std::uint32_t self, void*, std::uint32_t source) {
    const std::uint32_t args[2] = {source, *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(source))};
    return kit::Record(kLinkInit, self, args, 2, false);
}

// DebugLog 0x428720 is cdecl with a format: "NET: Ich bin der TimeServer"
// gets no argument after it, "NET: Spielerzahl: %i" one. A two-argument
// stub reads one stack word too many for the first, a word of the caller's
// frame (different in the original and ours, and not part of the call), so
// the stub records only the arguments the format takes.
std::uint32_t __cdecl DebugLogStub(std::uint32_t format, std::uint32_t value) {
    const std::uint32_t args[2] = {format, value};
    const std::uint32_t count = format == static_cast<std::uint32_t>(texts::kNetPlayerCount.address()) ? 2 : 1;
    return kit::Record(kDebugLog, 0, args, count, false);
}

std::uint32_t OnStartEffect(const kit::Call& call, const std::uint32_t* raw) {
    const std::uintptr_t base = kit::Current().base;
    switch (call.callee) {
    case msvc6::kOperatorNew:
        return static_cast<std::uint32_t>(base + kNewBlock);
    case kSessionLocalPlayer:
        return static_cast<std::uint32_t>(base + kLocalPlayerAt);
    case kRemotePlayer:
        return static_cast<std::uint32_t>(base + kRemotePlayerAt);
    case kSortedPlayerIds:
        std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(raw[0])), &g_on.list, sizeof(VectorBase));
        return raw[0];
    case kSettingsValueC8:
        return g_on.valueC8;
    default:
        return call.callee ^ (call.self * 7) ^ call.args[0];
    }
}

void OnStartSetup(test::Rng& r, std::uint8_t* b) {
    g_on.clock = r.Next32();
    g_on.valueC8 = r.Below(4);
    const std::uint32_t count = r.Chance(1, 6) ? 0 : r.Below(11);
    for (std::uint32_t i = 0; i < count; ++i) {
        kit::Put(b, kIdBlock + 4 * i, r.Below(20));
    }
    r.Fill(&g_on.list, sizeof(VectorBase));
    g_on.list.data = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(b) + kIdBlock);
    g_on.list.length = count;
    kit::Put(b, kThis + offsetof(OnStartView, link_allocator), 0);
    b[kThis + offsetof(NetThread, debug_log)] = static_cast<std::uint8_t>(r.Chance(1, 2) ? 0 : 1 + r.Below(255));
    b[kThis + offsetof(NetThread, recording)] = static_cast<std::uint8_t>(r.Chance(1, 3) ? 1 : 0);
    b[kThis + offsetof(NetThread, playing)] = static_cast<std::uint8_t>(r.Chance(1, 2) ? 1 : 0);
}

using OnStartFn = void(__fastcall*)(std::uintptr_t self, void* edx);

void CompareOnStart(test::Context& ctx, OnStartFn ours, int cases) {
    const auto fakeTime = &FakeTime;
    test::PatchBytes(g_importTimeGetTime.address(), &fakeTime, 4);
    {
        kit::Stubs stubs;
        stubs.This<kInitCrcTable, 0>()
            .This<kSessionLocalPlayer, 0>()
            .This<kNetIdOfPlayer, 1>()
            .This<kSettingsIsHost, 0>()
            .This<kRemotePlayer, 0>()
            .ThisOut<kSortedPlayerIds, 1>()
            .This<kIntVectorResize, 1>()
            .This<kIntVectorDestroy, 0>()
            .This<kSortedVectorDestroy, 0>()
            .This<kListInsert, 1>()
            .This<kSettingsString18, 0>()
            .This<kEventFileOpen, 2>()
            .This<kEventFileHeaderValue, 0>()
            .This<kSettingsValueC8, 0>()
            .This<kNetThreadBaseOnStart, 0>()
            .Cdecl<msvc6::kOperatorNew, 1>()
            .Cdecl<msvc6::kOperatorDelete, 1>();
        test::ScopedJump assign(kIntVectorAssign, reinterpret_cast<const void*>(&AssignIdsStub));
        test::ScopedJump linkInit(kLinkInit, reinterpret_cast<const void*>(&LinkInitStub));
        test::ScopedJump debugLog(kDebugLog, reinterpret_cast<const void*>(&DebugLogStub));
        kit::Compare(
            ctx, "CNetThread::OnStart", cases, OnStartSetup,
            [](std::uintptr_t base, test::Rng&) {
                Original_CNetThread_OnStart(base + kThis, nullptr);
                return 0u;
            },
            [&](std::uintptr_t base, test::Rng&) {
                ours(base + kThis, nullptr);
                return 0u;
            },
            0xffffffffu, &OnStartEffect);
    }
    test::UnpatchBytes(g_importTimeGetTime.address());
}

// Wrong: the 240000 ms timeout for ValueC8 1 as well.
void __fastcall WrongOnStart(std::uintptr_t self, void* edx) {
    CNetThread_OnStart(self, edx);
    if (g_on.valueC8 == 1) {
        reinterpret_cast<OnStartView*>(self)->silence_timeout = kTimeout2;
    }
}

}  // namespace

S3RE_TEST(NetThreadOnStart_MatchOriginal) {
    CompareOnStart(ctx, &CNetThread_OnStart, 400);
}

S3RE_TEST(NetThreadOnStart_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareOnStart(probe, &WrongOnStart, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

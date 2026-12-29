// Construction, reset and destruction of the game settings (g_gameSettings
// 0x7a7a18, game_settings_layout.h; Dirk\GameParams.cpp and the static
// initializer block of Dirk\ConsoleInit.cpp). All thiscall.
//
// GameSettings::GameSettings (0x00431780): () -> this. The critical section
//   (Win32::CCriticalSection 0x60d650), the strings +0x18 and +0x2c empty
//   (their allocator bytes are an uninitialized byte of the original's
//   frame), the team vector +0x3c (WCBareVectorBase<CTeam>(10) 0x437c90,
//   length 0, grow 5, vtable WCValSortedVector<CTeam>), the player vector
//   +0x58 (0x4377a0(10), the same, WCValOrderedVector<CPlayer>), map file
//   +0x84 = 0, the net-id vector +0x90 (0x437730(10), WCValOrderedVector
//   <int>); then, under the lock, Reset and srand(time(0)) (CRT 0x61f6a7 /
//   0x61f7f5). Called by the static initializer of g_gameSettings.
// GameSettings::Reset (0x00433810): () under the lock: +0x18 = "siedler3.evt"
//   and the map name = "" (each through a temporary built by _Tidy(false) +
//   assign(text, n) 0x4021c0, then assign(temp, 0, npos) 0x401d60; the
//   temporaries' allocator bytes are the frame's), the four flags +0x28..
//   +0x2b = 0, the team and player vectors resized to 0 (0x437d00 /
//   0x437820) with length 0, start goods 0, local player id -1, host 0,
//   +0x8c = 0, the map file deleted (vtable slot 0, flags 1) and cleared,
//   the net-id vector's block freed (operator delete, also of a null block)
//   with filled = min(filled, 0) and data / capacity / length 0, local net
//   id -1, the GUID = GUID_NULL (0x65c0b8), +0xc0, +0xc4 (word), +0xc8,
//   +0xcc, +0xcd = 0. EAX: the lock's leftover (callers: the constructor,
//   NewGame and others; none uses it). Was GameSetup_sub_433810.
// GameSettings::~GameSettings (0x0040cf10): the net-id vector (vtable
//   WCVectorBase<int>, ~WCBareVectorBase<int> 0x414590), the player vector
//   (WCVectorBase<CPlayer>, 0x4146d0), the team vector inlined (vtable
//   WCBareVectorBase<CTeam>; with a block: the library's empty error hook
//   0x59f200, each of the `filled` teams through CTeam's scalar deleting
//   destructor 0x414b90 with flags 0, operator delete; then WCExcept's
//   vtable), the map name and +0x18 (erase(0, npos) and _Tidy(true)
//   inlined), the critical section (0x60d660). Called by the static
//   destructor of g_gameSettings.

#include "game/framework/virtuals.h"
#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/framework/critical_section.h"
#include "game/framework/exception_strings.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"

#include <cstdint>
#include <cstring>
#include <new>
#include <string>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_random.cpp
void __cdecl Crt_srand(std::uint32_t seed);
}  // namespace s3re::msvc6

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_random.cpp
void __cdecl Crt_srand(std::uint32_t seed);
// msvc6/host_crt_time.cpp
std::int32_t __cdecl HostCrt_Time(std::int32_t* timer);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
watcom::VectorBase* __fastcall WCIntVector_ConstructBare(watcom::VectorBase* self, void*, std::uint32_t capacity);
std::uint32_t __fastcall WCIntVector_Destroy(watcom::VectorBase* self, void*);
// framework/win32_synchronize.cpp
// framework/win32_thread_destructors.cpp
// ui/game_settings_lifetime.cpp
void __fastcall GameSettings_Reset(GameSettings* self, void*);
// ui/game_settings_vectors.cpp
std::uint32_t __fastcall PlayerVector_Resize(PlayerSetupVector* self, void*, std::uint32_t n);
std::uint32_t __fastcall TeamVector_Resize(TeamVector* self, void*, std::uint32_t n);

namespace {

using DeletingDestructorFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t flags);
constexpr std::uintptr_t kTeamVectorResize = 0x00437d00;          // WCValSortedVector<Dirk::CTeam>::resize
constexpr std::uintptr_t kPlayerVectorResize = 0x00437820;        // WCValOrderedVector<Dirk::CPlayer>::resize
using ResetFn = void(__fastcall*)(GameSettings* self, void* edx);
constexpr std::uintptr_t kTime = 0x0061f6a7;   // the CRT's time
constexpr std::uintptr_t kSrand = 0x0061f7f5;  // the CRT's srand

constexpr std::uint32_t kNoPlayer = 0xffffffffu;

// The allocator byte the original takes from an uninitialized byte of its
// frame (the spec ignores these bytes).
constexpr std::uint8_t kFrameAllocator = 0;

// target = std::string(text) through a temporary (the compiler's inlined
// constructor: _Tidy(false), assign(text, n)), then assign(temp, 0, npos).
void AssignText(msvc6::String* target, const char* text) {
    msvc6::String temp;
    framework::MakeEmpty(&temp, kFrameAllocator);
    msvc6::String_AssignChars(&temp, nullptr, text, msvc6::detail::Length(text));
    msvc6::String_AssignSubstr(target, nullptr, &temp, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&temp, nullptr, 1);
}

}  // namespace

// Purpose: Puts the settings back to "no game set up": default texts, no
// teams or players, no map file, no network ids.
void __fastcall GameSettings_Reset(GameSettings* self, void*) {
    GameLock lock(&self->lock);
    AssignText(&self->string18, texts::kSiedler3Evt.c_str());
    AssignText(&self->map_name, texts::kEmpty.c_str());
    self->is_savegame = 0;
    self->multiplayer = 0;
    self->option2a = 0;
    self->by_clan = 0;
    S3RE_CALL(kTeamVectorResize, TeamVector_Resize)(self->teams.get(), nullptr, 0);
    self->teams->length = 0;
    S3RE_CALL(kPlayerVectorResize, PlayerVector_Resize)(self->player_setups.get(), nullptr, 0);
    self->player_setups->length = 0;
    self->start_goods = 0;
    self->local_player_id = kNoPlayer;
    self->is_host = 0;
    self->slot_infos_requested = 0;
    delete self->map_file;  // slot 0, the deleting destructor, with flags 1
    self->map_file = nullptr;
    // 0x4339eb: the net-id vector emptied in place (its block freed, even
    // a null one; a negative fill count is kept).
    watcom::WCValOrderedVector<int>& netIds = *self->net_ids;
    const std::int32_t filled = netIds.filled < 0 ? netIds.filled : 0;
    msvc6::GameOperatorDelete(netIds.data);
    netIds.filled = filled;
    netIds.data = nullptr;
    netIds.capacity = 0;
    netIds.length = 0;
    self->local_net_id = kNoPlayer;
    std::memcpy(self->game_guid, &g_guidNull.get(), sizeof(self->game_guid));
    self->saved_tick = 0;
    self->saved_seed = 0;
    self->valueC8 = 0;
    self->randomRaceAmazons = 0;
    self->goods_objective = 0;
}

// Purpose: Builds the global game settings object at program start.
GameSettings* __fastcall GameSettings_Construct(GameSettings* self, void*) {
    self->lock.Construct();
    framework::MakeEmpty(&self->string18, kFrameAllocator);
    self->map_name.allocator = kFrameAllocator;
    msvc6::detail::Clear(&self->map_name);
    ::new (self->teams.get()) TeamVector();
    ::new (self->player_setups.get()) PlayerSetupVector();
    self->map_file = nullptr;
    ::new (self->net_ids.get()) watcom::WCValOrderedVector<int>();
    {
        GameLock lock(&self->lock);
        self->Reset();
        S3RE_CALL(kSrand, msvc6::Crt_srand)(static_cast<std::uint32_t>(S3RE_CALL(kTime, msvc6::HostCrt_Time)(nullptr)));
    }
    return self;
}

// Purpose: Destroys the global game settings object at program exit.
void __fastcall GameSettings_Destruct(GameSettings* self, void*) {
    watcom::DestroyInPlace(self->net_ids.get());
    watcom::DestroyInPlace(self->player_setups.get());
    watcom::DestroyInPlace(self->teams.get());
    framework::EraseAndFree(&self->map_name);
    framework::EraseAndFree(&self->string18);
    self->lock.Destroy();
}

S3RE_HOOK(0x00433810, GameSettings_Reset, decltype(&GameSettings_Reset), Original_GameSettings_Reset, GameSettings_Reset);
using ConstructFn = decltype(&GameSettings_Construct);
S3RE_HOOK(0x00431780, GameSettings_Construct, ConstructFn, Original_GameSettings_Construct, GameSettings_Construct);
S3RE_HOOK(0x0040cf10, GameSettings_Destruct, decltype(&GameSettings_Destruct), Original_GameSettings_Destruct, GameSettings_Destruct);

}  // namespace s3re::game

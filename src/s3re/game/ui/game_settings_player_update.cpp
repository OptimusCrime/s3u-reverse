// GameSettings::UpdatePlayerFromNet (0x00435820; was GameSetup_sub_435820)
// (Dirk\GameParams.cpp, wip/neta-r17): (id) ret 4, under the settings' lock
// (Win32::CLock 0x60da00 / 0x60da20 on the settings): a local
// GamePlayerSetup(id) (0x49e9f0) is looked up in the player vector (+0x58)
// through its slot 3 (find(&local, 1, &index); index -1 when the vector is
// empty or nothing is found), the local destroyed (0x49ec80); the setup at
// that index (the inlined operator[] growing through resize 0x437820,
// game_settings_vector_access.h) reads its player's data from the network
// (Net_sub_49fbc0); on the host (IsHost 0x4318a0, AL) the setup's requested
// race (getter 0x49f540) is applied (SetRace 0x49f520; both setups looked up
// again the same way, the first index first, the addresses taken from the
// data afterwards) and the party requests resolved (ResolveTeamRequests
// 0x4360e0). EAX: ~CLock's. Caller: CNetSession::SetPlayerData 0x470aa0.
// GameSettings::AttachNetPlayerToSlot (0x00434690; was GameSetup_sub_434690)
//   (player*) ret 4, without the lock: the first player setup (0..length-1,
//   the length re-read; through the out-of-line index check 0x437950)
//   whose id (+4, folded getter 0x618250) equals the player's id (+8); none
//   found: EAX = the length (0 for an empty vector). Otherwise the setup at
//   that index is looked up twice through the inlined operator[] (growth
//   through resize 0x437820; the first lookup first, the addresses taken
//   from the data afterwards) and the second one gets
//   AttachNetPlayer(the first one's network id (getter 0x49f4d0), the
//   player's id, player, 0) (0x49f190); EAX: its. Caller: CNetSession's
//   slot 3 (0x470490) on a client, with the player made by 0x5bd080.
// GameSettings::DestroyPlayer (0x00434a00; was GameSetup_sub_434a00) (id,
//   flag) ret 8, under the lock: the setup index found as in
//   UpdatePlayerFromNet (-1: none), DebugLog("PARAMS: DestroyPlayer %i %i
//   %i", id, index, flag & 0xff); then with the flag the setup (inlined
//   operator[] growing through resize 0x437820) gets SetType(3) (0x49f360),
//   without it the setup (inlined operator[] growing inline: copy 0x49eaf0,
//   destroy 0x49ec80) gets SetType(0). EAX: ~CLock's. Callers: CNetSession
//   slots 4 and 7 (0x470980, 0x470b40).
// GameSettings::NetIdOfPlayer (0x00434ec0; was GameSetup_sub_434ec0) (id)
//   ret 4, under the lock: for each player setup (the length re-read) while
//   nothing is found: its type (GetMemberDword5C 0x49f350, through the
//   index check 0x437950; read a second time when not 1) must be 1 (the
//   local player) or 2 (computer); then its net player (NetPlayer
//   0x49fbb0; the setup through the inlined operator[] growing through
//   resize 0x438070, no length clamp) must be set and, looked up again,
//   have the id (+8); then the result is its network id (getter 0x49f4d0;
//   the setup through the inlined operator[] growing inline: copy
//   0x49eaf0, old elements destroyed by the scalar deleting destructor
//   0x437fc0 with 0). EAX: that id, or -1. The index is always in range
//   (0..length-1 with a non-empty vector), so the growth paths of the three
//   lookups are unreachable here (written out as the original has them).
//
// Known difference (as elsewhere): an exception in a callee leaves the
// local setup undestroyed (the original's EH frame destroys it).

#include "game/debug_log.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/game_settings_vector_access.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uintptr_t kLockConstruct = 0x0060da00;   // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;     // Win32::CLock::~CLock
constexpr std::uintptr_t kSetupConstruct = 0x0049e9f0;  // GamePlayerSetup(id)
constexpr std::uintptr_t kSetupDestruct = 0x0049ec80;   // ~GamePlayerSetup
constexpr std::uintptr_t kPlayerResize = 0x00437820;    // WCValOrderedVector<CPlayer>::resize
constexpr std::uintptr_t kReadNetData = 0x0049fbc0;     // Net_sub_49fbc0
constexpr std::uintptr_t kIsHost = 0x004318a0;          // GameSettings::IsHost (AL)
constexpr std::uintptr_t kRequestedRace = 0x0049f540;   // GamePlayerSetup::RequestedRace
constexpr std::uintptr_t kSetRace = 0x0049f520;         // GamePlayerSetup::SetRace
constexpr std::uintptr_t kResolveRequests = 0x004360e0;  // GameSettings::ResolveTeamRequests
constexpr std::uintptr_t kIndexCheck = 0x00437950;     // WCValOrderedVector<CPlayer>::IndexCheck
constexpr std::uintptr_t kGetMember4 = 0x00618250;     // Folded_GetMember4 (the setup's id04)
constexpr std::uintptr_t kGetNetId = 0x0049f4d0;       // GetMemberDword10 (the setup's network id)
constexpr std::uintptr_t kAttachNetPlayer = 0x0049f190;  // GamePlayerSetup::AttachNetPlayer
constexpr std::uintptr_t kSetupCopy = 0x0049eaf0;       // GamePlayerSetup(const&)
constexpr std::uintptr_t kSetType = 0x0049f360;         // GamePlayerSetup::SetType
constexpr std::uint32_t kTypeHuman = 0;
constexpr std::uint32_t kTypeLeft = 3;                  // (the type 3 of re/structs.md: probably a left player)
constexpr std::uintptr_t kSetupType = 0x0049f350;       // GetMemberDword5C (the setup's type)
constexpr std::uintptr_t kNetPlayer = 0x0049fbb0;       // GamePlayerSetup::NetPlayer
constexpr std::uintptr_t kResizeNoClamp = 0x00438070;   // WCValOrderedVector<CPlayer>::resize_clamp_length
constexpr std::uintptr_t kSetupDelete = 0x00437fc0;     // GamePlayerSetup scalar deleting destructor
constexpr std::uint32_t kTypeLocal = 1;
constexpr std::uint32_t kTypeComputer = 2;
constexpr std::uint32_t kNoNetId = 0xffffffff;
constexpr std::size_t kFindSlot = 3;                     // find(value*, occurrence, index*)
constexpr std::uint32_t kFirstOccurrence = 1;
constexpr std::int32_t kNotFound = -1;

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, const void* value, std::uint32_t occurrence,
                                          std::int32_t* index);

std::uintptr_t Word(const void* p) {
    return reinterpret_cast<std::uintptr_t>(p);
}

watcom::VectorBase* Setups(GameSettings* self) {
    return reinterpret_cast<watcom::VectorBase*>(&self->player_setups);
}

// The setup's index through the inlined operator[] (with growth).
std::int32_t SetupIndex(GameSettings* self, std::int32_t index) {
    watcom::VectorBase* const setups = Setups(self);
    const std::uintptr_t at =
        InlinedVectorAtResize<sizeof(GamePlayerSetup), kPlayerResize, true>(setups, index);
    return static_cast<std::int32_t>((at - setups->data) / sizeof(GamePlayerSetup));
}

std::uintptr_t SetupAddress(GameSettings* self, std::int32_t index) {
    return Setups(self)->data + static_cast<std::uint32_t>(index) * sizeof(GamePlayerSetup);
}

// The index of the setup made for `id`, found through the vector's slot 3
// (-1: none or an empty vector); the local setup destroyed.
std::int32_t FindSetup(GameSettings* self, std::uint32_t id) {
    alignas(4) std::uint8_t local[sizeof(GamePlayerSetup)];
    reinterpret_cast<Member1>(kSetupConstruct)(Word(local), nullptr, id);
    std::int32_t found = 0;
    std::int32_t index = kNotFound;
    if (self->player_setups.length != 0) {
        const auto* vtable = reinterpret_cast<const FindFn*>(static_cast<std::uintptr_t>(self->player_setups.vtable));
        if (vtable[kFindSlot](&self->player_setups, nullptr, local, kFirstOccurrence, &found) != 0) {
            index = found;
        }
    }
    reinterpret_cast<Member0>(kSetupDestruct)(Word(local), nullptr);
    return index;
}

// The inlined operator[] of NetIdOfPlayer's last lookup: as
// InlinedVectorAt, but the old elements are destroyed by the scalar
// deleting destructor with 0 (0x435076..0x43516f).
std::uintptr_t SetupAtDeleting(watcom::VectorBase* vector, std::int32_t index) {
    using NotifyFn = void(__fastcall*)(void* self, void* edx, std::uint32_t argument);
    auto at = [vector](std::int32_t i) {
        return static_cast<std::uintptr_t>(vector->data + static_cast<std::uint32_t>(i) * sizeof(GamePlayerSetup));
    };
    const std::uint32_t length = vector->length;
    const auto last = static_cast<std::int32_t>(length - 1);
    if (index >= 0 && index <= last) {
        return at(index);
    }
    if (length != 0) {
        return at(index < 0 ? 0 : last);
    }
    if (vector->capacity == 0) {
        const std::int32_t keep = vector->filled < 1 ? vector->filled : 1;
        const std::uintptr_t block = Word(msvc6::GameOperatorNew(sizeof(GamePlayerSetup)));
        if (block == 0) {
            return at(0);
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            const std::uintptr_t to = block + static_cast<std::uint32_t>(i) * sizeof(GamePlayerSetup);
            if (to != 0) {
                reinterpret_cast<Member1>(kSetupCopy)(to, nullptr, static_cast<std::uint32_t>(at(i)));
            }
        }
        for (std::int32_t i = 0; i < vector->filled; ++i) {
            reinterpret_cast<Member1>(kSetupDelete)(at(i), nullptr, 0);
        }
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(vector->data)));
        vector->filled = keep;
        vector->data = static_cast<std::uint32_t>(block);
        vector->capacity = 1;
        if (vector->length > 1) {
            vector->length = 1;
        }
    }
    reinterpret_cast<const NotifyFn*>(static_cast<std::uintptr_t>(vector->vtable))[1](vector, nullptr, 0);
    vector->length = 1;
    return at(0);
}

}  // namespace

std::uint32_t __fastcall GameSettings_NetIdOfPlayer(GameSettings* self, void* edx, std::uint32_t id);
using NetIdFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, std::uint32_t id);
S3RE_HOOK(0x00434ec0, GameSettings_NetIdOfPlayer, NetIdFn, Original_GameSettings_NetIdOfPlayer,
          GameSettings_NetIdOfPlayer);

// Purpose: The game-setup network id of the local or computer player slot
// that belongs to the network player `id` (-1 if none).
std::uint32_t __fastcall GameSettings_NetIdOfPlayer(GameSettings* self, void*, std::uint32_t id) {
    using IndexFn = std::int32_t(__fastcall*)(watcom::VectorBase* self, void* edx, std::int32_t index);
    std::uint32_t lock = 0;
    reinterpret_cast<Member1>(kLockConstruct)(Word(&lock), nullptr, static_cast<std::uint32_t>(Word(self)));
    std::uint32_t result = kNoNetId;
    auto typeAt = [self](std::int32_t i) {
        const std::int32_t checked = reinterpret_cast<IndexFn>(kIndexCheck)(Setups(self), nullptr, i);
        return reinterpret_cast<Member0>(kSetupType)(SetupAddress(self, checked), nullptr);
    };
    auto netPlayerAt = [self](std::int32_t i) {
        return reinterpret_cast<Member0>(kNetPlayer)(
            InlinedVectorAtResize<sizeof(GamePlayerSetup), kResizeNoClamp, false>(Setups(self), i), nullptr);
    };
    for (std::uint32_t i = 0; i < self->player_setups.length && result == kNoNetId; ++i) {
        const auto index = static_cast<std::int32_t>(i);
        if (typeAt(index) != kTypeLocal && typeAt(index) != kTypeComputer) {
            continue;
        }
        if (netPlayerAt(index) == 0) {
            continue;
        }
        const std::uint32_t player = netPlayerAt(index);
        if (*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(player) + 8) != id) {
            continue;
        }
        result = reinterpret_cast<Member0>(kGetNetId)(SetupAtDeleting(Setups(self), index), nullptr);
    }
    reinterpret_cast<Member0>(kLockDestroy)(Word(&lock), nullptr);
    return result;
}

std::uint32_t __fastcall GameSettings_DestroyPlayer(GameSettings* self, void* edx, std::uint32_t id, std::uint32_t flag);
using DestroyFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, std::uint32_t id, std::uint32_t flag);
S3RE_HOOK(0x00434a00, GameSettings_DestroyPlayer, DestroyFn, Original_GameSettings_DestroyPlayer,
          GameSettings_DestroyPlayer);

// Purpose: A network player left the game setup: its slot is marked (type
// 3 with the flag, probably "left"; otherwise reset to an open human slot).
std::uint32_t __fastcall GameSettings_DestroyPlayer(GameSettings* self, void*, std::uint32_t id, std::uint32_t flag) {
    std::uint32_t lock = 0;
    reinterpret_cast<Member1>(kLockConstruct)(Word(&lock), nullptr, static_cast<std::uint32_t>(Word(self)));
    const std::int32_t index = FindSetup(self, id);
    GameDebugLog(texts::kParamsDestroyPlayer, id, index, flag & 0xff);
    if (flag & 0xff) {
        reinterpret_cast<Member1>(kSetType)(SetupAddress(self, SetupIndex(self, index)), nullptr, kTypeLeft);
    } else {
        const std::uintptr_t setup =
            InlinedVectorAt<sizeof(GamePlayerSetup), kSetupCopy, kSetupDestruct>(Setups(self), index);
        reinterpret_cast<Member1>(kSetType)(setup, nullptr, kTypeHuman);
    }
    return reinterpret_cast<Member0>(kLockDestroy)(Word(&lock), nullptr);
}

std::uint32_t __fastcall GameSettings_AttachNetPlayerToSlot(GameSettings* self, void* edx, std::uintptr_t player);
using AttachFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, std::uintptr_t player);
S3RE_HOOK(0x00434690, GameSettings_AttachNetPlayerToSlot, AttachFn, Original_GameSettings_AttachNetPlayerToSlot,
          GameSettings_AttachNetPlayerToSlot);

// Purpose: On a client, attaches a network player that joined to the game
// setup's slot with the same id.
std::uint32_t __fastcall GameSettings_AttachNetPlayerToSlot(GameSettings* self, void*, std::uintptr_t player) {
    using IndexFn = std::int32_t(__fastcall*)(watcom::VectorBase* self, void* edx, std::int32_t index);
    using AttachNetFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t netId,
                                                   std::uint32_t id, std::uintptr_t player, std::uint32_t flag);
    const std::uint32_t playerId = *reinterpret_cast<const std::uint32_t*>(player + 8);
    std::uint32_t i = 0;
    for (; i < self->player_setups.length; ++i) {
        const std::int32_t checked =
            reinterpret_cast<IndexFn>(kIndexCheck)(Setups(self), nullptr, static_cast<std::int32_t>(i));
        if (reinterpret_cast<Member0>(kGetMember4)(SetupAddress(self, checked), nullptr) == playerId) {
            break;
        }
    }
    if (i >= self->player_setups.length) {
        return self->player_setups.length;
    }
    const std::int32_t first = SetupIndex(self, static_cast<std::int32_t>(i));
    const std::int32_t second = SetupIndex(self, static_cast<std::int32_t>(i));
    const std::uint32_t netId = reinterpret_cast<Member0>(kGetNetId)(SetupAddress(self, first), nullptr);
    return reinterpret_cast<AttachNetFn>(kAttachNetPlayer)(SetupAddress(self, second), nullptr, netId, playerId,
                                                           player, 0);
}

std::uint32_t __fastcall GameSettings_UpdatePlayerFromNet(GameSettings* self, void* edx, std::uint32_t id);
using UpdateFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, std::uint32_t id);
S3RE_HOOK(0x00435820, GameSettings_UpdatePlayerFromNet, UpdateFn, Original_GameSettings_UpdatePlayerFromNet,
          GameSettings_UpdatePlayerFromNet);

// Purpose: When a player's data arrives over the network during the game
// setup, updates that player's setup; the host also applies the player's
// race choice and settles the party (team) requests.
std::uint32_t __fastcall GameSettings_UpdatePlayerFromNet(GameSettings* self, void*, std::uint32_t id) {
    std::uint32_t lock = 0;  // Win32::CLock (one dword)
    reinterpret_cast<Member1>(kLockConstruct)(Word(&lock), nullptr, static_cast<std::uint32_t>(Word(self)));
    const std::int32_t index = FindSetup(self, id);
    reinterpret_cast<Member0>(kReadNetData)(SetupAddress(self, SetupIndex(self, index)), nullptr);
    if (reinterpret_cast<Member0>(kIsHost)(Word(self), nullptr) & 0xff) {
        const std::int32_t from = SetupIndex(self, index);
        const std::int32_t to = SetupIndex(self, index);
        const std::uint32_t race = reinterpret_cast<Member0>(kRequestedRace)(SetupAddress(self, from), nullptr);
        reinterpret_cast<Member1>(kSetRace)(SetupAddress(self, to), nullptr, race);
        reinterpret_cast<Member0>(kResolveRequests)(Word(self), nullptr);
    }
    return reinterpret_cast<Member0>(kLockDestroy)(Word(&lock), nullptr);
}

// ---------------------------------------------------------------------------
// Tests (the kit, game/ui/member_test_kit.h): the settings at kThis, their
// player vector's block of up to 6 setups in the buffer (length, capacity
// and filled random, sometimes 0), its vtable a table in the buffer whose
// slot 1 records (1 argument) and slot 3 (find, 3 arguments, the local not
// recorded: its bytes are the stub's) writes the chosen index and returns
// the chosen result; every callee a recording stub (resize, IsHost and the
// race getter with chosen results). Compared: EAX, the calls, the buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kSetupBlock = 0x2000;   // up to 6 setups (0xcc each)
constexpr std::size_t kVectorTable = 0x2600;  // the player vector's vtable (4 slots)
constexpr std::size_t kNewSetup = 0x2a00;     // operator new's block (one setup)
constexpr std::uint32_t kFindId = kit::kVirtual3Id + 4 * kFindSlot;
constexpr std::uint32_t kNotifyId = kit::kVirtualId + 4;

struct Choices {
    std::uint32_t found;
    std::int32_t index;
    std::uint32_t resize;
    std::uint32_t host;
    std::uint32_t race;
};
Choices g_choices;

void Setup(test::Rng& r, std::uint8_t* b) {
    const std::size_t vector = kThis + offsetof(GameSettings, player_setups);
    kit::Link(b, vector, kVectorTable);
    kit::Put(b, kVectorTable + 4,
             static_cast<std::uint32_t>(Word(kit::ThisStubFor<kNotifyId>(std::make_index_sequence<1>{}))));
    kit::Put(b, kVectorTable + 4 * kFindSlot,
             static_cast<std::uint32_t>(Word(kit::ThisOutStubFor<kFindId>(std::make_index_sequence<3>{}))));
    kit::Link(b, vector + 8, kSetupBlock);
    const std::uint32_t length = r.Chance(1, 4) ? 0 : 1 + r.Below(6);
    kit::Put(b, vector + 0x14, length);
    kit::Put(b, vector + 0xc, r.Chance(1, 3) ? 0 : 1 + r.Below(6));
    kit::Put(b, vector + 0x10, r.Below(7));
    g_choices.found = r.Chance(1, 4) ? 0 : r.Next32() | 1;
    g_choices.index = r.Chance(1, 6) ? r.Range(-3, 9) : static_cast<std::int32_t>(r.Below(length + 1));
    g_choices.resize = r.Chance(1, 3) ? 0 : 1;
    g_choices.host = r.Next32();
    g_choices.race = r.Next32();
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    switch (call.callee) {
        case kFindId:
            *reinterpret_cast<std::int32_t*>(static_cast<std::uintptr_t>(raw[2])) = g_choices.index;
            return g_choices.found;
        case kPlayerResize:
            return g_choices.resize;
        case kIsHost:
            return g_choices.host;
        case kRequestedRace:
            return g_choices.race;
        case msvc6::kOperatorNew:
            return g_choices.resize != 0 ? static_cast<std::uint32_t>(kit::Current().base + kNewSetup) : 0;
        default:
            return 0x5a5a0000u ^ call.callee;
    }
}

// AttachNetPlayerToSlot: the setups' ids (+4) and the player's id (+8)
// from a small set, so that some match; the getters and the index check
// are the real ones.
constexpr std::size_t kPlayer = 0x2800;
void SetupAttach(test::Rng& r, std::uint8_t* b) {
    Setup(r, b);
    const std::size_t vector = kThis + offsetof(GameSettings, player_setups);
    const std::uint32_t length = r.Chance(1, 8) ? 0 : 1 + r.Below(6);
    kit::Put(b, vector + 0x14, length);
    for (std::uint32_t i = 0; i < 6; ++i) {
        kit::Put(b, kSetupBlock + sizeof(GamePlayerSetup) * i + 4, r.Below(8));
    }
    kit::Put(b, kPlayer + 8, r.Below(8));
}

// NetIdOfPlayer: types 0..3, net players (objects in the buffer with ids
// from a small set) or none; the getters and the index check real.
constexpr std::size_t kNetPlayers = 0x2c00;  // 6 net player objects (0x10 bytes each)
void SetupNetIds(test::Rng& r, std::uint8_t* b) {
    SetupAttach(r, b);
    for (std::uint32_t i = 0; i < 6; ++i) {
        const std::size_t setup = kSetupBlock + sizeof(GamePlayerSetup) * i;
        kit::Put(b, setup + offsetof(GamePlayerSetup, type), r.Below(4));
        if (r.Chance(1, 4)) {
            kit::Put(b, setup, 0);
        } else {
            kit::Link(b, setup, kNetPlayers + 0x10 * i);
        }
        kit::Put(b, kNetPlayers + 0x10 * i + 8, r.Below(5));
    }
}

int Compare(test::Context& ctx, UpdateFn ours, int cases, AttachFn attach = &GameSettings_AttachNetPlayerToSlot,
            DestroyFn destroy = &GameSettings_DestroyPlayer, NetIdFn netId = &GameSettings_NetIdOfPlayer) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .ThisOut<kSetupConstruct, 1>()
        .ThisOut<kSetupDestruct, 0>()
        .This<kPlayerResize, 1>()
        .This<kReadNetData, 0>()
        .This<kIsHost, 0>()
        .This<kRequestedRace, 0>()
        .This<kSetRace, 1>()
        .This<kResolveRequests, 0>()
        .This<kAttachNetPlayer, 4>()
        .This<kSetType, 1>()
        .This<kSetupCopy, 1>()
        .Cdecl<0x00428720, 4>()  // DebugLog (format, id, index, flag)
        .Cdecl<msvc6::kOperatorNew, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    stubs.This<kResizeNoClamp, 1>().This<kSetupDelete, 1>();
    kit::Compare(
        ctx, "NetIdOfPlayer", cases, SetupNetIds,
        [&](std::uintptr_t base, test::Rng& r) {
            return Original_GameSettings_NetIdOfPlayer(reinterpret_cast<GameSettings*>(base + kThis), nullptr,
                                                       r.Below(5));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return netId(reinterpret_cast<GameSettings*>(base + kThis), nullptr, r.Below(5));
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "DestroyPlayer", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t id = r.Next32();
            return Original_GameSettings_DestroyPlayer(reinterpret_cast<GameSettings*>(base + kThis), nullptr, id,
                                                       r.Chance(1, 2) ? 0 : r.Next32());
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t id = r.Next32();
            return destroy(reinterpret_cast<GameSettings*>(base + kThis), nullptr, id, r.Chance(1, 2) ? 0 : r.Next32());
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "AttachNetPlayerToSlot", cases, SetupAttach,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_GameSettings_AttachNetPlayerToSlot(reinterpret_cast<GameSettings*>(base + kThis), nullptr,
                                                               base + kPlayer);
        },
        [&](std::uintptr_t base, test::Rng&) {
            return attach(reinterpret_cast<GameSettings*>(base + kThis), nullptr, base + kPlayer);
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "UpdatePlayerFromNet", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) {
            return Original_GameSettings_UpdatePlayerFromNet(reinterpret_cast<GameSettings*>(base + kThis), nullptr,
                                                             r.Next32());
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return ours(reinterpret_cast<GameSettings*>(base + kThis), nullptr, r.Next32());
        },
        0xffffffffu, &Effect);
    return ctx.failures() - before;
}

// Wrong: the last matching setup instead of the first.
std::uint32_t __fastcall WrongAttach(GameSettings* self, void* edx, std::uintptr_t player) {
    const std::uint32_t playerId = *reinterpret_cast<const std::uint32_t*>(player + 8);
    const std::uint32_t length = self->player_setups.length;
    for (std::uint32_t i = length; i-- > 0;) {
        auto* setup = reinterpret_cast<GamePlayerSetup*>(SetupAddress(self, static_cast<std::int32_t>(i)));
        if (setup->id04 == playerId) {
            for (std::uint32_t k = 0; k < i; ++k) {  // hide the earlier matches
                auto* other = reinterpret_cast<GamePlayerSetup*>(SetupAddress(self, static_cast<std::int32_t>(k)));
                if (other->id04 == playerId) {
                    other->id04 ^= 0x100;
                    const std::uint32_t result = GameSettings_AttachNetPlayerToSlot(self, edx, player);
                    other->id04 ^= 0x100;
                    return result;
                }
            }
            break;
        }
    }
    return GameSettings_AttachNetPlayerToSlot(self, edx, player);
}

// Wrong: computer players not considered.
std::uint32_t __fastcall WrongNetId(GameSettings* self, void* edx, std::uint32_t id) {
    std::vector<std::uint32_t> types;
    for (std::uint32_t i = 0; i < self->player_setups.length; ++i) {
        auto* setup = reinterpret_cast<GamePlayerSetup*>(SetupAddress(self, static_cast<std::int32_t>(i)));
        types.push_back(setup->type);
        if (setup->type == kTypeComputer) {
            setup->type = 0;
        }
    }
    const std::uint32_t result = GameSettings_NetIdOfPlayer(self, edx, id);
    for (std::uint32_t i = 0; i < types.size(); ++i) {
        reinterpret_cast<GamePlayerSetup*>(SetupAddress(self, static_cast<std::int32_t>(i)))->type = types[i];
    }
    return result;
}

// Wrong: the flag's whole dword tested.
std::uint32_t __fastcall WrongDestroy(GameSettings* self, void* edx, std::uint32_t id, std::uint32_t flag) {
    return GameSettings_DestroyPlayer(self, edx, id, flag != 0 ? 1 : 0);
}

// Wrong: the race applied without asking IsHost.
std::uint32_t __fastcall WrongUpdate(GameSettings* self, void* edx, std::uint32_t id) {
    const std::uint32_t host = g_choices.host;
    g_choices.host = 1;
    const std::uint32_t result = GameSettings_UpdatePlayerFromNet(self, edx, id);
    g_choices.host = host;
    return result;
}

}  // namespace

S3RE_TEST(GameSettingsPlayerUpdate_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &GameSettings_UpdatePlayerFromNet, 3000), 0);
}

S3RE_TEST(GameSettingsPlayerUpdate_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongUpdate, 3000) > 0);
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe2, &GameSettings_UpdatePlayerFromNet, 3000, &WrongAttach) > 0);
    test::Context probe3(ctx.name(), 3, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe3, &GameSettings_UpdatePlayerFromNet, 3000, &GameSettings_AttachNetPlayerToSlot,
                        &WrongDestroy) > 0);
    test::Context probe4(ctx.name(), 4, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe4, &GameSettings_UpdatePlayerFromNet, 3000, &GameSettings_AttachNetPlayerToSlot,
                        &GameSettings_DestroyPlayer, &WrongNetId) > 0);
}

}  // namespace s3re::game

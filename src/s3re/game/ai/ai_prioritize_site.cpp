// AI::SendPrioritizeSite (0x0058e510; computer players, round 13;
// Rainer\CompMapWorkerAgent.cpp): the economy sender that the stone
// emergency (COMP_EmergencyPowersActStone 0x573560) uses for its
// stonecutters' construction sites. fastcall (const u32* building, const
// u8* player), no stack arguments.
//
//   Only for a construction site (Building::buildup != 0) whose
//   request_flags bit 0 is set, and while the player's open building
//   requests (Player::settler_lists[2], +0x24) are below 10: an 8-byte
//   PrioritizeSite (0xf5) command, building word high byte first in bytes
//   4 and 5, pushed on the current computer player's queue if
//   GameSettings::IsHost. The building is read as a dword (the record
//   index uses all 32 bits), the player only for the request counter.
//   EAX: the building dword when nothing is sent, otherwise IsHost's (not
//   the host) or Push's; the caller ignores it.
//
// The original builds the message in its own frame (entry ESP - 0xfc) and
// writes only bytes 0, 1, 2, 4 and 5. Bytes 3, 6 and 7 keep whatever an
// earlier, deeper call left on the stack there, and byte 6 is the payload
// byte the PrioritizeSite handler (ExecuteCommands 0x53a608) reads as the
// player: the command does nothing unless it equals the site's owner. So
// the command's effect depends on the stack leftovers (session 52;
// re/computer_players.md). Ours reproduces exactly that: a naked thunk
// reads the eight bytes at entry ESP - 0xfc before anything is pushed
// (nothing between the caller and the thunk touches them: Detours enters
// with a plain jmp, which is why the hook is S3RE_HOOK_NAKED, without the
// counting thunk's frame) and the body starts the message from them. The
// leftovers themselves come from the callers' frames, which differ
// wherever a caller up the chain is ours (docs/todo/known-differences.md).

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/logic/message_queue.h"
#include "game/enums/commands.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/world_buffer.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::replay {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Hooked_MessageQueue_Push(game::MessageQueue* self, void* edx, const std::uint32_t* dwords, std::int32_t count,
                                         std::int32_t signal);  // tooling/replay/command_log.cpp (the hook on
                                                                // MessageQueue::Push, recorder and replay)
}  // namespace s3re::replay

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall GameSettings_IsHost(GameSettings* self, void*);  // ui/game_settings_load.cpp

namespace {

constexpr std::uintptr_t kIsHost = 0x004318a0;  // GameSettings::IsHost
constexpr std::uintptr_t kPush = 0x004309c0;    // MessageQueue::Push

constexpr std::size_t kMessageBytes = 8;
constexpr std::uint8_t kSiteRequested = 0x01;    // Building::request_flags bit 0
constexpr std::uint16_t kMaxOpenRequests = 10;  // Player::settler_lists[2]
constexpr std::size_t kOpenRequests = 2;

std::uint32_t IsHost() {
    return S3RE_CALL(kIsHost, GameSettings_IsHost)(&g_gameSettings.get(), nullptr);
}

std::uint32_t Push(std::uint32_t queue, const std::uint8_t* message) {
    using Fn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, const std::uint8_t* dwords,
                                          std::uint32_t count, std::uint32_t signal);
    return S3RE_CALL_AS(kPush, replay::Hooked_MessageQueue_Push, Fn)(queue, nullptr, message, message[2] >> 2, 1);
}

}  // namespace

// The body: `leftovers` holds the eight bytes the original's message buffer
// starts with (see the file header).
std::uint32_t __fastcall SendPrioritizeSiteBody(const std::uint32_t* building, const std::uint8_t* player,
                                                const std::uint8_t* leftovers) {
    const std::uint32_t number = *building;
    CGameData* world = g_aiWorld;
    const layout::Building& site = (&world->buildings[0])[number];  // (not range-checked)
    if (site.buildup == 0 || (&world->players[0])[*player].settler_lists[kOpenRequests] >= kMaxOpenRequests ||
        (site.request_flags & kSiteRequested) == 0) {
        return number;
    }
    std::uint8_t message[kMessageBytes];
    std::memcpy(message, leftovers, kMessageBytes);  // bytes 3, 6 and 7 stay as the stack has them
    message[0] = Value(NetMessage::CommandRequest);
    message[1] = Value(CommandId::PrioritizeSite);
    message[2] = static_cast<std::uint8_t>(kMessageBytes);
    message[4] = static_cast<std::uint8_t>(number >> 8);
    message[5] = static_cast<std::uint8_t>(number);
    const std::uint32_t host = IsHost();
    if (static_cast<std::uint8_t>(host) == 0) {
        return host;
    }
    return Push(g_aiPlayer.get()->message_queue, message);
}

// Purpose: Lets a computer player give one of its construction sites
// priority (its stonecutter sites during a stone emergency).
__declspec(naked) std::uint32_t __fastcall AI_SendPrioritizeSite(const std::uint32_t* /*building*/,
                                                                 const std::uint8_t* /*player*/) {
    __asm {
        push dword ptr [esp - 0xf8]  // message bytes 4..7 as the original finds them (entry ESP - 0xf8)
        push dword ptr [esp - 0xf8]  // bytes 0..3 (entry ESP - 0xfc; ESP is 4 lower now)
        push esp                     // the eight bytes; ECX, EDX are still the arguments
        call SendPrioritizeSiteBody
        add esp, 8
        ret
    }
}

using PrioritizeFn = std::uint32_t(__fastcall*)(const std::uint32_t* building, const std::uint8_t* player);

S3RE_HOOK_NAKED(0x0058e510, AI_SendPrioritizeSite, PrioritizeFn, Original_AI_SendPrioritizeSite,
                AI_SendPrioritizeSite);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: both versions are entered with the same 256 random bytes below
// their entry ESP (CallWithStackBytes), IsHost and Push are recording stubs;
// Push records all eight message bytes, the leftovers included.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kStackBytes = 0x100;
constexpr std::uint32_t kQueue = 0x5153a000;  // a fake queue (never dereferenced: Push is a stub)

// Calls fn(building, player) with the kStackBytes bytes below its entry ESP
// (the return address) set to `bytes`.
__declspec(naked) std::uint32_t __cdecl CallWithStackBytes(PrioritizeFn /*fn*/, const std::uint32_t* /*building*/,
                                                           const std::uint8_t* /*player*/,
                                                           const std::uint8_t* /*bytes*/) {
    __asm {
        push esi
        push edi
        mov esi, dword ptr [esp + 24]   // bytes
        lea edi, [esp - 0x104]          // fn's entry ESP will be ESP - 4
        mov ecx, 0x40
        cld
        rep movsd
        mov eax, dword ptr [esp + 12]   // fn
        mov ecx, dword ptr [esp + 16]   // building
        mov edx, dword ptr [esp + 20]   // player
        call eax
        pop edi
        pop esi
        ret
    }
}

struct PushRecord {
    std::uint32_t queue, count, signal;
    std::uint8_t bytes[kMessageBytes];
    bool operator==(const PushRecord& other) const { return std::memcmp(this, &other, sizeof(*this)) == 0; }
};

void ComparePrioritize(test::Context& ctx, PrioritizeFn candidate, int cases) {
    CGameData* const savedWorld = g_aiWorld;
    ComputerPlayer* const savedPlayer = g_aiPlayer;
    test::WorldBuffer buffer(sizeof(CGameData));
    CGameData* world = buffer.world();
    g_aiWorld = world;
    std::vector<std::uint8_t> computerBytes(sizeof(ComputerPlayer));
    auto* computer = reinterpret_cast<ComputerPlayer*>(computerBytes.data());
    computer->message_queue = kQueue;
    g_aiPlayer = computer;

    std::vector<PushRecord>* log = nullptr;
    std::uint32_t host = 0;
    test::CalleeStubs stubs;
    stubs.SetWorld(nullptr);
    stubs.Install<0, kIsHost>([&](CGameData*, std::uint32_t, const std::uint32_t*) { return host; });
    stubs.Install<3, kPush>([&](CGameData*, std::uint32_t self, const std::uint32_t* args) {
        PushRecord record{self, args[1], args[2], {}};
        std::memcpy(record.bytes, reinterpret_cast<const void*>(args[0]), kMessageBytes);
        log->push_back(record);
        return 0x7100 + static_cast<std::uint32_t>(log->size());
    });
    int sent = 0;
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        test::Rng& rng = ctx.rng();
        const std::uint32_t number = rng.Below(4000);
        const auto player = static_cast<std::uint8_t>(rng.Chance(1, 10) ? rng.Below(256) : rng.Below(20));
        layout::Building& site = world->buildings[number];
        site.buildup = static_cast<std::uint8_t>(rng.Chance(1, 4) ? 0 : 1 + rng.Below(255));
        site.request_flags = static_cast<std::uint8_t>(rng.Next32() | (rng.Chance(3, 4) ? kSiteRequested : 0));
        const std::uint16_t counters[] = {0, 9, 10, 11, 0xffff};
        world->players[player].settler_lists[kOpenRequests] =
            rng.Chance(1, 2) ? counters[rng.Below(5)] : static_cast<std::uint16_t>(rng.Below(12));
        host = rng.Next32() & (rng.Chance(1, 3) ? 0xffffff00u : 0xffffffffu);
        host |= (host & 0xff) == 0 && rng.Chance(1, 2) ? 1 : 0;
        std::uint8_t stack[kStackBytes];
        rng.Fill(stack, sizeof(stack));

        std::vector<PushRecord> logA, logB;
        log = &logA;
        const std::uint32_t ra = CallWithStackBytes(Original_AI_SendPrioritizeSite, &number, &player, stack);
        log = &logB;
        const std::uint32_t rb = CallWithStackBytes(candidate, &number, &player, stack);
        stubs.Take();
        sent += logA.empty() ? 0 : 1;
        bool same = S3RE_EXPECT_EQ(ra, rb);
        same &= S3RE_EXPECT(logA == logB);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: building %u, player %u, %u vs %u pushes", i, number, player,
                     static_cast<unsigned>(logA.size()), static_cast<unsigned>(logB.size()));
        }
    }
    if (cases >= 1000) {
        S3RE_EXPECT(sent > cases / 8);
    }
    g_aiWorld = savedWorld;
    g_aiPlayer = savedPlayer;
}

}  // namespace

// Deliberately wrong (also the emulator's self-test pairing): starts the
// message from zeros, as if the unwritten bytes were initialized.
std::uint32_t __fastcall WrongSendPrioritizeSite(const std::uint32_t* building, const std::uint8_t* player) {
    const std::uint8_t zeros[kMessageBytes] = {};
    return SendPrioritizeSiteBody(building, player, zeros);
}

S3RE_TEST(AiPrioritizeSite_MatchOriginal) { ComparePrioritize(ctx, &AI_SendPrioritizeSite, 4000); }

S3RE_TEST(AiPrioritizeSite_ComparisonDetectsWrongImplementation) {
    test::Context quiet(ctx.name(), 1, /*quiet=*/true);
    ComparePrioritize(quiet, &WrongSendPrioritizeSite, 2000);
    S3RE_EXPECT(quiet.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

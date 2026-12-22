// AI::HasBasicEconomy (0x005720b0; Rainer\compGlobs.cpp, wip/dialog-r11):
// () -> g_aiPlayerData->value.basic_economy (+0xc, set by AI::CheckBasicEconomy
// 0x5720c0). 9 bytes (mov eax,[0x7e2eb0]; mov eax,[eax+0xc]; ret), hooked
// through the nop padding after it. Caller: T_ECONOMY_AGENT::
// UpdateMaterialShortages 0x56aa60.

#include "game/ai/ai_layout.h"
#include "game/globals.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstdint>

namespace s3re::game {

// Purpose: Whether the computer player's current economy area already has
// its basic buildings (woodcutter, sawmill, small tower and the race's
// basics).
std::uint32_t __cdecl AI_HasBasicEconomy() {
    return g_aiPlayerData.get()->value.basic_economy;
}

using HasBasicEconomyFn = decltype(&AI_HasBasicEconomy);
S3RE_HOOK(0x005720b0, AI_HasBasicEconomy, HasBasicEconomyFn, Original_AI_HasBasicEconomy, AI_HasBasicEconomy);

#if S3RE_WITH_TESTS
namespace {

// The player data pointer aimed at a local record with random contents.
void Compare(test::Context& ctx, HasBasicEconomyFn ours, int cases) {
    ai::AiAreaNode* const saved = g_aiPlayerData.get();
    static ai::AiAreaNode data;
    for (int i = 0; i < cases; ++i) {
        ctx.rng().Fill(&data, sizeof(data));
        g_aiPlayerData.get() = &data;
        const std::uint32_t a = Original_AI_HasBasicEconomy();
        const std::uint32_t b = ours();
        if (!S3RE_EXPECT_EQ(a, b)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            break;
        }
    }
    g_aiPlayerData.get() = saved;
}

std::uint32_t __cdecl WrongHasBasicEconomy() { return AI_HasBasicEconomy() ^ 1; }

}  // namespace

S3RE_TEST(AiHasBasicEconomy_MatchOriginal) { Compare(ctx, &AI_HasBasicEconomy, 200); }

S3RE_TEST(AiHasBasicEconomy_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongHasBasicEconomy, 20);
    if (probe.failures() == 0) {
        ctx.Fail(__FILE__, __LINE__, "  wrong HasBasicEconomy not caught");
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

// GameSettings::NextRequestStamp (0x00435e90; was GameSetup_sub_435e90)
// (Dirk\GameParams.cpp, wip/neta-r17): () under the settings' lock
// (Win32::CLock on the settings): the largest request stamp (+0x74,
// signed, through the folded getter 0x412300) of the player setups
// 0..length-1 (the length re-read per round), starting from 0; each setup
// through the inlined operator[] (game_settings_vector_access.h; the
// growth paths are unreachable here: the index is always in range), the
// setup looked up again before the stamp is taken over. EAX = that + 1.
// Caller: Dirk::CPlayer::RequestParty 0x49f5a0 (stamps a party request,
// so the host can handle the requests in order).

#include "game/call.h"
#include "game/framework/critical_section.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/game_settings_vector_access.h"
#include "game/ui/game_settings_vectors.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#if S3RE_WITH_TESTS
#include <windows.h>
#endif

#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kSetupCopyConstruct = S3RE_CODE(0x0049eaf0, DirkPlayer_CopyConstruct);  // DirkPlayer(const&) (verified)
S3RE_CODE_CONSTANT std::uintptr_t kSetupDestruct = S3RE_CODE(0x0049ec80, DirkPlayer_Destruct);       // ~DirkPlayer (verified)

std::int32_t StampAt(GameSettings* self, std::uint32_t index) {
    const DirkPlayer* setup = InlinedVectorAt(self->player_setups.get(), static_cast<std::int32_t>(index),
                                              S3RE_CALL(kSetupCopyConstruct, DirkPlayer_CopyConstruct),
                                              S3RE_CALL(kSetupDestruct, DirkPlayer_Destruct));
    return static_cast<std::int32_t>(setup->request74);
}

}  // namespace

std::uint32_t __fastcall GameSettings_NextRequestStamp(GameSettings* self, void* edx);
using StampFn = decltype(&GameSettings_NextRequestStamp);
S3RE_HOOK(0x00435e90, GameSettings_NextRequestStamp, StampFn, Original_GameSettings_NextRequestStamp,
          GameSettings_NextRequestStamp);

// Purpose: A new stamp for a player's party (team) request in the game
// setup: one more than the newest stamp any player holds.
std::uint32_t __fastcall GameSettings_NextRequestStamp(GameSettings* self, void*) {
    GameLock lock(&self->lock);
    std::int32_t newest = 0;
    for (std::uint32_t i = 0; i < self->player_setups->length; ++i) {
        if (newest <= StampAt(self, i)) {
            newest = StampAt(self, i);
        }
    }
    return static_cast<std::uint32_t>(newest + 1);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: settings with 0..6 player setups (random records, stamps small,
// negative or large), the original and ours on the same settings; compared:
// EAX and the setups' bytes.
// ---------------------------------------------------------------------------

namespace {

struct StampSettings {
    alignas(8) std::uint8_t bytes[sizeof(GameSettings)];
    std::vector<DirkPlayer> setups;
    StampSettings(test::Rng& rng, std::uint32_t players) : setups(players) {
        rng.Fill(bytes, sizeof(bytes));
        InitializeCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(bytes));
        for (DirkPlayer& setup : setups) {
            rng.Fill(&setup, sizeof(setup));
            switch (rng.Below(4)) {
                case 0: setup.request74 = 0; break;
                case 1: setup.request74 = rng.Below(20); break;
                case 2: setup.request74 = static_cast<std::uint32_t>(rng.Range(-20, -1)); break;
                default: break;  // random
            }
        }
        PlayerSetupVector& v = *get()->player_setups;
        v.SetElements(setups.empty() ? nullptr : setups.data());
        v.capacity = players;
        v.filled = static_cast<std::int32_t>(players);
        v.length = players;
    }
    ~StampSettings() { DeleteCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(bytes)); }
    StampSettings(const StampSettings&) = delete;
    StampSettings& operator=(const StampSettings&) = delete;
    GameSettings* get() { return reinterpret_cast<GameSettings*>(bytes); }
};

int CompareStamps(test::Context& ctx, StampFn ours, int cases) {
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        StampSettings settings(ctx.rng(), ctx.rng().Below(7));
        const std::vector<DirkPlayer> before = settings.setups;
        const std::uint32_t a = Original_GameSettings_NextRequestStamp(settings.get(), nullptr);
        const std::uint32_t b = ours(settings.get(), nullptr);
        bool same = S3RE_EXPECT_EQ(a, b);
        if (!before.empty()) {
            same &= S3RE_EXPECT_MEM_EQ(before.data(), settings.setups.data(), before.size() * sizeof(DirkPlayer));
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            ++failures;
        }
    }
    return failures;
}

// Wrong: the stamps compared unsigned.
std::uint32_t __fastcall WrongNextRequestStamp(GameSettings* self, void*) {
    GameLock lock(&self->lock);
    std::uint32_t newest = 0;
    for (std::uint32_t i = 0; i < self->player_setups->length; ++i) {
        const auto stamp = static_cast<std::uint32_t>(StampAt(self, i));
        newest = stamp > newest ? stamp : newest;
    }
    return newest + 1;
}

}  // namespace

S3RE_TEST(GameSettingsRequestStamp_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareStamps(ctx, &GameSettings_NextRequestStamp, 3000), 0);
}

S3RE_TEST(GameSettingsRequestStamp_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareStamps(probe, &WrongNextRequestStamp, 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

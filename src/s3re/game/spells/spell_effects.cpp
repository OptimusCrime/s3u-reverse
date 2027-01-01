// The map effects shown for a cast spell, run by a timed event (UpdateEnvironment). For AddFish and HalveResources some
// effects take the screen x of (x, y) but the screen y of an offset tile, as in the original. Spells 4, 6 (BurnTrees),
// 18..23 (ConvertGoods / GodlyGoods of three races) and 26..29 show nothing. Graphics ids: 0xd00xx = file 0xd, image xx.

#include "game/environment/map_effects.h"
#include "game/call.h"
#include "game/enums/spells.h"
#include "game/globals.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace s3re::game {

namespace {

using layout::MapEffect;

enum class Make : std::uint8_t { Sound, Picture, BrightPicture };

// One effect: a sound or a picture (the bright ones also under fog), when it starts and how long it lasts (ticks), the tiles
// that give its screen x, its screen y and its fog (relative to the spell's), and the sound or the graphics id.
struct Step {
    Make make;
    std::uint8_t delay;
    std::uint8_t duration;
    std::int8_t sx_dx, sx_dy, sy_dx, sy_dy, dx, dy;
    std::uint32_t value;
};

constexpr Step Sound(std::uint8_t delay, std::int8_t sy_dx, std::int8_t sy_dy, std::uint32_t sound) {
    return {Make::Sound, delay, 0, 0, 0, sy_dx, sy_dy, 0, 0, sound};
}
constexpr Step Picture(std::uint8_t delay, std::uint8_t duration, std::int8_t dx, std::int8_t dy,
                       std::uint32_t graphics) {
    return {Make::Picture, delay, duration, dx, dy, dx, dy, dx, dy, graphics};
}
// Screen x of (x, y), screen y and tile of (x + dx, y + dy).
constexpr Step PictureAtY(std::uint8_t delay, std::uint8_t duration, std::int8_t dx, std::int8_t dy,
                          std::uint32_t graphics) {
    return {Make::Picture, delay, duration, 0, 0, dx, dy, dx, dy, graphics};
}
constexpr Step BrightPicture(std::uint8_t delay, std::uint8_t duration, std::uint32_t graphics) {
    return {Make::BrightPicture, delay, duration, 0, 0, 0, 0, 0, 0, graphics};
}

constexpr Step kSpell0[] = {Sound(0, 0, 0, 0x5e), Sound(5, 0, 0, 0x4b), Picture(0, 36, 0, 0, 0xd003e)};
constexpr Step kSpell3[] = {Picture(0, 36, 0, 0, 0xd003c), Sound(0, 0, 0, 0x61)};
constexpr Step kRevealSpot[] = {BrightPicture(70, 30, 0xd003d), Sound(80, 0, 0, 0x50)};
constexpr Step kAddFish[] = {
    Sound(0, 0, 0, 0x4f),           Sound(3, -3, 1, 0x4f),           Sound(10, 1, -1, 0x4f),
    Sound(15, 5, 3, 0x4f),          Sound(20, 4, -5, 0x4f),          Sound(6, -2, -4, 0x4f),
    Picture(0, 12, 0, 0, 0xd0036),  Picture(3, 12, -3, 1, 0xd0036),  Picture(10, 12, 1, -1, 0xd0036),
    Picture(15, 12, 5, 3, 0xd0036), Picture(20, 12, 4, -5, 0xd0036), Picture(6, 12, -2, -4, 0xd0036)};
constexpr Step kHalveResources[] = {Sound(0, 0, 0, 0x50),
                                    Picture(0, 12, 0, 0, 0xd0037),
                                    Picture(3, 12, -3, 1, 0xd0037),
                                    Picture(10, 12, 1, -1, 0xd0037),
                                    Picture(15, 12, 5, 3, 0xd0037),
                                    PictureAtY(20, 12, 4, -5, 0xd0037),
                                    PictureAtY(6, 12, -2, -4, 0xd0037)};
constexpr Step kSpell10[] = {Picture(0, 40, 0, 0, 0xd0033), Sound(0, 0, 0, 0x4b)};
constexpr Step kSpell12[] = {Picture(0, 40, 0, 0, 0xd0032), Sound(0, 0, 0, 0x4b)};
constexpr Step kSpell24[] = {Picture(0, 40, 0, 0, 0xd0036), Sound(0, 0, 0, 0x4b)};
constexpr Step kSoundOnly[] = {Sound(0, 0, 0, 0x4b)};
constexpr Step kSoundLater[] = {Sound(5, 0, 0, 0x4b)};
constexpr Step kRevealMap[] = {Sound(5, 0, 0, 0x4b), BrightPicture(10, 30, 0xd003d)};

struct Steps {
    const Step* steps;
    std::uint32_t count;
};

template <std::size_t N>
constexpr Steps Of(const Step (&steps)[N]) {
    return {steps, N};
}

constexpr Steps kNone = {nullptr, 0};

// Per spell 0..31 (Spell).
constexpr Steps kSpells[kSpellCount] = {
    Of(kSpell0),
    Of(kSpell0),
    Of(kSpell0),
    Of(kSpell3),  // 0..3
    kNone,
    Of(kRevealSpot),
    kNone,
    Of(kAddFish),  // 4..7
    Of(kHalveResources),
    Of(kSpell3),
    Of(kSpell10),
    Of(kSoundOnly),  // 8 .. 11: 9 GrowCrops
    Of(kSpell12),
    Of(kSoundOnly),
    Of(kSoundLater),
    Of(kSoundOnly),  // 12..15
    Of(kSpell10),
    Of(kSpell12),
    kNone,
    kNone,  // 16..19
    kNone,
    kNone,
    kNone,
    kNone,  // 20..23
    Of(kSpell24),
    Of(kSpell24),
    kNone,
    kNone,  // 24..27
    kNone,
    kNone,
    Of(kSpell3),
    Of(kRevealMap),  // 28..31: 30 TreeCurse
};

}  // namespace

// 0x5474e0: Shows the visual effects of a spell that was cast at a spot (flashes, sparkles, rising lights and the like,
// different per spell).
void CGameData::SpawnSpellEffects(std::uint32_t, std::int32_t x, std::int32_t y, std::uint32_t, std::uint32_t spell) {
    const auto size = static_cast<std::int32_t>(map_size);
    if (x < 0) {
        x = 0;
    }
    if (x >= size) {
        x = size - 1;
    }
    if (y < 0) {
        y = 0;
    }
    if (y >= size) {
        y = size - 1;
    }
    if (spell >= kSpellCount) {
        return;
    }
    const Steps& steps = kSpells[spell];
    for (std::uint32_t i = 0; i < steps.count; ++i) {
        const Step& s = steps.steps[i];
        const std::uint32_t sy =
            this->TileScreenY(static_cast<std::uint32_t>(x + s.sy_dx), static_cast<std::uint32_t>(y + s.sy_dy));
        const std::uint32_t sx =
            this->TileScreenX(static_cast<std::uint32_t>(x + s.sx_dx), static_cast<std::uint32_t>(y + s.sx_dy));
        const std::uint32_t tick = g_gameTick + s.delay;
        const std::uint32_t tx = static_cast<std::uint32_t>(x + s.dx);
        const std::uint32_t ty = static_cast<std::uint32_t>(y + s.dy);
        const EffectPlace place{sx, sy, tx, ty};
        MapEffect effect =
            s.make == Make::Sound ? EffectSound(tick, place, s.value) : EffectPicture(tick, s.duration, place, s.value);
        if (s.make == Make::BrightPicture) {
            effect.brightness = 0xff;
        }
        map_effects.Add(effect);
    }
}

S3RE_METHOD(0x005474e0, CGameData::SpawnSpellEffects);

}  // namespace s3re::game

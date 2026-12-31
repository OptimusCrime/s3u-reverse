#pragma once

#include <cstdint>

namespace s3re::game {
struct CGameData;
struct CLogicThread;
}  // namespace s3re::game

namespace s3re::tooling {

// --spell-test <tick> (S3RE_SPELL_TEST): at that game tick every player with
// a castle gets mana and two priests, and then casts each of its race's
// eight spells through CastSpell commands, then fights a catapult battle
// (spell_test.cpp). Called by the
// logic step hook after each step.
void SpellTestIfDue(game::CLogicThread* self);

// The player's home for the scripted tests: its castle, else its first
// military building (small or large tower), else its start position if that
// is on the map; false if none.
bool FindPlayerHome(const game::CGameData* world, std::uint32_t player, std::uint32_t& x, std::uint32_t& y);

}  // namespace s3re::tooling

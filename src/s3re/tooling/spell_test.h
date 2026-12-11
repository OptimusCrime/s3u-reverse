#pragma once

namespace s3re::game {
struct CLogicThread;
}

namespace s3re::tooling {

// --spell-test <tick> (S3RE_SPELL_TEST): at that game tick every player with
// a castle gets mana and two priests, and then casts each of its race's
// eight spells through CastSpell commands, then fights a catapult battle
// (spell_test.cpp). Called by the
// logic step hook after each step, in original mode too.
void SpellTestIfDue(game::CLogicThread* self);

}  // namespace s3re::tooling

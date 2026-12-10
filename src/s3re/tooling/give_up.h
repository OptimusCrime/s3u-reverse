#pragma once

namespace s3re::game {
struct CLogicThread;
}

namespace s3re::tooling {

// --give-up-at (S3RE_GIVE_UP_AT): demolishes the local player's military
// buildings once the game tick reaches the given tick (give_up.cpp). Called
// by the logic step hook after each step.
void GiveUpIfDue(game::CLogicThread* self);

}  // namespace s3re::tooling

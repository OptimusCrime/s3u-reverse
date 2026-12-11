#pragma once

namespace s3re::game {
struct CLogicThread;
}

namespace s3re::tooling {

// --tutorial-walk <ticks> (S3RE_TUTORIAL_WALK): in the tutorial
// (g_campaignMission 99), a step whose goal the player has not reached
// within <ticks> ticks is ended with the game's own AdvanceTutorialStep, so
// every step's goal check runs (tutorial_walk.cpp). Called by the logic
// step hook after each step, in original mode too.
void TutorialWalkIfDue(game::CLogicThread* self);

}  // namespace s3re::tooling

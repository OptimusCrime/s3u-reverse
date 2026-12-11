#pragma once

namespace s3re::game {
struct CLogicThread;
}

namespace s3re::tooling {

// --input-script FILE (S3RE_INPUT_SCRIPT): scripted mouse and keyboard input
// at given game ticks, delivered as window messages to the game window
// (input_script.cpp). Called by the logic step hook before each step, on the
// logic thread, in original mode too.
void InjectScriptedInput(game::CLogicThread* self);

}  // namespace s3re::tooling

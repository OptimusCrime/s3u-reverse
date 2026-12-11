#pragma once

namespace s3re::game {
struct CLogicThread;
}

namespace s3re::tooling {

// --save-at <tick> --save-dir <folder> (S3RE_SAVE_AT, S3RE_SAVE_DIR): the
// game saves itself (single player and the multiplayer two-step save) into
// <folder> once the game tick reaches <tick> (save_at.cpp). Called by the
// logic step hook after each step, in original mode too.
void SaveIfDue(game::CLogicThread* self);

}  // namespace s3re::tooling

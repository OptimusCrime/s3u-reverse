#pragma once

namespace s3re::game {

// The game's global objects, which host/game_start.cpp makes before the game starts.
void CreateGlobalObjects();
void DestroyGlobalObjects();

}  // namespace s3re::game

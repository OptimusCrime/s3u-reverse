#pragma once

namespace s3re::game {

// The game's global objects: the original's C runtime constructs them before WinMain and destroys them in exit(), last
// first (the tables __xc_a..__xc_z, 0x692000..0x695970, and _onexit's).
void CreateGlobalObjects();
void DestroyGlobalObjects();

}  // namespace s3re::game

// The registry as a 32-bit program sees it, for the 64-bit build.
#pragma once

namespace s3re::host {

// Replaces the game's registry imports (64-bit build only; the 32-bit
// builds get all this from Windows).
void InstallRegistryView();

}  // namespace s3re::host

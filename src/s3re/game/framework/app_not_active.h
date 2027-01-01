#pragma once

// Throws the CAppNotActiveException the DirectX wrappers raise when a lost surface or buffer can't be restored because
// the application is not active.

namespace s3re::game::framework {

[[noreturn]] void ThrowAppNotActive();

}  // namespace s3re::game::framework

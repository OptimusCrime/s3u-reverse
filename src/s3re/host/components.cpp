// Our own part of DirectX (host/components.h).

#include "host/components.h"

#include "host/display.h"

namespace s3re::host {

bool NewOwnObject(const void* classId, void** object) { return NewOwnDisplay(classId, object); }

void InstallOwnObjects() { PrepareOwnDisplay(); }

}  // namespace s3re::host

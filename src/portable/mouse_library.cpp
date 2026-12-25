// The way from system/libraries.cpp to our DirectInput (direct_input.cpp), which still has
// Windows' names.

#include "dinput.h"

namespace s3re::portable {

void* MouseLibraryStart() { return reinterpret_cast<void*>(&DirectInputCreateA); }

}  // namespace s3re::portable

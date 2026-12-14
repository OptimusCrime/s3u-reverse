// Our copy of S3.EXE's .data (standalone stage 3, step 4; see
// game/global_access.h): the direct build's game variables live here. The
// host fills it from S3.EXE's image data (CopyOurData) before any of our
// code reads or writes a variable.

#include "host/our_data.h"

#include "game/global_access.h"

#include <cstring>

namespace s3re::game {

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
alignas(4096) std::uint8_t g_ourData[kDataBytes];
#endif

}  // namespace s3re::game

namespace s3re::host {

bool CopyOurData() {
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    std::memcpy(game::g_ourData, reinterpret_cast<const void*>(game::kDataBegin), game::kDataBytes);
    return true;
#else
    return false;
#endif
}

}  // namespace s3re::host

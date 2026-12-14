// Our copies of S3.EXE's .data and .rdata (standalone stage 3, steps 4
// and 5; see game/global_access.h): the direct build's game variables,
// constant tables and texts live here. The host fills them from S3.EXE's
// image data (CopyOurData) before any of our code reads or writes them.

#include "host/our_data.h"

#include "game/global_access.h"

#include <cstring>

namespace s3re::game {

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
alignas(4096) std::uint8_t g_ourData[kDataBytes];
alignas(4096) std::uint8_t g_ourRdata[kRdataBytes];
#endif

}  // namespace s3re::game

namespace s3re::host {

bool CopyOurData() {
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    std::memcpy(game::g_ourData, reinterpret_cast<const void*>(game::kDataBegin), game::kDataBytes);
    std::memcpy(game::g_ourRdata, reinterpret_cast<const void*>(game::kRdataBegin), game::kRdataBytes);
    return true;
#else
    return false;
#endif
}

}  // namespace s3re::host

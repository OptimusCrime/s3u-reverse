#pragma once

// Our copies of S3.EXE's .data and .rdata (host/our_data.cpp, game/global_access.h).

namespace s3re::host {

// Direct build: copies S3.EXE's .data and .rdata (in place at their
// addresses, from the image data, imports resolved) into g_ourData and
// g_ourRdata and returns true. Otherwise does nothing.
bool CopyOurData();

}  // namespace s3re::host

#pragma once

// Our copy of S3.EXE's .data (host/our_data.cpp, game/global_access.h).

namespace s3re::host {

// Direct build: copies S3.EXE's .data (in place at its address, from the
// image data) into g_ourData and returns true. Otherwise does nothing.
bool CopyOurData();

}  // namespace s3re::host

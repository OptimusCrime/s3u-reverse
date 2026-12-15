#pragma once

#include <cstdint>

// Our copies of S3.EXE's .data and .rdata (host/our_data.cpp, game/global_access.h).

namespace s3re::host {

// Where the host put S3.EXE's image: 0x400000 for the injected-style build
// (S3.EXE itself, or s3re_host.exe's copy at that address); in the direct
// build a block at any address, which the host passes in S3RE_HOST_BLOCK.
std::uintptr_t ImageBase();

// Direct build: copies S3.EXE's .data, .rdata and the data in its code
// section from the image block (imports resolved by the host) into
// g_ourData, g_ourRdata and g_ourCodeData and returns true. Otherwise does
// nothing.
bool CopyOurData();

}  // namespace s3re::host

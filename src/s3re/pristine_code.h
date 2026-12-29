#pragma once

#include <cstddef>
#include <cstdint>

// S3.EXE's code, which the game adds up at its start (Win32::ChecksumModuleCode 0x61b6e0 -> g_buildInfo): the
// sum is its "version", and multiplayer refuses a host with another one. The code itself isn't in our program,
// only its checksum, from the image data file (host/image_data.h).

namespace s3re::pristine {

// Called once at the start: takes the stored checksum (S3RE_HOST_CODE_CHECKSUM, set by host_main.cpp), or, when
// S3.EXE itself was read, a copy of its code section.
void SnapshotGameCode();

// ChecksumBlock's result for a block when only its stored checksum is known
// (the whole code section with seed 0).
bool StoredChecksum(const void* data, std::uint32_t size, std::uint32_t seedXor, std::uint32_t seedSum,
                    std::uint64_t* checksum);

// `bytes` bytes at `live`: the copy's bytes when they lie in the code
// section and the copy exists, otherwise `live` itself.
const void* CodeView(const void* live, std::size_t bytes);

}  // namespace s3re::pristine

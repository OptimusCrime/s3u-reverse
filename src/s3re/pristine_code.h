#pragma once

#include <cstddef>
#include <cstdint>

// A copy of S3.EXE's code section as it was loaded, before any hook was
// installed (pristine_code.cpp). The game checksums its own code at start
// (Win32::ChecksumModuleCode 0x61b6e0 -> g_buildInfo): the hooks' jumps in
// it would give every instance its own "version", and multiplayer refuses a
// host with another version.

namespace s3re::pristine {

// Copies the code section; called once when the DLL loads, before the hooks.
// In the host started from its image data file the code isn't there: the
// file's checksum of it is used instead (S3RE_HOST_CODE_CHECKSUM, set by the
// host; host/image_data.h).
void SnapshotGameCode();

// ChecksumBlock's result for a block when only its stored checksum is known
// (the whole code section with seed 0, in the host from the data file).
bool StoredChecksum(const void* data, std::uint32_t size, std::uint32_t seedXor, std::uint32_t seedSum,
                    std::uint64_t* checksum);

// `bytes` bytes at `live`: the copy's bytes when they lie in the code
// section and the copy exists, otherwise `live` itself.
const void* CodeView(const void* live, std::size_t bytes);

}  // namespace s3re::pristine

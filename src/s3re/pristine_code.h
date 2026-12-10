#pragma once

#include <cstddef>

// A copy of S3.EXE's code section as it was loaded, before any hook was
// installed (pristine_code.cpp). The game checksums its own code at start
// (Win32::ChecksumModuleCode 0x61b6e0 -> g_buildInfo): the hooks' jumps in
// it would give every instance its own "version", and multiplayer refuses a
// host with another version.

namespace s3re::pristine {

// Copies the code section; called once when the DLL loads, before the hooks.
void SnapshotGameCode();

// `bytes` bytes at `live`: the copy's bytes when they lie in the code
// section and the copy exists, otherwise `live` itself.
const void* CodeView(const void* live, std::size_t bytes);

}  // namespace s3re::pristine

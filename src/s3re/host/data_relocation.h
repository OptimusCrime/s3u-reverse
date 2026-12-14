#pragma once

// The pointers stored in our copies of S3.EXE's data (standalone stage 3,
// step 5; host/data_relocation.cpp, tools/data_pointers.py).

#include <cstddef>
#include <cstdint>

namespace s3re::host {

// The S3.EXE addresses of the words of .rdata and .data that hold pointers
// (generated: host/data_pointers.cpp).
const std::uint32_t* DataPointers(std::size_t* count);

// Direct build, after InstallJumps: rewrites those words in our copies
// (g_ourData, g_ourRdata): a data address to our copy of it, a code address
// to the function the host's jump there goes to; our vtable copies' RTTI
// locators too. Otherwise does nothing.
void RelocateOurData();

}  // namespace s3re::host

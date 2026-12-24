#pragma once

// The pointers stored in our variables and constant tables (standalone stage 3,
// step 5; host/data_relocation.cpp, tools/data_pointers.py).

#include <cstddef>
#include <cstdint>

namespace s3re::host {

// The S3.EXE addresses of the words of .rdata and .data that hold pointers
// (generated: host/data_pointers.cpp).
const std::uint32_t* DataPointers(std::size_t* count);

// Direct build, after InstallJumps: rewrites those words in our variables
// and constant tables: a data address to what we have for it, a code address
// to our function. Otherwise does nothing.
// False if something could not be (logged): the program must not go on.
bool RelocateOurData();

}  // namespace s3re::host

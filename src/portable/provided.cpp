// Whether something of ours stands for an address of S3.EXE.

#include "host/host_mode.h"

#include <cstdint>

namespace s3re::host {

// An address of S3.EXE's code is a function we have none for.
bool Provided(std::uintptr_t address) {
    constexpr std::uintptr_t kCodeStart = 0x00401000;  // raw-ok: the bounds of .text, not a function
    constexpr std::uintptr_t kCodeEnd = 0x00655000;    // raw-ok: the same
    return address < kCodeStart || address >= kCodeEnd;
}
}  // namespace s3re::host

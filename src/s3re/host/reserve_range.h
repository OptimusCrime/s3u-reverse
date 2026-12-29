#pragma once

// The guard (docs/history/standalone_plan.md, stage 3 step 6):
// S3.EXE's address range 0x400000..0x7ed000 stays inaccessible while
// s3re.exe runs, so that any use of an original address faults at once.
// Windows puts heaps and stacks at low addresses before a program's own
// code runs, so whoever starts s3re.exe (a check script's launcher, or s3re.exe
// itself when started by hand) creates it suspended and reserves the range in it.

#include <windows.h>

#include <cstdint>

namespace s3re::host {

inline constexpr std::uintptr_t kGuardBegin = 0x00400000;  // raw-ok: S3.EXE's image base
inline constexpr std::size_t kGuardBytes = 0x003f0000;     // raw-ok: its SizeOfImage 0x3ed000, in whole 64 KB steps

// In the parent: reserves the range in the new process (created suspended).
inline bool ReserveGuardRange(HANDLE process) {
    return VirtualAllocEx(process, reinterpret_cast<void*>(kGuardBegin), kGuardBytes, MEM_RESERVE, PAGE_NOACCESS) !=
           nullptr;
}

// In the process itself: whether nothing is in the range.
inline bool GuardRangeIsReserved() {
    MEMORY_BASIC_INFORMATION info{};
    return VirtualQuery(reinterpret_cast<const void*>(kGuardBegin), &info, sizeof(info)) != 0 &&
           info.State == MEM_RESERVE && info.AllocationBase == reinterpret_cast<void*>(kGuardBegin) &&
           info.RegionSize == kGuardBytes;
}

}  // namespace s3re::host

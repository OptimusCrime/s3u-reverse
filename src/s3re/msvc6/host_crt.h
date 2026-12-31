#pragma once

// Shared pieces of the host versions of S3.EXE's C runtime (stage 1 of
// docs/history/standalone_plan.md, "The host's C runtime"; S3RE_HOST_CRT in
// host/host_mode.h). The host versions are built on today's C runtime and
// Win32; none of them touches the original C runtime's own state (its heap
// handle, TLS slot, file table, locks), which the host never sets up. The
// static data the original reads and writes as plain variables (the
// locale and multi-byte tables, the error texts) is used in place.
//
// Files: host_crt_heap.cpp, host_crt_threads.cpp (per-thread data, errno),
// host_crt_misc.cpp (runtime errors), host_crt_locale.cpp,
// host_crt_stdio.cpp, host_crt_time.cpp, host_crt_files.cpp.

#include "msvc6/crt_thread_data.h"

#include <cstdint>

namespace s3re::msvc6::host_crt {

// The host heap (host_crt_heap.cpp): what malloc (0x621784, new mode 0),
// calloc and free give the game; also the per-thread buffers below.
void* Allocate(std::uint32_t size);
void* AllocateZeroed(std::uint32_t count, std::uint32_t size);
void Release(void* block);

// The calling thread's data block (the host's _getptd, host_crt_threads.cpp).
ThreadData* CurrentThreadData();

// errno and _doserrno of the calling thread (_dosmaperr 0x6254ba maps a
// Win32 error the way the original does).
void SetErrno(std::int32_t value);
void MapOsError(std::uint32_t osError);

// errno values of the MSVC 6 C runtime.
inline constexpr std::int32_t kErrnoNoEntry = 2;           // ENOENT
inline constexpr std::int32_t kErrnoNoMemory = 12;         // ENOMEM
inline constexpr std::int32_t kErrnoAccess = 13;           // EACCES
inline constexpr std::int32_t kErrnoInvalid = 22;          // EINVAL
inline constexpr std::int32_t kErrnoIllegalSequence = 42;  // EILSEQ

// _NMSG_WRITE 0x62a103: shows the runtime error `code` (R60xx) the way
// the original reports it (a message box here); host_crt_misc.cpp.
void ReportRuntimeError(std::int32_t code);
// _amsg_exit 0x621cce: the report, then _exit(255). Does not return.
[[noreturn]] void RuntimeErrorExit(std::int32_t code);

// Runtime error codes (_RT_*).
inline constexpr std::int32_t kRuntimeErrorAbort = 10;        // R6010 abnormal program termination
inline constexpr std::int32_t kRuntimeErrorThread = 16;       // R6016 not enough space for thread data
inline constexpr std::int32_t kRuntimeErrorPureVirtual = 25;  // R6025 pure virtual function call

// __exit 0x61f0a8 (host/host_mode.cpp): the terminators, then ExitProcess.
[[noreturn]] void QuickExit(std::int32_t code);

}  // namespace s3re::msvc6::host_crt

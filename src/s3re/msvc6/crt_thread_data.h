#pragma once
// The MSVC 6.0 C runtime's per-thread data block (_tiddata, 0x74 bytes):
// reached through _getptd (0x0062293a, TlsGetValue; allocated with calloc
// and initialized on a thread's first use by _initptd 0x622927: holdrand 1,
// the exception-action table at +0x50; thread id, and handle -1, by
// _getptd / _beginthreadex 0x62279a). The host's _getptd
// (msvc6/host_crt_threads.cpp) provides blocks of the same layout.

#include "game/call.h"

#include <cstddef>
#include <cstdint>

namespace s3re { struct ExceptionPointers; }  // system/exceptions.h
namespace s3re::msvc6 { struct Msvc6Tm; }

namespace s3re::msvc6 {

// Turns a Windows exception into a C++ one (_set_se_translator).
// A thread's function, as _beginthreadex takes it.
using ThreadFunction = std::uint32_t(__stdcall*)(void* argument);

using SeTranslatorFn = void(__cdecl*)(std::uint32_t code, ExceptionPointers* pointers);

struct ThreadData {
    std::uint32_t threadId;          // +0x00 _tid
    std::uint32_t threadHandle;      // +0x04 _thandle (-1: not known)
    std::int32_t errnoValue;         // +0x08 errno
    std::uint32_t osErrno;           // +0x0c _doserrno
    std::uint32_t fpds;              // +0x10
    std::uint32_t holdrand;          // +0x14: rand's state
    char* token;                     // +0x18 strtok
    void* wideToken;                 // +0x1c
    void* mbToken;                   // +0x20
    char* errorMessage;              // +0x24 strerror's buffer
    char* nameBuffer0;               // +0x28 tmpnam
    void* wideNameBuffer0;           // +0x2c
    char* nameBuffer1;               // +0x30 tmpfile
    void* wideNameBuffer1;           // +0x34
    char* asctimeBuffer;             // +0x38 asctime's 26 bytes
    void* wideAsctimeBuffer;         // +0x3c
    Msvc6Tm* gmtimeBuffer;              // +0x40 gmtime / localtime's struct tm
    char* convertBuffer;             // +0x44 ecvt / fcvt
    ThreadFunction startAddress;     // +0x48 _beginthreadex's function
    void* startArgument;             // +0x4c and its argument
    const void* exceptionActions;    // +0x50 _XcptActTab or a thread's copy
    void* exceptionPointers;         // +0x54
    std::int32_t fpeCode;            // +0x58
    std::uint32_t unknown5c;         // +0x5c
    void(__cdecl* terminateHandler)();         // +0x60 set_terminate
    void* unexpectedHandler;         // +0x64 set_unexpected
    SeTranslatorFn translator;       // +0x68: _set_se_translator's function
    void* currentException;          // +0x6c
    void* currentContext;            // +0x70
};
static_assert(offsetof(ThreadData, holdrand) == 0x14);
static_assert(sizeof(void*) != 4 || offsetof(ThreadData, asctimeBuffer) == 0x38);
static_assert(sizeof(void*) != 4 || offsetof(ThreadData, gmtimeBuffer) == 0x40);
static_assert(sizeof(void*) != 4 || offsetof(ThreadData, startAddress) == 0x48);
static_assert(sizeof(void*) != 4 || offsetof(ThreadData, exceptionActions) == 0x50);
static_assert(sizeof(void*) != 4 || offsetof(ThreadData, terminateHandler) == 0x60);
static_assert(sizeof(void*) != 4 || offsetof(ThreadData, translator) == 0x68);
static_assert(sizeof(void*) != 4 || sizeof(ThreadData) == 0x74);

using GetPtdFn = ThreadData*(__cdecl*)();

// Our replacement (S3RE_CALL, game/call.h; msvc6/host_crt_threads.cpp, the
// host's _getptd).
ThreadData* __cdecl HostCrt_GetPtd();
inline const auto CrtGetPtd = S3RE_CALL(0x0062293a, HostCrt_GetPtd);  // _getptd

}  // namespace s3re::msvc6

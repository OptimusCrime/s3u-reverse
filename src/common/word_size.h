#pragma once

// S3RE_64BIT(): 1 in a 64-bit build, 0 in a 32-bit one, on every system (_WIN64 exists only on Windows).
//
//     #if S3RE_64BIT()
//
// With the brackets it is an error in a file that forgot this header; a plain name would silently
// count as 0. (Microsoft's compiler only warns, C4067, so CMakeLists.txt makes that warning an error.)
// tools/windows_names.py --check finds the other mistakes.
//
// Not the right question where the code depends on Windows or on Microsoft's compiler: that is
// S3RE_PORTABLE (the program without Windows) or _WIN32.

#include <stdint.h>

#if UINTPTR_MAX == 0xffffffffffffffff
#define S3RE_64BIT() 1
#elif UINTPTR_MAX == 0xffffffff
#define S3RE_64BIT() 0
#else
#error "neither a 32-bit nor a 64-bit system"
#endif

static_assert(sizeof(void*) == (S3RE_64BIT() ? 8 : 4));

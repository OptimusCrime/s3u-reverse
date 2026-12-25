#pragma once
// Microsoft's C library has a <process.h>; elsewhere it is empty so far.
#ifdef _WIN32
#include_next <process.h>
#endif

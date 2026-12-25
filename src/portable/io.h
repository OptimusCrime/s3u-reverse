#pragma once
// Microsoft's C library has a <io.h>; elsewhere it is empty so far.
#ifdef _WIN32
#include_next <io.h>
#endif

#pragma once
// Microsoft's C library has a <share.h>; elsewhere it is empty so far.
#ifdef _WIN32
#include_next <share.h>
#endif

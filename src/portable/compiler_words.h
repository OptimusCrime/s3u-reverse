#pragma once

// Microsoft's words in the declarations of the game code, for a compiler that doesn't have them. A build
// for another system puts this file in front of every source file (`-include`); nothing on Windows includes it,
// except `python tools/portable_abi.py --extensions`, which checks that nothing else is needed.

#define __forceinline inline __attribute__((always_inline))

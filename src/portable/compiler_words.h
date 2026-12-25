#pragma once

// Microsoft's words in the declarations of the game code, for a compiler that doesn't have them. A build
// for another system puts this file in front of every source file (`-include`); nothing on Windows includes it,
// except `python tools/portable_abi.py --extensions`, which checks that nothing else is needed.
//
// The calling conventions say how S3.EXE's functions take their arguments. Only the 32-bit builds
// depend on them (hooks.h); every 64-bit system has one convention, so there they mean nothing.

#define __cdecl
#define __fastcall
#define __stdcall
#define __thiscall
#define __vectorcall

#define __forceinline inline __attribute__((always_inline))

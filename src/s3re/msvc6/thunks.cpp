// The in-process tests of the generated this-adjusting thunks
// (thunks_vtordisp.cpp, thunks_adjustor.cpp; what they are: thunks.h).
//
// A thunk only moves ECX and jumps on, so the test points its target at a
// recorder: for each thunk, the first 5 bytes of the target are
// temporarily replaced by a jump to Recorder (the target's own Detours
// hook, if any, is saved and put back), then the original thunk (its
// Detours trampoline) and ours are called with the same ECX, EDX, three
// stack arguments, from the same call site. Recorder writes down ECX, EDX,
// ESP (relative to the calling frame), the return address and the stack
// arguments it sees, returns a constant and pops the arguments like a
// thiscall function. Both records
// must be equal, and ECX must be this - [this-K] + adjustment as the
// thunk's bytes say. The tests run before the game starts its threads, so
// nothing else runs the patched target meanwhile.

#include "msvc6/thunks.h"

#include <cstring>

namespace s3re::msvc6 {

}  // namespace s3re::msvc6

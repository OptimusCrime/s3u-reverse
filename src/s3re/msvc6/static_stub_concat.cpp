// The initializers of `static std::string name = left + "text";` that
// wip/logic-r4 had not done (it did the 117 of 0x4c0000..0x560000,
// static_string_inits.cpp, whose shared body ConcatInit these use too).
// What each helper does: msvc6/static_stubs.h.
// Every line: the stub's address in the hook; the operands are its
// instructions' (raw-ok: S3.EXE data and code addresses of the stub).

#include "game/call.h"
#include "game/global_access.h"
#include "hooks.h"
#include "msvc6/static_stub_decls.h"
#include "msvc6/static_stubs.h"

#include <cstdint>

namespace s3re::msvc6 {

// Purpose (each): Builds one global std::string by concatenating another
// global string and a literal at program start.
void __cdecl StaticInit_7a7808() { ConcatInit(S3RE_DATA(0x7a7808), S3RE_DATA(0x7a7838), S3RE_DATA(0x695a10)); }  // raw-ok  // "\\Patches"
S3RE_HOOK(0x00403ce0, StaticInit_7a7808, VoidStubFn, Original_StaticInit_7a7808, StaticInit_7a7808);
void __cdecl StaticInit_7a7fb8() { ConcatInit(S3RE_DATA(0x7a7fb8), S3RE_DATA(0x7a7fc8), S3RE_DATA(0x6959f4)); }  // raw-ok  // "\\General"
S3RE_HOOK(0x0040bb40, StaticInit_7a7fb8, VoidStubFn, Original_StaticInit_7a7fb8, StaticInit_7a7fb8);
void __cdecl StaticInit_7a7fa8() { ConcatInit(S3RE_DATA(0x7a7fa8), S3RE_DATA(0x7a7fc8), S3RE_DATA(0x695a00)); }  // raw-ok  // "\\Index Server"
S3RE_HOOK(0x0040bca0, StaticInit_7a7fa8, VoidStubFn, Original_StaticInit_7a7fa8, StaticInit_7a7fa8);
void __cdecl StaticInit_7a91b8() { ConcatInit(S3RE_DATA(0x7a91b8), S3RE_DATA(0x7a91e8), S3RE_DATA(0x695a10)); }  // raw-ok  // "\\Patches"
S3RE_HOOK(0x004643c0, StaticInit_7a91b8, VoidStubFn, Original_StaticInit_7a91b8, StaticInit_7a91b8);

}  // namespace s3re::msvc6

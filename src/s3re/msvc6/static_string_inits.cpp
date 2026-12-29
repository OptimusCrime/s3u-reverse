// The static initializers `static std::string name = base + "\\Text";` of
// the object files in 0x4c0000..0x560000 (compiler code; each object file
// has its own copy of the registry path strings: a base path string plus
// "\General", "\Index Server", "\Patches", ...). All of them have the same
// 94 instructions (found by comparing their code with the constants
// masked); only the three addresses differ, listed below with the text.
// Each runs once at program start from the CRT's _initterm; its destructor
// is registered by the StaticDtorReg_ function after it.
//
// StaticInit_<dest> (cdecl, no arguments): temp = left + text
//   (std::string::operator+(const string&, const char*) 0x401c70); the
//   destination string is default-constructed (allocator byte, then ptr,
//   len, res = 0; the old contents are not freed) and assigned temp
//   (assign(temp, 0, npos) 0x401d60: it shares temp's buffer); then temp's
//   destructor (inlined: erase(0, npos) with its _Split, then _Tidy(true);
//   ours calls ~string 0x401b60, the same steps).
// Known difference: the destination's allocator byte is an uninitialized
// stack byte of the original's frame; ours is 0 (the allocator is empty;
// docs/reimplementation_notes.md, case b). The emulator specs ignore it.

#include "game/call.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/static_stubs.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {

// The body all of them share (also used by the 183 more of them in
// static_stub_concat.cpp, stubs-r5).
void ConcatInit(std::uintptr_t destination, std::uintptr_t left, std::uintptr_t text) {
    String temp;
    Join(&temp, reinterpret_cast<const String*>(left), reinterpret_cast<const char*>(text));
    auto* const dest = reinterpret_cast<String*>(destination);
    dest->allocator = 0;  // (an uninitialized stack byte in the original)
    dest->ptr = nullptr;
    dest->len = 0;
    dest->res = 0;
    String_AssignSubstr(dest, nullptr, &temp, 0, game::g_stringNpos);
    String_Destroy(&temp, nullptr);
}

using StaticInitFn = void(__cdecl*)();

// Purpose (each): Initializes one of the game's static path strings (a
// registry key path) at program start. (destination, base string, text;
// raw-ok: the initializers' own data addresses.)

}  // namespace s3re::msvc6

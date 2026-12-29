// The initializer-table entries of globals with a destructor: `call init;
// jmp reg`. The compiler emits one per global and puts its address into the
// table; init constructs the global, reg registers its destructor stub with
// atexit.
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

// Purpose (each): Runs one global's initializer at program start and
// registers its destructor (an entry of the CRT initializer table
// __xc_a..__xc_z).
std::uint32_t __cdecl StaticInitEntry_7a7838() { return CallThenJump(CallAddress(&StaticInit_7a7838), CallAddress(&StaticDtorReg_7a7838)); }  // raw-ok
S3RE_HOOK(0x004039c0, StaticInitEntry_7a7838, StubFn, Original_StaticInitEntry_7a7838, StaticInitEntry_7a7838);
std::uint32_t __cdecl StaticInitEntry_7a7808() { return CallThenJump(CallAddress(&StaticInit_7a7808), CallAddress(&StaticDtorReg_7a7808)); }  // raw-ok
S3RE_HOOK(0x00403cd0, StaticInitEntry_7a7808, StubFn, Original_StaticInitEntry_7a7808, StaticInitEntry_7a7808);
std::uint32_t __cdecl StaticInitEntry_7a7798() { return CallThenJump(CallAddress(&StaticInit_7a7798), CallAddress(&StaticDtorReg_7a7798)); }  // raw-ok
S3RE_HOOK(0x00404010, StaticInitEntry_7a7798, StubFn, Original_StaticInitEntry_7a7798, StaticInitEntry_7a7798);
std::uint32_t __cdecl StaticInitEntry_7a7788() { return CallThenJump(CallAddress(&StaticInit_7a7788), CallAddress(&StaticDtorReg_7a7788)); }  // raw-ok
S3RE_HOOK(0x00404060, StaticInitEntry_7a7788, StubFn, Original_StaticInitEntry_7a7788, StaticInitEntry_7a7788);
std::uint32_t __cdecl StaticInitEntry_7a7778() { return CallThenJump(CallAddress(&StaticInit_7a7778), CallAddress(&StaticDtorReg_7a7778)); }  // raw-ok
S3RE_HOOK(0x004040b0, StaticInitEntry_7a7778, StubFn, Original_StaticInitEntry_7a7778, StaticInitEntry_7a7778);
std::uint32_t __cdecl StaticInitEntry_7a7768() { return CallThenJump(CallAddress(&StaticInit_7a7768), CallAddress(&StaticDtorReg_7a7768)); }  // raw-ok
S3RE_HOOK(0x00404100, StaticInitEntry_7a7768, StubFn, Original_StaticInitEntry_7a7768, StaticInitEntry_7a7768);
std::uint32_t __cdecl StaticInitEntry_7a7758() { return CallThenJump(CallAddress(&StaticInit_7a7758), CallAddress(&StaticDtorReg_7a7758)); }  // raw-ok
S3RE_HOOK(0x00404150, StaticInitEntry_7a7758, StubFn, Original_StaticInitEntry_7a7758, StaticInitEntry_7a7758);
std::uint32_t __cdecl StaticInitEntry_7a7748() { return CallThenJump(CallAddress(&StaticInit_7a7748), CallAddress(&StaticDtorReg_7a7748)); }  // raw-ok
S3RE_HOOK(0x004041a0, StaticInitEntry_7a7748, StubFn, Original_StaticInitEntry_7a7748, StaticInitEntry_7a7748);
std::uint32_t __cdecl StaticInitEntry_7a7738() { return CallThenJump(CallAddress(&StaticInit_7a7738), CallAddress(&StaticDtorReg_7a7738)); }  // raw-ok
S3RE_HOOK(0x004041f0, StaticInitEntry_7a7738, StubFn, Original_StaticInitEntry_7a7738, StaticInitEntry_7a7738);
std::uint32_t __cdecl StaticInitEntry_7a7728() { return CallThenJump(CallAddress(&StaticInit_7a7728), CallAddress(&StaticDtorReg_7a7728)); }  // raw-ok
S3RE_HOOK(0x00404240, StaticInitEntry_7a7728, StubFn, Original_StaticInitEntry_7a7728, StaticInitEntry_7a7728);
std::uint32_t __cdecl StaticInitEntry_7a7718() { return CallThenJump(CallAddress(&StaticInit_7a7718), CallAddress(&StaticDtorReg_7a7718)); }  // raw-ok
S3RE_HOOK(0x00404290, StaticInitEntry_7a7718, StubFn, Original_StaticInitEntry_7a7718, StaticInitEntry_7a7718);
std::uint32_t __cdecl StaticInitEntry_7a7708() { return CallThenJump(CallAddress(&StaticInit_7a7708), CallAddress(&StaticDtorReg_7a7708)); }  // raw-ok
S3RE_HOOK(0x004042e0, StaticInitEntry_7a7708, StubFn, Original_StaticInitEntry_7a7708, StaticInitEntry_7a7708);
std::uint32_t __cdecl StaticInitEntry_7a7870() { return CallThenJump(CallAddress(&StaticInit_7a7870), CallAddress(&StaticDtorReg_7a7870)); }  // raw-ok
S3RE_HOOK(0x0040b3a0, StaticInitEntry_7a7870, StubFn, Original_StaticInitEntry_7a7870, StaticInitEntry_7a7870);
std::uint32_t __cdecl StaticInitEntry_7a7fc8() { return CallThenJump(CallAddress(&StaticInit_7a7fc8), CallAddress(&StaticDtorReg_7a7fc8)); }  // raw-ok
S3RE_HOOK(0x0040bae0, StaticInitEntry_7a7fc8, StubFn, Original_StaticInitEntry_7a7fc8, StaticInitEntry_7a7fc8);
std::uint32_t __cdecl StaticInitEntry_7a7fb8() { return CallThenJump(CallAddress(&StaticInit_7a7fb8), CallAddress(&StaticDtorReg_7a7fb8)); }  // raw-ok
S3RE_HOOK(0x0040bb30, StaticInitEntry_7a7fb8, StubFn, Original_StaticInitEntry_7a7fb8, StaticInitEntry_7a7fb8);
std::uint32_t __cdecl StaticInitEntry_7a7fa8() { return CallThenJump(CallAddress(&StaticInit_7a7fa8), CallAddress(&StaticDtorReg_7a7fa8)); }  // raw-ok
S3RE_HOOK(0x0040bc90, StaticInitEntry_7a7fa8, StubFn, Original_StaticInitEntry_7a7fa8, StaticInitEntry_7a7fa8);
std::uint32_t __cdecl StaticInitEntry_7a7f88() { return CallThenJump(CallAddress(&StaticInit_7a7f88), CallAddress(&StaticDtorReg_7a7f88)); }  // raw-ok
S3RE_HOOK(0x0040bf50, StaticInitEntry_7a7f88, StubFn, Original_StaticInitEntry_7a7f88, StaticInitEntry_7a7f88);
std::uint32_t __cdecl StaticInitEntry_7a7f78() { return CallThenJump(CallAddress(&StaticInit_7a7f78), CallAddress(&StaticDtorReg_7a7f78)); }  // raw-ok
S3RE_HOOK(0x0040bfa0, StaticInitEntry_7a7f78, StubFn, Original_StaticInitEntry_7a7f78, StaticInitEntry_7a7f78);
std::uint32_t __cdecl StaticInitEntry_7a7f68() { return CallThenJump(CallAddress(&StaticInit_7a7f68), CallAddress(&StaticDtorReg_7a7f68)); }  // raw-ok
S3RE_HOOK(0x0040bff0, StaticInitEntry_7a7f68, StubFn, Original_StaticInitEntry_7a7f68, StaticInitEntry_7a7f68);
std::uint32_t __cdecl StaticInitEntry_7a7f58() { return CallThenJump(CallAddress(&StaticInit_7a7f58), CallAddress(&StaticDtorReg_7a7f58)); }  // raw-ok
S3RE_HOOK(0x0040c040, StaticInitEntry_7a7f58, StubFn, Original_StaticInitEntry_7a7f58, StaticInitEntry_7a7f58);
std::uint32_t __cdecl StaticInitEntry_7a7f48() { return CallThenJump(CallAddress(&StaticInit_7a7f48), CallAddress(&StaticDtorReg_7a7f48)); }  // raw-ok
S3RE_HOOK(0x0040c090, StaticInitEntry_7a7f48, StubFn, Original_StaticInitEntry_7a7f48, StaticInitEntry_7a7f48);
std::uint32_t __cdecl StaticInitEntry_7a7e68() { return CallThenJump(CallAddress(&StaticInit_7a7e68), CallAddress(&StaticDtorReg_7a7e68)); }  // raw-ok
S3RE_HOOK(0x0040c4f0, StaticInitEntry_7a7e68, StubFn, Original_StaticInitEntry_7a7e68, StaticInitEntry_7a7e68);
std::uint32_t __cdecl StaticInitEntry_7a7e58() { return CallThenJump(CallAddress(&StaticInit_7a7e58), CallAddress(&StaticDtorReg_7a7e58)); }  // raw-ok
S3RE_HOOK(0x0040c540, StaticInitEntry_7a7e58, StubFn, Original_StaticInitEntry_7a7e58, StaticInitEntry_7a7e58);
std::uint32_t __cdecl StaticInitEntry_7a7e48() { return CallThenJump(CallAddress(&StaticInit_7a7e48), CallAddress(&StaticDtorReg_7a7e48)); }  // raw-ok
S3RE_HOOK(0x0040c590, StaticInitEntry_7a7e48, StubFn, Original_StaticInitEntry_7a7e48, StaticInitEntry_7a7e48);
std::uint32_t __cdecl StaticInitEntry_7a7e38() { return CallThenJump(CallAddress(&StaticInit_7a7e38), CallAddress(&StaticDtorReg_7a7e38)); }  // raw-ok
S3RE_HOOK(0x0040c5e0, StaticInitEntry_7a7e38, StubFn, Original_StaticInitEntry_7a7e38, StaticInitEntry_7a7e38);
std::uint32_t __cdecl StaticInitEntry_7a7e28() { return CallThenJump(CallAddress(&StaticInit_7a7e28), CallAddress(&StaticDtorReg_7a7e28)); }  // raw-ok
S3RE_HOOK(0x0040c630, StaticInitEntry_7a7e28, StubFn, Original_StaticInitEntry_7a7e28, StaticInitEntry_7a7e28);
std::uint32_t __cdecl StaticInitEntry_7a7e18() { return CallThenJump(CallAddress(&StaticInit_7a7e18), CallAddress(&StaticDtorReg_7a7e18)); }  // raw-ok
S3RE_HOOK(0x0040c680, StaticInitEntry_7a7e18, StubFn, Original_StaticInitEntry_7a7e18, StaticInitEntry_7a7e18);
std::uint32_t __cdecl StaticInitEntry_7a7e08() { return CallThenJump(CallAddress(&StaticInit_7a7e08), CallAddress(&StaticDtorReg_7a7e08)); }  // raw-ok
S3RE_HOOK(0x0040c6d0, StaticInitEntry_7a7e08, StubFn, Original_StaticInitEntry_7a7e08, StaticInitEntry_7a7e08);
std::uint32_t __cdecl StaticInitEntry_7a7df8() { return CallThenJump(CallAddress(&StaticInit_7a7df8), CallAddress(&StaticDtorReg_7a7df8)); }  // raw-ok
S3RE_HOOK(0x0040c720, StaticInitEntry_7a7df8, StubFn, Original_StaticInitEntry_7a7df8, StaticInitEntry_7a7df8);
std::uint32_t __cdecl StaticInitEntry_7a7de8() { return CallThenJump(CallAddress(&StaticInit_7a7de8), CallAddress(&StaticDtorReg_7a7de8)); }  // raw-ok
S3RE_HOOK(0x0040c770, StaticInitEntry_7a7de8, StubFn, Original_StaticInitEntry_7a7de8, StaticInitEntry_7a7de8);
std::uint32_t __cdecl StaticInitEntry_7a7dd8() { return CallThenJump(CallAddress(&StaticInit_7a7dd8), CallAddress(&StaticDtorReg_7a7dd8)); }  // raw-ok
S3RE_HOOK(0x0040c7c0, StaticInitEntry_7a7dd8, StubFn, Original_StaticInitEntry_7a7dd8, StaticInitEntry_7a7dd8);
std::uint32_t __cdecl StaticInitEntry_7a7dc8() { return CallThenJump(CallAddress(&StaticInit_7a7dc8), CallAddress(&StaticDtorReg_7a7dc8)); }  // raw-ok
S3RE_HOOK(0x0040c810, StaticInitEntry_7a7dc8, StubFn, Original_StaticInitEntry_7a7dc8, StaticInitEntry_7a7dc8);
std::uint32_t __cdecl StaticInitEntry_7a7db8() { return CallThenJump(CallAddress(&StaticInit_7a7db8), CallAddress(&StaticDtorReg_7a7db8)); }  // raw-ok
S3RE_HOOK(0x0040c860, StaticInitEntry_7a7db8, StubFn, Original_StaticInitEntry_7a7db8, StaticInitEntry_7a7db8);
std::uint32_t __cdecl StaticInitEntry_7a7da8() { return CallThenJump(CallAddress(&StaticInit_7a7da8), CallAddress(&StaticDtorReg_7a7da8)); }  // raw-ok
S3RE_HOOK(0x0040c8b0, StaticInitEntry_7a7da8, StubFn, Original_StaticInitEntry_7a7da8, StaticInitEntry_7a7da8);
std::uint32_t __cdecl StaticInitEntry_7a7d98() { return CallThenJump(CallAddress(&StaticInit_7a7d98), CallAddress(&StaticDtorReg_7a7d98)); }  // raw-ok
S3RE_HOOK(0x0040c900, StaticInitEntry_7a7d98, StubFn, Original_StaticInitEntry_7a7d98, StaticInitEntry_7a7d98);
std::uint32_t __cdecl StaticInitEntry_7a7d88() { return CallThenJump(CallAddress(&StaticInit_7a7d88), CallAddress(&StaticDtorReg_7a7d88)); }  // raw-ok
S3RE_HOOK(0x0040c950, StaticInitEntry_7a7d88, StubFn, Original_StaticInitEntry_7a7d88, StaticInitEntry_7a7d88);
std::uint32_t __cdecl StaticInitEntry_7a7d78() { return CallThenJump(CallAddress(&StaticInit_7a7d78), CallAddress(&StaticDtorReg_7a7d78)); }  // raw-ok
S3RE_HOOK(0x0040c9a0, StaticInitEntry_7a7d78, StubFn, Original_StaticInitEntry_7a7d78, StaticInitEntry_7a7d78);
std::uint32_t __cdecl StaticInitEntry_7a7d68() { return CallThenJump(CallAddress(&StaticInit_7a7d68), CallAddress(&StaticDtorReg_7a7d68)); }  // raw-ok
S3RE_HOOK(0x0040c9f0, StaticInitEntry_7a7d68, StubFn, Original_StaticInitEntry_7a7d68, StaticInitEntry_7a7d68);
std::uint32_t __cdecl StaticInitEntry_7a7d58() { return CallThenJump(CallAddress(&StaticInit_7a7d58), CallAddress(&StaticDtorReg_7a7d58)); }  // raw-ok
S3RE_HOOK(0x0040ca40, StaticInitEntry_7a7d58, StubFn, Original_StaticInitEntry_7a7d58, StaticInitEntry_7a7d58);
std::uint32_t __cdecl StaticInitEntry_7a7d48() { return CallThenJump(CallAddress(&StaticInit_7a7d48), CallAddress(&StaticDtorReg_7a7d48)); }  // raw-ok
S3RE_HOOK(0x0040ca90, StaticInitEntry_7a7d48, StubFn, Original_StaticInitEntry_7a7d48, StaticInitEntry_7a7d48);
std::uint32_t __cdecl StaticInitEntry_7a7d38() { return CallThenJump(CallAddress(&StaticInit_7a7d38), CallAddress(&StaticDtorReg_7a7d38)); }  // raw-ok
S3RE_HOOK(0x0040cae0, StaticInitEntry_7a7d38, StubFn, Original_StaticInitEntry_7a7d38, StaticInitEntry_7a7d38);
std::uint32_t __cdecl StaticInitEntry_7a7d28() { return CallThenJump(CallAddress(&StaticInit_7a7d28), CallAddress(&StaticDtorReg_7a7d28)); }  // raw-ok
S3RE_HOOK(0x0040cb30, StaticInitEntry_7a7d28, StubFn, Original_StaticInitEntry_7a7d28, StaticInitEntry_7a7d28);
std::uint32_t __cdecl StaticInitEntry_7a7d18() { return CallThenJump(CallAddress(&StaticInit_7a7d18), CallAddress(&StaticDtorReg_7a7d18)); }  // raw-ok
S3RE_HOOK(0x0040cb80, StaticInitEntry_7a7d18, StubFn, Original_StaticInitEntry_7a7d18, StaticInitEntry_7a7d18);
std::uint32_t __cdecl StaticInitEntry_7a7d08() { return CallThenJump(CallAddress(&StaticInit_7a7d08), CallAddress(&StaticDtorReg_7a7d08)); }  // raw-ok
S3RE_HOOK(0x0040cbd0, StaticInitEntry_7a7d08, StubFn, Original_StaticInitEntry_7a7d08, StaticInitEntry_7a7d08);
std::uint32_t __cdecl StaticInitEntry_7a7cf8() { return CallThenJump(CallAddress(&StaticInit_7a7cf8), CallAddress(&StaticDtorReg_7a7cf8)); }  // raw-ok
S3RE_HOOK(0x0040cc20, StaticInitEntry_7a7cf8, StubFn, Original_StaticInitEntry_7a7cf8, StaticInitEntry_7a7cf8);
std::uint32_t __cdecl StaticInitEntry_7a7ce8() { return CallThenJump(CallAddress(&StaticInit_7a7ce8), CallAddress(&StaticDtorReg_7a7ce8)); }  // raw-ok
S3RE_HOOK(0x0040cc70, StaticInitEntry_7a7ce8, StubFn, Original_StaticInitEntry_7a7ce8, StaticInitEntry_7a7ce8);
std::uint32_t __cdecl StaticInitEntry_7a7cd8() { return CallThenJump(CallAddress(&StaticInit_7a7cd8), CallAddress(&StaticDtorReg_7a7cd8)); }  // raw-ok
S3RE_HOOK(0x0040ccc0, StaticInitEntry_7a7cd8, StubFn, Original_StaticInitEntry_7a7cd8, StaticInitEntry_7a7cd8);
std::uint32_t __cdecl StaticInitEntry_7a7cc8() { return CallThenJump(CallAddress(&StaticInit_7a7cc8), CallAddress(&StaticDtorReg_7a7cc8)); }  // raw-ok
S3RE_HOOK(0x0040cd10, StaticInitEntry_7a7cc8, StubFn, Original_StaticInitEntry_7a7cc8, StaticInitEntry_7a7cc8);
std::uint32_t __cdecl StaticInitEntry_7a7cb8() { return CallThenJump(CallAddress(&StaticInit_7a7cb8), CallAddress(&StaticDtorReg_7a7cb8)); }  // raw-ok
S3RE_HOOK(0x0040cd60, StaticInitEntry_7a7cb8, StubFn, Original_StaticInitEntry_7a7cb8, StaticInitEntry_7a7cb8);
std::uint32_t __cdecl StaticInitEntry_7a7ca8() { return CallThenJump(CallAddress(&StaticInit_7a7ca8), CallAddress(&StaticDtorReg_7a7ca8)); }  // raw-ok
S3RE_HOOK(0x0040cdb0, StaticInitEntry_7a7ca8, StubFn, Original_StaticInitEntry_7a7ca8, StaticInitEntry_7a7ca8);
std::uint32_t __cdecl StaticInitEntry_7a7c98() { return CallThenJump(CallAddress(&StaticInit_7a7c98), CallAddress(&StaticDtorReg_7a7c98)); }  // raw-ok
S3RE_HOOK(0x0040ce00, StaticInitEntry_7a7c98, StubFn, Original_StaticInitEntry_7a7c98, StaticInitEntry_7a7c98);
std::uint32_t __cdecl StaticInitEntry_7a7c80() { return CallThenJump(CallAddress(&StaticInit_7a7c80), CallAddress(&StaticDtorReg_7a7c80)); }  // raw-ok
S3RE_HOOK(0x0040ce50, StaticInitEntry_7a7c80, StubFn, Original_StaticInitEntry_7a7c80, StaticInitEntry_7a7c80);
std::uint32_t __cdecl StaticInitEntry_7a7af0() { return CallThenJump(CallAddress(&StaticInit_7a7af0), CallAddress(&StaticDtorReg_7a7af0)); }  // raw-ok
S3RE_HOOK(0x0040ce90, StaticInitEntry_7a7af0, StubFn, Original_StaticInitEntry_7a7af0, StaticInitEntry_7a7af0);
std::uint32_t __cdecl StaticInitEntry_7a7a18() { return CallThenJump(CallAddress(&StaticInit_7a7a18), CallAddress(&StaticDtorReg_7a7a18)); }  // raw-ok
S3RE_HOOK(0x0040ced0, StaticInitEntry_7a7a18, StubFn, Original_StaticInitEntry_7a7a18, StaticInitEntry_7a7a18);
std::uint32_t __cdecl StaticInitEntry_7a7a00() { return CallThenJump(CallAddress(&StaticInit_7a7a00), CallAddress(&StaticDtorReg_7a7a00)); }  // raw-ok
S3RE_HOOK(0x0040d0a0, StaticInitEntry_7a7a00, StubFn, Original_StaticInitEntry_7a7a00, StaticInitEntry_7a7a00);
std::uint32_t __cdecl StaticInitEntry_7a8048() { return CallThenJump(CallAddress(&StaticInit_7a8048), CallAddress(&AtexitReg_4155e0)); }  // raw-ok
S3RE_HOOK(0x004155c0, StaticInitEntry_7a8048, StubFn, Original_StaticInitEntry_7a8048, StaticInitEntry_7a8048);
std::uint32_t __cdecl StaticInitEntry_7a8680() { return CallThenJump(CallAddress(&StaticInit_7a8680), CallAddress(&StaticDtorReg_7a8680)); }  // raw-ok
S3RE_HOOK(0x004316e0, StaticInitEntry_7a8680, StubFn, Original_StaticInitEntry_7a8680, StaticInitEntry_7a8680);
std::uint32_t __cdecl StaticInitEntry_7a8f38() { return CallThenJump(CallAddress(&StaticInit_7a8f38), CallAddress(&StaticDtorReg_7a8f38)); }  // raw-ok
S3RE_HOOK(0x0045ee90, StaticInitEntry_7a8f38, StubFn, Original_StaticInitEntry_7a8f38, StaticInitEntry_7a8f38);
std::uint32_t __cdecl StaticInitEntry_7a91e8() { return CallThenJump(CallAddress(&StaticInit_7a91e8), CallAddress(&StaticDtorReg_7a91e8)); }  // raw-ok
S3RE_HOOK(0x004640a0, StaticInitEntry_7a91e8, StubFn, Original_StaticInitEntry_7a91e8, StaticInitEntry_7a91e8);
std::uint32_t __cdecl StaticInitEntry_7a91b8() { return CallThenJump(CallAddress(&StaticInit_7a91b8), CallAddress(&StaticDtorReg_7a91b8)); }  // raw-ok
S3RE_HOOK(0x004643b0, StaticInitEntry_7a91b8, StubFn, Original_StaticInitEntry_7a91b8, StaticInitEntry_7a91b8);
std::uint32_t __cdecl StaticInitEntry_7a9158() { return CallThenJump(CallAddress(&StaticInit_7a9158), CallAddress(&StaticDtorReg_7a9158)); }  // raw-ok
S3RE_HOOK(0x004646a0, StaticInitEntry_7a9158, StubFn, Original_StaticInitEntry_7a9158, StaticInitEntry_7a9158);
std::uint32_t __cdecl StaticInitEntry_7a9148() { return CallThenJump(CallAddress(&StaticInit_7a9148), CallAddress(&StaticDtorReg_7a9148)); }  // raw-ok
S3RE_HOOK(0x004646f0, StaticInitEntry_7a9148, StubFn, Original_StaticInitEntry_7a9148, StaticInitEntry_7a9148);
std::uint32_t __cdecl StaticInitEntry_7a9138() { return CallThenJump(CallAddress(&StaticInit_7a9138), CallAddress(&StaticDtorReg_7a9138)); }  // raw-ok
S3RE_HOOK(0x00464740, StaticInitEntry_7a9138, StubFn, Original_StaticInitEntry_7a9138, StaticInitEntry_7a9138);
std::uint32_t __cdecl StaticInitEntry_7a9108() { return CallThenJump(CallAddress(&StaticInit_7a9108), CallAddress(&StaticDtorReg_7a9108)); }  // raw-ok
S3RE_HOOK(0x00464830, StaticInitEntry_7a9108, StubFn, Original_StaticInitEntry_7a9108, StaticInitEntry_7a9108);
std::uint32_t __cdecl StaticInitEntry_7a9808() { return CallThenJump(CallAddress(&StaticInit_7a9808), CallAddress(&StaticDtorReg_7a9808)); }  // raw-ok
S3RE_HOOK(0x00473380, StaticInitEntry_7a9808, StubFn, Original_StaticInitEntry_7a9808, StaticInitEntry_7a9808);
std::uint32_t __cdecl StaticInitEntry_7a96a8() { return CallThenJump(CallAddress(&StaticInit_7a96a8), CallAddress(&StaticDtorReg_7a96a8)); }  // raw-ok
S3RE_HOOK(0x00473d90, StaticInitEntry_7a96a8, StubFn, Original_StaticInitEntry_7a96a8, StaticInitEntry_7a96a8);
std::uint32_t __cdecl StaticInitEntry_7a9688() { return CallThenJump(CallAddress(&StaticInit_7a9688), CallAddress(&StaticDtorReg_7a9688)); }  // raw-ok
S3RE_HOOK(0x00473e30, StaticInitEntry_7a9688, StubFn, Original_StaticInitEntry_7a9688, StaticInitEntry_7a9688);
std::uint32_t __cdecl StaticInitEntry_7a9678() { return CallThenJump(CallAddress(&StaticInit_7a9678), CallAddress(&StaticDtorReg_7a9678)); }  // raw-ok
S3RE_HOOK(0x00473e80, StaticInitEntry_7a9678, StubFn, Original_StaticInitEntry_7a9678, StaticInitEntry_7a9678);
std::uint32_t __cdecl StaticInitEntry_7a9668() { return CallThenJump(CallAddress(&StaticInit_7a9668), CallAddress(&StaticDtorReg_7a9668)); }  // raw-ok
S3RE_HOOK(0x00473ed0, StaticInitEntry_7a9668, StubFn, Original_StaticInitEntry_7a9668, StaticInitEntry_7a9668);
std::uint32_t __cdecl StaticInitEntry_7a9658() { return CallThenJump(CallAddress(&StaticInit_7a9658), CallAddress(&StaticDtorReg_7a9658)); }  // raw-ok
S3RE_HOOK(0x00473f20, StaticInitEntry_7a9658, StubFn, Original_StaticInitEntry_7a9658, StaticInitEntry_7a9658);
std::uint32_t __cdecl StaticInitEntry_7a9648() { return CallThenJump(CallAddress(&StaticInit_7a9648), CallAddress(&StaticDtorReg_7a9648)); }  // raw-ok
S3RE_HOOK(0x00473f70, StaticInitEntry_7a9648, StubFn, Original_StaticInitEntry_7a9648, StaticInitEntry_7a9648);
std::uint32_t __cdecl StaticInitEntry_at_546940() { return CallThenJump(CallAddress(&StaticInit_7acfa8), CallAddress(&AtexitReg_546970)); }  // raw-ok
S3RE_HOOK(0x00546940, StaticInitEntry_at_546940, StubFn, Original_StaticInitEntry_at_546940, StaticInitEntry_at_546940);
std::uint32_t __cdecl StaticInitEntry_at_58f8b0() { return CallThenJump(CallAddress(&StaticInit_7e3688), CallAddress(&AtexitReg_58f8e0)); }  // raw-ok
S3RE_HOOK(0x0058f8b0, StaticInitEntry_at_58f8b0, StubFn, Original_StaticInitEntry_at_58f8b0, StaticInitEntry_at_58f8b0);
std::uint32_t __cdecl StaticInitEntry_at_58f930() { return CallThenJump(CallAddress(&StaticInit_7e7a20), CallAddress(&AtexitReg_58f960)); }  // raw-ok
S3RE_HOOK(0x0058f930, StaticInitEntry_at_58f930, StubFn, Original_StaticInitEntry_at_58f930, StaticInitEntry_at_58f930);
std::uint32_t __cdecl StaticInitEntry_at_5a0920() { return CallThenJump(CallAddress(&Credits_FontCache_FontCache), CallAddress(&StaticDtorReg_7e8630)); }  // raw-ok
S3RE_HOOK(0x005a0920, StaticInitEntry_at_5a0920, StubFn, Original_StaticInitEntry_at_5a0920, StaticInitEntry_at_5a0920);
std::uint32_t __cdecl StaticInitEntry_7e9180() { return CallThenJump(CallAddress(&StaticInit_7e9180), CallAddress(&AtexitReg_615ba0)); }  // raw-ok
S3RE_HOOK(0x00615b80, StaticInitEntry_7e9180, StubFn, Original_StaticInitEntry_7e9180, StaticInitEntry_7e9180);
std::uint32_t __cdecl StaticInitEntry_at_61ca0a() { return CallThenJump(CallAddress(&old_ios::Host_InitCout), CallAddress(&AtexitReg_61ca59)); }  // raw-ok
S3RE_HOOK(0x0061ca0a, StaticInitEntry_at_61ca0a, StubFn, Original_StaticInitEntry_at_61ca0a, StaticInitEntry_at_61ca0a);
std::uint32_t __cdecl StaticInitEntry_at_61ca7b() { return CallThenJump(CallAddress(&old_ios::Host_InitCoutIostreamInit), CallAddress(&StaticDtorReg_7e9228)); }  // raw-ok
S3RE_HOOK(0x0061ca7b, StaticInitEntry_at_61ca7b, StubFn, Original_StaticInitEntry_at_61ca7b, StaticInitEntry_at_61ca7b);
std::uint32_t __cdecl StaticInitEntry_at_61d61c() { return CallThenJump(CallAddress(&old_ios::Host_InitCerr), CallAddress(&AtexitReg_61d66b)); }  // raw-ok
S3RE_HOOK(0x0061d61c, StaticInitEntry_at_61d61c, StubFn, Original_StaticInitEntry_at_61d61c, StaticInitEntry_at_61d61c);
std::uint32_t __cdecl StaticInitEntry_at_61d68d() { return CallThenJump(CallAddress(&old_ios::Host_InitCerrIostreamInit), CallAddress(&StaticDtorReg_7e92c8)); }  // raw-ok
S3RE_HOOK(0x0061d68d, StaticInitEntry_at_61d68d, StubFn, Original_StaticInitEntry_at_61d68d, StaticInitEntry_at_61d68d);

}  // namespace s3re::msvc6

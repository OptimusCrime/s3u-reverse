// The destructor stubs: `mov ecx, global; jmp ~Class`. The compiler emits
// one per global with a destructor, because atexit takes a function without
// arguments.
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

// Purpose (each): Destroys one global at program exit (registered with
// atexit by the stub before it).
std::uint32_t __cdecl StaticDtor_7a7838() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7838)); }  // raw-ok
S3RE_HOOK(0x00403a00, StaticDtor_7a7838, StubFn, Original_StaticDtor_7a7838, StaticDtor_7a7838);
std::uint32_t __cdecl StaticDtor_7a7808() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7808)); }  // raw-ok
S3RE_HOOK(0x00403e20, StaticDtor_7a7808, StubFn, Original_StaticDtor_7a7808, StaticDtor_7a7808);
std::uint32_t __cdecl StaticDtor_7a7798() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7798)); }  // raw-ok
S3RE_HOOK(0x00404050, StaticDtor_7a7798, StubFn, Original_StaticDtor_7a7798, StaticDtor_7a7798);
std::uint32_t __cdecl StaticDtor_7a7788() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7788)); }  // raw-ok
S3RE_HOOK(0x004040a0, StaticDtor_7a7788, StubFn, Original_StaticDtor_7a7788, StaticDtor_7a7788);
std::uint32_t __cdecl StaticDtor_7a7778() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7778)); }  // raw-ok
S3RE_HOOK(0x004040f0, StaticDtor_7a7778, StubFn, Original_StaticDtor_7a7778, StaticDtor_7a7778);
std::uint32_t __cdecl StaticDtor_7a7768() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7768)); }  // raw-ok
S3RE_HOOK(0x00404140, StaticDtor_7a7768, StubFn, Original_StaticDtor_7a7768, StaticDtor_7a7768);
std::uint32_t __cdecl StaticDtor_7a7758() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7758)); }  // raw-ok
S3RE_HOOK(0x00404190, StaticDtor_7a7758, StubFn, Original_StaticDtor_7a7758, StaticDtor_7a7758);
std::uint32_t __cdecl StaticDtor_7a7748() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7748)); }  // raw-ok
S3RE_HOOK(0x004041e0, StaticDtor_7a7748, StubFn, Original_StaticDtor_7a7748, StaticDtor_7a7748);
std::uint32_t __cdecl StaticDtor_7a7738() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7738)); }  // raw-ok
S3RE_HOOK(0x00404230, StaticDtor_7a7738, StubFn, Original_StaticDtor_7a7738, StaticDtor_7a7738);
std::uint32_t __cdecl StaticDtor_7a7728() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7728)); }  // raw-ok
S3RE_HOOK(0x00404280, StaticDtor_7a7728, StubFn, Original_StaticDtor_7a7728, StaticDtor_7a7728);
std::uint32_t __cdecl StaticDtor_7a7718() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7718)); }  // raw-ok
S3RE_HOOK(0x004042d0, StaticDtor_7a7718, StubFn, Original_StaticDtor_7a7718, StaticDtor_7a7718);
std::uint32_t __cdecl StaticDtor_7a7708() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7708)); }  // raw-ok
S3RE_HOOK(0x00404320, StaticDtor_7a7708, StubFn, Original_StaticDtor_7a7708, StaticDtor_7a7708);
std::uint32_t __cdecl StaticDtor_7a7870() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7870)); }  // raw-ok
S3RE_HOOK(0x0040b3e0, StaticDtor_7a7870, StubFn, Original_StaticDtor_7a7870, StaticDtor_7a7870);
std::uint32_t __cdecl StaticDtor_7a7fc8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7fc8)); }  // raw-ok
S3RE_HOOK(0x0040bb20, StaticDtor_7a7fc8, StubFn, Original_StaticDtor_7a7fc8, StaticDtor_7a7fc8);
std::uint32_t __cdecl StaticDtor_7a7fb8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7fb8)); }  // raw-ok
S3RE_HOOK(0x0040bc80, StaticDtor_7a7fb8, StubFn, Original_StaticDtor_7a7fb8, StaticDtor_7a7fb8);
std::uint32_t __cdecl StaticDtor_7a7fa8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7fa8)); }  // raw-ok
S3RE_HOOK(0x0040bde0, StaticDtor_7a7fa8, StubFn, Original_StaticDtor_7a7fa8, StaticDtor_7a7fa8);
std::uint32_t __cdecl StaticDtor_7a7f88() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7f88)); }  // raw-ok
S3RE_HOOK(0x0040bf90, StaticDtor_7a7f88, StubFn, Original_StaticDtor_7a7f88, StaticDtor_7a7f88);
std::uint32_t __cdecl StaticDtor_7a7f78() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7f78)); }  // raw-ok
S3RE_HOOK(0x0040bfe0, StaticDtor_7a7f78, StubFn, Original_StaticDtor_7a7f78, StaticDtor_7a7f78);
std::uint32_t __cdecl StaticDtor_7a7f68() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7f68)); }  // raw-ok
S3RE_HOOK(0x0040c030, StaticDtor_7a7f68, StubFn, Original_StaticDtor_7a7f68, StaticDtor_7a7f68);
std::uint32_t __cdecl StaticDtor_7a7f58() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7f58)); }  // raw-ok
S3RE_HOOK(0x0040c080, StaticDtor_7a7f58, StubFn, Original_StaticDtor_7a7f58, StaticDtor_7a7f58);
std::uint32_t __cdecl StaticDtor_7a7f48() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7f48)); }  // raw-ok
S3RE_HOOK(0x0040c0d0, StaticDtor_7a7f48, StubFn, Original_StaticDtor_7a7f48, StaticDtor_7a7f48);
std::uint32_t __cdecl StaticDtor_7a7e68() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7e68)); }  // raw-ok
S3RE_HOOK(0x0040c530, StaticDtor_7a7e68, StubFn, Original_StaticDtor_7a7e68, StaticDtor_7a7e68);
std::uint32_t __cdecl StaticDtor_7a7e58() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7e58)); }  // raw-ok
S3RE_HOOK(0x0040c580, StaticDtor_7a7e58, StubFn, Original_StaticDtor_7a7e58, StaticDtor_7a7e58);
std::uint32_t __cdecl StaticDtor_7a7e48() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7e48)); }  // raw-ok
S3RE_HOOK(0x0040c5d0, StaticDtor_7a7e48, StubFn, Original_StaticDtor_7a7e48, StaticDtor_7a7e48);
std::uint32_t __cdecl StaticDtor_7a7e38() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7e38)); }  // raw-ok
S3RE_HOOK(0x0040c620, StaticDtor_7a7e38, StubFn, Original_StaticDtor_7a7e38, StaticDtor_7a7e38);
std::uint32_t __cdecl StaticDtor_7a7e28() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7e28)); }  // raw-ok
S3RE_HOOK(0x0040c670, StaticDtor_7a7e28, StubFn, Original_StaticDtor_7a7e28, StaticDtor_7a7e28);
std::uint32_t __cdecl StaticDtor_7a7e18() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7e18)); }  // raw-ok
S3RE_HOOK(0x0040c6c0, StaticDtor_7a7e18, StubFn, Original_StaticDtor_7a7e18, StaticDtor_7a7e18);
std::uint32_t __cdecl StaticDtor_7a7e08() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7e08)); }  // raw-ok
S3RE_HOOK(0x0040c710, StaticDtor_7a7e08, StubFn, Original_StaticDtor_7a7e08, StaticDtor_7a7e08);
std::uint32_t __cdecl StaticDtor_7a7df8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7df8)); }  // raw-ok
S3RE_HOOK(0x0040c760, StaticDtor_7a7df8, StubFn, Original_StaticDtor_7a7df8, StaticDtor_7a7df8);
std::uint32_t __cdecl StaticDtor_7a7de8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7de8)); }  // raw-ok
S3RE_HOOK(0x0040c7b0, StaticDtor_7a7de8, StubFn, Original_StaticDtor_7a7de8, StaticDtor_7a7de8);
std::uint32_t __cdecl StaticDtor_7a7dd8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7dd8)); }  // raw-ok
S3RE_HOOK(0x0040c800, StaticDtor_7a7dd8, StubFn, Original_StaticDtor_7a7dd8, StaticDtor_7a7dd8);
std::uint32_t __cdecl StaticDtor_7a7dc8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7dc8)); }  // raw-ok
S3RE_HOOK(0x0040c850, StaticDtor_7a7dc8, StubFn, Original_StaticDtor_7a7dc8, StaticDtor_7a7dc8);
std::uint32_t __cdecl StaticDtor_7a7db8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7db8)); }  // raw-ok
S3RE_HOOK(0x0040c8a0, StaticDtor_7a7db8, StubFn, Original_StaticDtor_7a7db8, StaticDtor_7a7db8);
std::uint32_t __cdecl StaticDtor_7a7da8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7da8)); }  // raw-ok
S3RE_HOOK(0x0040c8f0, StaticDtor_7a7da8, StubFn, Original_StaticDtor_7a7da8, StaticDtor_7a7da8);
std::uint32_t __cdecl StaticDtor_7a7d98() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7d98)); }  // raw-ok
S3RE_HOOK(0x0040c940, StaticDtor_7a7d98, StubFn, Original_StaticDtor_7a7d98, StaticDtor_7a7d98);
std::uint32_t __cdecl StaticDtor_7a7d88() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7d88)); }  // raw-ok
S3RE_HOOK(0x0040c990, StaticDtor_7a7d88, StubFn, Original_StaticDtor_7a7d88, StaticDtor_7a7d88);
std::uint32_t __cdecl StaticDtor_7a7d78() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7d78)); }  // raw-ok
S3RE_HOOK(0x0040c9e0, StaticDtor_7a7d78, StubFn, Original_StaticDtor_7a7d78, StaticDtor_7a7d78);
std::uint32_t __cdecl StaticDtor_7a7d68() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7d68)); }  // raw-ok
S3RE_HOOK(0x0040ca30, StaticDtor_7a7d68, StubFn, Original_StaticDtor_7a7d68, StaticDtor_7a7d68);
std::uint32_t __cdecl StaticDtor_7a7d58() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7d58)); }  // raw-ok
S3RE_HOOK(0x0040ca80, StaticDtor_7a7d58, StubFn, Original_StaticDtor_7a7d58, StaticDtor_7a7d58);
std::uint32_t __cdecl StaticDtor_7a7d48() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7d48)); }  // raw-ok
S3RE_HOOK(0x0040cad0, StaticDtor_7a7d48, StubFn, Original_StaticDtor_7a7d48, StaticDtor_7a7d48);
std::uint32_t __cdecl StaticDtor_7a7d38() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7d38)); }  // raw-ok
S3RE_HOOK(0x0040cb20, StaticDtor_7a7d38, StubFn, Original_StaticDtor_7a7d38, StaticDtor_7a7d38);
std::uint32_t __cdecl StaticDtor_7a7d28() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7d28)); }  // raw-ok
S3RE_HOOK(0x0040cb70, StaticDtor_7a7d28, StubFn, Original_StaticDtor_7a7d28, StaticDtor_7a7d28);
std::uint32_t __cdecl StaticDtor_7a7d18() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7d18)); }  // raw-ok
S3RE_HOOK(0x0040cbc0, StaticDtor_7a7d18, StubFn, Original_StaticDtor_7a7d18, StaticDtor_7a7d18);
std::uint32_t __cdecl StaticDtor_7a7d08() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7d08)); }  // raw-ok
S3RE_HOOK(0x0040cc10, StaticDtor_7a7d08, StubFn, Original_StaticDtor_7a7d08, StaticDtor_7a7d08);
std::uint32_t __cdecl StaticDtor_7a7cf8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7cf8)); }  // raw-ok
S3RE_HOOK(0x0040cc60, StaticDtor_7a7cf8, StubFn, Original_StaticDtor_7a7cf8, StaticDtor_7a7cf8);
std::uint32_t __cdecl StaticDtor_7a7ce8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7ce8)); }  // raw-ok
S3RE_HOOK(0x0040ccb0, StaticDtor_7a7ce8, StubFn, Original_StaticDtor_7a7ce8, StaticDtor_7a7ce8);
std::uint32_t __cdecl StaticDtor_7a7cd8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7cd8)); }  // raw-ok
S3RE_HOOK(0x0040cd00, StaticDtor_7a7cd8, StubFn, Original_StaticDtor_7a7cd8, StaticDtor_7a7cd8);
std::uint32_t __cdecl StaticDtor_7a7cc8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7cc8)); }  // raw-ok
S3RE_HOOK(0x0040cd50, StaticDtor_7a7cc8, StubFn, Original_StaticDtor_7a7cc8, StaticDtor_7a7cc8);
std::uint32_t __cdecl StaticDtor_7a7cb8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7cb8)); }  // raw-ok
S3RE_HOOK(0x0040cda0, StaticDtor_7a7cb8, StubFn, Original_StaticDtor_7a7cb8, StaticDtor_7a7cb8);
std::uint32_t __cdecl StaticDtor_7a7ca8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7ca8)); }  // raw-ok
S3RE_HOOK(0x0040cdf0, StaticDtor_7a7ca8, StubFn, Original_StaticDtor_7a7ca8, StaticDtor_7a7ca8);
std::uint32_t __cdecl StaticDtor_7a7c98() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7c98)); }  // raw-ok
S3RE_HOOK(0x0040ce40, StaticDtor_7a7c98, StubFn, Original_StaticDtor_7a7c98, StaticDtor_7a7c98);
std::uint32_t __cdecl StaticDtor_7a7c80() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a7c80)); }  // raw-ok
S3RE_HOOK(0x0040ce80, StaticDtor_7a7c80, StubFn, Original_StaticDtor_7a7c80, StaticDtor_7a7c80);
std::uint32_t __cdecl StaticDtor_7a7af0() { return JumpWithThis(CallAddress(&game::GameConfig_Destruct), S3RE_DATA(0x7a7af0)); }  // raw-ok
S3RE_HOOK(0x0040cec0, StaticDtor_7a7af0, StubFn, Original_StaticDtor_7a7af0, StaticDtor_7a7af0);
std::uint32_t __cdecl StaticDtor_7a7a18() { return JumpWithThis(CallAddress(&game::GameSettings_Destruct), S3RE_DATA(0x7a7a18)); }  // raw-ok
S3RE_HOOK(0x0040cf00, StaticDtor_7a7a18, StubFn, Original_StaticDtor_7a7a18, StaticDtor_7a7a18);
std::uint32_t __cdecl StaticDtor_7a7a00() { return JumpWithThis(CallAddress(&game::Win32_CCDAudio_Destroy), S3RE_DATA(0x7a7a00)); }  // raw-ok
S3RE_HOOK(0x0040d0d0, StaticDtor_7a7a00, StubFn, Original_StaticDtor_7a7a00, StaticDtor_7a7a00);
std::uint32_t __cdecl StaticDtor_7a8680() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a8680)); }  // raw-ok
S3RE_HOOK(0x00431720, StaticDtor_7a8680, StubFn, Original_StaticDtor_7a8680, StaticDtor_7a8680);
std::uint32_t __cdecl StaticDtor_7a8f38() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a8f38)); }  // raw-ok
S3RE_HOOK(0x0045eed0, StaticDtor_7a8f38, StubFn, Original_StaticDtor_7a8f38, StaticDtor_7a8f38);
std::uint32_t __cdecl StaticDtor_7a91e8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a91e8)); }  // raw-ok
S3RE_HOOK(0x004640e0, StaticDtor_7a91e8, StubFn, Original_StaticDtor_7a91e8, StaticDtor_7a91e8);
std::uint32_t __cdecl StaticDtor_7a91b8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a91b8)); }  // raw-ok
S3RE_HOOK(0x00464500, StaticDtor_7a91b8, StubFn, Original_StaticDtor_7a91b8, StaticDtor_7a91b8);
std::uint32_t __cdecl StaticDtor_7a9158() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a9158)); }  // raw-ok
S3RE_HOOK(0x004646e0, StaticDtor_7a9158, StubFn, Original_StaticDtor_7a9158, StaticDtor_7a9158);
std::uint32_t __cdecl StaticDtor_7a9148() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a9148)); }  // raw-ok
S3RE_HOOK(0x00464730, StaticDtor_7a9148, StubFn, Original_StaticDtor_7a9148, StaticDtor_7a9148);
std::uint32_t __cdecl StaticDtor_7a9138() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a9138)); }  // raw-ok
S3RE_HOOK(0x00464780, StaticDtor_7a9138, StubFn, Original_StaticDtor_7a9138, StaticDtor_7a9138);
std::uint32_t __cdecl StaticDtor_7a9108() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a9108)); }  // raw-ok
S3RE_HOOK(0x00464870, StaticDtor_7a9108, StubFn, Original_StaticDtor_7a9108, StaticDtor_7a9108);
std::uint32_t __cdecl StaticDtor_7a9808() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a9808)); }  // raw-ok
S3RE_HOOK(0x004733c0, StaticDtor_7a9808, StubFn, Original_StaticDtor_7a9808, StaticDtor_7a9808);
std::uint32_t __cdecl StaticDtor_7a96a8() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a96a8)); }  // raw-ok
S3RE_HOOK(0x00473dd0, StaticDtor_7a96a8, StubFn, Original_StaticDtor_7a96a8, StaticDtor_7a96a8);
std::uint32_t __cdecl StaticDtor_7a9688() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a9688)); }  // raw-ok
S3RE_HOOK(0x00473e70, StaticDtor_7a9688, StubFn, Original_StaticDtor_7a9688, StaticDtor_7a9688);
std::uint32_t __cdecl StaticDtor_7a9678() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a9678)); }  // raw-ok
S3RE_HOOK(0x00473ec0, StaticDtor_7a9678, StubFn, Original_StaticDtor_7a9678, StaticDtor_7a9678);
std::uint32_t __cdecl StaticDtor_7a9668() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a9668)); }  // raw-ok
S3RE_HOOK(0x00473f10, StaticDtor_7a9668, StubFn, Original_StaticDtor_7a9668, StaticDtor_7a9668);
std::uint32_t __cdecl StaticDtor_7a9658() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a9658)); }  // raw-ok
S3RE_HOOK(0x00473f60, StaticDtor_7a9658, StubFn, Original_StaticDtor_7a9658, StaticDtor_7a9658);
std::uint32_t __cdecl StaticDtor_7a9648() { return JumpWithThis(CallAddress(&String_Destroy), S3RE_DATA(0x7a9648)); }  // raw-ok
S3RE_HOOK(0x00473fb0, StaticDtor_7a9648, StubFn, Original_StaticDtor_7a9648, StaticDtor_7a9648);
std::uint32_t __cdecl StaticDtor_7e8630() { return JumpWithThis(CallAddress(&game::credits::Credits_FontCache_Destroy), S3RE_DATA(0x7e8630)); }  // raw-ok
S3RE_HOOK(0x005a0950, StaticDtor_7e8630, StubFn, Original_StaticDtor_7e8630, StaticDtor_7e8630);
std::uint32_t __cdecl StaticDtor_7e9228() { return JumpWithThis(CallAddress(&old_ios::Host_IostreamInit_Dtor), S3RE_DATA(0x7e9228)); }  // raw-ok
S3RE_HOOK(0x0061cab4, StaticDtor_7e9228, StubFn, Original_StaticDtor_7e9228, StaticDtor_7e9228);
std::uint32_t __cdecl StaticDtor_7e92c8() { return JumpWithThis(CallAddress(&old_ios::Host_IostreamInit_Dtor), S3RE_DATA(0x7e92c8)); }  // raw-ok
S3RE_HOOK(0x0061d6c6, StaticDtor_7e92c8, StubFn, Original_StaticDtor_7e92c8, StaticDtor_7e92c8);

}  // namespace s3re::msvc6

// The atexit registrations: `push dtor; call atexit 0x61e812; pop ecx;
// ret`. The compiler emits one per global with a destructor; the CRT's exit
// code calls the registered stubs in reverse order.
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

// Purpose (each): Registers one global's destructor stub with atexit at
// program start, so exit() destroys the global.
std::uint32_t __cdecl StaticDtorReg_7a7838() { return RegisterAtexit(CallAddress(&StaticDtor_7a7838)); }  // raw-ok
S3RE_HOOK(0x004039f0, StaticDtorReg_7a7838, StubFn, Original_StaticDtorReg_7a7838, StaticDtorReg_7a7838);
std::uint32_t __cdecl StaticDtorReg_7a7808() { return RegisterAtexit(CallAddress(&StaticDtor_7a7808)); }  // raw-ok
S3RE_HOOK(0x00403e10, StaticDtorReg_7a7808, StubFn, Original_StaticDtorReg_7a7808, StaticDtorReg_7a7808);
std::uint32_t __cdecl StaticDtorReg_7a7798() { return RegisterAtexit(CallAddress(&StaticDtor_7a7798)); }  // raw-ok
S3RE_HOOK(0x00404040, StaticDtorReg_7a7798, StubFn, Original_StaticDtorReg_7a7798, StaticDtorReg_7a7798);
std::uint32_t __cdecl StaticDtorReg_7a7788() { return RegisterAtexit(CallAddress(&StaticDtor_7a7788)); }  // raw-ok
S3RE_HOOK(0x00404090, StaticDtorReg_7a7788, StubFn, Original_StaticDtorReg_7a7788, StaticDtorReg_7a7788);
std::uint32_t __cdecl StaticDtorReg_7a7778() { return RegisterAtexit(CallAddress(&StaticDtor_7a7778)); }  // raw-ok
S3RE_HOOK(0x004040e0, StaticDtorReg_7a7778, StubFn, Original_StaticDtorReg_7a7778, StaticDtorReg_7a7778);
std::uint32_t __cdecl StaticDtorReg_7a7768() { return RegisterAtexit(CallAddress(&StaticDtor_7a7768)); }  // raw-ok
S3RE_HOOK(0x00404130, StaticDtorReg_7a7768, StubFn, Original_StaticDtorReg_7a7768, StaticDtorReg_7a7768);
std::uint32_t __cdecl StaticDtorReg_7a7758() { return RegisterAtexit(CallAddress(&StaticDtor_7a7758)); }  // raw-ok
S3RE_HOOK(0x00404180, StaticDtorReg_7a7758, StubFn, Original_StaticDtorReg_7a7758, StaticDtorReg_7a7758);
std::uint32_t __cdecl StaticDtorReg_7a7748() { return RegisterAtexit(CallAddress(&StaticDtor_7a7748)); }  // raw-ok
S3RE_HOOK(0x004041d0, StaticDtorReg_7a7748, StubFn, Original_StaticDtorReg_7a7748, StaticDtorReg_7a7748);
std::uint32_t __cdecl StaticDtorReg_7a7738() { return RegisterAtexit(CallAddress(&StaticDtor_7a7738)); }  // raw-ok
S3RE_HOOK(0x00404220, StaticDtorReg_7a7738, StubFn, Original_StaticDtorReg_7a7738, StaticDtorReg_7a7738);
std::uint32_t __cdecl StaticDtorReg_7a7728() { return RegisterAtexit(CallAddress(&StaticDtor_7a7728)); }  // raw-ok
S3RE_HOOK(0x00404270, StaticDtorReg_7a7728, StubFn, Original_StaticDtorReg_7a7728, StaticDtorReg_7a7728);
std::uint32_t __cdecl StaticDtorReg_7a7718() { return RegisterAtexit(CallAddress(&StaticDtor_7a7718)); }  // raw-ok
S3RE_HOOK(0x004042c0, StaticDtorReg_7a7718, StubFn, Original_StaticDtorReg_7a7718, StaticDtorReg_7a7718);
std::uint32_t __cdecl StaticDtorReg_7a7708() { return RegisterAtexit(CallAddress(&StaticDtor_7a7708)); }  // raw-ok
S3RE_HOOK(0x00404310, StaticDtorReg_7a7708, StubFn, Original_StaticDtorReg_7a7708, StaticDtorReg_7a7708);
std::uint32_t __cdecl StaticDtorReg_7a7870() { return RegisterAtexit(CallAddress(&StaticDtor_7a7870)); }  // raw-ok
S3RE_HOOK(0x0040b3d0, StaticDtorReg_7a7870, StubFn, Original_StaticDtorReg_7a7870, StaticDtorReg_7a7870);
std::uint32_t __cdecl StaticDtorReg_7a7fc8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7fc8)); }  // raw-ok
S3RE_HOOK(0x0040bb10, StaticDtorReg_7a7fc8, StubFn, Original_StaticDtorReg_7a7fc8, StaticDtorReg_7a7fc8);
std::uint32_t __cdecl StaticDtorReg_7a7fb8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7fb8)); }  // raw-ok
S3RE_HOOK(0x0040bc70, StaticDtorReg_7a7fb8, StubFn, Original_StaticDtorReg_7a7fb8, StaticDtorReg_7a7fb8);
std::uint32_t __cdecl StaticDtorReg_7a7fa8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7fa8)); }  // raw-ok
S3RE_HOOK(0x0040bdd0, StaticDtorReg_7a7fa8, StubFn, Original_StaticDtorReg_7a7fa8, StaticDtorReg_7a7fa8);
std::uint32_t __cdecl StaticDtorReg_7a7f88() { return RegisterAtexit(CallAddress(&StaticDtor_7a7f88)); }  // raw-ok
S3RE_HOOK(0x0040bf80, StaticDtorReg_7a7f88, StubFn, Original_StaticDtorReg_7a7f88, StaticDtorReg_7a7f88);
std::uint32_t __cdecl StaticDtorReg_7a7f78() { return RegisterAtexit(CallAddress(&StaticDtor_7a7f78)); }  // raw-ok
S3RE_HOOK(0x0040bfd0, StaticDtorReg_7a7f78, StubFn, Original_StaticDtorReg_7a7f78, StaticDtorReg_7a7f78);
std::uint32_t __cdecl StaticDtorReg_7a7f68() { return RegisterAtexit(CallAddress(&StaticDtor_7a7f68)); }  // raw-ok
S3RE_HOOK(0x0040c020, StaticDtorReg_7a7f68, StubFn, Original_StaticDtorReg_7a7f68, StaticDtorReg_7a7f68);
std::uint32_t __cdecl StaticDtorReg_7a7f58() { return RegisterAtexit(CallAddress(&StaticDtor_7a7f58)); }  // raw-ok
S3RE_HOOK(0x0040c070, StaticDtorReg_7a7f58, StubFn, Original_StaticDtorReg_7a7f58, StaticDtorReg_7a7f58);
std::uint32_t __cdecl StaticDtorReg_7a7f48() { return RegisterAtexit(CallAddress(&StaticDtor_7a7f48)); }  // raw-ok
S3RE_HOOK(0x0040c0c0, StaticDtorReg_7a7f48, StubFn, Original_StaticDtorReg_7a7f48, StaticDtorReg_7a7f48);
std::uint32_t __cdecl StaticDtorReg_7a7e68() { return RegisterAtexit(CallAddress(&StaticDtor_7a7e68)); }  // raw-ok
S3RE_HOOK(0x0040c520, StaticDtorReg_7a7e68, StubFn, Original_StaticDtorReg_7a7e68, StaticDtorReg_7a7e68);
std::uint32_t __cdecl StaticDtorReg_7a7e58() { return RegisterAtexit(CallAddress(&StaticDtor_7a7e58)); }  // raw-ok
S3RE_HOOK(0x0040c570, StaticDtorReg_7a7e58, StubFn, Original_StaticDtorReg_7a7e58, StaticDtorReg_7a7e58);
std::uint32_t __cdecl StaticDtorReg_7a7e48() { return RegisterAtexit(CallAddress(&StaticDtor_7a7e48)); }  // raw-ok
S3RE_HOOK(0x0040c5c0, StaticDtorReg_7a7e48, StubFn, Original_StaticDtorReg_7a7e48, StaticDtorReg_7a7e48);
std::uint32_t __cdecl StaticDtorReg_7a7e38() { return RegisterAtexit(CallAddress(&StaticDtor_7a7e38)); }  // raw-ok
S3RE_HOOK(0x0040c610, StaticDtorReg_7a7e38, StubFn, Original_StaticDtorReg_7a7e38, StaticDtorReg_7a7e38);
std::uint32_t __cdecl StaticDtorReg_7a7e28() { return RegisterAtexit(CallAddress(&StaticDtor_7a7e28)); }  // raw-ok
S3RE_HOOK(0x0040c660, StaticDtorReg_7a7e28, StubFn, Original_StaticDtorReg_7a7e28, StaticDtorReg_7a7e28);
std::uint32_t __cdecl StaticDtorReg_7a7e18() { return RegisterAtexit(CallAddress(&StaticDtor_7a7e18)); }  // raw-ok
S3RE_HOOK(0x0040c6b0, StaticDtorReg_7a7e18, StubFn, Original_StaticDtorReg_7a7e18, StaticDtorReg_7a7e18);
std::uint32_t __cdecl StaticDtorReg_7a7e08() { return RegisterAtexit(CallAddress(&StaticDtor_7a7e08)); }  // raw-ok
S3RE_HOOK(0x0040c700, StaticDtorReg_7a7e08, StubFn, Original_StaticDtorReg_7a7e08, StaticDtorReg_7a7e08);
std::uint32_t __cdecl StaticDtorReg_7a7df8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7df8)); }  // raw-ok
S3RE_HOOK(0x0040c750, StaticDtorReg_7a7df8, StubFn, Original_StaticDtorReg_7a7df8, StaticDtorReg_7a7df8);
std::uint32_t __cdecl StaticDtorReg_7a7de8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7de8)); }  // raw-ok
S3RE_HOOK(0x0040c7a0, StaticDtorReg_7a7de8, StubFn, Original_StaticDtorReg_7a7de8, StaticDtorReg_7a7de8);
std::uint32_t __cdecl StaticDtorReg_7a7dd8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7dd8)); }  // raw-ok
S3RE_HOOK(0x0040c7f0, StaticDtorReg_7a7dd8, StubFn, Original_StaticDtorReg_7a7dd8, StaticDtorReg_7a7dd8);
std::uint32_t __cdecl StaticDtorReg_7a7dc8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7dc8)); }  // raw-ok
S3RE_HOOK(0x0040c840, StaticDtorReg_7a7dc8, StubFn, Original_StaticDtorReg_7a7dc8, StaticDtorReg_7a7dc8);
std::uint32_t __cdecl StaticDtorReg_7a7db8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7db8)); }  // raw-ok
S3RE_HOOK(0x0040c890, StaticDtorReg_7a7db8, StubFn, Original_StaticDtorReg_7a7db8, StaticDtorReg_7a7db8);
std::uint32_t __cdecl StaticDtorReg_7a7da8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7da8)); }  // raw-ok
S3RE_HOOK(0x0040c8e0, StaticDtorReg_7a7da8, StubFn, Original_StaticDtorReg_7a7da8, StaticDtorReg_7a7da8);
std::uint32_t __cdecl StaticDtorReg_7a7d98() { return RegisterAtexit(CallAddress(&StaticDtor_7a7d98)); }  // raw-ok
S3RE_HOOK(0x0040c930, StaticDtorReg_7a7d98, StubFn, Original_StaticDtorReg_7a7d98, StaticDtorReg_7a7d98);
std::uint32_t __cdecl StaticDtorReg_7a7d88() { return RegisterAtexit(CallAddress(&StaticDtor_7a7d88)); }  // raw-ok
S3RE_HOOK(0x0040c980, StaticDtorReg_7a7d88, StubFn, Original_StaticDtorReg_7a7d88, StaticDtorReg_7a7d88);
std::uint32_t __cdecl StaticDtorReg_7a7d78() { return RegisterAtexit(CallAddress(&StaticDtor_7a7d78)); }  // raw-ok
S3RE_HOOK(0x0040c9d0, StaticDtorReg_7a7d78, StubFn, Original_StaticDtorReg_7a7d78, StaticDtorReg_7a7d78);
std::uint32_t __cdecl StaticDtorReg_7a7d68() { return RegisterAtexit(CallAddress(&StaticDtor_7a7d68)); }  // raw-ok
S3RE_HOOK(0x0040ca20, StaticDtorReg_7a7d68, StubFn, Original_StaticDtorReg_7a7d68, StaticDtorReg_7a7d68);
std::uint32_t __cdecl StaticDtorReg_7a7d58() { return RegisterAtexit(CallAddress(&StaticDtor_7a7d58)); }  // raw-ok
S3RE_HOOK(0x0040ca70, StaticDtorReg_7a7d58, StubFn, Original_StaticDtorReg_7a7d58, StaticDtorReg_7a7d58);
std::uint32_t __cdecl StaticDtorReg_7a7d48() { return RegisterAtexit(CallAddress(&StaticDtor_7a7d48)); }  // raw-ok
S3RE_HOOK(0x0040cac0, StaticDtorReg_7a7d48, StubFn, Original_StaticDtorReg_7a7d48, StaticDtorReg_7a7d48);
std::uint32_t __cdecl StaticDtorReg_7a7d38() { return RegisterAtexit(CallAddress(&StaticDtor_7a7d38)); }  // raw-ok
S3RE_HOOK(0x0040cb10, StaticDtorReg_7a7d38, StubFn, Original_StaticDtorReg_7a7d38, StaticDtorReg_7a7d38);
std::uint32_t __cdecl StaticDtorReg_7a7d28() { return RegisterAtexit(CallAddress(&StaticDtor_7a7d28)); }  // raw-ok
S3RE_HOOK(0x0040cb60, StaticDtorReg_7a7d28, StubFn, Original_StaticDtorReg_7a7d28, StaticDtorReg_7a7d28);
std::uint32_t __cdecl StaticDtorReg_7a7d18() { return RegisterAtexit(CallAddress(&StaticDtor_7a7d18)); }  // raw-ok
S3RE_HOOK(0x0040cbb0, StaticDtorReg_7a7d18, StubFn, Original_StaticDtorReg_7a7d18, StaticDtorReg_7a7d18);
std::uint32_t __cdecl StaticDtorReg_7a7d08() { return RegisterAtexit(CallAddress(&StaticDtor_7a7d08)); }  // raw-ok
S3RE_HOOK(0x0040cc00, StaticDtorReg_7a7d08, StubFn, Original_StaticDtorReg_7a7d08, StaticDtorReg_7a7d08);
std::uint32_t __cdecl StaticDtorReg_7a7cf8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7cf8)); }  // raw-ok
S3RE_HOOK(0x0040cc50, StaticDtorReg_7a7cf8, StubFn, Original_StaticDtorReg_7a7cf8, StaticDtorReg_7a7cf8);
std::uint32_t __cdecl StaticDtorReg_7a7ce8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7ce8)); }  // raw-ok
S3RE_HOOK(0x0040cca0, StaticDtorReg_7a7ce8, StubFn, Original_StaticDtorReg_7a7ce8, StaticDtorReg_7a7ce8);
std::uint32_t __cdecl StaticDtorReg_7a7cd8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7cd8)); }  // raw-ok
S3RE_HOOK(0x0040ccf0, StaticDtorReg_7a7cd8, StubFn, Original_StaticDtorReg_7a7cd8, StaticDtorReg_7a7cd8);
std::uint32_t __cdecl StaticDtorReg_7a7cc8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7cc8)); }  // raw-ok
S3RE_HOOK(0x0040cd40, StaticDtorReg_7a7cc8, StubFn, Original_StaticDtorReg_7a7cc8, StaticDtorReg_7a7cc8);
std::uint32_t __cdecl StaticDtorReg_7a7cb8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7cb8)); }  // raw-ok
S3RE_HOOK(0x0040cd90, StaticDtorReg_7a7cb8, StubFn, Original_StaticDtorReg_7a7cb8, StaticDtorReg_7a7cb8);
std::uint32_t __cdecl StaticDtorReg_7a7ca8() { return RegisterAtexit(CallAddress(&StaticDtor_7a7ca8)); }  // raw-ok
S3RE_HOOK(0x0040cde0, StaticDtorReg_7a7ca8, StubFn, Original_StaticDtorReg_7a7ca8, StaticDtorReg_7a7ca8);
std::uint32_t __cdecl StaticDtorReg_7a7c98() { return RegisterAtexit(CallAddress(&StaticDtor_7a7c98)); }  // raw-ok
S3RE_HOOK(0x0040ce30, StaticDtorReg_7a7c98, StubFn, Original_StaticDtorReg_7a7c98, StaticDtorReg_7a7c98);
std::uint32_t __cdecl StaticDtorReg_7a7c80() { return RegisterAtexit(CallAddress(&StaticDtor_7a7c80)); }  // raw-ok
S3RE_HOOK(0x0040ce70, StaticDtorReg_7a7c80, StubFn, Original_StaticDtorReg_7a7c80, StaticDtorReg_7a7c80);
std::uint32_t __cdecl StaticDtorReg_7a7af0() { return RegisterAtexit(CallAddress(&StaticDtor_7a7af0)); }  // raw-ok
S3RE_HOOK(0x0040ceb0, StaticDtorReg_7a7af0, StubFn, Original_StaticDtorReg_7a7af0, StaticDtorReg_7a7af0);
std::uint32_t __cdecl StaticDtorReg_7a7a18() { return RegisterAtexit(CallAddress(&StaticDtor_7a7a18)); }  // raw-ok
S3RE_HOOK(0x0040cef0, StaticDtorReg_7a7a18, StubFn, Original_StaticDtorReg_7a7a18, StaticDtorReg_7a7a18);
std::uint32_t __cdecl StaticDtorReg_7a7a00() { return RegisterAtexit(CallAddress(&StaticDtor_7a7a00)); }  // raw-ok
S3RE_HOOK(0x0040d0c0, StaticDtorReg_7a7a00, StubFn, Original_StaticDtorReg_7a7a00, StaticDtorReg_7a7a00);
std::uint32_t __cdecl AtexitReg_4155e0() { return RegisterAtexit(CallAddress(&StaticDtor_at_4155f0)); }  // raw-ok
S3RE_HOOK(0x004155e0, AtexitReg_4155e0, StubFn, Original_AtexitReg_4155e0, AtexitReg_4155e0);
std::uint32_t __cdecl StaticDtorReg_7a8680() { return RegisterAtexit(CallAddress(&StaticDtor_7a8680)); }  // raw-ok
S3RE_HOOK(0x00431710, StaticDtorReg_7a8680, StubFn, Original_StaticDtorReg_7a8680, StaticDtorReg_7a8680);
std::uint32_t __cdecl StaticDtorReg_7a8f38() { return RegisterAtexit(CallAddress(&StaticDtor_7a8f38)); }  // raw-ok
S3RE_HOOK(0x0045eec0, StaticDtorReg_7a8f38, StubFn, Original_StaticDtorReg_7a8f38, StaticDtorReg_7a8f38);
std::uint32_t __cdecl StaticDtorReg_7a91e8() { return RegisterAtexit(CallAddress(&StaticDtor_7a91e8)); }  // raw-ok
S3RE_HOOK(0x004640d0, StaticDtorReg_7a91e8, StubFn, Original_StaticDtorReg_7a91e8, StaticDtorReg_7a91e8);
std::uint32_t __cdecl StaticDtorReg_7a91b8() { return RegisterAtexit(CallAddress(&StaticDtor_7a91b8)); }  // raw-ok
S3RE_HOOK(0x004644f0, StaticDtorReg_7a91b8, StubFn, Original_StaticDtorReg_7a91b8, StaticDtorReg_7a91b8);
std::uint32_t __cdecl StaticDtorReg_7a9158() { return RegisterAtexit(CallAddress(&StaticDtor_7a9158)); }  // raw-ok
S3RE_HOOK(0x004646d0, StaticDtorReg_7a9158, StubFn, Original_StaticDtorReg_7a9158, StaticDtorReg_7a9158);
std::uint32_t __cdecl StaticDtorReg_7a9148() { return RegisterAtexit(CallAddress(&StaticDtor_7a9148)); }  // raw-ok
S3RE_HOOK(0x00464720, StaticDtorReg_7a9148, StubFn, Original_StaticDtorReg_7a9148, StaticDtorReg_7a9148);
std::uint32_t __cdecl StaticDtorReg_7a9138() { return RegisterAtexit(CallAddress(&StaticDtor_7a9138)); }  // raw-ok
S3RE_HOOK(0x00464770, StaticDtorReg_7a9138, StubFn, Original_StaticDtorReg_7a9138, StaticDtorReg_7a9138);
std::uint32_t __cdecl StaticDtorReg_7a9108() { return RegisterAtexit(CallAddress(&StaticDtor_7a9108)); }  // raw-ok
S3RE_HOOK(0x00464860, StaticDtorReg_7a9108, StubFn, Original_StaticDtorReg_7a9108, StaticDtorReg_7a9108);
std::uint32_t __cdecl StaticDtorReg_7a9808() { return RegisterAtexit(CallAddress(&StaticDtor_7a9808)); }  // raw-ok
S3RE_HOOK(0x004733b0, StaticDtorReg_7a9808, StubFn, Original_StaticDtorReg_7a9808, StaticDtorReg_7a9808);
std::uint32_t __cdecl StaticDtorReg_7a96a8() { return RegisterAtexit(CallAddress(&StaticDtor_7a96a8)); }  // raw-ok
S3RE_HOOK(0x00473dc0, StaticDtorReg_7a96a8, StubFn, Original_StaticDtorReg_7a96a8, StaticDtorReg_7a96a8);
std::uint32_t __cdecl StaticDtorReg_7a9688() { return RegisterAtexit(CallAddress(&StaticDtor_7a9688)); }  // raw-ok
S3RE_HOOK(0x00473e60, StaticDtorReg_7a9688, StubFn, Original_StaticDtorReg_7a9688, StaticDtorReg_7a9688);
std::uint32_t __cdecl StaticDtorReg_7a9678() { return RegisterAtexit(CallAddress(&StaticDtor_7a9678)); }  // raw-ok
S3RE_HOOK(0x00473eb0, StaticDtorReg_7a9678, StubFn, Original_StaticDtorReg_7a9678, StaticDtorReg_7a9678);
std::uint32_t __cdecl StaticDtorReg_7a9668() { return RegisterAtexit(CallAddress(&StaticDtor_7a9668)); }  // raw-ok
S3RE_HOOK(0x00473f00, StaticDtorReg_7a9668, StubFn, Original_StaticDtorReg_7a9668, StaticDtorReg_7a9668);
std::uint32_t __cdecl StaticDtorReg_7a9658() { return RegisterAtexit(CallAddress(&StaticDtor_7a9658)); }  // raw-ok
S3RE_HOOK(0x00473f50, StaticDtorReg_7a9658, StubFn, Original_StaticDtorReg_7a9658, StaticDtorReg_7a9658);
std::uint32_t __cdecl StaticDtorReg_7a9648() { return RegisterAtexit(CallAddress(&StaticDtor_7a9648)); }  // raw-ok
S3RE_HOOK(0x00473fa0, StaticDtorReg_7a9648, StubFn, Original_StaticDtorReg_7a9648, StaticDtorReg_7a9648);
std::uint32_t __cdecl AtexitReg_4a6da0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x004a6da0, AtexitReg_4a6da0, StubFn, Original_AtexitReg_4a6da0, AtexitReg_4a6da0);
std::uint32_t __cdecl AtexitReg_546970() { return RegisterAtexit(CallAddress(&StaticDtor_at_546980)); }  // raw-ok
S3RE_HOOK(0x00546970, AtexitReg_546970, StubFn, Original_AtexitReg_546970, AtexitReg_546970);
std::uint32_t __cdecl AtexitReg_58f8e0() { return RegisterAtexit(CallAddress(&StaticDtor_at_58f8f0)); }  // raw-ok
S3RE_HOOK(0x0058f8e0, AtexitReg_58f8e0, StubFn, Original_AtexitReg_58f8e0, AtexitReg_58f8e0);
std::uint32_t __cdecl AtexitReg_58f960() { return RegisterAtexit(CallAddress(&StaticDtor_at_58f970)); }  // raw-ok
S3RE_HOOK(0x0058f960, AtexitReg_58f960, StubFn, Original_AtexitReg_58f960, AtexitReg_58f960);
std::uint32_t __cdecl StaticDtorReg_7e8630() { return RegisterAtexit(CallAddress(&StaticDtor_7e8630)); }  // raw-ok
S3RE_HOOK(0x005a0940, StaticDtorReg_7e8630, StubFn, Original_StaticDtorReg_7e8630, StaticDtorReg_7e8630);
std::uint32_t __cdecl AtexitReg_5b86c0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x005b86c0, AtexitReg_5b86c0, StubFn, Original_AtexitReg_5b86c0, AtexitReg_5b86c0);
std::uint32_t __cdecl AtexitReg_5b9080() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x005b9080, AtexitReg_5b9080, StubFn, Original_AtexitReg_5b9080, AtexitReg_5b9080);
std::uint32_t __cdecl AtexitReg_5ba2d0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x005ba2d0, AtexitReg_5ba2d0, StubFn, Original_AtexitReg_5ba2d0, AtexitReg_5ba2d0);
std::uint32_t __cdecl AtexitReg_5bdff0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x005bdff0, AtexitReg_5bdff0, StubFn, Original_AtexitReg_5bdff0, AtexitReg_5bdff0);
std::uint32_t __cdecl AtexitReg_5bfda0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x005bfda0, AtexitReg_5bfda0, StubFn, Original_AtexitReg_5bfda0, AtexitReg_5bfda0);
std::uint32_t __cdecl AtexitReg_5c15a0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x005c15a0, AtexitReg_5c15a0, StubFn, Original_AtexitReg_5c15a0, AtexitReg_5c15a0);
std::uint32_t __cdecl AtexitReg_5c3720() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x005c3720, AtexitReg_5c3720, StubFn, Original_AtexitReg_5c3720, AtexitReg_5c3720);
std::uint32_t __cdecl AtexitReg_5c43b0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x005c43b0, AtexitReg_5c43b0, StubFn, Original_AtexitReg_5c43b0, AtexitReg_5c43b0);
std::uint32_t __cdecl AtexitReg_5e1180() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x005e1180, AtexitReg_5e1180, StubFn, Original_AtexitReg_5e1180, AtexitReg_5e1180);
std::uint32_t __cdecl AtexitReg_5f4820() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x005f4820, AtexitReg_5f4820, StubFn, Original_AtexitReg_5f4820, AtexitReg_5f4820);
std::uint32_t __cdecl AtexitReg_5fdaa0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x005fdaa0, AtexitReg_5fdaa0, StubFn, Original_AtexitReg_5fdaa0, AtexitReg_5fdaa0);
std::uint32_t __cdecl AtexitReg_5fdb50() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x005fdb50, AtexitReg_5fdb50, StubFn, Original_AtexitReg_5fdb50, AtexitReg_5fdb50);
std::uint32_t __cdecl AtexitReg_5ffcb0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x005ffcb0, AtexitReg_5ffcb0, StubFn, Original_AtexitReg_5ffcb0, AtexitReg_5ffcb0);
std::uint32_t __cdecl AtexitReg_60b2c0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x0060b2c0, AtexitReg_60b2c0, StubFn, Original_AtexitReg_60b2c0, AtexitReg_60b2c0);
std::uint32_t __cdecl AtexitReg_60b9c0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x0060b9c0, AtexitReg_60b9c0, StubFn, Original_AtexitReg_60b9c0, AtexitReg_60b9c0);
std::uint32_t __cdecl AtexitReg_60df40() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x0060df40, AtexitReg_60df40, StubFn, Original_AtexitReg_60df40, AtexitReg_60df40);
std::uint32_t __cdecl AtexitReg_610140() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x00610140, AtexitReg_610140, StubFn, Original_AtexitReg_610140, AtexitReg_610140);
std::uint32_t __cdecl AtexitReg_610360() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x00610360, AtexitReg_610360, StubFn, Original_AtexitReg_610360, AtexitReg_610360);
std::uint32_t __cdecl AtexitReg_6154b0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x006154b0, AtexitReg_6154b0, StubFn, Original_AtexitReg_6154b0, AtexitReg_6154b0);
std::uint32_t __cdecl AtexitReg_615ba0() { return RegisterAtexit(CallAddress(&StaticDtor_at_615bb0)); }  // raw-ok
S3RE_HOOK(0x00615ba0, AtexitReg_615ba0, StubFn, Original_AtexitReg_615ba0, AtexitReg_615ba0);
std::uint32_t __cdecl AtexitReg_6161d0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x006161d0, AtexitReg_6161d0, StubFn, Original_AtexitReg_6161d0, AtexitReg_6161d0);
std::uint32_t __cdecl AtexitReg_6182b0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x006182b0, AtexitReg_6182b0, StubFn, Original_AtexitReg_6182b0, AtexitReg_6182b0);
std::uint32_t __cdecl AtexitReg_6195b0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x006195b0, AtexitReg_6195b0, StubFn, Original_AtexitReg_6195b0, AtexitReg_6195b0);
std::uint32_t __cdecl AtexitReg_61ab50() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x0061ab50, AtexitReg_61ab50, StubFn, Original_AtexitReg_61ab50, AtexitReg_61ab50);
std::uint32_t __cdecl AtexitReg_61b980() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x0061b980, AtexitReg_61b980, StubFn, Original_AtexitReg_61b980, AtexitReg_61b980);
std::uint32_t __cdecl AtexitReg_61c4e0() { return RegisterAtexit(CallAddress(&game::Hooked_DebugLog)); }  // raw-ok
S3RE_HOOK(0x0061c4e0, AtexitReg_61c4e0, StubFn, Original_AtexitReg_61c4e0, AtexitReg_61c4e0);
std::uint32_t __cdecl AtexitReg_61ca59() { return RegisterAtexit(CallAddress(&StaticDtor_at_61ca65)); }  // raw-ok
S3RE_HOOK(0x0061ca59, AtexitReg_61ca59, StubFn, Original_AtexitReg_61ca59, AtexitReg_61ca59);
std::uint32_t __cdecl StaticDtorReg_7e9228() { return RegisterAtexit(CallAddress(&StaticDtor_7e9228)); }  // raw-ok
S3RE_HOOK(0x0061caa8, StaticDtorReg_7e9228, StubFn, Original_StaticDtorReg_7e9228, StaticDtorReg_7e9228);
std::uint32_t __cdecl AtexitReg_61d66b() { return RegisterAtexit(CallAddress(&StaticDtor_at_61d677)); }  // raw-ok
S3RE_HOOK(0x0061d66b, AtexitReg_61d66b, StubFn, Original_AtexitReg_61d66b, AtexitReg_61d66b);
std::uint32_t __cdecl StaticDtorReg_7e92c8() { return RegisterAtexit(CallAddress(&StaticDtor_7e92c8)); }  // raw-ok
S3RE_HOOK(0x0061d6ba, StaticDtorReg_7e92c8, StubFn, Original_StaticDtorReg_7e92c8, StaticDtorReg_7e92c8);

}  // namespace s3re::msvc6

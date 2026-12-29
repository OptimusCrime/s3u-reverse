// The initializer-table entries of guarded statics: `mov cl,[guard]; mov
// al,1; test al,cl; jne; or cl,al; mov [guard],cl; jmp reg` (bit 0 of the
// guard byte, stored only when clear), then the atexit registration.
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

// Purpose (each): Marks a function-local static as constructed and
// registers its (empty) destructor at program start.
std::uint32_t __cdecl StaticGuardEntry_4a6d80() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_4a6da0)); }  // raw-ok
S3RE_HOOK(0x004a6d80, StaticGuardEntry_4a6d80, StubFn, Original_StaticGuardEntry_4a6d80, StaticGuardEntry_4a6d80);
std::uint32_t __cdecl StaticGuardEntry_5b86a0() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_5b86c0)); }  // raw-ok
S3RE_HOOK(0x005b86a0, StaticGuardEntry_5b86a0, StubFn, Original_StaticGuardEntry_5b86a0, StaticGuardEntry_5b86a0);
std::uint32_t __cdecl StaticGuardEntry_5b9060() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_5b9080)); }  // raw-ok
S3RE_HOOK(0x005b9060, StaticGuardEntry_5b9060, StubFn, Original_StaticGuardEntry_5b9060, StaticGuardEntry_5b9060);
std::uint32_t __cdecl StaticGuardEntry_5ba2b0() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_5ba2d0)); }  // raw-ok
S3RE_HOOK(0x005ba2b0, StaticGuardEntry_5ba2b0, StubFn, Original_StaticGuardEntry_5ba2b0, StaticGuardEntry_5ba2b0);
std::uint32_t __cdecl StaticGuardEntry_5bdfd0() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_5bdff0)); }  // raw-ok
S3RE_HOOK(0x005bdfd0, StaticGuardEntry_5bdfd0, StubFn, Original_StaticGuardEntry_5bdfd0, StaticGuardEntry_5bdfd0);
std::uint32_t __cdecl StaticGuardEntry_5bfd80() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_5bfda0)); }  // raw-ok
S3RE_HOOK(0x005bfd80, StaticGuardEntry_5bfd80, StubFn, Original_StaticGuardEntry_5bfd80, StaticGuardEntry_5bfd80);
std::uint32_t __cdecl StaticGuardEntry_5c1580() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_5c15a0)); }  // raw-ok
S3RE_HOOK(0x005c1580, StaticGuardEntry_5c1580, StubFn, Original_StaticGuardEntry_5c1580, StaticGuardEntry_5c1580);
std::uint32_t __cdecl StaticGuardEntry_5c3700() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_5c3720)); }  // raw-ok
S3RE_HOOK(0x005c3700, StaticGuardEntry_5c3700, StubFn, Original_StaticGuardEntry_5c3700, StaticGuardEntry_5c3700);
std::uint32_t __cdecl StaticGuardEntry_5c4390() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_5c43b0)); }  // raw-ok
S3RE_HOOK(0x005c4390, StaticGuardEntry_5c4390, StubFn, Original_StaticGuardEntry_5c4390, StaticGuardEntry_5c4390);
std::uint32_t __cdecl StaticGuardEntry_5e1160() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_5e1180)); }  // raw-ok
S3RE_HOOK(0x005e1160, StaticGuardEntry_5e1160, StubFn, Original_StaticGuardEntry_5e1160, StaticGuardEntry_5e1160);
std::uint32_t __cdecl StaticGuardEntry_5f4800() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_5f4820)); }  // raw-ok
S3RE_HOOK(0x005f4800, StaticGuardEntry_5f4800, StubFn, Original_StaticGuardEntry_5f4800, StaticGuardEntry_5f4800);
std::uint32_t __cdecl StaticInitEntry_guard7e9724_a() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_5fdaa0)); }  // raw-ok
S3RE_HOOK(0x005fda80, StaticInitEntry_guard7e9724_a, StubFn, Original_StaticInitEntry_guard7e9724_a, StaticInitEntry_guard7e9724_a);
std::uint32_t __cdecl StaticInitEntry_guard7e9724_b() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_5fdb50)); }  // raw-ok
S3RE_HOOK(0x005fdb30, StaticInitEntry_guard7e9724_b, StubFn, Original_StaticInitEntry_guard7e9724_b, StaticInitEntry_guard7e9724_b);
std::uint32_t __cdecl StaticGuardEntry_5ffc90() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_5ffcb0)); }  // raw-ok
S3RE_HOOK(0x005ffc90, StaticGuardEntry_5ffc90, StubFn, Original_StaticGuardEntry_5ffc90, StaticGuardEntry_5ffc90);
std::uint32_t __cdecl StaticGuardEntry_60b2a0() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_60b2c0)); }  // raw-ok
S3RE_HOOK(0x0060b2a0, StaticGuardEntry_60b2a0, StubFn, Original_StaticGuardEntry_60b2a0, StaticGuardEntry_60b2a0);
std::uint32_t __cdecl StaticGuardEntry_60b9a0() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_60b9c0)); }  // raw-ok
S3RE_HOOK(0x0060b9a0, StaticGuardEntry_60b9a0, StubFn, Original_StaticGuardEntry_60b9a0, StaticGuardEntry_60b9a0);
std::uint32_t __cdecl StaticGuardEntry_60df20() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_60df40)); }  // raw-ok
S3RE_HOOK(0x0060df20, StaticGuardEntry_60df20, StubFn, Original_StaticGuardEntry_60df20, StaticGuardEntry_60df20);
std::uint32_t __cdecl StaticGuardEntry_610120() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_610140)); }  // raw-ok
S3RE_HOOK(0x00610120, StaticGuardEntry_610120, StubFn, Original_StaticGuardEntry_610120, StaticGuardEntry_610120);
std::uint32_t __cdecl StaticGuardEntry_610340() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_610360)); }  // raw-ok
S3RE_HOOK(0x00610340, StaticGuardEntry_610340, StubFn, Original_StaticGuardEntry_610340, StaticGuardEntry_610340);
std::uint32_t __cdecl StaticGuardEntry_615490() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_6154b0)); }  // raw-ok
S3RE_HOOK(0x00615490, StaticGuardEntry_615490, StubFn, Original_StaticGuardEntry_615490, StaticGuardEntry_615490);
std::uint32_t __cdecl StaticGuardEntry_6161b0() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_6161d0)); }  // raw-ok
S3RE_HOOK(0x006161b0, StaticGuardEntry_6161b0, StubFn, Original_StaticGuardEntry_6161b0, StaticGuardEntry_6161b0);
std::uint32_t __cdecl StaticGuardEntry_618290() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_6182b0)); }  // raw-ok
S3RE_HOOK(0x00618290, StaticGuardEntry_618290, StubFn, Original_StaticGuardEntry_618290, StaticGuardEntry_618290);
std::uint32_t __cdecl StaticGuardEntry_619590() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_6195b0)); }  // raw-ok
S3RE_HOOK(0x00619590, StaticGuardEntry_619590, StubFn, Original_StaticGuardEntry_619590, StaticGuardEntry_619590);
std::uint32_t __cdecl StaticGuardEntry_61ab30() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_61ab50)); }  // raw-ok
S3RE_HOOK(0x0061ab30, StaticGuardEntry_61ab30, StubFn, Original_StaticGuardEntry_61ab30, StaticGuardEntry_61ab30);
std::uint32_t __cdecl StaticGuardEntry_61b960() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_61b980)); }  // raw-ok
S3RE_HOOK(0x0061b960, StaticGuardEntry_61b960, StubFn, Original_StaticGuardEntry_61b960, StaticGuardEntry_61b960);
std::uint32_t __cdecl StaticGuardEntry_61c4c0() { return GuardThenJump(S3RE_DATA(0x7e9724), CallAddress(&AtexitReg_61c4e0)); }  // raw-ok
S3RE_HOOK(0x0061c4c0, StaticGuardEntry_61c4c0, StubFn, Original_StaticGuardEntry_61c4c0, StaticGuardEntry_61c4c0);

}  // namespace s3re::msvc6

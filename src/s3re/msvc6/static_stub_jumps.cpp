// The initializer-table entries of globals without a destructor: a bare
// `jmp init` (5 bytes, then nop padding to 16), so the initializer's EAX is
// the entry's. Detours hooks them like any function of 5 bytes or more (it
// copies the jump, relocated, into the trampoline). 1,360 of the inits are
// float ratios (static_stub_floats.cpp).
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

// Purpose (each): Runs one global's initializer at program start (an entry
// of the CRT initializer table __xc_a..__xc_z for a global without a
// destructor).
std::uint32_t __cdecl StaticInitEntry_7e138c() { return JumpTo(CallAddress(&StaticInit_7e138c)); }  // raw-ok
S3RE_HOOK(0x00566120, StaticInitEntry_7e138c, StubFn, Original_StaticInitEntry_7e138c, StaticInitEntry_7e138c);
std::uint32_t __cdecl StaticInitEntry_7e1388() { return JumpTo(CallAddress(&StaticInit_7e1388)); }  // raw-ok
S3RE_HOOK(0x00566180, StaticInitEntry_7e1388, StubFn, Original_StaticInitEntry_7e1388, StaticInitEntry_7e1388);
std::uint32_t __cdecl StaticInitEntry_7e1384() { return JumpTo(CallAddress(&StaticInit_7e1384)); }  // raw-ok
S3RE_HOOK(0x005661e0, StaticInitEntry_7e1384, StubFn, Original_StaticInitEntry_7e1384, StaticInitEntry_7e1384);
std::uint32_t __cdecl StaticInitEntry_7e1380() { return JumpTo(CallAddress(&StaticInit_7e1380)); }  // raw-ok
S3RE_HOOK(0x00566240, StaticInitEntry_7e1380, StubFn, Original_StaticInitEntry_7e1380, StaticInitEntry_7e1380);
std::uint32_t __cdecl StaticInitEntry_7e137c() { return JumpTo(CallAddress(&StaticInit_7e137c)); }  // raw-ok
S3RE_HOOK(0x00566290, StaticInitEntry_7e137c, StubFn, Original_StaticInitEntry_7e137c, StaticInitEntry_7e137c);
std::uint32_t __cdecl StaticInitEntry_7e1378() { return JumpTo(CallAddress(&StaticInit_7e1378)); }  // raw-ok
S3RE_HOOK(0x005662f0, StaticInitEntry_7e1378, StubFn, Original_StaticInitEntry_7e1378, StaticInitEntry_7e1378);
std::uint32_t __cdecl StaticInitEntry_7e1374() { return JumpTo(CallAddress(&StaticInit_7e1374)); }  // raw-ok
S3RE_HOOK(0x00566340, StaticInitEntry_7e1374, StubFn, Original_StaticInitEntry_7e1374, StaticInitEntry_7e1374);
std::uint32_t __cdecl StaticInitEntry_7e1370() { return JumpTo(CallAddress(&StaticInit_7e1370)); }  // raw-ok
S3RE_HOOK(0x00566390, StaticInitEntry_7e1370, StubFn, Original_StaticInitEntry_7e1370, StaticInitEntry_7e1370);
std::uint32_t __cdecl StaticInitEntry_7e136c() { return JumpTo(CallAddress(&StaticInit_7e136c)); }  // raw-ok
S3RE_HOOK(0x005663f0, StaticInitEntry_7e136c, StubFn, Original_StaticInitEntry_7e136c, StaticInitEntry_7e136c);
std::uint32_t __cdecl StaticInitEntry_7e1368() { return JumpTo(CallAddress(&StaticInit_7e1368)); }  // raw-ok
S3RE_HOOK(0x00566440, StaticInitEntry_7e1368, StubFn, Original_StaticInitEntry_7e1368, StaticInitEntry_7e1368);
std::uint32_t __cdecl StaticInitEntry_7e1364() { return JumpTo(CallAddress(&StaticInit_7e1364)); }  // raw-ok
S3RE_HOOK(0x00566490, StaticInitEntry_7e1364, StubFn, Original_StaticInitEntry_7e1364, StaticInitEntry_7e1364);
std::uint32_t __cdecl StaticInitEntry_7e1360() { return JumpTo(CallAddress(&StaticInit_7e1360)); }  // raw-ok
S3RE_HOOK(0x005664f0, StaticInitEntry_7e1360, StubFn, Original_StaticInitEntry_7e1360, StaticInitEntry_7e1360);
std::uint32_t __cdecl StaticInitEntry_7e135c() { return JumpTo(CallAddress(&StaticInit_7e135c)); }  // raw-ok
S3RE_HOOK(0x00566540, StaticInitEntry_7e135c, StubFn, Original_StaticInitEntry_7e135c, StaticInitEntry_7e135c);
std::uint32_t __cdecl StaticInitEntry_7e1358() { return JumpTo(CallAddress(&StaticInit_7e1358)); }  // raw-ok
S3RE_HOOK(0x00566590, StaticInitEntry_7e1358, StubFn, Original_StaticInitEntry_7e1358, StaticInitEntry_7e1358);
std::uint32_t __cdecl StaticInitEntry_7e1354() { return JumpTo(CallAddress(&StaticInit_7e1354)); }  // raw-ok
S3RE_HOOK(0x005665f0, StaticInitEntry_7e1354, StubFn, Original_StaticInitEntry_7e1354, StaticInitEntry_7e1354);
std::uint32_t __cdecl StaticInitEntry_7e1350() { return JumpTo(CallAddress(&StaticInit_7e1350)); }  // raw-ok
S3RE_HOOK(0x00566650, StaticInitEntry_7e1350, StubFn, Original_StaticInitEntry_7e1350, StaticInitEntry_7e1350);
std::uint32_t __cdecl StaticInitEntry_7e134c() { return JumpTo(CallAddress(&StaticInit_7e134c)); }  // raw-ok
S3RE_HOOK(0x005666a0, StaticInitEntry_7e134c, StubFn, Original_StaticInitEntry_7e134c, StaticInitEntry_7e134c);
std::uint32_t __cdecl StaticInitEntry_7e1348() { return JumpTo(CallAddress(&StaticInit_7e1348)); }  // raw-ok
S3RE_HOOK(0x00566700, StaticInitEntry_7e1348, StubFn, Original_StaticInitEntry_7e1348, StaticInitEntry_7e1348);
std::uint32_t __cdecl StaticInitEntry_7e1344() { return JumpTo(CallAddress(&StaticInit_7e1344)); }  // raw-ok
S3RE_HOOK(0x00566760, StaticInitEntry_7e1344, StubFn, Original_StaticInitEntry_7e1344, StaticInitEntry_7e1344);
std::uint32_t __cdecl StaticInitEntry_7e1340() { return JumpTo(CallAddress(&StaticInit_7e1340)); }  // raw-ok
S3RE_HOOK(0x005667b0, StaticInitEntry_7e1340, StubFn, Original_StaticInitEntry_7e1340, StaticInitEntry_7e1340);
std::uint32_t __cdecl StaticInitEntry_7e133c() { return JumpTo(CallAddress(&StaticInit_7e133c)); }  // raw-ok
S3RE_HOOK(0x00566800, StaticInitEntry_7e133c, StubFn, Original_StaticInitEntry_7e133c, StaticInitEntry_7e133c);
std::uint32_t __cdecl StaticInitEntry_7e1338() { return JumpTo(CallAddress(&StaticInit_7e1338)); }  // raw-ok
S3RE_HOOK(0x00566860, StaticInitEntry_7e1338, StubFn, Original_StaticInitEntry_7e1338, StaticInitEntry_7e1338);
std::uint32_t __cdecl StaticInitEntry_7e1334() { return JumpTo(CallAddress(&StaticInit_7e1334)); }  // raw-ok
S3RE_HOOK(0x005668b0, StaticInitEntry_7e1334, StubFn, Original_StaticInitEntry_7e1334, StaticInitEntry_7e1334);
std::uint32_t __cdecl StaticInitEntry_7e1330() { return JumpTo(CallAddress(&StaticInit_7e1330)); }  // raw-ok
S3RE_HOOK(0x00566900, StaticInitEntry_7e1330, StubFn, Original_StaticInitEntry_7e1330, StaticInitEntry_7e1330);
std::uint32_t __cdecl StaticInitEntry_7e132c() { return JumpTo(CallAddress(&StaticInit_7e132c)); }  // raw-ok
S3RE_HOOK(0x00566960, StaticInitEntry_7e132c, StubFn, Original_StaticInitEntry_7e132c, StaticInitEntry_7e132c);
std::uint32_t __cdecl StaticInitEntry_7e1328() { return JumpTo(CallAddress(&StaticInit_7e1328)); }  // raw-ok
S3RE_HOOK(0x005669b0, StaticInitEntry_7e1328, StubFn, Original_StaticInitEntry_7e1328, StaticInitEntry_7e1328);
std::uint32_t __cdecl StaticInitEntry_7e1324() { return JumpTo(CallAddress(&StaticInit_7e1324)); }  // raw-ok
S3RE_HOOK(0x00566a00, StaticInitEntry_7e1324, StubFn, Original_StaticInitEntry_7e1324, StaticInitEntry_7e1324);
std::uint32_t __cdecl StaticInitEntry_7e1320() { return JumpTo(CallAddress(&StaticInit_7e1320)); }  // raw-ok
S3RE_HOOK(0x00566a60, StaticInitEntry_7e1320, StubFn, Original_StaticInitEntry_7e1320, StaticInitEntry_7e1320);
std::uint32_t __cdecl StaticInitEntry_7e131c() { return JumpTo(CallAddress(&StaticInit_7e131c)); }  // raw-ok
S3RE_HOOK(0x00566ab0, StaticInitEntry_7e131c, StubFn, Original_StaticInitEntry_7e131c, StaticInitEntry_7e131c);
std::uint32_t __cdecl StaticInitEntry_7e1318() { return JumpTo(CallAddress(&StaticInit_7e1318)); }  // raw-ok
S3RE_HOOK(0x00566b00, StaticInitEntry_7e1318, StubFn, Original_StaticInitEntry_7e1318, StaticInitEntry_7e1318);
std::uint32_t __cdecl StaticInitEntry_7e1314() { return JumpTo(CallAddress(&StaticInit_7e1314)); }  // raw-ok
S3RE_HOOK(0x00566b60, StaticInitEntry_7e1314, StubFn, Original_StaticInitEntry_7e1314, StaticInitEntry_7e1314);
std::uint32_t __cdecl StaticInitEntry_7e1310() { return JumpTo(CallAddress(&StaticInit_7e1310)); }  // raw-ok
S3RE_HOOK(0x00566bc0, StaticInitEntry_7e1310, StubFn, Original_StaticInitEntry_7e1310, StaticInitEntry_7e1310);
std::uint32_t __cdecl StaticInitEntry_7e130c() { return JumpTo(CallAddress(&StaticInit_7e130c)); }  // raw-ok
S3RE_HOOK(0x00566c10, StaticInitEntry_7e130c, StubFn, Original_StaticInitEntry_7e130c, StaticInitEntry_7e130c);
std::uint32_t __cdecl StaticInitEntry_7e1308() { return JumpTo(CallAddress(&StaticInit_7e1308)); }  // raw-ok
S3RE_HOOK(0x00566c70, StaticInitEntry_7e1308, StubFn, Original_StaticInitEntry_7e1308, StaticInitEntry_7e1308);
std::uint32_t __cdecl StaticInitEntry_7e1304() { return JumpTo(CallAddress(&StaticInit_7e1304)); }  // raw-ok
S3RE_HOOK(0x00566cd0, StaticInitEntry_7e1304, StubFn, Original_StaticInitEntry_7e1304, StaticInitEntry_7e1304);
std::uint32_t __cdecl StaticInitEntry_7e1300() { return JumpTo(CallAddress(&StaticInit_7e1300)); }  // raw-ok
S3RE_HOOK(0x00566d20, StaticInitEntry_7e1300, StubFn, Original_StaticInitEntry_7e1300, StaticInitEntry_7e1300);
std::uint32_t __cdecl StaticInitEntry_7e12fc() { return JumpTo(CallAddress(&StaticInit_7e12fc)); }  // raw-ok
S3RE_HOOK(0x00566d70, StaticInitEntry_7e12fc, StubFn, Original_StaticInitEntry_7e12fc, StaticInitEntry_7e12fc);
std::uint32_t __cdecl StaticInitEntry_7e12f8() { return JumpTo(CallAddress(&StaticInit_7e12f8)); }  // raw-ok
S3RE_HOOK(0x00566dd0, StaticInitEntry_7e12f8, StubFn, Original_StaticInitEntry_7e12f8, StaticInitEntry_7e12f8);
std::uint32_t __cdecl StaticInitEntry_7e12f4() { return JumpTo(CallAddress(&StaticInit_7e12f4)); }  // raw-ok
S3RE_HOOK(0x00566e20, StaticInitEntry_7e12f4, StubFn, Original_StaticInitEntry_7e12f4, StaticInitEntry_7e12f4);
std::uint32_t __cdecl StaticInitEntry_7e12f0() { return JumpTo(CallAddress(&StaticInit_7e12f0)); }  // raw-ok
S3RE_HOOK(0x00566e70, StaticInitEntry_7e12f0, StubFn, Original_StaticInitEntry_7e12f0, StaticInitEntry_7e12f0);
std::uint32_t __cdecl StaticInitEntry_7e12ec() { return JumpTo(CallAddress(&StaticInit_7e12ec)); }  // raw-ok
S3RE_HOOK(0x00566ed0, StaticInitEntry_7e12ec, StubFn, Original_StaticInitEntry_7e12ec, StaticInitEntry_7e12ec);
std::uint32_t __cdecl StaticInitEntry_7e12e8() { return JumpTo(CallAddress(&StaticInit_7e12e8)); }  // raw-ok
S3RE_HOOK(0x00566f20, StaticInitEntry_7e12e8, StubFn, Original_StaticInitEntry_7e12e8, StaticInitEntry_7e12e8);
std::uint32_t __cdecl StaticInitEntry_7e12e4() { return JumpTo(CallAddress(&StaticInit_7e12e4)); }  // raw-ok
S3RE_HOOK(0x00566f70, StaticInitEntry_7e12e4, StubFn, Original_StaticInitEntry_7e12e4, StaticInitEntry_7e12e4);
std::uint32_t __cdecl StaticInitEntry_7e12e0() { return JumpTo(CallAddress(&StaticInit_7e12e0)); }  // raw-ok
S3RE_HOOK(0x00566fd0, StaticInitEntry_7e12e0, StubFn, Original_StaticInitEntry_7e12e0, StaticInitEntry_7e12e0);
std::uint32_t __cdecl StaticInitEntry_7e12dc() { return JumpTo(CallAddress(&StaticInit_7e12dc)); }  // raw-ok
S3RE_HOOK(0x00567020, StaticInitEntry_7e12dc, StubFn, Original_StaticInitEntry_7e12dc, StaticInitEntry_7e12dc);
std::uint32_t __cdecl StaticInitEntry_7e12d8() { return JumpTo(CallAddress(&StaticInit_7e12d8)); }  // raw-ok
S3RE_HOOK(0x00567070, StaticInitEntry_7e12d8, StubFn, Original_StaticInitEntry_7e12d8, StaticInitEntry_7e12d8);
std::uint32_t __cdecl StaticInitEntry_7e12d4() { return JumpTo(CallAddress(&StaticInit_7e12d4)); }  // raw-ok
S3RE_HOOK(0x005670d0, StaticInitEntry_7e12d4, StubFn, Original_StaticInitEntry_7e12d4, StaticInitEntry_7e12d4);
std::uint32_t __cdecl StaticInitEntry_7e12d0() { return JumpTo(CallAddress(&StaticInit_7e12d0)); }  // raw-ok
S3RE_HOOK(0x00567130, StaticInitEntry_7e12d0, StubFn, Original_StaticInitEntry_7e12d0, StaticInitEntry_7e12d0);
std::uint32_t __cdecl StaticInitEntry_7e12cc() { return JumpTo(CallAddress(&StaticInit_7e12cc)); }  // raw-ok
S3RE_HOOK(0x00567180, StaticInitEntry_7e12cc, StubFn, Original_StaticInitEntry_7e12cc, StaticInitEntry_7e12cc);
std::uint32_t __cdecl StaticInitEntry_7e12c8() { return JumpTo(CallAddress(&StaticInit_7e12c8)); }  // raw-ok
S3RE_HOOK(0x005671e0, StaticInitEntry_7e12c8, StubFn, Original_StaticInitEntry_7e12c8, StaticInitEntry_7e12c8);
std::uint32_t __cdecl StaticInitEntry_7e12c4() { return JumpTo(CallAddress(&StaticInit_7e12c4)); }  // raw-ok
S3RE_HOOK(0x00567240, StaticInitEntry_7e12c4, StubFn, Original_StaticInitEntry_7e12c4, StaticInitEntry_7e12c4);
std::uint32_t __cdecl StaticInitEntry_7e12c0() { return JumpTo(CallAddress(&StaticInit_7e12c0)); }  // raw-ok
S3RE_HOOK(0x00567290, StaticInitEntry_7e12c0, StubFn, Original_StaticInitEntry_7e12c0, StaticInitEntry_7e12c0);
std::uint32_t __cdecl StaticInitEntry_7e12bc() { return JumpTo(CallAddress(&StaticInit_7e12bc)); }  // raw-ok
S3RE_HOOK(0x005672e0, StaticInitEntry_7e12bc, StubFn, Original_StaticInitEntry_7e12bc, StaticInitEntry_7e12bc);
std::uint32_t __cdecl StaticInitEntry_7e12b8() { return JumpTo(CallAddress(&StaticInit_7e12b8)); }  // raw-ok
S3RE_HOOK(0x00567340, StaticInitEntry_7e12b8, StubFn, Original_StaticInitEntry_7e12b8, StaticInitEntry_7e12b8);
std::uint32_t __cdecl StaticInitEntry_7e12b4() { return JumpTo(CallAddress(&StaticInit_7e12b4)); }  // raw-ok
S3RE_HOOK(0x00567390, StaticInitEntry_7e12b4, StubFn, Original_StaticInitEntry_7e12b4, StaticInitEntry_7e12b4);
std::uint32_t __cdecl StaticInitEntry_7e12b0() { return JumpTo(CallAddress(&StaticInit_7e12b0)); }  // raw-ok
S3RE_HOOK(0x005673e0, StaticInitEntry_7e12b0, StubFn, Original_StaticInitEntry_7e12b0, StaticInitEntry_7e12b0);
std::uint32_t __cdecl StaticInitEntry_7e12ac() { return JumpTo(CallAddress(&StaticInit_7e12ac)); }  // raw-ok
S3RE_HOOK(0x00567440, StaticInitEntry_7e12ac, StubFn, Original_StaticInitEntry_7e12ac, StaticInitEntry_7e12ac);
std::uint32_t __cdecl StaticInitEntry_7e12a8() { return JumpTo(CallAddress(&StaticInit_7e12a8)); }  // raw-ok
S3RE_HOOK(0x00567490, StaticInitEntry_7e12a8, StubFn, Original_StaticInitEntry_7e12a8, StaticInitEntry_7e12a8);
std::uint32_t __cdecl StaticInitEntry_7e12a4() { return JumpTo(CallAddress(&StaticInit_7e12a4)); }  // raw-ok
S3RE_HOOK(0x005674e0, StaticInitEntry_7e12a4, StubFn, Original_StaticInitEntry_7e12a4, StaticInitEntry_7e12a4);
std::uint32_t __cdecl StaticInitEntry_7e12a0() { return JumpTo(CallAddress(&StaticInit_7e12a0)); }  // raw-ok
S3RE_HOOK(0x00567540, StaticInitEntry_7e12a0, StubFn, Original_StaticInitEntry_7e12a0, StaticInitEntry_7e12a0);
std::uint32_t __cdecl StaticInitEntry_7e129c() { return JumpTo(CallAddress(&StaticInit_7e129c)); }  // raw-ok
S3RE_HOOK(0x00567590, StaticInitEntry_7e129c, StubFn, Original_StaticInitEntry_7e129c, StaticInitEntry_7e129c);
std::uint32_t __cdecl StaticInitEntry_7e1298() { return JumpTo(CallAddress(&StaticInit_7e1298)); }  // raw-ok
S3RE_HOOK(0x005675e0, StaticInitEntry_7e1298, StubFn, Original_StaticInitEntry_7e1298, StaticInitEntry_7e1298);
std::uint32_t __cdecl StaticInitEntry_7e1294() { return JumpTo(CallAddress(&StaticInit_7e1294)); }  // raw-ok
S3RE_HOOK(0x00567640, StaticInitEntry_7e1294, StubFn, Original_StaticInitEntry_7e1294, StaticInitEntry_7e1294);
std::uint32_t __cdecl StaticInitEntry_7e1290() { return JumpTo(CallAddress(&StaticInit_7e1290)); }  // raw-ok
S3RE_HOOK(0x005676a0, StaticInitEntry_7e1290, StubFn, Original_StaticInitEntry_7e1290, StaticInitEntry_7e1290);
std::uint32_t __cdecl StaticInitEntry_7e128c() { return JumpTo(CallAddress(&StaticInit_7e128c)); }  // raw-ok
S3RE_HOOK(0x005676f0, StaticInitEntry_7e128c, StubFn, Original_StaticInitEntry_7e128c, StaticInitEntry_7e128c);
std::uint32_t __cdecl StaticInitEntry_7e1288() { return JumpTo(CallAddress(&StaticInit_7e1288)); }  // raw-ok
S3RE_HOOK(0x00567750, StaticInitEntry_7e1288, StubFn, Original_StaticInitEntry_7e1288, StaticInitEntry_7e1288);
std::uint32_t __cdecl StaticInitEntry_7e1284() { return JumpTo(CallAddress(&StaticInit_7e1284)); }  // raw-ok
S3RE_HOOK(0x005677b0, StaticInitEntry_7e1284, StubFn, Original_StaticInitEntry_7e1284, StaticInitEntry_7e1284);
std::uint32_t __cdecl StaticInitEntry_7e1280() { return JumpTo(CallAddress(&StaticInit_7e1280)); }  // raw-ok
S3RE_HOOK(0x00567800, StaticInitEntry_7e1280, StubFn, Original_StaticInitEntry_7e1280, StaticInitEntry_7e1280);
std::uint32_t __cdecl StaticInitEntry_at_589820() { return JumpTo(CallAddress(&StaticInit_at_589830)); }  // raw-ok
S3RE_HOOK(0x00589820, StaticInitEntry_at_589820, StubFn, Original_StaticInitEntry_at_589820, StaticInitEntry_at_589820);
std::uint32_t __cdecl StaticInitEntry_7e5ef8() { return JumpTo(CallAddress(&StaticInit_7e5ef8)); }  // raw-ok
S3RE_HOOK(0x0058f810, StaticInitEntry_7e5ef8, StubFn, Original_StaticInitEntry_7e5ef8, StaticInitEntry_7e5ef8);
std::uint32_t __cdecl StaticInitEntry_7e5de8() { return JumpTo(CallAddress(&StaticInit_7e5de8)); }  // raw-ok
S3RE_HOOK(0x0058f830, StaticInitEntry_7e5de8, StubFn, Original_StaticInitEntry_7e5de8, StaticInitEntry_7e5de8);
std::uint32_t __cdecl StaticInitEntry_at_58f850() { return JumpTo(CallAddress(&StaticInit_at_58f860)); }  // raw-ok
S3RE_HOOK(0x0058f850, StaticInitEntry_at_58f850, StubFn, Original_StaticInitEntry_at_58f850, StaticInitEntry_at_58f850);
std::uint32_t __cdecl StaticInitEntry_7e58c8() { return JumpTo(CallAddress(&StaticInit_7e58c8)); }  // raw-ok
S3RE_HOOK(0x0058f870, StaticInitEntry_7e58c8, StubFn, Original_StaticInitEntry_7e58c8, StaticInitEntry_7e58c8);
std::uint32_t __cdecl StaticInitEntry_7e37d0() { return JumpTo(CallAddress(&StaticInit_7e37d0)); }  // raw-ok
S3RE_HOOK(0x0058f890, StaticInitEntry_7e37d0, StubFn, Original_StaticInitEntry_7e37d0, StaticInitEntry_7e37d0);
std::uint32_t __cdecl StaticInitEntry_at_60b9d0() { return JumpTo(CallAddress(&StaticInit_at_60b9e0)); }  // raw-ok
S3RE_HOOK(0x0060b9d0, StaticInitEntry_at_60b9d0, StubFn, Original_StaticInitEntry_at_60b9d0, StaticInitEntry_at_60b9d0);

}  // namespace s3re::msvc6

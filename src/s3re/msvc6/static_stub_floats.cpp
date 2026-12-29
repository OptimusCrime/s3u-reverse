// The initializers of `static const float name = (a1 - a0) / (float)(b1 -
// b0);` with a* and b* unsigned 8- or 16-bit fields of constant structures:
// the compiler does not fold them, so it emits x87 code (fild of the int
// difference, fidiv by the other, fstp to the float). Each object file that
// includes the header gets its own copy, hence 1,360 of them.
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

// Purpose (each): Computes one global float constant (a ratio of two
// differences of 8/16-bit values in .rdata, probably screen layout
// coordinates) at program start.
void __cdecl StaticInit_7e138c() { FloatRatio(S3RE_DATA(0x7e138c), {S3RE_DATA(0x65a86a), 2}, {S3RE_DATA(0x65a868), 2}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x00566130, StaticInit_7e138c, VoidStubFn, Original_StaticInit_7e138c, StaticInit_7e138c);
void __cdecl StaticInit_7e1388() { FloatRatio(S3RE_DATA(0x7e1388), {S3RE_DATA(0x65a86c), 2}, {S3RE_DATA(0x65a86a), 2}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x00566190, StaticInit_7e1388, VoidStubFn, Original_StaticInit_7e1388, StaticInit_7e1388);
void __cdecl StaticInit_7e1384() { FloatRatio(S3RE_DATA(0x7e1384), {S3RE_DATA(0x65a86e), 2}, {S3RE_DATA(0x65a86c), 2}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x005661f0, StaticInit_7e1384, VoidStubFn, Original_StaticInit_7e1384, StaticInit_7e1384);
void __cdecl StaticInit_7e1380() { FloatRatio(S3RE_DATA(0x7e1380), {S3RE_DATA(0x65a870), 2}, {S3RE_DATA(0x65a86e), 2}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x00566250, StaticInit_7e1380, VoidStubFn, Original_StaticInit_7e1380, StaticInit_7e1380);
void __cdecl StaticInit_7e137c() { FloatRatio(S3RE_DATA(0x7e137c), {S3RE_DATA(0x65a88d), 1}, {S3RE_DATA(0x65a88c), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x005662a0, StaticInit_7e137c, VoidStubFn, Original_StaticInit_7e137c, StaticInit_7e137c);
void __cdecl StaticInit_7e1378() { FloatRatio(S3RE_DATA(0x7e1378), {S3RE_DATA(0x65a88e), 1}, {S3RE_DATA(0x65a88d), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x00566300, StaticInit_7e1378, VoidStubFn, Original_StaticInit_7e1378, StaticInit_7e1378);
void __cdecl StaticInit_7e1374() { FloatRatio(S3RE_DATA(0x7e1374), {S3RE_DATA(0x65a88f), 1}, {S3RE_DATA(0x65a88e), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x00566350, StaticInit_7e1374, VoidStubFn, Original_StaticInit_7e1374, StaticInit_7e1374);
void __cdecl StaticInit_7e1370() { FloatRatio(S3RE_DATA(0x7e1370), {S3RE_DATA(0x65a890), 1}, {S3RE_DATA(0x65a88f), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x005663a0, StaticInit_7e1370, VoidStubFn, Original_StaticInit_7e1370, StaticInit_7e1370);
void __cdecl StaticInit_7e136c() { FloatRatio(S3RE_DATA(0x7e136c), {S3RE_DATA(0x65a892), 1}, {S3RE_DATA(0x65a891), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x00566400, StaticInit_7e136c, VoidStubFn, Original_StaticInit_7e136c, StaticInit_7e136c);
void __cdecl StaticInit_7e1368() { FloatRatio(S3RE_DATA(0x7e1368), {S3RE_DATA(0x65a893), 1}, {S3RE_DATA(0x65a892), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x00566450, StaticInit_7e1368, VoidStubFn, Original_StaticInit_7e1368, StaticInit_7e1368);
void __cdecl StaticInit_7e1364() { FloatRatio(S3RE_DATA(0x7e1364), {S3RE_DATA(0x65a894), 1}, {S3RE_DATA(0x65a893), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x005664a0, StaticInit_7e1364, VoidStubFn, Original_StaticInit_7e1364, StaticInit_7e1364);
void __cdecl StaticInit_7e1360() { FloatRatio(S3RE_DATA(0x7e1360), {S3RE_DATA(0x65a895), 1}, {S3RE_DATA(0x65a894), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x00566500, StaticInit_7e1360, VoidStubFn, Original_StaticInit_7e1360, StaticInit_7e1360);
void __cdecl StaticInit_7e135c() { FloatRatio(S3RE_DATA(0x7e135c), {S3RE_DATA(0x65a897), 1}, {S3RE_DATA(0x65a896), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x00566550, StaticInit_7e135c, VoidStubFn, Original_StaticInit_7e135c, StaticInit_7e135c);
void __cdecl StaticInit_7e1358() { FloatRatio(S3RE_DATA(0x7e1358), {S3RE_DATA(0x65a898), 1}, {S3RE_DATA(0x65a897), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x005665a0, StaticInit_7e1358, VoidStubFn, Original_StaticInit_7e1358, StaticInit_7e1358);
void __cdecl StaticInit_7e1354() { FloatRatio(S3RE_DATA(0x7e1354), {S3RE_DATA(0x65a899), 1}, {S3RE_DATA(0x65a898), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x00566600, StaticInit_7e1354, VoidStubFn, Original_StaticInit_7e1354, StaticInit_7e1354);
void __cdecl StaticInit_7e1350() { FloatRatio(S3RE_DATA(0x7e1350), {S3RE_DATA(0x65a89a), 1}, {S3RE_DATA(0x65a899), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x00566660, StaticInit_7e1350, VoidStubFn, Original_StaticInit_7e1350, StaticInit_7e1350);
void __cdecl StaticInit_7e134c() { FloatRatio(S3RE_DATA(0x7e134c), {S3RE_DATA(0x65a89c), 1}, {S3RE_DATA(0x65a89b), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x005666b0, StaticInit_7e134c, VoidStubFn, Original_StaticInit_7e134c, StaticInit_7e134c);
void __cdecl StaticInit_7e1348() { FloatRatio(S3RE_DATA(0x7e1348), {S3RE_DATA(0x65a89d), 1}, {S3RE_DATA(0x65a89c), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x00566710, StaticInit_7e1348, VoidStubFn, Original_StaticInit_7e1348, StaticInit_7e1348);
void __cdecl StaticInit_7e1344() { FloatRatio(S3RE_DATA(0x7e1344), {S3RE_DATA(0x65a89e), 1}, {S3RE_DATA(0x65a89d), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x00566770, StaticInit_7e1344, VoidStubFn, Original_StaticInit_7e1344, StaticInit_7e1344);
void __cdecl StaticInit_7e1340() { FloatRatio(S3RE_DATA(0x7e1340), {S3RE_DATA(0x65a89f), 1}, {S3RE_DATA(0x65a89e), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x005667c0, StaticInit_7e1340, VoidStubFn, Original_StaticInit_7e1340, StaticInit_7e1340);
void __cdecl StaticInit_7e133c() { FloatRatio(S3RE_DATA(0x7e133c), {S3RE_DATA(0x65a8a1), 1}, {S3RE_DATA(0x65a8a0), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x00566810, StaticInit_7e133c, VoidStubFn, Original_StaticInit_7e133c, StaticInit_7e133c);
void __cdecl StaticInit_7e1338() { FloatRatio(S3RE_DATA(0x7e1338), {S3RE_DATA(0x65a8a2), 1}, {S3RE_DATA(0x65a8a1), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x00566870, StaticInit_7e1338, VoidStubFn, Original_StaticInit_7e1338, StaticInit_7e1338);
void __cdecl StaticInit_7e1334() { FloatRatio(S3RE_DATA(0x7e1334), {S3RE_DATA(0x65a8a3), 1}, {S3RE_DATA(0x65a8a2), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x005668c0, StaticInit_7e1334, VoidStubFn, Original_StaticInit_7e1334, StaticInit_7e1334);
void __cdecl StaticInit_7e1330() { FloatRatio(S3RE_DATA(0x7e1330), {S3RE_DATA(0x65a8a4), 1}, {S3RE_DATA(0x65a8a3), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x00566910, StaticInit_7e1330, VoidStubFn, Original_StaticInit_7e1330, StaticInit_7e1330);
void __cdecl StaticInit_7e132c() { FloatRatio(S3RE_DATA(0x7e132c), {S3RE_DATA(0x65a8a6), 1}, {S3RE_DATA(0x65a8a5), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x00566970, StaticInit_7e132c, VoidStubFn, Original_StaticInit_7e132c, StaticInit_7e132c);
void __cdecl StaticInit_7e1328() { FloatRatio(S3RE_DATA(0x7e1328), {S3RE_DATA(0x65a8a7), 1}, {S3RE_DATA(0x65a8a6), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x005669c0, StaticInit_7e1328, VoidStubFn, Original_StaticInit_7e1328, StaticInit_7e1328);
void __cdecl StaticInit_7e1324() { FloatRatio(S3RE_DATA(0x7e1324), {S3RE_DATA(0x65a8a8), 1}, {S3RE_DATA(0x65a8a7), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x00566a10, StaticInit_7e1324, VoidStubFn, Original_StaticInit_7e1324, StaticInit_7e1324);
void __cdecl StaticInit_7e1320() { FloatRatio(S3RE_DATA(0x7e1320), {S3RE_DATA(0x65a8a9), 1}, {S3RE_DATA(0x65a8a8), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x00566a70, StaticInit_7e1320, VoidStubFn, Original_StaticInit_7e1320, StaticInit_7e1320);
void __cdecl StaticInit_7e131c() { FloatRatio(S3RE_DATA(0x7e131c), {S3RE_DATA(0x65a8ab), 1}, {S3RE_DATA(0x65a8aa), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x00566ac0, StaticInit_7e131c, VoidStubFn, Original_StaticInit_7e131c, StaticInit_7e131c);
void __cdecl StaticInit_7e1318() { FloatRatio(S3RE_DATA(0x7e1318), {S3RE_DATA(0x65a8ac), 1}, {S3RE_DATA(0x65a8ab), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x00566b10, StaticInit_7e1318, VoidStubFn, Original_StaticInit_7e1318, StaticInit_7e1318);
void __cdecl StaticInit_7e1314() { FloatRatio(S3RE_DATA(0x7e1314), {S3RE_DATA(0x65a8ad), 1}, {S3RE_DATA(0x65a8ac), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x00566b70, StaticInit_7e1314, VoidStubFn, Original_StaticInit_7e1314, StaticInit_7e1314);
void __cdecl StaticInit_7e1310() { FloatRatio(S3RE_DATA(0x7e1310), {S3RE_DATA(0x65a8ae), 1}, {S3RE_DATA(0x65a8ad), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x00566bd0, StaticInit_7e1310, VoidStubFn, Original_StaticInit_7e1310, StaticInit_7e1310);
void __cdecl StaticInit_7e130c() { FloatRatio(S3RE_DATA(0x7e130c), {S3RE_DATA(0x65a8b0), 1}, {S3RE_DATA(0x65a8af), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x00566c20, StaticInit_7e130c, VoidStubFn, Original_StaticInit_7e130c, StaticInit_7e130c);
void __cdecl StaticInit_7e1308() { FloatRatio(S3RE_DATA(0x7e1308), {S3RE_DATA(0x65a8b1), 1}, {S3RE_DATA(0x65a8b0), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x00566c80, StaticInit_7e1308, VoidStubFn, Original_StaticInit_7e1308, StaticInit_7e1308);
void __cdecl StaticInit_7e1304() { FloatRatio(S3RE_DATA(0x7e1304), {S3RE_DATA(0x65a8b2), 1}, {S3RE_DATA(0x65a8b1), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x00566ce0, StaticInit_7e1304, VoidStubFn, Original_StaticInit_7e1304, StaticInit_7e1304);
void __cdecl StaticInit_7e1300() { FloatRatio(S3RE_DATA(0x7e1300), {S3RE_DATA(0x65a8b3), 1}, {S3RE_DATA(0x65a8b2), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x00566d30, StaticInit_7e1300, VoidStubFn, Original_StaticInit_7e1300, StaticInit_7e1300);
void __cdecl StaticInit_7e12fc() { FloatRatio(S3RE_DATA(0x7e12fc), {S3RE_DATA(0x65a8b5), 1}, {S3RE_DATA(0x65a8b4), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x00566d80, StaticInit_7e12fc, VoidStubFn, Original_StaticInit_7e12fc, StaticInit_7e12fc);
void __cdecl StaticInit_7e12f8() { FloatRatio(S3RE_DATA(0x7e12f8), {S3RE_DATA(0x65a8b6), 1}, {S3RE_DATA(0x65a8b5), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x00566de0, StaticInit_7e12f8, VoidStubFn, Original_StaticInit_7e12f8, StaticInit_7e12f8);
void __cdecl StaticInit_7e12f4() { FloatRatio(S3RE_DATA(0x7e12f4), {S3RE_DATA(0x65a8b7), 1}, {S3RE_DATA(0x65a8b6), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x00566e30, StaticInit_7e12f4, VoidStubFn, Original_StaticInit_7e12f4, StaticInit_7e12f4);
void __cdecl StaticInit_7e12f0() { FloatRatio(S3RE_DATA(0x7e12f0), {S3RE_DATA(0x65a8b8), 1}, {S3RE_DATA(0x65a8b7), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x00566e80, StaticInit_7e12f0, VoidStubFn, Original_StaticInit_7e12f0, StaticInit_7e12f0);
void __cdecl StaticInit_7e12ec() { FloatRatio(S3RE_DATA(0x7e12ec), {S3RE_DATA(0x65a8ba), 1}, {S3RE_DATA(0x65a8b9), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x00566ee0, StaticInit_7e12ec, VoidStubFn, Original_StaticInit_7e12ec, StaticInit_7e12ec);
void __cdecl StaticInit_7e12e8() { FloatRatio(S3RE_DATA(0x7e12e8), {S3RE_DATA(0x65a8bb), 1}, {S3RE_DATA(0x65a8ba), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x00566f30, StaticInit_7e12e8, VoidStubFn, Original_StaticInit_7e12e8, StaticInit_7e12e8);
void __cdecl StaticInit_7e12e4() { FloatRatio(S3RE_DATA(0x7e12e4), {S3RE_DATA(0x65a8bc), 1}, {S3RE_DATA(0x65a8bb), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x00566f80, StaticInit_7e12e4, VoidStubFn, Original_StaticInit_7e12e4, StaticInit_7e12e4);
void __cdecl StaticInit_7e12e0() { FloatRatio(S3RE_DATA(0x7e12e0), {S3RE_DATA(0x65a8bd), 1}, {S3RE_DATA(0x65a8bc), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x00566fe0, StaticInit_7e12e0, VoidStubFn, Original_StaticInit_7e12e0, StaticInit_7e12e0);
void __cdecl StaticInit_7e12dc() { FloatRatio(S3RE_DATA(0x7e12dc), {S3RE_DATA(0x65a8bf), 1}, {S3RE_DATA(0x65a8be), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x00567030, StaticInit_7e12dc, VoidStubFn, Original_StaticInit_7e12dc, StaticInit_7e12dc);
void __cdecl StaticInit_7e12d8() { FloatRatio(S3RE_DATA(0x7e12d8), {S3RE_DATA(0x65a8c0), 1}, {S3RE_DATA(0x65a8bf), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x00567080, StaticInit_7e12d8, VoidStubFn, Original_StaticInit_7e12d8, StaticInit_7e12d8);
void __cdecl StaticInit_7e12d4() { FloatRatio(S3RE_DATA(0x7e12d4), {S3RE_DATA(0x65a8c1), 1}, {S3RE_DATA(0x65a8c0), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x005670e0, StaticInit_7e12d4, VoidStubFn, Original_StaticInit_7e12d4, StaticInit_7e12d4);
void __cdecl StaticInit_7e12d0() { FloatRatio(S3RE_DATA(0x7e12d0), {S3RE_DATA(0x65a8c2), 1}, {S3RE_DATA(0x65a8c1), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x00567140, StaticInit_7e12d0, VoidStubFn, Original_StaticInit_7e12d0, StaticInit_7e12d0);
void __cdecl StaticInit_7e12cc() { FloatRatio(S3RE_DATA(0x7e12cc), {S3RE_DATA(0x65a8c4), 1}, {S3RE_DATA(0x65a8c3), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x00567190, StaticInit_7e12cc, VoidStubFn, Original_StaticInit_7e12cc, StaticInit_7e12cc);
void __cdecl StaticInit_7e12c8() { FloatRatio(S3RE_DATA(0x7e12c8), {S3RE_DATA(0x65a8c5), 1}, {S3RE_DATA(0x65a8c4), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x005671f0, StaticInit_7e12c8, VoidStubFn, Original_StaticInit_7e12c8, StaticInit_7e12c8);
void __cdecl StaticInit_7e12c4() { FloatRatio(S3RE_DATA(0x7e12c4), {S3RE_DATA(0x65a8c6), 1}, {S3RE_DATA(0x65a8c5), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x00567250, StaticInit_7e12c4, VoidStubFn, Original_StaticInit_7e12c4, StaticInit_7e12c4);
void __cdecl StaticInit_7e12c0() { FloatRatio(S3RE_DATA(0x7e12c0), {S3RE_DATA(0x65a8c7), 1}, {S3RE_DATA(0x65a8c6), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x005672a0, StaticInit_7e12c0, VoidStubFn, Original_StaticInit_7e12c0, StaticInit_7e12c0);
void __cdecl StaticInit_7e12bc() { FloatRatio(S3RE_DATA(0x7e12bc), {S3RE_DATA(0x65a8c9), 1}, {S3RE_DATA(0x65a8c8), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x005672f0, StaticInit_7e12bc, VoidStubFn, Original_StaticInit_7e12bc, StaticInit_7e12bc);
void __cdecl StaticInit_7e12b8() { FloatRatio(S3RE_DATA(0x7e12b8), {S3RE_DATA(0x65a8ca), 1}, {S3RE_DATA(0x65a8c9), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x00567350, StaticInit_7e12b8, VoidStubFn, Original_StaticInit_7e12b8, StaticInit_7e12b8);
void __cdecl StaticInit_7e12b4() { FloatRatio(S3RE_DATA(0x7e12b4), {S3RE_DATA(0x65a8cb), 1}, {S3RE_DATA(0x65a8ca), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x005673a0, StaticInit_7e12b4, VoidStubFn, Original_StaticInit_7e12b4, StaticInit_7e12b4);
void __cdecl StaticInit_7e12b0() { FloatRatio(S3RE_DATA(0x7e12b0), {S3RE_DATA(0x65a8cc), 1}, {S3RE_DATA(0x65a8cb), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x005673f0, StaticInit_7e12b0, VoidStubFn, Original_StaticInit_7e12b0, StaticInit_7e12b0);
void __cdecl StaticInit_7e12ac() { FloatRatio(S3RE_DATA(0x7e12ac), {S3RE_DATA(0x65a8ce), 1}, {S3RE_DATA(0x65a8cd), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x00567450, StaticInit_7e12ac, VoidStubFn, Original_StaticInit_7e12ac, StaticInit_7e12ac);
void __cdecl StaticInit_7e12a8() { FloatRatio(S3RE_DATA(0x7e12a8), {S3RE_DATA(0x65a8cf), 1}, {S3RE_DATA(0x65a8ce), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x005674a0, StaticInit_7e12a8, VoidStubFn, Original_StaticInit_7e12a8, StaticInit_7e12a8);
void __cdecl StaticInit_7e12a4() { FloatRatio(S3RE_DATA(0x7e12a4), {S3RE_DATA(0x65a8d0), 1}, {S3RE_DATA(0x65a8cf), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x005674f0, StaticInit_7e12a4, VoidStubFn, Original_StaticInit_7e12a4, StaticInit_7e12a4);
void __cdecl StaticInit_7e12a0() { FloatRatio(S3RE_DATA(0x7e12a0), {S3RE_DATA(0x65a8d1), 1}, {S3RE_DATA(0x65a8d0), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x00567550, StaticInit_7e12a0, VoidStubFn, Original_StaticInit_7e12a0, StaticInit_7e12a0);
void __cdecl StaticInit_7e129c() { FloatRatio(S3RE_DATA(0x7e129c), {S3RE_DATA(0x65a8d3), 1}, {S3RE_DATA(0x65a8d2), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x005675a0, StaticInit_7e129c, VoidStubFn, Original_StaticInit_7e129c, StaticInit_7e129c);
void __cdecl StaticInit_7e1298() { FloatRatio(S3RE_DATA(0x7e1298), {S3RE_DATA(0x65a8d4), 1}, {S3RE_DATA(0x65a8d3), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x005675f0, StaticInit_7e1298, VoidStubFn, Original_StaticInit_7e1298, StaticInit_7e1298);
void __cdecl StaticInit_7e1294() { FloatRatio(S3RE_DATA(0x7e1294), {S3RE_DATA(0x65a8d5), 1}, {S3RE_DATA(0x65a8d4), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x00567650, StaticInit_7e1294, VoidStubFn, Original_StaticInit_7e1294, StaticInit_7e1294);
void __cdecl StaticInit_7e1290() { FloatRatio(S3RE_DATA(0x7e1290), {S3RE_DATA(0x65a8d6), 1}, {S3RE_DATA(0x65a8d5), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x005676b0, StaticInit_7e1290, VoidStubFn, Original_StaticInit_7e1290, StaticInit_7e1290);
void __cdecl StaticInit_7e128c() { FloatRatio(S3RE_DATA(0x7e128c), {S3RE_DATA(0x65a8d8), 1}, {S3RE_DATA(0x65a8d7), 1}, {S3RE_DATA(0x65a85e), 2}, {S3RE_DATA(0x65a85c), 2}); }  // raw-ok
S3RE_HOOK(0x00567700, StaticInit_7e128c, VoidStubFn, Original_StaticInit_7e128c, StaticInit_7e128c);
void __cdecl StaticInit_7e1288() { FloatRatio(S3RE_DATA(0x7e1288), {S3RE_DATA(0x65a8d9), 1}, {S3RE_DATA(0x65a8d8), 1}, {S3RE_DATA(0x65a860), 2}, {S3RE_DATA(0x65a85e), 2}); }  // raw-ok
S3RE_HOOK(0x00567760, StaticInit_7e1288, VoidStubFn, Original_StaticInit_7e1288, StaticInit_7e1288);
void __cdecl StaticInit_7e1284() { FloatRatio(S3RE_DATA(0x7e1284), {S3RE_DATA(0x65a8da), 1}, {S3RE_DATA(0x65a8d9), 1}, {S3RE_DATA(0x65a862), 2}, {S3RE_DATA(0x65a860), 2}); }  // raw-ok
S3RE_HOOK(0x005677c0, StaticInit_7e1284, VoidStubFn, Original_StaticInit_7e1284, StaticInit_7e1284);
void __cdecl StaticInit_7e1280() { FloatRatio(S3RE_DATA(0x7e1280), {S3RE_DATA(0x65a8db), 1}, {S3RE_DATA(0x65a8da), 1}, {S3RE_DATA(0x65a864), 2}, {S3RE_DATA(0x65a862), 2}); }  // raw-ok
S3RE_HOOK(0x00567810, StaticInit_7e1280, VoidStubFn, Original_StaticInit_7e1280, StaticInit_7e1280);

}  // namespace s3re::msvc6

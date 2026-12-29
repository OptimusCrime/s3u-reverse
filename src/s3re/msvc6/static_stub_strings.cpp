// The initializers of `static std::string name = "text";`: `push -1; push
// text; mov ecx, global; call std::string(const char*, n) 0x401a10; ret` (n
// = npos).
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

// Purpose (each): Constructs one global std::string from a string literal
// at program start.
std::uint32_t __cdecl StaticInit_7a7838() { return StringFromChars(S3RE_DATA(0x7a7838), S3RE_DATA(0x6959d4)); }  // raw-ok  // "Software\\BlueByte\\Siedler3\\1.0"
S3RE_HOOK(0x004039d0, StaticInit_7a7838, StubFn, Original_StaticInit_7a7838, StaticInit_7a7838);
std::uint32_t __cdecl StaticInit_7a7798() { return StringFromChars(S3RE_DATA(0x7a7798), S3RE_DATA(0x695a5c)); }  // raw-ok  // "FileName"
S3RE_HOOK(0x00404020, StaticInit_7a7798, StubFn, Original_StaticInit_7a7798, StaticInit_7a7798);
std::uint32_t __cdecl StaticInit_7a7788() { return StringFromChars(S3RE_DATA(0x7a7788), S3RE_DATA(0x695a68)); }  // raw-ok  // "Installed"
S3RE_HOOK(0x00404070, StaticInit_7a7788, StubFn, Original_StaticInit_7a7788, StaticInit_7a7788);
std::uint32_t __cdecl StaticInit_7a7778() { return StringFromChars(S3RE_DATA(0x7a7778), S3RE_DATA(0x695a74)); }  // raw-ok  // "InPatch"
S3RE_HOOK(0x004040c0, StaticInit_7a7778, StubFn, Original_StaticInit_7a7778, StaticInit_7a7778);
std::uint32_t __cdecl StaticInit_7a7768() { return StringFromChars(S3RE_DATA(0x7a7768), S3RE_DATA(0x695a7c)); }  // raw-ok  // "KeyName"
S3RE_HOOK(0x00404110, StaticInit_7a7768, StubFn, Original_StaticInit_7a7768, StaticInit_7a7768);
std::uint32_t __cdecl StaticInit_7a7758() { return StringFromChars(S3RE_DATA(0x7a7758), S3RE_DATA(0x695a84)); }  // raw-ok  // "Version"
S3RE_HOOK(0x00404160, StaticInit_7a7758, StubFn, Original_StaticInit_7a7758, StaticInit_7a7758);
std::uint32_t __cdecl StaticInit_7a7748() { return StringFromChars(S3RE_DATA(0x7a7748), S3RE_DATA(0x695a8c)); }  // raw-ok  // "Convert"
S3RE_HOOK(0x004041b0, StaticInit_7a7748, StubFn, Original_StaticInit_7a7748, StaticInit_7a7748);
std::uint32_t __cdecl StaticInit_7a7738() { return StringFromChars(S3RE_DATA(0x7a7738), S3RE_DATA(0x695a94)); }  // raw-ok  // "update.exe"
S3RE_HOOK(0x00404200, StaticInit_7a7738, StubFn, Original_StaticInit_7a7738, StaticInit_7a7738);
std::uint32_t __cdecl StaticInit_7a7728() { return StringFromChars(S3RE_DATA(0x7a7728), S3RE_DATA(0x695aa0)); }  // raw-ok  // "s3.exe"
S3RE_HOOK(0x00404250, StaticInit_7a7728, StubFn, Original_StaticInit_7a7728, StaticInit_7a7728);
std::uint32_t __cdecl StaticInit_7a7718() { return StringFromChars(S3RE_DATA(0x7a7718), S3RE_DATA(0x695aa8)); }  // raw-ok  // "fileconvert.exe"
S3RE_HOOK(0x004042a0, StaticInit_7a7718, StubFn, Original_StaticInit_7a7718, StaticInit_7a7718);
std::uint32_t __cdecl StaticInit_7a7708() { return StringFromChars(S3RE_DATA(0x7a7708), S3RE_DATA(0x695ab8)); }  // raw-ok  // "gfx"
S3RE_HOOK(0x004042f0, StaticInit_7a7708, StubFn, Original_StaticInit_7a7708, StaticInit_7a7708);
std::uint32_t __cdecl StaticInit_7a7870() { return StringFromChars(S3RE_DATA(0x7a7870), S3RE_DATA(0x697014)); }  // raw-ok  // "MutexSiedler3"
S3RE_HOOK(0x0040b3b0, StaticInit_7a7870, StubFn, Original_StaticInit_7a7870, StaticInit_7a7870);
std::uint32_t __cdecl StaticInit_7a7fc8() { return StringFromChars(S3RE_DATA(0x7a7fc8), S3RE_DATA(0x6959d4)); }  // raw-ok  // "Software\\BlueByte\\Siedler3\\1.0"
S3RE_HOOK(0x0040baf0, StaticInit_7a7fc8, StubFn, Original_StaticInit_7a7fc8, StaticInit_7a7fc8);
std::uint32_t __cdecl StaticInit_7a7f88() { return StringFromChars(S3RE_DATA(0x7a7f88), S3RE_DATA(0x695a1c)); }  // raw-ok  // "SingleNumber"
S3RE_HOOK(0x0040bf60, StaticInit_7a7f88, StubFn, Original_StaticInit_7a7f88, StaticInit_7a7f88);
std::uint32_t __cdecl StaticInit_7a7f78() { return StringFromChars(S3RE_DATA(0x7a7f78), S3RE_DATA(0x695a2c)); }  // raw-ok  // "Playername"
S3RE_HOOK(0x0040bfb0, StaticInit_7a7f78, StubFn, Original_StaticInit_7a7f78, StaticInit_7a7f78);
std::uint32_t __cdecl StaticInit_7a7f68() { return StringFromChars(S3RE_DATA(0x7a7f68), S3RE_DATA(0x695a38)); }  // raw-ok  // "NoFlip"
S3RE_HOOK(0x0040c000, StaticInit_7a7f68, StubFn, Original_StaticInit_7a7f68, StaticInit_7a7f68);
std::uint32_t __cdecl StaticInit_7a7f58() { return StringFromChars(S3RE_DATA(0x7a7f58), S3RE_DATA(0x695a40)); }  // raw-ok  // "NoAlpha"
S3RE_HOOK(0x0040c050, StaticInit_7a7f58, StubFn, Original_StaticInit_7a7f58, StaticInit_7a7f58);
std::uint32_t __cdecl StaticInit_7a7f48() { return StringFromChars(S3RE_DATA(0x7a7f48), S3RE_DATA(0x695a48)); }  // raw-ok  // "WaitVBlank"
S3RE_HOOK(0x0040c0a0, StaticInit_7a7f48, StubFn, Original_StaticInit_7a7f48, StaticInit_7a7f48);
std::uint32_t __cdecl StaticInit_7a7e68() { return StringFromChars(S3RE_DATA(0x7a7e68), S3RE_DATA(0x697168)); }  // raw-ok  // "SystemBackBuffer"
S3RE_HOOK(0x0040c500, StaticInit_7a7e68, StubFn, Original_StaticInit_7a7e68, StaticInit_7a7e68);
std::uint32_t __cdecl StaticInit_7a7e58() { return StringFromChars(S3RE_DATA(0x7a7e58), S3RE_DATA(0x69717c)); }  // raw-ok  // "GDIMouse"
S3RE_HOOK(0x0040c550, StaticInit_7a7e58, StubFn, Original_StaticInit_7a7e58, StaticInit_7a7e58);
std::uint32_t __cdecl StaticInit_7a7e48() { return StringFromChars(S3RE_DATA(0x7a7e48), S3RE_DATA(0x697188)); }  // raw-ok  // "Resolution"
S3RE_HOOK(0x0040c5a0, StaticInit_7a7e48, StubFn, Original_StaticInit_7a7e48, StaticInit_7a7e48);
std::uint32_t __cdecl StaticInit_7a7e38() { return StringFromChars(S3RE_DATA(0x7a7e38), S3RE_DATA(0x697194)); }  // raw-ok  // "FogSpeed"
S3RE_HOOK(0x0040c5f0, StaticInit_7a7e38, StubFn, Original_StaticInit_7a7e38, StaticInit_7a7e38);
std::uint32_t __cdecl StaticInit_7a7e28() { return StringFromChars(S3RE_DATA(0x7a7e28), S3RE_DATA(0x6971a0)); }  // raw-ok  // "ScrollMode"
S3RE_HOOK(0x0040c640, StaticInit_7a7e28, StubFn, Original_StaticInit_7a7e28, StaticInit_7a7e28);
std::uint32_t __cdecl StaticInit_7a7e18() { return StringFromChars(S3RE_DATA(0x7a7e18), S3RE_DATA(0x6971ac)); }  // raw-ok  // "ScrollSpeed"
S3RE_HOOK(0x0040c690, StaticInit_7a7e18, StubFn, Original_StaticInit_7a7e18, StaticInit_7a7e18);
std::uint32_t __cdecl StaticInit_7a7e08() { return StringFromChars(S3RE_DATA(0x7a7e08), S3RE_DATA(0x6971b8)); }  // raw-ok  // "BuildHelp"
S3RE_HOOK(0x0040c6e0, StaticInit_7a7e08, StubFn, Original_StaticInit_7a7e08, StaticInit_7a7e08);
std::uint32_t __cdecl StaticInit_7a7df8() { return StringFromChars(S3RE_DATA(0x7a7df8), S3RE_DATA(0x6971c4)); }  // raw-ok  // "SoundFormat"
S3RE_HOOK(0x0040c730, StaticInit_7a7df8, StubFn, Original_StaticInit_7a7df8, StaticInit_7a7df8);
std::uint32_t __cdecl StaticInit_7a7de8() { return StringFromChars(S3RE_DATA(0x7a7de8), S3RE_DATA(0x6971d0)); }  // raw-ok  // "CDAudio"
S3RE_HOOK(0x0040c780, StaticInit_7a7de8, StubFn, Original_StaticInit_7a7de8, StaticInit_7a7de8);
std::uint32_t __cdecl StaticInit_7a7dd8() { return StringFromChars(S3RE_DATA(0x7a7dd8), S3RE_DATA(0x6971d8)); }  // raw-ok  // "VideoFormat"
S3RE_HOOK(0x0040c7d0, StaticInit_7a7dd8, StubFn, Original_StaticInit_7a7dd8, StaticInit_7a7dd8);
std::uint32_t __cdecl StaticInit_7a7dc8() { return StringFromChars(S3RE_DATA(0x7a7dc8), S3RE_DATA(0x6971e4)); }  // raw-ok  // "Intro"
S3RE_HOOK(0x0040c820, StaticInit_7a7dc8, StubFn, Original_StaticInit_7a7dc8, StaticInit_7a7dc8);
std::uint32_t __cdecl StaticInit_7a7db8() { return StringFromChars(S3RE_DATA(0x7a7db8), S3RE_DATA(0x6971ec)); }  // raw-ok  // "MessageLevel"
S3RE_HOOK(0x0040c870, StaticInit_7a7db8, StubFn, Original_StaticInit_7a7db8, StaticInit_7a7db8);
std::uint32_t __cdecl StaticInit_7a7da8() { return StringFromChars(S3RE_DATA(0x7a7da8), S3RE_DATA(0x6971fc)); }  // raw-ok  // "GameZoneSelection"
S3RE_HOOK(0x0040c8c0, StaticInit_7a7da8, StubFn, Original_StaticInit_7a7da8, StaticInit_7a7da8);
std::uint32_t __cdecl StaticInit_7a7d98() { return StringFromChars(S3RE_DATA(0x7a7d98), S3RE_DATA(0x697210)); }  // raw-ok  // "FirstLogon"
S3RE_HOOK(0x0040c910, StaticInit_7a7d98, StubFn, Original_StaticInit_7a7d98, StaticInit_7a7d98);
std::uint32_t __cdecl StaticInit_7a7d88() { return StringFromChars(S3RE_DATA(0x7a7d88), S3RE_DATA(0x69721c)); }  // raw-ok  // "Font"
S3RE_HOOK(0x0040c960, StaticInit_7a7d88, StubFn, Original_StaticInit_7a7d88, StaticInit_7a7d88);
std::uint32_t __cdecl StaticInit_7a7d78() { return StringFromChars(S3RE_DATA(0x7a7d78), S3RE_DATA(0x697224)); }  // raw-ok  // "FontSize"
S3RE_HOOK(0x0040c9b0, StaticInit_7a7d78, StubFn, Original_StaticInit_7a7d78, StaticInit_7a7d78);
std::uint32_t __cdecl StaticInit_7a7d68() { return StringFromChars(S3RE_DATA(0x7a7d68), S3RE_DATA(0x697230)); }  // raw-ok  // "CLSID\\{0e9f8400-d9a5-11cf-8f4d00804880b189}"
S3RE_HOOK(0x0040ca00, StaticInit_7a7d68, StubFn, Original_StaticInit_7a7d68, StaticInit_7a7d68);
std::uint32_t __cdecl StaticInit_7a7d58() { return StringFromChars(S3RE_DATA(0x7a7d58), S3RE_DATA(0x69725c)); }  // raw-ok  // "Seed"
S3RE_HOOK(0x0040ca50, StaticInit_7a7d58, StubFn, Original_StaticInit_7a7d58, StaticInit_7a7d58);
std::uint32_t __cdecl StaticInit_7a7d48() { return StringFromChars(S3RE_DATA(0x7a7d48), S3RE_DATA(0x697264)); }  // raw-ok  // "BannerId"
S3RE_HOOK(0x0040caa0, StaticInit_7a7d48, StubFn, Original_StaticInit_7a7d48, StaticInit_7a7d48);
std::uint32_t __cdecl StaticInit_7a7d38() { return StringFromChars(S3RE_DATA(0x7a7d38), S3RE_DATA(0x697270)); }  // raw-ok  // "BannerSubId"
S3RE_HOOK(0x0040caf0, StaticInit_7a7d38, StubFn, Original_StaticInit_7a7d38, StaticInit_7a7d38);
std::uint32_t __cdecl StaticInit_7a7d28() { return StringFromChars(S3RE_DATA(0x7a7d28), S3RE_DATA(0x69727c)); }  // raw-ok  // "Mission"
S3RE_HOOK(0x0040cb40, StaticInit_7a7d28, StubFn, Original_StaticInit_7a7d28, StaticInit_7a7d28);
std::uint32_t __cdecl StaticInit_7a7d18() { return StringFromChars(S3RE_DATA(0x7a7d18), S3RE_DATA(0x697284)); }  // raw-ok  // "Plus"
S3RE_HOOK(0x0040cb90, StaticInit_7a7d18, StubFn, Original_StaticInit_7a7d18, StaticInit_7a7d18);
std::uint32_t __cdecl StaticInit_7a7d08() { return StringFromChars(S3RE_DATA(0x7a7d08), S3RE_DATA(0x69728c)); }  // raw-ok  // "Gold"
S3RE_HOOK(0x0040cbe0, StaticInit_7a7d08, StubFn, Original_StaticInit_7a7d08, StaticInit_7a7d08);
std::uint32_t __cdecl StaticInit_7a7cf8() { return StringFromChars(S3RE_DATA(0x7a7cf8), S3RE_DATA(0x697294)); }  // raw-ok  // "Language"
S3RE_HOOK(0x0040cc30, StaticInit_7a7cf8, StubFn, Original_StaticInit_7a7cf8, StaticInit_7a7cf8);
std::uint32_t __cdecl StaticInit_7a7ce8() { return StringFromChars(S3RE_DATA(0x7a7ce8), S3RE_DATA(0x6972a0)); }  // raw-ok  // "Campaigns"
S3RE_HOOK(0x0040cc80, StaticInit_7a7ce8, StubFn, Original_StaticInit_7a7ce8, StaticInit_7a7ce8);
std::uint32_t __cdecl StaticInit_7a7cd8() { return StringFromChars(S3RE_DATA(0x7a7cd8), S3RE_DATA(0x6972ac)); }  // raw-ok  // "CampaignsPlus"
S3RE_HOOK(0x0040ccd0, StaticInit_7a7cd8, StubFn, Original_StaticInit_7a7cd8, StaticInit_7a7cd8);
std::uint32_t __cdecl StaticInit_7a7cc8() { return StringFromChars(S3RE_DATA(0x7a7cc8), S3RE_DATA(0x6972bc)); }  // raw-ok  // "Tips&Tricks"
S3RE_HOOK(0x0040cd20, StaticInit_7a7cc8, StubFn, Original_StaticInit_7a7cc8, StaticInit_7a7cc8);
std::uint32_t __cdecl StaticInit_7a7cb8() { return StringFromChars(S3RE_DATA(0x7a7cb8), S3RE_DATA(0x6972c8)); }  // raw-ok  // "ClanFlag"
S3RE_HOOK(0x0040cd70, StaticInit_7a7cb8, StubFn, Original_StaticInit_7a7cb8, StaticInit_7a7cb8);
std::uint32_t __cdecl StaticInit_7a7ca8() { return StringFromChars(S3RE_DATA(0x7a7ca8), S3RE_DATA(0x6972d4)); }  // raw-ok  // "Newbie"
S3RE_HOOK(0x0040cdc0, StaticInit_7a7ca8, StubFn, Original_StaticInit_7a7ca8, StaticInit_7a7ca8);
std::uint32_t __cdecl StaticInit_7a7c98() { return StringFromChars(S3RE_DATA(0x7a7c98), S3RE_DATA(0x6972dc)); }  // raw-ok  // "siedler3svr.bluebyte.de:3344"
S3RE_HOOK(0x0040ce10, StaticInit_7a7c98, StubFn, Original_StaticInit_7a7c98, StaticInit_7a7c98);
std::uint32_t __cdecl StaticInit_7a8680() { return StringFromChars(S3RE_DATA(0x7a8680), S3RE_DATA(0x695adc)); }  // raw-ok  // "Random"
S3RE_HOOK(0x004316f0, StaticInit_7a8680, StubFn, Original_StaticInit_7a8680, StaticInit_7a8680);
std::uint32_t __cdecl StaticInit_7a8f38() { return StringFromChars(S3RE_DATA(0x7a8f38), S3RE_DATA(0x695ae4)); }  // raw-ok  // "Saved Game"
S3RE_HOOK(0x0045eea0, StaticInit_7a8f38, StubFn, Original_StaticInit_7a8f38, StaticInit_7a8f38);
std::uint32_t __cdecl StaticInit_7a91e8() { return StringFromChars(S3RE_DATA(0x7a91e8), S3RE_DATA(0x6959d4)); }  // raw-ok  // "Software\\BlueByte\\Siedler3\\1.0"
S3RE_HOOK(0x004640b0, StaticInit_7a91e8, StubFn, Original_StaticInit_7a91e8, StaticInit_7a91e8);
std::uint32_t __cdecl StaticInit_7a9158() { return StringFromChars(S3RE_DATA(0x7a9158), S3RE_DATA(0x695a54)); }  // raw-ok  // "PatchId"
S3RE_HOOK(0x004646b0, StaticInit_7a9158, StubFn, Original_StaticInit_7a9158, StaticInit_7a9158);
std::uint32_t __cdecl StaticInit_7a9148() { return StringFromChars(S3RE_DATA(0x7a9148), S3RE_DATA(0x695a5c)); }  // raw-ok  // "FileName"
S3RE_HOOK(0x00464700, StaticInit_7a9148, StubFn, Original_StaticInit_7a9148, StaticInit_7a9148);
std::uint32_t __cdecl StaticInit_7a9138() { return StringFromChars(S3RE_DATA(0x7a9138), S3RE_DATA(0x695a68)); }  // raw-ok  // "Installed"
S3RE_HOOK(0x00464750, StaticInit_7a9138, StubFn, Original_StaticInit_7a9138, StaticInit_7a9138);
std::uint32_t __cdecl StaticInit_7a9108() { return StringFromChars(S3RE_DATA(0x7a9108), S3RE_DATA(0x695a84)); }  // raw-ok  // "Version"
S3RE_HOOK(0x00464840, StaticInit_7a9108, StubFn, Original_StaticInit_7a9108, StaticInit_7a9108);
std::uint32_t __cdecl StaticInit_7a9808() { return StringFromChars(S3RE_DATA(0x7a9808), S3RE_DATA(0x6959b0)); }  // raw-ok  // "S3Qota1.DAT"
S3RE_HOOK(0x00473390, StaticInit_7a9808, StubFn, Original_StaticInit_7a9808, StaticInit_7a9808);
std::uint32_t __cdecl StaticInit_7a96a8() { return StringFromChars(S3RE_DATA(0x7a96a8), S3RE_DATA(0x695adc)); }  // raw-ok  // "Random"
S3RE_HOOK(0x00473da0, StaticInit_7a96a8, StubFn, Original_StaticInit_7a96a8, StaticInit_7a96a8);
std::uint32_t __cdecl StaticInit_7a9688() { return StringFromChars(S3RE_DATA(0x7a9688), S3RE_DATA(0x69e6c4)); }  // raw-ok  // "Single"
S3RE_HOOK(0x00473e40, StaticInit_7a9688, StubFn, Original_StaticInit_7a9688, StaticInit_7a9688);
std::uint32_t __cdecl StaticInit_7a9678() { return StringFromChars(S3RE_DATA(0x7a9678), S3RE_DATA(0x69e6cc)); }  // raw-ok  // "Multi"
S3RE_HOOK(0x00473e90, StaticInit_7a9678, StubFn, Original_StaticInit_7a9678, StaticInit_7a9678);
std::uint32_t __cdecl StaticInit_7a9668() { return StringFromChars(S3RE_DATA(0x7a9668), S3RE_DATA(0x69e6d4)); }  // raw-ok  // "User"
S3RE_HOOK(0x00473ee0, StaticInit_7a9668, StubFn, Original_StaticInit_7a9668, StaticInit_7a9668);
std::uint32_t __cdecl StaticInit_7a9658() { return StringFromChars(S3RE_DATA(0x7a9658), S3RE_DATA(0x69e6dc)); }  // raw-ok  // "Save\\Multi"
S3RE_HOOK(0x00473f30, StaticInit_7a9658, StubFn, Original_StaticInit_7a9658, StaticInit_7a9658);
std::uint32_t __cdecl StaticInit_7a9648() { return StringFromChars(S3RE_DATA(0x7a9648), S3RE_DATA(0x69e6e8)); }  // raw-ok  // "Tutorial\\t1.map"
S3RE_HOOK(0x00473f80, StaticInit_7a9648, StubFn, Original_StaticInit_7a9648, StaticInit_7a9648);

}  // namespace s3re::msvc6

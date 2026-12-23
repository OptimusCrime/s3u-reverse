#pragma once

// The functions outside the static-initializer stubs that the generated
// stubs (static_stub_*.cpp, tools/static_inits.py gen) call or register:
// constructors and destructors of globals, and the host's iostream
// initializers. Standalone stage 3, step 2 (docs/standalone_plan.md): the
// stubs name them through S3RE_CALL (game/call.h), so the direct-call build
// calls (and registers with atexit) our functions instead of S3.EXE's
// addresses. Every pointer parameter is only declared here; a wrong
// declaration fails to link in the direct-call build. The stubs among
// themselves are declared in the generated static_stub_decls.h.
//
// When `static_inits.py gen` meets a callee that is neither a stub nor in
// its HAND_DECLARED table, it stops: declare the function here and add it
// to that table.

#include <cstdint>

namespace s3re::game::framework { struct CThread; }

namespace s3re::msvc6 {
struct EmptyVector;
struct String;
namespace old_ios {
struct Ios;
}  // namespace old_ios
}  // namespace s3re::msvc6

namespace s3re::watcom {
struct VectorBase;
struct SkipNonTempBase;
}  // namespace s3re::watcom

namespace s3re::game {
struct GameSettings;
struct GameConfig;
struct PlayerInfo;
namespace ai {
struct AiAgentData;
struct AiCommandSender;
struct AiGroupOrders;
struct AiArmyState;
struct WrappedPos;
}  // namespace ai
namespace framework {
struct CCDAudio;
struct CStructuredException;
}  // namespace framework
}  // namespace s3re::game

namespace s3re::msvc6 {
String* __fastcall String_FromChars(String* self, void*, const char* s, std::uint32_t n);  // msvc6/string.cpp 0x401a10
void __fastcall String_Destroy(String* self, void*);                                       // msvc6/string.cpp 0x401b60
std::int32_t __cdecl AtexitReg_61e6ca();                                    // msvc6/crt_support.cpp
std::int32_t __cdecl AtexitReg_61e6d6();                                    // msvc6/crt_support.cpp
game::PlayerInfo* __fastcall PlayerInfo_Construct(game::PlayerInfo* self, void*);  // msvc6/eh_vector_elements.cpp 0x5469a0
std::uint32_t __fastcall AiPairVector_Construct(EmptyVector* self, void*);         // 0x58f910
std::uint32_t __fastcall AiPairVector_Destroy(EmptyVector* self, void*);           // 0x596540
void __fastcall PlayerInfo_Destroy(game::PlayerInfo* self, void*);          // msvc6/static_stub_others.cpp 0x5469c0
}  // namespace s3re::msvc6

namespace s3re::msvc6::old_ios {
void __fastcall Host_IostreamInit_Dtor(void*, void*);  // msvc6/host_crt_iostream.cpp 0x61cb23
void __cdecl Host_InitCout();                          // 0x61ca14
void __cdecl Host_InitCoutIostreamInit();              // 0x61ca85
void __cdecl Host_InitCerr();                          // 0x61d626
void __cdecl Host_InitCerrIostreamInit();              // 0x61d697
void __fastcall Host_Ios_Dtor(Ios* self, void*);       // 0x61cb9e
struct OstreamWithassign;
template <typename Stream>
struct IosPlaceOf;
void __fastcall Host_OstreamWithassign_Dtor(IosPlaceOf<OstreamWithassign>* self, void*);  // 0x61c88b
}  // namespace s3re::msvc6::old_ios

namespace s3re::watcom {
VectorBase* __fastcall VectorConstructor_427d60(VectorBase* self, void*, std::uint32_t capacity,
                                                std::uint32_t grow);  // watcom/vectors_framework.cpp
SkipNonTempBase* __fastcall SkipDictConstructor_616020(SkipNonTempBase* self, void*, std::uint32_t a,
                                                       std::uint32_t b);  // watcom/skiplist_base.cpp
std::uint32_t __fastcall VectorDestructor_427de0(VectorBase* self, void*);           // watcom/vectors_framework.cpp
std::uint32_t __fastcall SkipListDestructor_616050(s3re::watcom::SkipNonTempBase* self, void*);       // watcom/skiplist_dicts.cpp
}  // namespace s3re::watcom

namespace s3re::game {
void __cdecl Hooked_DebugLog(const char* format, ...);  // debug_log.cpp 0x428720 (a bare `ret` in S3.EXE)
void __fastcall GameSettings_Destruct(GameSettings* self, void*);        // ui/game_settings_lifetime.cpp 0x40cf10
GameSettings* __fastcall GameSettings_Construct(GameSettings* self, void*);  // 0x431780
GameConfig* __fastcall GameConfig_Construct(GameConfig* self, void*);    // framework/game_config_members.cpp 0x40d170
void __fastcall GameConfig_Destruct(GameConfig* self, void*);            // 0x40d470
msvc6::String* __fastcall String_EmptyHighByteAllocator(msvc6::String* self, void*);  // logic/draw_data.cpp 0x523540
ai::AiAgentData* __fastcall AI_Census_Construct(s3re::game::ai::AiAgentData* self, void*);         // ai/ai_census.cpp 0x55b6b0
void __fastcall AI_InitBattleSpellSlots(ai::AiCommandSender* self, void*);  // ai/ai_battle_spells.cpp 0x590870
ai::AiGroupOrders* __fastcall AI_Army_Army(ai::AiGroupOrders* self, void*);  // ai/ai_army_groups.cpp 0x591c10
ai::AiArmyState* __fastcall AI_ArmyState_ArmyState(ai::AiArmyState* self, void*);  // 0x593f40
ai::WrappedPos* __fastcall AI_WrappedPos_Construct(ai::WrappedPos* self, void*);  // ai/ai_wrapped_pos.cpp 0x597070
void* __fastcall Win32_CCDAudio_Construct(s3re::game::framework::CCDAudio* self, void*);            // framework/win32_cdaudio.cpp 0x6154c0
void __fastcall Win32_CCDAudio_Destroy(s3re::game::framework::CCDAudio* self, void*);      // 0x615500
std::uint32_t __fastcall GameSettings_IsHost(GameSettings* self, void*);  // ui/game_settings_load.cpp 0x4318a0
void __fastcall Win32_CStructuredException_Destroy(s3re::game::framework::CStructuredException* self, void*);  // framework/win32_throwers.cpp 0x60e490
std::uint32_t __fastcall Win32_CThread_Execute(framework::CThread* self, void*);       // framework/win32_thread_execute.cpp 0x60e2d0
namespace credits {
struct TextStyle;
void* __fastcall Credits_FontCache_Destroy(TextStyle** self, void*);  // ui/credits_layout.cpp 0x5a1a60
}  // namespace credits
}  // namespace s3re::game

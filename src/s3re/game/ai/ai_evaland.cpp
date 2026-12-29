// The computer players' shared land evaluation object (Rainer\Cevaland.cpp,
// "CEvaLand", our name from the file; 0x15c bytes): one instance for all
// computer players, reference counted through two globals:
//   0x7e0568 the reference count, 0x7e056c the instance.
// Layout used here: +0 an array of 20 lists of 12 bytes (element destructor
// 0x5591e0, which frees the nodes), +0x158 the grid (AI_CEvaLand_FreeGrid).
//
// AI_CEvaLand_Destroy (0x00553fe0): () the destructor: AI_CEvaLand_FreeGrid (0x554040),
//   global 0x7e3134 = 0, then the CRT's `eh vector destructor iterator`
//   (0x61f18a, stdcall) runs 0x5591e0 on the 20 lists (12 bytes each,
//   from the last). EAX: not used.
// AI_CEvaLand_Release (0x00553dc0): () if --count is 0: the instance (if
//   any) is destroyed and freed, both globals = 0. EAX = the decremented
//   count, or what operator delete returned when the instance was freed (the
//   caller 0x550f30 tail-jumps here).

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/crt_eh_vector.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::game {

using namespace ai;

void __fastcall AI_AreaList_Destruct(AiList* self, void* edx);  // ai/ai_area_records.cpp

namespace {

// std::list<Area>::~list as the array iterator takes it.
void __fastcall DestroyList(void* element, void* /*edx*/) { AI_AreaList_Destruct(static_cast<AiList*>(element), nullptr); }
S3RE_FOLDED(0x005591e0, AI_AreaList_Destruct, DestroyList);

}  // namespace

// ai_helpers.cpp (0x554040, AI::CEvaLand::FreeGrid)
void __fastcall AI_CEvaLand_FreeGrid(ai::AiLandEvaluation* self, void* edx);

using ThisFn = std::uint32_t(__fastcall*)(s3re::game::ai::AiLandEvaluation* self, void* edx);
using GlobalFn = std::uint32_t(__cdecl*)();

void __fastcall AI_CEvaLand_Destroy(s3re::game::ai::AiLandEvaluation* self, void* edx);
std::uint32_t __cdecl AI_CEvaLand_Release();

S3RE_HOOK(0x00553fe0, AI_CEvaLand_Destroy, decltype(&AI_CEvaLand_Destroy), Original_AI_CEvaLand_Destroy, AI_CEvaLand_Destroy);

// Purpose: Destructor of the computer players' shared land evaluation
// object (frees its grid and its 20 lists).
void __fastcall AI_CEvaLand_Destroy(s3re::game::ai::AiLandEvaluation* self, void* /*edx*/) {
    AI_CEvaLand_FreeGrid(self, nullptr);
    g_aiLandEvaluation = nullptr;
    msvc6::EhDestroyObjects(self->lists, sizeof(AiList), static_cast<std::int32_t>(std::size(self->lists)),
                            S3RE_CALL(0x005591e0, DestroyList));
}

S3RE_HOOK(0x00553dc0, AI_CEvaLand_Release,decltype(&AI_CEvaLand_Release), Original_AI_CEvaLand_Release, AI_CEvaLand_Release);

// Purpose: Drops one reference to the shared land evaluation object and
// deletes it with the last one (when the last computer player goes away).
std::uint32_t __cdecl AI_CEvaLand_Release() {
    const std::uint32_t count = --g_aiEvaLandRefCount;
    if (count != 0) {
        return count;
    }
    std::uint32_t result = 0;
    void* instance = g_aiEvaLand.get();
    if (instance != nullptr) {
        AI_CEvaLand_Destroy(static_cast<s3re::game::ai::AiLandEvaluation*>(instance), nullptr);
        result = msvc6::GameOperatorDelete(instance);
    }
    g_aiEvaLand = nullptr;
    g_aiEvaLandRefCount = 0;
    return result;
}

}  // namespace s3re::game

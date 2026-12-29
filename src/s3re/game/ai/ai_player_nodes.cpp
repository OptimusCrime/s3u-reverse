// Lookups in the computer players' per-area data (computer players A2,
// session 53; Rainer\compGlobs.cpp; re/computer_players.md). The land
// evaluation (g_aiLandEvaluation) keeps one circular list per player
// (AiLandEvaluation::lists, sentinel head node) of AiAreaNode records, one
// per economy area, keyed by AiArea::area.
//
//   0x00573be0 AI::FindNode(AiAreaNode** out, player, area) fastcall
//              (ECX = out, DX = player; stack dword, its low word the area),
//              ret 4: *out = the first node of the player's list (from the
//              head's next) whose area word equals `area`, else 0 (the
//              player is not range-checked). EAX = out.
//   0x00572fa0 AI::IsForceProduction(player, area) fastcall: FindNode's
//              node -> its force_production (+0x18, set by
//              COMP_ForceProduction 0x572fc0). No null check: an area
//              without a node faults, in ours as in the original.

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

using namespace ai;

namespace {

constexpr std::uintptr_t kFindNode = 0x00573be0;  // AI::FindNode (fastcall)

}  // namespace

AiAreaNode** __fastcall AI_FindNode(AiAreaNode** out, std::uint32_t player, std::uint32_t area);
std::uint32_t __fastcall AI_IsForceProduction(std::uint32_t player, std::uint32_t area);

using FindNodeFn = decltype(&AI_FindNode);
S3RE_HOOK(0x00573be0, AI_FindNode, FindNodeFn, Original_AI_FindNode, AI_FindNode);
using ForceProductionFn = decltype(&AI_IsForceProduction);
S3RE_HOOK(0x00572fa0, AI_IsForceProduction, ForceProductionFn, Original_AI_IsForceProduction,
          AI_IsForceProduction);

// Purpose: Finds a computer player's data for one economy area (its build
// priorities, building counts and flags).
AiAreaNode** __fastcall AI_FindNode(AiAreaNode** out, std::uint32_t player, std::uint32_t area) {
    const auto* land = g_aiLandEvaluation.get();
    const AiAreaNode* head = land->lists[player & 0xffff].head;  // (not range-checked)
    for (AiAreaNode* node = head->next; node != head; node = node->next) {
        if (node->value.area == static_cast<std::uint16_t>(area)) {
            *out = node;
            return out;
        }
    }
    *out = nullptr;
    return out;
}

// Purpose: Whether the computer player has ordered forced production in an
// economy area (probably to get goods it urgently needs).
std::uint32_t __fastcall AI_IsForceProduction(std::uint32_t player, std::uint32_t area) {
    AiAreaNode* node = nullptr;
    S3RE_CALL(kFindNode, AI_FindNode)(&node, player, area);
    return node->value.force_production;
}

}  // namespace s3re::game

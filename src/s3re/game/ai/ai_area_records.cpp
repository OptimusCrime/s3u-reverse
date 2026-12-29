// The CEvaLand's area records and their lists (Rainer\Cevaland.cpp;
// re/computer_players.md "The site trees", layouts AiArea / AiAreaNode /
// AiLandEvaluation in ai_layout.h), and the CEvaLand's construction.
//
//   0x0055a440 CEvaLand::Area::Area(const Area& other) thiscall, ret 4:
//              copies the fields (not the padding bytes +0x02, +0x15..+0x17,
//              +0x3e7) and copy-constructs the 39 site trees in order (32
//              through SiteTree's copy constructor 0x55aa20, 7 inlined as
//              its bytes + _Init 0x55a970 + _Copy 0x55aa50: the same calls);
//              EAX = this.
//   0x00556080 CEvaLand::Area::~Area() thiscall: destroys the 39 site trees
//              from the last to the first (31 through ~SiteTree 0x559170,
//              8 inlined with begin() 0x559260: the same effects). EAX: left
//              over (not used).
//   0x0055a3d0 AreaList::_Construct(void* place, const Area& value)
//              fastcall: if place, the copy constructor there. EAX: left
//              over (not used).
//   0x005594f0 AreaList::insert(AiAreaNode** out, where, const Area& value)
//              thiscall, ret 0xc (std::list::insert; AddArea 0x555260 with
//              where = end): a new 0x744-byte node linked before `where`
//              (MSVC6 _Buynode: a null `where` or prev links the node to
//              itself), value copied with _Construct 0x55a3d0, ++size;
//              *out = the node, EAX = out.
//   0x00558e80 CEvaLand::RemoveArea(area, player) thiscall, ret 8 (low
//              words): the first node of lists[player] with that area id
//              is unlinked, destroyed (~Area 0x556080), freed, --size and
//              areas_changed[player] = 1; EAX = the new size. Not found:
//              EAX = the list's head node.
//   0x00553d30 CEvaLand::Acquire() (no this): ++g_aiEvaLandRefCount; the
//              first call makes the instance (operator new 0x15c, the
//              constructor; null: Win32::ThrowOutOfMemory("pEvalMap",
//              "E:\Siedler3\Rainer\Cevaland.cpp", 70)). EAX = g_aiEvaLand.
//   0x00553e10 CEvaLand::CEvaLand() thiscall: the CRT's eh vector
//              constructor iterator 0x61ff7f (stdcall) builds the 20 lists
//              (12 bytes each; constructor 0x553e70, destructor 0x5591e0),
//              ResetGrid 0x554070, Init 0x553ea0; EAX = this.
//   0x00553ea0 CEvaLand::Init() thiscall: grid width = height = world map
//              size / 8 (the world of g_aiPlayer, signed division), cell
//              count, 64 tiles per cell, cursor 0; the grid (count * 0xc4
//              bytes) from operator new, each cell's 20 bitsets constructed
//              (vector constructor iterator 0x42c9d0 with 0x559240), null:
//              ThrowOutOfMemory("map_part_list_ptr", ..., 141); then the
//              grid zeroed, areas_changed cleared, EvaluateAllCells
//              0x5540a0, SumAllCells 0x5546c0, g_aiLandEvaluation = this.
//              EAX: left over (not used).
//   0x00553e70 AreaList::AreaList() thiscall (no function start in
//              Ghidra's list, re/extra_functions.tsv): the allocator byte
//              (+0) = byte 3 of the stack slot where it saved ECX, i.e. the
//              high byte of the list's own address; head = a new 0x744-byte
//              node linked to itself (operator new, no null check); size 0.
//              EAX = the head node.
//   0x005591e0 AreaList::~AreaList() thiscall (no function start): unlinks,
//              destroys (~Area 0x556080) and frees every node, --size each
//              time, then frees the head; head = size = 0. EAX = 0.
//   0x00559240 std::bitset<57>::bitset() thiscall (no function start): the
//              two words cleared, the second first. EAX = this.
//   0x0042c9d0 `vector constructor iterator'(array, size, count, ctor)
//              stdcall, ret 0x10 (compiler helper): ctor(ECX = element)
//              for each of count elements (none for -INT_MAX..0; INT_MIN
//              counts as 0x80000000, the dec / js test). EAX: left over.

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/crt_eh_vector.h"
#include "msvc6/game_heap.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
ai::SiteTree* __fastcall AI_SiteTree_Construct(ai::SiteTree* self, void*, const std::uint8_t* pred, const std::uint8_t* alloc);  // ai/ai_site_tree.cpp
ai::SiteTreeInsertResult* __fastcall AI_SiteTree_insert(ai::SiteTree* self, void*, ai::SiteTreeInsertResult* out, const ai::SiteValue* value);  // ai/ai_site_tree.cpp
std::uint32_t __cdecl AI_CEvaLand_Release();  // ai/ai_evaland.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kAreaCopy = 0x0055a440;               // CEvaLand::Area::Area(const Area&)
constexpr std::uintptr_t kAreaDestruct = 0x00556080;           // CEvaLand::Area::~Area
constexpr std::uintptr_t kAreaConstruct = 0x0055a3d0;          // AreaList::_Construct (fastcall)
constexpr std::uintptr_t kVectorConstructor = 0x0042c9d0;      // `vector constructor iterator' (stdcall)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;       // Win32::ThrowOutOfMemory (never returns)

constexpr std::uint32_t kTilesPerCell = 64;
constexpr std::int32_t kCellSide = 8;
constexpr std::uint32_t kAcquireLine = 70;    // the line numbers of the out-of-memory texts
constexpr std::uint32_t kGridLine = 141;

void ThrowOutOfMemory(const GameText& text, std::uint32_t line) {
    S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(text.c_str(), texts::kEvaLandSourceFile.c_str(), line);
}

// The fields the copy constructor copies (0x55a460..0x55a511).
void CopyAreaFields(AiArea& to, const AiArea& from) {
    to.area = from.area;
    to.basic_economy = from.basic_economy;
    to.short_of_wood = from.short_of_wood;
    to.short_of_stone = from.short_of_stone;
    to.force_production = from.force_production;
    to.share_stage = from.share_stage;
    to.steps_since_expansion = from.steps_since_expansion;
    to.sites = from.sites;
    std::memcpy(to.best, from.best, sizeof(to.best));
    std::memcpy(to.candidate_values, from.candidate_values, sizeof(to.candidate_values));
    std::memcpy(to.building_counts, from.building_counts, sizeof(to.building_counts));
    std::memcpy(to.type_blocked, from.type_blocked, sizeof(to.type_blocked));
    std::memcpy(to.site_tree_of_type, from.site_tree_of_type, sizeof(to.site_tree_of_type));
}

}  // namespace

using RemoveAreaFn = std::uint32_t(__fastcall*)(AiLandEvaluation* self, void* edx, std::uint32_t area,
                                                std::uint32_t player);

AiArea* __fastcall AI_CEvaLand_Area_Copy(AiArea* self, void* edx, const AiArea* other);
void __fastcall AI_CEvaLand_Area_Destruct(AiArea* self, void* edx);
void __fastcall AI_AreaList_Construct(AiArea* place, const AiArea* value);
AiAreaNode** __fastcall AI_AreaList_insert(AiList* self, void* edx, AiAreaNode** out, AiAreaNode* where,
                                           const AiArea* value);
void __fastcall AI_CEvaLand_RemoveArea(AiLandEvaluation* self, void* edx, std::uint32_t area,
                                                std::uint32_t player);
AiLandEvaluation* __cdecl AI_CEvaLand_Acquire();
AiLandEvaluation* __fastcall AI_CEvaLand_Construct(AiLandEvaluation* self, void* edx);
void __fastcall AI_CEvaLand_Init(AiLandEvaluation* self, void* edx);
void __stdcall VectorConstructorIterator(void* array, std::uint32_t size, std::int32_t count,
                                         msvc6::EhElementFn constructor);

using AreaCopyFn = decltype(&AI_CEvaLand_Area_Copy);
S3RE_HOOK(0x0055a440, AI_CEvaLand_Area_Copy, AreaCopyFn, Original_AI_CEvaLand_Area_Copy, AI_CEvaLand_Area_Copy);
using AreaDestructFn = decltype(&AI_CEvaLand_Area_Destruct);
S3RE_HOOK(0x00556080, AI_CEvaLand_Area_Destruct, AreaDestructFn, Original_AI_CEvaLand_Area_Destruct,
          AI_CEvaLand_Area_Destruct);
using AreaConstructFn = decltype(&AI_AreaList_Construct);
S3RE_HOOK(0x0055a3d0, AI_AreaList_Construct, AreaConstructFn, Original_AI_AreaList_Construct, AI_AreaList_Construct);
using AreaInsertFn = decltype(&AI_AreaList_insert);
S3RE_HOOK(0x005594f0, AI_AreaList_insert, AreaInsertFn, Original_AI_AreaList_insert, AI_AreaList_insert);
S3RE_HOOK(0x00558e80, AI_CEvaLand_RemoveArea, decltype(&AI_CEvaLand_RemoveArea), Original_AI_CEvaLand_RemoveArea, AI_CEvaLand_RemoveArea);
using AcquireFn = decltype(&AI_CEvaLand_Acquire);
S3RE_HOOK(0x00553d30, AI_CEvaLand_Acquire, AcquireFn, Original_AI_CEvaLand_Acquire, AI_CEvaLand_Acquire);
using EvaLandConstructFn = decltype(&AI_CEvaLand_Construct);
S3RE_HOOK(0x00553e10, AI_CEvaLand_Construct, EvaLandConstructFn, Original_AI_CEvaLand_Construct,
          AI_CEvaLand_Construct);
using EvaLandInitFn = decltype(&AI_CEvaLand_Init);
S3RE_HOOK(0x00553ea0, AI_CEvaLand_Init, EvaLandInitFn, Original_AI_CEvaLand_Init, AI_CEvaLand_Init);
using VectorConstructorFn = decltype(&VectorConstructorIterator);
S3RE_HOOK(0x0042c9d0, VectorConstructorIterator, VectorConstructorFn, Original_VectorConstructorIterator,
          VectorConstructorIterator);

using ListDestructFn = std::uint32_t(__fastcall*)(AiList* self, void* edx);

AiAreaNode* __fastcall AI_AreaList_Construct_List(AiList* self, void* edx);
void __fastcall AI_AreaList_Destruct(AiList* self, void* edx);
BuildingTypeBits* __fastcall BuildingTypeBits_Construct(BuildingTypeBits* self, void* edx);

namespace {

// The elements' constructors and destructor as the array iterators take them.
void __fastcall ConstructList(void* element, void* /*edx*/) { AI_AreaList_Construct_List(static_cast<AiList*>(element), nullptr); }
void __fastcall DestroyList(void* element, void* /*edx*/) { AI_AreaList_Destruct(static_cast<AiList*>(element), nullptr); }
void __fastcall ConstructBits(void* element, void* /*edx*/) { BuildingTypeBits_Construct(static_cast<BuildingTypeBits*>(element), nullptr); }
S3RE_FOLDED(0x00553e70, AI_AreaList_Construct_List, ConstructList);  // std::list<Area>::list
S3RE_FOLDED(0x005591e0, AI_AreaList_Destruct, DestroyList);          // std::list<Area>::~list
S3RE_FOLDED(0x00559240, BuildingTypeBits_Construct, ConstructBits);  // std::bitset<57>::bitset

}  // namespace

using ListConstructFn = decltype(&AI_AreaList_Construct_List);
S3RE_HOOK(0x00553e70, AI_AreaList_Construct_List, ListConstructFn, Original_AI_AreaList_Construct_List,
          AI_AreaList_Construct_List);
S3RE_HOOK(0x005591e0, AI_AreaList_Destruct, decltype(&AI_AreaList_Destruct), Original_AI_AreaList_Destruct, AI_AreaList_Destruct);
using BitsetConstructFn = decltype(&BuildingTypeBits_Construct);
S3RE_HOOK(0x00559240, BuildingTypeBits_Construct, BitsetConstructFn, Original_BuildingTypeBits_Construct,
          BuildingTypeBits_Construct);

// Purpose: Constructs a computer player's (empty) list of area records in
// the land evaluation object.
AiAreaNode* __fastcall AI_AreaList_Construct_List(AiList* self, void* /*edx*/) {
    // The empty allocator object is a byte the original takes from its own
    // saved ECX: the high byte of the list's address.
    self->unk0 = (self->unk0 & 0xffffff00u) | msvc6::AllocatorByteFrom(self, msvc6::LeftoverByte::High);
    auto* head = static_cast<AiAreaNode*>(msvc6::GameOperatorNew(sizeof(AiAreaNode)));
    head->next = head;
    head->prev = head;
    self->head = head;
    self->count = 0;
    return head;
}

// Purpose: Destroys a list of area records (with the land evaluation object).
void __fastcall AI_AreaList_Destruct(AiList* self, void* /*edx*/) {
    auto* const head = self->head;
    for (AiAreaNode* node = head->next; node != head;) {
        AiAreaNode* const next = node->next;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        S3RE_CALL(kAreaDestruct, AI_CEvaLand_Area_Destruct)(&node->value, nullptr);
        msvc6::GameOperatorDelete(node);
        --self->count;
        node = next;
    }
    msvc6::GameOperatorDelete(self->head);
    self->head = nullptr;
    self->count = 0;
}

// Purpose: Clears a grid cell's per-player set of building types
// (std::bitset<57>'s constructor).
BuildingTypeBits* __fastcall BuildingTypeBits_Construct(BuildingTypeBits* self, void* /*edx*/) {
    self->words[1] = 0;
    self->words[0] = 0;
    return self;
}

// Purpose: Copies an area record of the land evaluation (AddArea appends a
// copy of the record it built to the player's list).
AiArea* __fastcall AI_CEvaLand_Area_Copy(AiArea* self, void* /*edx*/, const AiArea* other) {
    CopyAreaFields(*self, *other);
    for (std::size_t k = 0; k < std::size(self->site_trees); ++k) {
        self->site_trees[k].CopyConstruct(&other->site_trees[k]);
    }
    return self;
}

// Purpose: Destroys an area record (its 39 site trees).
void __fastcall AI_CEvaLand_Area_Destruct(AiArea* self, void* /*edx*/) {
    for (std::size_t k = std::size(self->site_trees); k-- > 0;) {
        self->site_trees[k].Destruct();
    }
}

// Purpose: Copy-constructs an area record in a new list node.
void __fastcall AI_AreaList_Construct(AiArea* place, const AiArea* value) {
    if (place != nullptr) {
        S3RE_CALL(kAreaCopy, AI_CEvaLand_Area_Copy)(place, nullptr, value);
    }
}

// Purpose: Inserts a copy of an area record into a player's area list
// before `where` (AddArea appends).
AiAreaNode** __fastcall AI_AreaList_insert(AiList* self, void* /*edx*/, AiAreaNode** out, AiAreaNode* where,
                                           const AiArea* value) {
    AiAreaNode* const prev = where->prev;
    auto* node = static_cast<AiAreaNode*>(msvc6::GameOperatorNew(sizeof(AiAreaNode)));
    node->next = where != nullptr ? where : node;
    node->prev = prev != nullptr ? prev : node;
    where->prev = node;
    node->prev->next = node;
    S3RE_CALL(kAreaConstruct, AI_AreaList_Construct)(&node->value, value);
    ++self->count;
    *out = node;
    return out;
}

// Purpose: Removes the record of an economy area from a computer player's
// list when the player loses the area; marks the list as changed.
void __fastcall AI_CEvaLand_RemoveArea(AiLandEvaluation* self, void* /*edx*/, std::uint32_t area,
                                                std::uint32_t player) {
    const std::uint32_t index = player & 0xffff;
    AiList& list = self->lists[index];
    auto* const head = list.head;
    for (AiAreaNode* node = head->next; node != head; node = node->next) {
        if (node->value.area != static_cast<std::uint16_t>(area)) {
            continue;
        }
        node->prev->next = node->next;
        node->next->prev = node->prev;
        S3RE_CALL(kAreaDestruct, AI_CEvaLand_Area_Destruct)(&node->value, nullptr);
        msvc6::GameOperatorDelete(node);
        --list.count;
        self->areas_changed[index] = 1;
        return;
    }
}

// Purpose: Gives a computer player the shared land evaluation object,
// making it with the first player.
AiLandEvaluation* __cdecl AI_CEvaLand_Acquire() {
    ++g_aiEvaLandRefCount;
    if (g_aiEvaLand.get() != nullptr) {
        return g_aiEvaLand;
    }
    void* memory = msvc6::GameOperatorNew(sizeof(AiLandEvaluation));
    AiLandEvaluation* instance = nullptr;
    if (memory != nullptr) {
        instance = static_cast<AiLandEvaluation*>(memory)->Construct();
    }
    g_aiEvaLand = instance;
    if (instance == nullptr) {
        ThrowOutOfMemory(texts::kEvalMap, kAcquireLine);
    }
    return g_aiEvaLand;
}

// Purpose: Constructs the land evaluation object: its 20 per-player area
// lists and the evaluated grid.
AiLandEvaluation* __fastcall AI_CEvaLand_Construct(AiLandEvaluation* self, void* /*edx*/) {
    msvc6::EhConstructObjects(self->lists, sizeof(AiList), static_cast<std::int32_t>(std::size(self->lists)),
                              S3RE_CALL(0x00553e70, ConstructList), S3RE_CALL(0x005591e0, DestroyList));
    self->ResetGrid();
    self->Init();
    return self;
}

// Purpose: Builds and evaluates the land grid (8 x 8 tiles per cell) for
// the current map; makes this the land evaluation in use.
void __fastcall AI_CEvaLand_Init(AiLandEvaluation* self, void* /*edx*/) {
    const auto* world = g_aiPlayer.get()->world;
    const std::int32_t side = static_cast<std::int32_t>(world->map_size) / kCellSide;
    self->tiles_per_cell = kTilesPerCell;
    self->cursor_x = 0;
    self->cursor_y = 0;
    self->width = static_cast<std::uint32_t>(side);
    self->height = static_cast<std::uint32_t>(side);
    const std::int32_t count = side * side;
    self->cell_count = static_cast<std::uint32_t>(count);
    auto* cells = static_cast<AiGridCell*>(msvc6::GameOperatorNew(static_cast<std::uint32_t>(count) * sizeof(AiGridCell)));
    if (cells != nullptr) {
        for (std::int32_t k = 0; k < count; ++k) {
            AiGridCell& cell = cells[k];
            S3RE_CALL(kVectorConstructor, VectorConstructorIterator)(
                cell.building_types, sizeof(cell.building_types[0]),
                static_cast<std::int32_t>(std::size(cell.building_types)), S3RE_CALL(0x00559240, ConstructBits));
        }
    }
    self->cells = cells;
    if (cells == nullptr) {
        ThrowOutOfMemory(texts::kMapPartListPtr, kGridLine);
    }
    std::memset(self->cells, 0, self->cell_count * sizeof(AiGridCell));
    std::memset(self->areas_changed, 0, sizeof(self->areas_changed));
    self->EvaluateAllCells();
    self->SumAllCells();
    g_aiLandEvaluation = self;
}

// Purpose: Compiler helper: runs a constructor on every element of an
// array (the land grid cells' bitsets).
void __stdcall VectorConstructorIterator(void* array, std::uint32_t size, std::int32_t count,
                                         msvc6::EhElementFn constructor) {
    auto* element = static_cast<std::uint8_t*>(array);
    // 0x42c9d4: dec / js on count, so INT_MIN counts as 0x80000000 elements.
    const auto last = static_cast<std::int32_t>(static_cast<std::uint32_t>(count) - 1);
    if (last < 0) {
        return;
    }
    for (std::uint32_t k = 0; k <= static_cast<std::uint32_t>(last); ++k) {
        constructor(element, nullptr);
        element += size;
    }
}

}  // namespace s3re::game

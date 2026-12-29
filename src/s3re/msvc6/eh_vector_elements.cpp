// Two element constructors the CRT's eh vector constructor iterator
// 0x61ff7f calls for global arrays (StaticInit_7acfa8, StaticInit_7e3688,
// StaticInit_7e7a20 in static_stub_others.cpp). Ghidra's analysis didn't
// create them (re/extra_functions.tsv, rows `manual`).
//
// PlayerInfo_Construct (0x005469a0): thiscall, no arguments, returns this:
//   the player info record's (g_playerInfo, 0x44 bytes) name at +8 starts
//   empty (allocator byte, then pointer / length / room = 0).
// AiPairVector_Construct (0x0058f910): thiscall, no arguments, EAX = 0: an
//   empty std::vector (allocator byte at +0, begin / end / capacity = 0).
//
// AiPairVector_Destroy (0x00596540; b2-part2, a start Ghidra missed; the
//   element destructor the atexit stubs 0x58f8f0 / 0x58f970 pass to the
//   CRT's eh vector destructor iterator 0x61f18a): thiscall, EAX = 0:
//   operator delete (0x61e4ef) on begin (also when null), then begin / end
//   / capacity = 0 (the allocator byte stays).
//
// The allocator byte: both push ECX (as stack room for the empty allocator
// object the compiler never initializes) and read its byte 3 back, so the
// byte written is the top byte of `this` (kept).

#include "game/ai/ai_layout.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// One of the computer players' per-player vectors (ai::AiHunterVector,
// ai::AiCatapultVector: the original merged their functions).
struct EmptyVector {
    std::uint8_t allocator;
    std::uint8_t padding[3];
    void* begin;     // the elements (any type: the layout is the same)
    void* end;
    void* capacity;  // the end of the room
};
static_assert(sizeof(void*) != 4 || sizeof(EmptyVector) == 16, "the MSVC 6.0 vector layout");
static_assert(sizeof(EmptyVector) == sizeof(game::ai::AiHunterVector) &&
                  offsetof(EmptyVector, begin) == offsetof(game::ai::AiHunterVector, begin),
              "another description of the AI's vectors");

using AiPairVectorConstructFn = std::uint32_t(__fastcall*)(EmptyVector* self, void* edx);

game::PlayerInfo* __fastcall PlayerInfo_Construct(game::PlayerInfo* self, void* edx);
std::uint32_t __fastcall AiPairVector_Construct(EmptyVector* self, void* edx);
std::uint32_t __fastcall AiPairVector_Destroy(EmptyVector* self, void* edx);

using PlayerInfoConstructFn = decltype(&PlayerInfo_Construct);
S3RE_HOOK(0x005469a0, PlayerInfo_Construct, PlayerInfoConstructFn, Original_PlayerInfo_Construct,
          PlayerInfo_Construct);
S3RE_HOOK(0x0058f910, AiPairVector_Construct, decltype(&AiPairVector_Construct), Original_AiPairVector_Construct,
          AiPairVector_Construct);
S3RE_HOOK(0x00596540, AiPairVector_Destroy, decltype(&AiPairVector_Destroy), Original_AiPairVector_Destroy,
          AiPairVector_Destroy);

// Purpose: Constructor of one player info record (g_playerInfo; FinishGame,
// the savegame): its name starts empty.
game::PlayerInfo* __fastcall PlayerInfo_Construct(game::PlayerInfo* self, void* /*edx*/) {
    self->name.allocator = AllocatorByteFrom(self, LeftoverByte::High);
    self->name.ptr = nullptr;
    self->name.len = 0;
    self->name.res = 0;
    return self;
}

// Purpose: Constructor of one of the computer players' per-player vectors
// (0x7e3688 {hunter, target} pairs, 0x7e7a20 catapult ids): empty.
std::uint32_t __fastcall AiPairVector_Construct(EmptyVector* self, void* /*edx*/) {
    self->allocator = AllocatorByteFrom(self, LeftoverByte::High);
    self->begin = nullptr;
    self->end = nullptr;
    self->capacity = nullptr;
    return 0;
}

// Purpose: Destructor of one of the computer players' per-player vectors
// (at program exit): frees its block and leaves it empty.
std::uint32_t __fastcall AiPairVector_Destroy(EmptyVector* self, void* /*edx*/) {
    GameOperatorDelete(self->begin);
    self->begin = nullptr;
    self->end = nullptr;
    self->capacity = nullptr;
    return 0;
}

}  // namespace s3re::msvc6

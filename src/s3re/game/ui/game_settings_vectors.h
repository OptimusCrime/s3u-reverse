#pragma once

// The operator[] index checks of the game settings' player and team vectors
// (game_settings_vectors.cpp). The Watcom library emits them out of line
// (WCValOrderedVector<Dirk::CPlayer> 0x437950, WCValSortedVector<Dirk::CTeam>
// 0x437e20) and inlines the same code into many callers (LoadSaveGame,
// SetupLocalPlayer, FindTeamForClan); those use these helpers.

#include "game/ui/game_settings_layout.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <type_traits>

namespace s3re::game {

// The two vectors' resizes (0x437820, 0x438070, 0x437d00, 0x4382a0) and the
// team's members the vector code calls (0x4a03a0, 0x4a04d0).
std::uint32_t __fastcall PlayerVector_Resize(PlayerSetupVector* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall PlayerVector_ResizeClampLength(PlayerSetupVector* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall TeamVector_Resize(TeamVector* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall TeamVector_ResizeClampLength(TeamVector* self, void* edx, std::uint32_t n);
CTeam* __fastcall CTeam_CopyConstruct(CTeam* self, void* edx, const CTeam* from);
void __fastcall CTeam_Destroy(CTeam* self, void* edx);

// The index to use for operator[](index): in range (0..length-1, signed)
// the index itself; on a non-empty vector 0 below the range and length-1
// above it; on an empty vector element 0 is made: without capacity the
// vector is resized to one element through `resize1` (a resize(1) followed by
// the length clamp; when it fails, 0 is returned at once), then element 0 is
// constructed (vtable slot 1) and the length set to 1. Vector: the library's
// class or a plain struct (the int vectors).
template <typename Vector>
std::int32_t CheckedVectorIndex(Vector* vector, std::int32_t index, std::uint32_t (*resize1)(Vector*)) {
    const std::uint32_t length = vector->length;
    const auto last = static_cast<std::int32_t>(length - 1);
    if (index >= 0 && index <= last) {
        return index;
    }
    if (length != 0) {
        return index < 0 ? 0 : last;  // (after the empty error hook 0x59f200)
    }
    if (vector->capacity == 0 && resize1(vector) == 0) {
        return 0;
    }
    if constexpr (std::is_base_of_v<watcom::WCExcept, Vector>) {
        vector->InitUpTo(0);
    } else {
        vector->LengthChanged();
    }
    vector->length = 1;
    return 0;
}

// The two out-of-line checks' growth: resize 0x437820 / 0x437d00 with the
// length clamped to 1.
std::uint32_t GrowPlayerVectorToOne(PlayerSetupVector* vector);
std::uint32_t GrowTeamVectorToOne(TeamVector* vector);
// The growth some callers inline instead (SetupLocalPlayer's LogSlot loop):
// InsertAt's reallocation to one element (operator new 0xcc, the copy
// constructor 0x49eaf0, the scalar deleting destructor 0x437fc0 with 0),
// the length clamped to 1.
std::uint32_t GrowPlayerVectorInline(PlayerSetupVector* vector);

inline std::int32_t PlayerVectorIndex(PlayerSetupVector* vector, std::int32_t index) {
    return CheckedVectorIndex(vector, index, &GrowPlayerVectorToOne);
}
inline std::int32_t TeamVectorIndex(TeamVector* vector, std::int32_t index) {
    return CheckedVectorIndex(vector, index, &GrowTeamVectorToOne);
}

}  // namespace s3re::game

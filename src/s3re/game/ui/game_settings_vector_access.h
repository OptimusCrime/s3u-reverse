#pragma once

// The Watcom value vectors' operator[] as the compiler inlined it into the
// game settings' members (Dirk\GameParams.cpp; the same code as
// GameSettings::PlayerSetup 0x4351e0, see game_settings_players.cpp): an
// index in 0..length-1 (signed) is used as it is; on a non-empty vector
// an index below 0 becomes 0 and one above becomes length-1. On an empty
// vector element 0 is made: if the capacity is 0, a block of one element is
// allocated (operator new), the first min(filled, 1) elements (signed) are
// copy-constructed into it, all `filled` old elements destroyed, the old
// block freed, filled = min(filled, 1), capacity 1; if operator new fails,
// element 0 of the old block is returned. Then (also with a capacity)
// vtable slot 1 is called with 0 and the length set to 1. The library's
// empty error hooks (0x59f200) on the way are left out.

#include "game/framework/game_new.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"

#include <cstdint>

namespace s3re::game {

template <S3RE_CODE_PARAM CopyConstruct, S3RE_CODE_PARAM Destruct, typename T>
T* InlinedVectorAt(watcom::ValueVector<T>* vector, std::int32_t index) {
    using CopyFn = void*(__fastcall*)(T* self, void* edx, const T* from);
    using DestroyFn = void(__fastcall*)(T* self, void* edx);
    const std::uint32_t length = vector->length;
    const auto last = static_cast<std::int32_t>(length - 1);
    if (index >= 0 && index <= last) {
        return vector->Elements() + index;
    }
    if (length != 0) {
        return vector->Elements() + (index < 0 ? 0 : last);
    }
    if (vector->capacity == 0) {
        const std::int32_t keep = vector->filled < 1 ? vector->filled : 1;
        T* const block = framework::AllocateObject<T>(sizeof(T));
        if (block == nullptr) {
            return vector->Elements();
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            T* const to = block + i;
            if (to != nullptr) {  // (placement new's check)
                reinterpret_cast<CopyFn>(CopyConstruct)(to, nullptr, vector->Elements() + i);
            }
        }
        for (std::int32_t i = 0; i < vector->filled; ++i) {
            reinterpret_cast<DestroyFn>(Destruct)(vector->Elements() + i, nullptr);
        }
        msvc6::GameOperatorDelete(vector->Elements());
        vector->filled = keep;
        vector->SetElements(block);
        vector->capacity = 1;
        if (vector->length > 1) {  // (the length is 0 here, so never)
            vector->length = 1;
        }
    }
    vector->LengthChanged();
    vector->length = 1;
    return vector->Elements();
}

// The variant that grows an empty vector without capacity through an
// out-of-line resize(1) (0x437d00 / 0x437820 / 0x4382a0 / 0x438070, by the
// element type): when that returns 0, element 0 of the old block; with
// `ClampLength`, a length above 1 afterwards becomes 1 (never: it is 0).
template <S3RE_CODE_PARAM Resize, bool ClampLength, typename T>
T* InlinedVectorAtResize(watcom::ValueVector<T>* vector, std::int32_t index) {
    using ResizeFn = std::uint32_t(__fastcall*)(watcom::VectorBase* self, void* edx, std::uint32_t length);
    const std::uint32_t length = vector->length;
    const auto last = static_cast<std::int32_t>(length - 1);
    if (index >= 0 && index <= last) {
        return vector->Elements() + index;
    }
    if (length != 0) {
        return vector->Elements() + (index < 0 ? 0 : last);
    }
    if (vector->capacity == 0) {
        if (reinterpret_cast<ResizeFn>(Resize)(vector, nullptr, 1) == 0) {
            return vector->Elements();
        }
        if (ClampLength && vector->length > 1) {
            vector->length = 1;
        }
    }
    vector->LengthChanged();
    vector->length = 1;
    return vector->Elements();
}

}  // namespace s3re::game

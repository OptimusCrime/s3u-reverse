// Watcom pointer vector: resize and the operator[] index check (layout and
// behaviour in ptr_vector.h).

#include "watcom/ptr_vector.h"

#include "hooks.h"
#include "msvc6/game_heap.h"

#include <cstring>
#include <vector>

namespace s3re::watcom {

namespace {

void* GameNew(std::uint32_t size) {
    return msvc6::GameOperatorNew(size);
}

void GameDelete(void* block) {
    msvc6::GameOperatorDelete(block);
}

// The common part of both resize instantiations.
bool Reallocate(PtrVector* self, std::uint32_t n) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    std::uint32_t* block = nullptr;
    if (n != 0) {
        block = static_cast<std::uint32_t*>(GameNew(n * 4));
        if (block == nullptr) {
            return false;  // (the original calls the empty error hook 0x59f200 here)
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            // The original checks each destination for null (placement new).
            std::uint32_t* const to = block + i;
            if (to != nullptr) {
                *to = self->Words()[i];
            }
        }
    }
    GameDelete(self->Words());
    self->filled = keep;
    self->data = block;
    self->capacity = n;
    return true;
}

void LengthChanged(PtrVector* self) {
    self->LengthChanged();
}

}  // namespace

S3RE_HOOK(0x00429a00, PtrVector_Resize, PtrVectorResizeFn, Original_PtrVector_Resize, PtrVector_Resize);

// Purpose: Changes the number of entries a pointer vector has room for
// (keeping the ones that fit); the screen groups use it to grow their child
// lists.
std::uint32_t __fastcall PtrVector_Resize(PtrVector* self, void* /*edx*/, std::uint32_t n) {
    return Reallocate(self, n) ? 1 : 0;
}

S3RE_HOOK(0x00437fe0, PtrVector_ResizeClampLength, PtrVectorResizeFn, Original_PtrVector_ResizeClampLength,
          PtrVector_ResizeClampLength);

// Purpose: The same resize for another vector type, which also shortens the
// used length to the new size.
std::uint32_t __fastcall PtrVector_ResizeClampLength(PtrVector* self, void* /*edx*/, std::uint32_t n) {
    if (!Reallocate(self, n)) {
        return 0;
    }
    if (self->length > n) {
        self->length = n;
    }
    return 1;
}

S3RE_HOOK(0x00428ee0, PtrVector_Index, PtrVectorIndexFn, Original_PtrVector_Index, PtrVector_Index);

// Purpose: The bounds check of a vector access: an index outside the
// vector is replaced by the nearest valid one, and an empty vector first gets
// one entry (the library's error handlers do nothing in this build).
std::uint32_t __fastcall PtrVector_Index(PtrVector* self, void* /*edx*/, std::int32_t index) {
    const std::uint32_t length = self->length;
    const std::int32_t last = static_cast<std::int32_t>(length - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (length != 0) {
        return index < 0 ? 0 : static_cast<std::uint32_t>(last);
    }
    if (self->capacity == 0) {
        if (!Reallocate(self, 1)) {
            return 0;
        }
        if (self->length > 1) {
            self->length = 1;
        }
    }
    LengthChanged(self);
    self->length = 1;
    return 0;
}

std::uint32_t PtrVector_At(PtrVector* self, std::int32_t index) {
    const std::uint32_t i = PtrVector_Index(self, nullptr, index);
    return self->Words()[i];
}

}  // namespace s3re::watcom

#pragma once

// A virtual destructor in the first place of a class's vtable, as seen by code that only knows
// the vtable (game/framework/virtuals.h, watcom/vector_base.h: views of objects whose class is
// another one). Views with more functions derive from it.
//
// Microsoft's compiler has one entry for it, a function that destroys the object and, with bit 0
// of its argument, frees the memory too. All others (the Itanium C++ ABI) have two entries, one
// that only destroys and one that frees too, so every later function is one place further on.

#include <cstdint>

namespace s3re::msvc6 {

struct DestructorVirtuals {
#ifdef _WIN32
    virtual std::uint32_t DeletingDestructor(std::uint32_t flags) = 0;  // +0x00 bit 0: free the memory too
#else
    virtual void DestroyOnly() = 0;
    virtual void DestroyAndFree() = 0;

    std::uint32_t DeletingDestructor(std::uint32_t flags) {
        const auto address = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(this));
        if ((flags & 1) != 0) {
            DestroyAndFree();
        } else {
            DestroyOnly();
        }
        return address;
    }
#endif
};

}  // namespace s3re::msvc6

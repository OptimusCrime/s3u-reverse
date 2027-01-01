#pragma once

// Objects we only delete, through their virtual destructor.

#include "game/class_types.h"
#include "msvc6/destructor_virtuals.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {
struct WaveFormat;
}

namespace s3re::game::framework {

// Any object whose class has a virtual destructor in slot 0.
using msvc6::DestructorVirtuals;

// A standard exception (std::exception).
struct StdExceptionVirtuals : DestructorVirtuals {
    virtual const char* what() const = 0;
};

// An object of a class we only delete through its vtable.
inline DestructorVirtuals& DestructorOf(void* object) { return *static_cast<DestructorVirtuals*>(object); }

}  // namespace s3re::game::framework

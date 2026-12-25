#pragma once

// Documented exception (docs/reimplementation_notes.md, "Documented
// exceptions"); tools/idiomatic.py counts its calls as such.

namespace s3re::watcom {

// Purpose: a Watcom container as the other of its two types: the plain
// struct of its fields (watcom/vector_base.h, skip_list.h) or the library's
// class (value_vector.h, value_skip_list.h). The original's linker folded the
// functions of equal template instances into one, so a hooked function gets
// containers of any element type and can only take the plain struct; what the
// caller has is an object of the class. Both have the same bytes
// (static_asserts beside the classes).
template <typename As, typename Container>
__forceinline As* SameContainer(Container* container) noexcept {
    return reinterpret_cast<As*>(container);
}

}  // namespace s3re::watcom

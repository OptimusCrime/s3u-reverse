#pragma once

// The casts the system's functions force on their callers. Each helper does one such conversion and nothing else;
// docs/reimplementation_notes.md ("Documented exceptions") describes them.

#include <cstdint>

namespace s3re::game::framework {

// GetProcAddress's result as the type of the function it names. The API returns every exported function as one untyped
// address (FARPROC); the caller knows the real type from the name it asked for.
template <typename Fn>
__forceinline Fn ProcedureAs(void* procedure) noexcept {
    return reinterpret_cast<Fn>(procedure);
}

// A pointer carried in a window message's WPARAM or LPARAM (an object address the game posts with its own messages,
// WM_CREATE's CREATESTRUCT): the message parameters are numbers.
template <typename T>
__forceinline T* MessagePointer(std::uintptr_t value) noexcept {
    return reinterpret_cast<T*>(value);
}

// The LPARAM (or WPARAM) that carries such a pointer in a message the game posts (see MessagePointer).
__forceinline std::intptr_t MessageParameterOf(const void* object) noexcept {
    return reinterpret_cast<std::intptr_t>(object);
}

// A small number an API takes in place of a pointer: DirectInput's predefined properties (DIPROP_BUFFERSIZE is the
// "GUID" at address 1), a window class's background as a system colour + 1.
template <typename T>
__forceinline T* NumberInPlaceOf(std::uintptr_t number) noexcept {
    return reinterpret_cast<T*>(number);
}

}  // namespace s3re::game::framework

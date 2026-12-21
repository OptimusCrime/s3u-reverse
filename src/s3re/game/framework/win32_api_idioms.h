#pragma once

// Documented exceptions (user decision 2026-12-19, standalone stage 4): the
// casts the Win32 API itself forces on its callers. Each helper does one
// such conversion and nothing else; docs/reimplementation_notes.md
// ("Documented exceptions") describes them and lists where they are used,
// tools/idiomatic.py counts their calls as "documented exception".

#include <cstdint>

namespace s3re::game::framework {

// Purpose: GetProcAddress's result as the type of the function it names.
// The API returns every exported function as one untyped address (FARPROC);
// the caller knows the real type from the name it asked for.
template <typename Fn>
__forceinline Fn ProcedureAs(void* procedure) noexcept {
    return reinterpret_cast<Fn>(procedure);
}

// Purpose: the buffer argument of FormatMessageA with
// FORMAT_MESSAGE_ALLOCATE_BUFFER: the API declares it as the text (`char*`)
// but, with that flag, takes the address of a `char*` that receives the
// text it allocates (LocalAlloc).
__forceinline char* AllocatedBufferArgument(char** text) noexcept {
    return reinterpret_cast<char*>(text);
}

// Purpose: an object pointer stored in a window's extra bytes
// (SetWindowLongA takes a 32-bit LONG; the original keeps the window's C++
// object there).
template <typename T>
__forceinline std::int32_t WindowLongOf(const T* object) noexcept {
    return static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(object));
}

// Purpose: the object pointer GetWindowLongA reads back from a window's
// extra bytes (see WindowLongOf).
template <typename T>
__forceinline T* WindowLongObject(std::int32_t value) noexcept {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(static_cast<std::uint32_t>(value)));
}

}  // namespace s3re::game::framework

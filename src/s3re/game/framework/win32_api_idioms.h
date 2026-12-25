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
// (SetWindowLongPtrA takes a LONG_PTR; the original keeps the window's C++
// object there).
template <typename T>
__forceinline std::intptr_t WindowLongOf(const T* object) noexcept {
    return reinterpret_cast<std::intptr_t>(object);
}

// Purpose: the object pointer GetWindowLongA reads back from a window's
// extra bytes (see WindowLongOf).
template <typename T>
__forceinline T* WindowLongObject(std::intptr_t value) noexcept {
    return reinterpret_cast<T*>(value);
}

// Purpose: a typed pointer variable given to an API out parameter that is
// declared `void**` for every type it can return: COM's CoCreateInstance and
// QueryInterface (the interface the IID names), CreateDIBSection (the
// bitmap's bits). The SDK's own IID_PPV_ARGS makes the same cast.
template <typename T>
__forceinline void** UntypedOutArgument(T** slot) noexcept {
    return reinterpret_cast<void**>(slot);
}

// Purpose: a pointer carried in a window message's WPARAM or LPARAM (an
// object address the game posts with its own messages, WM_CREATE's
// CREATESTRUCT): the message parameters are numbers.
template <typename T>
__forceinline T* MessagePointer(std::uintptr_t value) noexcept {
    return reinterpret_cast<T*>(value);
}

// Purpose: the LPARAM (or WPARAM) that carries such a pointer in a message
// the game posts (see MessagePointer).
__forceinline std::intptr_t MessageParameterOf(const void* object) noexcept {
    return reinterpret_cast<std::intptr_t>(object);
}

// Purpose: the window of an MCI video device: `status <alias> window handle`
// answers with the handle as a decimal number in a text.
__forceinline void* WindowOfMciAnswer(std::int32_t number) noexcept {
    return reinterpret_cast<void*>(static_cast<std::intptr_t>(number));
}

// Purpose: the object pointer given to timeSetEvent for its callback: the
// API declares the user value as a number (DWORD_PTR).
__forceinline std::uintptr_t TimerUserValueOf(const void* object) noexcept {
    return reinterpret_cast<std::uintptr_t>(object);
}

// Purpose: the object pointer a timeSetEvent callback gets back as its user
// value (see TimerUserValueOf).
template <typename T>
__forceinline T* TimerUserObject(std::uintptr_t value) noexcept {
    return reinterpret_cast<T*>(value);
}

// Purpose: a small number an API takes in place of a pointer: DirectInput's
// predefined properties (DIPROP_BUFFERSIZE is the "GUID" at address 1), a
// window class's background as a system colour + 1.
template <typename T>
__forceinline T* NumberInPlaceOf(std::uintptr_t number) noexcept {
    return reinterpret_cast<T*>(number);
}

}  // namespace s3re::game::framework

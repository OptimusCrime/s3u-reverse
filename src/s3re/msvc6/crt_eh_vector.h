#pragma once

// The CRT's array helpers for objects with constructors and destructors
// (msvc6/crt_eh_vector.cpp): `eh vector constructor iterator' 0x61ff7f and
// `eh vector destructor iterator' 0x61f18a. Our replacements walk the array
// in bytes (char*); callers with an array of objects use the two inline
// functions below.

#include "game/call.h"

#include <cstdint>

namespace s3re::msvc6 {

// An element's constructor or destructor (thiscall, no arguments).
using EhElementFn = void(__fastcall*)(void* self, void* edx);

void __stdcall EhVector_Construct(char* ptr, std::uint32_t size, std::int32_t count, EhElementFn ctor, EhElementFn dtor);
void __stdcall EhVector_Destroy(char* ptr, std::uint32_t size, std::int32_t count, EhElementFn dtor);

// Constructs the `count` objects of `size` bytes at `first`; an exception
// destroys the ones built so far.
inline void EhConstructObjects(void* first, std::uint32_t size, std::int32_t count, EhElementFn ctor, EhElementFn dtor) {
    S3RE_CALL(0x0061ff7f, EhVector_Construct)(static_cast<char*>(first), size, count, ctor, dtor);
}
// Destroys the objects at `first`, the last one first.
inline void EhDestroyObjects(void* first, std::uint32_t size, std::int32_t count, EhElementFn dtor) {
    S3RE_CALL(0x0061f18a, EhVector_Destroy)(static_cast<char*>(first), size, count, dtor);
}

}  // namespace s3re::msvc6

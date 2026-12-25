#pragma once

// Microsoft's compiler functions the game's code uses. On Windows the compiler's
// own header; elsewhere clang with -fms-extensions knows the first two
// and the others are written here.
#ifdef _WIN32
#include_next <intrin.h>
#else

#include <stddef.h>

extern "C" void* _ReturnAddress();
extern "C" void* _AddressOfReturnAddress();

// (Macros where clang knows the name as its own but not the function on this system.)
#define __fastfail(code) __builtin_trap()
#define _InterlockedExchangePointer(target, value) __atomic_exchange_n(target, value, __ATOMIC_SEQ_CST)

// Byte by byte, upwards, also when the two overlap.
inline void __movsb(unsigned char* to, const unsigned char* from, size_t count) {
    for (; count != 0; --count) {
        *const_cast<volatile unsigned char*>(to++) = *from++;
    }
}

inline void __movsd(unsigned long* to, const unsigned long* from, size_t count) {
    __movsb(reinterpret_cast<unsigned char*>(to), reinterpret_cast<const unsigned char*>(from), count * 4);
}

inline unsigned long _byteswap_ulong(unsigned long value) {
    return __builtin_bswap32(static_cast<unsigned>(value));
}

inline unsigned short _byteswap_ushort(unsigned short value) {
    return __builtin_bswap16(value);
}

#if defined(__x86_64__) || defined(__i386__)
#include <xmmintrin.h>
#else
// (Only for the log: round to nearest, nothing raised, as an x86 thread starts.)
inline unsigned _mm_getcsr() {
    return 0x1f80;
}
#endif

#endif

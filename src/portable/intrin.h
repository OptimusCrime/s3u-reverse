#pragma once

// Microsoft's compiler functions the game's code uses. On Windows the compiler's
// own header; elsewhere clang with -fms-extensions knows the first two
// and the others are written here.
#ifdef _WIN32
#include_next <intrin.h>
#else

#include <stddef.h>
#include <stdint.h>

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

// (Microsoft's takes `unsigned long`, which has 4 bytes there.)
inline void __movsd(void* to, const void* from, size_t count) {
    __movsb(static_cast<unsigned char*>(to), static_cast<const unsigned char*>(from), count * 4);
}

inline uint32_t _byteswap_ulong(uint32_t value) {
    return __builtin_bswap32(value);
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

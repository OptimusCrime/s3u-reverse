#pragma once

// How our code names data in S3.EXE's image (globals, constant tables,
// strings). S3.EXE always loads at 0x400000, so every such object has a
// fixed address. Each one is declared exactly once, with its type, in
// game/globals.h (variables), game/tables.h (constant tables),
// game/texts.h (strings) or game/vtables.h (vtables and other
// compiler-generated class data); re/globals.csv records what is known
// about it. tools/typed_access_lint.py rejects data addresses anywhere
// else.
//
// Declarations look like
//
//   inline constexpr GameGlobal<std::uint32_t> g_gameTick{0x7dfd48};
//
// and are used like variables: `g_gameTick & 0x3f`, `g_gameTick = 0`,
// `g_settlerTypeClass[type]`, `g_aiWorld->tiles`, `&g_playerInfo`.
// The object only holds the address and is constant-initialized (no
// dynamic initializer), so it works in code the emulator runs, which
// never runs the DLL's startup code.
//
// Our own variables (standalone stage 3, step 4): with S3RE_DIRECT_CALLS
// (the direct build, run only by the host) every address inside S3.EXE's
// .data names the same offset in g_ourData, our copy of that section,
// which the host fills from S3.EXE's image data before anything else runs
// (so the variables start with the original's initial values). The
// injected build keeps the original addresses (tests, emulator). Through
// GameGlobal this costs nothing: the address is a constant, so the
// mapping folds away. Raw data addresses elsewhere (the generated
// static-initializer stubs) go through S3RE_DATA(address).
//
// Constant tables and texts (step 5): the same for S3.EXE's .rdata, copied
// to g_ourRdata (its import slots included, as the host resolved and
// patched them), and for the few constants dinput.lib keeps in the code
// section (g_ourCodeData); GameText maps its address too. The pointers
// stored inside the copies are rewritten when the host starts
// (host/data_relocation.cpp): nothing of the direct build reads S3.EXE's
// address range, which the host keeps inaccessible.

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace s3re::game {

inline constexpr std::uintptr_t kDataBegin = 0x00692000;  // raw-ok: S3.EXE's .data
inline constexpr std::uintptr_t kDataBytes = 0x00158ac8;  // its VirtualSize (initialized part 0x116000)
inline constexpr std::uintptr_t kRdataBegin = 0x00655000;  // raw-ok: S3.EXE's .rdata (import slots first)
inline constexpr std::uintptr_t kRdataBytes = 0x0003cb36;  // its VirtualSize

inline constexpr std::uintptr_t kCodeDataBegin = 0x0062eef0;  // raw-ok: dinput.lib's mouse format, in .text
inline constexpr std::uintptr_t kCodeDataBytes = 0x88;        // seven object formats and the data format

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
extern std::uint8_t g_ourData[kDataBytes];    // host/our_data.cpp
extern std::uint8_t g_ourRdata[kRdataBytes];  // host/our_data.cpp
extern std::uint8_t g_ourCodeData[kCodeDataBytes];  // host/our_data.cpp

// The address our code uses for `address`: in .data or .rdata, our copy.
inline std::uintptr_t OurDataAddress(std::uintptr_t address) {
    if (address - kDataBegin < kDataBytes) {
        return reinterpret_cast<std::uintptr_t>(&g_ourData[address - kDataBegin]);
    }
    if (address - kRdataBegin < kRdataBytes) {
        return reinterpret_cast<std::uintptr_t>(&g_ourRdata[address - kRdataBegin]);
    }
    if (address - kCodeDataBegin < kCodeDataBytes) {
        return reinterpret_cast<std::uintptr_t>(&g_ourCodeData[address - kCodeDataBegin]);
    }
    return address;
}

// Whether `address` is inside one of our copies.
inline bool InOurData(std::uintptr_t address) {
    return address - reinterpret_cast<std::uintptr_t>(g_ourData) < kDataBytes ||
           address - reinterpret_cast<std::uintptr_t>(g_ourRdata) < kRdataBytes ||
           address - reinterpret_cast<std::uintptr_t>(g_ourCodeData) < kCodeDataBytes;
}
#define S3RE_DATA_CONSTEXPR
#else
constexpr std::uintptr_t OurDataAddress(std::uintptr_t address) {
    return address;
}
inline bool InOurData(std::uintptr_t) {
    return false;
}
#define S3RE_DATA_CONSTEXPR constexpr
#endif

// A raw data address of S3.EXE in our code (the generated stubs): ours in
// the direct build, see above.
#define S3RE_DATA(address) (::s3re::game::OurDataAddress(address))

template <typename T>
class GameGlobal {
public:
    explicit constexpr GameGlobal(std::uintptr_t address) : address_(address) {}

    // Not copyable: so that passing a global to a variadic function (such
    // as DebugLog) or to a deducing template fails to compile instead of
    // passing this wrapper; write `.get()` there.
    GameGlobal(const GameGlobal&) = delete;
    GameGlobal& operator=(const GameGlobal&) = delete;

    // The object (in S3.EXE's memory; in the direct build our copy of it).
    T& get() const { return *reinterpret_cast<T*>(OurDataAddress(address_)); }
    operator T&() const { return get(); }
    T* operator&() const { return reinterpret_cast<T*>(OurDataAddress(address_)); }
    // Where the object is (not constexpr in the direct build).
    S3RE_DATA_CONSTEXPR std::uintptr_t address() const { return OurDataAddress(address_); }
    // Its address in S3.EXE.
    constexpr std::uintptr_t original() const { return address_; }

    // Member access: a struct global, or a global that holds a pointer.
    auto operator->() const {
        if constexpr (std::is_pointer_v<T>) {
            return get();
        } else {
            return &get();
        }
    }

    // Element access: array globals and pointer globals.
    template <typename I>
    decltype(auto) operator[](I index) const {
        return get()[index];
    }

    T& operator=(const std::remove_cv_t<T>& value) const { return get() = value; }
    template <typename U>
    T& operator+=(const U& value) const {
        return get() += value;
    }
    template <typename U>
    T& operator-=(const U& value) const {
        return get() -= value;
    }
    template <typename U>
    T& operator|=(const U& value) const {
        return get() |= value;
    }
    template <typename U>
    T& operator&=(const U& value) const {
        return get() &= value;
    }
    template <typename U>
    T& operator^=(const U& value) const {
        return get() ^= value;
    }
    T& operator++() const { return ++get(); }
    T& operator--() const { return --get(); }
    auto operator++(int) const { return get()++; }  // (auto: T may be an array type)
    auto operator--(int) const { return get()--; }

private:
    std::uintptr_t address_;
};

// A string in S3.EXE's data (DebugLog formats, texts, file names). Only
// its address matters: the game passes these pointers around, and our
// replacements pass the same pointers.
class GameText {
public:
    explicit constexpr GameText(std::uintptr_t address) : address_(address) {}

    const char* c_str() const { return reinterpret_cast<const char*>(OurDataAddress(address_)); }
    operator const char*() const { return c_str(); }
    S3RE_DATA_CONSTEXPR std::uintptr_t address() const { return OurDataAddress(address_); }
    constexpr std::uintptr_t original() const { return address_; }

private:
    std::uintptr_t address_;
};

}  // namespace s3re::game

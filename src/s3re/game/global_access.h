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
// Declarations:
//
//   S3RE_GLOBAL(g_gameTick, 0x7dfd48, std::uint32_t);            a variable
//   S3RE_GLOBAL_PART(g_part, 0x7dfd4c, g_whole, std::uint16_t);  a name for a part of one
//   S3RE_GLOBAL_MEMBER(g_part, 0x7dfd4c, g_whole, offsetof(Whole, part), std::uint16_t);  a member of a struct with pointers
//   S3RE_CONSTANT(g_table, 0x6586ac, const std::int32_t[6][4]);  a constant (`T[]`: length unknown)
//   S3RE_IMPORT(g_importSleep, 0x6550dc, SleepImport);           a Windows function
//   S3RE_TEXT(kNewline, 0x699000, "\n");                         a string (game/texts.h)
//
// They are used like variables: `g_gameTick & 0x3f`, `g_gameTick = 0`,
// `g_settlerTypeClass[type]`, `g_aiWorld->tiles`, `&g_playerInfo`.
//
// In the injected build each is a GameGlobal: it only holds the address in
// S3.EXE's memory and is constant-initialized (no dynamic initializer), so
// it works in code the emulator runs, which never runs the DLL's startup
// code.
//
// In the direct build (s3re.exe; standalone stage 3, steps 8 to 11) each
// has storage of its own in our program, defined in the generated files
// host/game_variables.cpp, game_constants.cpp, game_imports.cpp (`python
// tools/game_variables.py gen` after a change) and game_texts.cpp (`python
// tools/game_texts.py gen`), which do not compile if two objects overlap.
// Variables and constants are filled from the user's own game at startup
// (host/our_data.cpp): the game's numbers are not in our source. The
// pointers in them are rewritten when the host starts
// (host/data_relocation.cpp). Raw data addresses elsewhere (the generated
// static-initializer stubs) go through S3RE_DATA(address). Nothing reads
// S3.EXE's address range, which the host keeps inaccessible.

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace s3re::game {

inline constexpr std::uintptr_t kDataBegin = 0x00692000;   // raw-ok: S3.EXE's .data
inline constexpr std::uintptr_t kRdataBegin = 0x00655000;  // raw-ok: S3.EXE's .rdata (import slots first)

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
// Where the object at S3.EXE's `address` is in our program: one of our
// variables (S3RE_GLOBAL), constants (S3RE_CONSTANT) or texts
// (game/texts.h), or a string only our tables point to. Looks it up: for
// startup code and the generated stubs. An address we have nothing for
// stays as it is, in the range the host keeps inaccessible.
std::uintptr_t VariableAddress(std::uintptr_t address);  // host/our_data.cpp

// Whether S3.EXE's `address` is inside one of those whose bytes are S3.EXE's
// (not one with pointers in a 64-bit build).
bool CopiedAsItIs(std::uintptr_t address);  // host/our_data.cpp

// Whether `address` (not S3.EXE's) is inside one of those.
bool InOurData(std::uintptr_t address);  // host/our_data.cpp
#define S3RE_DATA_CONSTEXPR
#else
constexpr std::uintptr_t VariableAddress(std::uintptr_t address) {
    return address;
}
inline bool InOurData(std::uintptr_t) {
    return false;
}
#define S3RE_DATA_CONSTEXPR constexpr
#endif

// A raw data address of S3.EXE in our code (the generated stubs): ours in
// the direct build, see above.
#define S3RE_DATA(address) (::s3re::game::VariableAddress(address))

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
    T& get() const { return *reinterpret_cast<T*>(VariableAddress(address_)); }
    operator T&() const { return get(); }
    T* operator&() const { return reinterpret_cast<T*>(VariableAddress(address_)); }
    // Where the object is (not constexpr in the direct build).
    S3RE_DATA_CONSTEXPR std::uintptr_t address() const { return VariableAddress(address_); }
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

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS

// After each variable: bytes nobody may touch, checked when the game ends
// (host/our_data.cpp), because a global whose type here is smaller than the
// object the original keeps there would be written past its end.
inline constexpr std::size_t kRedZoneBytes = 32;
inline constexpr std::uint8_t kRedZoneByte = 0xFD;

// A variable of ours that replaces the one at `address` in S3.EXE, used
// like a GameGlobal. (Declared `extern const` with mutable storage, so that
// T may be incomplete where it is only passed on.)
template <typename T>
class GameVariable {
public:
    explicit constexpr GameVariable(std::uintptr_t address) : address_(address) {}
    GameVariable(const GameVariable&) = delete;
    GameVariable& operator=(const GameVariable&) = delete;

    T& get() const { return *reinterpret_cast<T*>(storage_.bytes); }
    operator T&() const { return get(); }
    T* operator&() const { return reinterpret_cast<T*>(storage_.bytes); }
    std::uintptr_t address() const { return reinterpret_cast<std::uintptr_t>(storage_.bytes); }
    // The address of the original's variable.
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
    struct Storage {
        // (more than 8 only in 64 bits: a CONTEXT is copied in 16-byte steps)
        alignas(alignof(T) > 8 ? alignof(T) : 8) std::uint8_t bytes[sizeof(T) + kRedZoneBytes];
    };
    mutable Storage storage_{};
    std::uintptr_t address_;
};

// A constant of S3.EXE (a table, a scalar) with storage of our own, filled
// from the game's data at startup and never written after that. `Bytes` is
// that storage (host/game_constants.cpp, generated): it starts with
// kConstantMargin bytes of what stands before the table in S3.EXE and ends
// with some of what follows it, because the original reads some tables with
// an index outside of them.
inline constexpr std::size_t kConstantMargin = 64;

template <typename T, std::uint8_t* Bytes, std::uintptr_t Address>
class GameConstant {
public:
    constexpr GameConstant() = default;
    GameConstant(const GameConstant&) = delete;
    GameConstant& operator=(const GameConstant&) = delete;

    T& get() const { return *reinterpret_cast<T*>(Bytes + kConstantMargin); }
    operator T&() const { return get(); }
    T* operator&() const { return reinterpret_cast<T*>(Bytes + kConstantMargin); }
    std::uintptr_t address() const { return reinterpret_cast<std::uintptr_t>(Bytes + kConstantMargin); }
    // The address of the original's table.
    constexpr std::uintptr_t original() const { return Address; }

    auto operator->() const { return &get(); }
    template <typename I>
    decltype(auto) operator[](I index) const {
        return get()[index];
    }
};

// One row per constant, sorted by address (host/game_constants.cpp).
struct GameConstantRow {
    std::uintptr_t address;
    std::uint8_t* storage;  // the margin first
    std::size_t bytes;      // of the table itself
    std::size_t stored;     // of the storage
    std::size_t original;   // the table's bytes in S3.EXE: less in a 64-bit build if it holds pointers
    void (*widen)(void* to, const std::uint8_t* from);  // then: fills it (host/widen.h); null: cannot
};

// One row per variable, sorted by address (host/game_variables.cpp).
struct GameVariableRow {
    const char* name;
    std::uintptr_t address;
    std::uint8_t* storage;
    std::size_t bytes;
    std::size_t original;  // its bytes in S3.EXE, see GameConstantRow
    void (*widen)(void* to, const std::uint8_t* from);
};

// A variable that is a part of another one (S3RE_GLOBAL_PART): shares its
// storage. `Whole` is the GameVariable, Address the part's in S3.EXE. For a
// member after pointers (S3RE_GLOBAL_MEMBER) Offset is its place in ours,
// which a 64-bit build moves.
inline constexpr std::size_t kOriginalOffset = static_cast<std::size_t>(-1);
template <typename T, const auto& Whole, std::uintptr_t Address, std::size_t Offset = kOriginalOffset>
class GameVariablePart {
public:
    constexpr GameVariablePart() = default;
    GameVariablePart(const GameVariablePart&) = delete;
    GameVariablePart& operator=(const GameVariablePart&) = delete;

    T& get() const { return *reinterpret_cast<T*>(address()); }
    operator T&() const { return get(); }
    T* operator&() const { return reinterpret_cast<T*>(address()); }
    std::uintptr_t address() const {
        if constexpr (Offset != kOriginalOffset) {
            return Whole.address() + Offset;
        } else {
            return Whole.address() + (Address - Whole.original());
        }
    }
    constexpr std::uintptr_t original() const { return Address; }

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
};

#define S3RE_GLOBAL(name, address, ...) extern const GameVariable<__VA_ARGS__> name
#define S3RE_CONSTANT(name, address, ...)  \
    extern std::uint8_t name##_storage[]; \
    inline constexpr GameConstant<__VA_ARGS__, name##_storage, address> name{}
// A Windows function the game calls through S3.EXE's import table, named
// g_import + its name: here a variable with the address of the function our
// own program imports (host/game_imports.cpp, generated), so that the host
// and the tooling can still put another function there.
#define S3RE_IMPORT(name, address, ...) extern const GameVariable<__VA_ARGS__> name
#define S3RE_GLOBAL_PART(name, address, whole, ...) \
    inline constexpr GameVariablePart<__VA_ARGS__, whole, address> name{}
#define S3RE_GLOBAL_MEMBER(name, address, whole, offset, ...) \
    inline constexpr GameVariablePart<__VA_ARGS__, whole, address, offset> name{}
#else
#define S3RE_GLOBAL(name, address, ...) inline constexpr GameGlobal<__VA_ARGS__> name{address}
#define S3RE_CONSTANT(name, address, ...) inline constexpr GameGlobal<__VA_ARGS__> name{address}
#define S3RE_IMPORT(name, address, ...) inline constexpr GameGlobal<__VA_ARGS__> name{address}
#define S3RE_GLOBAL_PART(name, address, whole, ...) inline constexpr GameGlobal<__VA_ARGS__> name{address}
#define S3RE_GLOBAL_MEMBER(name, address, whole, offset, ...) inline constexpr GameGlobal<__VA_ARGS__> name{address}
#endif

// The strings of S3.EXE's data (DebugLog formats, texts, file names),
// declared in game/texts.h:
//
//   S3RE_TEXT(kName, address, "the text");
//   S3RE_WIDE_TEXT(kWideName, address, L"the text");
//   S3RE_TEXT_FROM_GAME(kName, address, bytes);
//
// In the injected build only the address matters: the game passes these
// pointers around, and our replacements pass the same pointers. In the
// direct build the text is ours; tools/game_texts.py compares them with
// S3.EXE. The last form is for a text that does not belong in our source
// (the patch server's logon): the direct build reads it from the game.
template <typename Char>
class BasicGameText {
public:
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    // A text given by its address: S3.EXE's, or already ours.
    explicit BasicGameText(std::uintptr_t address)
        : address_(address), text_(reinterpret_cast<const Char*>(VariableAddress(address))) {}
    constexpr BasicGameText(std::uintptr_t address, const Char* text) : address_(address), text_(text) {}

    constexpr const Char* c_str() const { return text_; }
    std::uintptr_t address() const { return reinterpret_cast<std::uintptr_t>(text_); }
#else
    explicit constexpr BasicGameText(std::uintptr_t address) : address_(address) {}

    const Char* c_str() const { return reinterpret_cast<const Char*>(address_); }
    constexpr std::uintptr_t address() const { return address_; }
#endif
    operator const Char*() const { return c_str(); }
    // A wide text as the characters the game's std::wstring holds.
    const std::uint16_t* chars() const { return reinterpret_cast<const std::uint16_t*>(c_str()); }
    // Its address in S3.EXE.
    constexpr std::uintptr_t original() const { return address_; }

private:
    std::uintptr_t address_;
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    const Char* text_;
#endif
};
using GameText = BasicGameText<char>;
using GameWideText = BasicGameText<wchar_t>;

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
#define S3RE_TEXT(name, address, text) inline constexpr GameText name{address, text}
#define S3RE_WIDE_TEXT(name, address, text) inline constexpr GameWideText name{address, text}
#define S3RE_TEXT_FROM_GAME(name, address, bytes) \
    extern char name##_bytes[bytes];              \
    inline constexpr GameText name{address, name##_bytes}

// One row per text (host/game_texts.cpp, generated), sorted by address.
struct GameTextRow {
    std::uintptr_t address;
    const void* text;
    std::size_t bytes;  // with its closing zero
    char* fill;         // S3RE_TEXT_FROM_GAME: where the game's text goes
};
#else
#define S3RE_TEXT(name, address, text) inline constexpr GameText name{address}
#define S3RE_WIDE_TEXT(name, address, text) inline constexpr GameWideText name{address}
#define S3RE_TEXT_FROM_GAME(name, address, bytes) inline constexpr GameText name{address}
#endif

}  // namespace s3re::game

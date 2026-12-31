#pragma once

// Filling a table or variable of ours that holds pointers from S3.EXE's data
// (host/our_data.cpp, docs/history/64bit_plan.md). There every pointer has 32 bits and
// names a place in S3.EXE; in a 64-bit build ours have 64 bits, so the bytes
// can't be copied: each field is read by its type, and each pointer becomes the
// address of our function, variable or text (RelocatedPointer).
//
// The structs are listed here field by field. One that is missing has no
// WidenOf; if its data in S3.EXE is not all zero, the program stops at start.

#include "game/framework/direct_input.h"
#include "game/globals.h"
#include "game/tables.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace s3re::host {

// Our address for the pointer `value` in S3.EXE's data (data_relocation.cpp).
std::uintptr_t RelocatedPointer(std::uint32_t value);

// Reads one T at `from` and moves `from` past it.
template <typename T>
struct Widened {
    static constexpr bool kKnown = std::is_arithmetic_v<T> || std::is_enum_v<T>;
    static void Read(T& to, const std::uint8_t*& from) {
        std::memcpy(&to, from, sizeof(T));
        from += sizeof(T);
    }
};

template <typename T>
struct Widened<T*> {
    static constexpr bool kKnown = true;
    static void Read(T*& to, const std::uint8_t*& from) {
        std::uint32_t value;
        std::memcpy(&value, from, sizeof(value));
        from += sizeof(value);
        to = reinterpret_cast<T*>(RelocatedPointer(value));
    }
};

template <typename T, std::size_t N>
struct Widened<T[N]> {
    static constexpr bool kKnown = Widened<T>::kKnown;
    static void Read(T (&to)[N], const std::uint8_t*& from) {
        for (T& element : to) {
            Widened<T>::Read(element, from);
        }
    }
};

// The fields of a struct in their order (its 32-bit layout has no gaps).
template <typename Struct, auto... Fields>
struct WidenedFields {
    static constexpr bool kKnown = true;
    static void Read(Struct& to, const std::uint8_t*& from) { (ReadField(to, Fields, from), ...); }

private:
    template <typename Type>
    static void ReadField(Struct& to, Type Struct::* field, const std::uint8_t*& from) {
        std::remove_cv_t<Type> value;  // (a field of a packed struct has no aligned address)
        Widened<std::remove_cv_t<Type>>::Read(value, from);
        const std::size_t offset = static_cast<std::size_t>(reinterpret_cast<const std::uint8_t*>(&(to.*field)) -
                                                            reinterpret_cast<const std::uint8_t*>(&to));
        std::memcpy(reinterpret_cast<std::uint8_t*>(&to) + offset, &value, sizeof(value));
    }
};

template <>
struct Widened<game::DSErrorName>
    : WidenedFields<game::DSErrorName, &game::DSErrorName::code, &game::DSErrorName::text> {};
template <>
struct Widened<game::KnownMapEntry> : WidenedFields<game::KnownMapEntry, &game::KnownMapEntry::name,
                                                    &game::KnownMapEntry::checksum, &game::KnownMapEntry::kind> {};
template <>
struct Widened<game::CrtLocaleCategory>
    : WidenedFields<game::CrtLocaleCategory, &game::CrtLocaleCategory::name, &game::CrtLocaleCategory::locale,
                    &game::CrtLocaleCategory::init> {};
template <>
struct Widened<game::CrtRuntimeErrorText>
    : WidenedFields<game::CrtRuntimeErrorText, &game::CrtRuntimeErrorText::code, &game::CrtRuntimeErrorText::text> {};
template <>
struct Widened<msvc6::Msvc6File>
    : WidenedFields<msvc6::Msvc6File, &msvc6::Msvc6File::ptr, &msvc6::Msvc6File::cnt, &msvc6::Msvc6File::base,
                    &msvc6::Msvc6File::flag, &msvc6::Msvc6File::file, &msvc6::Msvc6File::charbuf,
                    &msvc6::Msvc6File::bufsiz, &msvc6::Msvc6File::tmpfname> {};
template <>
struct Widened<game::framework::DirectInputObjectFormat>
    : WidenedFields<game::framework::DirectInputObjectFormat, &game::framework::DirectInputObjectFormat::id,
                    &game::framework::DirectInputObjectFormat::offset, &game::framework::DirectInputObjectFormat::type,
                    &game::framework::DirectInputObjectFormat::flags> {};
// DirectInput's own sizes in it are those of its 64-bit structs.
template <>
struct Widened<game::framework::DirectInputDataFormat>
    : WidenedFields<game::framework::DirectInputDataFormat, &game::framework::DirectInputDataFormat::bytes,
                    &game::framework::DirectInputDataFormat::object_bytes,
                    &game::framework::DirectInputDataFormat::flags, &game::framework::DirectInputDataFormat::data_bytes,
                    &game::framework::DirectInputDataFormat::object_count,
                    &game::framework::DirectInputDataFormat::objects> {
    static void Read(game::framework::DirectInputDataFormat& to, const std::uint8_t*& from) {
        WidenedFields::Read(to, from);
        to.bytes = sizeof(game::framework::DirectInputDataFormat);
        to.object_bytes = sizeof(game::framework::DirectInputObjectFormat);
    }
};

using WidenFn = void (*)(void* to, const std::uint8_t* from);

// The function that fills an object of the type of the reference `Reference`,
// or null if its struct is not listed above.
template <typename Reference>
constexpr WidenFn WidenOf() {
    using T = std::remove_cvref_t<Reference>;
    if constexpr (Widened<T>::kKnown) {
        return [](void* to, const std::uint8_t* from) {
            using Element = std::remove_all_extents_t<T>;
            auto* element = static_cast<std::remove_cv_t<Element>*>(to);
            for (std::size_t k = 0; k < sizeof(T) / sizeof(Element); ++k) {
                Widened<std::remove_cv_t<Element>>::Read(element[k], from);
            }
        };
    } else {
        return nullptr;
    }
}

}  // namespace s3re::host

namespace s3re::game {
using host::WidenOf;  // (the generated rows)
}

// Tables are byte storage; the ones with pointers need their alignment.
#define S3RE_TABLE_ALIGNMENT alignas(16)

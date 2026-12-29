#pragma once

// Building and destroying the game's classes that have virtual bases.
//
// The original's constructors take a hidden last argument, "most derived": 0 builds only the class's own part,
// inside a derived object. Our derived classes are C++ classes that build their parts themselves, so every call
// builds a whole object:
//
//   S3RE_CONSTRUCT_PART(X, X_ConstructPart, int argument, std::uint32_t mostDerived);  // X_ConstructPart(self, 5, 1)
//   S3RE_DESTROY_PART(X, X_DestroyPart);
//
// A call with 0, or of a destructor for the own part alone, ends the program.

#include "common/word_size.h"
#include "game/vtables.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <new>
#include <tuple>
#include <type_traits>
#include <utility>

namespace s3re::msvc6 {

[[noreturn]] void BuiltAsPartOfAnotherObject(const char* part);  // msvc6/virtual_base.cpp
[[noreturn]] void OwnPartDestroyed(const char* part);

template <typename Class>
struct WholeConstruction {
    const char* name;

    // The arguments and, last, the "most derived" flag.
    template <typename... Args>
    Class* operator()(Class* self, Args&&... args) const {
        auto all = std::forward_as_tuple(std::forward<Args>(args)...);
        constexpr std::size_t kFlag = sizeof...(Args) - 1;
        if (std::get<kFlag>(all) == 0) {
            BuiltAsPartOfAnotherObject(name);
        }
        if constexpr (std::is_abstract_v<Class>) {
            BuiltAsPartOfAnotherObject(name);  // (its whole object is another class: CGameAppDraw)
        } else if constexpr (std::is_same_v<std::tuple<std::decay_t<Args>...>, std::tuple<const Class*, std::uint32_t>>) {
            return ::new (static_cast<void*>(self)) Class(*std::get<0>(all));  // a copy
        } else {
            return [&]<std::size_t... Index>(std::index_sequence<Index...>) {
                return ::new (static_cast<void*>(self)) Class(std::get<Index>(std::move(all))...);
            }(std::make_index_sequence<kFlag>{});
        }
    }
};

struct PartDestruction {
    const char* name;
    void operator()(const void*) const { OwnPartDestroyed(name); }
};

}  // namespace s3re::msvc6

#define S3RE_CONSTRUCT_PART(Class, name, ...) \
    [[maybe_unused]] static constexpr ::s3re::msvc6::WholeConstruction<Class> name{#name}
#define S3RE_DESTROY_PART(This, name) [[maybe_unused]] static constexpr ::s3re::msvc6::PartDestruction name{#name}

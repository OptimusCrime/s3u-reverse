#pragma once

// A std::string as a member of a class whose members the compiler builds and
// destroys: msvc6::String (the game's layout, plain data) with a constructor
// and a destructor.

#include "game/framework/exception_strings.h"
#include "msvc6/string.h"

#include <cstddef>

namespace s3re::game::framework {

struct StringMember : String {
    StringMember() { MakeEmpty(this); }
    StringMember(std::nullptr_t) = delete;
    explicit StringMember(const String* text) : StringMember() {
        AssignSubstr(text, 0, 0xffffffffu);
    }
    ~StringMember() noexcept(false) { DestroyMember(this); }
    StringMember(const StringMember&) = delete;
    StringMember& operator=(const StringMember&) = delete;
};
static_assert(sizeof(StringMember) == sizeof(String));

}  // namespace s3re::game::framework

#pragma once

// A std::string as a member of a class whose members the compiler builds and
// destroys: msvc6::String (the game's layout, plain data) with a constructor
// and a destructor.

#include "game/framework/exception_strings.h"
#include "msvc6/string.h"

#include <cstdint>

namespace s3re::game::framework {

struct StringMember : String {
    // `allocatorByte`: the empty allocator object, never read; the original's
    // compiler stores whatever stack byte it let the object share.
    explicit StringMember(std::uint8_t allocatorByte) { MakeEmpty(this, allocatorByte); }
    StringMember(const String* text, std::uint8_t allocatorByte) : StringMember(allocatorByte) {
        AssignSubstr(text, 0, 0xffffffffu);
    }
    ~StringMember() noexcept(false) { DestroyMember(this); }
    StringMember(const StringMember&) = delete;
    StringMember& operator=(const StringMember&) = delete;
};
static_assert(sizeof(StringMember) == sizeof(String));

}  // namespace s3re::game::framework

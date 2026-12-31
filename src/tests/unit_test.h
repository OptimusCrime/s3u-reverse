#pragma once

// Our unit tests: small, without the game's files, run after every push (.github/workflows/checks.yml).
//
//   TEST(Random_IsTheOriginals) { CHECK_EQUAL(302, world->Random()); }
//
// `s3re_tests [PART OF A NAME ...]` runs them (all without an argument); exit code 0: all passed. Whether the
// game as a whole behaves as the original is another matter: docs/tools/runtime_checks.md.

#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace s3re::tests {

struct Test {
    const char* name;
    void (*run)();
};
std::vector<Test>& Tests();
void Failed(const char* file, int line, const std::string& what);

struct Registration {
    Registration(const char* name, void (*run)()) { Tests().push_back({name, run}); }
};

template <typename T>
std::string Shown(const T& value) {
    std::ostringstream out;
    if constexpr (std::is_enum_v<T>) {
        out << +static_cast<std::underlying_type_t<T>>(value);
    } else if constexpr (std::is_integral_v<T> && sizeof(T) == 1) {
        out << +value;  // (a number, not a letter)
    } else if constexpr (requires { out << value; }) {
        out << value;
    } else {
        out << "(a value that can't be shown)";
    }
    return out.str();
}

template <typename A, typename B>
void CheckEqual(const A& expected, const B& found, const char* text, const char* file, int line) {
    if (!(expected == found)) {
        Failed(file, line, std::string(text) + ": expected " + Shown(expected) + ", found " + Shown(found));
    }
}

}  // namespace s3re::tests

#define TEST(name)                                                                 \
    static void Test_##name();                                                     \
    static const ::s3re::tests::Registration register_##name(#name, &Test_##name); \
    static void Test_##name()

#define CHECK(condition)                                           \
    do {                                                           \
        if (!(condition)) {                                        \
            ::s3re::tests::Failed(__FILE__, __LINE__, #condition); \
        }                                                          \
    } while (false)

#define CHECK_EQUAL(expected, found) ::s3re::tests::CheckEqual((expected), (found), #found, __FILE__, __LINE__)

#pragma once

// The members of std::basic_string for String and WString (string.h, wstring.h), so that their users can be written for
// the standard's strings before the two classes become them.

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::msvc6 {

template <class Text, class Char>
struct StandardText {
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    std::size_t size() const { return Self().len; }
    bool empty() const { return Self().len == 0; }
    const Char* c_str() const {
        static constexpr Char kEmpty[1] = {};
        return Self().ptr != nullptr ? Self().ptr : kEmpty;
    }
    const Char* data() const { return c_str(); }
    std::basic_string<Char> Standard() const { return {c_str(), size()}; }

    const Char& operator[](std::size_t at) const { return c_str()[at]; }
    Char& operator[](std::size_t at) {
        Self().Split();
        return Self().ptr[at];
    }
    const Char& back() const { return c_str()[size() - 1]; }
    const Char& front() const { return c_str()[0]; }
    Char* begin() {
        Self().Split();
        return Self().ptr;
    }
    Char* end() { return begin() + size(); }
    const Char* begin() const { return c_str(); }
    const Char* end() const { return c_str() + size(); }

    std::size_t find(const Char* what, std::size_t from = 0) const { return Standard().find(what, from); }
    std::size_t find(Char what, std::size_t from = 0) const { return Standard().find(what, from); }
    std::size_t find(const Text& what, std::size_t from = 0) const { return Standard().find(what.Standard(), from); }
    std::size_t rfind(Char what) const { return Standard().rfind(what); }
    int compare(const Text& other) const { return Standard().compare(other.Standard()); }
    Text substr(std::size_t from, std::size_t count = npos) const { return Made(Standard().substr(from, count)); }

    void clear() { Set({}); }
    void pop_back() { Set(Standard().substr(0, size() - 1)); }
    void push_back(Char character) { Set(Standard() + character); }
    Text& append(const Text& more) { return Set(Standard() + more.Standard()); }
    Text& append(const Char* more) { return Set(Standard() + more); }
    Text& append(const Char* more, std::size_t count) { return Set(Standard().append(more, count)); }
    Text& assign(const Char* text, std::size_t count) { return Set({text, count}); }
    Text& assign(std::size_t count, Char character) { return Set(std::basic_string<Char>(count, character)); }
    Text& erase(std::size_t from = 0, std::size_t count = npos) { return Set(Standard().erase(from, count)); }
    Text& insert(std::size_t at, const Text& more) { return Set(Standard().insert(at, more.Standard())); }

    Text& operator+=(const Text& more) { return append(more); }
    Text& operator+=(const Char* more) { return append(more); }
    Text& operator+=(Char character) { return Set(Standard() + character); }

    friend Text operator+(const Text& a, const Text& b) { return Made(a.Standard() + b.Standard()); }
    friend Text operator+(const Text& a, const Char* b) { return Made(a.Standard() + b); }
    friend Text operator+(const Char* a, const Text& b) { return Made(a + b.Standard()); }
    friend Text operator+(const Text& a, Char b) { return Made(a.Standard() + b); }
    friend bool operator==(const Text& a, const Text& b) { return a.Standard() == b.Standard(); }
    friend bool operator==(const Text& a, const Char* b) { return a.Standard() == b; }
    friend auto operator<=>(const Text& a, const Text& b) { return a.Standard() <=> b.Standard(); }

private:
    const Text& Self() const { return static_cast<const Text&>(*this); }
    Text& Self() { return static_cast<Text&>(*this); }
    Text& Set(const std::basic_string<Char>& text) {
        Self().AssignChars(text.data(), static_cast<std::uint32_t>(text.size()));
        return Self();
    }
    static Text Made(const std::basic_string<Char>& text) {
        Text made;
        made.Set(text);
        return made;
    }
};

}  // namespace s3re::msvc6

#pragma once

// The empty std::string the dialog controls build where the source wrote
// string("") (Dirk\dialog.cpp, wip/listview-r10): the string, a temporary
// assigned "" (0x7a7868; assign 0x4021c0), a second temporary assigned from
// the first (0x401d60 with -1), the string assigned from that (npos), both
// temporaries freed (_Tidy(true) 0x402170). All three empty allocator
// objects share one argument's stack slot in the original, so their
// allocator bytes are that argument's low byte. And the string's inlined
// destructor (split, erase(0, npos), _Tidy(true)). Used by CListView::
// CreateCell, CProgressBar and CUpDown.

#include "game/call.h"
#include "game/texts.h"
#include "msvc6/string.h"

#include <cstdint>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

inline msvc6::String EmptyCaptionString(std::uint32_t allocatorFrom) {
    msvc6::String s{};
    s.allocator = static_cast<std::uint8_t>(allocatorFrom);
    msvc6::String_Tidy(&s, nullptr, 0);
    return s;
}

inline void MakeCaption(msvc6::String* caption, std::uint32_t allocatorFrom) {
    constexpr std::uint32_t kWhole = 0xffffffffu;
    *caption = EmptyCaptionString(allocatorFrom);
    msvc6::String empty = EmptyCaptionString(allocatorFrom);
    msvc6::String_AssignChars(&empty, nullptr, texts::kEmpty.c_str(), msvc6::detail::Length(texts::kEmpty.c_str()));
    msvc6::String copy = EmptyCaptionString(allocatorFrom);
    S3RE_CALL(0x00401d60, msvc6::String_AssignSubstr)(&copy, nullptr, &empty, 0, kWhole);
    msvc6::String_AssignSubstr(caption, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&empty, nullptr, 1);
}

inline void DestroyCaption(msvc6::String* caption) {
    msvc6::detail::Erase(caption, 0, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(caption);
}

}  // namespace s3re::game::ui

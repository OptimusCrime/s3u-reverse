#pragma once

// The empty std::string the dialog controls build where the source wrote
// string("") (Dirk\dialog.cpp, wip/listview-r10): the string, a temporary
// assigned "" (0x7a7868; assign 0x4021c0), a second temporary assigned from
// the first (0x401d60 with -1), the string assigned from that (npos), both
// temporaries freed (_Tidy(true) 0x402170). And the string's inlined
// destructor (split, erase(0, npos), _Tidy(true)). Used by CListView::
// CreateCell, CProgressBar and CUpDown.

#include "game/call.h"
#include "game/texts.h"
#include "msvc6/string.h"

#include <cstdint>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game::ui {

inline msvc6::String EmptyCaptionString() {
    msvc6::String s;
    return s;
}

inline void MakeCaption(msvc6::String* caption) {
    ::new (caption) msvc6::String;
    msvc6::String empty = EmptyCaptionString();
    empty = texts::kEmpty.c_str();
    msvc6::String copy = EmptyCaptionString();
    copy = empty;
    *caption = copy;
}

inline void DestroyCaption(msvc6::String* caption) {
    msvc6::detail::Erase(caption, 0, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(caption);
}

}  // namespace s3re::game::ui

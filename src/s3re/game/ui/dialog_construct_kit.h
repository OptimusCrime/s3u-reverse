#pragma once

// Helpers for the reimplemented dialog constructors and handlers of
// Dirk\netdialogs.cpp: the virtual-base element of a control that may be
// null and what the unwinding of a handler does with its strings. The calls
// by address and the access by offset are for the tests' scenes only.

#include "game/call.h"
#include "game/ui/screen_element_layout.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void* __cdecl Crt_OperatorNew(std::uint32_t size);
}  // namespace s3re::msvc6

namespace s3re::game::ui::dialog {

// What an exception does with a local string, by the state the function was
// in (its EH map): ~string 0x401b60 while the string is in use, _Tidy(true)
// 0x401d20 once its destructor's inlined erase has begun.
enum class StringUndo : std::uint8_t { kDestroy, kTidyFree };

inline void Undo(msvc6::String& string, StringUndo how) {
    if (how == StringUndo::kDestroy) {
        string.Destroy();
    } else {
        string.TidyFree();
    }
}

// The element of a control that may be null.
template <typename Control>
inline ui::CScreenElement* ElementOf(const Control* control) {
    return control == nullptr ? nullptr : control->Element();
}

// The game's operator new 0x61efb9 / operator delete 0x61e4ef.
S3RE_CODE_CONSTANT std::uintptr_t kOperatorNew = S3RE_CODE(0x0061efb9, Crt_OperatorNew);
S3RE_CODE_CONSTANT std::uintptr_t kOperatorDelete = S3RE_CODE(0x0061e4ef, Crt_OperatorDelete);

}  // namespace s3re::game::ui::dialog

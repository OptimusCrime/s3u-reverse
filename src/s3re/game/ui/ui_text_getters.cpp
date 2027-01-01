// The text getters of CTextView and CEditControl.

#include "game/strings.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/ui/controls_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {}  // namespace

S3RE_METHOD(0x00420760, ui::CTextView::GetText);
S3RE_METHOD(0x00418bc0, ui::CEditControl::GetTextW);
S3RE_METHOD(0x00418a10, ui::CEditControl::GetText);

// Returns a copy of a multi-line text view's text.
std::string ui::CTextView::GetText() { return text; }

// Returns a copy of an edit field's (16-bit) text.
std::u16string ui::CEditControl::GetTextW() { return text; }

// Returns an edit field's text as an 8-bit string (player names, chat lines, savegame names).
std::string ui::CEditControl::GetText() { return WideToNarrowString(text); }

}  // namespace s3re::game

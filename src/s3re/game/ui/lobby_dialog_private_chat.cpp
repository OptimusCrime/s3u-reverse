// The lobby dialog's private chat slots (Dirk\LobbyDialogs.cpp; r18-part2).
// Thiscall, ret 8. Called by 0x444f50 (twice).
//
//   0x0044aba0 CLobbyDialog::OpenPrivateChat (player, waiting):
//              - a local array of two strings (eh_vector_constructor_iterator
//                0x61ff7f with string() 0x523540, destroyed at the end by
//                eh_vector_destructor_iterator 0x61f18a with ~string
//                0x401b60; EAX is its): [0] = "" and [1] = "Warte auf
//                Antwort" (0x69a588), each assigned from a temporary built
//                by the inlined assign(const char*);
//              - the first free private chat slot (+0x5e70, +0x5e74,
//                +0x5e78; -1 = free) gets `player`; its text view (+0x3500,
//                +0x3958, +0x3db0) CTextView::SetText (0x420890) of
//                strings[waiting & 0xff] (the callers pass 0 or 1); its
//                byte (+0x5e7c..+0x5e7e) = (waiting's low byte == 0);
//              - no free slot: the assertion "No free private chat slot"
//                (LobbyDialogs.cpp line 0x908, ThrowAssertmentFailed
//                0x6119b0).

#include "game/ui/controls_layout.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {
// Our replacements called here.
// framework/win32_errors.cpp
void Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
// logic/draw_data.cpp
msvc6::String* String_ConstructEmpty(msvc6::String* self);
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/crt_heap.cpp
std::uint32_t Crt_OperatorDelete(void* block);
}  // namespace s3re::msvc6

namespace s3re::game {
using namespace ui;

namespace {

namespace pc {
constexpr std::uint32_t kFree = 0xffffffffu;
constexpr std::int32_t kNoFreeSlotLine = 0x908;
constexpr std::int32_t kStringCount = 2;
}  // namespace pc

}  // namespace

// Purpose: Opens a private chat with a player in the first free chat slot of
// the lobby dialog; its text shows "Warte auf Antwort" (waiting for an
// answer) when `waiting` is set, else nothing.
void CLobbyDialog::OpenPrivateChat(std::uint32_t player,
                                                     std::uint32_t waiting) {
    msvc6::String texts[pc::kStringCount];
    texts[0].FromText("");
    texts[1].FromText(texts::kWaitingForAnswer.c_str());
    // 0x44ada7..0x44ae77: the first free slot.
    bool placed = false;
    for (std::int32_t k = 0; k < 3; ++k) {
        if (slot_ids[k] == pc::kFree) {
            slot_ids[k] = player;
            ui::CTextView* const views[] = {&private_view0, &private_view1, &private_view2};
            views[k]->SetText(&texts[static_cast<std::uint8_t>(waiting)]);
            slot_flags[k] = static_cast<std::uint8_t>(waiting) == 0 ? 1 : 0;
            placed = true;
            break;
        }
    }
    if (!placed) {
        Win32_ThrowAssertmentFailed(texts::kNoFreePrivateChat, texts::kLobbyDialogsFile,
                                    pc::kNoFreeSlotLine);
    }
    for (msvc6::String& text : texts) {
        text.Destroy();
    }
}

S3RE_METHOD(0x0044aba0, CLobbyDialog::OpenPrivateChat);

}  // namespace s3re::game

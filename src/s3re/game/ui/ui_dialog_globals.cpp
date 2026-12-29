// The dialog globals' teardown (Dirk\dialog.cpp, wip/dialog-r9; the globals
// in re/ui_classes.md "Dialog globals").
//
// Dialog::Shutdown (0x00416760; a member of the screen's element that does
// not use it): for each index below the
//   length of the font vector g_dialogFontHandles (a Watcom pointer vector,
//   length re-read): DeleteObject (GDI32, through the import 0x65505c) of
//   its element, the index going through the inlined operator[] check
//   (in range: itself; a non-empty vector: clamped; an empty one, which
//   can't happen inside the loop: PtrVector::resize 0x429a00(1) when the
//   capacity is 0, then the vector's slot 1 with 0 and length 1, index 0).
//   Then the inlined clear(): filled = min(filled, 0), operator delete of
//   the block, data = capacity = length = 0. Last DeleteObject of the pen
//   g_dialogPen (not cleared). EAX = DeleteObject's.

#include "game/call.h"
#include "system/drawing.h"
#include "watcom/ptr_vector.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;  // watcom::PtrVector::resize (ours)

using FontVector = watcom::PointerVector<void>;
FontVector* Fonts() { return &g_dialogFontHandles; }

// The inlined operator[] check (see the header).
std::uint32_t CheckedIndex(FontVector* fonts, std::int32_t index) {
    const auto last = static_cast<std::int32_t>(fonts->length - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (fonts->length != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (fonts->capacity == 0) {
        if (fonts->Resize(1) == 0) {
            return 0;
        }
        if (fonts->length > 1) {
            fonts->length = 1;
        }
    }
    fonts->LengthChanged();
    fonts->length = 1;
    return 0;
}

std::uint32_t DeleteGdiObject(void* handle) {
    return static_cast<std::uint32_t>(DropDrawingObject(handle));
}

}  // namespace

// Purpose: Frees the dialog fonts and the pen when the UI shuts down.
std::uint32_t __fastcall Dialog_Shutdown(ui::CScreenElement* /*element*/, void* /*edx*/) {
    FontVector* fonts = Fonts();
    for (std::uint32_t i = 0; i < fonts->length; ++i) {
        const std::uint32_t index = CheckedIndex(fonts, static_cast<std::int32_t>(i));
        DeleteGdiObject((*fonts)[index]);
    }
    const std::int32_t filled = fonts->filled < 0 ? fonts->filled : 0;
    msvc6::GameOperatorDelete(fonts->data);
    fonts->filled = filled;
    fonts->data = 0;
    fonts->capacity = 0;
    fonts->length = 0;
    return DeleteGdiObject(g_dialogPen);
}

using ShutdownFn = decltype(&Dialog_Shutdown);
S3RE_HOOK(0x00416760, Dialog_Shutdown, ShutdownFn, Original_Dialog_Shutdown, Dialog_Shutdown);

}  // namespace s3re::game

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
#include "registration.h"
#include "msvc6/game_heap.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {
// Our replacements called here.
// watcom/ptr_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

std::uint32_t DeleteGdiObject(void* handle) {
    return static_cast<std::uint32_t>(DropDrawingObject(handle));
}

}  // namespace

// Purpose: Frees the dialog fonts and the pen when the UI shuts down.
std::uint32_t Dialog_Shutdown(ui::CScreenElement* /*element*/) {
    for (void* const font : g_dialogFontHandles.get()) {
        DeleteGdiObject(font);
    }
    g_dialogFontHandles->Clear();
    return DeleteGdiObject(g_dialogPen);
}

S3RE_FUNCTION(0x00416760, Dialog_Shutdown);

}  // namespace s3re::game

// The end of the dialogs' drawing resources, which Dialog_Init (ui_dialog_init.cpp) made.

#include "game/ui/ui_dialog_globals.h"
#include "game/call.h"
#include "system/drawing.h"
#include "game/globals.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

void DeleteGdiObject(void* handle) { DropDrawingObject(handle); }

}  // namespace

// Frees the dialog fonts and the pen when the UI shuts down.
void Dialog_Shutdown(ui::CScreenElement* /*element*/) {
    for (void* const font : g_dialogFontHandles) {
        DeleteGdiObject(font);
    }
    g_dialogFontHandles.clear();
    DeleteGdiObject(g_dialogPen);
}

S3RE_FUNCTION(0x00416760, Dialog_Shutdown);

}  // namespace s3re::game

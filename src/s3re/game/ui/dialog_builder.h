#pragma once

// The steps the dialog constructors share, on typed dialogs and controls:
// the most derived constructor's vbtables and element, the dialog base with
// its background image, rectangles in the menus' units of 4 pixels, edit
// controls, and the vtables stored once the members are built.

#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/dialog_vtables.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "msvc6/string.h"

#include <windows.h>

#include <cstdint>

namespace s3re::game {
// framework/framework_small.cpp
std::uint32_t __stdcall Lobby_ScaleBy4_44c450(std::uint32_t* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
// ui/ui_text_control_constructors.cpp
std::uintptr_t __fastcall CEditControl_Construct(std::uintptr_t self, void*, RECT rect, msvc6::String text,
                                                 std::uint32_t mostDerived);
}  // namespace s3re::game

namespace s3re::game::ui::build {

inline std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

// A 32-bit constructor argument that is a pointer.
template <typename T>
inline T* As(std::uintptr_t argument) {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(static_cast<std::uint32_t>(argument)));
}

// What the most derived constructor does first: the vbtables of the dialog
// and of its group part, then the CScreenElement virtual base.
template <typename Dialog>
void StartMostDerived(Dialog* dialog, std::uint32_t vbtable, std::uint32_t groupVbtable) {
    dialog->vbptr = As<const std::int32_t>(vbtable);
    dialog->ui::CScreenGroup::vbptr = As<const std::int32_t>(groupVbtable);
    dialog->Element()->Construct();
}

// The element of a control that may be null.
template <typename Control>
CScreenElement* ElementOf(Control* control) {
    return control == nullptr ? nullptr : control->Element();
}

// A picture of the menus' graphics file.
inline std::uint32_t GuiImage(gfx::CGraphicsData* graphics, std::uint32_t id) {
    std::uint32_t image = 0;
    return *As<const std::uint32_t>(graphics->GuiImagePointer(Address(&image), id));
}

// A rectangle given in units of 4 pixels, built in `local`.
inline const RECT* ScaledRect(RECT* local, std::uint32_t left, std::uint32_t top, std::uint32_t right,
                              std::uint32_t bottom) {
    return As<const RECT>(S3RE_CALL(0x0044c450, Lobby_ScaleBy4_44c450)(reinterpret_cast<std::uint32_t*>(local), left,
                                                                      top, right, bottom));
}

// Places controls in the menus' 200 x 150 grid.
struct Layout {
    RECT local{};

    const RECT* At(std::uint32_t left, std::uint32_t top, std::uint32_t right, std::uint32_t bottom) {
        return ScaledRect(&local, left, top, right, bottom);
    }
};

inline void ConstructEdit(CEditControl* edit, const RECT& rect, const msvc6::String& text) {
    S3RE_CALL(0x00418820, CEditControl_Construct)(reinterpret_cast<std::uintptr_t>(edit), nullptr, rect, text, 1);
}

}  // namespace s3re::game::ui::build

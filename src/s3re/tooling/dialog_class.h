#pragma once

// Which dialog the menus show, for the scripts that click through them
// (menu_script.cpp, lobby_script.cpp, lobby_start.cpp, lan_start.cpp): by
// the class name in the object's RTTI. S3.EXE's vtables, our copies of them
// (the direct build's dialogs that are not real C++ classes yet) and the
// compiler's own all lead to one: ".?AVCMainMenu@priv@Menus@@" there,
// ".?AVCMainMenu@game@s3re@@" here. An object's vtable address would only
// be right for some of them.

#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"

#include <string>
#include <string_view>
#include <typeinfo>

namespace s3re::tooling {

// The name of the class (without its namespaces) of the whole object that
// `element` belongs to; "" for none.
inline std::string ClassNameOf(const game::ui::CScreenElement* element) {
    if (element == nullptr) {
        return {};
    }
    constexpr std::string_view kPrefix = ".?AV";  // a class's decorated name
    const std::string_view decorated = typeid(*element).raw_name();
    return std::string(decorated.substr(kPrefix.size(), decorated.find('@') - kPrefix.size()));
}
inline std::string ClassNameOf(const game::ui::CDialog* screen) {
    return screen == nullptr ? std::string{} : ClassNameOf(screen->Element());
}

// The dialog shown modally over `screen` (its captured child) if it is a
// Dialog, whose class is called `name`; else null.
template <typename Dialog>
Dialog* ModalDialog(const game::ui::CDialog* screen, std::string_view name) {
    game::ui::CScreenElement* const element = screen != nullptr ? screen->captured : nullptr;
    return ClassNameOf(element) == name
               ? game::ui::ObjectFromElement(reinterpret_cast<game::ui::ElementThis<Dialog>*>(element))
               : nullptr;
}

}  // namespace s3re::tooling

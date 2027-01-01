#pragma once

// The root class of most of the game's classes, in its own header so that the simulation's headers can derive from it
// without the thread classes.

#include "msvc6/virtual_class.h"

#include <cstdint>

namespace s3re::game::framework {

// Win32::CObject (Win32\Classes.cpp).
struct CObject {
    CObject();                      // 0x610320
    CObject(const CObject& other);  // 0x610800
    CObject& operator=(const CObject&) = delete;
    virtual ~CObject() noexcept(false);  // 0x610330
};

}  // namespace s3re::game::framework

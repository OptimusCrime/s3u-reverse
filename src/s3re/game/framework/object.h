#pragma once

// Win32::CObject (Win32\Classes.cpp), the root class of most of the
// game's classes (re/classes.json: every RTTI base list that ends in
// Win32::CObject). In its own header so that the simulation's headers
// (game/layout.h: CGameData) can derive from it without the thread
// classes. Packed and checked.

#include <cstdint>

namespace s3re::game::framework {

#pragma pack(push, 1)

// Win32::CObject: the root class (vtable only).
struct CObject {
    std::uint32_t vtable;  // +0x00

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CObject* Construct();
    void* CopyConstruct(const void* other);
    s3re::game::framework::CObject* DeletingDestroy(std::uint32_t flags);
    void Destroy();
    // </generated methods>
};
static_assert(sizeof(CObject) == 4);

#pragma pack(pop)

}  // namespace s3re::game::framework

#include "game/framework/object_methods.h"

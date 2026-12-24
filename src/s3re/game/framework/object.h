#pragma once

// Win32::CObject (Win32\Classes.cpp), the root class of most of the
// game's classes (re/classes.json: every RTTI base list that ends in
// Win32::CObject). In its own header so that the simulation's headers
// (game/layout.h: CGameData) can derive from it without the thread
// classes. Packed and checked.

#include "msvc6/virtual_class.h"

#include <cstdint>

namespace s3re::game::framework {

#pragma pack(push, 1)

// Win32::CObject: the root class (vtable only), a real C++ virtual class
// (docs/virtual_classes_plan.md). The classes below it are converted one by
// one: until then they are created in raw memory through their hooked
// constructors, which store the vtable word themselves
// (msvc6::StoreVtableWord), and are held by value only as
// msvc6::ObjectBytes<X>. No copy assignment: C++ would leave the vtable word
// out where a struct copy took it along.
struct CObject {
    S3RE_GAME_HEAP_OPERATORS
    CObject();                              // 0x610320
    CObject(const CObject& other);          // 0x610800
    CObject& operator=(const CObject&) = delete;
    virtual ~CObject() noexcept(false);     // 0x610330; slot 0: 0x60bfc0

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CObject* Construct();
    void* CopyConstruct(const void* other);
    s3re::game::framework::CObject* DeletingDestroy(std::uint32_t flags);
    void Destroy();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CObject) == 4);

#pragma pack(pop)

}  // namespace s3re::game::framework

#include "game/framework/object_methods.h"

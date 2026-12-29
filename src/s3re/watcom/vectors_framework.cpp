// Constructors and destructors of the framework's vectors: fonts, DirectDraw
// devices and display modes, the views of a file mapping. What they do:
// watcom/vector_lifetime.h.
//
// Destructors of vectors with trivially destructible elements (their
// WCBareVectorBase<T>, and the class where another one is known):
//   0x00427de0 kWCBareVectorBase_HFONT                  WCValOrderedVector<HFONT>
//   0x005b7c10 kWCBareVectorBase_CDisplayMode               (wip/watcom-r6)
//   0x0061aab0 kWCBareVectorBase_voidp                      (wip/watcom-r6)
// Destructors, each element's string members destroyed inline (~string:
// erase(0, npos), then the buffer released, as 0x401b60 does) in the order
// given; element size, strings, class:
//   0x005b7ac0 0x30  strings at +0x20, +0x10   WCValOrderedVector<DirectX::CDirectDrawDevice>
// (capacity, grow) constructors; element size, T, class:
//   0x00427d60 4  HFONT                 WCValOrderedVector_HFONT
//   0x005b7ec0 48  CDirectDrawDevice     WCVectorBase_CDirectDrawDevice (wip/cursor-r7; CGameDrawer +0x40)
//   0x005b7f40 108  CDisplayMode          WCVectorBase_CDisplayMode (wip/cursor-r7; CGameDrawer +0x5c)

#include "game/framework/directdraw_device_layout.h"
#include "game/graphics/direct_draw.h"
#include "registration.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>

namespace s3re::watcom {

using game::ddraw::SurfaceDesc;
using game::framework::DirectDrawDevice;


}  // namespace s3re::watcom

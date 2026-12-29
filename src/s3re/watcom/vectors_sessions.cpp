// Constructors and destructors of the network menus' and sessions' vectors:
// running sessions, connection shortcuts, player indices, pointers, 16-bit
// numbers. What they do: watcom/vector_lifetime.h.
//
// Destructors of vectors with trivially destructible elements (their
// WCBareVectorBase<T>, and the class where another one is known):
//   0x00462870 kWCBareVectorBase_ushort                 WCValOrderedVector<unsigned short>
//   0x00462b00 kWCBareVectorBase_voidp                  WCPtrSortedVector<DirectX::CPlayer>
//   0x00462eb0 kWCBareVectorBase_voidp                  WCBareVectorBase<void*>
//   0x00462f10 kWCBareVectorBase_voidp                  WCBareVectorBase<void*>
//   0x004a1140 kWCBareVectorBase_ushort                 WCBareVectorBase<unsigned short>
//   0x005bdf70 kWCBareVectorBase_voidp                      (libs-r7)
//   0x005bdbd0 kWCBareVectorBase_NetPlayerIndex             (~T is the empty hook: left out)
// Destructors, each element through its scalar deleting destructor (vtable
// slot 0) with flags 0; element size, T, class:
//   0x004627b0 0x40  DirectX::CConnectionShortcut   WCValOrderedVector<DirectX::CConnectionShortcut>
//   0x00468420 0x40  DirectX::CConnectionShortcut   WCBareVectorBase<DirectX::CConnectionShortcut>
//   0x00472b10 0x40  DirectX::CConnectionShortcut   WCBareVectorBase<DirectX::CConnectionShortcut>
// Destructors, each element's string members destroyed inline (~string:
// erase(0, npos), then the buffer released, as 0x401b60 does) in the order
// given; element size, strings, class:
//   0x004629a0 0x60  strings at +0x50          WCValSortedVector<DirectX::CRunningSession>
//   0x00463730 0x60  strings at +0x50          WCBareVectorBase<DirectX::CRunningSession>
//   0x005bde60 0x60  strings at +0x50          WCBareVectorBase<DirectX::CRunningSession>
//   0x004633d0 0x60  strings at +0x50          WCBareVectorBase<DirectX::CRunningSession>
// (capacity, grow) constructors; element size, T, class:
//   0x00462c70 4  voidp                 WCSortedVectorBase_voidp
//   0x00472820 64  CConnectionShortcut   WCVectorBase_CConnectionShortcut
//   0x00462cf0 96  CRunningSession       WCVectorBase_CRunningSession
//   0x00468330 4  voidp                 WCVectorBase_voidp
// (capacity) constructors, the bare part only; element size, T:
//   0x004683b0 64  CConnectionShortcut
//   0x00499690 96  CRunningSession (libs-r7)

#include "game/framework/netsession_layout.h"
#include "game/framework/running_session.h"
#include "registration.h"
#include "watcom/bare_vector.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>

namespace s3re::watcom {

using game::framework::CConnectionShortcut;
using game::framework::CPlayer;
using game::framework::CRunningSession;
using game::framework::SessionPlayerIndex;


}  // namespace s3re::watcom

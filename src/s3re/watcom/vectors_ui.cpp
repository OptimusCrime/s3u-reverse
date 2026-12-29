// Constructors and destructors of the user interface's vectors: list views'
// columns and lines, a group's elements, the map dialogs' chunk descriptions
// and numbers. What they do: watcom/vector_lifetime.h.
//
// Destructors of vectors with trivially destructible elements (their
// WCBareVectorBase<T>, and the class where another one is known):
//   0x00427e40 kWCBareVectorBase_CScreenElementP        WCValOrderedVector<CScreenElement*>
//   0x004990c0 kWCBareVectorBase_GameChunkDescription   WCValOrderedVector<GameChunkDescription>
//   0x004992f0 kWCBareVectorBase_long                   WCValOrderedVector<long>
//   0x0049b7f0 kWCBareVectorBase_GameChunkDescription       (wip/watcom-r6)
// Destructors, each element by a direct call of its destructor (~CColumn
// 0x4275e0, ~CLine 0x4277d0); element size, T, class:
//   0x00427fe0 0x20  CListView::CColumn (~CColumn 0x4275e0)  WCValOrderedVector<CListView::CColumn>
//   0x004290f0 0x20  CListView::CColumn                      WCBareVectorBase<CListView::CColumn>
//   0x00428070 0x14  CListView::CLine (~CLine 0x4277d0)      WCValOrderedVector<CListView::CLine>
//   0x00429480 0x14  CListView::CLine                        WCBareVectorBase<CListView::CLine>
// (capacity, grow) constructors; element size, T, class:
//   0x00499580 4  long                  WCOrderedVectorBase_long
// (capacity) constructors, the bare part only; element size, T:
//   0x00428e70 4  CScreenElement*
//   0x00429080 32  CListView::CColumn
//   0x00429410 20  CListView::CLine

#include "game/fileformats/savegame_chunks.h"
#include "game/ui/ui_control_fields.h"
#include "game/vtables.h"
#include "registration.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>

namespace s3re::watcom {

}  // namespace s3re::watcom

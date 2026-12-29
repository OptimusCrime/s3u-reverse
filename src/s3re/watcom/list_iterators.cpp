// Constructors of Watcom intrusive list bases and skip-list iterators
// (template instantiations; only the vtable differs). thiscall, EAX = this.
//
// Intrusive list bases, (): +4 = +8 = +0xc = 0, vtable.
//   0x0041b080 WCIsvListBase                                    0x655fa4
//   0x00428bd0 WCIsvSListBase<WCNIsvSLink<CScreenElement*>>     0x655bc4
//   0x00428bf0 WCIsvSListBase<WCNIsvSLink<bool>>                0x655be0
//   0x005de110 WCIsvSListBase<WCNIsvSLink<LobbyClient::CStatusMessage>> 0x65d2c4
//   0x0053ea60 WCIsvSListBase<WCNIsvSLink<Win32::CWin32Waitable*>>  0x657424 (a static
//              initializer follows it inside Ghidra's function)
// Singly linked lists with link allocators, (allocate, deallocate) ret 8:
// +4 = +8 = +0xc = 0, +0x10 = allocate, +0x14 = deallocate, vtable.
//   0x004639e0 WCPtrListBase<Win32::CWin32Waitable, WCValSList<..*>>  0x657454
//   0x005b7d40 WCValSList<DirectX::CSurface*>                         0x65cb68
//   0x005b7e00 WCValSList<DirectX::CPalette*>                         0x65cb78
// Skip-list iterator bases, (dictionary) ret 4: +4 = 0, +8 = the
// dictionary, +0xc = +0x10 = 0, vtable.
//   0x004726e0 WCSkipListIterBase<WCSkipListDictKeyVal<unsigned long, WCPtrSortedVector<CExecuteType>>> 0x65778c
//   0x00472780 WCSkipListIterBase<WCSkipListDictKeyVal<unsigned long, CNetSession::CSyncInfo>>         0x657794
//   0x00499600 WCSkipListIterBase<WCSkipListDictKeyVal<int, String>>                                   0x65854c
//   0x005c34f0 WCSkipListIterBase<WCSkipListDictKeyVal<int, DirectX::CSoundEffectBuffer>>             0x65cf94
//   0x005ffc60 WCSkipListIterBase<WCSkipListDictKeyVal<unsigned int, DirectX::CSoundEffect*>>          0x65d478
//   0x00609fd0 WCSkipListIterBase<WCSkipListDictKeyVal<unsigned int, Lobby::CLMMessageBlock>>          0x65d61c
// List iterators, (list) ret 4: the same, but +0x10 = 1 (the state "before
// the first"; WCListIterBase 0x5b72b0 in directx_drawer.cpp is the third copy).
//   0x00463be0 WCPtrSListIter<Win32::CWin32Waitable>                                                  0x657464
//   0x005b7d10 WCValListIterBase<DirectX::CGameThread*, WCPtrSList<DirectX::CGameThread>, ..>       0x65cb60
// Destructors that only store their base's vtable (EAX is left as the
// caller had it; the library declares them void):
//   0x00499620 WCIterExcept::~WCIterExcept   WCIterExcept 0x656a38
//   0x00423a10 WCSkipNonTempBase::~          WCExcept 0x655438
// WCSkipListIterBase::operator++ (0x00499df0; shared by the instantiations,
// 10 callers): () -> bool. Without a dictionary, or past the end (+0x10):
// past the end = 1, the library's empty error hook 0x59f200, false. A fresh
// iterator (current 0) starts at the dictionary's header node (+0x70);
// current = current->next (+0); none: past the end = 1, false; else true.

#include "game/framework/framework_layout.h"
#include "game/net/net_session_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "watcom/skip_list.h"
#include "watcom/value_slist.h"
#include "watcom/value_slist_iter.h"
#include "watcom/dictionary_lifetime.h"
#include "watcom/except.h"

#include <bit>
#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

namespace s3re::watcom {

namespace {

}  // namespace

using IsvListConstructFn = IsvListBase* (*)(IsvListBase* self, void* edx);

using SListConstructFn = IsvSList* (*)(IsvSList* self, void* edx, IsvSList::Allocator allocate,
                                       IsvSList::Deallocator deallocate);

template <typename Base>
using BaseDestructorFn = void (*)(Base* self, void* edx);

// Purpose: Destructors of the iterators' and the skip lists' library base
// classes (they only restore the base's vtable).
void WCIterExcept_Destroy(::s3re::watcom::WCIterExcept* self, void*) {
}
void WCSkipNonTempBase_Destroy(::s3re::watcom::WCExcept* self, void*) {
}

// Purpose: Advances an iterator over a skip-list dictionary (the menus'
// string tables, the network's request tables); false at the end.
std::uint32_t SkipListIter_Increment(SkipListIterBase* self, void*) {
    if (self->dictionary == nullptr || self->at_end != 0) {
        self->at_end = 1;  // (then the library's empty error hook 0x59f200)
        return 0;
    }
    if (self->current == nullptr) {
        self->current = self->dictionary->header;
    }
    self->current = self->current->next[0];
    if (self->current == nullptr) {
        self->at_end = 1;
        return 0;
    }
    return 1;
}

using SkipListIterIncrementFn = decltype(&SkipListIter_Increment);
S3RE_HOOK(0x00499df0, SkipListIter_Increment, SkipListIterIncrementFn, Original_SkipListIter_Increment,
          SkipListIter_Increment);
S3RE_HOOK(0x00499620, WCIterExcept_Destroy, decltype(&WCIterExcept_Destroy), Original_WCIterExcept_Destroy, WCIterExcept_Destroy);
S3RE_HOOK(0x00423a10, WCSkipNonTempBase_Destroy, decltype(&WCSkipNonTempBase_Destroy), Original_WCSkipNonTempBase_Destroy,
          WCSkipNonTempBase_Destroy);

}  // namespace s3re::watcom

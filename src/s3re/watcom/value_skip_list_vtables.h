#pragma once

// The original's vtable of every instance of the skip-list templates
// (watcom/value_skip_list.h, which includes this file): one specialization of
// StoreOriginalVtable (watcom/except.h) each. An instance whose vtable
// S3.EXE doesn't have (the original's compiler dropped the store: a
// derived class's or a base's follows at once) stores nothing.

#include "common/word_size.h"
#include "game/vtables.h"
#include "msvc6/virtual_class.h"
#include "watcom/value_skip_list.h"

#if !S3RE_64BIT()  // (nothing to store there: watcom/except.h)
namespace s3re::watcom {

// HWND__*, game::framework::CCDAudio*
template <>
inline void StoreOriginalVtable(WCSkipListBase<SystemWindow*, game::framework::CCDAudio*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_HWNDCDAudio);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<SystemWindow*, game::framework::CCDAudio*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_HWNDCDAudio);
}

// int, HFONT__*
template <>
inline void StoreOriginalVtable(WCSkipListBase<int, SystemFont*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_IntHFONT);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<int, SystemFont*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_IntHFONT);
}
template <>
inline void StoreOriginalVtable(WCSkipListIterBase<int, SystemFont*>*) {}
template <>
inline void StoreOriginalVtable(WCValSkipListDictIter<int, SystemFont*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDictIter_IntHFONT);
}

// int, HICON__*
template <>
inline void StoreOriginalVtable(WCSkipListBase<int, SystemIcon*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_IntHICON);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<int, SystemIcon*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_IntHICON);
}

// int, game::framework::CSoundEffectBuffer
template <>
inline void StoreOriginalVtable(WCSkipListBase<int, game::framework::CSoundEffectBuffer>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_IntSoundEffectBuffer);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<int, game::framework::CSoundEffectBuffer>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_IntSoundEffectBuffer);
}
template <>
inline void StoreOriginalVtable(WCSkipListIterBase<int, game::framework::CSoundEffectBuffer>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListIterBase_IntSoundEffectBuffer);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDictIter<int, game::framework::CSoundEffectBuffer>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDictIter_IntSoundEffectBuffer);
}

// int, game::ui::CScreenElement*
template <>
inline void StoreOriginalVtable(WCSkipListBase<int, game::ui::CScreenElement*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_IntScreenElement);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<int, game::ui::CScreenElement*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_IntScreenElement);
}
template <>
inline void StoreOriginalVtable(WCSkipListIterBase<int, game::ui::CScreenElement*>*) {}
template <>
inline void StoreOriginalVtable(WCValSkipListDictIter<int, game::ui::CScreenElement*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDictIter_IntScreenElement);
}

// int, msvc6::String
template <>
inline void StoreOriginalVtable(WCSkipListBase<int, msvc6::String>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_IntString);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<int, msvc6::String>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_IntString);
}
template <>
inline void StoreOriginalVtable(WCSkipListIterBase<int, msvc6::String>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListIterBase_IntString);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDictIter<int, msvc6::String>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDictIter_IntString);
}

// unsigned long, WCPtrSortedVector<game::net::CExecuteType>
template <>
inline void StoreOriginalVtable(WCSkipListBase<UnsignedLong, WCPtrSortedVector<game::net::CExecuteType>>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_ULongExecuteTypes);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<UnsignedLong, WCPtrSortedVector<game::net::CExecuteType>>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_ULongExecuteTypes);
}
template <>
inline void StoreOriginalVtable(WCSkipListIterBase<UnsignedLong, WCPtrSortedVector<game::net::CExecuteType>>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListIterBase_ULongExecuteTypes);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDictIter<UnsignedLong, WCPtrSortedVector<game::net::CExecuteType>>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDictIter_ULongExecuteTypes);
}

// unsigned long, game::net::SyncInfo
template <>
inline void StoreOriginalVtable(WCSkipListBase<UnsignedLong, game::net::SyncInfo>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_ULongSyncInfo);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<UnsignedLong, game::net::SyncInfo>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_ULongSyncInfo);
}
template <>
inline void StoreOriginalVtable(WCSkipListIterBase<UnsignedLong, game::net::SyncInfo>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListIterBase_ULongSyncInfo);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDictIter<UnsignedLong, game::net::SyncInfo>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDictIter_ULongSyncInfo);
}

// unsigned, WCValOrderedVector<msvc6::String>
template <>
inline void StoreOriginalVtable(WCSkipListBase<unsigned, WCValOrderedVector<msvc6::String>>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_UIntStringVector);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<unsigned, WCValOrderedVector<msvc6::String>>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_UIntStringVector);
}

// unsigned, game::framework::CLMMessageBlock
template <>
inline void StoreOriginalVtable(WCSkipListBase<unsigned, game::framework::CLMMessageBlock>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_UIntMessageBlock);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<unsigned, game::framework::CLMMessageBlock>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_UIntMessageBlock);
}
template <>
inline void StoreOriginalVtable(WCSkipListIterBase<unsigned, game::framework::CLMMessageBlock>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListIterBase_UIntMessageBlock);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDictIter<unsigned, game::framework::CLMMessageBlock>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDictIter_UIntMessageBlock);
}

// unsigned, game::framework::CSoundEffect*
template <>
inline void StoreOriginalVtable(WCSkipListBase<unsigned, game::framework::CSoundEffect*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_UIntSoundEffect);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<unsigned, game::framework::CSoundEffect*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_UIntSoundEffect);
}
template <>
inline void StoreOriginalVtable(WCSkipListIterBase<unsigned, game::framework::CSoundEffect*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListIterBase_UIntSoundEffect);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDictIter<unsigned, game::framework::CSoundEffect*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDictIter_UIntSoundEffect);
}

// unsigned, int
template <>
inline void StoreOriginalVtable(WCSkipListBase<unsigned, int>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_UIntInt);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<unsigned, int>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_UIntInt);
}

// unsigned, msvc6::String
template <>
inline void StoreOriginalVtable(WCSkipListBase<unsigned, msvc6::String>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_UIntString);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<unsigned, msvc6::String>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_UIntString);
}

// unsigned, unsigned
template <>
inline void StoreOriginalVtable(WCSkipListBase<unsigned, unsigned>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_UIntUInt);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<unsigned, unsigned>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_UIntUInt);
}

// unsigned, void*
template <>
inline void StoreOriginalVtable(WCSkipListBase<unsigned, void*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_UIntVoidp);
}
template <>
inline void StoreOriginalVtable(WCValSkipListDict<unsigned, void*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_UIntVoidp);
}
template <>
inline void StoreOriginalVtable(WCSkipListIterBase<unsigned, void*>*) {}
template <>
inline void StoreOriginalVtable(WCValSkipListDictIter<unsigned, void*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDictIter_UIntVoidp);
}

}  // namespace s3re::watcom
#endif

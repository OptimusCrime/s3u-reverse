#pragma once

// The original's vtable of every instance of the list templates
// (watcom/value_slist.h, which includes this file): one specialization of
// StoreOriginalVtable (watcom/except.h) each. An instance whose vtable
// S3.EXE doesn't have (the original's compiler dropped the store: a
// derived class's or a base's follows at once) stores nothing.

#include "game/vtables.h"
#include "msvc6/virtual_class.h"
#include "watcom/value_slist.h"

namespace s3re::game::ui {
struct CScreenElement;
struct Message;  // MsgConsole
}  // namespace s3re::game::ui
namespace s3re::game::lobby {
struct StatusMessage;
}
namespace s3re::game::framework {
struct CGameThread;
struct CPalette;
struct CSurface;
struct CWin32Waitable;
}  // namespace s3re::game::framework

namespace s3re::watcom {

// bool
template <>
inline void StoreOriginalVtable(WCIsvSListBase<bool>* self) {
}
template <>
inline void StoreOriginalVtable(WCValListBase<bool>* self) {
}
template <>
inline void StoreOriginalVtable(WCValSList<bool>*) {}
template <>
inline void StoreOriginalVtable(WCStack<bool>* self) {
}

// game::ui::CScreenElement*
template <>
inline void StoreOriginalVtable(WCIsvSListBase<game::ui::CScreenElement*>* self) {
}
template <>
inline void StoreOriginalVtable(WCValListBase<game::ui::CScreenElement*>* self) {
}
template <>
inline void StoreOriginalVtable(WCValSList<game::ui::CScreenElement*>*) {}
template <>
inline void StoreOriginalVtable(WCStack<game::ui::CScreenElement*>* self) {
}

// game::ui::Message
template <>
inline void StoreOriginalVtable(WCIsvSListBase<game::ui::Message>* self) {
}
template <>
inline void StoreOriginalVtable(WCValListBase<game::ui::Message>* self) {
}
template <>
inline void StoreOriginalVtable(WCValSList<game::ui::Message>*) {}
template <>
inline void StoreOriginalVtable(WCQueue<game::ui::Message>* self) {
}

// game::lobby::StatusMessage
template <>
inline void StoreOriginalVtable(WCIsvSListBase<game::lobby::StatusMessage>* self) {
}
template <>
inline void StoreOriginalVtable(WCValListBase<game::lobby::StatusMessage>* self) {
}
template <>
inline void StoreOriginalVtable(WCValSList<game::lobby::StatusMessage>* self) {
}
template <>
inline void StoreOriginalVtable(WCQueue<game::lobby::StatusMessage>* self) {
}

// game::framework::CWin32Waitable*
template <>
inline void StoreOriginalVtable(WCIsvSListBase<game::framework::CWin32Waitable*>* self) {
}
template <>
inline void StoreOriginalVtable(WCValListBase<game::framework::CWin32Waitable*>* self) {
}
template <>
inline void StoreOriginalVtable(WCValSList<game::framework::CWin32Waitable*>* self) {
}
template <>
inline void StoreOriginalVtable(WCPtrListBase<game::framework::CWin32Waitable>* self) {
}
template <>
inline void StoreOriginalVtable(WCPtrSList<game::framework::CWin32Waitable>* self) {
}

// game::framework::CGameThread*
template <>
inline void StoreOriginalVtable(WCIsvSListBase<game::framework::CGameThread*>* self) {
}
template <>
inline void StoreOriginalVtable(WCValListBase<game::framework::CGameThread*>* self) {
}
template <>
inline void StoreOriginalVtable(WCValSList<game::framework::CGameThread*>*) {}
template <>
inline void StoreOriginalVtable(WCPtrListBase<game::framework::CGameThread>*) {}
template <>
inline void StoreOriginalVtable(WCPtrSList<game::framework::CGameThread>* self) {
}

// game::framework::CSurface*
template <>
inline void StoreOriginalVtable(WCIsvSListBase<game::framework::CSurface*>* self) {
}
template <>
inline void StoreOriginalVtable(WCValListBase<game::framework::CSurface*>* self) {
}
template <>
inline void StoreOriginalVtable(WCValSList<game::framework::CSurface*>* self) {
}
template <>
inline void StoreOriginalVtable(WCPtrListBase<game::framework::CSurface>*) {}
template <>
inline void StoreOriginalVtable(WCPtrSList<game::framework::CSurface>* self) {
}

// game::framework::CPalette*
template <>
inline void StoreOriginalVtable(WCIsvSListBase<game::framework::CPalette*>* self) {
}
template <>
inline void StoreOriginalVtable(WCValListBase<game::framework::CPalette*>* self) {
}
template <>
inline void StoreOriginalVtable(WCValSList<game::framework::CPalette*>* self) {
}
template <>
inline void StoreOriginalVtable(WCPtrListBase<game::framework::CPalette>*) {}
template <>
inline void StoreOriginalVtable(WCPtrSList<game::framework::CPalette>* self) {
}

// Threads are the same when their ids are (defined in
// game/framework/thread_layout.h).
template <>
bool ListedObject<game::framework::CGameThread>::Same(game::framework::CGameThread* a,
                                                      game::framework::CGameThread* b);

static_assert(sizeof(void*) != 4 || (sizeof(WCPtrSList<game::framework::CWin32Waitable>) == 0x18 && sizeof(WCStack<bool>) == 0x18));

}  // namespace s3re::watcom

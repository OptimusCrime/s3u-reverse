// Destructors of the Watcom singly linked lists (WCPtrSList<T>,
// WCValSList<T>, the WCStack / WCQueue built on them) and of their
// intrusive list bases (template instantiations; only the vtables differ).
// thiscall, no arguments. Every one ends in ~WCIsvListBase (0x60b5a0, ours)
// and returns what it leaves in EAX. The destructors themselves are the
// classes' (watcom/value_slist.h).
//
// WCValListBase<T, WCIsvSListBase<WCNIsvSLink<T>>, ...>::~ (inlined into
// the list, stack and queue destructors): vtable = the value-list base's;
// if the list is not empty (+8, its last link): the library's empty error
// hook 0x59f200, clearAndDestroy (0x60b560, ours); vtable = the
// WCIsvSListBase's; ~WCIsvListBase.
//   address    class                                        value-list base  isv base
//   0x00427ea0 WCStack<CScreenElement*, WCValSList<..>>      0x655bd0         0x655bc4
//   0x00427f10 WCStack<bool, WCValSList<bool>>               0x655bec         0x655be0
//   0x00428290 WCQueue<MsgConsole, WCValSList<MsgConsole>>   0x656a4c         0x656a40
//   0x004628f0 WCPtrSList<Win32::CWin32Waitable>             0x657430         0x657424
//   0x00462bc0 WCValSList<Win32::CWin32Waitable*>            0x657430         0x657424
//   0x00462f80 WCValListBase<Win32::CWin32Waitable*, ..>     0x657430         0x657424
//   0x005b7950 WCPtrSList<DirectX::CGameThread>              0x65c928         0x65c91c
//   0x005b79c0 WCPtrSList<DirectX::CSurface>                 0x65caf8         0x65cb54
//   0x005b7a30 WCPtrSList<DirectX::CPalette>                 0x65cb14         0x65cb08
//   0x005b7d90 WCValSList<DirectX::CSurface*>                0x65caf8         0x65cb54
//   0x005b7e50 WCValSList<DirectX::CPalette*>                0x65cb14         0x65cb08
//   0x005ddaf0 WCQueue<LobbyClient::CStatusMessage, ..>      0x65d2d0         0x65d2c4
//   0x005ddd70 WCValSList<LobbyClient::CStatusMessage>       0x65d2d0         0x65d2c4
//   0x005dfe80 WCValListBase<LobbyClient::CStatusMessage, ..> 0x65d2d0        0x65d2c4
// WCIsvSListBase<WCNIsvSLink<T>>::~: vtable = V; ~WCIsvListBase (a tail
// jump).
//   0x00428fd0 <CScreenElement*> 0x655bc4    0x00428fe0 <bool> 0x655be0
//   0x00428ff0 <MsgConsole> 0x656a40         0x00462f70 <Win32::CWin32Waitable*> 0x657424
//   0x005b7fd0 <DirectX::CGameThread*> 0x65c91c  0x005b7fe0 <DirectX::CSurface*> 0x65cb54
//   0x005b8030 <DirectX::CPalette*> 0x65cb08     0x005dfe30 <LobbyClient::CStatusMessage> 0x65d2c4
// (0x00462f70 and 0x005dfe30 were named as constructors; they are these
// destructors.)

#include "game/call.h"
#include "game/framework/thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/ui_message.h"
#include "game/vtables.h"
#include "hooks.h"
#include "watcom/value_slist.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h; framework/framework_small.cpp).
void __fastcall WCIsvListBase_Destroy(s3re::watcom::IsvSList* self, void* edx);
}  // namespace s3re::game

namespace s3re::watcom {

// Our replacement called here (S3RE_CALL, game/call.h; isv_slist.cpp).
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void* edx);

namespace vt = game::vtables;

namespace framework = game::framework;
namespace lobby = game::lobby;
namespace ui = game::ui;

namespace {

constexpr std::uintptr_t kClearAndDestroy = 0x0060b560;   // WCIsvSListBase::clearAndDestroy (ours)
constexpr std::uintptr_t kIsvListBaseDestroy = 0x0060b5a0;  // WCIsvListBase::~WCIsvListBase (ours)

using ThisFn = std::uint32_t(__fastcall*)(IsvSList* self, void* edx);

// The destructor of List on an object in place. EAX: what ~WCIsvListBase
// leaves, the last link, null by then (no caller uses it).
template <typename List>
std::uint32_t DestroyValueList(IsvSList* self) {
    DestroyInPlace(static_cast<List*>(self));
    return 0;
}

// The same for the intrusive bases, which don't destroy the links: EAX is
// the last link they still have.
template <typename T>
SLink* DestroyIsvSList(IsvSList* self) {
    SLink* const last = self->last;
    DestroyInPlace(static_cast<WCIsvSListBase<T>*>(self));
    return last;
}

}  // namespace

// Purpose: Destructors of the screens' element stacks and message queues,
// the network thread's waitable lists, the draw thread's surface, palette
// and thread lists and the lobby's status-message queues: destroy every
// link, then the list base.
std::uint32_t __fastcall SListDestructor_427ea0(IsvSList* self, void*) {
    return DestroyValueList<WCStack<ui::CScreenElement*>>(self);
}
std::uint32_t __fastcall SListDestructor_427f10(IsvSList* self, void*) {
    return DestroyValueList<WCStack<bool>>(self);
}
std::uint32_t __fastcall SListDestructor_428290(IsvSList* self, void*) {
    return DestroyValueList<WCQueue<ui::Message>>(self);
}
std::uint32_t __fastcall SListDestructor_4628f0(IsvSList* self, void*) {
    return DestroyValueList<WCPtrSList<framework::CWin32Waitable>>(self);
}
std::uint32_t __fastcall SListDestructor_462bc0(IsvSList* self, void*) {
    return DestroyValueList<WCValSList<framework::CWin32Waitable*>>(self);
}
std::uint32_t __fastcall SListDestructor_462f80(IsvSList* self, void*) {
    return DestroyValueList<WCValListBase<framework::CWin32Waitable*>>(self);
}
std::uint32_t __fastcall SListDestructor_5b7950(IsvSList* self, void*) {
    return DestroyValueList<WCPtrSList<framework::CGameThread>>(self);
}
std::uint32_t __fastcall SListDestructor_5b79c0(IsvSList* self, void*) {
    return DestroyValueList<WCPtrSList<framework::CSurface>>(self);
}
std::uint32_t __fastcall SListDestructor_5b7a30(IsvSList* self, void*) {
    return DestroyValueList<WCPtrSList<framework::CPalette>>(self);
}
std::uint32_t __fastcall SListDestructor_5b7d90(IsvSList* self, void*) {
    return DestroyValueList<WCValSList<framework::CSurface*>>(self);
}
std::uint32_t __fastcall SListDestructor_5b7e50(IsvSList* self, void*) {
    return DestroyValueList<WCValSList<framework::CPalette*>>(self);
}
std::uint32_t __fastcall SListDestructor_5ddaf0(IsvSList* self, void*) {
    return DestroyValueList<WCQueue<lobby::StatusMessage>>(self);
}
std::uint32_t __fastcall SListDestructor_5ddd70(IsvSList* self, void*) {
    return DestroyValueList<WCValSList<lobby::StatusMessage>>(self);
}
std::uint32_t __fastcall SListDestructor_5dfe80(IsvSList* self, void*) {
    return DestroyValueList<WCValListBase<lobby::StatusMessage>>(self);
}

// Purpose: Destructors of the intrusive list bases of those lists.
SLink* __fastcall IsvSListDestructor_428fd0(IsvSList* self, void*) {
    return DestroyIsvSList<ui::CScreenElement*>(self);
}
SLink* __fastcall IsvSListDestructor_428fe0(IsvSList* self, void*) {
    return DestroyIsvSList<bool>(self);
}
SLink* __fastcall IsvSListDestructor_428ff0(IsvSList* self, void*) {
    return DestroyIsvSList<ui::Message>(self);
}
SLink* __fastcall IsvSListDestructor_462f70(IsvSList* self, void*) {
    return DestroyIsvSList<framework::CWin32Waitable*>(self);
}
SLink* __fastcall IsvSListDestructor_5b7fd0(IsvSList* self, void*) {
    return DestroyIsvSList<framework::CGameThread*>(self);
}
SLink* __fastcall IsvSListDestructor_5b7fe0(IsvSList* self, void*) {
    return DestroyIsvSList<framework::CSurface*>(self);
}
SLink* __fastcall IsvSListDestructor_5b8030(IsvSList* self, void*) {
    return DestroyIsvSList<framework::CPalette*>(self);
}
SLink* __fastcall IsvSListDestructor_5dfe30(IsvSList* self, void*) {
    return DestroyIsvSList<lobby::StatusMessage>(self);
}

S3RE_HOOK(0x00427ea0, SListDestructor_427ea0, decltype(&SListDestructor_427ea0), Original_SListDestructor_427ea0,
          SListDestructor_427ea0);
S3RE_HOOK(0x00427f10, SListDestructor_427f10, decltype(&SListDestructor_427f10), Original_SListDestructor_427f10,
          SListDestructor_427f10);
S3RE_HOOK(0x00428290, SListDestructor_428290, decltype(&SListDestructor_428290), Original_SListDestructor_428290,
          SListDestructor_428290);
S3RE_HOOK(0x004628f0, SListDestructor_4628f0, decltype(&SListDestructor_4628f0), Original_SListDestructor_4628f0,
          SListDestructor_4628f0);
S3RE_HOOK(0x00462bc0, SListDestructor_462bc0, decltype(&SListDestructor_462bc0), Original_SListDestructor_462bc0,
          SListDestructor_462bc0);
S3RE_HOOK(0x00462f80, SListDestructor_462f80, decltype(&SListDestructor_462f80), Original_SListDestructor_462f80,
          SListDestructor_462f80);
S3RE_HOOK(0x005b7950, SListDestructor_5b7950, decltype(&SListDestructor_5b7950), Original_SListDestructor_5b7950,
          SListDestructor_5b7950);
S3RE_HOOK(0x005b79c0, SListDestructor_5b79c0, decltype(&SListDestructor_5b79c0), Original_SListDestructor_5b79c0,
          SListDestructor_5b79c0);
S3RE_HOOK(0x005b7a30, SListDestructor_5b7a30, decltype(&SListDestructor_5b7a30), Original_SListDestructor_5b7a30,
          SListDestructor_5b7a30);
S3RE_HOOK(0x005b7d90, SListDestructor_5b7d90, decltype(&SListDestructor_5b7d90), Original_SListDestructor_5b7d90,
          SListDestructor_5b7d90);
S3RE_HOOK(0x005b7e50, SListDestructor_5b7e50, decltype(&SListDestructor_5b7e50), Original_SListDestructor_5b7e50,
          SListDestructor_5b7e50);
S3RE_HOOK(0x005ddaf0, SListDestructor_5ddaf0, decltype(&SListDestructor_5ddaf0), Original_SListDestructor_5ddaf0,
          SListDestructor_5ddaf0);
S3RE_HOOK(0x005ddd70, SListDestructor_5ddd70, decltype(&SListDestructor_5ddd70), Original_SListDestructor_5ddd70,
          SListDestructor_5ddd70);
S3RE_HOOK(0x005dfe80, SListDestructor_5dfe80, decltype(&SListDestructor_5dfe80), Original_SListDestructor_5dfe80,
          SListDestructor_5dfe80);
S3RE_HOOK(0x00428fd0, IsvSListDestructor_428fd0, decltype(&IsvSListDestructor_428fd0), Original_IsvSListDestructor_428fd0,
          IsvSListDestructor_428fd0);
S3RE_HOOK(0x00428fe0, IsvSListDestructor_428fe0, decltype(&IsvSListDestructor_428fe0), Original_IsvSListDestructor_428fe0,
          IsvSListDestructor_428fe0);
S3RE_HOOK(0x00428ff0, IsvSListDestructor_428ff0, decltype(&IsvSListDestructor_428ff0), Original_IsvSListDestructor_428ff0,
          IsvSListDestructor_428ff0);
S3RE_HOOK(0x00462f70, IsvSListDestructor_462f70, decltype(&IsvSListDestructor_462f70), Original_IsvSListDestructor_462f70,
          IsvSListDestructor_462f70);
S3RE_HOOK(0x005b7fd0, IsvSListDestructor_5b7fd0, decltype(&IsvSListDestructor_5b7fd0), Original_IsvSListDestructor_5b7fd0,
          IsvSListDestructor_5b7fd0);
S3RE_HOOK(0x005b7fe0, IsvSListDestructor_5b7fe0, decltype(&IsvSListDestructor_5b7fe0), Original_IsvSListDestructor_5b7fe0,
          IsvSListDestructor_5b7fe0);
S3RE_HOOK(0x005b8030, IsvSListDestructor_5b8030, decltype(&IsvSListDestructor_5b8030), Original_IsvSListDestructor_5b8030,
          IsvSListDestructor_5b8030);
S3RE_HOOK(0x005dfe30, IsvSListDestructor_5dfe30, decltype(&IsvSListDestructor_5dfe30), Original_IsvSListDestructor_5dfe30,
          IsvSListDestructor_5dfe30);

}  // namespace s3re::watcom

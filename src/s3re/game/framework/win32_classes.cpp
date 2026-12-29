// Constructors and destructors of the small Win32/DirectX framework base
// classes (Win32\Classes.cpp and neighbours, RTTI names). They only store
// vtables and zero or copy plain fields; all are thiscall (ECX = the object).
//
// Win32::CObject (vtable 0x65d67c, 4 bytes): the root of the framework
// classes (threads, handles, windows, exceptions, CGameData...).
//   CObject()              0x00610320  vtable; EAX = this. ret.
//   ~CObject()             0x00610330  vtable (EAX unchanged). ret. Ghidra's
//                                      function also takes in the unrelated
//                                      code at 0x610340.
//   scalar deleting dtor   0x0060bfc0  (flags) ~CObject, operator delete if
//                                      flags bit 0; EAX = this. ret 4.
// Win32::CWin32Handle (vtable 0x65d654): +4 handle, +8 a second dword
//   (probably "close on destruction").
//   CWin32Handle(a, b)     0x0060be60  CObject(); +4 = a, +8 = b; EAX = this.
//                                      ret 8.
// Win32::CWin32Waitable (vtable 0x65d3c8 during construction, then 0x65d660)
//   with a CWin32Handle at +4 (its vtable then set to 0x65d670) and +0x10:
//   CWin32Waitable(a, b)   0x0060bf50  +0 = 0x65d3c8, CWin32Handle(+4; a, b),
//                                      +4 = 0x65d670, +0x10 = 0, +0 =
//                                      0x65d660; EAX = this. ret 8.
// Win32::CWindowBase (vtable 0x65d854): +4 the window handle.
//   CWindowBase()          0x0060f960  CObject(); +4 = 0; EAX = this. ret.
// Win32::CMessageQueue (vtable 0x65d6f4): +4 the HWND filter its message
//   loop passes to GetMessageA (0 = all windows; re/win32_framework.md).
//   CMessageQueue(a)       0x0060d690  CObject(); +4 = a; EAX = this. ret 4.
// DirectX::CSimpleSurface (vtable 0x65cda0): +4..+0x10.
//   CSimpleSurface()       0x005befb0  CObject(); +4, +8, +0xc = 0 (+0x10 is
//                                      left alone); EAX = this. ret.
//   CSimpleSurface(a,b,c,d) 0x005befe0 CObject(); +0xc = a, +4 = b, +8 = c,
//                                      +0x10 = d; EAX = this. ret 0x10.
// DirectX::CSurface (vtable 0x65cda8), derived from CSimpleSurface:
//   CSurface()             0x005bf200  CSimpleSurface(); +0x14, +0x48, +0x18 =
//                                      0; EAX = this. ret.
// DirectX::CDirectSoundBuffer (vtable 0x65cecc):
//   CDirectSoundBuffer()   0x005c1f70  +4, +8 = 0, vtable (no CObject);
//                                      EAX = this. ret.

#include "game/framework/framework_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using framework::CDirectSoundBuffer;
using framework::CMessageQueue;
using framework::CObject;
using framework::CSimpleSurface;
using framework::CSurface;
using framework::CWin32Waitable;
using framework::CWin32Handle;
using framework::CWindowBase;

}  // namespace

using CtorFn = void*(__fastcall*)(void* self, void* edx);
using DtorFn = void(__fastcall*)(void* self, void* edx);
using Ctor2Fn = void*(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);

s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void* edx);
void __fastcall Win32_CObject_Destroy(s3re::game::framework::CObject* self, void* edx);
framework::CObject* __fastcall Win32_CObject_DeletingDestroy(s3re::game::framework::CObject* self, void* edx, std::uint32_t flags);
s3re::game::framework::CWin32Handle* __fastcall Win32_CWin32Handle_Construct(s3re::game::framework::CWin32Handle* self, void* edx, void* handle, std::uint32_t b);
s3re::game::framework::CWin32Waitable* __fastcall Win32_CWin32Waitable_Construct(s3re::game::framework::CWin32Waitable* self, void* edx, void* handle, std::uint32_t b);
s3re::game::framework::CWindowBase* __fastcall Win32_CWindowBase_Construct(s3re::game::framework::CWindowBase* self, void* edx);
s3re::game::framework::CMessageQueue* __fastcall Win32_CMessageQueue_Construct(s3re::game::framework::CMessageQueue* self, void* edx, SystemWindow* window);
s3re::game::framework::CSimpleSurface* __fastcall DirectX_CSimpleSurface_Construct(s3re::game::framework::CSimpleSurface* self, void* edx);
s3re::game::framework::CSimpleSurface* __fastcall DirectX_CSimpleSurface_Construct4(s3re::game::framework::CSimpleSurface* self, void* edx, framework::CDirectDraw* a, ddraw::Surface* b,
                                                   ddraw::Surface* c, std::uint32_t d);
s3re::game::framework::CDirectSoundBuffer* __fastcall DirectX_CDirectSoundBuffer_Construct(s3re::game::framework::CDirectSoundBuffer* self, void* edx);
s3re::game::framework::CSurface* __fastcall DirectX_CSurface_Construct(s3re::game::framework::CSurface* self, void* edx);

framework::CObject::CObject() {
    S3RE_ORIGINAL_VTABLE(this, kCObject);
}

framework::CObject::CObject(const CObject& /*other*/) {
    S3RE_ORIGINAL_VTABLE(this, kCObject);
}

framework::CObject::~CObject() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCObject);
}

S3RE_HOOK(0x00610320, Win32_CObject_Construct, decltype(&Win32_CObject_Construct), Original_Win32_CObject_Construct,
          Win32_CObject_Construct);

// Purpose: Constructor of the root class of the game's Win32 framework
// (threads, handles, windows, exceptions and the world object derive from it).
s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void* /*edx*/) {
    return ::new (self) CObject();
}

S3RE_HOOK(0x00610330, Win32_CObject_Destroy, decltype(&Win32_CObject_Destroy), Original_Win32_CObject_Destroy, Win32_CObject_Destroy);

// Purpose: Destructor of the framework root class; the last step of every
// framework object's destruction.
void __fastcall Win32_CObject_Destroy(s3re::game::framework::CObject* self, void* /*edx*/) {
    self->CObject::~CObject();
}

using DeletingDtorFn = decltype(&Win32_CObject_DeletingDestroy);
S3RE_HOOK(0x0060bfc0, Win32_CObject_DeletingDestroy, DeletingDtorFn, Original_Win32_CObject_DeletingDestroy,
          Win32_CObject_DeletingDestroy);

// Purpose: The compiler-generated "delete this object" entry of the root
// class's vtable: destroys the object and frees it if asked to.
framework::CObject* __fastcall Win32_CObject_DeletingDestroy(s3re::game::framework::CObject* self, void* /*edx*/, std::uint32_t flags) {
    Win32_CObject_Destroy(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

framework::CWin32Handle::CWin32Handle(Win32Handle handle_, std::uint32_t owned_) : handle(handle_), owned(owned_) {
    S3RE_ORIGINAL_VTABLE(this, kCWin32Handle);
}

framework::CWaitable::CWaitable() {
    S3RE_ORIGINAL_VTABLE(this, kCWaitable);
}

framework::CWin32Waitable::CWin32Waitable(Win32Handle handle_, std::uint32_t owned_) : CWin32Handle(handle_, owned_), bag(nullptr) {
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(handlePart, kCWin32Waitable_sub4);
    S3RE_ORIGINAL_VTABLE(this, kCWin32Waitable);
}

S3RE_HOOK(0x0060be60, Win32_CWin32Handle_Construct, decltype(&Win32_CWin32Handle_Construct), Original_Win32_CWin32Handle_Construct,
          Win32_CWin32Handle_Construct);

// Purpose: Constructor of the wrapper around a Windows handle (events,
// threads, files).
s3re::game::framework::CWin32Handle* __fastcall Win32_CWin32Handle_Construct(CWin32Handle* object, void* /*edx*/, void* handle, std::uint32_t b) {
    return ::new (object) CWin32Handle(handle, b);
}

S3RE_HOOK(0x0060bf50, Win32_CWin32Waitable_Construct, decltype(&Win32_CWin32Waitable_Construct), Original_Win32_CWin32Waitable_Construct,
          Win32_CWin32Waitable_Construct);

// Purpose: Constructor of a waitable object (something a thread can wait
// on, built around a Windows handle).
s3re::game::framework::CWin32Waitable* __fastcall Win32_CWin32Waitable_Construct(CWin32Waitable* object, void* /*edx*/, void* handle, std::uint32_t b) {
    return ::new (object) CWin32Waitable(handle, b);
}

S3RE_HOOK(0x0060f960, Win32_CWindowBase_Construct, decltype(&Win32_CWindowBase_Construct), Original_Win32_CWindowBase_Construct,
          Win32_CWindowBase_Construct);

// Purpose: Constructor of the base class of the game's windows (no window
// handle yet).
s3re::game::framework::CWindowBase* __fastcall Win32_CWindowBase_Construct(CWindowBase* self, void* /*edx*/) {
    return ::new (self) CWindowBase();
}

framework::CWindowBase::CWindowBase() : window(nullptr) { S3RE_ORIGINAL_VTABLE(this, kCWindowBase); }

using Ctor1Fn = decltype(&Win32_CMessageQueue_Construct);
S3RE_HOOK(0x0060d690, Win32_CMessageQueue_Construct, Ctor1Fn, Original_Win32_CMessageQueue_Construct,
          Win32_CMessageQueue_Construct);

// Purpose: Constructor of a thread's Windows message queue wrapper.
s3re::game::framework::CMessageQueue* __fastcall Win32_CMessageQueue_Construct(CMessageQueue* self, void* /*edx*/, SystemWindow* window) {
    return ::new (self) CMessageQueue(window);
}

framework::CMessageQueue::CMessageQueue(SystemWindow* ownerWindow) : window(ownerWindow) {
    S3RE_ORIGINAL_VTABLE(this, kCMessageQueue);
}

S3RE_HOOK(0x005befb0, DirectX_CSimpleSurface_Construct, decltype(&DirectX_CSimpleSurface_Construct), Original_DirectX_CSimpleSurface_Construct,
          DirectX_CSimpleSurface_Construct);

// Purpose: Default constructor of a DirectDraw surface wrapper (no surface
// yet).
s3re::game::framework::CSimpleSurface* __fastcall DirectX_CSimpleSurface_Construct(CSimpleSurface* object, void* /*edx*/) {
    return ::new (object) CSimpleSurface();
}

framework::CSimpleSurface::CSimpleSurface() {
    S3RE_ORIGINAL_VTABLE(this, kCSimpleSurface);
    createdInterface = nullptr;
    surface = nullptr;
    owner = nullptr;
}

using Ctor4Fn = decltype(&DirectX_CSimpleSurface_Construct4);
S3RE_HOOK(0x005befe0, DirectX_CSimpleSurface_Construct4, Ctor4Fn, Original_DirectX_CSimpleSurface_Construct4,
          DirectX_CSimpleSurface_Construct4);

// Purpose: Constructor of a DirectDraw surface wrapper from its four fields
// (owner, created interface, drawing interface, interface version).
s3re::game::framework::CSimpleSurface* __fastcall DirectX_CSimpleSurface_Construct4(CSimpleSurface* object, void* /*edx*/, framework::CDirectDraw* a, ddraw::Surface* b,
                                                   ddraw::Surface* c, std::uint32_t d) {
    return ::new (object) CSimpleSurface(a, b, c, d);
}

framework::CSimpleSurface::CSimpleSurface(CDirectDraw* directDraw, ddraw::Surface* created, ddraw::Surface* drawing,
                                          std::uint32_t interfaceVersion)
    : createdInterface(created), surface(drawing), owner(directDraw), version(interfaceVersion) {
    S3RE_ORIGINAL_VTABLE(this, kCSimpleSurface);
}

S3RE_HOOK(0x005c1f70, DirectX_CDirectSoundBuffer_Construct, decltype(&DirectX_CDirectSoundBuffer_Construct),
          Original_DirectX_CDirectSoundBuffer_Construct, DirectX_CDirectSoundBuffer_Construct);

// Purpose: Constructor of a DirectSound buffer wrapper (no buffer yet).
s3re::game::framework::CDirectSoundBuffer* __fastcall DirectX_CDirectSoundBuffer_Construct(CDirectSoundBuffer* object, void* /*edx*/) {
    return ::new (object) CDirectSoundBuffer();
}

framework::CDirectSoundBuffer::CDirectSoundBuffer() : buffer(nullptr), createFlags(0) {
    S3RE_ORIGINAL_VTABLE(this, kCDirectSoundBuffer);
}

S3RE_HOOK(0x005bf200, DirectX_CSurface_Construct, decltype(&DirectX_CSurface_Construct), Original_DirectX_CSurface_Construct,
          DirectX_CSurface_Construct);

// Purpose: Default constructor of DirectX::CSurface, a CSimpleSurface with
// more state (+0x14, +0x18 and +0x48 start at 0; meaning unknown).
s3re::game::framework::CSurface* __fastcall DirectX_CSurface_Construct(CSurface* object, void* /*edx*/) {
    return ::new (object) CSurface();
}

framework::CSurface::CSurface(msvc6::FromMostDerived) {
    S3RE_ORIGINAL_VTABLE(this, kCSurface);
    caps = 0;
    unk48 = 0;
    pixelFormat[0] = 0;
}

}  // namespace s3re::game

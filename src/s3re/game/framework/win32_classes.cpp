// Constructors and destructors of the small framework base classes.

#include "game/framework/framework_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using framework::CObject;
using framework::CSimpleSurface;
using framework::CWin32Handle;

}  // namespace

framework::CObject::CObject() = default;

framework::CObject::CObject(const CObject& /*other*/) = default;

framework::CObject::~CObject() noexcept(false) = default;

S3RE_METHOD(0x00610320, framework::CObject::CObject);

S3RE_METHOD(0x00610330, framework::CObject::~CObject);

// Constructor of the wrapper around a Windows handle (events, threads, files).
framework::CWin32Handle::CWin32Handle(Win32Handle handle_, std::uint32_t owned_) : handle(handle_), owned(owned_) {}

framework::CWaitable::CWaitable() = default;

// Constructor of a waitable object (something a thread can wait on, built around a Windows handle).
framework::CWin32Waitable::CWin32Waitable(Win32Handle handle_, std::uint32_t owned_) : CWin32Handle(handle_, owned_) {}

S3RE_METHOD(0x0060be60, framework::CWin32Handle::CWin32Handle);

S3RE_METHOD(0x0060bf50, framework::CWin32Waitable::CWin32Waitable);

S3RE_METHOD(0x0060f960, framework::CWindowBase::CWindowBase);

// Constructor of the base class of the game's windows (no window handle yet).
framework::CWindowBase::CWindowBase() : window(nullptr) {}

S3RE_METHOD(0x0060d690, framework::CMessageQueue::CMessageQueue);

// Constructor of a thread's Windows message queue wrapper.
framework::CMessageQueue::CMessageQueue(SystemWindow* ownerWindow) : window(ownerWindow) {}

S3RE_METHOD(0x005befb0, framework::CSimpleSurface::CSimpleSurface);

// Default constructor of a surface wrapper (no surface yet).
framework::CSimpleSurface::CSimpleSurface() {
    createdInterface = nullptr;
    surface = nullptr;
    owner = nullptr;
}

S3RE_METHOD(0x005befe0, framework::CSimpleSurface::CSimpleSurface);

framework::CSimpleSurface::CSimpleSurface(CDirectDraw* directDraw, ddraw::Surface* created, ddraw::Surface* drawing,
                                          std::uint32_t interfaceVersion)
    : createdInterface(created), surface(drawing), owner(directDraw), version(interfaceVersion) {}

S3RE_METHOD(0x005c1f70, framework::CDirectSoundBuffer::CDirectSoundBuffer);

// Constructor of a DirectSound buffer wrapper (no buffer yet).
framework::CDirectSoundBuffer::CDirectSoundBuffer() : buffer(nullptr), createFlags(0) {}

S3RE_METHOD(0x005bf200, framework::CSurface::CSurface);

// Default constructor of a surface (no surface yet).
framework::CSurface::CSurface() {
    caps = 0;
    unk48 = 0;
    pixelFormat[0] = 0;
}

}  // namespace s3re::game

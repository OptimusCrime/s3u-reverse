#pragma once

// Layouts of the small framework, DirectX, lobby and graphics objects whose
// fields our replacements touch (Win32\*, DirectX\*, Dirk\protocol.cpp,
// Dirk\graphicsdata.cpp...). Only the fields used so far are named;
// "unkXX" means unknown (XX = offset). Every struct is packed and checked
// with static_asserts, like the world layout in layout.h. Total sizes are
// asserted only where they are known (from operator new sizes or RTTI
// evidence); the other structs end after the last known field.
//
// The DLL is 32-bit like S3.EXE, so pointer fields are 4 bytes.

#include "game/class_types.h"
#include "msvc6/string.h"
#include "watcom/ptr_vector.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

static_assert(sizeof(void*) == 4, "the layouts below assume a 32-bit build");

#pragma pack(push, 1)

// ---------------------------------------------------------------------------
// Win32 framework (Win32\Classes.cpp and neighbours)
// ---------------------------------------------------------------------------

// Win32::CObject: the root class (vtable only).
struct CObject {
    std::uint32_t vtable;  // +0x00
};
static_assert(sizeof(CObject) == 4);

// Win32::CWin32Handle: a Windows handle and whether the object owns it.
struct CWin32Handle {
    std::uint32_t vtable;  // +0x00
    std::uint32_t handle;  // +0x04
    std::uint32_t owned;   // +0x08 1: closed by Close (probably "close on destruction")

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Close();
    void* Construct(std::uint32_t handle, std::uint32_t b);
    std::uint32_t Destroy();
    std::uint32_t Set(std::uint32_t handle, std::uint32_t owned);
    // </generated methods>
};
static_assert(sizeof(CWin32Handle) == 0xc);

// Win32::CFile (vtable 0x65d9b8, 0xc bytes, Win32\Mapping.cpp): a
// CWin32Handle whose handle is a file (CreateFileA). Members:
// win32_mapping.cpp.

// WCValOrderedVector<void*> as Win32::CFileMapping embeds it (0x1c bytes;
// vtable 0x65d9d0, slot 3 = WCOrderedVectorBase::base_find_from 0x499da0):
// the watcom::PtrVector layout plus the growth step. The constructor
// leaves unk04 = 0x7f (probably the Watcom container's exception-state
// flags; never read by the mapping code).
struct WCPtrOrderedVector {
    std::uint32_t vtable;    // +0x00
    std::uint32_t unk04;     // +0x04 0x7f after the constructor
    std::uint32_t data;      // +0x08 the entries (game operator new)
    std::uint32_t capacity;  // +0x0c entries allocated (10 at first)
    std::int32_t filled;     // +0x10 entries that hold a value
    std::int32_t length;     // +0x14 entries in use
    std::uint32_t grow;      // +0x18 entries added when full (5)
};
static_assert(offsetof(WCPtrOrderedVector, data) == 0x08);
static_assert(offsetof(WCPtrOrderedVector, length) == 0x14);
static_assert(sizeof(WCPtrOrderedVector) == 0x1c);

// Win32::CFileMapping (vtable 0x65d9c4, 0x2c bytes from CGraphicsData's
// operator new): a CWin32Handle holding the mapping object, the CFile it
// maps (owned: Close deletes it) and the list of views mapped from it.
struct CFileMapping {
    CWin32Handle handle;        // +0x00 (vtable, mapping handle, owned)
    std::uint32_t file;         // +0x0c Win32::CFile* or 0 (a mapping of the paging file)
    WCPtrOrderedVector views;   // +0x10 addresses returned by MapView

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Close();
    void* Construct();
    std::uint32_t Create(void* file, void* security, std::uint32_t protect, std::uint32_t sizeHigh, std::uint32_t sizeLow, const char* name);
    void* DeletingDestroy(std::uint32_t flags);
    std::uint32_t Destroy();
    std::uint32_t MapView(std::uint32_t access, std::uint32_t offsetHigh, std::uint32_t offsetLow, std::uint32_t size);
    std::uint32_t UnmapView(std::uint32_t view);
    // </generated methods>
};
static_assert(offsetof(CFileMapping, file) == 0x0c);
static_assert(offsetof(CFileMapping, views) == 0x10);
static_assert(sizeof(CFileMapping) == 0x2c);

// Win32::CCriticalSection: a Windows CRITICAL_SECTION.
struct CCriticalSection {
    std::uint8_t section[0x18];  // +0x00

    // <generated methods: python tools/class_methods.py gen>
    void* Construct();
    std::uint32_t Destroy();
    std::uint32_t Enter();
    std::uint32_t Leave();
    // </generated methods>
};
static_assert(sizeof(CCriticalSection) == 0x18);

// Win32::CLock: a scoped lock on the stack. Lock is the original's
// constructor and Unlock its destructor; our code calls them itself where
// EAX or the order against other destructors matters.
struct CLock {
    CCriticalSection* section;  // +0x00 the locked section

    // <generated methods: python tools/class_methods.py gen>
    void* Lock(void* section);
    std::uint32_t Unlock();
    // </generated methods>
};
static_assert(sizeof(CLock) == 4);

// Win32::CWin32Waitable (an object a thread can wait for): a CWin32Handle
// sub-object at +4.
struct CWaitable {
    std::uint32_t vtable;  // +0x00
    CWin32Handle handle;   // +0x04 (its vtable is the second vtable of the object)
    std::uint32_t unk10;   // +0x10

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t IsSame(void* other);
    std::uint32_t Wait(std::uint32_t timeout, std::uint32_t throwOnTimeout);
    // </generated methods>
};
static_assert(offsetof(CWaitable, handle) == 0x04);
static_assert(offsetof(CWaitable, unk10) == 0x10);

// Win32::CEvent: a CWaitable whose handle is a Windows event.
struct CEvent {
    CWaitable waitable;  // +0x00

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Construct();
    std::uint32_t Create(std::uint32_t security, std::uint32_t manualReset, std::uint32_t initialState, std::uint32_t name);
    std::uint32_t Pulse();
    std::uint32_t Reset();
    std::uint32_t Set();
    // </generated methods>
};
static_assert(sizeof(CEvent) == 0x14);

// Win32::CThread: a CWaitable plus the thread's start parameters.
struct CThread {
    CWaitable waitable;    // +0x00
    std::uint32_t threadId;  // +0x14 (PostThreadMessage 0x60f480 posts to it)
    std::uint32_t state;     // +0x18 1 after construction; Execute 0x60e2d0: 5 while OnStart runs, then
                             //       (state & ~1) | 2 for Main and OnExit, 0x12 when the body has ended
    std::uint32_t unk1c;   // +0x1c first constructor argument
    std::uint32_t unk20;   // +0x20 second constructor argument
    std::uint32_t unk24;   // +0x24 the parent thread (CThread::Start's argument; HandleUnhandledException tells it)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Construct(std::uint32_t a, std::uint32_t b);
    std::uint32_t Equal(const void* other);
    void HandleUnhandledException(std::uint32_t kind, void* exception);
    std::uint32_t OnStart();
    std::uint32_t SetPriority(std::uint32_t priority);
    std::uint32_t Start(std::uint32_t parameter);
    // </generated methods>
};
static_assert(offsetof(CThread, threadId) == 0x14);
static_assert(offsetof(CThread, unk1c) == 0x1c);
static_assert(offsetof(CThread, unk24) == 0x24);

// Win32::CWindowBase.
struct CWindowBase {
    std::uint32_t vtable;  // +0x00
    std::uint32_t window;  // +0x04 the window handle
};

// Win32::CMessageQueue (a thread's Windows message queue wrapper; not the
// logic/net MessageQueue of logic_thread_layout.h).
struct CMessageQueue {
    std::uint32_t vtable;  // +0x00
    std::uint32_t window;  // +0x04 the HWND filter passed to GetMessageA (0 = all windows)
};

// Win32::CRegistryKey.
struct CRegistryKey {
    std::uint32_t vtable;  // +0x00
    std::uint32_t key;     // +0x04 probably the HKEY (0: none open)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Assign(std::uint32_t other);
    std::uint32_t Close();
    std::uint32_t Construct();
    std::uint32_t Copy(std::uint32_t other);
    std::uint32_t Create(std::uint32_t parent, std::uint32_t subKey, std::uint32_t keyClass, std::uint32_t options, std::uint32_t sam, std::uint32_t security, std::uint32_t disposition);
    std::uint32_t DeleteSubKey(std::uint32_t subKey);
    std::uint32_t Destroy();
    std::uint32_t EnumKey(std::uint32_t index, std::uint32_t name, std::uint32_t nameLength, std::uint32_t keyClass, std::uint32_t classLength, std::uint32_t lastWrite);
    std::uint32_t EnumValue(std::uint32_t index, std::uint32_t name, std::uint32_t nameLength, std::uint32_t type, std::uint32_t data, std::uint32_t dataSize);
    std::uint32_t GetSubKey(std::uint32_t result, std::uint32_t index);
    std::uint32_t GetSubKeyCount();
    std::uint32_t GetValueCount();
    std::uint32_t GetValueInfo(std::uint32_t result, std::uint32_t index);
    std::uint32_t Open(std::uint32_t parent, std::uint32_t subKey, std::uint32_t sam);
    std::uint32_t QueryDword(std::uint32_t name);
    std::uint32_t QueryInfo(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10);
    std::uint32_t QueryString(std::uint32_t result, std::uint32_t name);
    std::uint32_t QueryValue(std::uint32_t name, std::uint32_t type, std::uint32_t data, std::uint32_t dataSize);
    std::uint32_t SetDword(std::uint32_t name, std::uint32_t value);
    std::uint32_t SetValue(std::uint32_t name, std::uint32_t type, std::uint32_t data, std::uint32_t size);
    std::uint32_t ValueExists(std::uint32_t name);
    // </generated methods>
};

// Win32::CRegistryValueInfo: a registry value's name and a number.
struct CRegistryValueInfo {
    std::uint32_t vtable;  // +0x00
    msvc6::String name;    // +0x04
    std::uint32_t value;   // +0x14 probably the value's type or size
};
static_assert(offsetof(CRegistryValueInfo, name) == 0x04);
static_assert(offsetof(CRegistryValueInfo, value) == 0x14);

// Win32::CException (0x18 bytes) and its derived classes CRunTimeError,
// COutOfMemory, CProgrammingError and Lobby::priv::CDataError (same size):
// classes with virtual bases, so +4 is the virtual-base pointer.
struct CException {
    std::uint32_t vtable;   // +0x00
    std::uint32_t vbase;    // +0x04 virtual-base pointer (set by the most derived constructor)
    msvc6::String message;  // +0x08
};
static_assert(sizeof(CException) == 0x18);
static_assert(offsetof(CException, message) == 0x08);

// Win32::CAssertmentFailed (0x24 bytes): a CProgrammingError with the
// failed assertion.
struct CAssertmentFailed {
    CException base;         // +0x00
    const char* expression;  // +0x18 C text
    const char* file;        // +0x1c C text
    std::uint32_t line;      // +0x20
};
static_assert(sizeof(CAssertmentFailed) == 0x24);
static_assert(offsetof(CAssertmentFailed, expression) == 0x18);

// Win32::CHResult (0x2c bytes): a CRunTimeError with an HRESULT (a Windows
// error from ThrowWin32Error becomes 0x8007xxxx) and a second string, the
// "location" argument of the throwers (session 58, win32_throwers.cpp).
struct CHResult {
    CException base;         // +0x00
    std::uint32_t code;      // +0x18 the HRESULT
    msvc6::String location;  // +0x1c
};
static_assert(sizeof(CHResult) == 0x2c);
static_assert(offsetof(CHResult, location) == 0x1c);

// Win32::CMCIException and Win32::CMMException (0x1c bytes each): a
// CRunTimeError with the MCIERROR / MMRESULT.
struct CCodeException {
    CException base;     // +0x00
    std::uint32_t code;  // +0x18
};
static_assert(sizeof(CCodeException) == 0x1c);

// ---------------------------------------------------------------------------
// DirectX wrappers (DirectX\*.cpp)
// ---------------------------------------------------------------------------

// Any COM object (e.g. an IDirectDrawSurface) as raw memory: its first
// dword points at its method table. Used to build fake interfaces in tests.
struct ComObject {
    void* const* vtable;  // +0x00
};
static_assert(sizeof(ComObject) == 4);

// DirectX::CSimpleSurface.
struct CSimpleSurface {
    std::uint32_t vtable;    // +0x00
    void* createdInterface;  // +0x04 the IDirectDrawSurface (QueryInterface'd to IDirectDrawSurface3 when
                             //       available) the surface was created with (released by Release)
    void* surface;           // +0x08 the interface Blt/BltFast/Lock/GetSurfaceDesc use: = +0x04
                             //       (UseOwnInterfaceForDrawing 0x5bf2a0), or a flip chain's back buffer
    void* owner;             // +0x0c the DirectX::CDirectDraw (SetDirectDraw 0x5bf2b0); its slot 3
                             //       restores lost surfaces, its DDCreateSurface creates this one
    std::uint32_t version;   // +0x10 interface version (1 or 3, DDCreateSurface); masks the DDLOCK flags
};
static_assert(sizeof(CSimpleSurface) == 0x14);
static_assert(offsetof(CSimpleSurface, owner) == 0x0c);
static_assert(offsetof(CSimpleSurface, version) == 0x10);

// DirectX::CSurface, derived from CSimpleSurface (vtable 0x65cda8).
struct CSurface {
    CSimpleSurface simple;        // +0x00
    std::uint32_t caps;           // +0x14 extra DDSCAPS bits (SetCaps 0x5bf3d0), or-ed in by every Create
    std::uint32_t pixelFormat[8]; // +0x18 DDPIXELFORMAT (SetPixelFormat 0x5bf3e0); dwSize ([0]) 0 = none
    std::int32_t rect[4];         // +0x38 RECT 0, 0, width, height (DDGetSurfaceDesc 0x5bf310)
    std::uint32_t unk48;          // +0x48 zeroed by the constructor (unknown)

    // <generated methods: python tools/class_methods.py gen>
    std::int32_t CheckResult(std::int32_t hr, const char* where);
    void* Construct();
    std::uint32_t DDBlt(const RECT* dst, void* src, const RECT* srcRect, std::uint32_t flags, void* fx);
    std::uint32_t DDBltFast(std::uint32_t x, std::uint32_t y, void* src, const RECT* srcRect, std::uint32_t flags);
    std::int32_t DDGetDC(std::uint32_t dcOut);
    std::uint32_t DDGetSurfaceDesc();
    std::int32_t DDLock(void* rect, void* desc, std::uint32_t flags, void* event);
    std::int32_t DDRestore();
    void* DeletingDestroy(std::uint32_t flags);
    std::uint32_t Destroy();
    std::uint32_t Lock(void* rect, void* desc, std::uint32_t flags);
    std::uint32_t Release();
    std::uint32_t RestoreIfLost();
    std::uint32_t SetCaps(std::uint32_t caps);
    std::uint32_t SetPixelFormat(const void* format);
    std::uint32_t UseOwnInterfaceForDrawing();
    // </generated methods>
};
static_assert(offsetof(CSurface, caps) == 0x14);
static_assert(offsetof(CSurface, pixelFormat) == 0x18);
static_assert(offsetof(CSurface, rect) == 0x38);
static_assert(offsetof(CSurface, unk48) == 0x48);
static_assert(sizeof(CSurface) == 0x4c);

// DirectX::COffscreenSurface (vtable 0x65ce08) and COverlaySurface
// (0x65ce18): a CSurface; the offscreen one adds a flag.
struct COffscreenSurface {
    CSurface surface;             // +0x00
    std::uint32_t contentsValid;  // +0x4c 1 after Create, 0 after a restore (the owner must redraw it)

    // <generated methods: python tools/class_methods.py gen>
    void* Construct();
    std::uint32_t Create(std::uint32_t width, std::uint32_t height);
    void* DeletingDestroy(std::uint32_t flags);
    std::uint32_t RestoreIfLost();
    // </generated methods>
};
static_assert(sizeof(COffscreenSurface) == 0x50);

// The surface classes with a virtual CSurface base (Ddraw.cpp): each part
// starts with its vbptr; vbtable[1] is the offset of the CSurface.
// DirectX::CFlipSurface: the flip-chain part.
struct CFlipSurface {
    std::uint32_t vbtable;           // +0x00
    std::uint32_t backBufferCount;   // +0x04 1 or 2 (CPrimaryFlipSurface::Create)
    void* unk08;                     // +0x08 an object deleted (slot 0) by the destructor; never set here
    void* backBuffer;                // +0x0c CSimpleSurface* made by GetBackBuffer 0x5bf670
};
static_assert(sizeof(CFlipSurface) == 0x10);
// DirectX::CFlipSurface as a whole object: the CSurface follows at +0x10.
struct CFlipSurfaceObject {
    CFlipSurface flip;  // +0x00
    CSurface base;      // +0x10
};
// DirectX::CPrimarySurface: vbptr, CSurface at +4 (0x50 bytes).
struct CPrimarySurfaceObject {
    std::uint32_t vbtable;  // +0x00
    CSurface base;          // +0x04
};
static_assert(sizeof(CPrimarySurfaceObject) == 0x50);
// DirectX::CPrimaryFlipSurface : CPrimarySurface, CFlipSurface (0x60).
struct CPrimaryFlipSurfaceObject {
    std::uint32_t vbtable;  // +0x00 the CPrimarySurface part
    CFlipSurface flip;      // +0x04
    CSurface base;          // +0x14
};
static_assert(offsetof(CPrimaryFlipSurfaceObject, base) == 0x14);
static_assert(sizeof(CPrimaryFlipSurfaceObject) == 0x60);

// DirectX::CDirectDraw (vtable 0x65cd80): the IDirectDraw2 wrapper; the
// base of DirectX::CGameDrawer and so of CDrawer.
struct CDirectDraw {
    std::uint32_t vtable;  // +0x00
    void* directDraw;      // +0x04 IDirectDraw2* (Connect; another CDirectDraw's when constructed from one)
    std::uint8_t owns;     // +0x08 1 when it was not constructed from another one (Disconnect releases)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Connect(const void* device);
    void* Construct(const void* other);
    std::uint32_t DDCreateSurface(void* desc, void** out);
    std::uint32_t DDDirectDrawEnumerate(void* callback, void* context);
    std::uint32_t DDEnumDisplayModes(std::uint32_t flags, void* desc, void* context, void* callback);
    std::uint32_t DDGetCaps(void* driverCaps, void* helCaps);
    std::uint32_t DDGetDisplayMode(void* desc);
    std::uint32_t DDRestoreDisplayMode();
    std::uint32_t DDWaitForVerticalBlank(std::uint32_t flags, void* event);
    void* DeletingDestroy(std::uint32_t flags);
    std::uint32_t Destroy();
    std::uint32_t Disconnect();
    std::uint32_t RestoreSurfaces();
    // </generated methods>
};
static_assert(offsetof(CDirectDraw, owns) == 8);

// Watcom's intrusive singly linked list as DirectX::CGameDrawer keeps its
// surfaces and palettes (WCPtrSList<T>: links of next + pointer; +8 the last
// link, its next the first; vtable slot 1 destroys a link, slot 2 compares
// two elements; watcom/isv_slist.cpp) and an iterator over one.
struct PtrSList {
    std::uint32_t vtable;  // +0x00
    std::uint32_t unk04;   // +0x04
    void* last;            // +0x08 the last link (0: empty)
    std::int32_t count;    // +0x0c
    void* allocator;       // +0x10 link allocator or 0
    void* deallocator;     // +0x14 (probably)
};
static_assert(sizeof(PtrSList) == 0x18);
struct PtrSListIter {
    std::uint32_t vtable;  // +0x00
    std::uint32_t unk04;   // +0x04
    PtrSList* list;        // +0x08
    void* current;         // +0x0c the current link (0: before the first)
    std::uint32_t state;   // +0x10 bit 1: past the end
};
static_assert(sizeof(PtrSListIter) == 0x14);
// WCValOrderedVector<T> as CGameDrawer keeps its devices and display modes.
struct ValOrderedVector {
    std::uint32_t vtable;    // +0x00
    std::uint32_t unk04;     // +0x04
    void* data;              // +0x08
    std::uint32_t capacity;  // +0x0c
    std::int32_t unk10;      // +0x10 (Destroy keeps it only when negative)
    std::uint32_t entries;   // +0x14
    std::uint32_t grow;      // +0x18
};
static_assert(sizeof(ValOrderedVector) == 0x1c);

// DirectX::CGameDrawer (vtable 0x65ca7c): the CDirectDraw the game draws
// with (CDrawer derives from it); registered in g_drawer.
struct CGameDrawer {
    CDirectDraw draw;            // +0x00
    std::uint8_t pad09[3];
    void* window;                // +0x0c HWND (Initialize)
    PtrSList surfaces;           // +0x10 WCPtrSList<CSurface>: every surface (restored / released together)
    PtrSList palettes;           // +0x28 WCPtrSList<CPalette>
    ValOrderedVector devices;    // +0x40 WCValOrderedVector<CDirectDrawDevice> (0x30-byte records)
    ValOrderedVector modes;      // +0x5c WCValOrderedVector<CDisplayMode> (DDSURFACEDESC records)
    void* primary;               // +0x78 the primary surface (a CPrimarySurface; its CSurface via the vbptr)
    std::uint8_t surfacesMade;   // +0x7c 1 while the surfaces exist (cleared by ReleaseSurfaces)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t AddSurface(void* surface);
    void* Construct(void* directDraw);
    std::uint32_t Create(const void* guid);
    std::uint32_t CreateOnDevice(void* device);
    std::uint32_t Destroy();
    std::uint32_t Destroy_5b6d70();
    std::uint32_t Initialize(void* window);
    std::uint32_t ReleasePalettes(std::uint32_t unused);
    std::uint32_t ReleaseSurfaces(std::uint32_t unused);
    std::uint32_t RemoveSurface(void* surface);
    std::uint32_t RestoreSurfaces();
    std::uint32_t SetPrimarySurface(void* primary);
    std::uint32_t Shutdown();
    // </generated methods>
};
static_assert(offsetof(CGameDrawer, surfaces) == 0x10);
static_assert(offsetof(CGameDrawer, palettes) == 0x28);
static_assert(offsetof(CGameDrawer, devices) == 0x40);
static_assert(offsetof(CGameDrawer, modes) == 0x5c);
static_assert(offsetof(CGameDrawer, primary) == 0x78);
static_assert(offsetof(CGameDrawer, surfacesMade) == 0x7c);

// DirectX::CPalette (no RTTI vtable): +4 the IDirectDrawPalette.
struct CPalette {
    std::uint32_t vtable;  // +0x00
    void* palette;         // +0x04 IDirectDrawPalette*
};

// CLandscapeSurface (the map's terrain surface, Volker\landscape.cpp), derived
// from DirectX::COffscreenSurface -> CSurface; 0xa8 bytes (operator new at
// 0x42efb0). Constructor 0x54bd30: +0x90 = its argument (CDrawer's
// CGraphicsData), the four tables allocated (sizes below).
struct CLandscapeSurface {
    CSurface surface;  // +0x00
    std::uint8_t unk4c[0x50 - 0x4c];
    std::int32_t width;        // +0x50 the surface's size in pixels (Create 0x54bec0; 0 after the constructor)
    std::int32_t height;       // +0x54 (rows wrap at height - 40, the band below is never shown)
    std::int32_t view_width;   // +0x58 right - left of Create's rect (+0x74)
    std::int32_t view_height;  // +0x5c bottom - top
    std::int32_t origin_x;     // +0x60 8: the terrain is drawn this many pixels right of the cell grid
    std::int32_t origin_y;     // +0x64 31: and this many down (the highest lift)
    std::int32_t scroll_x;     // +0x68 the view's pixel position in the wrapped surface (set by the
    std::int32_t scroll_y;     // +0x6c  renderer 0x54cbd0, read by BlitVisibleArea 0x54c9d0)
    std::uint32_t blit_context;  // +0x70 Create's third argument, passed to the blit function in EDX
    std::int32_t rect[4];      // +0x74 Create's rect (left, top, right, bottom)
    void* blit;                // +0x84 the blit function (SetBlitFunction 0x54c930; 0 after the constructor)
    std::uint32_t unk88;  // +0x88 0 after the constructor
    std::uint32_t unk8c;  // +0x8c 0 after the constructor
    gfx::CGraphicsData* graphics;  // +0x90 (game/graphics/gfx_layout.h)
    void* table94;     // +0x94 new(0x364): per landscape texture 0..216 where its texels start in +0x9c
    void* unk98;       // +0x98 (not freed by the destructor)
    void* table9c;     // +0x9c new(1,000,000): the textures as colour slots, each after a type byte
    void* colours;     // +0xa0 new(0x202): uint16 colour slots 0..256 (Landscape_FindOrAddColour)
    void* tableA4;     // +0xa4 new(0x10000): per colour slot 128 shades of it (uint16 pixels)
};
static_assert(offsetof(CLandscapeSurface, width) == 0x50);
static_assert(offsetof(CLandscapeSurface, origin_x) == 0x60);
static_assert(offsetof(CLandscapeSurface, blit_context) == 0x70);
static_assert(offsetof(CLandscapeSurface, rect) == 0x74);
static_assert(offsetof(CLandscapeSurface, blit) == 0x84);
static_assert(offsetof(CLandscapeSurface, graphics) == 0x90);
static_assert(offsetof(CLandscapeSurface, table94) == 0x94);
static_assert(offsetof(CLandscapeSurface, table9c) == 0x9c);
static_assert(offsetof(CLandscapeSurface, colours) == 0xa0);
static_assert(offsetof(CLandscapeSurface, tableA4) == 0xa4);
static_assert(sizeof(CLandscapeSurface) == 0xa8);

// DirectX::CDirectSound (vtable 0x65ceb8): the
// DirectSound object. Its constructor registers it in g_directSound
// (0x7e8c0c), which the buffers use to create themselves.
struct CDirectSound {
    std::uint32_t vtable;  // +0x00
    void* sound;           // +0x04 IDirectSound* (0 until Connect)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Connect(const void* device);
    void* Construct();
    std::uint32_t DSDuplicateSoundBuffer(void* original, void** copy);
    void* DeletingDestroy(std::uint32_t flags);
    std::uint32_t Destroy();
    std::uint32_t Disconnect();
    std::uint32_t RestoreIfActive();
    // </generated methods>
};
static_assert(sizeof(CDirectSound) == 8);

// DirectX::CDirectSoundBuffer (vtable 0x65cecc) and its subclasses
// CPrimaryBuffer (0x65cee0), CSecondaryBuffer (0x65cef4) and
// CSoundEffectBuffer (0x65cf38, + the owning effect at +0x0c).
struct CDirectSoundBuffer {
    std::uint32_t vtable;       // +0x00
    void* buffer;               // +0x04 IDirectSoundBuffer* (0 until created)
    std::uint32_t createFlags;  // +0x08 DSBCAPS flags or'ed into the buffer description

    // <generated methods: python tools/class_methods.py gen>
    void* Assign(const void* other);
    std::int32_t CheckResult(std::int32_t hr, const char* where);
    void* Construct();
    void* CopyConstruct(const void* other);
    void* DSCreateSoundBuffer(void* desc);
    std::uint32_t DSGetStatus();
    std::int32_t DSGetVolume(std::int32_t* volume);
    std::uint32_t DSRestore();
    void* DeletingDestroy(std::uint32_t flags);
    std::uint32_t Destroy();
    std::uint32_t Release();
    std::uint32_t RestoreAll();
    std::uint32_t SetCreateFlags(std::uint32_t flags);
    // </generated methods>
};
static_assert(sizeof(CDirectSoundBuffer) == 12);

struct CSoundEffectBuffer {
    CDirectSoundBuffer base;  // +0x00
    void* effect;             // +0x0c the DirectX::CSoundEffect this buffer plays
};
static_assert(sizeof(CSoundEffectBuffer) == 0x10);

// DirectX::CDirectPlay (0x10 bytes, vtable 0x65ce3c: 0 the scalar
// deleting destructor): the DirectPlay and DirectPlayLobby interfaces.
struct CDirectPlay {
    std::uint32_t vtable;  // +0x00
    void* play;            // +0x04 IDirectPlay4A (CoCreateInstance or the lobby's connection)
    void* lobby;           // +0x08 IDirectPlayLobby3A
    std::uint32_t version; // +0x0c 4 once DPConnect has created the IDirectPlay4A

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Connect();
    void* Construct();
    std::uint32_t DPConnect();
    std::uint32_t DPDestroyPlayer(std::uint32_t id);
    std::uint32_t DPEnumConnections(std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d);
    std::uint32_t DPGetCaps(std::uint32_t a, std::uint32_t b);
    std::uint32_t DPGetPlayerData(std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d);
    std::uint32_t DPGetSessionDesc(std::uint32_t a, std::uint32_t b);
    std::uint32_t DPInitializeConnection(std::uint32_t a, std::uint32_t b);
    std::uint32_t DPLConnect();
    std::uint32_t DPLConnectApplication(std::uint32_t flags);
    std::uint32_t DPLCreateCompoundAddress(std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d);
    std::uint32_t DPLDisconnect();
    std::uint32_t DPLGetConnectionSettings(std::uint32_t a, std::uint32_t b, std::uint32_t c);
    std::uint32_t DPLSetConnectionSettings(std::uint32_t a, std::uint32_t b, std::uint32_t c);
    std::uint32_t DPSetPlayerData(std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d);
    std::uint32_t DPSetSessionDesc(std::uint32_t a, std::uint32_t b);
    std::uint32_t Destroy();
    std::uint32_t Disconnect();
    s3re::watcom::VectorBase* GetPlayers(s3re::watcom::VectorBase* result, const void* runningSession);
    // </generated methods>
};
static_assert(sizeof(CDirectPlay) == 0x10);

// DirectX::CPlayer (a network player record, 0x2c bytes; vtable 0x65ce44:
// 0 scalar deleting destructor, 1 Clear, 2 GetPlayerData).
struct CPlayer {
    std::uint32_t vtable;     // +0x00
    CDirectPlay* directPlay;  // +0x04 the session's DirectPlay object
    std::uint32_t id;         // +0x08 the DirectPlay player id (DPID; 0: none)
    msvc6::String name0c;     // +0x0c probably the player name
    msvc6::String name1c;     // +0x1c probably the computer name

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Clear();
    void* ConstructDefault();
    std::uint32_t Destroy();
    std::uint32_t Equals(const void* other);
    std::uint32_t GetDirectPlayVersion();
    std::uint32_t GetName();
    std::uint32_t GetPlayerData(std::uint32_t data, std::uint32_t size, std::uint32_t flags);
    std::uint32_t Less(const void* other);
    std::uint32_t SetDirectPlay(std::uint32_t directPlay);
    std::uint32_t SetPlayerData(std::uint32_t data, std::uint32_t size, std::uint32_t flags);
    // </generated methods>
};
static_assert(sizeof(CPlayer) == 0x2c);
static_assert(offsetof(CPlayer, name0c) == 0x0c);
static_assert(offsetof(CPlayer, name1c) == 0x1c);

// LobbyClient::priv::CLobbyServer (0x20 bytes, no vtable; RTTI name from
// the Watcom container it sits in): two strings, ordered by +0x10 first
// (operator< 0x5c4830). What they hold is not known yet.
struct CLobbyServer {
    msvc6::String first;   // +0x00
    msvc6::String second;  // +0x10 the sort key (GetSecond 0x5c4820)

    // <generated methods: python tools/class_methods.py gen>
    void* Construct();
    void* ConstructFrom(const s3re::msvc6::String* first, const s3re::msvc6::String* second);
    std::uint32_t Destroy();
    std::uint32_t GetSecond();
    std::uint32_t Less(const void* other);
    // </generated methods>
};
static_assert(sizeof(CLobbyServer) == 0x20);

// Network session description (DirectX\netsession.cpp; constructors
// 0x5bb040 and 0x5bb0b0): a copy of DirectPlay's DPSESSIONDESC2 (80 bytes,
// copied as dwords) and the session name as a string.
struct SessionDesc {
    std::uint32_t desc[0x0c];   // +0x00 DPSESSIONDESC2 up to the name (dwSize first)
    const char* sessionName;    // +0x30 lpszSessionNameA
    std::uint32_t descTail[7];  // +0x34 the rest of the DPSESSIONDESC2
    msvc6::String name;         // +0x50
};
static_assert(offsetof(SessionDesc, sessionName) == 0x30);
static_assert(offsetof(SessionDesc, name) == 0x50);

// ---------------------------------------------------------------------------
// Lobby protocol (Dirk\protocol.cpp)
// ---------------------------------------------------------------------------

// Lobby::CMemoryBlock (0x10 bytes): a growable byte buffer.
struct CMemoryBlock {
    std::uint32_t vtable;    // +0x00
    std::uint8_t* data;      // +0x04 (operator new)
    std::uint32_t reserved;  // +0x08 the size last reserved (not rounded)
    std::uint32_t used;      // +0x0c

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Append(const void* other);
    std::uint32_t AppendBytes(const void* p, std::uint32_t n);
    std::uint32_t Assign(std::uint32_t other);
    std::uint8_t* At(std::uint32_t index);
    std::uint8_t* CheckedAt(std::uint32_t index);
    std::uint32_t Copy(const void* other);
    std::uint32_t Destroy();
    std::uint32_t Equal(const void* other);
    std::uint32_t Reserve(std::uint32_t n);
    std::uint32_t Size();
    // </generated methods>
};
static_assert(sizeof(CMemoryBlock) == 0x10);

// Lobby::CLMGeneric: a protocol message (its bytes, the first dword is the
// header).
struct CLMGeneric {
    std::uint32_t vtable;  // +0x00
    CMemoryBlock block;    // +0x04

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Construct(std::uint32_t id);
    std::uint32_t ConstructEmpty();
    std::uint32_t ConstructFromData(const void* data, std::uint32_t size, std::int32_t maxSize);
    std::uint32_t CopyConstruct(std::uint32_t other);
    std::uint32_t Destroy();
    std::uint32_t Equal(const void* other);
    std::uint32_t GetDwordPayload();
    std::uint32_t* GetHeader(std::uint32_t* out);
    std::uint32_t GetId();
    std::uint32_t GetSize();
    std::uint32_t Read(void* out, std::uint32_t n, std::int32_t* offset);
    std::uint32_t ReadDword(std::int32_t* offset);
    s3re::watcom::VectorBase* ReadDwordList(s3re::watcom::VectorBase* result);
    s3re::msvc6::String* ReadString(s3re::msvc6::String* result, std::int32_t* offset);
    s3re::watcom::VectorBase* ReadTextList(s3re::watcom::VectorBase* result, std::uint32_t* cursor);
    std::uint32_t ScalarDeletingDestructor(std::uint32_t flags);
    std::uint32_t SetHeader(std::uint32_t header);
    std::uint32_t Write(const void* p, std::uint32_t n);
    std::uint32_t WriteDword(std::uint32_t value);
    std::uint32_t WriteString(const s3re::msvc6::String* s);
    // </generated methods>
};
static_assert(sizeof(CLMGeneric) == 0x14);

// Lobby::CLMMessageBlock: a block of protocol messages (their bytes one
// after the other) waiting to be sent, with its resend state
// (net/protocol_messages.cpp).
struct CLMMessageBlock {
    std::uint32_t vtable;      // +0x00
    CMemoryBlock block;        // +0x04
    std::uint32_t key;         // +0x14 the constructors' first argument (meaning unknown)
    std::uint32_t firstSent;   // +0x18 a time (ms): set with +0x1c by 0x6017b0
    std::uint32_t resendAt;    // +0x1c the time of the next resend
    std::int32_t resends;      // +0x20 resends so far (stops counting at 4)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t AppendMessage(const void* message);
    std::uint32_t AppendMessageId(std::uint32_t id);
    std::uint32_t Assign(const void* other);
    std::uint32_t Clear();
    std::uint32_t Construct(std::uint32_t key, std::uint32_t messageId);
    std::uint32_t ConstructFromBytes(std::uint32_t key, const void* p, std::uint32_t n);
    std::uint32_t Copy(std::uint32_t other);
    std::uint32_t Destroy();
    std::uint32_t FirstMessageId();
    s3re::watcom::VectorBase* GetMessages(s3re::watcom::VectorBase* result);
    std::uint32_t* GetResendAt(std::uint32_t* out);
    std::uint32_t ScalarDeletingDestructor(std::uint32_t flags);
    std::uint32_t ScheduleResend(std::uint32_t now);
    std::uint32_t SetSent(std::uint32_t time);
    // </generated methods>
};
static_assert(offsetof(CLMMessageBlock, key) == 0x14);
static_assert(offsetof(CLMMessageBlock, resends) == 0x20);
static_assert(sizeof(CLMMessageBlock) == 0x24);

// Lobby::priv::CPlayerIndex.
struct CPlayerIndex {
    std::uint32_t vtable;  // +0x00
    std::uint32_t index;   // +0x04
    std::uint32_t unk08;   // +0x08
};

// An unidentified lobby class (Dirk\lobbyclient.cpp, Dirk\protocol.cpp)
// with an id at +4: Lobby_EqualField4 (0x606ac0) compares two ids,
// Lobby_HasField4 (0x5da3a0) tests for one, and its assignment 0x5db590
// copies the id, two strings, a byte +0x28, a dword +0x2c and a container
// at +0x9c (0x451120 calls all three on the same object).
struct LobbyIdObject {
    std::uint32_t unk00;   // +0x00 probably the vtable
    std::uint32_t id;      // +0x04
    msvc6::String unk08;   // +0x08
    msvc6::String unk18;   // +0x18
};
static_assert(offsetof(LobbyIdObject, id) == 0x04);
static_assert(offsetof(LobbyIdObject, unk18) == 0x18);

// ---------------------------------------------------------------------------
// Strings of 16-bit characters (the UI's wide string; same shape as
// msvc6::String)
// ---------------------------------------------------------------------------

struct WideString {
    std::uint8_t allocator;  // +0x00
    std::uint8_t pad01[3];
    std::uint16_t* ptr;      // +0x04 characters; the byte before them is a reference count
    std::uint32_t len;       // +0x08
    std::uint32_t res;       // +0x0c
};
static_assert(sizeof(WideString) == 0x10);
static_assert(offsetof(WideString, ptr) == 0x04);

#pragma pack(pop)

// Win32::CTimer (0x30 bytes, Win32\Synchronize.cpp; console-r10,
// win32_timer.cpp): a CWaitable whose handle is a waitable timer, or, where
// Windows has none, a multimedia timer that sets an event. The function
// pointers are Kernel32's, looked up by the constructor.
struct CTimer {
    std::uint32_t vtable;                 // +0x00 0x65d6e4
    CWin32Handle handle;                  // +0x04 vtable 0x65d6d8, the timer handle at +8
    std::uint32_t waiters;                // +0x10 (CWaitable's) a list ~CWin32Waitable deletes (0: none)
    std::uint32_t resolution;             // +0x14 the constructor's argument: timeBeginPeriod's (multimedia timers)
    std::uint32_t timer_id;               // +0x18 timeSetEvent's id, 0 when stopped
    std::uint32_t event;                  // +0x1c the Win32::CEvent the multimedia timer sets
    std::uint32_t create_waitable_timer;  // +0x20 CreateWaitableTimerA, or 0 (then multimedia timers)
    std::uint32_t open_waitable_timer;    // +0x24 OpenWaitableTimerA
    std::uint32_t set_waitable_timer;     // +0x28 SetWaitableTimer
    std::uint32_t cancel_waitable_timer;  // +0x2c CancelWaitableTimer
};
static_assert(sizeof(CTimer) == 0x30);
static_assert(offsetof(CTimer, resolution) == 0x14);
static_assert(offsetof(CTimer, cancel_waitable_timer) == 0x2c);

}  // namespace s3re::game::framework

#include "game/framework/surface_methods.h"
#include "game/net/lobby_generic_message_methods.h"
#include "game/net/lobby_message_block_methods.h"
#include "game/framework/registry_key_methods.h"
#include "game/framework/game_drawer_methods.h"
#include "game/framework/directplay_player_methods.h"
#include "game/framework/sound_buffer_methods.h"
#include "game/framework/directdraw_methods.h"
#include "game/framework/directplay_methods.h"
#include "game/framework/memory_block_methods.h"
#include "game/framework/file_mapping_methods.h"
#include "game/framework/lobby_server_methods.h"
#include "game/framework/directsound_methods.h"
#include "game/framework/offscreen_surface_methods.h"
#include "game/framework/critical_section_methods.h"
#include "game/framework/lock_methods.h"
#include "game/framework/win32_handle_methods.h"
#include "game/framework/waitable_methods.h"
#include "game/framework/event_methods.h"
#include "game/framework/thread_methods.h"

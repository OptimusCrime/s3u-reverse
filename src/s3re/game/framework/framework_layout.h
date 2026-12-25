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

#include "game/graphics/direct_draw.h"
#include "game/class_types.h"
#include "game/framework/directdraw_device_layout.h"
#include "game/framework/exceptions.h"
#include "game/framework/surface_copy.h"
#include "game/framework/thread_layout.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "msvc6/virtual_class.h"
#include "system/handles.h"
#include "system/windowing.h"
#include "watcom/value_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

// ---------------------------------------------------------------------------
// Win32 framework (Win32\Classes.cpp and neighbours)
// ---------------------------------------------------------------------------

// Win32::CFile (vtable 0x65d9b8, 0xc bytes, Win32\Mapping.cpp): a
// CWin32Handle whose handle is a file (CreateFileA). Members:
// win32_mapping.cpp.

// The views of a Win32::CFileMapping (vtable 0x65d9d0, slot 3 =
// WCOrderedVectorBase::base_find_from 0x499da0). The mapping's constructor
// turns all of the container's exceptions on (0x7f; never read by the
// mapping code).
using ViewVector = watcom::WCValOrderedVector<void*>;
static_assert(sizeof(void*) != 4 || sizeof(ViewVector) == 0x1c);

// Win32::CFileMapping (vtable 0x65d9c4, 0x2c bytes from CGraphicsData's
// operator new): a CWin32Handle holding the mapping object, the CFile it
// maps (owned: Close deletes it) and the list of views mapped from it.
struct CFileMapping : CWin32Handle {
    CFileMapping();                            // 0x61a3a0
    ~CFileMapping() noexcept(false) override;  // 0x61a460; slot 0: 0x61a440
    std::uint32_t Close() override;            // slot 1: 0x61a7a0 (deletes the file too; EAX: not used)

    CFile* file;                // +0x0c the file or null (a mapping of the paging file)
    msvc6::ObjectBytes<ViewVector> views;  // +0x10 addresses returned by MapView

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CFileMapping* Construct();
    void* Create(s3re::game::framework::CFile* file, void* security, std::uint32_t protect, std::uint32_t sizeHigh, std::uint32_t sizeLow, const char* name);
    s3re::game::framework::CFileMapping* DeletingDestroy(std::uint32_t flags);
    void Destroy();
    std::uint8_t* MapView(std::uint32_t access, std::uint32_t offsetHigh, std::uint32_t offsetLow, std::uint32_t size);
    std::uint32_t UnmapView(std::uint8_t* view);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CFileMapping, file) == 0x0c);
static_assert(sizeof(void*) != 4 || offsetof(CFileMapping, views) == 0x10);
static_assert(sizeof(void*) != 4 || sizeof(CFileMapping) == 0x2c);

// Win32::CWindowBase and the main windows derived from it (win32_windows.cpp,
// win32_app_members.cpp, directx_gamebase.cpp; vtables: re/classes.json).
struct CWindowBase : CObject {
    CWindowBase();                            // 0x60f960
    ~CWindowBase() noexcept(false) override;  // 0x60f9a0; slot 0: 0x60f980

    WindowHandle window;           // +0x04 the window handle

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CWindowBase* Construct();
    void Destroy();
    void Destructor();
    std::uint32_t QueueMessage(std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam);
    void Show();
    s3re::WindowHandle GetHandle() const;
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CWindowBase, window) == 0x04);
static_assert(sizeof(void*) != 4 || sizeof(CWindowBase) == 0x08);

// Win32::CWindow: an ordinary window.
struct CWindow : CWindowBase {
    CWindow();                            // 0x60fe50
    ~CWindow() noexcept(false) override;  // 0x60fe90; slot 0: 0x60fe70
    virtual void Create(const msvc6::String* title);             // slot 1: 0x60fea0 (EAX, the window, is not used)
    virtual WindowClass* GetWindowClass(WindowClass* result);        // slot 2: 0x60ffa0
    virtual std::uintptr_t WindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam);  // slot 3: 0x610020

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CWindow* Construct();
    s3re::SystemWindow* CreateEx(const void* createStruct);
    void Destructor();
    // </generated methods>
};

// Win32::CMainWindow: closing it ends the program.
struct CMainWindow : CWindow {
    CMainWindow();                                      // 0x6100a0
    ~CMainWindow() noexcept(false) override = default;  // slot 0: 0x5b8fe0 (calls ~CWindow through the jump 0x6100c0)
    std::uintptr_t WindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) override;  // slot 3: 0x6100e0
    virtual std::uint32_t OnDestroy(SystemWindow* hwnd);      // slot 4: 0x6100d0

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CMainWindow* Construct();
    // </generated methods>
};

// DirectX::CDirectXMainWindow: tells the application when it is activated.
struct CDirectXMainWindow : CMainWindow {
    CDirectXMainWindow();                                      // 0x5b8fc0
    ~CDirectXMainWindow() noexcept(false) override = default;  // slot 0: 0x5b8fe0 (CMainWindow's)
    std::uintptr_t WindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) override;  // slot 3: 0x5b9020
    virtual std::uint32_t OnActivateApp(SystemWindow* hwnd, std::uint32_t activate, std::uint32_t threadId);  // slot 5: 0x5b9000

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CDirectXMainWindow* Construct();
    // </generated methods>
};

// DirectX::CGameMainWindow: a topmost window over the whole screen.
struct CGameMainWindow : CDirectXMainWindow {
    CGameMainWindow();                            // 0x5b5cf0
    ~CGameMainWindow() noexcept(false) override;  // 0x5b5d30; slot 0: 0x5b5d10
    void Create(const msvc6::String* title) override;  // slot 1: 0x5b5d50
    std::uintptr_t WindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) override;  // slot 3: 0x5b5ea0
    virtual std::uint32_t OnClose(SystemWindow* hwnd);  // slot 6: 0x5b5dc0
    // WM_ERASEBKGND: 1, the background is never erased.
    virtual std::uint32_t OnEraseBackground(SystemWindow* /*hwnd*/, std::uint32_t /*dc*/) { return 1; }  // slot 7: 0x5b5de0
    virtual std::uint32_t OnPaint(SystemWindow* hwnd);  // slot 8: 0x5b5df0
    virtual std::uint32_t OnSetCursor(SystemWindow* hwnd, std::uint32_t cursorWindow, std::uint32_t hitTest, std::uint32_t message);  // slot 9: 0x5b5e20
    virtual std::uint32_t OnSysCommand(SystemWindow* hwnd, std::uint32_t command, std::uint32_t x, std::uint32_t y);  // slot 10: 0x5b5e50

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CGameMainWindow* Construct();
    void Destructor();
    // </generated methods>
};
static_assert(sizeof(CGameMainWindow) == sizeof(CWindowBase));

// Win32::CRegistryKey (vtable 0x65d98c: slot 0 only).
struct CRegistryKey {
    CRegistryKey();                                // 0x616430: no key open
    CRegistryKey(const CRegistryKey& other);       // 0x616460: its own handle to the same key
    virtual ~CRegistryKey() noexcept(false);       // slot 0 (0x616440); 0x616490: closes the key
    CRegistryKey& operator=(const CRegistryKey&) = delete;  // (Assign, 0x618260)
    S3RE_GAME_HEAP_OPERATORS

    // (the vptr)          // +0x00
    RegistryKeyHandle key;              // +0x04 the HKEY (null: none open)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CRegistryKey* Assign(const s3re::game::framework::CRegistryKey* other);
    std::uint32_t Close();
    s3re::game::framework::CRegistryKey* Construct();
    s3re::game::framework::CRegistryKey* Copy(const s3re::game::framework::CRegistryKey* other);
    std::uint32_t* Create(s3re::RegistryKeyHandle parent, const char* subKey, const char* keyClass, std::uint32_t options, std::uint32_t sam, const void* security, std::uint32_t* disposition);
    std::uint32_t DeleteSubKey(const char* subKey);
    void Destroy();
    std::uint32_t EnumKey(std::uint32_t index, char* name, std::uint32_t* nameLength, char* keyClass, std::uint32_t* classLength, void* lastWrite);
    std::uint32_t EnumValue(std::uint32_t index, char* name, std::uint32_t* nameLength, std::uint32_t* type, void* data, std::uint32_t* dataSize);
    s3re::game::framework::CRegistryKey* GetSubKey(s3re::game::framework::CRegistryKey* result, std::uint32_t index);
    std::uint32_t GetSubKeyCount();
    std::uint32_t GetValueCount();
    s3re::game::framework::CRegistryValueInfo* GetValueInfo(s3re::game::framework::CRegistryValueInfo* result, std::uint32_t index);
    std::uint32_t Open(s3re::RegistryKeyHandle parent, const char* subKey, std::uint32_t sam);
    std::uint32_t QueryDword(const s3re::msvc6::String* name);
    std::uint32_t QueryInfo(char* keyClass, std::uint32_t* classLength, std::uint32_t* subKeys, std::uint32_t* maxSubKeyLength, std::uint32_t* maxClassLength, std::uint32_t* values, std::uint32_t* maxValueNameLength, std::uint32_t* maxValueLength, std::uint32_t* securityDescriptorSize, void* lastWrite);
    s3re::msvc6::String* QueryString(s3re::msvc6::String* result, const s3re::msvc6::String* name);
    std::uint32_t QueryValue(const char* name, std::uint32_t* type, void* data, std::uint32_t* dataSize);
    std::uint32_t SetDword(const s3re::msvc6::String* name, std::uint32_t value);
    std::uint32_t SetValue(const char* name, std::uint32_t type, const void* data, std::uint32_t size);
    std::uint32_t ValueExists(const char* name);
    s3re::RegistryKeyHandle GetHandle() const;
    // </generated methods>
};

static_assert(sizeof(void*) != 4 || offsetof(CRegistryKey, key) == 0x04);
static_assert(sizeof(void*) != 4 || sizeof(CRegistryKey) == 0x08);

// Win32::CRegistryValueInfo (vtable 0x65d984: slot 0 only): a registry
// value's name and a number.
struct CRegistryValueInfo {
    // `allocator`: the name's allocator byte (0x6161e0; the copy GetValueInfo
    // 0x617350 returns).
    CRegistryValueInfo(const msvc6::String& valueName, std::uint32_t valueType, std::uint8_t allocator);
    CRegistryValueInfo(const CRegistryValueInfo&) = delete;
    CRegistryValueInfo& operator=(const CRegistryValueInfo&) = delete;
    virtual ~CRegistryValueInfo() noexcept(false);  // slot 0 (0x616300); 0x616320
    S3RE_GAME_HEAP_OPERATORS

    // (the vptr)          // +0x00
    msvc6::String name;    // +0x04
    std::uint32_t value;   // +0x14 probably the value's type or size
};
static_assert(sizeof(void*) != 4 || sizeof(CRegistryValueInfo) == 0x18);
static_assert(sizeof(void*) != 4 || offsetof(CRegistryValueInfo, name) == 0x04);
static_assert(sizeof(void*) != 4 || offsetof(CRegistryValueInfo, value) == 0x14);

// ---------------------------------------------------------------------------
// DirectX wrappers (DirectX\*.cpp)
// ---------------------------------------------------------------------------

// Any COM object (e.g. an IDirectDrawSurface) as raw memory: its first
// dword points at its method table. Used to build fake interfaces in tests.
struct ComObject {
    void* const* vtable;  // +0x00
};
static_assert(sizeof(void*) != 4 || sizeof(ComObject) == 4);

// DirectX::CSimpleSurface (vtable 0x65cda0, one slot: the deleting
// destructor). RTTI bases: DirectX::CDirectDrawErrorHandler (empty, no
// vtable: left out) and Win32::CObject (re/classes.json). The wrapper of
// one IDirectDrawSurface: DDLock / Lock / DDBlt / DDBltFast / CheckResult /
// DDGetBltStatus / GetInterface / SetDirectDraw are its methods (they touch
// only +4..+0x10, and the game calls them on the flip chain's back buffer,
// a bare 0x14-byte CSimpleSurface from CFlipSurface::GetBackBuffer
// 0x5bf670; re/structs.md "DirectX surfaces").
struct CSimpleSurface : CObject {
    CSimpleSurface();  // 0x5befb0 (leaves `version` alone)
    CSimpleSurface(CDirectDraw* directDraw, ddraw::Surface* created, ddraw::Surface* drawing,
                   std::uint32_t interfaceVersion);  // 0x5befe0
    // No destructor of its own: slot 0 is a deleting destructor that calls
    // ~CObject (0x5b9e20, folded with other classes').
    // vtable +0x00 (CObject's)
    ddraw::Surface* createdInterface;  // +0x04 the IDirectDrawSurface (QueryInterface'd to IDirectDrawSurface3 when
                             //       available) the surface was created with (released by Release)
    ddraw::Surface* surface;           // +0x08 the interface Blt/BltFast/Lock/GetSurfaceDesc use: = +0x04
                             //       (UseOwnInterfaceForDrawing 0x5bf2a0), or a flip chain's back buffer
    CDirectDraw* owner;             // +0x0c the DirectX::CDirectDraw (SetDirectDraw 0x5bf2b0); its slot 3
                             //       restores lost surfaces, its DDCreateSurface creates this one
    std::uint32_t version;   // +0x10 interface version (1 or 3, DDCreateSurface); masks the DDLOCK flags

    // <generated methods: python tools/class_methods.py gen>
    std::int32_t CheckResult(std::int32_t hr, const char* where);
    s3re::game::framework::CSimpleSurface* Construct();
    s3re::game::framework::CSimpleSurface* Construct4(s3re::game::framework::CDirectDraw* a, s3re::game::ddraw::Surface* b, s3re::game::ddraw::Surface* c, std::uint32_t d);
    std::uint32_t DDBlt(const s3re::PixelRect* dst, s3re::game::framework::CSimpleSurface* src, const s3re::PixelRect* srcRect, std::uint32_t flags, void* fx);
    std::uint32_t DDBltFast(std::uint32_t x, std::uint32_t y, s3re::game::framework::CSimpleSurface* src, const s3re::PixelRect* srcRect, std::uint32_t flags);
    std::int32_t DDGetBltStatus(std::uint32_t flags);
    std::int32_t DDLock(void* rect, s3re::game::ddraw::SurfaceDesc* desc, std::uint32_t flags, void* event);
    s3re::game::ddraw::Surface* GetInterface();
    std::uint32_t Lock(void* rect, s3re::game::ddraw::SurfaceDesc* desc, std::uint32_t flags);
    void SetDirectDraw(s3re::game::framework::CDirectDraw* owner);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CSimpleSurface) == 0x14);
static_assert(sizeof(void*) != 4 || offsetof(CSimpleSurface, owner) == 0x0c);
static_assert(sizeof(void*) != 4 || offsetof(CSimpleSurface, version) == 0x10);

// DirectX::CSurface, derived from CSimpleSurface (vtable 0x65cda8).
struct CSurface : CSimpleSurface {
    // 0x5bf200. The argument has a value only as a virtual base (msvc6/virtual_base.h).
    explicit CSurface(msvc6::FromMostDerived = {});
    virtual ~CSurface() noexcept(false);     // 0x5bf240; slot 0: 0x5bf220
    virtual std::uint32_t Release();         // slot 1: 0x5bf2c0
    virtual std::uint32_t RestoreIfLost();   // slot 2: 0x5bf390

    std::uint32_t caps;           // +0x14 extra DDSCAPS bits (SetCaps 0x5bf3d0), or-ed in by every Create
    std::uint32_t pixelFormat[8]; // +0x18 DDPIXELFORMAT (SetPixelFormat 0x5bf3e0); dwSize ([0]) 0 = none
    std::int32_t rect[4];         // +0x38 RECT 0, 0, width, height (DDGetSurfaceDesc 0x5bf310)
    std::uint32_t unk48;          // +0x48 zeroed by the constructor (unknown)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CSurface* Construct();
    std::int32_t DDGetDC(s3re::game::ddraw::DeviceContext* dcOut);
    std::uint32_t DDGetSurfaceDesc();
    std::int32_t DDRestore();
    s3re::game::framework::CSurface* DeletingDestroy(std::uint32_t flags);
    void Destroy();
    void ReleaseDC(s3re::game::ddraw::DeviceContext dc);
    void SetCaps(std::uint32_t caps);
    void SetPixelFormat(const void* format);
    void UseOwnInterfaceForDrawing();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CSurface, caps) == 0x14);
static_assert(sizeof(void*) != 4 || offsetof(CSurface, pixelFormat) == 0x18);
static_assert(sizeof(void*) != 4 || offsetof(CSurface, rect) == 0x38);
static_assert(sizeof(void*) != 4 || offsetof(CSurface, unk48) == 0x48);
static_assert(sizeof(void*) != 4 || sizeof(CSurface) == 0x4c);

// DirectX::COffscreenSurface (vtable 0x65ce08) and COverlaySurface
// (0x65ce18): a CSurface; the offscreen one adds a flag. Neither has a
// destructor of its own: slot 0 (0x5bfad0, one folded function) calls
// ~CSurface without storing a vtable first.
struct COffscreenSurface : CSurface {
    COffscreenSurface();                              // 0x5bfab0
    std::uint32_t RestoreIfLost() override;           // slot 2: 0x5bfb80

    std::uint32_t contentsValid;  // +0x4c 1 after Create, 0 after a restore (the owner must redraw it)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::COffscreenSurface* Construct();
    void Create(std::uint32_t width, std::uint32_t height);
    s3re::game::framework::COffscreenSurface* DeletingDestroy(std::uint32_t flags);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(COffscreenSurface) == 0x50);

struct COverlaySurface : CSurface {
    COverlaySurface();  // 0x5bfba0

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::COverlaySurface* Construct();
    void Create(std::uint32_t width, std::uint32_t height);
    std::uint32_t DDUpdateOverlay(void* sourceRect, s3re::game::framework::CSurface* destination, void* destinationRect, std::uint32_t flags, void* fx);
    std::uint32_t Hide(s3re::game::framework::CSurface* destination);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(COverlaySurface) == 0x4c);

// The surface classes with a virtual CSurface base (Ddraw.cpp): each part
// starts with its vbptr; the CSurface follows the parts. Their functions in
// S3.EXE take the hidden "most derived" argument (msvc6/virtual_base.h).
// DirectX::CPrimarySurface: the screen (vbptr, CSurface at +4).
struct CPrimarySurface : virtual CSurface {
    CPrimarySurface();  // 0x5bf790
    // No destructor of its own (slot 0: 0x5bf7d0).
};
static_assert(sizeof(void*) != 4 || sizeof(CPrimarySurface) == 0x50);
// DirectX::CFlipSurface: a flip chain (CSurface at +0x10).
struct CFlipSurface : virtual CSurface {
    explicit CFlipSurface(std::uint32_t backBuffers);  // 0x5bf5c0
    virtual ~CFlipSurface() noexcept(false);           // 0x5bf640; slot 0: 0x5bf610

    std::uint32_t backBufferCount;   // +0x04 1 or 2 (CPrimaryFlipSurface::Create)
    void* unk08;                     // +0x08 an object deleted (slot 0) by the destructor; never set here
    CSimpleSurface* backBuffer;      // +0x0c made by GetBackBuffer 0x5bf670
};
static_assert(sizeof(void*) != 4 || sizeof(CFlipSurface) == 0x5c);
// DirectX::CPrimaryFlipSurface: the screen as a flip chain (the flip part at
// +4, CSurface at +0x14).
struct CPrimaryFlipSurface : CPrimarySurface, CFlipSurface {
    explicit CPrimaryFlipSurface(std::uint32_t backBuffers);  // 0x5bf890
    // The destructor (0x5bf960, slot 0: 0x5bf930) only runs CFlipSurface's.
};
static_assert(sizeof(void*) != 4 || sizeof(CPrimaryFlipSurface) == 0x60);

// DirectX::CDirectDraw (vtable 0x65cd80): the IDirectDraw2 wrapper; the
// base of DirectX::CGameDrawer and so of CDrawer.
// RTTI bases: DirectX::CDirectDrawErrorHandler (empty, no vtable: left
// out) and Win32::CObject (re/classes.json).
// DirectDrawEnumerate's callback: one DirectDraw driver (0: stop).
using DriverCallback = std::uint32_t __stdcall(const void* guid, const char* description, const char* name,
                                               void* context);

// What DirectDraw calls for every display mode (its description, the drawer).
using EnumModesFn = std::uint32_t(__stdcall*)(const void* desc, void* drawer);

struct CDirectDraw : CObject {
    explicit CDirectDraw(const CDirectDraw* other);  // 0x5bead0; shares other's DirectDraw object if given
    virtual ~CDirectDraw() noexcept(false);          // 0x5beb30; slot 0: 0x5beb10
    virtual std::uint32_t Connect(const void* device);                   // slot 1: 0x5bec00
    virtual std::uint32_t Disconnect();                                  // slot 2: 0x5bec50
    virtual std::uint32_t RestoreLostSurfaces();                         // slot 3: 0x5bee30
    virtual std::uint32_t RestoreSurfaces();                             // slot 4: 0x59f200 (does nothing)
    virtual void ReleaseSurfaces(std::uint32_t keepGraphics);   // slot 5: 0x582530 (does nothing; no caller reads the overrides' EAX)
    virtual std::uint32_t ReleasePalettes(std::uint32_t unused);         // slot 6: 0x582530 (does nothing)

    // vtable +0x00 (CObject's)
    ddraw::DirectDraw* directDraw;  // +0x04 IDirectDraw2* (Connect; another CDirectDraw's when constructed from one)
    std::uint8_t owns;     // +0x08 1 when it was not constructed from another one (Disconnect releases)
    std::uint8_t pad09[3];

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CDirectDraw* Construct(const s3re::game::framework::CDirectDraw* other);
    std::uint32_t DDCreateSurface(s3re::game::ddraw::SurfaceDesc* desc, s3re::game::ddraw::Surface** out);
    std::uint32_t DDGetCaps(void* driverCaps, void* helCaps);
    std::uint32_t DDGetDisplayMode(s3re::game::ddraw::SurfaceDesc* desc);
    std::uint32_t DDRestoreDisplayMode();
    std::uint32_t DDWaitForVerticalBlank(std::uint32_t flags, void* event);
    s3re::game::framework::CDirectDraw* DeletingDestroy(std::uint32_t flags);
    void Destroy();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CDirectDraw, owns) == 8);
static_assert(sizeof(void*) != 4 || sizeof(CDirectDraw) == 0x0c);

// CGameDrawer's devices and display modes.
using DeviceVector = watcom::WCValOrderedVector<DirectDrawDevice>;
using ModeVector = watcom::WCValOrderedVector<ddraw::SurfaceDesc>;

// DirectX::CGameDrawer (vtable 0x65ca7c): the CDirectDraw the game draws
// with (CDrawer derives from it); registered in g_drawer.
struct CGameDrawer : CDirectDraw {
    explicit CGameDrawer(const CDirectDraw* other);  // 0x5b6c80; registers itself as g_drawer
    virtual ~CGameDrawer() noexcept(false);          // 0x5b6d70; slot 0: 0x5b6d50
    std::uint32_t Connect(const void* device) override;                      // slot 1: 0x5b6f90
    std::uint32_t Disconnect() override;                                     // slot 2: 0x5b6fc0
    std::uint32_t RestoreSurfaces() override;                                // slot 4: 0x5b72e0
    void ReleaseSurfaces(std::uint32_t keepGraphics) override;      // slot 5: 0x5b7170
    std::uint32_t ReleasePalettes(std::uint32_t unused) override;            // slot 6: 0x5b7390
    virtual std::uint32_t Initialize(void* gameWindow);                      // slot 7: 0x5b6ed0
    virtual std::uint32_t Shutdown();                                        // slot 8: 0x5b6f00
    virtual std::uint32_t CreateOnDevice(void* device);                      // slot 9: 0x5b6f60
    virtual std::uint32_t SetConfiguredDisplayMode() = 0;                    // slot 10
    virtual std::uint32_t CreateSurfaces(std::uint32_t keepGraphics) = 0;    // slot 11

    void* window;                // +0x0c HWND (Initialize)
    watcom::WCPtrSList<CSurface> surfaces;  // +0x10 every surface (restored / released together)
    watcom::WCPtrSList<CPalette> palettes;  // +0x28
    msvc6::ObjectBytes<DeviceVector> devices;  // +0x40 (0x30-byte records)
    msvc6::ObjectBytes<ModeVector> modes;      // +0x5c CDisplayMode (DDSURFACEDESC records)
    CPrimarySurface* primary;    // +0x78 the primary surface (or a CPrimaryFlipSurface)
    std::uint8_t surfacesMade;   // +0x7c 1 while the surfaces exist (cleared by ReleaseSurfaces)

    // <generated methods: python tools/class_methods.py gen>
    void AddSurface(void* surface);
    void* Construct(const s3re::game::framework::CDirectDraw* directDraw);
    void Destroy();
    s3re::game::framework::CSurface* RemoveSurface(void* surface);
    void SetPrimarySurface(s3re::game::framework::CPrimarySurface* primary);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CGameDrawer, surfaces) == 0x10);
static_assert(sizeof(void*) != 4 || offsetof(CGameDrawer, palettes) == 0x28);
static_assert(sizeof(void*) != 4 || offsetof(CGameDrawer, devices) == 0x40);
static_assert(sizeof(void*) != 4 || offsetof(CGameDrawer, modes) == 0x5c);
static_assert(sizeof(void*) != 4 || offsetof(CGameDrawer, primary) == 0x78);
static_assert(sizeof(void*) != 4 || offsetof(CGameDrawer, surfacesMade) == 0x7c);

// DirectX::CPalette (no RTTI vtable): +4 the IDirectDrawPalette. Its vtable
// is a field, so `delete` would not call its destructor (DestructorOf does).
struct CPalette {
    std::uint32_t vtable;  // +0x00
    ddraw::Palette* palette;       // +0x04
};

// CLandscapeSurface (the map's terrain surface, Volker\landscape.cpp), derived
// from DirectX::COffscreenSurface -> CSurface; 0xa8 bytes (operator new at
// 0x42efb0). Constructor 0x54bd30: +0x90 = its argument (CDrawer's
// CGraphicsData), the four tables allocated (sizes below).
struct CLandscapeSurface : COffscreenSurface {
    explicit CLandscapeSurface(gfx::CGraphicsData* graphicsData);  // 0x54bd30
    virtual ~CLandscapeSurface() noexcept(false);                  // 0x54be70; slot 0: 0x54be40
    std::uint32_t RestoreIfLost() override;                        // slot 2: 0x54cbc0 (a jump to the base class's)

    std::int32_t width;        // +0x50 the surface's size in pixels (Create 0x54bec0; 0 after the constructor)
    std::int32_t height;       // +0x54 (rows wrap at height - 40, the band below is never shown)
    std::int32_t view_width;   // +0x58 right - left of Create's rect (+0x74)
    std::int32_t view_height;  // +0x5c bottom - top
    std::int32_t origin_x;     // +0x60 8: the terrain is drawn this many pixels right of the cell grid
    std::int32_t origin_y;     // +0x64 31: and this many down (the highest lift)
    std::int32_t scroll_x;     // +0x68 the view's pixel position in the wrapped surface (set by the
    std::int32_t scroll_y;     // +0x6c  renderer 0x54cbd0, read by BlitVisibleArea 0x54c9d0)
    CSimpleSurface* target;    // +0x70 Create's third argument: the surface the visible area is copied to
    std::int32_t rect[4];      // +0x74 Create's rect (left, top, right, bottom)
    SurfaceCopyFn blit;        // +0x84 the copy routine (SetBlitFunction 0x54c930; 0 after the constructor)
    std::uint32_t unk88;  // +0x88 0 after the constructor
    std::uint32_t unk8c;  // +0x8c 0 after the constructor
    gfx::CGraphicsData* graphics;  // +0x90 (game/graphics/gfx_layout.h)
    void* table94;     // +0x94 new(0x364): per landscape texture 0..216 where its texels start in +0x9c
    void* unk98;       // +0x98 (not freed by the destructor)
    void* table9c;     // +0x9c new(1,000,000): the textures as colour slots, each after a type byte
    void* colours;     // +0xa0 new(0x202): uint16 colour slots 0..256 (Landscape_FindOrAddColour)
    void* tableA4;     // +0xa4 new(0x10000): per colour slot 128 shades of it (uint16 pixels)
};
static_assert(sizeof(void*) != 4 || offsetof(CLandscapeSurface, width) == 0x50);
static_assert(sizeof(void*) != 4 || offsetof(CLandscapeSurface, origin_x) == 0x60);
static_assert(sizeof(void*) != 4 || offsetof(CLandscapeSurface, target) == 0x70);
static_assert(sizeof(void*) != 4 || offsetof(CLandscapeSurface, rect) == 0x74);
static_assert(sizeof(void*) != 4 || offsetof(CLandscapeSurface, blit) == 0x84);
static_assert(sizeof(void*) != 4 || offsetof(CLandscapeSurface, graphics) == 0x90);
static_assert(sizeof(void*) != 4 || offsetof(CLandscapeSurface, table94) == 0x94);
static_assert(sizeof(void*) != 4 || offsetof(CLandscapeSurface, table9c) == 0x9c);
static_assert(sizeof(void*) != 4 || offsetof(CLandscapeSurface, colours) == 0xa0);
static_assert(sizeof(void*) != 4 || offsetof(CLandscapeSurface, tableA4) == 0xa4);
static_assert(sizeof(void*) != 4 || sizeof(CLandscapeSurface) == 0xa8);

// DirectX::CDirectSound (vtable 0x65ceb8): the
// DirectSound object. Its constructor registers it in g_directSound
// (0x7e8c0c), which the buffers use to create themselves. A real C++
// virtual class (docs/virtual_classes_plan.md), as the buffers below. RTTI
// base: DirectX::CDirectSoundErrorHandler (empty, no vtable: left out).
struct CDirectSound {
    CDirectSound();                                // 0x5c1cc0
    CDirectSound(const CDirectSound&) = delete;
    CDirectSound& operator=(const CDirectSound&) = delete;
    virtual ~CDirectSound() noexcept(false);       // slot 0 (0x5c1ce0); 0x5c1d00
    virtual std::uint32_t RestoreIfActive();       // slot 1 (0x5c1dc0)
    virtual void ReleaseBuffers();                 // slot 2 (0x59f200: empty)
    virtual std::uint32_t Restore();               // slot 3 (0x59f200: empty)
    S3RE_GAME_HEAP_OPERATORS

    // (the vptr)          // +0x00
    DirectSound* sound;    // +0x04 (null until Connect)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Connect(const void* device);
    s3re::game::framework::CDirectSound* Construct();
    std::uint32_t DSDuplicateSoundBuffer(s3re::game::framework::DirectSoundBuffer* original, s3re::game::framework::DirectSoundBuffer** copy);
    s3re::game::framework::CDirectSound* DeletingDestroy(std::uint32_t flags);
    void Destroy();
    void Disconnect();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CDirectSound, sound) == 0x04);
static_assert(sizeof(void*) != 4 || sizeof(CDirectSound) == 8);

// DirectX::CDirectSoundBuffer (vtable 0x65cecc) and its subclasses
// CPrimaryBuffer (0x65cee0), CSecondaryBuffer (0x65cef4) and
// CSoundEffectBuffer (0x65cf38, + the owning effect at +0x0c).
struct CDirectSoundBuffer {
    CDirectSoundBuffer();                                             // 0x5c1f70
    // Both share the DirectSound buffer, which gets one more reference.
    CDirectSoundBuffer(const CDirectSoundBuffer& other);              // 0x5c1fb0
    CDirectSoundBuffer& operator=(const CDirectSoundBuffer& other);   // 0x5c2120
    virtual ~CDirectSoundBuffer() noexcept(false);                    // slot 0 (0x5c1f90); 0x5c1fe0
    virtual std::uint32_t Release();                                  // slot 1 (0x5c2030)
    virtual std::uint32_t DSRestore();                                // slot 2 (0x5c2100)
    virtual std::uint32_t RestoreAll();                               // slot 3 (0x5c20f0)
    S3RE_GAME_HEAP_OPERATORS

    // (the vptr)               // +0x00
    DirectSoundBuffer* buffer;  // +0x04 (null until created)
    std::uint32_t createFlags;  // +0x08 DSBCAPS flags or'ed into the buffer description

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CDirectSoundBuffer* Assign(const s3re::game::framework::CDirectSoundBuffer* other);
    std::int32_t CheckResult(std::int32_t hr, const char* where);
    s3re::game::framework::CDirectSoundBuffer* Construct();
    s3re::game::framework::CDirectSoundBuffer* CopyConstruct(const s3re::game::framework::CDirectSoundBuffer* other);
    std::uint32_t DSGetStatus();
    std::int32_t DSGetVolume(std::int32_t* volume);
    s3re::game::framework::CDirectSoundBuffer* DeletingDestroy(std::uint32_t flags);
    void Destroy();
    void SetCreateFlags(std::uint32_t flags);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CDirectSoundBuffer, buffer) == 0x04);
static_assert(sizeof(void*) != 4 || sizeof(CDirectSoundBuffer) == 12);

// The sound card's mixing buffer (its format and the master volume). It and
// CSecondaryBuffer have no destructor of their own (slot 0 is 0x5c21a0 for
// both and for CSoundEffectBuffer: ~CDirectSoundBuffer through a jump).
struct CPrimaryBuffer : CDirectSoundBuffer {
    CPrimaryBuffer();  // 0x5c2180

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CPrimaryBuffer* Construct();
    s3re::game::framework::DirectSoundBuffer* Create();
    s3re::game::framework::CPrimaryBuffer* DeletingDestroy(std::uint32_t flags);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CPrimaryBuffer) == 12);

// One sound's samples.
struct CSecondaryBuffer : CDirectSoundBuffer {
    CSecondaryBuffer();  // 0x5c2200
    CSecondaryBuffer(const CSecondaryBuffer& other);
    CSecondaryBuffer& operator=(const CSecondaryBuffer& other) = default;

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CSecondaryBuffer* Construct();
    s3re::game::framework::DirectSoundBuffer* Create(s3re::game::framework::WaveFormat* format, std::uint32_t bytes);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CSecondaryBuffer) == 12);

struct CSoundEffectBuffer : CSecondaryBuffer {
    explicit CSoundEffectBuffer(CSoundEffect* effect);  // 0x5c28b0
    CSoundEffectBuffer(const CSoundEffectBuffer& other);
    CSoundEffectBuffer& operator=(const CSoundEffectBuffer& other) = default;
    std::uint32_t RestoreAll() override;  // slot 3 (0x5c28e0)

    CSoundEffect* effect;             // +0x0c the DirectX::CSoundEffect this buffer plays

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CSoundEffectBuffer* Construct(s3re::game::framework::CSoundEffect* effect);
    s3re::game::framework::CSoundEffect* DuplicateInto(s3re::game::framework::CSoundEffectBuffer* dest);
    std::uint32_t Restore();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CSoundEffectBuffer, effect) == 0x0c);
static_assert(sizeof(void*) != 4 || sizeof(CSoundEffectBuffer) == 0x10);

}  // namespace s3re::game::framework

namespace s3re::game {
std::uint32_t __fastcall DirectX_CDirectPlay_DPDisconnect(framework::CDirectPlay* self, void* edx);  // framework/directx_sound.cpp
}  // namespace s3re::game

namespace s3re::game::framework {

// DirectX::CDirectPlay (0x10 bytes, vtable 0x65ce3c): the DirectPlay and
// DirectPlayLobby interfaces. A real C++ virtual class
// (docs/virtual_classes_plan.md).
struct CDirectPlay {
    CDirectPlay();                          // 0x5c0700
    CDirectPlay(const CDirectPlay&) = delete;
    CDirectPlay& operator=(const CDirectPlay&) = delete;
    virtual ~CDirectPlay() noexcept(false);  // slot 0 (0x5c0720); 0x5c0740
    S3RE_GAME_HEAP_OPERATORS

    // (the vptr)          // +0x00
    DirectPlay4* play;     // +0x04 IDirectPlay4A (CoCreateInstance or the lobby's connection)
    DirectPlayLobby3* lobby;  // +0x08 IDirectPlayLobby3A
    std::uint32_t version; // +0x0c 4 once DPConnect has created the IDirectPlay4A

    // Releases the IDirectPlay4A. (The linker folded it into
    // CDirectSoundBuffer::Release, the same code: an interface at +4.)
    std::uint32_t DPDisconnect() { return S3RE_CALL(0x005c2030, DirectX_CDirectPlay_DPDisconnect)(this, nullptr); }

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Connect();
    void* Construct();
    std::uint32_t DPConnect();
    std::uint32_t DPDestroyPlayer(std::uint32_t id);
    std::uint32_t DPEnumConnections(const s3re::game::framework::Guid* application, std::uintptr_t callback, s3re::game::framework::CGameNetSession* context, std::uint32_t flags);
    std::uint32_t DPGetCaps(void* caps, std::uint32_t flags);
    std::uint32_t DPGetPlayerData(std::uint32_t player, void* data, std::uint32_t* size, std::uint32_t flags);
    std::uint32_t DPGetSessionDesc(s3re::game::framework::SessionDescription* description, std::uint32_t* size);
    std::uint32_t DPInitializeConnection(const void* connection, std::uint32_t flags);
    std::uint32_t DPLConnect();
    std::uint32_t DPLConnectApplication(std::uint32_t flags);
    std::uint32_t DPLCreateCompoundAddress(const void* elements, std::uint32_t count, void* address, std::uint32_t* size);
    std::uint32_t DPLDisconnect();
    std::uint32_t DPLGetConnectionSettings(std::uint32_t application, void* settings, std::uint32_t* size);
    std::uint32_t DPLSetConnectionSettings(std::uint32_t flags, std::uint32_t application, const void* settings);
    std::uint32_t DPSetPlayerData(std::uint32_t player, const void* data, std::uint32_t size, std::uint32_t flags);
    std::uint32_t DPSetSessionDesc(const s3re::game::framework::SessionDescription* description, std::uint32_t flags);
    void Destroy();
    void Disconnect();
    s3re::watcom::VectorBase* GetPlayers(s3re::watcom::VectorBase* result, s3re::game::framework::CRunningSession* runningSession);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CDirectPlay) == 0x10);

// DirectX::CPlayer (a network player record, 0x2c bytes; vtable 0x65ce44).
// A real C++ virtual class (docs/virtual_classes_plan.md).
struct CPlayer {
    CPlayer();                                        // 0x5c0b50
    // Takes over the two strings (by value in the original, which destroys them).
    CPlayer(std::uint32_t playerId, msvc6::String& playerName, msvc6::String& computerName);  // 0x5c0bb0
    CPlayer(const CPlayer&) = delete;
    CPlayer& operator=(const CPlayer&) = delete;
    virtual ~CPlayer() noexcept(false);               // slot 0 (0x5c0b90); 0x5c0d20
    virtual std::uint32_t Clear();                    // slot 1: 0x5c0ef0
    virtual std::uint32_t GetPlayerData(void* data, std::uint32_t* size, std::uint32_t flags);  // slot 2: 0x5c0f30
    S3RE_GAME_HEAP_OPERATORS

    // (the vptr)             // +0x00
    CDirectPlay* directPlay;  // +0x04 the session's DirectPlay object
    std::uint32_t id;         // +0x08 the DirectPlay player id (DPID; 0: none)
    msvc6::String name0c;     // +0x0c probably the player name
    msvc6::String name1c;     // +0x1c probably the computer name

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CPlayer* ConstructDefault();
    void Destroy();
    std::uint32_t Equals(const s3re::game::framework::CPlayer* other);
    std::uint32_t GetDirectPlayVersion();
    const s3re::msvc6::String* GetName();
    std::uint32_t Less(const s3re::game::framework::CPlayer* other);
    void SetDirectPlay(s3re::game::framework::CDirectPlay* directPlay);
    void SetPlayerData(const void* data, std::uint32_t size, std::uint32_t flags);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CPlayer) == 0x2c);
static_assert(sizeof(void*) != 4 || offsetof(CPlayer, name0c) == 0x0c);
static_assert(sizeof(void*) != 4 || offsetof(CPlayer, name1c) == 0x1c);

}  // namespace s3re::game::framework

namespace s3re::game::lobby {

// CLMLobbyServerList::CServerData: a lobby server the list offers
// (GetServers 0x5e1710 fills a vector of them). LobbyClient::CLobbyServer,
// the element of a second vector (0x5e0cc0, 0x5e1460, 0x5e0ea0; made from
// two strings by 0x5c46e0 in GetLobbyServer), has the same layout and the
// vectors' code is byte-identical, so our shared code uses this struct for
// both.
struct ServerData {
    msvc6::String name;     // +0x00 (probably the server's name)
    msvc6::String address;  // +0x10 (probably its address)
};
static_assert(sizeof(void*) != 4 || sizeof(ServerData) == 0x20);

}  // namespace s3re::game::lobby

namespace s3re::game::framework {

// LobbyClient::priv::CLobbyServer (0x20 bytes, no vtable; RTTI name from
// the Watcom container it sits in): two strings, ordered by +0x10 first
// (operator< 0x5c4830). What they hold is not known yet.
// (A CServerData sorted by its address: GetSecond 0x5c4820.)
struct CLobbyServer : lobby::ServerData {
    // <generated methods: python tools/class_methods.py gen>
    void* Construct();
    s3re::game::framework::CLobbyServer* ConstructFrom(const s3re::msvc6::String* first, const s3re::msvc6::String* second);
    void Destroy();
    s3re::msvc6::String* GetSecond();
    std::uint32_t Less(const s3re::game::framework::CLobbyServer* other);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CLobbyServer) == 0x20);

// ---------------------------------------------------------------------------
// Lobby protocol (Dirk\protocol.cpp)
// ---------------------------------------------------------------------------

// Lobby::CMemoryBlock (0x10 bytes): a growable byte buffer. A real C++
// virtual class (docs/virtual_classes_plan.md).
struct CMemoryBlock {
    CMemoryBlock();                                   // 0x600e00
    CMemoryBlock(const CMemoryBlock& other);          // 0x600e40
    CMemoryBlock& operator=(const CMemoryBlock&) = delete;  // Assign 0x600e80
    virtual ~CMemoryBlock() noexcept(false);          // slot 0 (0x600e20); 0x600e70
    S3RE_GAME_HEAP_OPERATORS
    // (the vptr)            // +0x00
    std::uint8_t* data;      // +0x04 (operator new)
    std::uint32_t reserved;  // +0x08 the size last reserved (not rounded)
    std::uint32_t used;      // +0x0c

    // <generated methods: python tools/class_methods.py gen>
    void Append(const s3re::game::framework::CMemoryBlock* other);
    std::uint32_t AppendBytes(const void* p, std::uint32_t n);
    s3re::game::framework::CMemoryBlock* Assign(const s3re::game::framework::CMemoryBlock* other);
    std::uint8_t* At(std::uint32_t index);
    std::uint8_t* CheckedAt(std::uint32_t index);
    s3re::game::framework::CMemoryBlock* Copy(const s3re::game::framework::CMemoryBlock* other);
    void Destroy();
    std::uint32_t Equal(const s3re::game::framework::CMemoryBlock* other);
    std::uint32_t Reserve(std::uint32_t n);
    std::uint32_t Size();
    std::uint8_t* GetData() const;
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CMemoryBlock) == 0x10);

// Lobby::CLMGeneric: a protocol message (its bytes, the first dword is the
// header). The message classes derive from it (game/net/lobby_message_classes.h).
// `block` is built and destroyed through its hooked functions, which the
// tests observe.
struct CLMGeneric {
    CLMGeneric();                                     // 0x601e40
    explicit CLMGeneric(std::uint32_t id);            // 0x601e80
    CLMGeneric(const void* data, std::uint32_t size, std::int32_t maxSize);  // 0x601ef0
    CLMGeneric(const CLMGeneric& other);              // 0x6045a0
    // An object whose `block` is built already (the original's inlined
    // copies build the block first and store the vtable last).
    struct BlockIsBuilt {};
    explicit CLMGeneric(BlockIsBuilt);
    CLMGeneric& operator=(const CLMGeneric&) = delete;  // (inlined: the block's Assign)
    virtual ~CLMGeneric() noexcept(false);            // slot 0 (0x601e60, the messages' 0x49cb50); 0x602190
    S3RE_GAME_HEAP_OPERATORS
    // (the vptr)                             // +0x00
    msvc6::ObjectBytes<CMemoryBlock> block;  // +0x04

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CLMGeneric* Construct(std::uint32_t id);
    s3re::game::framework::CLMGeneric* ConstructEmpty();
    s3re::game::framework::CLMGeneric* ConstructFromData(const void* data, std::uint32_t size, std::int32_t maxSize);
    s3re::game::framework::CLMGeneric* CopyConstruct(const s3re::game::framework::CLMGeneric* other);
    void Destroy();
    std::uint32_t Equal(const s3re::game::framework::CLMGeneric* other);
    s3re::game::framework::CMemoryBlock* GetData();
    std::uint32_t GetDwordPayload();
    std::uint32_t* GetHeader(std::uint32_t* out);
    std::uint32_t GetId();
    std::uint32_t GetSize();
    std::uint32_t Read(void* out, std::uint32_t n, std::int32_t* offset);
    std::uint32_t ReadDword(std::int32_t* offset);
    s3re::watcom::VectorBase* ReadDwordList(s3re::watcom::VectorBase* result);
    s3re::msvc6::String* ReadString(s3re::msvc6::String* result, std::int32_t* offset);
    s3re::watcom::VectorBase* ReadTextList(s3re::watcom::VectorBase* result, std::int32_t* cursor);
    s3re::game::framework::CLMGeneric* ScalarDeletingDestructor(std::uint32_t flags);
    void SetHeader(std::uint32_t header);
    std::uint32_t Write(const void* p, std::uint32_t n);
    std::uint32_t WriteDword(std::uint32_t value);
    std::uint32_t WriteString(const s3re::msvc6::String* s);
    std::uint32_t FirstDword();
    std::uint32_t DwordAt12();
    std::uint32_t DwordAt4();
    std::uint32_t DwordAt8();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CLMGeneric) == 0x14);

// Lobby::CLMMessageBlock: a block of protocol messages (their bytes one
// after the other) waiting to be sent, with its resend state
// (net/protocol_messages.cpp).
struct CLMMessageBlock {
    CLMMessageBlock(lobby::SocketAddress* key, std::uint32_t messageId);               // 0x601370
    CLMMessageBlock(lobby::SocketAddress* key, const void* data, std::uint32_t size);  // 0x601400
    CLMMessageBlock(const CLMMessageBlock& other);     // 0x601470
    CLMMessageBlock& operator=(const CLMMessageBlock&) = delete;  // Assign 0x601510
    virtual ~CLMMessageBlock() noexcept(false);        // slot 0 (0x6013e0); 0x6014b0
    S3RE_GAME_HEAP_OPERATORS
    // (the vptr)              // +0x00
    msvc6::ObjectBytes<CMemoryBlock> block;  // +0x04
    lobby::SocketAddress* key; // +0x14 the address it goes to or came from (CUDPSession::SendTo's `to`)
    std::uint32_t firstSent;   // +0x18 a time (ms): set with +0x1c by 0x6017b0
    std::uint32_t resendAt;    // +0x1c the time of the next resend
    std::int32_t resends;      // +0x20 resends so far (stops counting at 4)

    // Shared member (game/net/lobby_group_access.h).
    lobby::SocketAddress* GetAddress();

    // <generated methods: python tools/class_methods.py gen>
    void AppendMessage(const void* message);
    void AppendMessageId(std::uint32_t id);
    s3re::game::framework::CLMMessageBlock* Assign(const s3re::game::framework::CLMMessageBlock* other);
    std::uint32_t Clear();
    s3re::game::framework::CLMMessageBlock* Construct(s3re::game::lobby::SocketAddress* key, std::uint32_t messageId);
    s3re::game::framework::CLMMessageBlock* ConstructFromBytes(s3re::game::lobby::SocketAddress* key, const void* p, std::uint32_t n);
    s3re::game::framework::CLMMessageBlock* Copy(const s3re::game::framework::CLMMessageBlock* other);
    void Destroy();
    std::uint32_t FirstMessageId();
    s3re::watcom::VectorBase* GetMessages(s3re::watcom::VectorBase* result);
    std::uint32_t* GetResendAt(std::uint32_t* out);
    s3re::game::framework::CLMMessageBlock* ScalarDeletingDestructor(std::uint32_t flags);
    void ScheduleResend(std::uint32_t now);
    void SetSent(std::uint32_t time);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CLMMessageBlock, key) == 0x14);
static_assert(sizeof(void*) != 4 || offsetof(CLMMessageBlock, resends) == 0x20);
static_assert(sizeof(void*) != 4 || sizeof(CLMMessageBlock) == 0x24);

// An unidentified lobby class (Dirk\lobbyclient.cpp, Dirk\protocol.cpp)
// with an id at +4: Lobby_EqualField4 (0x606ac0) compares two ids,
// Lobby_HasField4 (0x5da3a0) tests for one, and its assignment 0x5db590
// copies the id, two strings, a byte +0x28, a dword +0x2c and a container
// at +0x9c (0x451120 calls all three on the same object).
struct LobbyIdObject {
    std::uintptr_t unk00;  // +0x00 the vtable pointer
    std::uint32_t id;      // +0x04 after it
    msvc6::String unk08;   // +0x08
    msvc6::String unk18;   // +0x18

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t GetId() const;
    // </generated methods>
};
static_assert(offsetof(LobbyIdObject, id) == sizeof(void*));
static_assert(sizeof(void*) != 4 || offsetof(LobbyIdObject, unk18) == 0x18);

// Win32::CTimer (0x30 bytes, Win32\Synchronize.cpp; console-r10,
// win32_timer.cpp): a CWin32Waitable whose handle is a waitable timer, or, where
// Windows has none, a multimedia timer that sets an event. The function
// pointers are Kernel32's, looked up by the constructor.
// CWin32Waitable: +0x00 vtable 0x65d6e4, +0x04 the handle part (vtable 0x65d6d8,
// the timer handle at +8), +0x10 a list ~CWin32Waitable deletes (0: none).
struct CTimer : CWin32Waitable {
    explicit CTimer(std::uint32_t resolution);  // 0x60cc70
    ~CTimer() noexcept(false) override;         // 0x60cfa0; the handle part's slot 0: 0x60cf70

    // Kernel32's waitable timer functions (GetProcAddress by name).
    using CreateWaitableTimerFn = void*(__stdcall*)(SecurityAttributes* security, std::uint32_t manualReset,
                                                    const char* name);
    using OpenWaitableTimerFn = void*(__stdcall*)(std::uint32_t access, std::uint32_t inherit, const char* name);
    using SetWaitableTimerFn = std::uint32_t(__stdcall*)(void* timer, const std::int64_t* due, std::uint32_t period,
                                                         void* routine, void* argument, std::uint32_t resume);
    using CancelWaitableTimerFn = std::uint32_t(__stdcall*)(void* timer);

    std::uint32_t resolution;             // +0x14 the constructor's argument: timeBeginPeriod's (multimedia timers)
    std::uint32_t timer_id;               // +0x18 timeSetEvent's id, 0 when stopped
    CEvent* event;                  // +0x1c the Win32::CEvent the multimedia timer sets
    CreateWaitableTimerFn create_waitable_timer;  // +0x20 CreateWaitableTimerA, or null (then multimedia timers)
    OpenWaitableTimerFn open_waitable_timer;      // +0x24 OpenWaitableTimerA
    SetWaitableTimerFn set_waitable_timer;        // +0x28 SetWaitableTimer
    CancelWaitableTimerFn cancel_waitable_timer;  // +0x2c CancelWaitableTimer
};
static_assert(sizeof(void*) != 4 || sizeof(CTimer) == 0x30);
static_assert(sizeof(void*) != 4 || offsetof(CTimer, resolution) == 0x14);
static_assert(sizeof(void*) != 4 || offsetof(CTimer, cancel_waitable_timer) == 0x2c);

}  // namespace s3re::game::framework

#include "game/framework/simple_surface_methods.h"
#include "game/framework/surface_methods.h"
#include "game/net/lobby_generic_message_methods.h"
#include "game/net/lobby_message_block_methods.h"
#include "game/framework/registry_key_methods.h"
#include "game/framework/game_drawer_methods.h"
#include "game/framework/directplay_player_methods.h"
#include "game/framework/sound_buffer_methods.h"
#include "game/framework/primary_buffer_methods.h"
#include "game/framework/secondary_buffer_methods.h"
#include "game/framework/sound_effect_buffer_methods.h"
#include "game/framework/directdraw_methods.h"
#include "game/framework/directplay_methods.h"
#include "game/framework/memory_block_methods.h"
#include "game/framework/file_mapping_methods.h"
#include "game/framework/lobby_server_methods.h"
#include "game/framework/directsound_methods.h"
#include "game/framework/offscreen_surface_methods.h"
#include "game/framework/overlay_surface_methods.h"
#include "game/framework/window_base_methods.h"
#include "game/framework/window_methods.h"
#include "game/framework/win32_main_window_methods.h"
#include "game/framework/directx_main_window_methods.h"
#include "game/framework/game_main_window_methods.h"
#include "game/framework/lobby_id_object_methods.h"

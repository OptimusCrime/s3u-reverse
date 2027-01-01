#pragma once

// The framework's classes, most of them named by the original's RTTI: windows, files, the registry, DirectDraw and
// DirectSound wrappers, network players, and the lobby protocol's messages.

#include "containers/vector.h"
#include "game/graphics/direct_draw.h"
#include "game/class_types.h"
#include "game/framework/directdraw_device_layout.h"
#include "game/framework/exceptions.h"
#include "game/framework/surface_copy.h"
#include "game/framework/thread_layout.h"
#include "msvc6/virtual_class.h"
#include "system/handles.h"
#include "system/windowing.h"

#include <cstddef>
#include <cstdint>
#include <vector>
#include <span>
#include <string>
#include <utility>
#include <memory>

namespace s3re::game::framework {

struct WaveFormat;

struct CPalette;
struct CSurface;

// --- Win32 framework (the original's Win32\Classes.cpp and neighbours)

// Win32::CFile: a CWin32Handle whose handle is a file (win32_mapping.cpp).

// The views of a file mapping.
using ViewVector = containers::Vector<void*>;

// Win32::CFileMapping: a CWin32Handle holding the mapping object, the CFile it maps (owned: Close deletes it) and the
// list of views mapped from it.
struct CFileMapping : CWin32Handle {
    CFileMapping();                            // 0x61a3a0
    ~CFileMapping() noexcept(false) override;  // 0x61a460
    void Close() override;                     // 0x61a7a0; deletes the file too

    std::unique_ptr<CFile> file;  // the file or null (a mapping of the paging file)
    ViewVector views;             // addresses returned by MapView

    void Create(std::unique_ptr<CFile> mapped, void* security, std::uint32_t protect, std::uint32_t sizeHigh,
                std::uint32_t sizeLow, const char* name);
    std::uint8_t* MapView(std::uint32_t access, std::uint32_t offsetHigh, std::uint32_t offsetLow, std::uint32_t size);
    void UnmapView(std::uint8_t* view);
};

// Win32::CWindowBase and the main windows derived from it (win32_windows.cpp, win32_app_members.cpp,
// directx_gamebase.cpp).
struct CWindowBase : CObject {
    CWindowBase();                            // 0x60f960
    ~CWindowBase() noexcept(false) override;  // 0x60f9a0

    WindowHandle window;  // the window handle

    std::uint32_t QueueMessage(std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam);
    void Show();

    s3re::WindowHandle GetHandle() const;
};

// Win32::CWindow: an ordinary window.
struct CWindow : CWindowBase {
    CWindow();                                                 // 0x60fe50
    ~CWindow() noexcept(false) override;                       // 0x60fe90
    virtual void Create(const std::string* title);             // 0x60fea0
    virtual WindowClass* GetWindowClass(WindowClass* result);  // 0x60ffa0
    // 0x610020
    virtual std::uintptr_t WindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                                      std::uintptr_t lParam);

    void CreateEx(const void* createStruct);
};

// Win32::CMainWindow: closing it ends the program.
struct CMainWindow : CWindow {
    CMainWindow();                                      // 0x6100a0
    ~CMainWindow() noexcept(false) override = default;  // 0x5b8fe0 (calls ~CWindow through the jump 0x6100c0)
    // 0x6100e0
    std::uintptr_t WindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                              std::uintptr_t lParam) override;
    virtual std::uint32_t OnDestroy(SystemWindow* hwnd);  // 0x6100d0
};

// DirectX::CDirectXMainWindow: tells the application when it is activated.
struct CDirectXMainWindow : CMainWindow {
    CDirectXMainWindow();                                      // 0x5b8fc0
    ~CDirectXMainWindow() noexcept(false) override = default;  // 0x5b8fe0 (CMainWindow's)
    // 0x5b9020
    std::uintptr_t WindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                              std::uintptr_t lParam) override;
    // 0x5b9000
    virtual void OnActivateApp(SystemWindow* hwnd, std::uint32_t activate, std::uint32_t threadId);
};

// DirectX::CGameMainWindow: a topmost window over the whole screen.
struct CGameMainWindow : CDirectXMainWindow {
    CGameMainWindow();                               // 0x5b5cf0
    ~CGameMainWindow() noexcept(false) override;     // 0x5b5d30
    void Create(const std::string* title) override;  // 0x5b5d50
    // 0x5b5ea0
    std::uintptr_t WindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                              std::uintptr_t lParam) override;
    virtual std::uint32_t OnClose(SystemWindow* hwnd);  // 0x5b5dc0
    // WM_ERASEBKGND: 1, the background is never erased.
    virtual std::uint32_t OnEraseBackground(SystemWindow* /*hwnd*/, std::uint32_t /*dc*/) { return 1; }  // 0x5b5de0
    virtual void OnPaint(SystemWindow* hwnd);                                                            // 0x5b5df0
    // 0x5b5e20
    virtual std::uint32_t OnSetCursor(SystemWindow* hwnd, std::uint32_t cursorWindow, std::uint32_t hitTest,
                                      std::uint32_t message);
    // 0x5b5e50
    virtual void OnSysCommand(SystemWindow* hwnd, std::uint32_t command, std::uint32_t x, std::uint32_t y);
};
static_assert(sizeof(CGameMainWindow) == sizeof(CWindowBase));

// Win32::CRegistryKey: an open key of the registry.
struct CRegistryKey {
    CRegistryKey();  // 0x616430: no key open
    CRegistryKey(CRegistryKey&& other) noexcept : key(std::exchange(other.key, nullptr)) {}
    virtual ~CRegistryKey() noexcept(false);             // 0x616490
    CRegistryKey& operator=(const CRegistryKey& other);  // 0x618260: closes this key, opens the other one

    RegistryKeyHandle key;  // the HKEY (null: none open)

    void Close();
    void Create(RegistryKeyHandle parent, const char* subKey, const char* keyClass, std::uint32_t options,
                std::uint32_t sam, const void* security, std::uint32_t* disposition);
    void DeleteSubKey(const char* subKey);
    bool EnumKey(std::uint32_t index, char* name, std::uint32_t* nameLength, char* keyClass, std::uint32_t* classLength,
                 void* lastWrite);
    void EnumValue(std::uint32_t index, char* name, std::uint32_t* nameLength, std::uint32_t* type, void* data,
                   std::uint32_t* dataSize);
    CRegistryKey GetSubKey(std::uint32_t index);
    std::uint32_t GetSubKeyCount();
    std::uint32_t GetValueCount();
    CRegistryValueInfo GetValueInfo(std::uint32_t index);
    void Open(RegistryKeyHandle parent, const char* subKey, std::uint32_t sam);
    std::uint32_t QueryDword(const std::string* name);
    void QueryInfo(char* keyClass, std::uint32_t* classLength, std::uint32_t* subKeys, std::uint32_t* maxSubKeyLength,
                   std::uint32_t* maxClassLength, std::uint32_t* values, std::uint32_t* maxValueNameLength,
                   std::uint32_t* maxValueLength, std::uint32_t* securityDescriptorSize, void* lastWrite);
    std::string QueryString(const std::string* name);
    void QueryValue(const char* name, std::uint32_t* type, void* data, std::uint32_t* dataSize);
    void SetDword(const std::string* name, std::uint32_t value);
    void SetString(const std::string* name, const std::string& value, bool expand = false);
    void SetValue(const char* name, std::uint32_t type, const void* data, std::uint32_t size);
    bool ValueExists(const char* name);

    s3re::RegistryKeyHandle GetHandle() const;
};

// Win32::CRegistryValueInfo: a registry value's name and a number.
struct CRegistryValueInfo {
    CRegistryValueInfo(const std::string& valueName, std::uint32_t valueType);
    CRegistryValueInfo(const CRegistryValueInfo&) = delete;
    CRegistryValueInfo& operator=(const CRegistryValueInfo&) = delete;
    virtual ~CRegistryValueInfo() noexcept(false);  // 0x616320

    std::string name;
    std::uint32_t value;  // probably the value's type or size
};

// --- DirectX wrappers (DirectX\*.cpp)

// Any COM object (e.g. an IDirectDrawSurface) as raw memory: its first field points at its method table.
struct ComObject {
    void* const* vtable;
};

// The wrapper of one IDirectDrawSurface (re/structs.md "DirectX surfaces"). The back buffer of a flip chain is a bare
// one.
struct CSimpleSurface : CObject {
    CSimpleSurface();  // 0x5befb0 (leaves `version` alone)
    CSimpleSurface(CDirectDraw* directDraw, ddraw::Surface* created, ddraw::Surface* drawing,
                   std::uint32_t interfaceVersion);  // 0x5befe0
    ddraw::Surface* createdInterface;  // the IDirectDrawSurface (QueryInterface'd to IDirectDrawSurface3 when
                                       // available) the surface was created with (released by Release)
    ddraw::Surface* surface;           // the interface that is drawn with: createdInterface
                                       // (UseOwnInterfaceForDrawing), or a flip chain's back buffer
    CDirectDraw* owner;                // restores lost surfaces and creates this one (DDCreateSurface)
    std::uint32_t version;             // interface version (1 or 3, DDCreateSurface); masks the DDLOCK flags

    std::int32_t CheckResult(std::int32_t hr, const char* where);
    std::uint32_t DDBlt(const PixelRect* dst, CSimpleSurface* src, const PixelRect* srcRect, std::uint32_t flags,
                        void* fx);
    // Fills an area (null: all of it) with a colour, a pixel's value.
    void Fill(const PixelRect* area, std::uint32_t colour);
    std::uint32_t DDBltFast(std::uint32_t x, std::uint32_t y, CSimpleSurface* src, const PixelRect* srcRect,
                            std::uint32_t flags);
    std::int32_t DDGetBltStatus(std::uint32_t flags);
    std::int32_t DDLock(void* rect, ddraw::SurfaceDesc* desc, std::uint32_t flags, void* event);
    ddraw::Surface* GetInterface();
    void Lock(void* rect, ddraw::SurfaceDesc* desc, std::uint32_t flags);
    void SetDirectDraw(CDirectDraw* owner);
};

// DirectX::CSurface.
struct CSurface : CSimpleSurface {
    // 0x5bf200
    CSurface();
    ~CSurface() noexcept(false) override;  // 0x5bf240
    virtual std::uint32_t Release();       // 0x5bf2c0
    virtual bool RestoreIfLost();          // 0x5bf390

    std::uint32_t caps;            // extra DDSCAPS bits (SetCaps 0x5bf3d0), or-ed in by every Create
    std::uint32_t pixelFormat[8];  // DDPIXELFORMAT (SetPixelFormat 0x5bf3e0); dwSize ([0]) 0 = none
    std::int32_t rect[4];          // RECT 0, 0, width, height (DDGetSurfaceDesc 0x5bf310)
    std::uint32_t unk48;           // zeroed by the constructor (unknown)

    std::int32_t DDGetDC(ddraw::DeviceContext* dcOut);
    std::uint32_t DDGetSurfaceDesc();
    void DDRestore();
    void ReleaseDC(ddraw::DeviceContext dc);
    void SetCaps(std::uint32_t caps);
    void SetPixelFormat(const void* format);
    void UseOwnInterfaceForDrawing();
};

// DirectX::COffscreenSurface and COverlaySurface: a CSurface; the offscreen one knows whether its contents are still
// there.
struct COffscreenSurface : CSurface {
    COffscreenSurface();            // 0x5bfab0
    bool RestoreIfLost() override;  // 0x5bfb80

    std::uint32_t contentsValid;  // 1 after Create, 0 after a restore (the owner must redraw it)

    void Create(std::uint32_t width, std::uint32_t height);
};

struct COverlaySurface : CSurface {
    COverlaySurface();  // 0x5bfba0

    void Create(std::uint32_t width, std::uint32_t height);
    void DDUpdateOverlay(void* sourceRect, CSurface* destination, void* destinationRect, std::uint32_t flags, void* fx);
    void Hide(CSurface* destination);
};

// DirectX::CPrimarySurface: the screen. It and the flip chain share one CSurface when both are parts of a
// CPrimaryFlipSurface.
struct CPrimarySurface : virtual CSurface {
    CPrimarySurface();  // 0x5bf790
    void Create();
};
// DirectX::CFlipSurface: a flip chain.
struct CFlipSurface : virtual CSurface {
    explicit CFlipSurface(std::uint32_t backBuffers);  // 0x5bf5c0
    ~CFlipSurface() noexcept(false) override;          // 0x5bf640
    CSimpleSurface* GetBackBuffer();
    std::int32_t DDFlip(s3re::game::ddraw::Surface* target, std::uint32_t flags);
    std::int32_t Flip(s3re::game::ddraw::Surface* target);

    std::uint32_t backBufferCount;               // 1 or 2 (CPrimaryFlipSurface::Create)
    std::unique_ptr<CSimpleSurface> backBuffer;  // made by GetBackBuffer 0x5bf670
};
// DirectX::CPrimaryFlipSurface: the screen as a flip chain.
struct CPrimaryFlipSurface : CPrimarySurface, CFlipSurface {
    explicit CPrimaryFlipSurface(std::uint32_t backBuffers);  // 0x5bf890
    void Create();
};

// DirectDrawEnumerate's callback: one DirectDraw driver (0: stop).
using DriverCallback = std::uint32_t(const void* guid, const char* description, const char* name, void* context);

// What DirectDraw calls for every display mode (its description, the drawer).
using EnumModesFn = std::uint32_t (*)(const void* desc, void* drawer);

struct CDirectDraw : CObject {
    explicit CDirectDraw(const CDirectDraw* other);  // 0x5bead0; shares other's DirectDraw object if given
    ~CDirectDraw() noexcept(false) override;         // 0x5beb30
    virtual void Connect(const void* device);        // 0x5bec00
    virtual void Disconnect();                       // 0x5bec50
    virtual void RestoreLostSurfaces();              // 0x5bee30
    virtual std::uint32_t RestoreSurfaces();         // 0x59f200 (does nothing)
    virtual void ReleaseSurfaces(std::uint32_t keepGraphics);
    virtual std::uint32_t ReleasePalettes(std::uint32_t unused);  // 0x582530 (does nothing)

    ddraw::DirectDraw* directDraw;  // IDirectDraw2* (Connect; another CDirectDraw's when constructed from one)
    std::uint8_t owns;              // 1 when it was not constructed from another one (Disconnect releases)
    std::uint8_t pad09[3];

    std::uint32_t DDCreateSurface(ddraw::SurfaceDesc* desc, ddraw::Surface** out);
    void DDGetCaps(void* driverCaps, void* helCaps);
    void DDGetDisplayMode(ddraw::SurfaceDesc* desc);
    void DDRestoreDisplayMode();
    void DDWaitForVerticalBlank(std::uint32_t flags, void* event);
    static void DDDirectDrawEnumerate(framework::DriverCallback* callback, void* context);
    std::uint32_t DDEnumDisplayModes(std::uint32_t flags, ddraw::SurfaceDesc* desc, framework::CGameDrawer* context,
                                     s3re::game::framework::EnumModesFn callback);
};

// CGameDrawer's devices and display modes.
using DeviceVector = containers::Vector<DirectDrawDevice>;
using ModeVector = containers::Vector<ddraw::SurfaceDesc>;

// DirectX::CGameDrawer: the CDirectDraw the game draws with (CDrawer derives from it); registered in g_drawer.
struct CGameDrawer : CDirectDraw {
    explicit CGameDrawer(const CDirectDraw* other);                // 0x5b6c80; registers itself as g_drawer
    ~CGameDrawer() noexcept(false) override;                       // 0x5b6d70
    void Connect(const void* device) override;                     // 0x5b6f90
    void Disconnect() override;                                    // 0x5b6fc0
    std::uint32_t RestoreSurfaces() override;                      // 0x5b72e0
    void ReleaseSurfaces(std::uint32_t keepGraphics) override;     // 0x5b7170
    std::uint32_t ReleasePalettes(std::uint32_t unused) override;  // 0x5b7390
    virtual std::uint32_t Initialize(void* gameWindow);            // 0x5b6ed0
    virtual void Shutdown();                                       // 0x5b6f00
    virtual std::uint32_t CreateOnDevice(void* device);            // 0x5b6f60
    virtual std::uint32_t SetConfiguredDisplayMode() = 0;
    virtual std::uint32_t CreateSurfaces(std::uint32_t keepGraphics) = 0;

    void* window;                            // HWND (Initialize)
    containers::Vector<CSurface*> surfaces;  // every surface (restored / released together)
    containers::Vector<CPalette*> palettes;
    DeviceVector devices;       // (0x30-byte records)
    ModeVector modes;           // CDisplayMode (DDSURFACEDESC records)
    CPrimarySurface* primary;   // the primary surface (or a CPrimaryFlipSurface)
    std::uint8_t surfacesMade;  // 1 while the surfaces exist (cleared by ReleaseSurfaces)

    void AddSurface(CSurface* surface);
    void MarkSurfacesMade();
    void RemoveSurface(CSurface* surface);
    void SetPrimarySurface(CPrimarySurface* primary);
};

// The wrapper of an IDirectDrawPalette.
struct CPalette {
    std::uint32_t vtable;
    ddraw::Palette* palette;

    void Release();
};

// CLandscapeSurface (the map's terrain surface, the original's Volker\landscape.cpp).
struct CLandscapeSurface : COffscreenSurface {
    explicit CLandscapeSurface(gfx::CGraphicsData* graphicsData);  // 0x54bd30
    ~CLandscapeSurface() noexcept(false) override;                 // 0x54be70
    bool RestoreIfLost() override;                                 // 0x54cbc0

    std::int32_t width;            // the surface's size in pixels (Create 0x54bec0; 0 after the constructor)
    std::int32_t height;           // (rows wrap at height - 40, the band below is never shown)
    std::int32_t view_width;       // right - left of Create's rect
    std::int32_t view_height;      // bottom - top
    std::int32_t origin_x;         // 8: the terrain is drawn this many pixels right of the cell grid
    std::int32_t origin_y;         // 31: and this many down (the highest lift)
    std::int32_t scroll_x;         // the view's pixel position in the wrapped surface (the renderer sets
    std::int32_t scroll_y;         // it, BlitVisibleArea reads it)
    CSimpleSurface* target;        // Create's third argument: the surface the visible area is copied to
    std::int32_t rect[4];          // Create's rect (left, top, right, bottom)
    SurfaceCopyFn blit;            // the copy routine (SetBlitFunction 0x54c930; 0 after the constructor)
    std::uint32_t unk88;           // 0 after the constructor
    std::uint32_t unk8c;           // 0 after the constructor
    gfx::CGraphicsData* graphics;  // (game/graphics/gfx_layout.h)
    std::vector<std::uint32_t> texture_starts;  // per landscape texture 0..216 where it starts in `texels`
    std::vector<std::uint8_t> texels;           // the textures as colour slots, each after a type byte
    std::vector<std::uint16_t> colours;         // colour slots 0..256 (ColourSlot)
    std::vector<std::uint16_t> shades;          // per colour slot 128 shades of it (pixels)
    void Create(std::int32_t width, std::int32_t height, CSimpleSurface* target, std::int32_t left, std::int32_t top,
                std::int32_t right, std::int32_t bottom);
    void SetBlitFunction(SurfaceCopyFn fn);
    void BlitVisibleArea();
    void RenderTerrain(const DrawDataView* data);
    // Which slot of `colours` has the colour; a new one goes into the first free slot.
    std::uint32_t ColourSlot(std::uint32_t colour);
};

// The DirectSound object. Its constructor registers it in g_directSound, which the buffers use
// to create themselves.
struct CDirectSound {
    CDirectSound();  // 0x5c1cc0
    CDirectSound(const CDirectSound&) = delete;
    CDirectSound& operator=(const CDirectSound&) = delete;
    virtual ~CDirectSound() noexcept(false);  // 0x5c1d00
    virtual void RestoreIfActive();           // 0x5c1dc0
    virtual void ReleaseBuffers();            // (empty)
    virtual std::uint32_t Restore();          // (empty)

    DirectSound* sound;  // (null until Connect)

    void Connect(const void* device);
    void DSDuplicateSoundBuffer(DirectSoundBuffer* original, DirectSoundBuffer** copy);
    void Disconnect();
};

// DirectX::CDirectSoundBuffer: one IDirectSoundBuffer.
struct CDirectSoundBuffer {
    CDirectSoundBuffer();  // 0x5c1f70
    // Both share the DirectSound buffer, which gets one more reference.
    CDirectSoundBuffer(const CDirectSoundBuffer& other);             // 0x5c1fb0
    CDirectSoundBuffer& operator=(const CDirectSoundBuffer& other);  // 0x5c2120
    virtual ~CDirectSoundBuffer() noexcept(false);                   // 0x5c1fe0
    virtual std::uint32_t Release();                                 // 0x5c2030
    virtual void DSRestore();                                        // 0x5c2100
    virtual void RestoreAll();                                       // 0x5c20f0

    DirectSoundBuffer* buffer;  // (null until created)
    std::uint32_t createFlags;  // DSBCAPS flags or'ed into the buffer description

    void CheckResult(std::int32_t hr, const char* where);
    std::uint32_t DSGetStatus();
    void DSGetVolume(std::int32_t* volume);
    void SetCreateFlags(std::uint32_t flags);
    void DSCreateSoundBuffer(framework::SoundBufferDescription* description);
};

// The sound card's mixing buffer (its format and the master volume).
struct CPrimaryBuffer : CDirectSoundBuffer {
    CPrimaryBuffer();  // 0x5c2180

    void Create();
};

// One sound's samples.
struct CSecondaryBuffer : CDirectSoundBuffer {
    CSecondaryBuffer();  // 0x5c2200
    CSecondaryBuffer(const CSecondaryBuffer& other);
    CSecondaryBuffer& operator=(const CSecondaryBuffer& other) = default;

    void Create(WaveFormat* format, std::uint32_t bytes);
};

struct CSoundEffectBuffer : CSecondaryBuffer {
    explicit CSoundEffectBuffer(CSoundEffect* effect);  // 0x5c28b0
    CSoundEffectBuffer(const CSoundEffectBuffer& other);
    CSoundEffectBuffer& operator=(const CSoundEffectBuffer& other) = default;
    void RestoreAll() override;  // 0x5c28e0

    CSoundEffect* effect;  // the DirectX::CSoundEffect this buffer plays

    void DuplicateInto(CSoundEffectBuffer* dest);
    std::uint32_t Restore();
};

}  // namespace s3re::game::framework

namespace s3re::game::framework {

struct CGameNetSession;

// DirectX::CPlayer: the record of a network player (directx_play.cpp).
struct CPlayer {
    CPlayer();                                                                                        // 0x5c0b50
    CPlayer(std::uint32_t playerId, const std::string& playerName, const std::string& computerName);  // 0x5c0bb0
    CPlayer(const CPlayer&) = delete;
    CPlayer& operator=(const CPlayer&) = delete;
    virtual ~CPlayer() noexcept(false);                 // 0x5c0d20
    virtual void Clear();                               // 0x5c0ef0
    virtual std::vector<std::uint8_t> GetPlayerData();  // 0x5c0f30

    CGameNetSession* session = nullptr;
    std::uint32_t id = 0;       // in the session (host::Player::id); 0: none
    std::string player_name;    // probably the player name
    std::string computer_name;  // probably the computer name

    bool operator==(const CPlayer& other) const;
    bool operator<(const CPlayer& other) const;
    const std::string* GetName();
    void SetSession(CGameNetSession* newSession);
    void SetPlayerData(std::span<const std::uint8_t> data);
};

}  // namespace s3re::game::framework

namespace s3re::game::lobby {

// A lobby server: its address and its name. The original had two such classes, one for the list the lobby offers
// (CLMLobbyServerList::CServerData) and one of the lobby client's.
struct ServerData {
    std::string address;  // "host:port" (LogonToServer connects to it)
    std::string name;     // the name the player chooses it by

    bool operator==(const ServerData& other) const;  // 0x5e1cb0
};

}  // namespace s3re::game::lobby

namespace s3re::game::framework {

// LobbyClient::priv::CLobbyServer: the same, ordered by name first.
struct CLobbyServer : lobby::ServerData {
    bool operator<(const CLobbyServer& other) const;
};

// --- Lobby protocol (Dirk\protocol.cpp)

// Lobby::CMemoryBlock: a growable byte buffer.
struct CMemoryBlock {
    std::vector<std::uint8_t> bytes;

    void Append(const CMemoryBlock& other) { AppendBytes(other.bytes.data(), other.Size()); }
    void AppendBytes(const void* p, std::uint32_t n);
    std::uint8_t* At(std::uint32_t index);
    std::uint8_t* CheckedAt(std::uint32_t index);
    std::uint32_t Size() const { return static_cast<std::uint32_t>(bytes.size()); }
    std::uint8_t* GetData() { return bytes.data(); }
};

// Lobby::CLMGeneric: a protocol message (its bytes, the first dword is the header). The message classes derive from it
// (game/net/lobby_message_classes.h).
struct CLMGeneric {
    CLMGeneric();                                                            // 0x601e40
    explicit CLMGeneric(std::uint32_t id);                                   // 0x601e80
    CLMGeneric(const void* data, std::uint32_t size, std::int32_t maxSize);  // 0x601ef0
    CLMGeneric(const CLMGeneric& other);                                     // 0x6045a0
    CLMGeneric& operator=(const CLMGeneric& other) = default;
    virtual ~CLMGeneric() noexcept(false);  // 0x602190
    CMemoryBlock block;

    std::uint32_t GetDwordPayload();
    std::uint32_t GetMessageId();
    std::uint32_t ReadDword(std::int32_t* offset);
    containers::SortedVector<std::uint32_t> ReadDwordList();
    std::string ReadString(std::int32_t* offset);
    containers::Vector<std::string> ReadTextList(std::int32_t* offset);
    void SetHeader(std::uint32_t header);
    void WriteDword(std::uint32_t value);
    void WriteString(const std::string* s);
    std::uint32_t DwordAt12();

    CMemoryBlock* GetData();
    std::uint32_t* GetHeader(std::uint32_t* out);
    std::uint32_t GetId();
    std::uint32_t GetSize();
    void Read(void* out, std::uint32_t n, std::int32_t* offset);
    void Write(const void* p, std::uint32_t n);
    void WriteBlock(const void* bytes, std::uint32_t size);
    std::uint32_t FirstDword();
    std::uint32_t DwordAt4();
    std::uint32_t DwordAt8();
};

// Lobby::CLMMessageBlock: a block of protocol messages (their bytes one
// after the other) waiting to be sent, with its resend state
// (net/protocol_messages.cpp).
struct CLMMessageBlock {
    CLMMessageBlock(lobby::SocketAddress* key, std::uint32_t messageId);               // 0x601370
    CLMMessageBlock(lobby::SocketAddress* key, const void* data, std::uint32_t size);  // 0x601400
    CLMMessageBlock(const CLMMessageBlock& other);                                     // 0x601470
    // NOLINTNEXTLINE(bugprone-unhandled-self-assignment): Assign asks for it
    CLMMessageBlock& operator=(const CLMMessageBlock& other) { return *Assign(&other); }
    virtual ~CLMMessageBlock() noexcept(false);  // 0x6014b0
    CMemoryBlock block;
    lobby::SocketAddress* key;  // the address it goes to or came from (CUDPSession::SendTo's `to`)
    std::uint32_t firstSent;    // a time (ms), set by SetSent
    std::uint32_t resendAt;     // the time of the next resend
    std::int32_t resends;       // resends so far (stops counting at 4)

    // The same block, not one with the same bytes (0x609ce0).
    bool operator==(const CLMMessageBlock& other) const { return block.bytes.data() == other.block.bytes.data(); }

    // (game/net/lobby_group_access.h)
    lobby::SocketAddress* GetAddress();

    void AppendMessage(const void* message);
    void AppendMessageId(std::uint32_t id);
    CLMMessageBlock* Assign(const CLMMessageBlock* other);
    void Clear();
    std::uint32_t FirstMessageId();
    containers::Vector<CLMGeneric> GetMessages();
    std::uint32_t GetSize();
    void SetSent(std::uint32_t time);
    const std::uint8_t* GetBytes() const;
};

// A lobby object known by its number.
struct LobbyIdObject {
    std::uintptr_t unk00;  // the vtable pointer
    std::uint32_t id;      // after it
    std::string unk08;
    std::string unk18;
};
static_assert(offsetof(LobbyIdObject, id) == sizeof(void*));

// A timer a thread can wait for (win32_timer.cpp): the system's waitable timer or, where there is none, a multimedia
// timer that sets an event.
struct CTimer : CWin32Waitable {
    explicit CTimer(std::uint32_t resolution);  // 0x60cc70
    ~CTimer() noexcept(false) override;         // 0x60cfa0

    // The system's waitable timer functions, looked up by name.
    using CreateWaitableTimerFn = void* (*)(SecurityAttributes * security, std::uint32_t manualReset, const char* name);
    using OpenWaitableTimerFn = void* (*)(std::uint32_t access, std::uint32_t inherit, const char* name);
    using SetWaitableTimerFn = std::uint32_t (*)(void* timer, const std::int64_t* due, std::uint32_t period,
                                                 void* routine, void* argument, std::uint32_t resume);
    using CancelWaitableTimerFn = std::uint32_t (*)(void* timer);
    void Create(SecurityAttributes* security, std::uint32_t manualReset, char* name);
    void Start(const std::int64_t* due, std::uint32_t period, std::uint32_t resume);
    void Stop();
    void StartPeriodic(std::uint32_t ms);

    std::uint32_t resolution;                     // the constructor's argument: timeBeginPeriod's (multimedia timers)
    std::uint32_t timer_id;                       // timeSetEvent's id, 0 when stopped
    CEvent event;                                 // the event the multimedia timer sets
    CreateWaitableTimerFn create_waitable_timer;  // CreateWaitableTimerA, or null (then multimedia timers)
    OpenWaitableTimerFn open_waitable_timer;      // OpenWaitableTimerA
    SetWaitableTimerFn set_waitable_timer;        // SetWaitableTimer
    CancelWaitableTimerFn cancel_waitable_timer;  // CancelWaitableTimer
};

}  // namespace s3re::game::framework

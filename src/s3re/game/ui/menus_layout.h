#pragma once

// Layouts of the menu classes (Menus::*; Menus::CDrawThread::Update is in
// Dirk\netdialogs.cpp), named after their RTTI classes. Only the fields our code uses are named;
// unkXXX = unknown.

#include "game/framework/virtuals.h"
#include "game/graphics/mouse_surface_layout.h"
#include "game/class_types.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {
struct MenuSharedData;
struct CMessageBox;
}  // namespace s3re::game

namespace s3re::game::menus {

#pragma pack(push, 1)

// Menus::CDrawThread. After the thread's own virtual functions: one handler
// per screen for the message (five dwords) with the result of its dialog.
struct MenuDrawThreadVirtuals : framework::GameDrawThreadVirtuals {
    virtual std::uint32_t OnMainMenuResult(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x38
    virtual std::uint32_t OnCampaignSelectResult(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x3c
    virtual std::uint32_t OnCampaignResult(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x40
    virtual std::uint32_t OnBriefingResult(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x44
    virtual std::uint32_t OnLoadGameResult(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x48
    virtual std::uint32_t OnMessageBoxResult(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x4c
    virtual std::uint32_t OnConnectionResult(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x50
    virtual std::uint32_t OnGameLaunchResult(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x54
    virtual std::uint32_t OnLogonResult(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x58
    virtual std::uint32_t OnLobbyResult(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x5c
    virtual std::uint32_t OnScreen8Result(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x60
    virtual std::uint32_t OnGameSetupResult(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x64
    virtual std::uint32_t OnModalDialogResult(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x68
    virtual std::uint32_t OnGameEnded(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x6c
    virtual std::uint32_t OnCreditsResult(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x70
    virtual std::uint32_t OnCampaignEndResult(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) = 0;  // +0x74
};

// Menus::CDrawThread, the menu thread (RTTI: bases DirectX::CGameDrawThread
// -> DirectX::CGameThread -> Win32::CThread ... at +0, CScreen at +0x54, and
// CScreen's virtual base CScreenElement at +0x150, where the vtable
// 0x6583d8 is stored). Update 0x493880 runs the menu state machine.
struct CDrawThread : framework::CGameDrawThread {
    MenuDrawThreadVirtuals& Virtual() { return *reinterpret_cast<MenuDrawThreadVirtuals*>(this); }

    ui::OwnPart<ui::CScreen> screen;  // +0x054 the CScreen part (its virtual base CScreenElement: `element`)
    MessageQueue* event_queue;   // +0x0e8 the MessageQueue of menu events (PopEvent; constructor argument 1)
    framework::CDirectDraw* direct_draw;  // +0x0ec constructor argument 2, the console thread's (passed to the CDrawer)
    s3re::game::MenuSharedData* shared;  // +0x0f0 constructor argument 3 (passed to most dialogs)
    s3re::game::gfx::CGraphicsData* graphics;  // +0x0f4 0 at first; passed to every dialog and the CDrawer (deleted by OnExit)
    sound::CSoundData* sound;    // +0x0f8 the menus' CSoundData (OnStart; passed to the CDrawer; deleted by OnExit and the destructor)
    framework::CTimer* timer;    // +0x0fc a Win32::CTimer (made by the constructor)
    ui::CDialog* current_screen;  // +0x100 the screen being shown (modal dialogs become its children)
    std::uint32_t menuState;     // +0x104 0x14: start the startup map, 4: start the game
    std::uint32_t unk108;        // +0x108 the state the video started from (0x11: the nation selection)
    std::uint32_t lobby_origin;  // +0x10c 2: the dialogs were opened from the connection dialog, 7: the lobby
    std::uint8_t unk110;         // +0x110 constructor argument 4 (set: start in state 3)
    std::uint8_t unk111[3];
    msvc6::ObjectBytes<framework::CWaitableBag> waits;  // +0x114 what the thread's loop waits for: the timer, the event queue, shared->event
    s3re::game::CMessageBox* message_box;  // +0x130 the one being shown (ShowMessageBox)
    std::uint8_t unk134;         // +0x134 1 while a message box is shown; 0 when vf13 is about to start the
                                 //        startup map (checked by our hook)
    std::uint8_t unk135[0x13c - 0x135];
    std::int32_t modal_depth;    // +0x13c RunModalDialog's nesting
    std::uint8_t exiting;        // +0x140 ExitMenus posted its message
    std::uint8_t unk141[3];
    std::int32_t unk144;         // +0x144 set to -1 when a loaded game starts; the campaign mission chosen
    std::uint8_t unk148;         // +0x148
    std::uint8_t unk149[3];
    std::int32_t vtordisp;       // +0x14c the compiler's displacement correction
    ui::CScreenElement element;  // +0x150 the CScreen's virtual base

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CGameDrawer* CreateDrawer();
    void ExitMenus(std::uint32_t code);
    std::uint32_t IsCDPresent(std::uint32_t value);
    std::uint32_t OnBriefingResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnCampaignEndResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnCampaignResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnCampaignSelectResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnConnectionResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnCreditsResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    void OnExit();
    std::uint32_t OnGameEnded(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t arg5, std::uint32_t arg6);
    std::uint32_t OnGameLaunchResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnGameSetupResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnKeyDown(s3re::game::ui::Message message);
    std::uint32_t OnLoadGameResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t value);
    std::uint32_t OnLobbyResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnLogonResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnMainMenuResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnMessage10(s3re::game::ui::Message message);
    std::uint32_t OnMessageBoxResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnModalDialogResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    void OnStart();
    std::uint32_t OnVideoFinished();
    s3re::game::ui::Message* PopEvent(s3re::game::ui::Message* out);
    s3re::msvc6::String* PromptForCD(s3re::msvc6::String* result, std::uint32_t fileKind, std::uint32_t embeddedCheck);
    std::uint32_t RunModalDialog(s3re::game::ui::CDialog* dialog);
    void SetActualScreen(std::uint32_t state, s3re::game::ui::CDialog* screen);
    std::uint32_t SetCursor(std::uint32_t cursor);
    std::uint32_t ShowMessageBox(const s3re::msvc6::String* a, std::uint32_t c);
    std::uint32_t ShowMessageBox3(const s3re::msvc6::String* a, s3re::msvc6::String* b, std::uint32_t c);
    // </generated methods>
};
static_assert(offsetof(CDrawThread, drawer) == 0x44);
static_assert(offsetof(CDrawThread, screen) == 0x54);
static_assert(offsetof(CDrawThread, event_queue) == 0xe8);
static_assert(offsetof(CDrawThread, graphics) == 0xf4);
static_assert(offsetof(CDrawThread, current_screen) == 0x100);
static_assert(offsetof(CDrawThread, menuState) == 0x104);
static_assert(offsetof(CDrawThread, lobby_origin) == 0x10c);
static_assert(offsetof(CDrawThread, waits) == 0x114);
static_assert(offsetof(CDrawThread, message_box) == 0x130);
static_assert(offsetof(CDrawThread, unk134) == 0x134);
static_assert(offsetof(CDrawThread, modal_depth) == 0x13c);
static_assert(offsetof(CDrawThread, unk144) == 0x144);
static_assert(offsetof(CDrawThread, element) == 0x150);

// Menus::priv::CDrawer (vtable 0x6584f8; 0xa4 bytes, made by
// CDrawThread::CreateDrawer): the menus' DirectX::CGameDrawer.
// A DirectX::CGameDrawer (+0x0c the HWND).
struct CDrawer : framework::CGameDrawer {
    CDrawer(const framework::CDirectDraw* other, gfx::CGraphicsData* menuGraphics,
            sound::CSoundData* menuSound);                                // 0x497d50
    // No destructor of its own (slot 0: 0x497e20, which calls ~CGameDrawer).
    std::uint32_t RestoreSurfaces() override;                             // slot 4: 0x498690
    std::uint32_t ReleaseSurfaces(std::uint32_t keepGraphics) override;   // slot 5: 0x498640
    std::uint32_t SetConfiguredDisplayMode() override;                    // slot 10: 0x497ed0
    std::uint32_t CreateSurfaces(std::uint32_t keepGraphics) override;    // slot 11: 0x497ef0

    std::uint8_t unk07d[0x80 - 0x7d];
    std::int32_t width;          // +0x80 the menu resolution (the config's, or 640 x 480)
    std::int32_t height;         // +0x84
    std::uint32_t depth;         // +0x88 the config's colour depth (GameConfig::Dword94)
    framework::CPrimarySurface* primary;  // +0x8c the primary surface (its CSurface through its vbptr)
    framework::CSurface* back;          // +0x90 the surface the menus are drawn into
    gfx::CMouseSurface* mouse_surface;  // +0x94 the Dirk::CMouseSurface of the software cursor (0: Windows draws it)
    gfx::CGraphicsData* graphics;  // +0x98 (constructor argument 2; closed by ReleaseSurfaces)
    sound::CSoundData* sound;         // +0x9c the menus' sound data; constructor argument 3
    std::int32_t cursor;         // +0xa0 the current mouse cursor (RestoreSurfaces sets it again)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::menus::CDrawer* Construct(const s3re::game::framework::CDirectDraw* a, s3re::game::gfx::CGraphicsData* graphics, s3re::game::sound::CSoundData* c);
    std::uint32_t DrawAndFlip(s3re::game::ui::CScreenElement* element);
    std::uint32_t PlayVideo(const s3re::msvc6::String* file);
    std::uint32_t SetCursor(std::int32_t cursor);
    void StopVideo();
    s3re::game::framework::CSurface* GetBackSurface() const;
    // </generated methods>
};
static_assert(offsetof(CDrawer, window) == 0x0c);
static_assert(offsetof(CDrawer, width) == 0x80);
static_assert(offsetof(CDrawer, graphics) == 0x98);
static_assert(sizeof(CDrawer) == 0xa4);

#pragma pack(pop)

}  // namespace s3re::game::menus

namespace s3re::game::ui {

// Menus::CDrawThread's CScreenElement (the virtual base of its CScreen) is
// its member `element` (+0x150, after the vtordisp): the overrides of the
// element's virtual functions in the thread (OnMessage10 0x4941c0,
// OnKeyDown 0x494210, entered through the vtordisp thunks 0x49a440 and
// 0x49a430) get that place.
template <>
inline ElementThis<menus::CDrawThread>* ElementPlace(menus::CDrawThread* thread) {
    return reinterpret_cast<ElementThis<menus::CDrawThread>*>(&thread->element);
}
template <>
inline menus::CDrawThread* ObjectFromElement(ElementThis<menus::CDrawThread>* self) {
    return reinterpret_cast<menus::CDrawThread*>(reinterpret_cast<std::uintptr_t>(self) -
                                                 offsetof(menus::CDrawThread, element));
}

}  // namespace s3re::game::ui
#include "game/ui/menu_draw_thread_methods.h"
#include "game/ui/menu_drawer_methods.h"

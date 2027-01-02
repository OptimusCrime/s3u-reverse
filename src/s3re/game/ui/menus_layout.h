#pragma once

// The menu classes (Menus::*), named after their RTTI classes. Only the fields our code uses are named; unkXXX =
// unknown.

#include "game/graphics/mouse_surface_layout.h"
#include "game/class_types.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <memory>

namespace s3re::game {
struct MenuSharedData;
struct CMessageBox;
}  // namespace s3re::game

namespace s3re::game::menus {

inline constexpr int kMessageBoxOk = 1;  // ShowMessageBox's buttons: only OK

// The menu thread; its Update runs the menu state machine.
struct CDrawThread : framework::CGameDrawThread, ui::CScreen {
    CDrawThread(MessageQueue* eventQueue, framework::CDirectDraw* directDraw, MenuSharedData* sharedData,
                int firstState);                      // 0x492f50
    ~CDrawThread() noexcept(false) override;          // 0x493140; 0x493110
    void OnStart() override;                          // 0x4932e0
    void OnExit() override;                           // 0x493750
    framework::CGameDrawer* CreateDrawer() override;  // 0x493800
    int Draw(int fullRedraw) override;                // 0x493880
    // One handler per screen for the message (five dwords) with the result of its dialog.
    // 0x494990
    virtual bool OnMainMenuResult(int code, int arg6);
    // 0x495130
    virtual bool OnCampaignSelectResult(int code, int arg6);
    // 0x495230
    virtual bool OnCampaignResult(int code, int arg6);
    // 0x495300
    virtual bool OnBriefingResult(int code, int arg6);
    // 0x4953d0
    virtual bool OnLoadGameResult(int code, int arg6);
    // 0x495ce0
    virtual bool OnMessageBoxResult(int code, int arg6);
    // 0x495450
    virtual bool OnConnectionResult(int code, int arg6);
    // 0x4955b0
    virtual bool OnGameLaunchResult(int code, int arg6);
    // 0x495d30
    virtual bool OnLogonResult(int code, int arg6);
    // 0x495e40
    virtual bool OnLobbyResult(int code, int arg6);
    // 0x495fa0
    virtual bool OnScreen8Result(int, int) { return true; }
    // 0x495fb0
    virtual bool OnGameSetupResult(int code, int arg6);
    // 0x495d00
    virtual bool OnModalDialogResult(int code, int arg6);
    // 0x496190
    virtual bool OnGameEnded(int code, int arg6);
    // 0x496170
    virtual bool OnCreditsResult(int code, int arg6);
    // 0x496c30
    virtual bool OnCampaignEndResult(int code, int arg6);
    // The CScreen part's.
    bool OnLButtonDown(ui::Message message) override;  // 0x4941c0
    bool OnKeyDown(ui::Message message) override;      // 0x494210
    bool OnMciNotify(ui::Message message) override;    // 0x4941c0
    bool OnCommand(ui::Message message) override;      // 0x494260

    MessageQueue* event_queue;  // +0x0e8 the MessageQueue of menu events (PopEvent; constructor argument 1)
    // +0x0ec constructor argument 2, the console thread's (passed to the CDrawer)
    framework::CDirectDraw* direct_draw;
    s3re::game::MenuSharedData* shared;  // +0x0f0 constructor argument 3 (passed to most dialogs)
    // +0x0f4 null at first; passed to every dialog and the CDrawer (from OnStart to OnExit)
    std::unique_ptr<gfx::CGraphicsData> graphics;
    // +0x0f8 the menus' CSoundData (from OnStart to OnExit; passed to the CDrawer)
    std::unique_ptr<sound::CSoundData> sound;
    framework::CTimer timer;  // +0x0fc
    // +0x100 the screen being shown (modal dialogs become its children)
    std::unique_ptr<ui::CDialog> current_screen;
    int menuState;          // +0x104 0x14: start the startup map, 4: start the game
    int after_video_state;  // +0x108 the state the video started from (0x11: the nation selection)
    int lobby_origin;       // +0x10c 2: the dialogs were opened from the connection dialog, 7: the lobby
    // +0x114 what the thread's loop waits for: the timer, the event queue, shared->event
    framework::CWaitableBag waits;
    s3re::game::CMessageBox* message_box;  // +0x130 the one being shown (ShowMessageBox)
    std::uint8_t message_box_shown;        // +0x134 1 while a message box is shown
                                           //        startup map (checked by us)
    int modal_depth;                       // +0x13c RunModalDialog's nesting
    std::uint8_t exiting;                  // +0x140 ExitMenus posted its message
    int campaign_mission;                  // +0x144 set to -1 when a loaded game starts; the campaign mission chosen
    std::uint8_t amazons_cd_checked;       // +0x148

    bool IsCDPresent(int value);
    void OnVideoFinished();
    void PlayCDVideo(int directory, const std::string& name, int stateAfter);
    ui::Message PopEvent();
    // the CD's path; empty: cancelled
    std::string PromptForCD(int fileKind, int embeddedCheck);
    int RunModalDialog(ui::CDialog* dialog);
    void SetActualScreen(int state, std::unique_ptr<ui::CDialog> screen = nullptr);
    void SetCursor(int cursor);
    int ShowMessageBox(const std::string& message, std::uint32_t buttons = kMessageBoxOk);
    // The same with a text of the game.
    int ShowText(int textId, int buttons = kMessageBoxOk);
    int AskInMessageBox(const std::string& question, std::string& answer, std::uint32_t kind);

    void ExitMenus(int code);

    bool OnSkipVideoMessage(ui::Message message);
};

// The menus' drawer.
struct CDrawer : framework::CGameDrawer {
    CDrawer(const framework::CDirectDraw* other, gfx::CGraphicsData* menuGraphics,
            sound::CSoundData* menuSound);            // 0x497d50
    int RestoreSurfaces() override;                   // 0x498690
    void ReleaseSurfaces(int keepGraphics) override;  // 0x498640
    int SetConfiguredDisplayMode() override;          // 0x497ed0
    int CreateSurfaces(int keepGraphics) override;    // 0x497ef0

    int width;                            // +0x80 the menu resolution (the config's, or 640 x 480)
    int height;                           // +0x84
    int depth;                            // +0x88 the config's colour depth (GameConfig::ColorBits)
    framework::CPrimarySurface* primary;  // +0x8c the primary surface
    framework::CSurface* back;            // +0x90 the surface the menus are drawn into
    gfx::CMouseSurface* mouse_surface;    // +0x94 the Dirk::CMouseSurface of the software cursor (0: Windows draws it)
    gfx::CGraphicsData* graphics;         // +0x98 (constructor argument 2; closed by ReleaseSurfaces)
    sound::CSoundData* sound;             // +0x9c the menus' sound data; constructor argument 3
    int cursor;                           // +0xa0 the current mouse cursor (RestoreSurfaces sets it again)

    void DrawAndFlip(ui::CScreenElement* element);
    int PlayVideo(const std::string& file);
    void SetCursor(int cursor);
    void StopVideo();

    framework::CSurface* GetBackSurface() const;
};

}  // namespace s3re::game::menus

#pragma once

// The lobby's small dialogs (Dirk\LobbyDialogs.cpp), each up to its
// CScreenElement virtual base; the constructors are described in
// lobby_*_dialog.cpp.

#include "containers/vector.h"
#include "game/ui/controls_layout.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <memory>

namespace s3re::game {
struct MenuSharedData;
}
namespace s3re::game::gfx {
struct CGraphicsData;
}
namespace s3re::game::menus {
struct CDrawThread;
struct CFTPThread;
}  // namespace s3re::game::menus
namespace s3re::game::ui {
struct CStaticText;
struct CTextButton;
}  // namespace s3re::game::ui

namespace s3re::game {

// CLogonDialog: name and password for the lobby.
struct CLogonDialog : ui::CDialog {
    CLogonDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                 std::uint32_t unknown, std::uint32_t fillIn, const std::string& nameText,
                 const std::string& passwordText, std::uint32_t remember);  // 0x438d70
    ~CLogonDialog() noexcept(false) override;                               // 0x44f340

    s3re::game::MenuSharedData* shared;                               // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;                         // 0x00c4
    s3re::game::menus::CDrawThread* draw_thread;                      // 0x00c8
    std::uint8_t unk_cc;                                              // 0x00cc
    std::uint8_t prefill;                                             // 0x00cd show the saved name
    std::string name;                                                 // 0x00d0
    std::string password;                                             // 0x00e0
    ui::CStaticText title;                                            // 0x00f0
    ui::CStaticText name_caption;                                     // 0x0134
    ui::CStaticText password_caption;                                 // 0x0178
    ui::WithElement<ui::CEditControl> name_edit;                      // 0x01bc
    ui::WithElement<ui::CEditControl> password_edit;                  // 0x024c
    ui::WithElement<ui::CTextButton> log_on_button;                   // 0x02dc
    ui::WithElement<ui::CTextButton> button370;                       // 0x0370 the default button
    ui::WithElement<ui::CTextButton> cancel_button;                   // 0x0404
    ui::WithElement<ui::CTextButton> remember_box;                    // 0x0498
    ui::CFunctor1<ui::CScreenElement*, CLogonDialog> log_on_functor;  // 0x0530
    ui::CFunctor1<ui::CScreenElement*, CLogonDialog> cancel_functor;  // 0x0548
    ui::CFunctor1<ui::CScreenElement*, CLogonDialog> edit_functor;    // 0x0560
    ui::CDefaultFunctor<CLogonDialog> poll_functor;                   // 0x0578

    void LogOn(ui::CScreenElement* sender);
    void OnCancel(ui::CScreenElement* arg1);
    void OnPoll(ui::CScreenElement* arg1);
    std::string AskSerial();
    void ForgetLogin(bool close);
    void OnRejectedCharacter(ui::CScreenElement* sender);
};

// CLogonStatusDialog: "connecting ..."; logs on step by step.
struct CLogonStatusDialog : ui::CDialog {
    CLogonStatusDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                       const std::string& nameText, const std::string& passwordText, std::uint32_t newPlayer,
                       std::uint32_t rememberLogin);  // 0x43a5a0
    ~CLogonStatusDialog() noexcept(false) override;   // 0x44f780

    s3re::game::MenuSharedData* shared;                      // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;                // 0x00c4
    s3re::game::menus::CDrawThread* draw_thread;             // 0x00c8
    std::uint32_t state;                                     // 0x00cc OnPoll's step
    std::uint32_t state_time;                                // 0x00d0 timeGetTime() when the step began
    containers::SortedVector<std::string> servers;           // 0x00d4 the lobby servers' names
    std::uint8_t new_player;                                 // 0x00f0
    std::uint8_t remember;                                   // 0x00f1
    std::string name;                                        // 0x00f4
    std::string password;                                    // 0x0104
    ui::CStaticText status_text;                             // 0x0114
    ui::WithElement<ui::CTextButton> cancel_button;          // 0x0158
    ui::CDefaultFunctor<CLogonStatusDialog> poll_functor;    // 0x01f0
    ui::CDefaultFunctor<CLogonStatusDialog> cancel_functor;  // 0x0208

    void Close(std::uint32_t command);
    void OnCancel(ui::CScreenElement* arg1);
    void OnPoll(ui::CScreenElement* unused);
    void RunDownloadDialog();
};

// CDownloadDialog: downloads the patch files the lobby asks for.
struct CDownloadDialog : ui::CDialog {
    // 0x43cad0
    CDownloadDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, MenuSharedData* sharedData);
    ~CDownloadDialog() noexcept(false) override;  // 0x43d090

    s3re::game::menus::CDrawThread* draw_thread;                         // 0x00c0
    s3re::game::MenuSharedData* shared;                                  // 0x00c4
    s3re::game::gfx::CGraphicsData* graphics;                            // 0x00c8
    s3re::game::menus::CFTPThread* thread;                               // 0x00cc
    std::unique_ptr<ui::CStaticText> text;                               // 0x00d0
    std::unique_ptr<ui::CTextButton> button;                             // 0x00d4
    ui::CFunctor1<ui::CScreenElement*, CDownloadDialog> poll_functor;    // 0x00d8
    ui::CFunctor1<ui::CScreenElement*, CDownloadDialog> cancel_functor;  // 0x00f0

    void Cancel(ui::CScreenElement* arg1);
    void OnPoll(ui::CScreenElement* arg1);
};

// CCreatePlayerDialog: a new lobby player.
struct CCreatePlayerDialog : ui::CDialog {
    CCreatePlayerDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread);  // 0x43bf90
    ~CCreatePlayerDialog() noexcept(false) override;                                        // 0x44ec50

    s3re::game::menus::CDrawThread* owner;                // 0x00c0 the menu thread that runs it
    s3re::game::gfx::CGraphicsData* graphics;             // 0x00c4
    ui::WithElement<ui::CEditControl> name_edit;          // 0x00c8
    ui::WithElement<ui::CEditControl> password_edit;      // 0x0158
    ui::WithElement<ui::CEditControl> repeat_edit;        // 0x01e8
    ui::CStaticText name_caption;                         // 0x0278
    ui::CStaticText password_caption;                     // 0x02bc
    ui::CStaticText repeat_caption;                       // 0x0300
    ui::WithElement<ui::CTextButton> ok_button;           // 0x0344
    ui::WithElement<ui::CTextButton> cancel_button;       // 0x03d8
    ui::CDefaultFunctor<CCreatePlayerDialog> ok_functor;  // 0x0470

    void OnConfirm(ui::CScreenElement* arg1);
    void SetNameText(const std::string& text);
};

// CCreateGroupDialog: a new room.
struct CCreateGroupDialog : ui::CDialog {
    CCreateGroupDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread);  // 0x43d9a0
    ~CCreateGroupDialog() noexcept(false) override;                                        // 0x44efc0

    s3re::game::menus::CDrawThread* owner;                  // 0x00c0 the menu thread that runs it
    s3re::game::gfx::CGraphicsData* graphics;               // 0x00c4
    ui::WithElement<ui::CEditControl> name_edit;            // 0x00c8
    ui::WithElement<ui::CEditControl> description_edit;     // 0x0158
    ui::WithElement<ui::CEditControl> password_edit;        // 0x01e8
    ui::CStaticText name_caption;                           // 0x0278
    ui::CStaticText description_caption;                    // 0x02bc
    ui::CStaticText password_caption;                       // 0x0300
    ui::WithElement<ui::CTextButton> ok_button;             // 0x0344
    ui::WithElement<ui::CTextButton> cancel_button;         // 0x03d8
    ui::WithElement<ui::CTextButton> third_button;          // 0x046c
    ui::CDefaultFunctor<CCreateGroupDialog> ok_functor;     // 0x0500
    ui::CDefaultFunctor<CCreateGroupDialog> third_functor;  // 0x0518

    void OnConfirm(ui::CScreenElement* arg1);
    void OnThirdButton(ui::CScreenElement* arg1);
};

}  // namespace s3re::game

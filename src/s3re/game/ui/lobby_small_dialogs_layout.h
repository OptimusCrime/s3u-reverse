#pragma once

// The lobby's small dialogs (Dirk\LobbyDialogs.cpp), each up to its
// CScreenElement virtual base; the constructors are described in
// lobby_*_dialog.cpp.

#include "game/framework/string_member.h"
#include "game/ui/controls_layout.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {
struct MenuSharedData;
}
namespace s3re::game::gfx {
struct CGraphicsData;
}
namespace s3re::game::menus {
struct CDrawThread;
struct CFTPThread;
}
namespace s3re::game::ui {
struct CStaticText;
struct CTextButton;
}

namespace s3re::game {

#pragma pack(push, 1)

// CLogonDialog: name and password for the lobby.
struct CLogonDialog : ui::CDialog {
    CLogonDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                 std::uint8_t unknown, std::uint8_t fillIn, const msvc6::String* nameText,
                 const msvc6::String* passwordText, std::uint32_t remember);  // 0x438d70
    virtual ~CLogonDialog() noexcept(false);  // 0x44f340

    s3re::game::MenuSharedData* shared;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c8
    std::uint8_t unk_cc;  // 0x00cc
    std::uint8_t prefill;  // 0x00cd show the saved name
    std::uint8_t unk00ce[0x2];
    framework::StringMember name;  // 0x00d0
    framework::StringMember password;  // 0x00e0
    ui::CStaticText title;  // 0x00f0
    ui::CStaticText name_caption;  // 0x0134
    ui::CStaticText password_caption;  // 0x0178
    ui::WithElement<ui::CEditControl> name_edit;  // 0x01bc
    ui::WithElement<ui::CEditControl> password_edit;  // 0x024c
    ui::WithElement<ui::CTextButton> log_on_button;  // 0x02dc
    ui::WithElement<ui::CTextButton> button370;  // 0x0370 the default button
    ui::WithElement<ui::CTextButton> cancel_button;  // 0x0404
    ui::WithElement<ui::CTextButton> remember_box;  // 0x0498
    std::uint8_t unk052c[0x4];
    ui::CFunctor1<ui::CScreenElement*, CLogonDialog> log_on_functor;  // 0x0530
    ui::CFunctor1<ui::CScreenElement*, CLogonDialog> cancel_functor;  // 0x0548
    ui::CFunctor1<ui::CScreenElement*, CLogonDialog> edit_functor;  // 0x0560
    ui::CDefaultFunctor<CLogonDialog> poll_functor;  // 0x0578

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::CLogonDialog* Construct(s3re::game::gfx::CGraphicsData* graphics, s3re::game::menus::CDrawThread* drawThread, s3re::game::MenuSharedData* sharedData, std::uint32_t unkCC, std::uint32_t prefill, const s3re::msvc6::String* name, const s3re::msvc6::String* password, std::uint32_t remember, std::uint32_t mostDerived);
    void Destroy();
    void LogOn(s3re::game::ui::CScreenElement* sender);
    void OnCancel(std::uintptr_t arg2);
    void OnPoll(std::uintptr_t arg2);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CLogonDialog, name) == 0xd0);
static_assert(sizeof(void*) != 4 || offsetof(CLogonDialog, title) == 0xf0);
static_assert(sizeof(void*) != 4 || offsetof(CLogonDialog, password_edit) == 0x24c);
static_assert(sizeof(void*) != 4 || offsetof(CLogonDialog, log_on_button) == 0x2dc);
static_assert(sizeof(void*) != 4 || offsetof(CLogonDialog, button370) == 0x370);
static_assert(sizeof(void*) != 4 || offsetof(CLogonDialog, cancel_button) == 0x404);
static_assert(sizeof(void*) != 4 || offsetof(CLogonDialog, remember_box) == 0x498);
static_assert(sizeof(void*) != 4 || offsetof(CLogonDialog, log_on_functor) == 0x530);
static_assert(sizeof(void*) != 4 || sizeof(CLogonDialog) == 0x5b4);

// CLogonStatusDialog: "connecting ..."; logs on step by step.
struct CLogonStatusDialog : ui::CDialog {
    CLogonStatusDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                       const msvc6::String* nameText, const msvc6::String* passwordText, std::uint8_t newPlayer,
                       std::uint8_t rememberLogin);  // 0x43a5a0
    virtual ~CLogonStatusDialog() noexcept(false);  // 0x44f780

    s3re::game::MenuSharedData* shared;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c8
    std::uint32_t state;  // 0x00cc OnPoll's step
    std::uint32_t state_time;  // 0x00d0 timeGetTime() when the step began
    watcom::WCValSortedVector<msvc6::String> servers;  // 0x00d4 the lobby servers' names
    std::uint8_t new_player;  // 0x00f0
    std::uint8_t remember;  // 0x00f1
    std::uint8_t unk00f2[0x2];
    framework::StringMember name;  // 0x00f4
    framework::StringMember password;  // 0x0104
    ui::CStaticText status_text;  // 0x0114
    ui::WithElement<ui::CTextButton> cancel_button;  // 0x0158
    std::uint8_t unk01ec[0x4];
    ui::CDefaultFunctor<CLogonStatusDialog> poll_functor;  // 0x01f0
    ui::CDefaultFunctor<CLogonStatusDialog> cancel_functor;  // 0x0208

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Close(std::uint32_t command);
    s3re::game::CLogonStatusDialog* Construct(s3re::game::gfx::CGraphicsData* graphics, s3re::game::menus::CDrawThread* drawThread, s3re::game::MenuSharedData* sharedData, const s3re::msvc6::String* name, const s3re::msvc6::String* password, std::uint32_t newPlayer, std::uint32_t remember, std::uint32_t mostDerived);
    void Destroy();
    void OnCancel(std::uintptr_t arg2);
    std::uint32_t OnPoll(std::uintptr_t unused);
    void RunDownloadDialog();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CLogonStatusDialog, servers) == 0xd4);
static_assert(sizeof(void*) != 4 || offsetof(CLogonStatusDialog, name) == 0xf4);
static_assert(sizeof(void*) != 4 || offsetof(CLogonStatusDialog, status_text) == 0x114);
static_assert(sizeof(void*) != 4 || offsetof(CLogonStatusDialog, cancel_button) == 0x158);
static_assert(sizeof(void*) != 4 || offsetof(CLogonStatusDialog, poll_functor) == 0x1f0);
static_assert(sizeof(void*) != 4 || sizeof(CLogonStatusDialog) == 0x244);

// CDownloadDialog: downloads the patch files the lobby asks for.
struct CDownloadDialog : ui::CDialog {
    CDownloadDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, MenuSharedData* sharedData);  // 0x43cad0
    virtual ~CDownloadDialog() noexcept(false);  // 0x43d090

    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c0
    s3re::game::MenuSharedData* shared;  // 0x00c4
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c8
    s3re::game::menus::CFTPThread* thread;  // 0x00cc
    s3re::game::ui::CStaticText* text;  // 0x00d0
    s3re::game::ui::CTextButton* button;  // 0x00d4
    ui::CFunctor1<ui::CScreenElement*, CDownloadDialog> poll_functor;  // 0x00d8
    ui::CFunctor1<ui::CScreenElement*, CDownloadDialog> cancel_functor;  // 0x00f0

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Cancel(std::uintptr_t arg2);
    s3re::game::CDownloadDialog* Construct(s3re::game::gfx::CGraphicsData* graphics, s3re::game::menus::CDrawThread* drawThread, s3re::game::MenuSharedData* sharedData, std::uint32_t mostDerived);
    void Destroy();
    std::uint32_t OnPoll(std::uintptr_t arg2);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CDownloadDialog, poll_functor) == 0xd8);
static_assert(sizeof(void*) != 4 || sizeof(CDownloadDialog) == 0x12c);

// CCreatePlayerDialog: a new lobby player.
struct CCreatePlayerDialog : ui::CDialog {
    CCreatePlayerDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread);  // 0x43bf90
    virtual ~CCreatePlayerDialog() noexcept(false);  // 0x44ec50

    s3re::game::menus::CDrawThread* owner;  // 0x00c0 the menu thread that runs it
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    ui::WithElement<ui::CEditControl> name_edit;  // 0x00c8
    ui::WithElement<ui::CEditControl> password_edit;  // 0x0158
    ui::WithElement<ui::CEditControl> repeat_edit;  // 0x01e8
    ui::CStaticText name_caption;  // 0x0278
    ui::CStaticText password_caption;  // 0x02bc
    ui::CStaticText repeat_caption;  // 0x0300
    ui::WithElement<ui::CTextButton> ok_button;  // 0x0344
    ui::WithElement<ui::CTextButton> cancel_button;  // 0x03d8
    std::uint8_t unk046c[0x4];
    ui::CDefaultFunctor<CCreatePlayerDialog> ok_functor;  // 0x0470

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::CCreatePlayerDialog* Construct(s3re::game::gfx::CGraphicsData* graphics, s3re::game::menus::CDrawThread* owner, std::uint32_t mostDerived);
    void Destroy();
    std::uint32_t GetTexts(s3re::msvc6::String* name, s3re::msvc6::String* password);
    void OnConfirm(std::uintptr_t arg2);
    void SetNameText(const s3re::msvc6::String* text);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CCreatePlayerDialog, password_edit) == 0x158);
static_assert(sizeof(void*) != 4 || offsetof(CCreatePlayerDialog, repeat_edit) == 0x1e8);
static_assert(sizeof(void*) != 4 || offsetof(CCreatePlayerDialog, name_caption) == 0x278);
static_assert(sizeof(void*) != 4 || offsetof(CCreatePlayerDialog, cancel_button) == 0x3d8);
static_assert(sizeof(void*) != 4 || offsetof(CCreatePlayerDialog, ok_functor) == 0x470);
static_assert(sizeof(void*) != 4 || sizeof(CCreatePlayerDialog) == 0x4ac);

// CCreateGroupDialog: a new room.
struct CCreateGroupDialog : ui::CDialog {
    CCreateGroupDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread);  // 0x43d9a0
    virtual ~CCreateGroupDialog() noexcept(false);  // 0x44efc0

    s3re::game::menus::CDrawThread* owner;  // 0x00c0 the menu thread that runs it
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    ui::WithElement<ui::CEditControl> name_edit;  // 0x00c8
    ui::WithElement<ui::CEditControl> description_edit;  // 0x0158
    ui::WithElement<ui::CEditControl> password_edit;  // 0x01e8
    ui::CStaticText name_caption;  // 0x0278
    ui::CStaticText description_caption;  // 0x02bc
    ui::CStaticText password_caption;  // 0x0300
    ui::WithElement<ui::CTextButton> ok_button;  // 0x0344
    ui::WithElement<ui::CTextButton> cancel_button;  // 0x03d8
    ui::WithElement<ui::CTextButton> third_button;  // 0x046c
    ui::CDefaultFunctor<CCreateGroupDialog> ok_functor;  // 0x0500
    ui::CDefaultFunctor<CCreateGroupDialog> third_functor;  // 0x0518

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::CCreateGroupDialog* Construct(s3re::game::gfx::CGraphicsData* graphics, s3re::game::menus::CDrawThread* owner, std::uint32_t mostDerived);
    void Destroy();
    std::uint32_t GetTexts(s3re::msvc6::String* name, s3re::msvc6::String* description, s3re::msvc6::String* password);
    void OnConfirm(std::uintptr_t arg2);
    const s3re::game::gfx::GfxDword* OnThirdButton(std::uintptr_t arg2);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CCreateGroupDialog, description_edit) == 0x158);
static_assert(sizeof(void*) != 4 || offsetof(CCreateGroupDialog, password_edit) == 0x1e8);
static_assert(sizeof(void*) != 4 || offsetof(CCreateGroupDialog, name_caption) == 0x278);
static_assert(sizeof(void*) != 4 || offsetof(CCreateGroupDialog, cancel_button) == 0x3d8);
static_assert(sizeof(void*) != 4 || offsetof(CCreateGroupDialog, third_button) == 0x46c);
static_assert(sizeof(void*) != 4 || offsetof(CCreateGroupDialog, ok_functor) == 0x500);
static_assert(sizeof(void*) != 4 || sizeof(CCreateGroupDialog) == 0x554);

#pragma pack(pop)

}  // namespace s3re::game

#include "game/ui/logon_dialog_methods.h"
#include "game/ui/logon_status_dialog_methods.h"
#include "game/ui/download_dialog_methods.h"
#include "game/ui/create_player_dialog_methods.h"
#include "game/ui/create_group_dialog_methods.h"
#include "watcom/value_vector.h"

#pragma once

// The lobby's small dialogs (Dirk\LobbyDialogs.cpp), each up to its
// CScreenElement virtual base; the constructors are described in
// lobby_*_dialog.cpp.

#include "game/ui/controls_layout.h"
#include "msvc6/string.h"
#include "watcom/ptr_vector.h"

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
}
namespace s3re::game::ui {
struct CStaticText;
struct CTextButton;
}

namespace s3re::game {

#pragma pack(push, 1)

// CLogonDialog: name and password for the lobby.
struct CLogonDialog {
    ui::CDialog base;  // 0x0000
    s3re::game::MenuSharedData* shared;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    std::uint32_t draw_thread;  // 0x00c8 CDrawThread*
    std::uint8_t unk_cc;  // 0x00cc
    std::uint8_t prefill;  // 0x00cd show the saved name
    std::uint8_t unk00ce[0x2];
    msvc6::String name;  // 0x00d0
    msvc6::String password;  // 0x00e0
    ui::CStaticText title;  // 0x00f0
    ui::CStaticText name_caption;  // 0x0134
    ui::CStaticText password_caption;  // 0x0178
    ui::CEditControl name_edit;  // 0x01bc
    std::uint8_t unk0228[0x24];
    ui::CEditControl password_edit;  // 0x024c
    std::uint8_t unk02b8[0x24];
    ui::CTextButton log_on_button;  // 0x02dc
    std::uint8_t unk034c[0x24];
    ui::CTextButton button370;  // 0x0370 the default button
    std::uint8_t unk03e0[0x24];
    ui::CTextButton cancel_button;  // 0x0404
    std::uint8_t unk0474[0x24];
    ui::CTextButton remember_box;  // 0x0498
    std::uint8_t unk0508[0x28];
    std::uint8_t log_on_functor[0x18];  // 0x0530
    std::uint8_t cancel_functor[0x18];  // 0x0548
    std::uint8_t edit_functor[0x18];  // 0x0560
    std::uint8_t poll_functor[0x18];  // 0x0578
    std::uint8_t unk0590[0x4];

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(std::uintptr_t graphics, std::uint32_t drawThread, std::uint32_t sharedData, std::uint32_t unkCC, std::uint32_t prefill, const s3re::msvc6::String* name, const s3re::msvc6::String* password, std::uint32_t remember, std::uint32_t mostDerived);
    void LogOn(std::uint32_t arg);
    std::uint32_t OnCancel(std::uint32_t arg2);
    std::uint32_t OnPoll(std::uint32_t arg2);
    // </generated methods>
};
static_assert(offsetof(CLogonDialog, name) == 0xd0);
static_assert(offsetof(CLogonDialog, password_edit) == 0x24c);
static_assert(offsetof(CLogonDialog, log_on_button) == 0x2dc);
static_assert(offsetof(CLogonDialog, button370) == 0x370);
static_assert(offsetof(CLogonDialog, cancel_button) == 0x404);
static_assert(offsetof(CLogonDialog, remember_box) == 0x498);
static_assert(offsetof(CLogonDialog, log_on_functor) == 0x530);
static_assert(sizeof(CLogonDialog) == 0x594);

// CLogonStatusDialog: "connecting ..."; logs on step by step.
struct CLogonStatusDialog {
    ui::CDialog base;  // 0x0000
    s3re::game::MenuSharedData* shared;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c8
    std::uint32_t state;  // 0x00cc OnPoll's step
    std::uint32_t state_time;  // 0x00d0 timeGetTime() when the step began
    watcom::PtrVector servers;  // 0x00d4 of msvc6::String
    std::uint32_t servers_grow;  // 0x00ec
    std::uint8_t new_player;  // 0x00f0
    std::uint8_t remember;  // 0x00f1
    std::uint8_t unk00f2[0x2];
    msvc6::String name;  // 0x00f4
    msvc6::String password;  // 0x0104
    ui::CStaticText status_text;  // 0x0114
    ui::CTextButton cancel_button;  // 0x0158
    std::uint8_t unk01c8[0x28];
    std::uint8_t poll_functor[0x18];  // 0x01f0
    std::uint8_t cancel_functor[0x18];  // 0x0208
    std::uint8_t unk0220[0x4];

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Close(std::uint32_t command);
    std::uintptr_t Construct(std::uintptr_t graphics, std::uint32_t drawThread, std::uint32_t sharedData, const s3re::msvc6::String* name, const s3re::msvc6::String* password, std::uint32_t newPlayer, std::uint32_t remember, std::uint32_t mostDerived);
    std::uint32_t OnCancel(std::uint32_t arg2);
    std::uint32_t OnPoll(std::uint32_t unused);
    std::uint32_t RunDownloadDialog();
    // </generated methods>
};
static_assert(offsetof(CLogonStatusDialog, name) == 0xf4);
static_assert(offsetof(CLogonStatusDialog, poll_functor) == 0x1f0);
static_assert(sizeof(CLogonStatusDialog) == 0x224);

// CDownloadDialog: downloads the patch files the lobby asks for.
struct CDownloadDialog {
    ui::CDialog base;  // 0x0000
    std::uint32_t draw_thread;  // 0x00c0 CDrawThread*
    s3re::game::MenuSharedData* shared;  // 0x00c4
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c8
    std::uint32_t thread;  // 0x00cc CFTPThread*
    s3re::game::ui::CStaticText* text;  // 0x00d0
    s3re::game::ui::CTextButton* button;  // 0x00d4
    std::uint8_t poll_functor[0x18];  // 0x00d8
    std::uint8_t cancel_functor[0x18];  // 0x00f0
    std::uint8_t unk0108[0x4];

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Cancel(std::uint32_t arg2);
    std::uintptr_t Construct(std::uintptr_t graphics, std::uint32_t drawThread, std::uint32_t sharedData, std::uint32_t mostDerived);
    std::uint32_t OnPoll(std::uint32_t arg2);
    // </generated methods>
};
static_assert(sizeof(CDownloadDialog) == 0x10c);

// CCreatePlayerDialog: a new lobby player.
struct CCreatePlayerDialog {
    ui::CDialog base;  // 0x0000
    std::uint32_t owner;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    ui::CEditControl name_edit;  // 0x00c8
    std::uint8_t unk0134[0x24];
    ui::CEditControl password_edit;  // 0x0158
    std::uint8_t unk01c4[0x24];
    ui::CEditControl repeat_edit;  // 0x01e8
    std::uint8_t unk0254[0x24];
    ui::CStaticText name_caption;  // 0x0278
    ui::CStaticText password_caption;  // 0x02bc
    ui::CStaticText repeat_caption;  // 0x0300
    ui::CTextButton ok_button;  // 0x0344
    std::uint8_t unk03b4[0x24];
    ui::CTextButton cancel_button;  // 0x03d8
    std::uint8_t unk0448[0x28];
    std::uint8_t ok_functor[0x18];  // 0x0470
    std::uint8_t unk0488[0x4];

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(std::uintptr_t graphics, std::uint32_t owner, std::uint32_t mostDerived);
    std::uint32_t GetTexts(s3re::msvc6::String* name, s3re::msvc6::String* password);
    std::uint32_t OnConfirm(std::uint32_t arg2);
    std::uint32_t SetNameText(std::uint32_t text);
    // </generated methods>
};
static_assert(offsetof(CCreatePlayerDialog, password_edit) == 0x158);
static_assert(offsetof(CCreatePlayerDialog, repeat_edit) == 0x1e8);
static_assert(offsetof(CCreatePlayerDialog, name_caption) == 0x278);
static_assert(offsetof(CCreatePlayerDialog, cancel_button) == 0x3d8);
static_assert(offsetof(CCreatePlayerDialog, ok_functor) == 0x470);
static_assert(sizeof(CCreatePlayerDialog) == 0x48c);

// CCreateGroupDialog: a new room.
struct CCreateGroupDialog {
    ui::CDialog base;  // 0x0000
    std::uint32_t owner;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    ui::CEditControl edit_a;  // 0x00c8
    std::uint8_t unk0134[0x24];
    ui::CEditControl edit_b;  // 0x0158
    std::uint8_t unk01c4[0x24];
    ui::CEditControl edit_c;  // 0x01e8
    std::uint8_t unk0254[0x24];
    ui::CStaticText caption_a;  // 0x0278
    ui::CStaticText caption_b;  // 0x02bc
    ui::CStaticText caption_c;  // 0x0300
    ui::CTextButton ok_button;  // 0x0344
    std::uint8_t unk03b4[0x24];
    ui::CTextButton cancel_button;  // 0x03d8
    std::uint8_t unk0448[0x24];
    ui::CTextButton third_button;  // 0x046c
    std::uint8_t unk04dc[0x24];
    std::uint8_t ok_functor[0x18];  // 0x0500
    std::uint8_t third_functor[0x18];  // 0x0518
    std::uint8_t unk0530[0x4];

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(std::uintptr_t graphics, std::uint32_t owner, std::uint32_t mostDerived);
    std::uint32_t GetTexts(s3re::msvc6::String* a, s3re::msvc6::String* b, s3re::msvc6::String* c);
    std::uint32_t OnConfirm(std::uint32_t arg2);
    std::uint32_t OnThirdButton(std::uint32_t arg2);
    // </generated methods>
};
static_assert(offsetof(CCreateGroupDialog, edit_b) == 0x158);
static_assert(offsetof(CCreateGroupDialog, edit_c) == 0x1e8);
static_assert(offsetof(CCreateGroupDialog, caption_a) == 0x278);
static_assert(offsetof(CCreateGroupDialog, cancel_button) == 0x3d8);
static_assert(offsetof(CCreateGroupDialog, third_button) == 0x46c);
static_assert(offsetof(CCreateGroupDialog, ok_functor) == 0x500);
static_assert(sizeof(CCreateGroupDialog) == 0x534);

#pragma pack(pop)

}  // namespace s3re::game

#include "game/ui/logon_dialog_methods.h"
#include "game/ui/logon_status_dialog_methods.h"
#include "game/ui/download_dialog_methods.h"
#include "game/ui/create_player_dialog_methods.h"
#include "game/ui/create_group_dialog_methods.h"

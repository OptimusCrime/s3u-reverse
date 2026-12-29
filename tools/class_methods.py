"""The methods of the game's classes (standalone stage 4).

Our replacement of a member function is a free function (once the hook
jumped to it):

    std::uint32_t CGameData_TileSlope(CGameData* world, std::uint32_t x, std::uint32_t y)

This generates a method for each one, so that game code calls it as C++:

    world->TileSlope(x, y)

For each class in CLASSES:
- the method declarations inside its struct (between the generated-methods
  markers, which are added by hand with a new class);
- a header with the functions' declarations and the methods, each a
  call of the function. The struct's header includes it at its end
  (layout.h: through game/world.h).

A real C++ virtual class (docs/virtual_classes_plan.md) declares its virtual
functions by hand, in the original's slot order (`virtual ...;` or
`... override;`). A function of ours with such a name gets no declaration
here, only the definition: the virtual function calls it as the other methods
do.

Constructors and destructors are methods too (Construct, Destroy): our code
calls them where the original does. Functions without a method (parameters
of types not listed in TYPES, functions that have several
addresses or are wrapped by tooling) are listed by `skipped`.

Usage: python tools/class_methods.py gen|check|skipped   (check: part of
`inventory.py check`)
"""

import os
import re
import sys
import generated_file  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCES = os.path.join(ROOT, "src", "s3re")


class Class:
    def __init__(self, name, prefix, namespace, header, methods):
        self.name = name            # the struct
        self.prefixes = prefix.split("|")  # of its functions' names
        self.namespace = namespace  # the struct's
        self.header = header        # with the struct (and the markers)
        self.methods = methods      # the generated header


CLASSES = [
    Class("CGameData", "CGameData", "s3re::game", "game/layout.h", "game/world_methods.h"),
    Class("MapEffectTable", "MapEffects", "s3re::game::layout", "game/layout.h",
          "game/environment/map_effects_methods.h"),
    Class("GameSettings", "GameSettings", "s3re::game", "game/ui/game_settings_layout.h",
          "game/ui/game_settings_methods.h"),
    Class("CMapFile", "CMapFile", "s3re::game::fileformats", "game/fileformats/map_file.h",
          "game/fileformats/map_file_methods.h"),
    Class("CMapFileStream", "CMapFileStream", "s3re::game::fileformats", "game/fileformats/map_file.h",
          "game/fileformats/map_file_stream_methods.h"),
    Class("MenuSharedData", "CMenuSharedData", "s3re::game", "game/net/menu_shared_layout.h",
          "game/net/menu_shared_methods.h"),
    Class("CDrawer", "CDrawer", "s3re::game", "game/graphics/drawer_layout.h", "game/graphics/drawer_methods.h"),
    Class("CLogicThread", "CLogicThread", "s3re::game", "game/logic/logic_thread_layout.h",
          "game/logic/logic_thread_methods.h"),
    Class("GameConfig", "GameConfig", "s3re::game", "game/globals.h", "game/framework/game_config_methods.h"),
    Class("DirkPlayer", "DirkPlayer", "s3re::game", "game/ui/game_settings_layout.h",
          "game/ui/dirk_player_methods.h"),
    Class("MapEffect", "MapEffect", "s3re::game::layout", "game/layout.h",
          "game/environment/map_effect_methods.h"),
    Class("NetThread", "CNetThread", "s3re::game::net", "game/net/net_thread_layout.h",
          "game/net/net_thread_methods.h"),
    Class("LobbySession", "LobbyClient_CLobbySession", "s3re::game::lobby", "game/net/lobby_client_layout.h",
          "game/net/lobby_session_methods.h"),
    Class("SiteTree", "AI_SiteTree", "s3re::game::ai", "game/ai/ai_layout.h",
          "game/ai/ai_site_tree_methods.h"),
    Class("WrappedPos", "AI_WrappedPos", "s3re::game::ai", "game/ai/ai_layout.h",
          "game/ai/ai_wrapped_pos_methods.h"),
    Class("AiLandEvaluation", "AI_CEvaLand", "s3re::game::ai", "game/ai/ai_layout.h",
          "game/ai/ai_land_evaluation_methods.h"),
    Class("AiGroupOrders", "AI_Army", "s3re::game::ai", "game/ai/ai_layout.h",
          "game/ai/ai_group_orders_methods.h"),
    Class("AiCommandSender", "AI", "s3re::game::ai", "game/ai/ai_layout.h",
          "game/ai/ai_command_sender_methods.h"),
    Class("CControl", "CControl", "s3re::game::ui", "game/ui/screen_element_layout.h",
          "game/ui/control_methods.h"),
    Class("ListColumn", "CColumn", "s3re::game", "game/ui/ui_control_fields.h", "game/ui/list_column_methods.h"),
    Class("CStaticFrame", "CStaticFrame", "s3re::game::ui", "game/ui/controls_layout.h",
          "game/ui/static_frame_methods.h"),
    Class("CStaticColorIndexedFrame", "CStaticColorIndexedFrame", "s3re::game::ui", "game/ui/controls_layout.h",
          "game/ui/static_indexed_frame_methods.h"),
    Class("ListLine", "CLine", "s3re::game", "game/ui/ui_control_fields.h", "game/ui/list_line_methods.h"),
    Class("CVScrollBar", "CVScrollBar", "s3re::game", "game/ui/controls_layout.h", "game/ui/scroll_bar_methods.h"),
    Class("CProgressBar", "CProgressBar", "s3re::game::ui", "game/ui/controls_layout.h",
          "game/ui/progress_bar_methods.h"),
    Class("CScreen", "CScreen", "s3re::game::ui", "game/ui/screen_element_layout.h", "game/ui/screen_methods.h"),
    Class("CUpDown", "CUpDown", "s3re::game", "game/ui/controls_layout.h", "game/ui/up_down_methods.h"),
    Class("CButton", "CButton", "s3re::game", "game/ui/ui_control_fields.h", "game/ui/button_methods.h"),
    Class("CSimpleSurface", "DirectX_CSimpleSurface", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/simple_surface_methods.h"),
    Class("CSurface", "DirectX_CSurface", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/surface_methods.h"),
    Class("CLMGeneric", "Lobby_CLMGeneric", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/net/lobby_generic_message_methods.h"),
    Class("CLMMessageBlock", "Lobby_CLMMessageBlock", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/net/lobby_message_block_methods.h"),
    Class("CScreenElement", "CScreenElement", "s3re::game::ui", "game/ui/screen_element_layout.h",
          "game/ui/screen_element_methods.h"),
    Class("CScreenGroup", "CScreenGroup", "s3re::game::ui", "game/ui/screen_element_layout.h",
          "game/ui/screen_group_methods.h"),
    Class("CStaticText", "CStaticText", "s3re::game::ui", "game/ui/screen_element_layout.h",
          "game/ui/static_text_methods.h"),
    Class("CAnimatedButton", "CAnimatedButton", "s3re::game::ui", "game/ui/controls_layout.h",
          "game/ui/animated_button_methods.h"),
    Class("CStaticImage", "CStaticImage", "s3re::game::ui", "game/ui/controls_layout.h",
          "game/ui/static_image_methods.h"),
    Class("CStaticSurface", "CStaticSurface", "s3re::game::ui", "game/ui/controls_layout.h",
          "game/ui/static_surface_methods.h"),
    Class("CGraphicsData", "CGraphicsData", "s3re::game::gfx", "game/graphics/gfx_layout.h",
          "game/graphics/graphics_data_methods.h"),
    Class("Group", "LobbyClient_CGroup", "s3re::game::lobby", "game/net/lobby_client_layout.h",
          "game/net/lobby_group_methods.h"),
    Class("Player", "LobbyClient_CPlayer", "s3re::game::lobby", "game/net/lobby_client_layout.h",
          "game/net/lobby_player_methods.h"),
    Class("PrivateChat", "LobbyClient_CPrivateChat", "s3re::game::lobby", "game/net/lobby_client_layout.h",
          "game/net/lobby_private_chat_methods.h"),
    Class("ComputerPlayer", "CComputerPlayer", "s3re::game::ai", "game/ai/ai_layout.h",
          "game/ai/computer_player_methods.h"),
    Class("CGameNetSession", "DirectX_CGameNetSession", "s3re::game::framework", "game/framework/netsession_layout.h",
          "game/framework/game_net_session_methods.h"),
    Class("CDrawThread", "MenuDrawThread", "s3re::game::menus", "game/ui/menus_layout.h",
          "game/ui/menu_draw_thread_methods.h"),
    Class("CRegistryKey", "Win32_CRegistryKey", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/registry_key_methods.h"),
    Class("CSoundData", "CSoundData", "s3re::game::sound", "game/sound/sound_layout.h",
          "game/sound/sound_data_methods.h"),
    Class("CGameDrawer", "DirectX_CGameDrawer", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/game_drawer_methods.h"),
    Class("CPlayer", "DirectX_CPlayer", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/directplay_player_methods.h"),
    Class("CDirectSoundBuffer", "DirectX_CDirectSoundBuffer", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/sound_buffer_methods.h"),
    Class("CPrimaryBuffer", "DirectX_CPrimaryBuffer", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/primary_buffer_methods.h"),
    Class("CSecondaryBuffer", "DirectX_CSecondaryBuffer", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/secondary_buffer_methods.h"),
    Class("CSoundEffectBuffer", "DirectX_CSoundEffectBuffer", "s3re::game::framework",
          "game/framework/framework_layout.h", "game/framework/sound_effect_buffer_methods.h"),
    Class("CDirectDraw", "DirectX_CDirectDraw", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/directdraw_methods.h"),
    Class("CConnectionShortcut", "DirectX_CConnectionShortcut", "s3re::game::framework", "game/framework/running_session.h",
          "game/framework/connection_shortcut_methods.h"),
    Class("CRunningSession", "DirectX_CRunningSession", "s3re::game::framework", "game/framework/running_session.h",
          "game/framework/running_session_methods.h"),
    Class("CTextSurface", "CTextSurface", "s3re::game", "game/graphics/text_surface.h",
          "game/graphics/text_surface_methods.h"),
    Class("CMouseSurface", "CMouseSurface", "s3re::game::gfx", "game/graphics/mouse_surface_layout.h",
          "game/graphics/mouse_surface_methods.h"),
    Class("CDirectPlay", "DirectX_CDirectPlay", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/directplay_methods.h"),
    Class("CSoundEffect", "DirectX_CSoundEffect", "s3re::game::framework", "game/framework/directx_sound_layout.h",
          "game/framework/sound_effect_methods.h"),
    Class("CMemoryBlock", "Lobby_MemoryBlock", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/memory_block_methods.h"),
    Class("CFileMapping", "Win32_CFileMapping", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/file_mapping_methods.h"),
    Class("LobbyClient", "LobbyClient_CLobbyClient", "s3re::game::lobby", "game/net/lobby_client_layout.h",
          "game/net/lobby_client_methods.h"),
    Class("CLobbyServer", "LobbyClient_CLobbyServer", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/lobby_server_methods.h"),
    Class("ChatMessage", "LobbyClient_CChatMessage", "s3re::game::lobby", "game/net/lobby_client_layout.h",
          "game/net/chat_message_methods.h"),
    Class("CDirectSound", "DirectX_CDirectSound", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/directsound_methods.h"),
    Class("CMemorySoundFile", "DirectX_CMemorySoundFile", "s3re::game::framework", "game/framework/directx_sound_layout.h",
          "game/framework/memory_sound_file_methods.h"),
    Class("COverlaySurface", "DirectX_COverlaySurface", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/overlay_surface_methods.h"),
    Class("COffscreenSurface", "DirectX_COffscreenSurface", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/offscreen_surface_methods.h"),
    Class("NetSession", "CNetSession", "s3re::game::net", "game/net/net_session_layout.h",
          "game/net/net_session_methods.h"),
    Class("CCriticalSection", "Win32_CCriticalSection", "s3re::game::framework", "game/framework/thread_layout.h",
          "game/framework/critical_section_methods.h"),
    Class("CLock", "Win32_CLock", "s3re::game::framework", "game/framework/thread_layout.h",
          "game/framework/lock_methods.h"),
    Class("CWin32Handle", "Win32_CWin32Handle", "s3re::game::framework", "game/framework/thread_layout.h",
          "game/framework/win32_handle_methods.h"),
    Class("CWin32Waitable", "Win32_CWin32Waitable", "s3re::game::framework", "game/framework/thread_layout.h",
          "game/framework/waitable_methods.h"),
    Class("CEvent", "Win32_CEvent", "s3re::game::framework", "game/framework/thread_layout.h",
          "game/framework/event_methods.h"),
    Class("CThread", "Win32_CThread", "s3re::game::framework", "game/framework/thread_layout.h",
          "game/framework/thread_methods.h"),
    Class("CGroupControl", "CGroupControl", "s3re::game::ui", "game/ui/screen_element_layout.h",
          "game/ui/group_control_methods.h"),
    Class("CDialog", "CDialog", "s3re::game::ui", "game/ui/controls_layout.h",
          "game/ui/dialog_methods.h"),
    Class("CListBox", "CListBox", "s3re::game::ui", "game/ui/controls_layout.h",
          "game/ui/list_box_methods.h"),
    Class("CTextView", "CTextView", "s3re::game::ui", "game/ui/controls_layout.h",
          "game/ui/text_view_methods.h"),
    Class("CListView", "CListView", "s3re::game::ui", "game/ui/controls_layout.h",
          "game/ui/list_view_methods.h"),
    Class("CEditControl", "CEditControl", "s3re::game::ui", "game/ui/controls_layout.h",
          "game/ui/edit_control_methods.h"),
    Class("CImageButton", "CImageButton", "s3re::game::ui", "game/ui/controls_layout.h",
          "game/ui/image_button_methods.h"),
    Class("CTextButton", "CTextButton", "s3re::game::ui", "game/ui/controls_layout.h",
          "game/ui/text_button_methods.h"),
    Class("CDropdown", "CDropdown", "s3re::game", "game/ui/controls_layout.h",
          "game/ui/dropdown_methods.h"),
    Class("CLobbyManager", "CLobbyManager", "s3re::game", "game/ui/lobby_manager_layout.h",
          "game/ui/lobby_manager_methods.h"),
    Class("CLobbyDialog", "CLobbyDialog", "s3re::game", "game/ui/lobby_dialog_layout.h",
          "game/ui/lobby_dialog_methods.h"),
    Class("CLogonDialog", "CLogonDialog", "s3re::game", "game/ui/lobby_small_dialogs_layout.h",
          "game/ui/logon_dialog_methods.h"),
    Class("CLogonStatusDialog", "CLogonStatusDialog", "s3re::game", "game/ui/lobby_small_dialogs_layout.h",
          "game/ui/logon_status_dialog_methods.h"),
    Class("CDownloadDialog", "CDownloadDialog", "s3re::game", "game/ui/lobby_small_dialogs_layout.h",
          "game/ui/download_dialog_methods.h"),
    Class("CCreatePlayerDialog", "CCreatePlayerDialog", "s3re::game", "game/ui/lobby_small_dialogs_layout.h",
          "game/ui/create_player_dialog_methods.h"),
    Class("CCreateGroupDialog", "CCreateGroupDialog", "s3re::game", "game/ui/lobby_small_dialogs_layout.h",
          "game/ui/create_group_dialog_methods.h"),
    Class("SocketAddress", "Lobby_CSocketAddress", "s3re::game::lobby", "game/net/socket_address.h",
          "game/net/socket_address_methods.h"),
    Class("PlayerProtocol", "Lobby_CPlayerProtocol", "s3re::game::lobby_protocol", "game/net/protocol_layout.h",
          "game/net/player_protocol_methods.h"),
    Class("LobbyProtocol", "Lobby_CLobbyProtocol", "s3re::game::lobby_protocol", "game/net/protocol_layout.h",
          "game/net/lobby_protocol_methods.h"),
    Class("CGameThread", "DirectX_CGameThread", "s3re::game::framework", "game/framework/thread_layout.h",
          "game/framework/game_thread_methods.h"),
    Class("CGameDrawThread", "DirectX_CGameDrawThread", "s3re::game::framework", "game/framework/thread_layout.h",
          "game/framework/game_draw_thread_methods.h"),
    Class("CDrawThread", "CDrawThread", "s3re::game::gfx", "game/graphics/draw_thread_layout.h",
          "game/graphics/draw_thread_methods.h"),
    Class("CGameSetupDialog", "CGameSetupDialog", "s3re::game", "game/ui/menu_dialogs_layout.h",
          "game/ui/game_setup_dialog_methods.h"),
    Class("CMapSelectDialog", "CMapSelectDialog", "s3re::game", "game/ui/menu_dialogs_layout.h",
          "game/ui/map_select_dialog_methods.h"),
    Class("CGameLaunchDialog", "CGameLaunchDialog", "s3re::game", "game/ui/menu_dialogs_layout.h",
          "game/ui/game_launch_dialog_methods.h"),
    Class("CConnectionDialog", "CConnectionDialog", "s3re::game", "game/ui/menu_dialogs_layout.h",
          "game/ui/connection_dialog_methods.h"),
    Class("CLoadGameDialog", "CLoadGameDialog", "s3re::game", "game/ui/menu_dialogs_layout.h",
          "game/ui/load_game_dialog_methods.h"),
    Class("CNetThread", "MenuCNetThread", "s3re::game::menus", "game/net/menu_net_thread_layout.h",
          "game/net/menu_net_thread_methods.h"),
    Class("CMainMenu", "CMainMenu", "s3re::game", "game/ui/screen_dialogs_layout.h",
          "game/ui/main_menu_methods.h"),
    Class("CNationSelectDialog", "CNationSelectDialog", "s3re::game", "game/ui/screen_dialogs_layout.h",
          "game/ui/nation_select_dialog_methods.h"),
    Class("CCampaignDialog", "CCampaignDialog", "s3re::game", "game/ui/screen_dialogs_layout.h",
          "game/ui/campaign_dialog_methods.h"),
    Class("CBriefingDialog", "CBriefingDialog", "s3re::game", "game/ui/screen_dialogs_layout.h",
          "game/ui/briefing_dialog_methods.h"),
    Class("CGameStatsDialog", "CGameStatsDialog", "s3re::game", "game/ui/screen_dialogs_layout.h",
          "game/ui/game_stats_dialog_methods.h"),
    Class("CCampaignEndDialog", "CCampaignEndDialog", "s3re::game", "game/ui/screen_dialogs_layout.h",
          "game/ui/campaign_end_dialog_methods.h"),
    Class("CCreditsDialog", "CCreditsDialog", "s3re::game", "game/ui/screen_dialogs_layout.h",
          "game/ui/credits_dialog_methods.h"),
    Class("CMessageBox", "CMessageBox", "s3re::game", "game/ui/screen_dialogs_layout.h",
          "game/ui/message_box_methods.h"),
    Class("GfxDword", "GfxDword", "s3re::game::gfx", "game/graphics/gfx_records.h",
          "game/graphics/gfx_dword_methods.h"),
    Class("SequenceFrame", "SequenceFrame", "s3re::game::gfx", "game/graphics/gfx_records.h",
          "game/graphics/sequence_frame_methods.h"),
    Class("Point16", "Point16", "s3re::game::gfx", "game/graphics/gfx_records.h",
          "game/graphics/point16_methods.h"),
    Class("CSiedlerMainWindow", "CSiedlerMainWindow", "s3re::game", "game/framework/main_window_layout.h",
          "game/framework/main_window_methods.h"),
    Class("CConsoleThread", "CConsoleThread", "s3re::game", "game/framework/console_thread_layout.h",
          "game/framework/console_thread_methods.h"),
    Class("BlackBoardNote", "BLACK_BOARD_NOTE", "s3re::game::ai", "game/ai/ai_layout.h",
          "game/ai/black_board_note_methods.h"),
    Class("HouseGroundRequestNote", "HOUSE_GROUND_REQUEST_NOTE", "s3re::game::ai", "game/ai/ai_layout.h",
          "game/ai/house_ground_request_note_methods.h"),
    Class("EconomyAgent", "T_ECONOMY_AGENT", "s3re::game::ai", "game/ai/ai_layout.h",
          "game/ai/economy_agent_methods.h"),
    Class("CTeam", "CTeam", "s3re::game", "game/ui/game_settings_layout.h",
          "game/ui/team_methods.h"),
    Class("CDirectInputDevice", "DirectX_CDirectInputDevice", "s3re::game::framework", "game/framework/directx_input_layout.h",
          "game/framework/direct_input_device_methods.h"),
    Class("CDIMouse", "DirectX_CDIMouse", "s3re::game::framework", "game/framework/directx_input_layout.h",
          "game/framework/direct_input_mouse_methods.h"),
    Class("CInternetHandle", "Win32_CInternetHandle", "s3re::game::framework", "game/framework/win32_internet_layout.h",
          "game/framework/internet_handle_methods.h"),
    Class("CFTPSession", "Win32_CFTPSession", "s3re::game::framework", "game/framework/win32_internet_layout.h",
          "game/framework/ftp_session_methods.h"),
    Class("CCDAudio", "Win32_CCDAudio", "s3re::game::framework", "game/framework/win32_cdaudio_layout.h",
          "game/framework/cd_audio_methods.h"),
    Class("DirectDrawDevice", "DirectX_CDirectDrawDevice", "s3re::game::framework", "game/framework/directdraw_device_layout.h",
          "game/framework/directdraw_device_methods.h"),
    Class("CException", "Win32_CException", "s3re::game::framework", "game/framework/exceptions.h",
          "game/framework/exception_methods.h"),
    Class("CMessageQueue", "Win32_CMessageQueue", "s3re::game::framework", "game/framework/thread_layout.h",
          "game/framework/message_queue_methods.h"),
    Class("CWindowBase", "Win32_CWindowBase", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/window_base_methods.h"),
    Class("CWindow", "Win32_CWindow", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/window_methods.h"),
    Class("CMainWindow", "Win32_CMainWindow", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/win32_main_window_methods.h"),
    Class("CDirectXMainWindow", "DirectX_CDirectXMainWindow", "s3re::game::framework",
          "game/framework/framework_layout.h", "game/framework/directx_main_window_methods.h"),
    Class("CGameMainWindow", "DirectX_CGameMainWindow", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/game_main_window_methods.h"),
    Class("SessionPlayerIndex", "DirectX_CPlayerIndex", "s3re::game::framework", "game/framework/netsession_layout.h",
          "game/framework/session_player_index_methods.h"),
    Class("CUDPSession", "Lobby_CUDPSession", "s3re::game::lobby", "game/net/lobby_udp_session_layout.h",
          "game/net/lobby_udp_session_methods.h"),
    Class("CEventFile", "CEventFile", "s3re::game::net", "game/net/event_file_layout.h",
          "game/net/event_file_methods.h"),
    Class("CAnnounceType", "CAnnounceType", "s3re::game::net", "game/net/net_help_layout.h",
          "game/net/announce_type_methods.h"),
    Class("CRequestType", "CRequestType", "s3re::game::net", "game/net/net_help_layout.h",
          "game/net/request_type_methods.h"),
    Class("CExecuteType", "CExecuteType", "s3re::game::net", "game/net/net_help_layout.h",
          "game/net/execute_type_methods.h"),
    Class("IsvSList", "WCIsvSListBase", "s3re::watcom", "watcom/isv_slist.h",
          "watcom/isv_slist_methods.h"),
    Class("SkipNonTempBase", "WCSkipNonTempBase", "s3re::watcom", "watcom/skip_list.h",
          "watcom/skip_list_methods.h"),
    Class("CObject", "Win32_CObject", "s3re::game::framework", "game/framework/object.h",
          "game/framework/object_methods.h"),
    Class("CMessagedThread", "Win32_CMessagedThread", "s3re::game::framework", "game/framework/thread_layout.h",
          "game/framework/messaged_thread_methods.h"),
    Class("PlayerIndex", "Lobby_CPlayerIndex", "s3re::game::lobby_protocol", "game/net/protocol_layout.h",
          "game/net/player_index_methods.h"),
    Class("CDrawer", "MenuDrawer", "s3re::game::menus", "game/ui/menus_layout.h",
          "game/ui/menu_drawer_methods.h"),
    Class("CFTPThread", "CFTPThread", "s3re::game::menus", "game/net/ftp_thread_layout.h",
          "game/net/ftp_thread_methods.h"),
    Class("LobbyIdObject", "LobbyIdObject", "s3re::game::framework", "game/framework/framework_layout.h",
          "game/framework/lobby_id_object_methods.h"),
    Class("IsvSListIter", "WCIsvSListIter", "s3re::watcom", "watcom/isv_slist.h",
          "watcom/isv_slist_iter_methods.h"),
    Class("PtrVector", "PtrVector", "s3re::watcom", "watcom/ptr_vector.h", "watcom/ptr_vector_methods.h"),
    Class("String", "String", "s3re::msvc6", "msvc6/string.h", "msvc6/string_methods.h"),
    Class("WString", "WString", "s3re::msvc6", "msvc6/wstring.h", "msvc6/wstring_methods.h"),
]
# Types of parameters besides the standard ones, with their full names; a new
# one also goes into game/class_types.h.
TYPES = {"menus::CNetThread": "s3re::game::menus::CNetThread", "CGameThread": "s3re::game::framework::CGameThread",
         "CGraphicsData": "s3re::game::gfx::CGraphicsData", "menus::CDrawThread": "s3re::game::menus::CDrawThread",
         "MenuSharedData": "s3re::game::MenuSharedData", "CSurface": "s3re::game::framework::CSurface",
         "SurfaceDesc": "s3re::game::ddraw::SurfaceDesc", "PixelFormat": "s3re::game::ddraw::PixelFormat", "Guid": "s3re::game::framework::Guid", "String": "s3re::msvc6::String", "WString": "s3re::msvc6::WString",
         "CMapFile": "s3re::game::fileformats::CMapFile", "ChunkHeader": "s3re::game::fileformats::ChunkHeader", "VectorBase": "s3re::watcom::VectorBase", "StringVector": "s3re::watcom::StringVector",
         "PtrVector": "s3re::watcom::PtrVector", "TerrainGrid": "s3re::game::TerrainGrid",
         "MapEffect": "s3re::game::layout::MapEffect", "CGameData": "s3re::game::CGameData",
         "DrawDataView": "s3re::game::DrawDataView", "SiteTree": "s3re::game::ai::SiteTree",
         "SiteTreeNode": "s3re::game::ai::SiteTreeNode", "AiArea": "s3re::game::ai::AiArea",
         "WrappedPos": "s3re::game::ai::WrappedPos", "DirkPlayer": "s3re::game::DirkPlayer", "CSiedlerMainWindow": "s3re::game::CSiedlerMainWindow",
         "framework::Win32Handle": "s3re::game::framework::Win32Handle", "GameSettings": "s3re::game::GameSettings",
         "ListColumn": "s3re::game::ListColumn", "ListLine": "s3re::game::ListLine",
         "CEditControl": "s3re::game::ui::CEditControl", "CellCallback": "s3re::game::ui::CellCallback", "CStaticText": "s3re::game::ui::CStaticText",
         "CImageButton": "s3re::game::ui::CImageButton", "CUpDown": "s3re::game::CUpDown",
         "CStaticImage": "s3re::game::ui::CStaticImage", "CStaticFrame": "s3re::game::ui::CStaticFrame",
         "CStaticColorIndexedFrame": "s3re::game::ui::CStaticColorIndexedFrame",
         "CCriticalSection": "s3re::game::framework::CCriticalSection",
         "CScreenElement": "s3re::game::ui::CScreenElement", "U": "std::uint32_t", "D": "std::uint32_t", "Dword": "std::uint32_t",
         "Group": "s3re::game::lobby::Group", "ChatMessageVector": "s3re::game::lobby::ChatMessageVector",
         "GroupVector": "s3re::game::lobby::GroupVector", "StatusMessage": "s3re::game::lobby::StatusMessage", "CLobbyManager": "s3re::game::CLobbyManager", "CListBox": "s3re::game::ui::CListBox", "CListView": "s3re::game::ui::CListView", "PlayerVector": "s3re::game::lobby::PlayerVector", "PrivateChatVector": "s3re::game::lobby::PrivateChatVector", "LobbyClient": "s3re::game::lobby::LobbyClient", "GroupRecord": "s3re::game::lobby::GroupRecord", "PixelRect": "s3re::PixelRect",
         # DirectInput 3 (game/framework/direct_input.h, included by the class's header).
         "WindowHandle": "s3re::WindowHandle", "RegistryKeyHandle": "s3re::RegistryKeyHandle", 
         "PropertyId": "s3re::game::framework::PropertyId",
         "DirectInputEvent": "s3re::game::framework::DirectInputEvent", "DirectInputDataFormat": "s3re::game::framework::DirectInputDataFormat",
         "DirectInputPropertyHeader": "s3re::game::framework::DirectInputPropertyHeader",
         "CDialog": "s3re::game::ui::CDialog", "Message": "s3re::game::ui::Message",
         "MessageQueue": "s3re::game::MessageQueue",
         "BlackBoardAgent": "s3re::game::ai::BlackBoardAgent",
         "BlackBoardNote": "s3re::game::ai::BlackBoardNote",
         "Surface": "s3re::game::ddraw::Surface",
         "DeviceContext": "s3re::game::ddraw::DeviceContext",
         "SecurityAttributes": "s3re::SecurityAttributes",
         "CDirectDraw": "s3re::game::framework::CDirectDraw",
         "CDirectPlay": "s3re::game::framework::CDirectPlay",
         "CDirectSoundBuffer": "s3re::game::framework::CDirectSoundBuffer",
         "CPrimaryBuffer": "s3re::game::framework::CPrimaryBuffer",
         "CSecondaryBuffer": "s3re::game::framework::CSecondaryBuffer",
         "WaveFormat": "s3re::game::framework::WaveFormat",
         "CEvent": "s3re::game::framework::CEvent",
         "CException": "s3re::game::framework::CException",
         "CLMGeneric": "s3re::game::framework::CLMGeneric",
         "CLMMessageBlock": "s3re::game::framework::CLMMessageBlock",
         "CLobbyServer": "s3re::game::framework::CLobbyServer",
         "CPlayer": "s3re::game::framework::CPlayer",
         "CRegistryValueInfo": "s3re::game::framework::CRegistryValueInfo",
         "CRunningSession": "s3re::game::framework::CRunningSession",
         "CSoundEffectBuffer": "s3re::game::framework::CSoundEffectBuffer",
         "CStructuredException": "s3re::game::framework::CStructuredException",
         "LobbyIdObject": "s3re::game::framework::LobbyIdObject",
         "SessionDescription": "s3re::game::framework::SessionDescription",
         "CMouseSurface": "s3re::game::gfx::CMouseSurface",
         "ChatMessage": "s3re::game::lobby::ChatMessage",
         "ImageDescription": "s3re::game::lobby::ImageDescription",
         "LobbySession": "s3re::game::lobby::LobbySession",
         "Player": "s3re::game::lobby::Player",
         "SocketAddress": "s3re::game::lobby::SocketAddress",
         "PlayerIndex": "s3re::game::lobby_protocol::PlayerIndex",
         "NetSession": "s3re::game::net::NetSession",
         "CBriefingDialog": "s3re::game::CBriefingDialog",
         "CButton": "s3re::game::CButton",
         "CCampaignDialog": "s3re::game::CCampaignDialog",
         "CCampaignEndDialog": "s3re::game::CCampaignEndDialog",
         "CConnectionDialog": "s3re::game::CConnectionDialog",
         "CCreateGroupDialog": "s3re::game::CCreateGroupDialog",
         "CCreatePlayerDialog": "s3re::game::CCreatePlayerDialog",
         "CCreditsDialog": "s3re::game::CCreditsDialog",
         "CDownloadDialog": "s3re::game::CDownloadDialog",
         "CDropdown": "s3re::game::CDropdown",
         "CGameLaunchDialog": "s3re::game::CGameLaunchDialog",
         "CGameSetupDialog": "s3re::game::CGameSetupDialog",
         "CGameStatsDialog": "s3re::game::CGameStatsDialog",
         "CLoadGameDialog": "s3re::game::CLoadGameDialog",
         "CLobbyDialog": "s3re::game::CLobbyDialog",
         "CLogonDialog": "s3re::game::CLogonDialog",
         "CLogonStatusDialog": "s3re::game::CLogonStatusDialog",
         "CMainMenu": "s3re::game::CMainMenu",
         "CMapSelectDialog": "s3re::game::CMapSelectDialog",
         "CMessageBox": "s3re::game::CMessageBox",
         "CNationSelectDialog": "s3re::game::CNationSelectDialog",
         "CVScrollBar": "s3re::game::CVScrollBar",
         "AiArmyState": "s3re::game::ai::AiArmyState",
         "CreditsView": "s3re::game::credits::CreditsView",
         "FileData": "s3re::game::credits::FileData",
         "CConnectionShortcut": "s3re::game::framework::CConnectionShortcut",
         "CDirectSoundException": "s3re::game::framework::CDirectSoundException",
         "CFileMapping": "s3re::game::framework::CFileMapping",
         "DirectSound": "s3re::game::framework::DirectSound",
         "DirectSoundBuffer": "s3re::game::framework::DirectSoundBuffer",
         "CGameDrawThread": "s3re::game::framework::CGameDrawThread",
         "CGameNetSession": "s3re::game::framework::CGameNetSession",
         "CHResult": "s3re::game::framework::CHResult",
         "CLock": "s3re::game::framework::CLock",
         "CMemoryBlock": "s3re::game::framework::CMemoryBlock",
         "CMemorySoundFile": "s3re::game::framework::CMemorySoundFile",
         "CMessageQueue": "s3re::game::framework::CMessageQueue",
         "COffscreenSurface": "s3re::game::framework::COffscreenSurface",
         "COverlaySurface": "s3re::game::framework::COverlaySurface",
         "CPrimaryFlipSurface": "s3re::game::framework::CPrimaryFlipSurface",
         "CPrimarySurface": "s3re::game::framework::CPrimarySurface",
         "CRegistryKey": "s3re::game::framework::CRegistryKey",
         "CSimpleSurface": "s3re::game::framework::CSimpleSurface",
         "CSoundFile": "s3re::game::framework::CSoundFile",
         "CThread": "s3re::game::framework::CThread",
         "CWin32Waitable": "s3re::game::framework::CWin32Waitable",
         "CWin32Handle": "s3re::game::framework::CWin32Handle",
         "CFile": "s3re::game::framework::CFile",
         "CWindowBase": "s3re::game::framework::CWindowBase",
         "CWindow": "s3re::game::framework::CWindow",
         "CMainWindow": "s3re::game::framework::CMainWindow",
         "CDirectXMainWindow": "s3re::game::framework::CDirectXMainWindow",
         "CGameMainWindow": "s3re::game::framework::CGameMainWindow",
         "SystemWindow": "s3re::SystemWindow", "WindowClass": "s3re::WindowClass",
         "PtrSListIter": "s3re::game::framework::PtrSListIter",
         "CDrawThread": "s3re::game::gfx::CDrawThread",
         "CHelperThread": "s3re::game::lobby::CHelperThread",
         "PrivateChat": "s3re::game::lobby::PrivateChat",
         "LobbyProtocol": "s3re::game::lobby_protocol::LobbyProtocol",
         "PlayerProtocol": "s3re::game::lobby_protocol::PlayerProtocol",
         "MessageVector": "s3re::game::lobby_protocol::MessageVector",
         "BounceThread": "s3re::game::net::BounceThread",
         "NetThread": "s3re::game::net::NetThread",
         "CSoundData": "s3re::game::sound::CSoundData", "GameConfig": "s3re::game::GameConfig",
         "CAnimatedButton": "s3re::game::ui::CAnimatedButton",
         "CControl": "s3re::game::ui::CControl",
         "CGroupControl": "s3re::game::ui::CGroupControl",
         "CProgressBar": "s3re::game::ui::CProgressBar",
         "CScreen": "s3re::game::ui::CScreen",
         "CScreenGroup": "s3re::game::ui::CScreenGroup",
         "CStaticSurface": "s3re::game::ui::CStaticSurface",
         "CTextButton": "s3re::game::ui::CTextButton",
         "CTextView": "s3re::game::ui::CTextView",
         "CBmp": "s3re::thirdparty::CBmp",
         "CTextSurface": "s3re::game::CTextSurface",
         "AiAgentData": "s3re::game::ai::AiAgentData",
         "AiLandEvaluation": "s3re::game::ai::AiLandEvaluation",
         "ComputerPlayer": "s3re::game::ai::ComputerPlayer",
         "RequestNote": "s3re::game::ai::RequestNote",
         "TextLayout": "s3re::game::credits::TextLayout",
         "CAssertmentFailed": "s3re::game::framework::CAssertmentFailed",
         "CDirectSound": "s3re::game::framework::CDirectSound",
         "CGameDrawer": "s3re::game::framework::CGameDrawer",
         "CLandscapeSurface": "s3re::game::framework::CLandscapeSurface",
         "CLocalPlayer": "s3re::game::framework::CLocalPlayer",
         "CObject": "s3re::game::framework::CObject",
         "CSoundEffect": "s3re::game::framework::CSoundEffect",
         "CDrawer": "s3re::game::menus::CDrawer",
         "CDataSource": "s3re::thirdparty::CDataSource",
         "CPicDecoder": "s3re::thirdparty::CPicDecoder",
         "CTextException": "s3re::thirdparty::CTextException",
         "CFileSource": "s3re::thirdparty::CFileSource",
         "CCDAudio": "s3re::game::framework::CCDAudio",
         "CDIMouse": "s3re::game::framework::CDIMouse",
         "CDirectInputDevice": "s3re::game::framework::CDirectInputDevice",
         "CFTPSession": "s3re::game::framework::CFTPSession",
         "CInternetHandle": "s3re::game::framework::CInternetHandle",
         "DirectDrawDevice": "s3re::game::framework::DirectDrawDevice",
         "GfxDword": "s3re::game::gfx::GfxDword",
         "Point16": "s3re::game::gfx::Point16",
         "SequenceFrame": "s3re::game::gfx::SequenceFrame",
         "SequenceRecord": "s3re::game::gfx::SequenceRecord",
         "CLobbyClientError": "s3re::game::lobby::CLobbyClientError",
         "CSocketError": "s3re::game::lobby::CSocketError",
         "CUDPSession": "s3re::game::lobby::CUDPSession",
         "CEventFile": "s3re::game::net::CEventFile",
         "Ostream": "s3re::msvc6::old_ios::Ostream",
         "CExecuteType": "s3re::game::net::CExecuteType",
         "CRequestType": "s3re::game::net::CRequestType",
         "MaxExecuteToMessage": "s3re::game::net::MaxExecuteToMessage",
         "CurrentStepMessage": "s3re::game::net::CurrentStepMessage",
         "ExecuteToMessage": "s3re::game::net::ExecuteToMessage",
         "NewHostMessage": "s3re::game::net::NewHostMessage",
         "PingInfoMessage": "s3re::game::net::PingInfoMessage",
         "CAnnounceType": "s3re::game::net::CAnnounceType",
         "CConsoleThread": "s3re::game::CConsoleThread",
         "EconomyAgent": "s3re::game::ai::EconomyAgent",
         "SafetyAgent": "s3re::game::ai::SafetyAgent",
         "TextStyle": "s3re::game::credits::TextStyle",
         "CDirectInputException": "s3re::game::framework::CDirectInputException",
         "CFlipSurface": "s3re::game::framework::CFlipSurface",
         "SessionPlayerIndex": "s3re::game::framework::SessionPlayerIndex",
         "CreatePlayerMessage": "s3re::game::framework::CreatePlayerMessage",
         "DirectPlayName": "s3re::game::framework::DirectPlayName",
         "ClipRect": "s3re::game::gfx::ClipRect",
         "SkipNonTempBase": "s3re::watcom::SkipNonTempBase",
         "SkipLinks": "s3re::watcom::SkipLinks",
         "CMessagedThread": "s3re::game::framework::CMessagedThread",
         "IsvSList": "s3re::watcom::IsvSList",
         "IsvSListIter": "s3re::watcom::IsvSListIter",
         "SLink": "s3re::watcom::SLink",
         "CStaticControl": "s3re::game::ui::CStaticControl",
         "CFTPThread": "s3re::game::menus::CFTPThread",
         "AiGridCell": "s3re::game::ai::AiGridCell",
         "Building": "s3re::game::layout::Building"}
# Structs our functions take by value.
BY_VALUE = {"std::uint32_t", "s3re::PixelRect", "s3re::game::ddraw::DeviceContext", "s3re::game::framework::Win32Handle", "s3re::WindowHandle", "s3re::RegistryKeyHandle", "s3re::game::framework::PropertyId", "s3re::game::gfx::ClipRect", "s3re::game::gfx::Point16", "s3re::game::gfx::GfxDword", "s3re::game::ui::Message", "Message"}
BEGIN = "    // <generated methods: python tools/class_methods.py gen>\n"
END = "    // </generated methods>\n"

DEFINITION = re.compile(r"^([\w:]+(?:<[\w:\s\*&<>]*?>)?[\w:\s\*&]*?)\s*\b(\w+)\(([^;{}]*?)\)\s*\{", re.M)
HOOK = re.compile(r"\bS3RE_FUNCTION\(\s*(0x[0-9a-fA-F]+)\s*,([^;]*?)\)\s*;", re.S)
RESERVED = {"EmptyHighByteAllocator"}
# Named after a class, but `this` is something else: CheckGroupTargets takes a
# player number, these destructors the address of their second base, the thread
# functions that of the CThread part.
NOT_METHODS = {# no `this` (a result to construct, a callback's own argument), or wrapped by our tooling
               "CDrawer_AddHitArea", "CGameData_SeedRandom", "DirectX_CGameDrawer_EnumDevicesCallback",
               "DirectX_CGameDrawer_EnumModesCallback", "DirectX_CGameNetSession_CollectPlayer",
               "DirectX_CGameNetSession_IndexSessionPlayer", "DirkPlayer_ConstructId",
               "DirkPlayer_SetHook", "MapEffect_Make_543930", "MapEffect_Make_5439a0",
               "MapEffect_Make_543a10", "MapEffect_Make_543aa0", "MapEffect_Make_543b40",
               "MapEffect_Make_543bc0", "MapEffect_Make_543c40", "MapEffect_Make_543ce0",
               "MapEffect_Make_543d60", "MapEffect_Make_543df0", "MapEffect_Make_543e80",
               "MapEffect_Make_543ef0", "MapEffect_Make_543f70", "MenuDrawThread_UpdateWithTooling", "GameConfig_ReadSettingsWithTooling",
               "String_CharsPlus", "String_ConcatChar", "String_ConcatChars", "String_ConcatChars2",
               "String_ConcatCharsLeft", "String_ConcatCharsLeft2", "String_ConcatString",
               "String_EqualsText", "String_FindText", "String_NotEqualText", "String_PlusChar",
               "String_PlusChars", "String_PlusString", "WString_Concat", "WString_ConcatWcs",
               "WString_ConcatWcsLeft", "WString_Destroy", "WString_PlusChar",
               "Win32_CInternetHandle_StatusCallbackThunk", "Win32_CThread_ThreadProcedure",
               "CScreenElement_AcceptsFocus", "CScreenElement_OnFocusChanged", "CScreenElement_OnLButtonDown",  # (written by hand)
               "AI_Army_CheckGroupTargets", "CLogicThread_Destroy", "CNetThread_Destroy", "MenuCNetThread_Destroy",
               "Win32_CWin32Waitable_Destroy", "Win32_CThread_Destroy",
               "CFTPThread_Destroy", "CFTPThread_Main", "CFTPThread_ScalarDeletingDestructor",
               "Win32_CMessagedThread_OnStart", "Win32_CMessagedThread_Main", "Win32_CMessagedThread_Destructor",
               "Win32_CMessagedThread_DeletingDestructor",
               "DirectX_CGameThread_Destroy", "DirectX_CGameDrawThread_Destroy",
               # (entered at a virtual base's place: framework::ThreadThis, ThreadOverrideThis, QueueOverrideThis)
               "CConsoleThread_OnStart", "CConsoleThread_Main", "CConsoleThread_OnExit",
               "CConsoleThread_OnThreadMessage", "CConsoleThread_DestroyMembers",
               "CConsoleThread_ScalarDeletingDestructor",
               # virtual functions of real classes, called as such
               "DirectX_COffscreenSurface_RestoreIfLost", "DirectX_CGameDrawer_Connect", "DirectX_CGameDrawer_Disconnect",
               "DirectX_CGameDrawer_RestoreSurfaces", "DirectX_CGameDrawer_ReleaseSurfaces",
               "DirectX_CGameDrawer_ReleasePalettes", "DirectX_CGameDrawer_Initialize", "DirectX_CGameDrawer_Shutdown",
               "DirectX_CGameDrawer_CreateOnDevice", "CDrawer_RestoreSurfaces", "CDrawer_ReleaseSurfaces",
               "CDrawer_SetConfiguredDisplayMode", "CDrawer_CreateSurfaces", "CDrawer_InitSurfaces",
               "MenuDrawer_RestoreSurfaces", "MenuDrawer_ReleaseSurfaces", "MenuDrawer_SetDisplayMode",
               "MenuDrawer_InitSurfaces",
               "DirectX_CSurface_Release", "DirectX_CSurface_RestoreIfLost", "DirectX_CDirectDraw_Connect",
               "DirectX_CDirectDraw_Disconnect", "DirectX_CDirectDraw_RestoreLostSurfaces",
               "T_ECONOMY_AGENT_Run", "T_ECONOMY_AGENT_vf11", "T_ECONOMY_AGENT_Init",
               "DirectX_CPlayer_Clear", "DirectX_CPlayer_GetPlayerData",
               "DirectX_CGameNetSession_ReportError", "DirectX_CGameNetSession_CreateRemotePlayer",
               "DirectX_CGameNetSession_OnCreatePlayer", "DirectX_CGameNetSession_OnDestroyPlayer",
               "DirectX_CGameNetSession_OnSessionLost", "DirectX_CGameNetSession_OnHost",
               "CNetSession_CreateRemotePlayer", "CNetSession_OnCreatePlayer", "CNetSession_OnDeletePlayer",
               "CNetSession_BecomeHost", "CNetSession_SetPlayerData", "CNetSession_vf11",
               # (Win32's handles, waitables and threads)
               "Win32_CWin32Handle_Close", "Win32_CWin32Waitable_Wait",
               "Win32_CWin32Waitable_WaitForDispatchingMessages", "Win32_CWin32Waitable_MsgWaitFor",
               "Win32_CThread_OnStart", "Win32_CThread_Execute", "Win32_CThread_HandleUnhandledException",
               "Win32_CFileMapping_Close",
               "DirectX_CGameThread_OnStart", "DirectX_CGameThread_Main", "DirectX_CGameThread_OnExit",
               "DirectX_CGameThread_OnActivate", "DirectX_CGameDrawThread_OnStart", "DirectX_CGameDrawThread_OnExit",
               "DirectX_CGameDrawThread_Step", "DirectX_CGameDrawThread_OnActivate",
               "DirectX_CGameDrawThread_StartWithWindow",
               "CLogicThread_OnStart", "CLogicThread_OnExit", "CNetThread_OnStart", "CNetThread_OnExit", "CNetThread_Step",
               "MenuCNetThread_OnStart", "MenuCNetThread_OnExit", "MenuCNetThread_Step",
               "CDrawThread_OnStart", "CDrawThread_OnExit", "CDrawThread_CreateDrawer", "CDrawThread_Draw",
               # and constructors and destructors
               "BLACK_BOARD_NOTE_Construct", "BLACK_BOARD_NOTE_Destroy", "BLACK_BOARD_NOTE_DeletingDestroy",
               "Win32_CException_Construct", "Win32_CException_CopyConstruct", "Win32_CException_Destroy",
               "Win32_CException_Describe"}
# The controls' and dialogs' functions whose `self` is the place of their
# CScreenElement, not the object: a ui::ElementThis<Class>* (ui::ElementPlace,
# screen_element_layout.h).
AT_ELEMENT = set()
for _control, _names in {
    "CScreenGroup": "SetFlag1F OnMoved Draw RouteMessage OnMouseMove OnShow FillBackground SetFocus KillFocus "
                    "WantsMessage Destroy",
    "CScreen": "RouteMessage QueueMessage Destroy OnMessage",
    "CControl": "Destroy Draw OnTimer OnLButtonDown OnMouseMove OnMouseEnter OnMouseLeave OnShow",
    "CButton": "Destroy KillFocus OnLButtonDown OnLButtonUp OnMouseLeave OnMouseEnter",
    "CVScrollBar": "Destroy Draw OnLButtonDown OnMoved OnResized",
    "CProgressBar": "Destroy Draw",
    "CUpDown": "Destroy OnResized",
    "CAnimatedButton": "OnTimer Draw",
    "CGroupControl": "OnTimer OnLButtonDown OnMouseMove OnMouseEnter OnMouseLeave OnShow SetFocus WantsMessage "
                     "OnParentChanged RouteMessage SetFlag1F Draw FillBackground OnMoved Destroy",
    "CTextButton": "Destroy Draw",
    "CDropdown": "OnFocusChanged Draw SetFlag1F OnResized Destroy",
    "CDialog": "Destroy OnKeyDown SetParent FillBackground",
    "CTextView": "Destroy FillBackground Draw OnResized",
    "CEditControl": "OnLButtonDown Destroy OnFocusChanged Draw OnKeyDown OnChar",
    "CListView": "Draw FillBackground OnResized Destroy OnLButtonDown OnMessage13",
    "CLobbyDialog": "Destroy",
    "CLoadGameDialog": "Destroy ScalarDeletingDestructor",
    "CMainMenu": "Destroy ScalarDeletingDestructor",
    "CNationSelectDialog": "Destroy ScalarDeletingDestructor",
    "CCampaignDialog": "Destroy ScalarDeletingDestructor",
    "CBriefingDialog": "Draw Destroy ScalarDeletingDestructor",
    "CGameStatsDialog": "Destroy ScalarDeletingDestructor",
    "CCampaignEndDialog": "Destroy ScalarDeletingDestructor",
    "CCreditsDialog": "Draw OnMessage20 Destroy ScalarDeletingDestructor",
    "CMessageBox": "Destroy ScalarDeletingDestructor",
    "CConnectionDialog": "Destroy ScalarDeletingDestructor",
    "CGameLaunchDialog": "Destroy ScalarDeletingDestructor",
    "CMapSelectDialog": "Draw Destroy ScalarDeletingDestructor",
    "CGameSetupDialog": "OnParentChanged Destroy ScalarDeletingDestructor",
    "CCreateGroupDialog": "Destroy",
    "CCreatePlayerDialog": "Destroy",
    "CDownloadDialog": "Destroy",
    "CLogonStatusDialog": "Destroy",
    "CLogonDialog": "Destroy",
    "CListBox": "FillBackground OnResized Destroy Draw OnLButtonDown",
    "CImageButton": "OnMouseEnter OnMouseLeave Draw Destroy",
    # Menus::CDrawThread's overrides of its CScreen element's slots 12 and 17.
    "MenuDrawThread": "OnSkipVideoMessage OnKeyDown",
}.items():
    AT_ELEMENT.update(f"{_control}_{_name}" for _name in _names.split())
# The virtual functions of CScreenElement, CScreenGroup and CControl: the methods
# with these names in the classes below override them and return what they do.
ELEMENT_VIRTUALS = """
    SetParent OnMessage SetFocus KillFocus AcceptsFocus SetFlag1F Invalidate WantsMessage RouteMessage Draw
    FillBackground OnLButtonDown OnLButtonUp OnMessage13 OnMessage15 OnMouseMove OnKeyDown OnKeyUp OnChar OnMessage20
    OnTimer OnCommand OnMouseEnter OnMouseLeave OnFocusChanged OnParentChanged OnShow OnMoved OnResized QueueMessage
    AddChild RemoveChild SetEnabled """
# Methods with another name than their function's (windows.h has macros CompareString, PostThreadMessage).
RENAMED = {"CompareString": "Compare", "PostThreadMessage": "Post"}
# The same for one function, constructors and destructors included.
RENAMED_FUNCTIONS = {"Win32_CLock_Construct": "Lock", "Win32_CLock_Destroy": "Unlock",
                     # (what vtable slot 10, Draw, does in the base class)
                     "CScreenElement_DrawRect": "Draw"}


# Functions the linker folded: one body, which the original calls for the member
# at that offset of many classes. {class: {method: (function, address)}}
SHARED_GETTERS = {
    "DirkPlayer": {"IsLocal": ("DirkPlayer_IsLocal", 0x005ff4d0),
                   "GetRequestStamp": ("DirkPlayer_GetRequestStamp", 0x00412300)},
    "CSiedlerMainWindow": {"IsRightButtonHeld": ("CSiedlerMainWindow_IsRightButtonHeld", 0x004120d0)},
    "LobbyIdObject": {"GetId": ("Folded_GetMember4", 0x00618250)},
    "CInternetHandle": {"GetHandle": ("CInternetHandle_GetHandle", 0x00618250)},
    "CMemoryBlock": {"GetData": ("CMemoryBlock_GetData", 0x00618250)},
    "CLobbyManager": {"GetState": ("CLobbyManager_GetState", 0x00601270)},
    "CTextSurface": {"GetPitch": ("CTextSurface_GetPitch", 0x00412350)},
    "menus::CDrawer": {"GetBackSurface": ("MenuDrawer_BackSurface", 0x00412360)},
    "CFTPThread": {"GetError": ("CFTPThread_GetError", 0x00412360), "IsDone": ("Menu_FtpByte8C", 0x004653c0)},
    "CWindowBase": {"GetHandle": ("CWindowBase_GetHandle", 0x00618250)},
    "CWin32Handle": {"GetHandle": ("CWin32Handle_GetHandle", 0x00618250)},
    "CRegistryKey": {"GetHandle": ("CRegistryKey_GetHandle", 0x00618250)},
    # (of the derived classes: the HRESULT, the Windows or socket error)
    "CException": {"GetCode": ("CException_GetCode", 0x00613900)},
    "GameConfig": {"GetDetachFlags": ("GameConfig_DetachFlags", 0x0049d8f0),
                   "GetScreenLayout": ("GameConfig_ScreenLayout", 0x0049dec0),
                   "SetPlayerName": ("SetStringMember14_412130", 0x00412130),
                   "GetByte189": ("GetMemberByte189", 0x00414030), "GetByte60": ("GameConfig_Byte60", 0x0049f4c0),
                   "GetSoundFormat": ("GameConfig_SoundFormat", 0x00412340),
                   "GetDisplayWidth": ("GetMemberDword8C", 0x00412350),
                   "GetDisplayHeight": ("GetMemberDword90", 0x00412360)},
    "GameSettings": {"GetMapFile": ("GameSettings_MapFile", 0x00412340),
                     "AreSlotInfosRequested": ("GameSettings_AreSlotInfosRequested", 0x004653c0)},
    "CEventFile": {"GetLastStep": ("CEventFile_GetLastStep", 0x0049dec0)},
    "CAnnounceType": {"GetSentTime": ("GetMemberDword2C", 0x0049d8f0)},
}
# Shared getters whose dword is a handle in that class: the method gives it with
# its type (the shared function itself returns a number). {(class, method): type}
# (The handle getters are typed aliases now, S3RE_FOLDED; none left.)
TYPED_GETTERS = {}


# Methods whose function has another class's or no class's name. {class: {function: method}}
OTHER_NAMES = {
    "CDirectInputDevice": {"DirectX_CDirectInputFormat_DISetDataFormat": "DISetDataFormat"},
    "CFTPThread": {"Menu_FtpPosition": "Position", "Menu_FtpCloseHandle": "CloseConnection",
                   "Menu_FtpResponseText": "ResponseText"},
    "IsvSList": {"WCIsvList_Insert": "Insert", "WCIsvListBase_Destroy": "Destroy"},
    "SocketAddress": {"LobbyRecord_Assign_5ed590": "Assign"},
    "CLMGeneric": {"Lobby_ReadMessageDword": "FirstDword", "Lobby_ReadMessageDword4": "DwordAt4",
                   "Lobby_ReadMessageDword8": "DwordAt8", "Lobby_ReadMessageDword12": "DwordAt12"},
}


def parameter(text, index):
    """(type, name) of one parameter; an unnamed one gets the name in its comment, or argN."""
    comment = re.search(r"/\*\s*(\w+)\s*\*/", text)
    text = " ".join(re.sub(r"/\*.*?\*/", " ", text).split())
    match = re.fullmatch(r"(.*[\*&\s])(\w+)", text)
    if match and match[1].strip() not in ("const", "unsigned", "signed", "struct", "enum"):
        return match[1].strip(), match[2]
    return text, comment[1] if comment else f"arg{index}"


UNTYPED = ("void*", "const void*", "std::uintptr_t", "std::uint32_t")

NAMESPACE = re.compile(r"^(?:namespace(?: ([\w:]+))? \{(?:  //.*)?|(\}  // namespace.*))$", re.M)


def namespace_at(text, position):
    """The namespace there, or None in an anonymous one."""
    stack = []
    for match in NAMESPACE.finditer(text, 0, position):
        if match[2]:
            stack = stack[:-1]
        else:
            stack.append(match[1])
    return None if None in stack else "::".join(stack)


def registrations():
    """({function: {address}}, {function: (return type, [parameter], namespace)}) of all sources."""
    addresses, definitions = {}, {}
    for folder, _, names in os.walk(SOURCES):
        for file in sorted(names):
            if not file.endswith(".cpp"):
                continue
            with open(os.path.join(folder, file), encoding="utf-8", errors="replace") as f:
                text = f.read()
            for match in HOOK.finditer(text):
                for name in set(re.findall(r"\w+", match[2])):
                    addresses.setdefault(name, set()).add(int(match[1], 16))
            for match in DEFINITION.finditer(text):
                namespace = namespace_at(text, match.start())
                if namespace:
                    parameters = match[3].split(",")
                    definitions.setdefault(match[2], (" ".join(match[1].split()), parameters, namespace))
    return addresses, definitions


def full_type(text):
    """The type with its full name, or None for one we don't know."""
    # A typed Watcom vector: the element type resolved like any other.
    vector = re.fullmatch(r"(const )?(?:s3re::)?watcom::(ValueVector|PointerVector|WC(?:Val|Ptr)(?:Ordered|Sorted)Vector)<\s*(.+?)\s*>(( ?\*)+)", text)
    if vector:
        element = full_type(vector[3] + "*")
        if element is None:
            return None
        return f"{vector[1] or ''}s3re::watcom::{vector[2]}<{element[:-1]}>{vector[4].replace(' ', '')}"
    match = re.fullmatch(r"(const )?([\w:]+?)(( ?\*)*)", text)
    if not match:
        return None
    base = match[2]
    if not base.startswith("std::") and base not in ("void", "char", "char16_t", "bool", "float", "double", "int"):
        base = TYPES.get("::".join(base.split("::")[-2:]), TYPES.get(base.split("::")[-1]))
        if base is None or (not match[3] and base not in BY_VALUE):
            return None
    return (match[1] or "") + base + match[3].replace(" ", "")


def methods(cls, sources):
    """([(name, function, namespace, address, return type, [(type, name)], const)], [skipped function])"""
    addresses, definitions = sources
    rows, skipped = [], []
    for function, (returns, parameters, namespace) in sorted(definitions.items()):
        prefix = next((p for p in cls.prefixes if function.startswith(p + "_")), None)
        other = OTHER_NAMES.get(cls.name, {}).get(function)
        if (prefix is None and other is None) or not parameters[0].strip():
            continue
        kinds = [parameter(p, k) for k, p in enumerate(parameters)]
        # Some replacements take `this` as a void* or an address.
        own = kinds[0][0]
        untyped = own in UNTYPED and prefix != "AI"  # ("AI_" starts the names of many classes' functions)
        if function in AT_ELEMENT:
            if not re.fullmatch(rf"(?:[\w:]*::)?ElementThis<(?:[\w:]*::)?{cls.name}>\s*\*", own):
                sys.exit(f"{function} is entered at the element: its self is a ui::ElementThis<{cls.name}>*")
            own, untyped = f"s3re::game::ui::ElementThis<{cls.namespace}::{cls.name}>*", True
        if not untyped and own.split("::")[-1] not in (f"{cls.name}*", f"const {cls.name}*"):
            continue
        if function in NOT_METHODS:
            skipped.append(function)
            continue
        name = other or RENAMED_FUNCTIONS.get(function, function[len(prefix) + 1:])
        types = [full_type(t) for t, _ in kinds[1:]]
        if name in RESERVED or len(addresses.get(function, ())) != 1 or None in types or full_type(returns) is None:
            skipped.append(function)
            continue
        names = [n for _, n in kinds[1:]]
        rows.append((RENAMED.get(name, name), function, namespace, next(iter(addresses[function])),
                     full_type(returns), list(zip(types, names)),
                     own if untyped else f"{'const ' if own.startswith('const ') else ''}{cls.namespace}::{cls.name}*"))
    for name, (function, address) in SHARED_GETTERS.get(
            "menus::CDrawer" if cls.namespace.endswith("::menus") and cls.name == "CDrawer" else cls.name, {}).items():
        returns, parameters, namespace = definitions[function]
        kinds = [parameter(p, k) for k, p in enumerate(parameters)][1:]
        rows.append((name, function, namespace, address, full_type(returns), [(full_type(t), n) for t, n in kinds],
                     "getter " + definitions[function][1][0].strip()))
    return rows, skipped


def own_type(own):
    """The type of `self` in a declaration ("getter TYPE name": a shared getter's)."""
    return full_type(parameter(own[7:], 0)[0]) if own.startswith("getter ") else own


def declared_virtual(struct):
    """{name: return type} of the virtual functions a struct's text declares by hand."""
    found = {}
    for line in struct.splitlines():
        match = re.match(r"\s*(virtual )?([\w:<>]+(?: ?\*)*) ?(\w+)\([^;]*\)(?: const)?( override)?;", line)
        if match and (match[1] or match[4]):
            found[match[3]] = match[2].replace(" ", "")
    return found


def is_const(own):
    return own.startswith(("const ", "getter "))


def generated():
    """{path: text} of every header with generated parts."""
    files = {}
    sources = registrations()
    for cls in CLASSES:
        rows, _ = methods(cls, sources)
        named = lambda ps: ", ".join(f"{t} {n}" for t, n in ps)
        path = os.path.join(SOURCES, cls.header)
        if path not in files:
            with open(path, encoding="utf-8") as f:
                files[path] = f.read()
        text = files[path]
        struct = re.search(rf"^struct {cls.name}\b[^;]*?\{{", text, re.M).end()
        begin = text.index(BEGIN, struct) + len(BEGIN)
        end = text.index(END, begin)
        virtual = declared_virtual(text[struct:text.index("\n};", struct)])
        overrides = f"\n{ELEMENT_VIRTUALS} ".replace("\n", " ")
        in_family = any(f"{cls.name}_{n}" in AT_ELEMENT for n in ("Destroy", "Draw"))
        virtual = {n: "std::uint32_t" for n, *_ in rows
                   if in_family and f" {n} " in overrides} | virtual
        by_hand = declared_virtual(text[struct:text.index("\n};", struct)])
        typed = lambda n, r: virtual.get(n) or TYPED_GETTERS.get((cls.name, n), r)
        members = "".join(f"    {typed(n, r)} {n}({named(ps)}){' const' if is_const(c) else ''};\n"
                          for n, _, _, _, r, ps, c in rows if n not in by_hand)
        files[path] = text[:begin] + members + text[end:]
        out = ["#pragma once", "",
               f"// The methods of {cls.name}: generated by `python tools/class_methods.py gen`",
               "// (what and why: there). Do not edit.", "",
               '#include "game/call.h"', f'#include "{cls.header}"', "",
               "#include <cstdint>", ""]
        for namespace in sorted({row[2] for row in rows}):
            out += [f"namespace {namespace} {{", ""]
            for _, function, where, _, returns, ps, own in rows:
                if where == namespace:
                    arguments = "".join(f", {t} {n}" for t, n in ps)
                    out.append(f"{returns} {function}({own_type(own)} self"
                               f"{arguments});")
            out += ["", f"}}  // namespace {namespace}", ""]
        out += [f"namespace {cls.namespace} {{", ""]
        for name, function, namespace, address, returns, ps, own in rows:
            arguments = "".join(f", {n}" for _, n in ps)
            if own.startswith("getter"):
                this = "this" if own_type(own).startswith("const ") else f"const_cast<{cls.name}*>(this)"
                kind = own_type(own)
                if kind == "std::uintptr_t":
                    this = "reinterpret_cast<std::uintptr_t>(this)"
                elif kind.endswith(f"::{cls.name}*") is False and "void" not in kind:
                    this = f"reinterpret_cast<{kind}>({this})"
            elif function in AT_ELEMENT:
                this = "s3re::game::ui::ElementPlace(this)"
            else:
                this = "this" if own.endswith("*") else f"static_cast<{own}>(reinterpret_cast<std::uintptr_t>(this))"
            target = function if namespace == cls.namespace else f"{namespace}::{function}"
            call = f"{target}({this}{arguments})"
            if name in virtual:
                declared = virtual[name]
                if returns == "void" and declared != "void":
                    call += ";\n    return 0"
                elif "*" not in returns and declared != returns:
                    call = f"static_cast<{declared}>({call})"
            elif typed(name, returns) != returns:
                call = f"reinterpret_cast<{typed(name, returns)}>(static_cast<std::uintptr_t>({call}))"
            out += [f"__forceinline {typed(name, returns)} {cls.name}::{name}({named(ps)}){' const' if is_const(own) else ''} {{",
                    f"    {'' if call.endswith('return 0') else 'return '}{call};", "}"]
        files[os.path.join(SOURCES, cls.methods)] = "\n".join(out + ["", f"}}  // namespace {cls.namespace}", ""])
    return files


def errors():
    result = []
    for path, text in generated().items():
        current = open(path, encoding="utf-8").read() if os.path.exists(path) else ""
        if current != text:
            result.append(f"{os.path.relpath(path, ROOT)} is out of date (python tools/class_methods.py gen)")
    return result


def main():
    if sys.argv[1:] == ["gen"]:
        for path, text in generated().items():
            generated_file.write(path, text)
        sources = registrations()
        print(", ".join(f"{c.name} {len(methods(c, sources)[0])}" for c in CLASSES))
        return 0
    if sys.argv[1:] == ["skipped"]:
        sources = registrations()
        for cls in CLASSES:
            print(cls.name + ":", " ".join(methods(cls, sources)[1]) or "-")
        return 0
    if sys.argv[1:] == ["check"]:
        problems = errors()
        print("\n".join(problems) or "class methods: up to date")
        return 1 if problems else 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main())

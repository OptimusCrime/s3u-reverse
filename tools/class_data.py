#!/usr/bin/env python3
"""Our own copies of the class data the original's compiler made
(standalone stage 3, step 11): the RTTI behind our vtables (complete object
locators, class hierarchies, base class arrays and descriptors, type
descriptors), virtual-base tables and C++ throw infos with their catchable
types.

Starts from the RTTI locators of the vtables in game/vtables.h
(S3RE_VTABLE) and from its S3RE_DATA_CONSTANT and S3RE_CLASS_RECORD entries, follows every
pointer, and writes each structure as an array g_class_0x<address> of the
same words in src/s3re/msvc6/class_data.cpp: a pointer to another structure
as that array's address, a function as ours (S3RE_CALL), a type
descriptor's name as text. Only the direct build uses them
(S3RE_DATA_CONSTANT there, and vtable_tables.cpp's locators).

Real C++ virtual classes (stage 4, docs/virtual_classes_plan.md section 4):
each class has one type descriptor. For a class that is real (the rule of
`tools/idiomatic.py --virtual`), the direct build uses the compiler's,
`&typeid(Class)` (and `&typeid(Class*)` for the original's pointer
descriptor `.PAV...`), wherever the copy of the original's was: the
hierarchy data of classes not yet converted, the catchable types of thrown
objects and the type_descriptor constants of game/vtables.h (the generated
`g_class_0x...` is then a pointer to that type_info, so S3RE_CLASS_DATA's
`&g_class_0x...[0]` is its address). The C++ name and header of each such
class are in CPP_CLASSES; a real class missing there is an error.

The 64-bit build (docs/64bit_plan.md) has none of the copies: every class is
real there, so the compiler's own data is all there is. S3RE_CLASS_DATA(address)
is a function ClassData_0x<address>() that gives the compiler's record: the
type_info of a type_descriptor constant, or for a throw_info one a ThrowInfo
(msvc6/exception_data.h) whose function throws an object of the C++ type whose
name the original's record has.

Usage: python tools/class_data.py gen     write class_data.cpp, class_data.h, class_callees.h
       python tools/class_data.py check   exit 1 if class_data.cpp or class_data.h would change
"""

from __future__ import annotations

import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import generated_file  # noqa: E402
import call_lint  # noqa: E402
import declare_callees  # noqa: E402
import idiomatic  # noqa: E402
import vtable_tables  # noqa: E402
from trivial import load_image  # noqa: E402

ROOT = call_lint.ROOT
OUT_CPP = "src/s3re/msvc6/class_data.cpp"
OUT_H = "src/s3re/msvc6/class_data.h"
OUT_CALLEES = "src/s3re/msvc6/class_callees.h"
CONSTANT = re.compile(r"^namespace (\w+) \{|^S3RE_(?:DATA_CONSTANT|CLASS_RECORD)\([^,]+, (\w+), (0x[0-9a-f]{6})\)", re.M)
CODE = (0x401000, 0x655000)
VBTABLE_MOST = 8          # entries; none of the original's has more
SMALL_OFFSET = 0x100000   # no object is that large

# Real C++ virtual classes (RTTI name -> our C++ class and its header): their
# type descriptors are the compiler's (see the docstring).
CPP_CLASSES = {
    "CScreenElement": ("::s3re::game::ui::CScreenElement", "game/ui/screen_element_layout.h"),
    "CScreenGroup": ("::s3re::game::ui::CScreenGroup", "game/ui/screen_element_layout.h"),
    "CScreen": ("::s3re::game::ui::CScreen", "game/ui/screen_element_layout.h"),
    "CControl": ("::s3re::game::ui::CControl", "game/ui/screen_element_layout.h"),
    "CGroupControl": ("::s3re::game::ui::CGroupControl", "game/ui/screen_element_layout.h"),
    "CButton": ("::s3re::game::CButton", "game/ui/ui_control_fields.h"),
    "CImageButton": ("::s3re::game::ui::CImageButton", "game/ui/controls_layout.h"),
    "CAnimatedButton": ("::s3re::game::ui::CAnimatedButton", "game/ui/controls_layout.h"),
    "CTextButton": ("::s3re::game::ui::CTextButton", "game/ui/controls_layout.h"),
    "CEditControl": ("::s3re::game::ui::CEditControl", "game/ui/controls_layout.h"),
    "CVScrollBar": ("::s3re::game::CVScrollBar", "game/ui/controls_layout.h"),
    "CUpDown": ("::s3re::game::CUpDown", "game/ui/controls_layout.h"),
    "CProgressBar": ("::s3re::game::ui::CProgressBar", "game/ui/controls_layout.h"),
    "CTextView": ("::s3re::game::ui::CTextView", "game/ui/controls_layout.h"),
    "CListBox": ("::s3re::game::ui::CListBox", "game/ui/controls_layout.h"),
    "CDropdown": ("::s3re::game::CDropdown", "game/ui/controls_layout.h"),
    "CListView": ("::s3re::game::ui::CListView", "game/ui/controls_layout.h"),
    "CDialog": ("::s3re::game::ui::CDialog", "game/ui/controls_layout.h"),
    "Menus::priv::CMessageBox": ("::s3re::game::CMessageBox", "game/ui/screen_dialogs_layout.h"),
    "Menus::priv::CCreditsDialog": ("::s3re::game::CCreditsDialog", "game/ui/screen_dialogs_layout.h"),
    "Menus::priv::CCampaignEndDialog": ("::s3re::game::CCampaignEndDialog", "game/ui/screen_dialogs_layout.h"),
    "Menus::priv::CBriefingDialog": ("::s3re::game::CBriefingDialog", "game/ui/screen_dialogs_layout.h"),
    "Menus::priv::CMainMenu": ("::s3re::game::CMainMenu", "game/ui/screen_dialogs_layout.h"),
    "Menus::priv::CNationSelectDialog": ("::s3re::game::CNationSelectDialog", "game/ui/screen_dialogs_layout.h"),
    "Menus::priv::CCampaignDialog": ("::s3re::game::CCampaignDialog", "game/ui/screen_dialogs_layout.h"),
    "Menus::priv::CLogonDialog": ("::s3re::game::CLogonDialog", "game/ui/lobby_small_dialogs_layout.h"),
    "Menus::priv::CLogonStatusDialog": ("::s3re::game::CLogonStatusDialog", "game/ui/lobby_small_dialogs_layout.h"),
    "Menus::priv::CLobbyDialog": ("::s3re::game::CLobbyDialog", "game/ui/lobby_dialog_layout.h"),
    "Menus::priv::CDownloadDialog": ("::s3re::game::CDownloadDialog", "game/ui/lobby_small_dialogs_layout.h"),
    "Menus::priv::CCreatePlayerDialog": ("::s3re::game::CCreatePlayerDialog", "game/ui/lobby_small_dialogs_layout.h"),
    "Menus::priv::CCreateGroupDialog": ("::s3re::game::CCreateGroupDialog", "game/ui/lobby_small_dialogs_layout.h"),
    "Menus::priv::CGameStatsDialog": ("::s3re::game::CGameStatsDialog", "game/ui/screen_dialogs_layout.h"),
    "Menus::priv::CGameLaunchDialog": ("::s3re::game::CGameLaunchDialog", "game/ui/menu_dialogs_layout.h"),
    "Menus::priv::CConnectionDialog": ("::s3re::game::CConnectionDialog", "game/ui/menu_dialogs_layout.h"),
    "Menus::priv::CMapSelectDialog": ("::s3re::game::CMapSelectDialog", "game/ui/menu_dialogs_layout.h"),
    "Menus::priv::CGameSetupDialog": ("::s3re::game::CGameSetupDialog", "game/ui/menu_dialogs_layout.h"),
    "Menus::priv::CLoadGameDialog": ("::s3re::game::CLoadGameDialog", "game/ui/menu_dialogs_layout.h"),
    "CStaticControl": ("::s3re::game::ui::CStaticControl", "game/ui/screen_element_layout.h"),
    "CStaticText": ("::s3re::game::ui::CStaticText", "game/ui/screen_element_layout.h"),
    "CStaticImage": ("::s3re::game::ui::CStaticImage", "game/ui/controls_layout.h"),
    "CStaticSurface": ("::s3re::game::ui::CStaticSurface", "game/ui/controls_layout.h"),
    "CStaticFrame": ("::s3re::game::ui::CStaticFrame", "game/ui/controls_layout.h"),
    "CStaticColorIndexedFrame": ("::s3re::game::ui::CStaticColorIndexedFrame", "game/ui/controls_layout.h"),
    "exception": ("::s3re::msvc6::Exception", "msvc6/exception.h"),
    "bad_cast": ("::s3re::msvc6::BadCast", "msvc6/exception.h"),
    "bad_typeid": ("::s3re::msvc6::BadTypeid", "msvc6/exception.h"),
    "__non_rtti_object": ("::s3re::msvc6::NonRttiObject", "msvc6/exception.h"),
    "std::logic_error": ("::s3re::msvc6::LogicError", "msvc6/exception.h"),
    "std::length_error": ("::s3re::msvc6::LengthError", "msvc6/exception.h"),
    "std::out_of_range": ("::s3re::msvc6::OutOfRange", "msvc6/exception.h"),
    "type_info": ("::s3re::msvc6::TypeInfo", "msvc6/rtti.h"),
    "fstream": ("::s3re::msvc6::old_ios::Fstream", "msvc6/host_crt_iostream.h"),
    "ios": ("::s3re::msvc6::old_ios::Ios", "msvc6/host_crt_iostream.h"),
    "iostream": ("::s3re::msvc6::old_ios::Iostream", "msvc6/host_crt_iostream.h"),
    "istream": ("::s3re::msvc6::old_ios::Istream", "msvc6/host_crt_iostream.h"),
    "ofstream": ("::s3re::msvc6::old_ios::Ofstream", "msvc6/host_crt_iostream.h"),
    "ostream": ("::s3re::msvc6::old_ios::Ostream", "msvc6/host_crt_iostream.h"),
    "ostream_withassign": ("::s3re::msvc6::old_ios::OstreamWithassign", "msvc6/host_crt_iostream.h"),
    "streambuf": ("::s3re::msvc6::old_ios::Streambuf", "msvc6/host_crt_iostream.h"),
    "filebuf": ("::s3re::msvc6::old_ios::Filebuf", "msvc6/host_crt_iostream.h"),
    "strstreambuf": ("::s3re::msvc6::old_ios::Strstreambuf", "msvc6/host_crt_iostream.h"),
    "ostrstream": ("::s3re::msvc6::old_ios::Ostrstream", "msvc6/host_crt_iostream.h"),
    "Win32::CException": ("::s3re::game::framework::CException", "game/framework/exceptions.h"),
    "Win32::CRunTimeError": ("::s3re::game::framework::CRunTimeError", "game/framework/exceptions.h"),
    "Win32::CProgrammingError": ("::s3re::game::framework::CProgrammingError", "game/framework/exceptions.h"),
    "Win32::CAssertmentFailed": ("::s3re::game::framework::CAssertmentFailed", "game/framework/exceptions.h"),
    "Win32::COutOfMemory": ("::s3re::game::framework::COutOfMemory", "game/framework/exceptions.h"),
    "Win32::CTimeout": ("::s3re::game::framework::CTimeout", "game/framework/exceptions.h"),
    "Win32::CFileNotFound": ("::s3re::game::framework::CFileNotFound", "game/framework/exceptions.h"),
    "Win32::CHResult": ("::s3re::game::framework::CHResult", "game/framework/exceptions.h"),
    "Win32::CMMException": ("::s3re::game::framework::CMMException", "game/framework/exceptions.h"),
    "Win32::CMCIException": ("::s3re::game::framework::CMCIException", "game/framework/exceptions.h"),
    "Win32::CStructuredException": ("::s3re::game::framework::CStructuredException", "game/framework/structured_exception.h"),
    "DirectX::CAppNotActiveException": ("::s3re::game::framework::CAppNotActiveException", "game/framework/exceptions.h"),
    "DirectX::CDirectInputException": ("::s3re::game::framework::CDirectInputException", "game/framework/directx_input_layout.h"),
    "DirectX::CDirectPlayException": ("::s3re::game::framework::CDirectPlayException", "game/framework/directx_input_layout.h"),
    "DirectX::CDirectDrawException": ("::s3re::game::framework::CDirectDrawException", "game/framework/directx_input_layout.h"),
    "DirectX::CDirectSoundException": ("::s3re::game::framework::CDirectSoundException", "game/framework/directx_sound_layout.h"),
    "Lobby::priv::CDataError": ("::s3re::game::lobby::CDataError", "game/net/lobby_errors_layout.h"),
    "Lobby::priv::CSyncError": ("::s3re::game::lobby::CSyncError", "game/net/lobby_errors_layout.h"),
    "Lobby::priv::CReparseError": ("::s3re::game::lobby::CReparseError", "game/net/lobby_errors_layout.h"),
    "Lobby::CSocketError": ("::s3re::game::lobby::CSocketError", "game/net/lobby_errors_layout.h"),
    "LobbyClient::CLobbyClientError": ("::s3re::game::lobby::CLobbyClientError", "game/net/lobby_errors_layout.h"),
    "CEventQueueOverflow": ("::s3re::game::CEventQueueOverflow", "game/logic/event_queue_overflow.h"),
    "Win32::CMessageQueue": ("::s3re::game::framework::CMessageQueue", "game/framework/thread_layout.h"),
    "Win32::CWindowBase": ("::s3re::game::framework::CWindowBase", "game/framework/framework_layout.h"),
    "Win32::CWindow": ("::s3re::game::framework::CWindow", "game/framework/framework_layout.h"),
    "Win32::CMainWindow": ("::s3re::game::framework::CMainWindow", "game/framework/framework_layout.h"),
    "DirectX::CDirectXMainWindow": ("::s3re::game::framework::CDirectXMainWindow", "game/framework/framework_layout.h"),
    "DirectX::CGameMainWindow": ("::s3re::game::framework::CGameMainWindow", "game/framework/framework_layout.h"),
    "CSiedlerMainWindow": ("::s3re::game::CSiedlerMainWindowFields", "game/framework/main_window_layout.h"),
    "DirectX::CDirectInputErrorHandler": ("::s3re::game::framework::CDirectInputErrorHandler", "game/framework/directx_input_layout.h"),
    "DirectX::CDirectInputDevice": ("::s3re::game::framework::CDirectInputDevice", "game/framework/directx_input_layout.h"),
    "DirectX::CDIMouse": ("::s3re::game::framework::CDIMouse", "game/framework/directx_input_layout.h"),
    "Win32::CObject": ("::s3re::game::framework::CObject", "game/framework/object.h"),
    "CGameData": ("::s3re::game::CGameData", "game/layout.h"),
    "CComputerPlayer": ("::s3re::game::ai::ComputerPlayer", "game/ai/ai_layout.h"),
    "CEventFile": ("::s3re::game::net::CEventFile", "game/net/event_file_layout.h"),
    "CGraphicsData": ("::s3re::game::gfx::CGraphicsData", "game/graphics/gfx_layout.h"),
    "Dirk::CTextSurface": ("::s3re::game::CTextSurface", "game/graphics/text_surface.h"),
    "Lobby::CLMMessageHandler": ("::s3re::game::lobby::CLMMessageHandler", "game/net/message_handler.h"),
    "Lobby::CUDPSession": ("::s3re::game::lobby::CUDPSession", "game/net/lobby_udp_session_layout.h"),
    "LobbyClient::priv::CLobbySession": ("::s3re::game::lobby::LobbySession", "game/net/lobby_client_layout.h"),
    "Lobby::CAddress": ("::s3re::game::lobby::CAddress", "game/net/socket_address.h"),
    "Lobby::CSocketAddress": ("::s3re::game::lobby::SocketAddress", "game/net/socket_address.h"),
    "Lobby::CLobbyProtocol": ("::s3re::game::lobby_protocol::LobbyProtocol", "game/net/protocol_layout.h"),
    "LobbyClient::CLobbyClient": ("::s3re::game::lobby::LobbyClient", "game/net/lobby_client_layout.h"),
    "DirectX::CConnectionShortcut": ("::s3re::game::framework::CConnectionShortcut", "game/framework/running_session.h"),
    "cmy::impuls::Taktbar": ("::s3re::game::credits::Taktbar", "game/ui/credits_text.h"),
    "cpp::exo::text::_t_Scroller": ("::s3re::game::credits::Scroller", "game/ui/credits_text.h"),
    "CNetSession": ("::s3re::game::net::NetSession", "game/net/net_session_layout.h"),
    "DirectX::CDirectPlay": ("::s3re::game::framework::CDirectPlay", "game/framework/framework_layout.h"),
    "DirectX::CDirectSound": ("::s3re::game::framework::CDirectSound", "game/framework/framework_layout.h"),
    "DirectX::CDirectSoundBuffer": ("::s3re::game::framework::CDirectSoundBuffer", "game/framework/framework_layout.h"),
    "DirectX::CPrimaryBuffer": ("::s3re::game::framework::CPrimaryBuffer", "game/framework/framework_layout.h"),
    "DirectX::CSecondaryBuffer": ("::s3re::game::framework::CSecondaryBuffer", "game/framework/framework_layout.h"),
    "DirectX::CSoundEffectBuffer": ("::s3re::game::framework::CSoundEffectBuffer", "game/framework/framework_layout.h"),
    "DirectX::CSoundEffect": ("::s3re::game::framework::CSoundEffect", "game/framework/directx_sound_layout.h"),
    "DirectX::CSoundFile": ("::s3re::game::framework::CSoundFile", "game/framework/directx_sound_layout.h"),
    "DirectX::CMemorySoundFile": ("::s3re::game::framework::CMemorySoundFile", "game/framework/directx_sound_layout.h"),
    "CSoundData": ("::s3re::game::sound::CSoundData", "game/sound/sound_layout.h"),
    "Win32::CInternetHandle": ("::s3re::game::framework::CInternetHandle", "game/framework/win32_internet_layout.h"),
    "Win32::CInternetConnection": ("::s3re::game::framework::CInternetConnection", "game/framework/win32_internet_layout.h"),
    "Win32::CFTPSession": ("::s3re::game::framework::CFTPSession", "game/framework/win32_internet_layout.h"),
    "Win32::CCDAudio": ("::s3re::game::framework::CCDAudio", "game/framework/win32_cdaudio_layout.h"),
    "DirectX::CGameNetSession": ("::s3re::game::framework::CGameNetSession", "game/framework/netsession_layout.h"),
    "DirectX::CGameRemotePlayer": ("::s3re::game::framework::CGameRemotePlayer", "game/framework/local_player.h"),
    "DirectX::CPlayer": ("::s3re::game::framework::CPlayer", "game/framework/framework_layout.h"),
    "DirectX::CLocalPlayer": ("::s3re::game::framework::CLocalPlayer", "game/framework/local_player.h"),
    "DirectX::CGameLocalPlayer": ("::s3re::game::framework::CGameLocalPlayer", "game/framework/local_player.h"),
    "DirectX::CRemotePlayer": ("::s3re::game::framework::CRemotePlayer", "game/framework/local_player.h"),
    "DirectX::CTCPConnectionShortcut":
        ("::s3re::game::framework::CTCPConnectionShortcut", "game/framework/running_session.h"),
    "CEventQueue": ("::s3re::game::MessageQueue", "game/logic/logic_thread_layout.h"),
    "Win32::CEvent": ("::s3re::game::framework::CEvent", "game/framework/thread_layout.h"),
    "Win32::CFile": ("::s3re::game::framework::CFile", "game/framework/thread_layout.h"),
    "Win32::CFileMapping": ("::s3re::game::framework::CFileMapping", "game/framework/framework_layout.h"),
    "Win32::CMutex": ("::s3re::game::framework::CMutex", "game/framework/thread_layout.h"),
    "Win32::CRegistryKey": ("::s3re::game::framework::CRegistryKey", "game/framework/framework_layout.h"),
    "Win32::CRegistryValueInfo": ("::s3re::game::framework::CRegistryValueInfo", "game/framework/framework_layout.h"),
    "Win32::CSemaphore": ("::s3re::game::framework::CSemaphore", "game/framework/thread_layout.h"),
    "Win32::CTimer": ("::s3re::game::framework::CTimer", "game/framework/framework_layout.h"),
    "Menus::CDrawThread": ("::s3re::game::menus::CDrawThread", "game/ui/menus_layout.h"),
    "DirectX::CGameThread": ("::s3re::game::framework::CGameThread", "game/framework/thread_layout.h"),
    "DirectX::CGameDrawThread": ("::s3re::game::framework::CGameDrawThread", "game/framework/thread_layout.h"),
    "CLogicThread": ("::s3re::game::CLogicThread", "game/logic/logic_thread_layout.h"),
    "CNetThreadBase": ("::s3re::game::net::NetThreadBase", "game/net/net_thread_layout.h"),
    "CNetThread": ("::s3re::game::net::NetThread", "game/net/net_thread_layout.h"),
    "CNetBounceThread": ("::s3re::game::net::BounceThread", "game/net/net_bounce_thread_layout.h"),
    "Menus::CNetThread": ("::s3re::game::menus::CNetThread", "game/net/menu_net_thread_layout.h"),
    "CDrawThread": ("::s3re::game::gfx::CDrawThread", "game/graphics/draw_thread_layout.h"),
    "Win32::CMessagedThread": ("::s3re::game::framework::CMessagedThread", "game/framework/thread_layout.h"),
    "Win32::CApplication": ("::s3re::game::framework::CApplication", "game/framework/thread_layout.h"),
    "Win32::CWindowedApp": ("::s3re::game::framework::CWindowedApp", "game/framework/thread_layout.h"),
    "DirectX::CApplication": ("::s3re::game::framework::CDirectXApplication", "game/framework/thread_layout.h"),
    "DirectX::CGameApp": ("::s3re::game::framework::CGameApp", "game/framework/thread_layout.h"),
    "DirectX::CGameAppDraw": ("::s3re::game::framework::CGameAppDraw", "game/framework/thread_layout.h"),
    "CConsoleThread": ("::s3re::game::ConsoleThreadFields", "game/framework/console_thread_layout.h"),
    "LobbyClient::priv::CHelperThread": ("::s3re::game::lobby::HelperThread", "game/net/lobby_client_layout.h"),
    "Menus::priv::CFTPThread": ("::s3re::game::menus::CFTPThread", "game/net/ftp_thread_layout.h"),
    "Win32::CThread": ("::s3re::game::framework::CThread", "game/framework/thread_layout.h"),
    "Win32::CWaitable": ("::s3re::game::framework::CWaitable", "game/framework/thread_layout.h"),
    "Win32::CWin32Handle": ("::s3re::game::framework::CWin32Handle", "game/framework/thread_layout.h"),
    "Win32::CWin32Waitable": ("::s3re::game::framework::CWin32Waitable", "game/framework/thread_layout.h"),
    "CLandscapeSurface": ("::s3re::game::framework::CLandscapeSurface", "game/framework/framework_layout.h"),
    "Dirk::CMouseSurface": ("::s3re::game::gfx::CMouseSurface", "game/graphics/mouse_surface_layout.h"),
    "DirectX::CFlipSurface": ("::s3re::game::framework::CFlipSurface", "game/framework/framework_layout.h"),
    "DirectX::CPrimaryFlipSurface": ("::s3re::game::framework::CPrimaryFlipSurface", "game/framework/framework_layout.h"),
    "DirectX::CPrimarySurface": ("::s3re::game::framework::CPrimarySurface", "game/framework/framework_layout.h"),
    "DirectX::COffscreenSurface": ("::s3re::game::framework::COffscreenSurface", "game/framework/framework_layout.h"),
    "DirectX::COverlaySurface": ("::s3re::game::framework::COverlaySurface", "game/framework/framework_layout.h"),
    "CDrawer": ("::s3re::game::CDrawer", "game/graphics/drawer_layout.h"),
    "DirectX::CGameDrawer": ("::s3re::game::framework::CGameDrawer", "game/framework/framework_layout.h"),
    "Menus::priv::CDrawer": ("::s3re::game::menus::CDrawer", "game/ui/menus_layout.h"),
    "DirectX::CDirectDraw": ("::s3re::game::framework::CDirectDraw", "game/framework/framework_layout.h"),
    "DirectX::CSimpleSurface": ("::s3re::game::framework::CSimpleSurface", "game/framework/framework_layout.h"),
    "DirectX::CSurface": ("::s3re::game::framework::CSurface", "game/framework/framework_layout.h"),
    "CAnyBmp": ("::s3re::thirdparty::CAnyBmp", "thirdparty/paintlib_layout.h"),
    "CBmp": ("::s3re::thirdparty::CBmp", "thirdparty/paintlib_layout.h"),
    "CDataSource": ("::s3re::thirdparty::CDataSource", "thirdparty/paintlib_layout.h"),
    "CFileSource": ("::s3re::thirdparty::CFileSource", "thirdparty/paintlib_layout.h"),
    "CPNGDecoder": ("::s3re::thirdparty::CPNGDecoder", "thirdparty/paintlib_layout.h"),
    "CPicDecoder": ("::s3re::thirdparty::CPicDecoder", "thirdparty/paintlib_layout.h"),
    "CTextException": ("::s3re::thirdparty::CTextException", "thirdparty/paintlib_layout.h"),
    "CRequestType": ("::s3re::game::net::CRequestType", "game/net/net_help_layout.h"),
    "Dirk::CMapFile": ("::s3re::game::fileformats::CMapFile", "game/fileformats/map_file.h"),
    "Dirk::priv::CLMPlayerdata": ("::s3re::game::lobby::CLMPlayerdata", "game/net/lobby_message_classes.h"),
    "Lobby::CLMAcknowledgeMessages": ("::s3re::game::lobby::CLMAcknowledgeMessages", "game/net/lobby_message_classes.h"),
    "Lobby::CLMAddGroupToGroup": ("::s3re::game::lobby::CLMAddGroupToGroup", "game/net/lobby_message_classes.h"),
    "Lobby::CLMAddGroupToGroup2": ("::s3re::game::lobby::CLMAddGroupToGroup2", "game/net/lobby_message_classes.h"),
    "Lobby::CLMAddPlayerToGroup": ("::s3re::game::lobby::CLMAddPlayerToGroup", "game/net/lobby_message_classes.h"),
    "Lobby::CLMAdjustConnectionTimeout": ("::s3re::game::lobby::CLMAdjustConnectionTimeout", "game/net/lobby_message_classes.h"),
    "Lobby::CLMChatCommand": ("::s3re::game::lobby::CLMChatCommand", "game/net/lobby_message_classes.h"),
    "Lobby::CLMChatMessage2": ("::s3re::game::lobby::CLMChatMessage2", "game/net/lobby_message_classes.h"),
    "Lobby::CLMCheckFileVersion": ("::s3re::game::lobby::CLMCheckFileVersion", "game/net/lobby_message_classes.h"),
    "Lobby::CLMCloseConnection": ("::s3re::game::lobby::CLMCloseConnection", "game/net/lobby_message_classes.h"),
    "Lobby::CLMGameStatus": ("::s3re::game::lobby::CLMGameStatus", "game/net/lobby_message_classes.h"),
    "Lobby::CLMGeneric": ("::s3re::game::framework::CLMGeneric", "game/framework/framework_layout.h"),
    "Lobby::CLMGetImageList": ("::s3re::game::lobby::CLMGetImageList", "game/net/lobby_message_classes.h"),
    "Lobby::CLMGetLobbyServerList": ("::s3re::game::lobby::CLMGetLobbyServerList", "game/net/lobby_message_classes.h"),
    "Lobby::CLMGetTextMessage": ("::s3re::game::lobby::CLMGetTextMessage", "game/net/lobby_message_classes.h"),
    "Lobby::CLMLogon": ("::s3re::game::lobby::CLMLogon", "game/net/lobby_message_classes.h"),
    "Lobby::CLMLogout": ("::s3re::game::lobby::CLMLogout", "game/net/lobby_message_classes.h"),
    "Lobby::CLMMessageBlock": ("::s3re::game::framework::CLMMessageBlock", "game/framework/framework_layout.h"),
    "Lobby::CLMMessageId": ("::s3re::game::lobby::CLMMessageId", "game/net/lobby_message_classes.h"),
    "Lobby::CLMMinMissingAcknowledge": ("::s3re::game::lobby::CLMMinMissingAcknowledge", "game/net/lobby_message_classes.h"),
    "Lobby::CLMOpenConnection": ("::s3re::game::lobby::CLMOpenConnection", "game/net/lobby_message_classes.h"),
    "Lobby::CLMRemoveGroupFromGroup": ("::s3re::game::lobby::CLMRemoveGroupFromGroup", "game/net/lobby_message_classes.h"),
    "Lobby::CLMRemovePlayerFromGroup": ("::s3re::game::lobby::CLMRemovePlayerFromGroup", "game/net/lobby_message_classes.h"),
    "Lobby::CLMResult": ("::s3re::game::lobby::CLMResult", "game/net/lobby_message_classes.h"),
    "Lobby::CLMUpdateGroup": ("::s3re::game::lobby::CLMUpdateGroup", "game/net/lobby_message_classes.h"),
    "Lobby::CMemoryBlock": ("::s3re::game::framework::CMemoryBlock", "game/framework/framework_layout.h"),
    "Menus::priv::CLMGameDescription": ("::s3re::game::lobby::CLMGameDescription", "game/net/lobby_message_classes.h"),
    "Lobby::priv::CPlayerIndex": ("::s3re::game::lobby_protocol::PlayerIndex", "game/net/protocol_layout.h"),
    "Lobby::priv::CPlayerProtocol": ("::s3re::game::lobby_protocol::PlayerProtocol", "game/net/protocol_layout.h"),
    "Menus::priv::CLobbyManager": ("::s3re::game::CLobbyManager", "game/ui/lobby_manager_layout.h"),
    "LobbyClient::CChatMessage": ("::s3re::game::lobby::ChatMessage", "game/net/lobby_client_layout.h"),
    "LobbyClient::CGroup": ("::s3re::game::lobby::Group", "game/net/lobby_client_layout.h"),
    "LobbyClient::CPlayer": ("::s3re::game::lobby::Player", "game/net/lobby_client_layout.h"),
    "LobbyClient::CPrivateChat": ("::s3re::game::lobby::PrivateChat", "game/net/lobby_client_layout.h"),
    # the UI's callbacks
    "CDefaultFunctor<class CDropdown>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::CDropdown>", "game/ui/functors.h"),
    "CDefaultFunctor<class CListView>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::ui::CListView>", "game/ui/functors.h"),
    "CDefaultFunctor<class CUpDown>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::CUpDown>", "game/ui/functors.h"),
    "CDefaultFunctor<class CVScrollBar>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::CVScrollBar>", "game/ui/functors.h"),
    "CDefaultFunctor<class Menus::priv::CCampaignDialog>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::CCampaignDialog>", "game/ui/functors.h"),
    "CDefaultFunctor<class Menus::priv::CCreateGroupDialog>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::CCreateGroupDialog>", "game/ui/functors.h"),
    "CDefaultFunctor<class Menus::priv::CCreatePlayerDialog>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::CCreatePlayerDialog>", "game/ui/functors.h"),
    "CDefaultFunctor<class Menus::priv::CGameLaunchDialog>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::CGameLaunchDialog>", "game/ui/functors.h"),
    "CDefaultFunctor<class Menus::priv::CGameSetupDialog>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::CGameSetupDialog>", "game/ui/functors.h"),
    "CDefaultFunctor<class Menus::priv::CLoadGameDialog>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::CLoadGameDialog>", "game/ui/functors.h"),
    "CDefaultFunctor<class Menus::priv::CLobbyDialog>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::CLobbyDialog>", "game/ui/functors.h"),
    "CDefaultFunctor<class Menus::priv::CLogonDialog>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::CLogonDialog>", "game/ui/functors.h"),
    "CDefaultFunctor<class Menus::priv::CLogonStatusDialog>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::CLogonStatusDialog>", "game/ui/functors.h"),
    "CDefaultFunctor<class Menus::priv::CMainMenu>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::CMainMenu>", "game/ui/functors.h"),
    "CDefaultFunctor<class Menus::priv::CMapSelectDialog>":
        ("::s3re::game::ui::CDefaultFunctor<::s3re::game::CMapSelectDialog>", "game/ui/functors.h"),
    "CFunctor1<class CScreenElement *,class Menus::priv::CConnectionDialog,void (__thiscall Menus::priv::CConnectionDialog::*)(class CScreenElement *)>":
        ("::s3re::game::ui::CFunctor1<::s3re::game::ui::CScreenElement*, ::s3re::game::CConnectionDialog>", "game/ui/functors.h"),
    "CFunctor1<class CScreenElement *,class Menus::priv::CDownloadDialog,void (__thiscall Menus::priv::CDownloadDialog::*)(class CScreenElement *)>":
        ("::s3re::game::ui::CFunctor1<::s3re::game::ui::CScreenElement*, ::s3re::game::CDownloadDialog>", "game/ui/functors.h"),
    "CFunctor1<class CScreenElement *,class Menus::priv::CLogonDialog,void (__thiscall Menus::priv::CLogonDialog::*)(class CScreenElement *)>":
        ("::s3re::game::ui::CFunctor1<::s3re::game::ui::CScreenElement*, ::s3re::game::CLogonDialog>", "game/ui/functors.h"),
    "CFunctor1<class CScreenElement *,class Menus::priv::CMessageBox,void (__thiscall Menus::priv::CMessageBox::*)(class CScreenElement *)>":
        ("::s3re::game::ui::CFunctor1<::s3re::game::ui::CScreenElement*, ::s3re::game::CMessageBox>", "game/ui/functors.h"),
    "CFunctor2<class CScreenElement *,int,class Menus::priv::CConnectionDialog,void (__thiscall Menus::priv::CConnectionDialog::*)(class CScreenElement *,int)>":
        ("::s3re::game::ui::CFunctor2<::s3re::game::ui::CScreenElement*, std::int32_t, ::s3re::game::CConnectionDialog>", "game/ui/functors.h"),
    "CListViewFunctor<class Menus::priv::CGameLaunchDialog>":
        ("::s3re::game::ui::CListViewFunctor<::s3re::game::CGameLaunchDialog>", "game/ui/functors.h"),
    "CListViewFunctor<class Menus::priv::CGameSetupDialog>":
        ("::s3re::game::ui::CListViewFunctor<::s3re::game::CGameSetupDialog>", "game/ui/functors.h"),
    "CScrollFunctor<class CListBox>":
        ("::s3re::game::ui::CScrollFunctor<::s3re::game::ui::CListBox>", "game/ui/functors.h"),
    "CScrollFunctor<class CListView>":
        ("::s3re::game::ui::CScrollFunctor<::s3re::game::ui::CListView>", "game/ui/functors.h"),
    "CScrollFunctor<class CTextView>":
        ("::s3re::game::ui::CScrollFunctor<::s3re::game::ui::CTextView>", "game/ui/functors.h"),
    "CScrollFunctor<class Menus::priv::CLobbyDialog>":
        ("::s3re::game::ui::CScrollFunctor<::s3re::game::CLobbyDialog>", "game/ui/functors.h"),
    "CSelectFunctor<class CDropdown>":
        ("::s3re::game::ui::CSelectFunctor<::s3re::game::CDropdown>", "game/ui/functors.h"),
    "CSelectFunctor<class Menus::priv::CGameSetupDialog>":
        ("::s3re::game::ui::CSelectFunctor<::s3re::game::CGameSetupDialog>", "game/ui/functors.h"),
    "CSelectFunctor<class Menus::priv::CLoadGameDialog>":
        ("::s3re::game::ui::CSelectFunctor<::s3re::game::CLoadGameDialog>", "game/ui/functors.h"),
    "CSelectFunctor<class Menus::priv::CLobbyDialog>":
        ("::s3re::game::ui::CSelectFunctor<::s3re::game::CLobbyDialog>", "game/ui/functors.h"),
    "CSelectFunctor<class Menus::priv::CMapSelectDialog>":
        ("::s3re::game::ui::CSelectFunctor<::s3re::game::CMapSelectDialog>", "game/ui/functors.h"),
    # the computer players' agents
    "BLACK_BOARD_AGENT": ("::s3re::game::ai::BlackBoardAgent", "game/ai/ai_layout.h"),
    "LOCAL_WARE_REQUEST_AGENT": ("::s3re::game::ai::LocalWareRequestAgent", "game/ai/ai_layout.h"),
    "HOUSE_GROUND_REQUEST_AGENT": ("::s3re::game::ai::HouseGroundRequestAgent", "game/ai/ai_layout.h"),
    "HOUSE_REQUEST_AGENT": ("::s3re::game::ai::HouseRequestAgent", "game/ai/ai_layout.h"),
    "T_DO_BUILD_HOUSE_AGENT": ("::s3re::game::ai::DoBuildHouseAgent", "game/ai/ai_layout.h"),
    "GLOBAL_EXPAND_EMPIRE_AGENT": ("::s3re::game::ai::ExpandEmpireAgent", "game/ai/ai_layout.h"),
    "COMPUTER_PLAYER_AGENT": ("::s3re::game::ai::ComputerPlayerAgent", "game/ai/ai_layout.h"),
    "T_MAP_WORKER_AGENT": ("::s3re::game::ai::MapWorkerAgent", "game/ai/ai_layout.h"),
    "T_ATTACK_AGENT": ("::s3re::game::ai::AttackAgent", "game/ai/ai_layout.h"),
    "T_ECONOMY_AGENT": ("::s3re::game::ai::EconomyAgent", "game/ai/ai_layout.h"),
    "T_SAFETY_AGENT": ("::s3re::game::ai::SafetyAgent", "game/ai/ai_layout.h"),
    "CCentrumCheckAgent": ("::s3re::game::ai::CentrumCheckAgent", "game/ai/ai_layout.h"),
    # and their notes
    "BLACK_BOARD_NOTE": ("::s3re::game::ai::BlackBoardNote", "game/ai/ai_layout.h"),
    "LOCAL_WARE_REQUEST_NOTE": ("::s3re::game::ai::LocalWareRequestNote", "game/ai/ai_layout.h"),
    "HOUSE_GROUND_REQUEST_NOTE": ("::s3re::game::ai::HouseGroundRequestNote", "game/ai/ai_layout.h"),
    "HOUSE_REQUEST_NOTE": ("::s3re::game::ai::HouseRequestNote", "game/ai/ai_layout.h"),
    "T_DO_BUILD_HOUSE_NOTE": ("::s3re::game::ai::DoBuildHouseNote", "game/ai/ai_layout.h"),
    # Watcom's list iterators
    "WCListIterBase":
        ("::s3re::watcom::IsvSListIter", "watcom/isv_slist.h"),
    "WCPtrSListIter<class Win32::CWin32Waitable>":
        ("::s3re::watcom::WCPtrSListIter<::s3re::game::framework::CWin32Waitable>", "watcom/value_slist_iter.h"),
    "WCPtrConstSListIter<class Win32::CWin32Waitable>":
        ("::s3re::watcom::WCPtrConstSListIter<::s3re::game::framework::CWin32Waitable>", "watcom/value_slist_iter.h"),
    "WCValListIterBase<class DirectX::CGameThread *,class WCPtrSList<class DirectX::CGameThread>,class WCNIsvSLink<class DirectX::CGameThread *> >":
        ("::s3re::watcom::WCValListIterBase<::s3re::game::framework::CGameThread*>", "watcom/value_slist_iter.h"),
    "WCPtrSListIter<class DirectX::CGameThread>":
        ("::s3re::watcom::WCPtrSListIter<::s3re::game::framework::CGameThread>", "watcom/value_slist_iter.h"),
    "WCPtrConstSListIter<class DirectX::CGameThread>":
        ("::s3re::watcom::WCPtrConstSListIter<::s3re::game::framework::CGameThread>", "watcom/value_slist_iter.h"),
    "WCPtrConstSListIter<class DirectX::CSurface>":
        ("::s3re::watcom::WCPtrConstSListIter<::s3re::game::framework::CSurface>", "watcom/value_slist_iter.h"),
    "WCPtrConstSListIter<class DirectX::CPalette>":
        ("::s3re::watcom::WCPtrConstSListIter<::s3re::game::framework::CPalette>", "watcom/value_slist_iter.h"),
    # Watcom's lists
    "WCIsvListBase":
        ("::s3re::watcom::IsvListBase", "watcom/isv_slist.h"),
    "WCIsvSListBase<class WCNIsvSLink<bool> >":
        ("::s3re::watcom::WCIsvSListBase<bool>", "watcom/value_slist.h"),
    "WCValListBase<bool,class WCIsvSListBase<class WCNIsvSLink<bool> >,class WCNIsvSLink<bool> >":
        ("::s3re::watcom::WCValListBase<bool>", "watcom/value_slist.h"),
    "WCValSList<bool>":
        ("::s3re::watcom::WCValSList<bool>", "watcom/value_slist.h"),
    "WCStack<bool,class WCValSList<bool> >":
        ("::s3re::watcom::WCStack<bool>", "watcom/value_slist.h"),
    "WCIsvSListBase<class WCNIsvSLink<class CScreenElement *> >":
        ("::s3re::watcom::WCIsvSListBase<::s3re::game::ui::CScreenElement*>", "game/ui/screen_element_layout.h"),
    "WCValListBase<class CScreenElement *,class WCIsvSListBase<class WCNIsvSLink<class CScreenElement *> >,class WCNIsvSLink<class CScreenElement *> >":
        ("::s3re::watcom::WCValListBase<::s3re::game::ui::CScreenElement*>", "game/ui/screen_element_layout.h"),
    "WCValSList<class CScreenElement *>":
        ("::s3re::watcom::WCValSList<::s3re::game::ui::CScreenElement*>", "game/ui/screen_element_layout.h"),
    "WCStack<class CScreenElement *,class WCValSList<class CScreenElement *> >":
        ("::s3re::watcom::WCStack<::s3re::game::ui::CScreenElement*>", "game/ui/screen_element_layout.h"),
    "WCIsvSListBase<class WCNIsvSLink<class MsgConsole> >":
        ("::s3re::watcom::WCIsvSListBase<::s3re::game::ui::Message>", "game/ui/screen_element_layout.h"),
    "WCValListBase<class MsgConsole,class WCIsvSListBase<class WCNIsvSLink<class MsgConsole> >,class WCNIsvSLink<class MsgConsole> >":
        ("::s3re::watcom::WCValListBase<::s3re::game::ui::Message>", "game/ui/screen_element_layout.h"),
    "WCValSList<class MsgConsole>":
        ("::s3re::watcom::WCValSList<::s3re::game::ui::Message>", "game/ui/screen_element_layout.h"),
    "WCQueue<class MsgConsole,class WCValSList<class MsgConsole> >":
        ("::s3re::watcom::WCQueue<::s3re::game::ui::Message>", "game/ui/screen_element_layout.h"),
    "WCIsvSListBase<class WCNIsvSLink<class LobbyClient::CStatusMessage> >":
        ("::s3re::watcom::WCIsvSListBase<::s3re::game::lobby::StatusMessage>", "game/net/lobby_client_layout.h"),
    "WCValListBase<class LobbyClient::CStatusMessage,class WCIsvSListBase<class WCNIsvSLink<class LobbyClient::CStatusMessage> >,class WCNIsvSLink<class LobbyClient::CStatusMessage> >":
        ("::s3re::watcom::WCValListBase<::s3re::game::lobby::StatusMessage>", "game/net/lobby_client_layout.h"),
    "WCValSList<class LobbyClient::CStatusMessage>":
        ("::s3re::watcom::WCValSList<::s3re::game::lobby::StatusMessage>", "game/net/lobby_client_layout.h"),
    "WCQueue<class LobbyClient::CStatusMessage,class WCValSList<class LobbyClient::CStatusMessage> >":
        ("::s3re::watcom::WCQueue<::s3re::game::lobby::StatusMessage>", "game/net/lobby_client_layout.h"),
    "WCIsvSListBase<class WCNIsvSLink<class Win32::CWin32Waitable *> >":
        ("::s3re::watcom::WCIsvSListBase<::s3re::game::framework::CWin32Waitable*>", "game/framework/thread_layout.h"),
    "WCValListBase<class Win32::CWin32Waitable *,class WCIsvSListBase<class WCNIsvSLink<class Win32::CWin32Waitable *> >,class WCNIsvSLink<class Win32::CWin32Waitable *> >":
        ("::s3re::watcom::WCValListBase<::s3re::game::framework::CWin32Waitable*>", "game/framework/thread_layout.h"),
    "WCValSList<class Win32::CWin32Waitable *>":
        ("::s3re::watcom::WCValSList<::s3re::game::framework::CWin32Waitable*>", "game/framework/thread_layout.h"),
    "WCPtrListBase<class Win32::CWin32Waitable,class WCValSList<class Win32::CWin32Waitable *> >":
        ("::s3re::watcom::WCPtrListBase<::s3re::game::framework::CWin32Waitable>", "game/framework/thread_layout.h"),
    "Win32::CWin32WaitableBag<class Win32::CWin32Waitable>":
        ("::s3re::game::framework::CWin32WaitableBag<::s3re::game::framework::CWin32Waitable>", "game/framework/thread_layout.h"),
    "Win32::CWin32WaitableBag<class DirectX::CGameThread>":
        ("::s3re::game::framework::CWin32WaitableBag<::s3re::game::framework::CGameThread>", "game/framework/thread_layout.h"),
    "WCPtrSList<class Win32::CWin32Waitable>":
        ("::s3re::watcom::WCPtrSList<::s3re::game::framework::CWin32Waitable>", "game/framework/thread_layout.h"),
    "WCIsvSListBase<class WCNIsvSLink<class DirectX::CGameThread *> >":
        ("::s3re::watcom::WCIsvSListBase<::s3re::game::framework::CGameThread*>", "game/framework/thread_layout.h"),
    "WCValListBase<class DirectX::CGameThread *,class WCIsvSListBase<class WCNIsvSLink<class DirectX::CGameThread *> >,class WCNIsvSLink<class DirectX::CGameThread *> >":
        ("::s3re::watcom::WCValListBase<::s3re::game::framework::CGameThread*>", "game/framework/thread_layout.h"),
    "WCValSList<class DirectX::CGameThread *>":
        ("::s3re::watcom::WCValSList<::s3re::game::framework::CGameThread*>", "game/framework/thread_layout.h"),
    "WCPtrListBase<class DirectX::CGameThread,class WCValSList<class DirectX::CGameThread *> >":
        ("::s3re::watcom::WCPtrListBase<::s3re::game::framework::CGameThread>", "game/framework/thread_layout.h"),
    "WCPtrSList<class DirectX::CGameThread>":
        ("::s3re::watcom::WCPtrSList<::s3re::game::framework::CGameThread>", "game/framework/thread_layout.h"),
    "WCIsvSListBase<class WCNIsvSLink<class DirectX::CSurface *> >":
        ("::s3re::watcom::WCIsvSListBase<::s3re::game::framework::CSurface*>", "game/framework/thread_layout.h"),
    "WCValListBase<class DirectX::CSurface *,class WCIsvSListBase<class WCNIsvSLink<class DirectX::CSurface *> >,class WCNIsvSLink<class DirectX::CSurface *> >":
        ("::s3re::watcom::WCValListBase<::s3re::game::framework::CSurface*>", "game/framework/thread_layout.h"),
    "WCValSList<class DirectX::CSurface *>":
        ("::s3re::watcom::WCValSList<::s3re::game::framework::CSurface*>", "game/framework/thread_layout.h"),
    "WCPtrListBase<class DirectX::CSurface,class WCValSList<class DirectX::CSurface *> >":
        ("::s3re::watcom::WCPtrListBase<::s3re::game::framework::CSurface>", "game/framework/thread_layout.h"),
    "WCPtrSList<class DirectX::CSurface>":
        ("::s3re::watcom::WCPtrSList<::s3re::game::framework::CSurface>", "game/framework/thread_layout.h"),
    "WCIsvSListBase<class WCNIsvSLink<class DirectX::CPalette *> >":
        ("::s3re::watcom::WCIsvSListBase<::s3re::game::framework::CPalette*>", "game/framework/thread_layout.h"),
    "WCValListBase<class DirectX::CPalette *,class WCIsvSListBase<class WCNIsvSLink<class DirectX::CPalette *> >,class WCNIsvSLink<class DirectX::CPalette *> >":
        ("::s3re::watcom::WCValListBase<::s3re::game::framework::CPalette*>", "game/framework/thread_layout.h"),
    "WCValSList<class DirectX::CPalette *>":
        ("::s3re::watcom::WCValSList<::s3re::game::framework::CPalette*>", "game/framework/thread_layout.h"),
    "WCPtrListBase<class DirectX::CPalette,class WCValSList<class DirectX::CPalette *> >":
        ("::s3re::watcom::WCPtrListBase<::s3re::game::framework::CPalette>", "game/framework/thread_layout.h"),
    "WCPtrSList<class DirectX::CPalette>":
        ("::s3re::watcom::WCPtrSList<::s3re::game::framework::CPalette>", "game/framework/thread_layout.h"),
    # Watcom's vectors and skip lists
    "WCBareVectorBase<class CListView::CColumn>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::ListColumn>", "watcom/value_vector.h"),
    "WCBareVectorBase<class CListView::CLine>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::ListLine>", "watcom/value_vector.h"),
    "WCBareVectorBase<class CScreenElement *>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::ui::CScreenElement*>", "watcom/value_vector.h"),
    "WCBareVectorBase<class DirectX::CConnectionShortcut>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::framework::CConnectionShortcut>", "watcom/value_vector.h"),
    "WCBareVectorBase<class DirectX::CDirectDrawDevice>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::framework::DirectDrawDevice>", "watcom/value_vector.h"),
    "WCBareVectorBase<class DirectX::CDisplayMode>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::ddraw::SurfaceDesc>", "watcom/value_vector.h"),
    "WCBareVectorBase<class DirectX::CGameNetSession::CPlayerIndex>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::framework::SessionPlayerIndex>", "watcom/value_vector.h"),
    "WCBareVectorBase<class DirectX::CRunningSession>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::framework::CRunningSession>", "watcom/value_vector.h"),
    "WCBareVectorBase<class Dirk::CPlayer>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::DirkPlayer>", "game/ui/game_settings_layout.h"),
    "WCBareVectorBase<class Dirk::CTeam>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::CTeam>", "game/ui/game_settings_layout.h"),
    "WCBareVectorBase<class Lobby::CGamePlayerStatus>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::lobby::GamePlayerStatus>", "watcom/value_vector.h"),
    "WCBareVectorBase<class Lobby::CImageDescription>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::lobby::ImageDescription>", "watcom/value_vector.h"),
    "WCBareVectorBase<class Lobby::CLMGeneric>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::framework::CLMGeneric>", "watcom/value_vector.h"),
    "WCBareVectorBase<class Lobby::CLMLobbyServerList::CServerData>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::lobby::ServerData>", "watcom/value_vector.h"),
    "WCBareVectorBase<class Lobby::CLMMessageBlock>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::framework::CLMMessageBlock>", "watcom/value_vector.h"),
    "WCBareVectorBase<class Lobby::CSocketAddress>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::lobby::SocketAddress>", "watcom/value_vector.h"),
    "WCBareVectorBase<class Lobby::priv::CPlayerIndex>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::lobby_protocol::PlayerIndex>", "watcom/value_vector.h"),
    "WCBareVectorBase<class LobbyClient::CChatMessage>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::lobby::ChatMessage>", "watcom/value_vector.h"),
    "WCBareVectorBase<class LobbyClient::CGroup>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::lobby::Group>", "watcom/value_vector.h"),
    "WCBareVectorBase<class LobbyClient::CPlayer>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::lobby::Player>", "watcom/value_vector.h"),
    "WCBareVectorBase<class LobbyClient::CPrivateChat>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::lobby::PrivateChat>", "watcom/value_vector.h"),
    "WCBareVectorBase<class LobbyClient::CStatusMessage>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::lobby::StatusMessage>", "watcom/value_vector.h"),
    "WCBareVectorBase<class LobbyClient::priv::CLobbyServer>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::framework::CLobbyServer>", "watcom/value_vector.h"),
    "WCBareVectorBase<class String>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::msvc6::String>", "watcom/value_vector.h"),
    "WCBareVectorBase<int>":
        ("::s3re::watcom::WCBareVectorBase<int>", "watcom/value_vector.h"),
    "WCBareVectorBase<long>":
        ("::s3re::watcom::WCBareVectorBase<long>", "watcom/value_vector.h"),
    "WCBareVectorBase<struct GameChunkDescription>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::game::fileformats::SaveHeaderChunk>", "watcom/value_vector.h"),
    "WCBareVectorBase<struct HFONT__ *>":
        ("::s3re::watcom::WCBareVectorBase<::s3re::SystemFont*>", "watcom/value_vector.h"),
    "WCBareVectorBase<unsigned int>":
        ("::s3re::watcom::WCBareVectorBase<unsigned>", "watcom/value_vector.h"),
    "WCBareVectorBase<unsigned long>":
        ("::s3re::watcom::WCBareVectorBase<unsigned long>", "watcom/value_vector.h"),
    "WCBareVectorBase<unsigned short>":
        ("::s3re::watcom::WCBareVectorBase<unsigned short>", "watcom/value_vector.h"),
    "WCBareVectorBase<void *>":
        ("::s3re::watcom::WCBareVectorBase<void*>", "watcom/value_vector.h"),
    "WCOrderedVectorBase<class Lobby::CLMGeneric>":
        ("::s3re::watcom::WCOrderedVectorBase<::s3re::game::framework::CLMGeneric>", "watcom/value_vector.h"),
    "WCOrderedVectorBase<class Lobby::CLMLobbyServerList::CServerData>":
        ("::s3re::watcom::WCOrderedVectorBase<::s3re::game::lobby::ServerData>", "watcom/value_vector.h"),
    "WCOrderedVectorBase<class Lobby::CLMMessageBlock>":
        ("::s3re::watcom::WCOrderedVectorBase<::s3re::game::framework::CLMMessageBlock>", "watcom/value_vector.h"),
    "WCOrderedVectorBase<class LobbyClient::CChatMessage>":
        ("::s3re::watcom::WCOrderedVectorBase<::s3re::game::lobby::ChatMessage>", "watcom/value_vector.h"),
    "WCOrderedVectorBase<class LobbyClient::CPrivateChat>":
        ("::s3re::watcom::WCOrderedVectorBase<::s3re::game::lobby::PrivateChat>", "watcom/value_vector.h"),
    "WCOrderedVectorBase<class LobbyClient::CStatusMessage>":
        ("::s3re::watcom::WCOrderedVectorBase<::s3re::game::lobby::StatusMessage>", "watcom/value_vector.h"),
    "WCOrderedVectorBase<class String>":
        ("::s3re::watcom::WCOrderedVectorBase<::s3re::msvc6::String>", "watcom/value_vector.h"),
    "WCOrderedVectorBase<int>":
        ("::s3re::watcom::WCOrderedVectorBase<int>", "watcom/value_vector.h"),
    "WCOrderedVectorBase<long>":
        ("::s3re::watcom::WCOrderedVectorBase<long>", "watcom/value_vector.h"),
    "WCOrderedVectorBase<unsigned int>":
        ("::s3re::watcom::WCOrderedVectorBase<unsigned>", "watcom/value_vector.h"),
    "WCOrderedVectorBase<void *>":
        ("::s3re::watcom::WCOrderedVectorBase<void*>", "watcom/value_vector.h"),
    "WCPtrOrderedVector<class CAcknowledgeType>":
        ("::s3re::watcom::WCPtrOrderedVector<::s3re::game::net::CAcknowledgeType>", "watcom/value_vector.h"),
    "WCPtrOrderedVector<class CRequestType>":
        ("::s3re::watcom::WCPtrOrderedVector<::s3re::game::net::CRequestType>", "watcom/value_vector.h"),
    "WCPtrSortedVector<class CAnnounceType>":
        ("::s3re::watcom::WCPtrSortedVector<::s3re::game::net::CAnnounceType>", "watcom/value_vector.h"),
    "WCPtrSortedVector<class CExecuteType>":
        ("::s3re::watcom::WCPtrSortedVector<::s3re::game::net::CExecuteType>", "watcom/value_vector.h"),
    "WCPtrSortedVector<class DirectX::CPlayer>":
        ("::s3re::watcom::WCPtrSortedVector<::s3re::game::framework::CPlayer>", "watcom/value_vector.h"),
    "WCPtrSortedVector<class Lobby::CSocketAddress>":
        ("::s3re::watcom::WCPtrSortedVector<::s3re::game::lobby::SocketAddress>", "watcom/value_vector.h"),
    "WCPtrVectorBase<class CAcknowledgeType,class WCOrderedVectorBase<void *> >":
        ("::s3re::watcom::WCPtrVectorBase<::s3re::game::net::CAcknowledgeType, ::s3re::watcom::WCOrderedVectorBase<void*>>", "watcom/value_vector.h"),
    "WCPtrVectorBase<class CAnnounceType,class WCSortedVectorBase<void *> >":
        ("::s3re::watcom::WCPtrVectorBase<::s3re::game::net::CAnnounceType, ::s3re::watcom::WCSortedVectorBase<void*>>", "watcom/value_vector.h"),
    "WCPtrVectorBase<class CExecuteType,class WCSortedVectorBase<void *> >":
        ("::s3re::watcom::WCPtrVectorBase<::s3re::game::net::CExecuteType, ::s3re::watcom::WCSortedVectorBase<void*>>", "watcom/value_vector.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<int,class CScreenElement *> >":
        ("::s3re::watcom::WCSkipListBase<int, ::s3re::game::ui::CScreenElement*>", "watcom/skip_list_pairs.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<int,class DirectX::CSoundEffectBuffer> >":
        ("::s3re::watcom::WCSkipListBase<int, ::s3re::game::framework::CSoundEffectBuffer>", "watcom/skip_list_pairs.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<int,class String> >":
        ("::s3re::watcom::WCSkipListBase<int, ::s3re::msvc6::String>", "watcom/skip_list_pairs.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<int,struct HFONT__ *> >":
        ("::s3re::watcom::WCSkipListBase<int, ::s3re::SystemFont*>", "watcom/skip_list_pairs.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<int,struct HICON__ *> >":
        ("::s3re::watcom::WCSkipListBase<int, ::s3re::SystemIcon*>", "watcom/skip_list_pairs.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<struct HWND__ *,class Win32::CCDAudio *> >":
        ("::s3re::watcom::WCSkipListBase<::s3re::SystemWindow*, ::s3re::game::framework::CCDAudio*>", "watcom/skip_list_pairs.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<unsigned int,class DirectX::CSoundEffect *> >":
        ("::s3re::watcom::WCSkipListBase<unsigned, ::s3re::game::framework::CSoundEffect*>", "watcom/skip_list_pairs.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<unsigned int,class Lobby::CLMMessageBlock> >":
        ("::s3re::watcom::WCSkipListBase<unsigned, ::s3re::game::framework::CLMMessageBlock>", "watcom/skip_list_pairs.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<unsigned int,class String> >":
        ("::s3re::watcom::WCSkipListBase<unsigned, ::s3re::msvc6::String>", "watcom/skip_list_pairs.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<unsigned int,class WCValOrderedVector<class String> > >":
        ("::s3re::watcom::WCSkipListBase<unsigned, ::s3re::watcom::WCValOrderedVector<::s3re::msvc6::String>>", "watcom/skip_list_pairs.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<unsigned int,int> >":
        ("::s3re::watcom::WCSkipListBase<unsigned, int>", "watcom/skip_list_pairs.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<unsigned int,unsigned int> >":
        ("::s3re::watcom::WCSkipListBase<unsigned, unsigned>", "watcom/skip_list_pairs.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<unsigned int,void *> >":
        ("::s3re::watcom::WCSkipListBase<unsigned, void*>", "watcom/skip_list_pairs.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<unsigned long,class WCPtrSortedVector<class CExecuteType> > >":
        ("::s3re::watcom::WCSkipListBase<unsigned long, ::s3re::watcom::WCPtrSortedVector<::s3re::game::net::CExecuteType>>", "watcom/skip_list_pairs.h"),
    "WCSkipListBase<class WCSkipListDictKeyVal<unsigned long,struct CNetSession::CSyncInfo> >":
        ("::s3re::watcom::WCSkipListBase<unsigned long, ::s3re::game::net::SyncInfo>", "watcom/skip_list_pairs.h"),
    "WCSkipListIterBase<class WCSkipListDictKeyVal<int,class DirectX::CSoundEffectBuffer> >":
        ("::s3re::watcom::WCSkipListIterBase<int, ::s3re::game::framework::CSoundEffectBuffer>", "watcom/skip_list_pairs.h"),
    "WCSkipListIterBase<class WCSkipListDictKeyVal<int,class String> >":
        ("::s3re::watcom::WCSkipListIterBase<int, ::s3re::msvc6::String>", "watcom/skip_list_pairs.h"),
    "WCSkipListIterBase<class WCSkipListDictKeyVal<unsigned int,class DirectX::CSoundEffect *> >":
        ("::s3re::watcom::WCSkipListIterBase<unsigned, ::s3re::game::framework::CSoundEffect*>", "watcom/skip_list_pairs.h"),
    "WCSkipListIterBase<class WCSkipListDictKeyVal<unsigned int,class Lobby::CLMMessageBlock> >":
        ("::s3re::watcom::WCSkipListIterBase<unsigned, ::s3re::game::framework::CLMMessageBlock>", "watcom/skip_list_pairs.h"),
    "WCSkipListIterBase<class WCSkipListDictKeyVal<unsigned long,class WCPtrSortedVector<class CExecuteType> > >":
        ("::s3re::watcom::WCSkipListIterBase<unsigned long, ::s3re::watcom::WCPtrSortedVector<::s3re::game::net::CExecuteType>>", "watcom/skip_list_pairs.h"),
    "WCSkipListIterBase<class WCSkipListDictKeyVal<unsigned long,struct CNetSession::CSyncInfo> >":
        ("::s3re::watcom::WCSkipListIterBase<unsigned long, ::s3re::game::net::SyncInfo>", "watcom/skip_list_pairs.h"),
    "WCSortedVectorBase<class DirectX::CRunningSession>":
        ("::s3re::watcom::WCSortedVectorBase<::s3re::game::framework::CRunningSession>", "watcom/value_vector.h"),
    "WCSortedVectorBase<class LobbyClient::CGroup>":
        ("::s3re::watcom::WCSortedVectorBase<::s3re::game::lobby::Group>", "watcom/value_vector.h"),
    "WCSortedVectorBase<class LobbyClient::CPlayer>":
        ("::s3re::watcom::WCSortedVectorBase<::s3re::game::lobby::Player>", "watcom/value_vector.h"),
    "WCSortedVectorBase<class LobbyClient::priv::CLobbyServer>":
        ("::s3re::watcom::WCSortedVectorBase<::s3re::game::framework::CLobbyServer>", "watcom/value_vector.h"),
    "WCSortedVectorBase<class String>":
        ("::s3re::watcom::WCSortedVectorBase<::s3re::msvc6::String>", "watcom/value_vector.h"),
    "WCSortedVectorBase<int>":
        ("::s3re::watcom::WCSortedVectorBase<int>", "watcom/value_vector.h"),
    "WCSortedVectorBase<unsigned int>":
        ("::s3re::watcom::WCSortedVectorBase<unsigned>", "watcom/value_vector.h"),
    "WCSortedVectorBase<unsigned long>":
        ("::s3re::watcom::WCSortedVectorBase<unsigned long>", "watcom/value_vector.h"),
    "WCSortedVectorBase<void *>":
        ("::s3re::watcom::WCSortedVectorBase<void*>", "watcom/value_vector.h"),
    "WCValOrderedVector<class CListView::CColumn>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::ListColumn>", "watcom/value_vector.h"),
    "WCValOrderedVector<class CListView::CLine>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::ListLine>", "watcom/value_vector.h"),
    "WCValOrderedVector<class CScreenElement *>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::ui::CScreenElement*>", "watcom/value_vector.h"),
    "WCValOrderedVector<class DirectX::CConnectionShortcut>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::framework::CConnectionShortcut>", "watcom/value_vector.h"),
    "WCValOrderedVector<class DirectX::CDirectDrawDevice>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::framework::DirectDrawDevice>", "watcom/value_vector.h"),
    "WCValOrderedVector<class DirectX::CDisplayMode>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::ddraw::SurfaceDesc>", "watcom/value_vector.h"),
    "WCValOrderedVector<class Dirk::CPlayer>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::DirkPlayer>", "game/ui/game_settings_layout.h"),
    "WCValOrderedVector<class Lobby::CImageDescription>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::lobby::ImageDescription>", "watcom/value_vector.h"),
    "WCValOrderedVector<class Lobby::CLMGeneric>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::framework::CLMGeneric>", "watcom/value_vector.h"),
    "WCValOrderedVector<class Lobby::CLMLobbyServerList::CServerData>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::lobby::ServerData>", "watcom/value_vector.h"),
    "WCValOrderedVector<class Lobby::CLMMessageBlock>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::framework::CLMMessageBlock>", "watcom/value_vector.h"),
    "WCValOrderedVector<class Lobby::CSocketAddress>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::lobby::SocketAddress>", "watcom/value_vector.h"),
    "WCValOrderedVector<class Lobby::priv::CPlayerIndex>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::lobby_protocol::PlayerIndex>", "watcom/value_vector.h"),
    "WCValOrderedVector<class LobbyClient::CChatMessage>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::lobby::ChatMessage>", "watcom/value_vector.h"),
    "WCValOrderedVector<class LobbyClient::CPrivateChat>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::lobby::PrivateChat>", "watcom/value_vector.h"),
    "WCValOrderedVector<class LobbyClient::CStatusMessage>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::lobby::StatusMessage>", "watcom/value_vector.h"),
    "WCValOrderedVector<class String>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::msvc6::String>", "watcom/value_vector.h"),
    "WCValOrderedVector<int>":
        ("::s3re::watcom::WCValOrderedVector<int>", "watcom/value_vector.h"),
    "WCValOrderedVector<long>":
        ("::s3re::watcom::WCValOrderedVector<long>", "watcom/value_vector.h"),
    "WCValOrderedVector<struct GameChunkDescription>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::game::fileformats::SaveHeaderChunk>", "game/fileformats/savegame_chunks.h"),
    "WCValOrderedVector<struct HFONT__ *>":
        ("::s3re::watcom::WCValOrderedVector<::s3re::SystemFont*>", "watcom/value_vector.h"),
    "WCValOrderedVector<unsigned int>":
        ("::s3re::watcom::WCValOrderedVector<unsigned>", "watcom/value_vector.h"),
    "WCValOrderedVector<unsigned short>":
        ("::s3re::watcom::WCValOrderedVector<unsigned short>", "watcom/value_vector.h"),
    "WCValOrderedVector<void *>":
        ("::s3re::watcom::WCValOrderedVector<void*>", "watcom/value_vector.h"),
    "WCValSkipListDict<int,class CScreenElement *>":
        ("::s3re::watcom::WCValSkipListDict<int, ::s3re::game::ui::CScreenElement*>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDict<int,class DirectX::CSoundEffectBuffer>":
        ("::s3re::watcom::WCValSkipListDict<int, ::s3re::game::framework::CSoundEffectBuffer>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDict<int,class String>":
        ("::s3re::watcom::WCValSkipListDict<int, ::s3re::msvc6::String>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDict<int,struct HFONT__ *>":
        ("::s3re::watcom::WCValSkipListDict<int, ::s3re::SystemFont*>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDict<int,struct HICON__ *>":
        ("::s3re::watcom::WCValSkipListDict<int, ::s3re::SystemIcon*>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDict<struct HWND__ *,class Win32::CCDAudio *>":
        ("::s3re::watcom::WCValSkipListDict<::s3re::SystemWindow*, ::s3re::game::framework::CCDAudio*>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDict<unsigned int,class DirectX::CSoundEffect *>":
        ("::s3re::watcom::WCValSkipListDict<unsigned, ::s3re::game::framework::CSoundEffect*>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDict<unsigned int,class Lobby::CLMMessageBlock>":
        ("::s3re::watcom::WCValSkipListDict<unsigned, ::s3re::game::framework::CLMMessageBlock>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDict<unsigned int,class String>":
        ("::s3re::watcom::WCValSkipListDict<unsigned, ::s3re::msvc6::String>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDict<unsigned int,class WCValOrderedVector<class String> >":
        ("::s3re::watcom::WCValSkipListDict<unsigned, ::s3re::watcom::WCValOrderedVector<::s3re::msvc6::String>>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDict<unsigned int,int>":
        ("::s3re::watcom::WCValSkipListDict<unsigned, int>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDict<unsigned int,unsigned int>":
        ("::s3re::watcom::WCValSkipListDict<unsigned, unsigned>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDict<unsigned int,void *>":
        ("::s3re::watcom::WCValSkipListDict<unsigned, void*>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDict<unsigned long,class WCPtrSortedVector<class CExecuteType> >":
        ("::s3re::watcom::WCValSkipListDict<unsigned long, ::s3re::watcom::WCPtrSortedVector<::s3re::game::net::CExecuteType>>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDict<unsigned long,struct CNetSession::CSyncInfo>":
        ("::s3re::watcom::WCValSkipListDict<unsigned long, ::s3re::game::net::SyncInfo>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDictIter<int,class CScreenElement *>":
        ("::s3re::watcom::WCValSkipListDictIter<int, ::s3re::game::ui::CScreenElement*>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDictIter<int,class DirectX::CSoundEffectBuffer>":
        ("::s3re::watcom::WCValSkipListDictIter<int, ::s3re::game::framework::CSoundEffectBuffer>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDictIter<int,class String>":
        ("::s3re::watcom::WCValSkipListDictIter<int, ::s3re::msvc6::String>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDictIter<int,struct HFONT__ *>":
        ("::s3re::watcom::WCValSkipListDictIter<int, ::s3re::SystemFont*>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDictIter<unsigned int,class DirectX::CSoundEffect *>":
        ("::s3re::watcom::WCValSkipListDictIter<unsigned, ::s3re::game::framework::CSoundEffect*>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDictIter<unsigned int,class Lobby::CLMMessageBlock>":
        ("::s3re::watcom::WCValSkipListDictIter<unsigned, ::s3re::game::framework::CLMMessageBlock>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDictIter<unsigned int,void *>":
        ("::s3re::watcom::WCValSkipListDictIter<unsigned, void*>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDictIter<unsigned long,class WCPtrSortedVector<class CExecuteType> >":
        ("::s3re::watcom::WCValSkipListDictIter<unsigned long, ::s3re::watcom::WCPtrSortedVector<::s3re::game::net::CExecuteType>>", "watcom/skip_list_pairs.h"),
    "WCValSkipListDictIter<unsigned long,struct CNetSession::CSyncInfo>":
        ("::s3re::watcom::WCValSkipListDictIter<unsigned long, ::s3re::game::net::SyncInfo>", "watcom/skip_list_pairs.h"),
    "WCValSortedVector<class DirectX::CGameNetSession::CPlayerIndex>":
        ("::s3re::watcom::WCValSortedVector<::s3re::game::framework::SessionPlayerIndex>", "watcom/value_vector.h"),
    "WCValSortedVector<class DirectX::CRunningSession>":
        ("::s3re::watcom::WCValSortedVector<::s3re::game::framework::CRunningSession>", "watcom/value_vector.h"),
    "WCValSortedVector<class Dirk::CTeam>":
        ("::s3re::watcom::WCValSortedVector<::s3re::game::CTeam>", "game/ui/game_settings_layout.h"),
    "WCValSortedVector<class Lobby::CGamePlayerStatus>":
        ("::s3re::watcom::WCValSortedVector<::s3re::game::lobby::GamePlayerStatus>", "watcom/value_vector.h"),
    "WCValSortedVector<class LobbyClient::CGroup>":
        ("::s3re::watcom::WCValSortedVector<::s3re::game::lobby::Group>", "watcom/value_vector.h"),
    "WCValSortedVector<class LobbyClient::CPlayer>":
        ("::s3re::watcom::WCValSortedVector<::s3re::game::lobby::Player>", "watcom/value_vector.h"),
    "WCValSortedVector<class LobbyClient::priv::CLobbyServer>":
        ("::s3re::watcom::WCValSortedVector<::s3re::game::framework::CLobbyServer>", "watcom/value_vector.h"),
    "WCValSortedVector<class String>":
        ("::s3re::watcom::WCValSortedVector<::s3re::msvc6::String>", "watcom/value_vector.h"),
    "WCValSortedVector<int>":
        ("::s3re::watcom::WCValSortedVector<int>", "watcom/value_vector.h"),
    "WCValSortedVector<unsigned int>":
        ("::s3re::watcom::WCValSortedVector<unsigned>", "watcom/value_vector.h"),
    "WCValSortedVector<unsigned long>":
        ("::s3re::watcom::WCValSortedVector<unsigned long>", "watcom/value_vector.h"),
    "WCVectorBase<class CListView::CColumn>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::ListColumn>", "watcom/value_vector.h"),
    "WCVectorBase<class CListView::CLine>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::ListLine>", "watcom/value_vector.h"),
    "WCVectorBase<class DirectX::CConnectionShortcut>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::framework::CConnectionShortcut>", "watcom/value_vector.h"),
    "WCVectorBase<class DirectX::CDirectDrawDevice>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::framework::DirectDrawDevice>", "watcom/value_vector.h"),
    "WCVectorBase<class DirectX::CDisplayMode>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::ddraw::SurfaceDesc>", "watcom/value_vector.h"),
    "WCVectorBase<class DirectX::CRunningSession>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::framework::CRunningSession>", "watcom/value_vector.h"),
    "WCVectorBase<class Dirk::CPlayer>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::DirkPlayer>", "game/ui/game_settings_layout.h"),
    "WCVectorBase<class Lobby::CImageDescription>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::lobby::ImageDescription>", "watcom/value_vector.h"),
    "WCVectorBase<class Lobby::CLMGeneric>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::framework::CLMGeneric>", "watcom/value_vector.h"),
    "WCVectorBase<class Lobby::CLMLobbyServerList::CServerData>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::lobby::ServerData>", "watcom/value_vector.h"),
    "WCVectorBase<class Lobby::CSocketAddress>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::lobby::SocketAddress>", "watcom/value_vector.h"),
    "WCVectorBase<class LobbyClient::CChatMessage>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::lobby::ChatMessage>", "watcom/value_vector.h"),
    "WCVectorBase<class LobbyClient::CGroup>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::lobby::Group>", "watcom/value_vector.h"),
    "WCVectorBase<class LobbyClient::CPlayer>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::lobby::Player>", "watcom/value_vector.h"),
    "WCVectorBase<class LobbyClient::priv::CLobbyServer>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::framework::CLobbyServer>", "watcom/value_vector.h"),
    "WCVectorBase<class String>":
        ("::s3re::watcom::WCVectorBase<::s3re::msvc6::String>", "watcom/value_vector.h"),
    "WCVectorBase<int>":
        ("::s3re::watcom::WCVectorBase<int>", "watcom/value_vector.h"),
    "WCVectorBase<struct GameChunkDescription>":
        ("::s3re::watcom::WCVectorBase<::s3re::game::fileformats::SaveHeaderChunk>", "watcom/value_vector.h"),
    "WCVectorBase<unsigned int>":
        ("::s3re::watcom::WCVectorBase<unsigned>", "watcom/value_vector.h"),
    "WCVectorBase<unsigned long>":
        ("::s3re::watcom::WCVectorBase<unsigned long>", "watcom/value_vector.h"),
    "WCVectorBase<void *>":
        ("::s3re::watcom::WCVectorBase<void*>", "watcom/value_vector.h"),
    "WCSkipNonTempBase": ("::s3re::watcom::WCSkipNonTempBase", "watcom/value_skip_list.h"),
    "WCExcept": ("::s3re::watcom::WCExcept", "watcom/except.h"),
    "WCIterExcept": ("::s3re::watcom::WCIterExcept", "watcom/except.h"),
}


# The other types that are thrown or caught (decorated name -> C++ type).
PLAIN_TYPES = {
    ".H": "int",
    ".D": "char",
    ".I": "unsigned int",
    ".?AVException@exceptions@cmy@@": "::s3re::game::credits::CreditsError",
}
CREDITS_ERROR_HEADER = "game/ui/credits_text.h"


def converted_classes():
    """{decorated name of the original's type descriptor (".?AVX@@"): (C++ name,
    header)} of the real C++ virtual classes."""
    real = idiomatic.virtual_classes(idiomatic.working_tree(idiomatic.load_cache()))["realClasses"]
    with open(idiomatic.CLASSES, encoding="utf-8") as f:
        mangled = {c["name"]: c["mangled"] for c in json.load(f)["classes"]}
    missing = sorted(set(real) - set(CPP_CLASSES))
    if missing:
        sys.exit(f"class_data: real C++ virtual classes without a CPP_CLASSES entry: {', '.join(missing)}")
    return {mangled[name]: CPP_CLASSES[name] for name in real}


class Builder:
    def __init__(self):
        self.base, self.image = load_image()
        self.registrations = call_lint.scan()[3]
        self.structures = {}  # address -> (comment, [text of each word], writable)
        self.not_ours = []
        self.converted = converted_classes()
        self.typeids = {}  # address -> (decorated name, C++ type): the compiler's descriptors

    def word(self, address):
        return struct.unpack_from("<I", self.image, address - self.base)[0]

    def words(self, address, count):
        return [self.word(address + 4 * k) for k in range(count)]

    @staticmethod
    def pointer(address):
        return f"S3RE_CLASS_DATA(0x{address:x})"

    def add(self, address, comment, words, writable=False):
        self.structures[address] = (comment, words, writable)

    def compiler_type(self, name):
        """The C++ type whose compiler-made descriptor replaces the original's
        `name` (a real class or a pointer to one), else None."""
        if name in self.converted:
            return self.converted[name][0]
        for prefix, qualifier in ((".PAV", ""), (".PBV", "const ")):
            if name.startswith(prefix) and ".?AV" + name[4:] in self.converted:
                return f"{qualifier}{self.converted['.?AV' + name[4:]][0]}*"
        return None

    def cpp_type(self, name):
        """The C++ type of a thrown or caught type's decorated name."""
        if name in PLAIN_TYPES:
            return PLAIN_TYPES[name]
        if name.startswith(".PA"):
            return self.cpp_type(("." if name[3] == "P" else ".?A") + name[3:]) + "*"
        cpp = self.compiler_type(name)
        if cpp is None:
            sys.exit(f"class_data: no C++ type for {name} (64-bit build)")
        return cpp

    def descriptor_name(self, address):
        start = address + 8 - self.base
        return self.image[start:self.image.index(b"\0", start)].decode("ascii")

    def type_descriptor(self, address):
        if address in self.typeids:
            return f"reinterpret_cast<std::uintptr_t>(&typeid({self.typeids[address][1]}))"
        if address not in self.structures:
            start = address + 8 - self.base
            name = self.image[start:self.image.index(b"\0", start)]
            cpp = self.compiler_type(name.decode("ascii"))
            if cpp is not None:
                self.typeids[address] = (name.decode("ascii"), cpp)
                return self.type_descriptor(address)
            padded = name + b"\0" * (4 - len(name) % 4)
            text = name.decode("ascii")
            vtable = self.word(address)
            self.add(address, f"type descriptor {text}",
                     [f"reinterpret_cast<std::uintptr_t>(&g_vtable_0x{vtable:x}[1])", "0"]
                     + [f"0x{value:08x}" for value in struct.unpack(f"<{len(padded) // 4}I", padded)], True)
        return self.pointer(address)

    def hierarchy(self, address):
        if address not in self.structures:
            signature, attributes, count, array = self.words(address, 4)
            self.add(address, "class hierarchy", [])
            bases = [self.base_class(self.word(array + 4 * k)) for k in range(count)]
            self.add(array, "base classes", bases)
            self.add(address, "class hierarchy", [str(signature), str(attributes), str(count), self.pointer(array)])
        return self.pointer(address)

    def base_class(self, address):
        if address not in self.structures:
            descriptor, *rest = self.words(address, 6)
            self.add(address, "base class", [self.type_descriptor(descriptor)] + [f"0x{v:x}" for v in rest])
        return self.pointer(address)

    def locator(self, address):
        if address not in self.structures:
            signature, offset, constructor, descriptor, hierarchy = self.words(address, 5)
            self.add(address, "complete object locator",
                     [str(signature), f"0x{offset:x}", f"0x{constructor:x}", self.type_descriptor(descriptor),
                      self.hierarchy(hierarchy)])
        return self.pointer(address)

    def function(self, address):
        if address == 0:
            return "0"
        try:
            name = declare_callees.declaration(address, self.registrations)[3]
        except declare_callees.NotDeclarable:
            self.not_ours.append(address)
            return f"0x{address:08x}"
        return f"reinterpret_cast<std::uintptr_t>(S3RE_CALL(0x{address:08x}, {name}))"

    def catchable_type(self, address):
        if address not in self.structures:
            properties, descriptor, a, b, c, size, copy = self.words(address, 7)
            self.add(address, "catchable type",
                     [str(properties), self.type_descriptor(descriptor), f"0x{a:x}", f"0x{b:x}", f"0x{c:x}",
                      str(size), self.function(copy)])
        return self.pointer(address)

    def throw_info(self, address):
        if address not in self.structures:
            attributes, unwind, forward, array = self.words(address, 4)
            count = self.word(array)
            types = [self.catchable_type(self.word(array + 4 + 4 * k)) for k in range(count)]
            self.add(array, "catchable types", [str(count)] + types)
            self.add(address, "throw info", [str(attributes), self.function(unwind), str(forward), self.pointer(array)])

    def vbtable(self, address, starts):
        first, *rest = self.words(address, VBTABLE_MOST)
        if first not in (0, 0xFFFFFFFC):
            sys.exit(f"class_data: {address:#x} does not look like a virtual-base table")
        words = [f"0x{first:x}"]
        for k, value in enumerate(rest, 1):
            if address + 4 * k in starts or not 0 < value < SMALL_OFFSET:
                break
            words.append(f"0x{value:x}")
        if len(words) < 2:
            sys.exit(f"class_data: the virtual-base table {address:#x} is empty")
        self.add(address, "virtual-base table", words)


def roots():
    """[(namespace, name, address)] of the S3RE_DATA_CONSTANT and S3RE_CLASS_RECORD entries."""
    with open(vtable_tables.VTABLES_H, encoding="utf-8") as f:
        text = f.read()
    out, namespace = [], ""
    for opened, name, address in CONSTANT.findall(text):
        if opened:
            namespace = opened
        else:
            out.append((namespace, name, int(address, 16)))
    declared = len(re.findall(r"^S3RE_(?:DATA_CONSTANT|CLASS_RECORD)\(", text, re.M))
    if declared != len(out):
        sys.exit(f"class_data: vtables.h has {declared} S3RE_DATA_CONSTANT lines, {len(out)} understood")
    return out


def generate():
    build = Builder()
    entries = roots()
    starts = {address for _, _, address in entries} | {v - 4 for v in vtable_tables.rtti_vtables()}
    for vtable in vtable_tables.named_vtables():
        build.locator(build.word(vtable - 4))
    for namespace, _, address in entries:
        if namespace == "type_descriptor":
            build.type_descriptor(address)
        elif namespace == "throw_info":
            build.throw_info(address)
        else:
            build.vbtable(address, starts)
    title = ["// Generated by tools/class_data.py gen from S3.EXE's class data and game/vtables.h: do not edit."]
    header = title + [
        "// The direct build's copies of the class data the original's compiler made (RTTI,",
        "// virtual-base tables, throw infos; standalone stage 3, step 11), by original address.", "",
        "#pragma once", "", '#include "common/word_size.h"', "", "#include <cstdint>", "#include <typeinfo>", "",
        "// The address of the class data at `address`: S3.EXE's, or in the direct build ours",
        "// (for the type descriptor of a real C++ virtual class the compiler's: its",
        "// g_class_0x... is a pointer to the type_info, tools/class_data.py). In the 64-bit",
        "// build the compiler's type_info or throw info of the C++ type.",
        "#if S3RE_64BIT()",
        "#define S3RE_CLASS_DATA(address) (::s3re::game::ClassData_##address())",
        "", "namespace s3re::game {"]
    wide = ["#if S3RE_64BIT()", ""]
    records = {address: namespace for namespace, _, address in entries
               if namespace in ("type_descriptor", "throw_info")}
    names = {a: build.descriptor_name(a if records[a] == "type_descriptor"
                                      else build.word(build.word(build.word(a + 12) + 4) + 4)) for a in records}
    by_type = {cpp: header for cpp, header in build.converted.values()}
    types = {a: build.cpp_type(names[a]) for a in records}
    wide += sorted({f'#include "{by_type.get(t.rstrip("*"), CREDITS_ERROR_HEADER)}"' for t in types.values()
                    if t.startswith("::")})
    wide += ["", '#include "msvc6/exception_data.h"', '#include "msvc6/try_finally.h"', "", "#include <type_traits>",
             "#include <typeinfo>", "", "namespace s3re::game {", "",
             "// Throws the object at `object` (the caller's bytes: gone once the copy is thrown).",
             "template <typename T>", "[[noreturn]] static void Raise(void* object) {",
             "    T& thrown = *static_cast<T*>(object);",
             "    if constexpr (std::is_class_v<T>) {",
             "        auto destroy = [&](bool) { thrown.~T(); };",
             "        msvc6::FinallyGuard guard(destroy);",
             "        throw T(thrown);",
             "    } else {", "        throw thrown;", "    }", "}", "",
             "template <typename T>", "static std::uintptr_t ThrowInfoOf(T*) {",
             "    static constexpr msvc6::ThrowInfo kInfo{&Raise<T>};",
             "    return reinterpret_cast<std::uintptr_t>(&kInfo);", "}", ""]
    for address in sorted(records):
        header.append(f"std::uintptr_t ClassData_0x{address:x}();  // {names[address]}")
        value = (f"reinterpret_cast<std::uintptr_t>(&typeid({types[address]}))"
                 if records[address] == "type_descriptor" else f"ThrowInfoOf<{types[address]}>(nullptr)")
        wide.append(f"std::uintptr_t ClassData_0x{address:x}() {{ return {value}; }}")
    wide += ["", "}  // namespace s3re::game", ""]
    header += [
        "}  // namespace s3re::game", "",
        "#elif defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS",
        "#define S3RE_CLASS_DATA(address) (reinterpret_cast<std::uintptr_t>(&::s3re::game::g_class_##address[0]))",
        "", "namespace s3re::game {"]
    source = title + ["", '#include "msvc6/class_data.h"', '#include "common/word_size.h"', ""] + wide + [
                      "#elif defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS", "",
                      '#include "game/call.h"', '#include "game/vtables.h"', '#include "msvc6/class_callees.h"']
    source += sorted({f'#include "{header}"' for _, (_, header) in build.converted.items()})
    source += ["", "#include <typeinfo>", "", "namespace s3re::game {", "",
               "using vtables::g_vtable_0x65db8c;  // type_info's", ""]
    named = {address for namespace, _, address in entries if namespace == "type_descriptor"}
    for address, (name, cpp) in sorted(build.typeids.items()):
        if address not in named:  # only used inside the class data
            continue
        header.append(f"extern const std::type_info* const g_class_0x{address:x};  // {name}: typeid({cpp})")
        source.append(f"extern const std::type_info* const g_class_0x{address:x} = &typeid({cpp});  // {name}")
    if named & set(build.typeids):
        source.append("")
    for address, (comment, words, writable) in sorted(build.structures.items()):
        kind = "std::uintptr_t" if writable else "const std::uintptr_t"
        header.append(f"extern {kind} g_class_0x{address:x}[];")
        source.append(f"{'' if writable else 'extern '}{kind} g_class_0x{address:x}[] = {{  // {comment}")
        line = "   "
        for word in words:
            if len(line) + len(word) > 108 and line.strip():
                source.append(line)
                line = "   "
            line += f" {word},"
        source += [line, "};"]
    header += ["}  // namespace s3re::game", "", "#else",
               "#define S3RE_CLASS_DATA(address) (static_cast<std::uintptr_t>(address))", "#endif", ""]
    source += ["}  // namespace s3re::game", "", "#endif", ""]
    return "\n".join(source), "\n".join(header), build


def current(path):
    path = os.path.join(ROOT, path)
    if not os.path.exists(path):
        return None
    with open(path, encoding="utf-8") as f:
        return f.read()


def up_to_date():
    source, header, _ = generate()
    return current(OUT_CPP) == source and current(OUT_H) == header


def main(argv):
    if argv not in (["gen"], ["check"]):
        print(__doc__)
        return 2
    if argv[0] == "check":
        ok = up_to_date()
        print("class_data: " + ("up to date" if ok else "out of date (python tools/class_data.py gen)"))
        return 0 if ok else 1
    source, header, build = generate()
    for path, text in ((OUT_CPP, source), (OUT_H, header)):
        generated_file.write(os.path.join(ROOT, path), text)
    print(f"{OUT_CPP}: {len(build.structures)} structures; functions we don't provide: "
          f"{', '.join(hex(a) for a in build.not_ours) or 'none'}")
    return declare_callees.main(["--out", os.path.join(ROOT, OUT_CALLEES), "--scan", OUT_CPP,
                                 "--title", "The functions in our class data (msvc6/class_data.cpp), named through",
                                 "--title", "S3RE_CALL (standalone stage 3, step 11)."])


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

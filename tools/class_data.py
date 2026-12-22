#!/usr/bin/env python3
"""Our own copies of the class data the original's compiler made
(standalone stage 3, step 11): the RTTI behind our vtables (complete object
locators, class hierarchies, base class arrays and descriptors, type
descriptors), virtual-base tables and C++ throw infos with their catchable
types.

Starts from the RTTI locators of the vtables in game/vtables.h
(S3RE_VTABLE) and from its S3RE_DATA_CONSTANT entries, follows every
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
import call_lint  # noqa: E402
import declare_callees  # noqa: E402
import idiomatic  # noqa: E402
import vtable_tables  # noqa: E402
from trivial import load_image  # noqa: E402

ROOT = call_lint.ROOT
OUT_CPP = "src/s3re/msvc6/class_data.cpp"
OUT_H = "src/s3re/msvc6/class_data.h"
OUT_CALLEES = "src/s3re/msvc6/class_callees.h"
CONSTANT = re.compile(r"^namespace (\w+) \{|^S3RE_DATA_CONSTANT\([^,]+, (\w+), (0x[0-9a-f]{6})\)", re.M)
CODE = (0x401000, 0x655000)
VBTABLE_MOST = 8          # entries; none of the original's has more
SMALL_OFFSET = 0x100000   # no object is that large

# Real C++ virtual classes (RTTI name -> our C++ class and its header): their
# type descriptors are the compiler's (see the docstring).
CPP_CLASSES = {
    "fstream": ("::s3re::msvc6::old_ios::Fstream", "msvc6/host_crt_iostream.h"),
    "ios": ("::s3re::msvc6::old_ios::Ios", "msvc6/host_crt_iostream.h"),
    "iostream": ("::s3re::msvc6::old_ios::Iostream", "msvc6/host_crt_iostream.h"),
    "istream": ("::s3re::msvc6::old_ios::Istream", "msvc6/host_crt_iostream.h"),
    "ofstream": ("::s3re::msvc6::old_ios::Ofstream", "msvc6/host_crt_iostream.h"),
    "ostream": ("::s3re::msvc6::old_ios::Ostream", "msvc6/host_crt_iostream.h"),
    "ostream_withassign": ("::s3re::msvc6::old_ios::OstreamWithassign", "msvc6/host_crt_iostream.h"),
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
    "Win32::CObject": ("::s3re::game::framework::CObject", "game/framework/object.h"),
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
        ("::s3re::watcom::WCPtrSListIter<::s3re::game::framework::CWaitable>", "watcom/value_slist_iter.h"),
    "WCPtrConstSListIter<class Win32::CWin32Waitable>":
        ("::s3re::watcom::WCPtrConstSListIter<::s3re::game::framework::CWaitable>", "watcom/value_slist_iter.h"),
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
        ("::s3re::watcom::WCIsvSListBase<::s3re::game::framework::CWaitable*>", "game/framework/thread_layout.h"),
    "WCValListBase<class Win32::CWin32Waitable *,class WCIsvSListBase<class WCNIsvSLink<class Win32::CWin32Waitable *> >,class WCNIsvSLink<class Win32::CWin32Waitable *> >":
        ("::s3re::watcom::WCValListBase<::s3re::game::framework::CWaitable*>", "game/framework/thread_layout.h"),
    "WCValSList<class Win32::CWin32Waitable *>":
        ("::s3re::watcom::WCValSList<::s3re::game::framework::CWaitable*>", "game/framework/thread_layout.h"),
    "WCPtrListBase<class Win32::CWin32Waitable,class WCValSList<class Win32::CWin32Waitable *> >":
        ("::s3re::watcom::WCPtrListBase<::s3re::game::framework::CWaitable>", "game/framework/thread_layout.h"),
    "WCPtrSList<class Win32::CWin32Waitable>":
        ("::s3re::watcom::WCPtrSList<::s3re::game::framework::CWaitable>", "game/framework/thread_layout.h"),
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
}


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
    """[(namespace, name, address)] of the S3RE_DATA_CONSTANT entries."""
    with open(vtable_tables.VTABLES_H, encoding="utf-8") as f:
        text = f.read()
    out, namespace = [], ""
    for opened, name, address in CONSTANT.findall(text):
        if opened:
            namespace = opened
        else:
            out.append((namespace, name, int(address, 16)))
    declared = len(re.findall(r"^S3RE_DATA_CONSTANT\(", text, re.M))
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
        "#pragma once", "", "#include <cstdint>", "#include <typeinfo>", "",
        "// The address of the class data at `address`: S3.EXE's, or in the direct build ours",
        "// (for the type descriptor of a real C++ virtual class the compiler's: its",
        "// g_class_0x... is a pointer to the type_info, tools/class_data.py).",
        "#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS",
        "#define S3RE_CLASS_DATA(address) (reinterpret_cast<std::uintptr_t>(&::s3re::game::g_class_##address[0]))",
        "", "namespace s3re::game {"]
    source = title + ["", '#include "msvc6/class_data.h"', "",
                      "#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS", "",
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
        with open(os.path.join(ROOT, path), "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    print(f"{OUT_CPP}: {len(build.structures)} structures; functions we don't provide: "
          f"{', '.join(hex(a) for a in build.not_ours) or 'none'}")
    return declare_callees.main(["--out", os.path.join(ROOT, OUT_CALLEES), "--scan", OUT_CPP,
                                 "--title", "The functions in our class data (msvc6/class_data.cpp), named through",
                                 "--title", "S3RE_CALL (standalone stage 3, step 11)."])


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

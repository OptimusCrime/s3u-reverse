"""How the direct build's program constructs and destroys the classes with a
virtual base (docs/virtual_bases_plan.md, section 9).

The in-process tests run in the injected build only. This runs the machine
code of build/x86-direct/bin/Release/s3re.exe itself, in Unicorn: the hooked
constructor with the hidden "most derived" flag set and 0, the destructor of
the own part, the deleting destructor through the compiler's own vtable, on
memory filled with a pattern. Every function entered is logged, so the number
of runs of the virtual base's constructor and destructor is counted, not
inferred; what flag 0 must leave alone (vbptrs, everything outside the own
part and the ios) is compared.

  python tools/direct_objects.py            run the checks, exit 1 if one fails
  python tools/direct_objects.py --group elements   only the UI classes
  python tools/direct_objects.py --group threads    only the thread and application classes
  python tools/direct_objects.py --calls    also print the calls of each step
  python tools/direct_objects.py --asm X    the constructor and destructor of X
"""

from __future__ import annotations

import argparse
import os
import re
import struct
import sys

import pefile
from capstone import CS_ARCH_X86, CS_MODE_32, Cs
from unicorn import UC_ARCH_X86, UC_HOOK_CODE, UC_HOOK_MEM_WRITE, UC_MODE_32, Uc, UcError
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FS, UC_X86_REG_GDTR, UC_X86_REG_SS)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build", "x86-direct", "bin", "Release")
STACK, GDT, TIB, ARENA, STOP = 0x00200000, 0x00310000, 0x00320000, 0x00400000, 0x00500000
IMPORTS = 0x00600000
STACK_BYTES, ARENA_BYTES = 0x100000, 0x40000
COPY = ARENA + 0xB000
OBJECT, BUFFER, TABLES, TEXT, HEAP = ARENA + 0x1000, ARENA + 0x8000, ARENA + 0x9000, ARENA + 0xA000, ARENA + 0xD000
FILL = 0xA5
FAR = 0x40  # how much further away the derived object has the virtual base
IOS_BYTES, IOS_LOCK = 0x50, 0x38
CONSTANT_MARGIN = 0x40  # host/our_data.h, kConstantMargin
SPACE = "@old_ios@msvc6@s3re@@"

# class: (offset of its ios when it stands alone, vbptr offsets, arguments)
STREAMS = {
    "Ostream": (0x8, (0,), "buffer"), "OstreamWithassign": (0x8, (0,), "buffer"), "Ofstream": (0x8, (0,), ""),
    "Ostrstream": (0x8, (0,), "text"), "Istream": (0xC, (0,), "buffer"), "Iostream": (0x14, (0, 0xC), "buffer"),
    "Fstream": (0x14, (0, 0xC), ""),
}
UI_SPACE, GAME_SPACE = "@ui@game@s3re@@", "@game@s3re@@"
NONE = 0xFFFFFFFF
EMPTY_STRING = BUFFER + 0x20
SHARED_DATA = BUFFER + 0x200  # a MenuSharedData: zeros, but one patch server, an empty string
PATCH_SERVERS, PATCH_SERVER = SHARED_DATA + 0x284, BUFFER + 0x40
# A stand-in for the download thread: its Wait and its deleting destructor.
THREAD_WAIT, THREAD_DELETE, THREAD_TABLES = IMPORTS + 0xA00, IMPORTS + 0xA10, BUFFER + 0x600
# Stand-ins for the drawing surface and GDI, which a list box measures its font with.
SURFACE, GDI = IMPORTS + 0x900, IMPORTS + 0x880
CHARACTER_TYPES = TIB + 0x400  # isleadbyte's table: zeros
SCROLL_BAR = (0x118, 0x198, 0x218, 0x298)  # the elements of a CVScrollBar's buttons


def scroll_bar_at(place):
    """The elements of a scroll bar that is a member at `place`."""
    return (place + 0x2F4, *(place + button for button in SCROLL_BAR))


def text_view_at(place):
    """The elements of a text view that is a member at `place`: its own, then its scroll bar's."""
    return (place + 0x434, *scroll_bar_at(place + 0xC0))


def list_view_at(place):
    """The elements of a list view that is a member at `place`: its own, then its scroll bar's and its header's."""
    return (place + 0x59C, *scroll_bar_at(place + 0x198), place + 0x574)


def list_box_at(place):
    """The elements of a list box that is a member at `place`: its own, then its scroll bar's."""
    return (place + 0x444, *scroll_bar_at(place + 0xC0))


def up_down_at(place):
    """The elements of an up-down that is a member at `place`: its own, its text's, its buttons'."""
    return (place + 0x224, place + 0xB8, place + 0x15C, place + 0x1DC)


def dropdown_at(place):
    """The elements of a drop-down list that is a member at `place`: its own, its field's, arrow's and list's."""
    return (place + 0x66C, place + 0x128, place + 0x1A8, *list_box_at(place + 0x1C8))


def lobby_dialog():
    """The elements of CLobbyDialog's members (game/ui/lobby_dialog_layout.h)."""
    def text_buttons(*places):
        return [place + 0x74 for place in places]

    def image_buttons(place, count):
        return [place + 0x80 * k + 0x60 for k in range(count)]
    return (*(0xCC + 0xA0 * k + 0x80 for k in range(7)), 0x52C, 0x550, *text_view_at(0x578), *list_view_at(0x9D0), 0xF8C,
            *text_buttons(0xFB0, 0x1044, 0x10D8, 0x116C, 0x1200), 0x1294, *list_view_at(0x12B8), *list_view_at(0x1878),
            *text_buttons(0x1E34), 0x1EC8, 0x1F0C, 0x1F50, 0x1F94, *list_view_at(0x1FB8), *text_buttons(0x2574),
            *text_view_at(0x2608), 0x2A5C + 0x70, *image_buttons(0x2AEC, 1), *list_view_at(0x2B70),
            *image_buttons(0x312C, 2), 0x322C + 0x68, 0x32B4, 0x32F8, 0x331C, *text_buttons(0x3340, 0x33D4, 0x3468),
            *text_view_at(0x3500), *text_view_at(0x3958), *text_view_at(0x3DB0), *(0x4204 + 0x90 * k + 0x70 for k in range(3)),
            *image_buttons(0x43B4, 6), 0x46B4, *list_view_at(0x46D8), *text_buttons(0x4C94), *image_buttons(0x4D28, 11),
            0x52A8, 0x52D0 + 0x444, *scroll_bar_at(0x52D0 + 0xC0), *text_view_at(0x5738),
            *text_buttons(0x5B8C, 0x5C20, 0x5CB4), 0x5D48)


# UI class over a virtual CScreenElement: (the element's place in a complete
# object, vbptr offsets, how the constructor gets its rectangle (or the
# place it chooses itself), its other arguments, its namespace; the places of its members' elements in the order
# they are built)
ELEMENTS = {
    "CScreenGroup": (0x80, (4,), "pointer", (), UI_SPACE), "CScreen": (0x98, (4,), "", (), UI_SPACE),
    "CControl": (0x3C, (4,), "value", (), UI_SPACE), "CGroupControl": (0xB8, (4, 0x3C), "value", (), UI_SPACE),
    "CButton": (0x50, (4,), "value", (1,), GAME_SPACE),
    "CImageButton": (0x60, (4,), "pointer", (1, 2, 3, 4, 5), UI_SPACE),
    "CAnimatedButton": (0x68, (4,), "pointer", (1, NONE, 2, 3, 4), UI_SPACE),
    "CTextButton": (0x74, (4,), "pointer", (EMPTY_STRING, 1, 2), UI_SPACE),
    "CEditControl": (0x70, (4,), "value", (0, 0, 0, 0), UI_SPACE),  # (an empty std::string by value)
    "CVScrollBar": (0x2F4, (4, 0x3C), "pointer", (0,), GAME_SPACE, SCROLL_BAR),
    "CUpDown": (0x224, (4, 0x3C), "pointer", (0, 10), GAME_SPACE, (0xB8, 0x15C, 0x1DC)),
    "CProgressBar": (0x10C, (4, 0x3C), "pointer", (), UI_SPACE, (0xB4,)),
    "CTextView": (0x434, (4, 0x3C), "pointer", (0,), UI_SPACE, scroll_bar_at(0xC0)),
    "CListBox": (0x444, (4, 0x3C), "value", (0,), UI_SPACE, scroll_bar_at(0xC0)),
    "CDropdown": (0x66C, (4, 0x3C), "pointer", (), GAME_SPACE, (0x128, 0x1A8, 0x1C8 + 0x444, *scroll_bar_at(0x1C8 + 0xC0))),
    "CListView": (0x59C, (4, 0x3C), "pointer", (0, 20), UI_SPACE, (*scroll_bar_at(0x198), 0x574)),
    "CDialog": (0xC4, (4, 0x3C), "value", (0,), UI_SPACE),
    # The menus' dialogs (a message box: its label, on the heap; not counted).
    "CCampaignEndDialog": (0x158, (4, 0x3C), (0, 0, 800, 600), (0, 0, 0), GAME_SPACE, (0xC0, 0x134)),
    "CCreditsDialog": (0x1A8, (4, 0x3C), (0, 0, 800, 600), (0,), GAME_SPACE, (0x184,)),
    "CMessageBox": (0xF4, (4, 0x3C), (200, 160, 600, 360), (0, EMPTY_STRING, EMPTY_STRING, 0), GAME_SPACE),
    "CBriefingDialog": (0xAA4, (4, 0x3C), (0, 0, 800, 600), (0, 0, EMPTY_STRING, EMPTY_STRING), GAME_SPACE,
                        (*text_view_at(0xC8), *text_view_at(0x520), 0x9E8, 0xA7C)),
    "CMainMenu": (0x96C, (4, 0x3C), (0, 0, 800, 600), (0, 0), GAME_SPACE,
                  (*(0xC8 + 0x94 * k + 0x74 for k in range(13)), 0x84C)),
    "CNationSelectDialog": (0xBE0, (4, 0x3C), (0, 0, 800, 600), (0, 0, 0), GAME_SPACE,
                            (*(0xC4 + 0x70 * k + 0x50 for k in range(3)), *(0x214 + 0x94 * k + 0x74 for k in range(3)),
                             *(0x3D0 + 0x80 * k + 0x60 for k in range(5)), *(0x650 + 0x44 * k for k in range(6)),
                             *(0x7E8 + 0x70 * k + 0x50 for k in range(3)), 0x938, 0x97C, 0x9C0 + 0x50, 0xA30 + 0x50,
                             0xAA0, 0xAE4, 0xB28, 0xB6C + 0x50)),
    "CCampaignDialog": (0xAEC, (4, 0x3C), (0, 0, 800, 600), (0, 0, 30), GAME_SPACE,
                        (*text_view_at(0xD0), *text_view_at(0x528), 0x97C, 0x9A4 + 0x74, 0xA38 + 0x74)),
    "CLogonDialog": (0x594, (4, 0x3C), (0, 0, 800, 600), (0, 0, 0, 0, 1, EMPTY_STRING, EMPTY_STRING, 0), GAME_SPACE,
                     (0xF0, 0x134, 0x178, 0x1BC + 0x70, 0x24C + 0x70, *(0x2DC + 0x94 * k + 0x74 for k in range(4)))),
    "CLogonStatusDialog": (0x224, (4, 0x3C), (200, 160, 600, 360), (0, 0, SHARED_DATA, EMPTY_STRING, EMPTY_STRING, 0, 0),
                           GAME_SPACE, (0x114, 0x158 + 0x74)),
    "CDownloadDialog": (0x10C, (4, 0x3C), (200, 160, 600, 360), (0, 0, SHARED_DATA), GAME_SPACE),
    "CCreatePlayerDialog": (0x48C, (4, 0x3C), (200, 160, 600, 360), (0, 0), GAME_SPACE,
                            (*(0xC8 + 0x90 * k + 0x70 for k in range(3)), 0x278, 0x2BC, 0x300, 0x344 + 0x74, 0x3D8 + 0x74)),
    "CCreateGroupDialog": (0x534, (4, 0x3C), (200, 160, 600, 360), (0, 0), GAME_SPACE,
                           (*(0xC8 + 0x90 * k + 0x70 for k in range(3)), 0x278, 0x2BC, 0x300,
                            *(0x344 + 0x94 * k + 0x74 for k in range(3)))),
    "CGameStatsDialog": (0x73C, (4, 0x3C), (0, 0, 800, 600), (0,), GAME_SPACE,
                         (0xC4, *list_view_at(0x108), 0x6C4 + 0x50)),
    "CGameLaunchDialog": (0xCFC, (4, 0x3C), (0, 0, 800, 600), (0, 0, SHARED_DATA, 0), GAME_SPACE,
                          (*list_view_at(0xD0), *(0x68C + 0x80 * k + 0x60 for k in range(5)),
                           *(0x90C + 0x94 * k + 0x74 for k in range(3)), 0xAC8, 0xB0C, 0xB50, 0xB94)),
    "CGameSetupDialog": (0x32E4, (4, 0x3C), (0, 0, 800, 600), (0, 0, SHARED_DATA, 1), GAME_SPACE,
                         (0xCC, 0x110, 0x154 + 0x70, 0x1E4, 0x228 + 0x60, 0x2A8, 0x2EC, 0x330, 0x374, 0x3B8,
                          *dropdown_at(0x400), 0xA8C, *dropdown_at(0xAD0), *(0x115C + 0x94 * k + 0x74 for k in range(5)),
                          0x1440, 0x1484, *dropdown_at(0x14C8), *dropdown_at(0x1B58), 0x21E4, 0x2228, *up_down_at(0x2270),
                          0x24B4, *up_down_at(0x24F8), 0x273C, *up_down_at(0x2780), 0x29C4, *list_view_at(0x2A08),
                          0x2FC4 + 0x74, 0x3058 + 0x74)),
    "CMapSelectDialog": (0x269C, (4, 0x3C), (100, 100, 700, 500), (0, 0, 0), GAME_SPACE,
                         (*(0xC8 + 0x94 * k + 0x74 for k in range(7)), *list_box_at(0x4D8), 0x93C + 0x80,
                          0x9DC, *dropdown_at(0xA20), 0x10AC, *dropdown_at(0x10F0), 0x177C, *dropdown_at(0x17C0),
                          0x1E4C, 0x1E90 + 0x70, 0x1F20 + 0x80, *(0x1FC0 + 0x44 * k for k in range(5)),
                          *list_box_at(0x2118))),
    "CConnectionDialog": (0x224, (4, 0x3C), (0, 0, 800, 600), (0, 0, SHARED_DATA), GAME_SPACE, (0xCC, 0xF0)),
    "CLoadGameDialog": (0x914, (4, 0x3C), (0, 0, 800, 600), (0, 0), GAME_SPACE,
                        (*list_view_at(0x120), 0x6DC + 0x74, 0x770, 0x7B4 + 0x74, 0x848 + 0x74)),
    "CLobbyDialog": (0x60BC, (4, 0x3C), (0, 0, 800, 600), (0, 0, SHARED_DATA), GAME_SPACE, lobby_dialog()),
}


def fake_thread(p, thread):
    """A CFTPThread's constructor: the vbptr, the CThread part at +0x20 with its two vtables."""
    p.uc.mem_write(THREAD_TABLES, struct.pack("<4I", 0, 0x20, THREAD_WAIT, THREAD_DELETE))
    p.uc.mem_write(thread, struct.pack("<I", THREAD_TABLES))
    p.uc.mem_write(thread + 0x20, struct.pack("<2I", THREAD_TABLES + 8, THREAD_TABLES + 12))
    return thread


# What the dialogs call outside the UI classes: (bytes popped, EAX, None for
# the first argument, which gets an empty value, or a function of ECX).
DIALOG_CALLEES = {
    "CGraphicsData_GuiImagePointer": (8, None), "CGraphicsData_TextAddress": (8, EMPTY_STRING),
    "Dialog_GraphicsData": (0, 0), "Dialog_Surface": (0, SURFACE), "GameConfig_GfxGroup61": (0, 0),
    "Credits_CreditsView_Init": (4, 0), "Credits_CreditsView_ClearSurface": (0, 0),
    "GameConfig_Dword28": (0, 0), "GameConfig_HasMissionCD": (0, 0), "GameConfig_HasAmazons": (0, 0),
    "GameConfig_Byte15A": (0, 0), "GetMemberByte189": (0, 0), "GameConfig_SetCampaignId": (8, 0),
    "GameConfig_String14": (0, EMPTY_STRING), "GameConfig_Byte24": (0, 0), "Lobby_AskSerial": (4, None),
    "Lobby_ForgetLogin": (4, 0), "CMenuSharedData_GetLock": (0, 0), "CMenuSharedData_ConnectToLobby": (0, 0),
    "Win32_CLock_Construct": (4, lambda p, this: this), "Win32_CLock_Destroy": (0, 0), "Hooked_DebugLog": (0, 0),
    "CFTPThread_ConstructFiles": (20, fake_thread), "Win32_CMessagedThread_Start": (4, 0),
    "CLoadGameDialog_FillSaveGameList": (0, 0), "CLoadGameDialog_FillCampaignList": (0, 0), "CMapSelectDialog_FillMapList": (0, 0),  # (they read the disk)
    "Win32_CEvent_Pulse": (0, 0), "CMapSelectDialog_UpdateMapTypeTabs": (0, 0),
    "CGameSetupDialog_ApplyTeamSetup": (0, 0), "CGameSetupDialog_UpdateControls": (0, 0),
    "Crt_sprintf": (0, None), "Win32_CCDAudio_Play": (8, 0), "Win32_CCDAudio_Stop": (0, 0),
    "DirectX_COffscreenSurface_Create": (8, 0), "DirectX_CSimpleSurface_SetDirectDraw": (4, 0),
    "DirectX_CSimpleSurface_DDBlt": (20, 0), "Lobby_MemoryBlock_Size": (0, 0),
    "DirectX_CGameDrawer_AddSurface": (4, 0), "DirectX_CGameDrawer_RemoveSurface": (4, 0),
    "GameConfig_LobbyValue68": (0, 0), "GameConfig_GetLobbyPair148": (8, 0), "CLobbyManager_SetOptionMask": (4, 0),
    "Crt_rand": (0, 0x1234), "CLobbyDialog_LoadBanner": (0, 0), "CGraphicsData_SequenceFrameCount": (4, 0),
}
# surface class over a virtual CSurface: (the CSurface's place in a complete
# object, vbptr offsets, where its flip part starts or None)
SURFACES = {
    "CPrimarySurface": (0x4, (0,), None), "CFlipSurface": (0x10, (0,), 0), "CPrimaryFlipSurface": (0x14, (0, 4), 4),
}
SURFACE_BYTES = 0x4C
# thread class over a virtual CThread (and CMessageQueue): (its symbol scope,
# the hooked constructor and destructor, the CThread's and the
# CMessageQueue's place in a complete object (None: no queue), vbptr offsets,
# arguments, whether a vtordisp stands before the CThread / the queue, whether
# it is the application, i.e. sets g_app)
GAME_SPACE = "@game@s3re@@"
THREADS = {
    "CMessagedThread": ("@framework" + GAME_SPACE, "Win32_CMessagedThread_Construct", "Win32_CMessagedThread_Destructor",
                        0xC, 0x34, (0,), 2, (True, False), False),
    "CApplication": ("@framework" + GAME_SPACE, "Win32_CApplication_Construct", "Win32_CApplication_Destroy",
                     0x10, None, (4,), 1, (True, False), True),
    "CWindowedApp": ("@framework" + GAME_SPACE, "Win32_CWindowedApp_Construct", "Win32_CWindowedApp_Destructor",
                     0x20, 0x4C, (4, 0xC), 3, (True, True), True),
    "CDirectXApplication": ("@framework" + GAME_SPACE, "DirectX_CApplication_Construct", "Win32_CWindowedApp_Destructor",
                            0x24, 0x50, (4, 0xC), 3, (True, True), True),
    "CGameApp": ("@framework" + GAME_SPACE, "DirectX_CGameApp_Construct", "DirectX_CGameApp_Destructor",
                 0x40, 0x6C, (4, 0xC), 3, (True, True), True),
    "CGameAppDraw": ("@framework" + GAME_SPACE, "DirectX_CGameAppDraw_Construct", "DirectX_CGameAppDraw_Destructor",
                     0x48, 0x74, (4, 0xC), 3, (True, True), True),
    "ConsoleThreadFields": (GAME_SPACE, "CConsoleThread_Construct", "CConsoleThread_DestroyMembers",
                            0xD8, 0x104, (4, 0xC), 3, (True, True), True),
    "HelperThread": ("@lobby" + GAME_SPACE, "LobbyClient_CHelperThread_Construct", "LobbyClient_CHelperThread_Destroy",
                     0x18, 0x44, (0,), 3, (True, True), False),
    "CFTPThread": ("@menus" + GAME_SPACE, "CFTPThread_ConstructFile", "CFTPThread_Destroy",
                   0xA8, 0xD0, (0,), "url", (True, False), False),
}
THREAD_BYTES, QUEUE_BYTES = 0x28, 8
SLOT_IS_MESSAGED, SLOT_THREAD_MESSAGE = 4 * 3, 4 * 2
CURRENT_THREAD = IMPORTS + 0x810  # GetCurrentThread
CURRENT_THREAD_ID = IMPORTS + 0x818  # GetCurrentThreadId
FRAMEWORK = "@framework@game@s3re@@"
CLOCK = IMPORTS + 0x800  # timeGetTime
ELEMENT_BYTES, ELEMENT_BACKGROUND = 0x20, 0x1111
SLOT_ACCEPTS_FOCUS, SLOT_GET_SCREEN = 4 * 5, 4 * 30
# exception class: (its hooked constructor, bytes, arguments, the throw info of a pointer to it)
EXCEPTIONS = {
    "CException": ("Win32_CException_Construct", 0x18, ("string",), 0x68E728),
    "CRunTimeError": ("Win32_CRunTimeError_Construct", 0x18, ("string",), None),
    "CProgrammingError": ("Win32_CProgrammingError_Construct", 0x18, ("string",), None),
    "CAssertmentFailed": ("Win32_CAssertmentFailed_Construct", 0x24, ("text", "text", "code"), 0x68EDF0),
    "COutOfMemory": ("Win32_COutOfMemory_Construct", 0x18, ("string",), 0x682F58),
    "CTimeout": ("Win32_CTimeout_Construct", 0x18, ("string",), 0x674F38),
    "CFileNotFound": ("Win32_CFileNotFound_Construct", 0x28, ("text",), 0x67B828),
    "CHResult": ("Win32_CHResult_Construct", 0x2C, ("string", "code", "location"), 0x68EA98),
    "CMMException": ("Win32_CMMException_Construct", 0x1C, ("string", "code"), 0x682F68),
    "CMCIException": ("Win32_CMCIException_Construct", 0x1C, ("string", "code"), 0x68EC98),
    "CStructuredException": ("Win32_CStructuredException_Construct", 0x338, ("code", "pointers"), None),
    "CAppNotActiveException": ("DirectX_CAppNotActiveException_Construct", 0x18, ("string",), 0x67AEE8),
    "CDirectInputException": ("DirectX_CDirectInputException_Construct", 0x20, ("code", "text"), 0x681AC0),
    "CDirectPlayException": ("DirectX_CDirectPlayException_Construct", 0x20, ("code", "text"), 0x681E60),
    "CDirectDrawException": ("DirectX_CDirectDrawException_Construct", 0x20, ("code", "text"), 0x66A698),
    "CDirectSoundException": ("DirectX_CDirectSoundException_Construct", 0x20, ("code", "text"), 0x682DC8),
    "CDataError": ("Lobby_CDataError_Construct", 0x18, ("string",), 0x68BFD0),
    "CSyncError": ("Lobby_CSyncError_Construct", 0x18, ("string",), 0x68C170),
    "CReparseError": ("Lobby_CReparseError_Construct", 0x18, ("string",), 0x68D148),
    "CSocketError": ("Lobby_CSocketError_Construct", 0x1C, ("string", "code"), 0x689B98),
    "CLobbyClientError": ("LobbyClient_CLobbyClientError_Construct", 0x1C, ("string", "code"), 0x683540),
    "CEventQueueOverflow": ("CEventQueueOverflow_Construct", 0x18, ("string",), 0x66ED88),
}
SYMBOL = re.compile(r"^ [0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8}) ", re.M)


def descriptor(base, access):
    entry = 0xFFFF | (base & 0xFFFF) << 16 | (base >> 16 & 0xFF) << 32 | access << 40 | 0xCF << 48 | (base >> 24) << 56
    return struct.pack("<Q", entry)


class Program:
    def __init__(self):
        pe = pefile.PE(os.path.join(BUILD, "s3re.exe"), fast_load=True)
        self.base = pe.OPTIONAL_HEADER.ImageBase
        self.image = bytearray(pe.get_memory_mapped_image())
        # Windows functions called directly (inlined _mtlockinit): the import slots
        # lead to stand-ins, stdcall with one argument.
        functions = ((b"InitializeCriticalSection", "init"), (b"DeleteCriticalSection", "term"),
                     (b"EnterCriticalSection", "lock"), (b"LeaveCriticalSection", "unlock"))
        self.imports = {IMPORTS + 0x10 * i: self.lock(what) for i, (_, what) in enumerate(functions)}
        wanted = {name: IMPORTS + 0x10 * i for i, (name, _) in enumerate(functions)}
        pe.parse_data_directories([pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        for library in pe.DIRECTORY_ENTRY_IMPORT:
            for slot in library.imports:
                if slot.name in wanted:
                    struct.pack_into("<I", self.image, slot.address - self.base, wanted.pop(slot.name))
        if wanted:
            sys.exit(f"not imported: {wanted}")
        with open(os.path.join(BUILD, "s3re.map"), encoding="utf-8", errors="replace") as f:
            found = [(name, int(address, 16)) for name, address in SYMBOL.findall(f.read())]
        self.address = dict(found)
        self.names = {}
        for name, address in found:
            self.names.setdefault(address, name)
        self.uc = Uc(UC_ARCH_X86, UC_MODE_32)
        self.uc.mem_map(self.base, (len(self.image) + 0xFFFF) & ~0xFFFF)
        for start, size in ((STACK, STACK_BYTES), (GDT, 0x1000), (TIB, 0x1000), (ARENA, ARENA_BYTES), (STOP, 0x1000), (IMPORTS, 0x1000)):
            self.uc.mem_map(start, size)
        self.uc.mem_write(GDT + 16, descriptor(0, 0xF3) + descriptor(TIB, 0xF3) + descriptor(0, 0x93))
        self.uc.reg_write(UC_X86_REG_GDTR, (0, GDT, 0xFF, 0))
        self.uc.reg_write(UC_X86_REG_FS, 3 << 3 | 3)
        self.uc.reg_write(UC_X86_REG_SS, 4 << 3)  # flat, 32 bits (ESP is cut to 16 otherwise)
        self.stand_ins = {self.one("?Crt_OperatorNew@"): self.new, self.one("?Crt_OperatorDelete@"): self.delete,
                          self.one("?Win32_RecordExceptionInfo@"): self.lock("report"),
                          self.one("?Host_MtLockInit@"): self.lock("init"), self.one("?Host_MtLockTerm@"): self.lock("term")}
        # The exceptions' descriptions (sprintf, FormatMessage, ...): an empty string.
        self.described = {a for n, a in self.address.items()
                          if re.match(r"\?(\w+Exception_GetDescription|\w+_Describe)@game@s3re@@", n)
                          or n.startswith("?DescribeStructured@") or re.match(r"\?Describe@C\w+@(framework|lobby|game)@", n)}
        self.uc.hook_add(UC_HOOK_CODE, self.on_code)
        self.reset()
        # The functions' addresses (addr::k...) and the catch blocks' descriptors
        # (type_descriptor::k...) are filled in by the program's own initializers
        # before anything else runs.
        initializers = [a for n, a in self.address.items() if re.match(r"\?\?__Ek\w+@(addr@old_ios|type_descriptor@game)@", n)]
        for address in initializers:
            self.call(address, 0)
        # The game's own string npos comes from its data file at startup.
        self.uc.mem_write(self.one("?g_stringNpos_storage@") + CONSTANT_MARGIN, b"\xff\xff\xff\xff")
        self.image = bytes(self.uc.mem_read(self.base, len(self.image)))

    def one(self, start):
        found = {a for n, a in self.address.items() if n.startswith(start)}
        if len(found) != 1:
            sys.exit(f"{start}: {len(found)} symbols in the map")
        return found.pop()

    def reset(self):
        self.uc.mem_write(self.base, bytes(self.image))
        self.uc.mem_write(ARENA, bytes([FILL]) * ARENA_BYTES)
        self.uc.mem_write(TIB, b"\xff\xff\xff\xff" + bytes(0xFFC))
        self.heap, self.events, self.entered = HEAP, [], []

    # The stand-ins return to the caller with a value (all cdecl).
    def new(self, argument):
        block, self.heap = self.heap, self.heap + (argument + 15 & ~15)
        self.events.append(("new", argument))
        return block

    def delete(self, argument):
        self.events.append(("delete", argument))
        return 0

    def lock(self, what):
        def run(argument):
            self.events.append((what, argument))
            return 0
        return run

    def on_code(self, uc, address, _size, _data):
        name = self.names.get(address)
        if name is not None:
            self.entered.append(name)
        if address in self.imports:
            esp = uc.reg_read(UC_X86_REG_ESP)
            back, argument = struct.unpack("<II", uc.mem_read(esp, 8))
            self.imports[address](argument)
            uc.reg_write(UC_X86_REG_ESP, esp + 8)
            uc.reg_write(UC_X86_REG_EIP, back)
        elif address in self.described:
            esp = uc.reg_read(UC_X86_REG_ESP)
            back, result, second = struct.unpack("<3I", uc.mem_read(esp, 12))
            popped = 8
            if name.startswith("?DescribeStructured@"):  # cdecl: (exception, result, -1)
                result, popped = second, 4
            uc.mem_write(result, bytes(16))
            self.events.append(("describe", self.names[address]))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ESP, esp + popped)
            uc.reg_write(UC_X86_REG_EIP, back)
        elif address in self.stand_ins:
            esp = uc.reg_read(UC_X86_REG_ESP)
            back, argument = struct.unpack("<II", uc.mem_read(esp, 8))
            uc.reg_write(UC_X86_REG_EAX, self.stand_ins[address](argument))
            uc.reg_write(UC_X86_REG_ESP, esp + 4)
            uc.reg_write(UC_X86_REG_EIP, back)

    def call(self, address, this, *arguments):
        """A thiscall / fastcall with an unused EDX; the callee pops."""
        self.events, self.entered = [], []
        esp = STACK + STACK_BYTES - 0x1000 - 4 * len(arguments)
        self.uc.mem_write(esp, struct.pack(f"<{len(arguments) + 1}I", STOP, *arguments))
        self.uc.reg_write(UC_X86_REG_ESP, esp)
        self.uc.reg_write(UC_X86_REG_ECX, this)
        self.uc.reg_write(UC_X86_REG_EDX, 0)
        try:
            self.uc.emu_start(address, STOP, count=2000000)
            stopped = "after 2000000 instructions"
        except UcError as error:
            stopped = str(error)
        eip = self.uc.reg_read(UC_X86_REG_EIP)
        if eip != STOP:
            top = self.uc.mem_read(self.uc.reg_read(UC_X86_REG_ESP), 4)
            sys.exit(f"stopped at {eip:#x}, stack top {top[::-1].hex()}: {stopped}; entered: " + " ".join(self.entered[-6:]))
        if self.uc.reg_read(UC_X86_REG_ESP) != esp + 4 + 4 * len(arguments):
            sys.exit("the stack pointer is wrong after the call")
        return self.uc.reg_read(UC_X86_REG_EAX)

    def catch_type(self, constant):
        """The value of type_descriptor::<constant> (None: no such constant)."""
        name = f"?{constant}@type_descriptor@game@s3re@@"
        found = {self.dword(a) for n, a in self.address.items() if n.startswith(name) and "initializer" not in n}
        if len(found) > 1 or 0 in found:
            sys.exit(f"{constant}: {found}")
        return found.pop() if found else None

    def match(self, record, descriptor):
        """msvc6::MatchPointerCatch: the caught pointer, or None."""
        function = self.one("?MatchPointerCatch@")
        esp = STACK + STACK_BYTES - 0x1000
        # A CatchMatch {matched, object, thrown, info} comes back in memory.
        result = esp + 0x100
        self.uc.mem_write(result, bytes([FILL]) * 16)
        self.uc.mem_write(esp, struct.pack("<5I", STOP, result, record, descriptor, TABLES + 0x90))
        self.uc.mem_write(TABLES + 0x90, b"no such name\0")
        self.uc.reg_write(UC_X86_REG_ESP, esp)
        self.uc.emu_start(function, STOP, count=20000)
        if self.uc.reg_read(UC_X86_REG_EAX) != result or self.dword(self.uc.reg_read(UC_X86_REG_ESP)) != result:
            sys.exit("MatchPointerCatch does not return its CatchMatch in memory")
        matched, thrown = self.uc.mem_read(result, 1)[0], self.dword(result + 4)
        return thrown if matched else None

    def dword(self, address):
        return struct.unpack("<I", self.uc.mem_read(address, 4))[0]

    def count(self, start):
        return sum(1 for n in self.entered if n.startswith(start))


class Checks:
    def __init__(self, program, show):
        self.p, self.show, self.failed = program, show, 0

    def expect(self, what, ok):
        if not ok:
            self.failed += 1
            print(f"    FAILED: {what}")

    def step(self, name):
        p = self.p
        print(f"  {name}: ~Ios {p.count('??1Ios' + SPACE)}, Ios {p.count('??0Ios' + SPACE)}, "
              + ", ".join(f"{w} {sum(1 for e in p.events if e[0] == w)}" for w in ("init", "term", "new", "delete")))
        if self.show:
            print("      " + " ".join(n.split("@")[0] + "@" + n.split("@")[1] for n in p.entered))


def arguments(kind):
    return {"buffer": (BUFFER,), "text": (TEXT, 0x40, 2), "": ()}[kind]


def check(p, c, name, alone, vbptrs, kind):
    print(name)
    ctor, dtor = p.one(f"?Host_{name}_Ctor@"), p.one(f"?Host_{name}_Dtor@")
    p.reset()
    # Whole: flag 1.
    ios = OBJECT + alone
    result = p.call(ctor, OBJECT, *arguments(kind), 1)
    c.step("constructor, flag 1")
    c.expect("returns this", result == OBJECT)
    c.expect("one Ios constructed", p.count("??0Ios" + SPACE) == 1)
    c.expect("its lock made once, at the class's own place",
             [e for e in p.events if e == ("init", ios + IOS_LOCK)] == [("init", ios + IOS_LOCK)])
    for v in vbptrs:
        table = p.dword(OBJECT + v)
        c.expect(f"the vbptr at {v:#x} is a compiler's table ({p.names.get(table)})", p.names.get(table, "").startswith("??_8" + name))
        c.expect("whose entry 1 leads to the ios", OBJECT + v + p.dword(table + 4) == ios)
    vtable = p.dword(ios)
    c.expect(f"the ios has the class's own vtable ({p.names.get(vtable)})", p.names.get(vtable, "").startswith("??_7" + name + SPACE))
    after = bytes(p.uc.mem_read(OBJECT - 0x100, 0x100)), bytes(p.uc.mem_read(ios + IOS_BYTES, 0x100))
    c.expect("nothing written around the object", all(b == FILL for part in after for b in part))
    # Its destruction through the vtable: slot 0, `this` = the ios.
    owned = kind != "buffer"
    p.call(p.dword(vtable), ios, 1)
    c.step("deleting destructor, slot 0")
    c.expect("one Ios destroyed", p.count("??1Ios" + SPACE) == 1)
    c.expect("its lock ended once", p.events.count(("term", ios + IOS_LOCK)) == 1)
    c.expect("the object freed once, last", p.events[-1] == ("delete", OBJECT) and p.events.count(("delete", OBJECT)) == 1)
    c.expect("its own buffer freed once", sum(1 for e in p.events if e[0] == "delete") == (2 if owned else 1))
    # A part of a larger object: flag 0, the ios FAR further away.
    p.reset()
    far = ios + FAR
    p.call(p.one("?Host_Ios_Ctor@"), far)
    p.uc.mem_write(TABLES, b"".join(struct.pack("<4I", 0, far - OBJECT - v, 0, 0) for v in vbptrs))
    for i, v in enumerate(vbptrs):
        p.uc.mem_write(OBJECT + v, struct.pack("<I", TABLES + 16 * i))
    p.call(ctor, OBJECT, *arguments(kind), 0)
    c.step("constructor, flag 0")
    c.expect("no Ios constructed", p.count("??0Ios" + SPACE) == 0 and not p.count("??1Ios" + SPACE))
    c.expect("no lock of the ios touched", ("init", far + IOS_LOCK) not in p.events)
    c.expect("the vbptrs are still the larger object's",
             all(p.dword(OBJECT + v) == TABLES + 16 * i for i, v in enumerate(vbptrs)))
    c.expect("the vtable stored in the far ios", p.names.get(p.dword(far), "").startswith("??_7" + name + SPACE))
    c.expect("nothing written where the ios would lie alone",
             all(b == FILL for b in p.uc.mem_read(ios, FAR)))
    p.uc.mem_write(far, struct.pack("<I", 0))
    before = bytes(p.uc.mem_read(OBJECT, 0x100))
    p.call(dtor, ios)
    c.step("destructor of the part")
    c.expect("no Ios destroyed", p.count("??1Ios" + SPACE) == 0 and not p.events)
    changed = [i for i, (x, y) in enumerate(zip(before, p.uc.mem_read(OBJECT, 0x100))) if x != y]
    c.expect("only the vtable word of the far ios written (or nothing)", all(0 <= OBJECT + i - far < 4 for i in changed))


def text(p, address, value):
    """An MSVC 6 string at `address` without a buffer, or with one."""
    if not value:
        p.uc.mem_write(address, bytes(16))
        return
    p.uc.mem_write(address + 0x40, b"\0" + value + b"\0")  # the count byte is before the text
    p.uc.mem_write(address, struct.pack("<4I", 0, address + 0x41, len(value), 0x1F))


def check_exception(p, c, name, constructor, size, kinds, thrown):
    print(name)
    ctor = p.one(f"?{constructor}@game@s3re@@")
    arguments = [{"string": BUFFER, "location": BUFFER + 0x80, "text": TEXT, "code": 7, "pointers": TABLES + 0x100}[k] for k in kinds]

    def prepare():
        p.reset()
        text(p, BUFFER, b"message")
        text(p, BUFFER + 0x80, b"")
        p.uc.mem_write(TEXT, b"a text\0")
        p.uc.mem_write(TABLES + 0x100, struct.pack("<2I", TABLES + 0x200, TABLES + 0x300))  # EXCEPTION_POINTERS

    def around():
        return bytes(p.uc.mem_read(OBJECT - 0x100, 0x100)) + bytes(p.uc.mem_read(OBJECT + size, 0x100))

    prepare()
    result = p.call(ctor, OBJECT, *arguments, 1)
    c.expect("returns this", result == OBJECT)
    table, vtable = p.dword(OBJECT + 4), p.dword(OBJECT)
    c.expect(f"the vbptr is the class's own table ({p.names.get(table)})", p.names.get(table, "").startswith(f"??_8{name}@"))
    c.expect("whose entry 1 leads to the object's end", 4 + p.dword(table + 4) == size)
    c.expect(f"the vtable is the class's own ({p.names.get(vtable)})", p.names.get(vtable, "").startswith(f"??_7{name}@"))
    c.expect("nothing written around the object", all(b == FILL for b in around()))
    if kinds and kinds[0] == "string":
        c.expect("the message copied or shared", bytes(p.uc.mem_read(p.dword(OBJECT + 0xC), 8)) == b"message\0")
    # Caught by each type of its throw info: the program's own tables and matcher.
    caught = 0
    if thrown is not None:
        info = p.one(f"?g_class_{thrown:#x}@")
        p.uc.mem_write(TABLES, struct.pack("<I", OBJECT))
        p.uc.mem_write(TABLES + 0x10, struct.pack("<9I", 0xE06D7363, 1, 0, 0, 3, 0x19930520, TABLES, info, 0))
        catchable = p.dword(info + 0xC)
        trace = p.one("?g_class_0x695df8@")  # CTrace*: the virtual base, at the object's end
        for i in range(p.dword(catchable)):
            descriptor = p.dword(p.dword(catchable + 4 + 4 * i) + 4)
            place = p.match(TABLES + 0x10, descriptor)
            symbol = p.names.get(descriptor, "")
            offset = None if place is None else place - OBJECT
            c.expect(f"caught as {symbol}: at {offset}", offset == (size if descriptor == trace else 0))
            caught += 1
        c.expect("caught as Win32::CException* by the catch blocks' own descriptor", p.match(TABLES + 0x10, p.catch_type("kCWin32ExceptionPointer")) == OBJECT)
        own = p.catch_type(f"k{name}Pointer")
        c.expect("caught by the catch blocks' descriptor of the class itself", own is None or p.match(TABLES + 0x10, own) == OBJECT)
        c.expect("not caught as CStructuredException", p.match(TABLES + 0x10, p.catch_type("kCStructuredException")) is None)
    # A copy (what a throw by value and a catch by value make).
    copier = f"?{constructor.replace('_Construct', '_CopyConstruct')}@game@s3re@@"
    copied = any(n.startswith(copier) for n in p.address)
    if copied:
        p.call(p.one(copier), COPY, OBJECT, 1)
        c.expect("the copy has the class's own tables", (p.dword(COPY), p.dword(COPY + 4)) == (vtable, table))
        texts = [bytes(p.uc.mem_read(p.dword(o + 0xC), 8)) if p.dword(o + 0xC) else b"" for o in (OBJECT, COPY)]
        c.expect("and the same message and members", texts[0] == texts[1]
                 and p.uc.mem_read(COPY + 0x18, size - 0x18) == p.uc.mem_read(OBJECT + 0x18, size - 0x18))
        c.expect("nothing written around the copy", all(b == FILL for b in p.uc.mem_read(COPY + size, 0x40)))
        p.call(p.dword(vtable), COPY, 0)
        c.expect("the copy destroyed, not freed", ("delete", COPY) not in p.events)
    # Deleted through its vtable, as a catch block does.
    p.call(p.dword(vtable), OBJECT, 1)
    frees = [e for e in p.events if e[0] == "delete"]
    c.expect("the object freed once, last", frees[-1:] == [("delete", OBJECT)] and frees.count(("delete", OBJECT)) == 1)
    c.expect("nothing freed twice", len(frees) == len(set(frees)))
    # A part: flag 0 leaves the derived object's vbptr alone.
    prepare()
    p.uc.mem_write(TABLES, struct.pack("<2I", 0xFFFFFFFC, size + FAR - 4))
    p.uc.mem_write(OBJECT + 4, struct.pack("<I", TABLES))
    p.call(ctor, OBJECT, *arguments, 0)
    c.expect("flag 0: the vbptr is still the larger object's", p.dword(OBJECT + 4) == TABLES)
    c.expect("flag 0: the vtable is the class's own", p.dword(OBJECT) == vtable)
    c.expect("flag 0: nothing written around the part", all(b == FILL for b in around()))
    print(f"  built, {f'caught as {caught} types, ' if thrown else ''}{'copied, ' if copied else ''}deleted, built as a part")


def check_surface(p, c, name, alone, vbptrs, flip):
    print(name)
    ctor = p.one(f"?DirectX_{name}_Construct@game@s3re@@")
    given = () if flip is None else (2,)
    surface, far = OBJECT + alone, OBJECT + alone + FAR

    def runs():
        return p.count("??0CSurface" + FRAMEWORK), p.count("??1CSurface" + FRAMEWORK)

    def flip_fields():
        return flip is None or struct.unpack("<3I", p.uc.mem_read(OBJECT + flip + 4, 12)) == (2, 0, 0)

    # Whole: flag 1.
    p.reset()
    result = p.call(ctor, OBJECT, *given, 1)
    c.expect("returns this", result == OBJECT)
    c.expect(f"one CSurface constructed {runs()}", runs() == (1, 0))
    for v in vbptrs:
        table = p.dword(OBJECT + v)
        c.expect(f"the vbptr at {v:#x} is a compiler's table ({p.names.get(table)})", p.names.get(table, "").startswith(f"??_8{name}@"))
        c.expect("whose entry 1 leads to the CSurface", OBJECT + v + p.dword(table + 4) == surface)
    vtable = p.dword(surface)
    c.expect(f"the CSurface has the class's own vtable ({p.names.get(vtable)})", p.names.get(vtable, "").startswith(f"??_7{name}@"))
    c.expect("no interfaces, no owner", bytes(p.uc.mem_read(surface + 4, 12)) == bytes(12))
    c.expect("the flip part's fields", flip_fields())
    around = bytes(p.uc.mem_read(OBJECT - 0x100, 0x100)) + bytes(p.uc.mem_read(surface + SURFACE_BYTES, 0x100))
    c.expect("nothing written around the object", all(b == FILL for b in around))
    # Deleted through its vtable, with a back buffer (another surface of the
    # program, on the heap) where the class has one.
    freed = [OBJECT]
    if flip is not None:
        p.call(p.one("?DirectX_CSimpleSurface_Construct@game@s3re@@"), HEAP)
        p.uc.mem_write(OBJECT + flip + 12, struct.pack("<I", HEAP))
        freed = [HEAP, OBJECT]
    p.call(p.dword(vtable), surface, 1)
    c.expect(f"one CSurface destroyed {runs()}", runs() == (0, 1))
    c.expect("the back buffer and the object freed once, the object last",
             [b for what, b in p.events if what == "delete"] == freed)

    # A part of a larger object, whose CSurface lies FAR further away.
    p.reset()
    p.uc.mem_write(TABLES, b"".join(struct.pack("<4I", 0, far - OBJECT - v, 0, 0) for v in vbptrs))
    for i, v in enumerate(vbptrs):
        p.uc.mem_write(OBJECT + v, struct.pack("<I", TABLES + 16 * i))
    p.call(ctor, OBJECT, *given, 0)
    c.expect("flag 0: no CSurface constructed", runs() == (0, 0))
    c.expect("flag 0: the vbptrs are still the larger object's",
             all(p.dword(OBJECT + v) == TABLES + 16 * i for i, v in enumerate(vbptrs)))
    c.expect("flag 0: the class's vtable stored in the far CSurface", p.dword(far) == vtable)
    c.expect("flag 0: the flip part's fields", flip_fields())
    c.expect("flag 0: nothing written where the CSurface would lie alone", all(b == FILL for b in p.uc.mem_read(surface, FAR)))
    if flip is not None:
        p.uc.mem_write(far, bytes(4))
        before = bytes(p.uc.mem_read(OBJECT, 0x100))
        p.call(p.one(f"?DirectX_{name}_Destroy@game@s3re@@"), surface)
        c.expect("destructor of the part: no CSurface destroyed, nothing freed", runs() == (0, 0) and not p.events)
        changed = [i for i, (x, y) in enumerate(zip(before, p.uc.mem_read(OBJECT, 0x100))) if x != y]
        c.expect("destructor of the part: only the vtable word written", all(0 <= OBJECT + i - far < 4 for i in changed))
    print("  built, deleted, built as a part" + ("" if flip is None else ", the part destroyed"))


# Win32::CWin32WaitableBag<T>: T, and the function that builds an object to
# put into the bag (None: only an empty bag).
BAGS = {"CWin32Waitable": "?Win32_CEvent_Construct@game@s3re@@", "CGameThread": None}
BAG_BYTES = 0x1C


def check_bag(p, c, element, constructor):
    """The bag's constructor is inlined everywhere, so the object is laid out
    here with the compiler's two tables; its destructors are the program's."""
    print(f"CWin32WaitableBag<{element}>")
    tables = [n for n in p.address if n.startswith(f"??_7?$CWin32WaitableBag@U{element}" + FRAMEWORK)]
    own = [p.address[n] for n in tables if "@6BCObject@" in n]
    part = [p.address[n] for n in tables if "@6B?$WCPtrSList@" in n]
    c.expect(f"the bag's own table and the list part's {tables}", len(own) == 1 and len(part) == 1 and len(tables) == 2)
    if c.failed:
        return
    for through, table in (("the bag", own[0]), ("its list part", part[0])):
        for filled in (False, True) if constructor else (False,):
            p.reset()
            event, link = HEAP + 0x400, HEAP + 0x500
            last, count = (link, 1) if filled else (0, 0)
            if filled:
                p.call(p.one(constructor), event)
                p.uc.mem_write(link, struct.pack("<2I", link, event))
            p.uc.mem_write(OBJECT, struct.pack("<7I", own[0], part[0], 0x7F, last, count, 0, 0))
            p.call(p.dword(table), OBJECT if table == own[0] else OBJECT + 4, 1)
            c.expect(f"deleted through {through}, {count} in it: what was freed {p.events}",
                     [b for what, b in p.events if what == "delete"] == ([link, event] if filled else []) + [OBJECT])
            around = bytes(p.uc.mem_read(OBJECT - 0x100, 0x100)) + bytes(p.uc.mem_read(OBJECT + BAG_BYTES, 0x100))
            c.expect("nothing written around the bag", all(b == FILL for b in around))
    print("  deleted through both tables, empty" + (" and with an object in it" if constructor else ""))


def disassemble(p, name):
    disassembler = Cs(CS_ARCH_X86, CS_MODE_32)
    starts = sorted(p.names)
    for symbol in sorted(n for n in p.address if re.match(rf"\?\?(0|1|_D|_G|_E){name}@", n) or f"?Host_{name}_Ctor@" in n
                         or f"?Host_{name}_Dtor@" in n):
        start = p.address[symbol]
        end = next((a for a in starts if a > start), start + 0x200)
        print(f"\n{symbol}  {start:#x}")
        for ins in disassembler.disasm(bytes(p.image[start - p.base:end - p.base]), start):
            if ins.mnemonic == "int3":
                break
            target = int(ins.op_str, 16) if ins.mnemonic in ("call", "jmp") and ins.op_str.startswith("0x") else None
            print(f"  {ins.address:#x}  {ins.mnemonic} {ins.op_str}  {p.names.get(target, '')}".rstrip())


class ElementProgram(Program):
    """The program for the UI classes. The optimizer inlines CScreenElement's
    constructor and destructor, so their runs are counted by what only they
    write: the start value of `background`, and (the destructor's; the
    constructor's store is optimized away) CScreenElement's own vtable."""

    def __init__(self):
        self.writes = []
        super().__init__()
        self.uc.hook_add(UC_HOOK_MEM_WRITE, self.on_write)
        for name, address in list(self.address.items()):
            if re.match(r"\?\?__Ek(Element|Bool)StackDestroy@", name):
                self.call(address, 0)
        self.uc.mem_write(self.one("?g_importTimeGetTime@"), struct.pack("<I", CLOCK))
        for i, name in enumerate(("?g_importSelectObject@", "?g_importGetTextMetricsA@")):
            self.uc.mem_write(self.one(name), struct.pack("<I", GDI + 0x10 * i))
        self.uc.mem_write(self.one("?g_dialogSurface@"), struct.pack("<I", SURFACE))
        self.uc.mem_write(SURFACE, struct.pack("<4I", 0, 0, SURFACE + 0x10, 0))  # (no owner: no game drawer)
        self.uc.mem_write(SURFACE + 0x10, struct.pack("<I", SURFACE + 0x20))
        self.uc.mem_write(self.one("?g_importDrawTextA@"), struct.pack("<I", GDI + 0x40))
        for slot, i in ((0x44, 2), (0x68, 3)):  # IDirectDrawSurface's GetDC and ReleaseDC
            self.uc.mem_write(SURFACE + 0x20 + slot, struct.pack("<I", GDI + 0x10 * i))
        self.uc.mem_write(self.one("?g_pctype@"), struct.pack("<I", CHARACTER_TYPES))
        self.image = bytes(self.uc.mem_read(self.base, len(self.image)))
        self.element_vtable = self.one("??_7CScreenElement" + UI_SPACE)
        self.callees = {self.one(f"?{name}@"): what for name, what in DIALOG_CALLEES.items()}
        self.named = {}
        for name, address in self.address.items():
            self.named.setdefault(address, set()).add(name)

    def on_code(self, uc, address, size, data):
        esp = uc.reg_read(UC_X86_REG_ESP)
        if GDI <= address < SURFACE:  # stdcall, two arguments (DrawTextA five)
            back, _, result = struct.unpack("<3I", uc.mem_read(esp, 12))
            what = (address - GDI) // 0x10
            if what in (1, 2):  # GetTextMetricsA (every size 10), GetDC
                uc.mem_write(result, struct.pack("<I", 10) * (14 if what == 1 else 1))
            uc.reg_write(UC_X86_REG_EAX, 1 if what < 2 else 10 if what == 4 else 0)
            uc.reg_write(UC_X86_REG_ESP, esp + (24 if what == 4 else 12))
            uc.reg_write(UC_X86_REG_EIP, back)
            return None
        if address in getattr(self, "callees", ()):
            popped, result = self.callees[address]
            back, first = struct.unpack("<2I", uc.mem_read(esp, 8))
            if result is None:
                uc.mem_write(first, bytes(4))
                result = first
            elif callable(result):
                result = result(self, uc.reg_read(UC_X86_REG_ECX))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ESP, esp + 4 + popped)
            uc.reg_write(UC_X86_REG_EIP, back)
            return None
        if address in (THREAD_WAIT, THREAD_DELETE):
            if address == THREAD_DELETE:
                self.events.append(("delete", uc.reg_read(UC_X86_REG_ECX) - 0x24))
            uc.reg_write(UC_X86_REG_ESP, esp + (12 if address == THREAD_WAIT else 8))
            uc.reg_write(UC_X86_REG_EIP, self.dword(esp))
            return None
        if address != CLOCK:
            return super().on_code(uc, address, size, data)
        uc.reg_write(UC_X86_REG_EAX, 1000)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)
        uc.reg_write(UC_X86_REG_EIP, self.dword(esp))

    def on_write(self, _uc, _access, address, size, value, _data):
        if ARENA <= address < ARENA + ARENA_BYTES and size == 4:
            self.writes.append((address, value & 0xFFFFFFFF))

    def call(self, address, this, *arguments):
        self.writes = []
        return super().call(address, this, *arguments)

    def is_named(self, address, start):
        return any(n.startswith(start) for n in self.named.get(address, ()))

    def built(self):
        """The elements constructed, in order (a scroll bar has a member that
        starts with the same value, but no vtable before it)."""
        return [a - 4 for a, value in self.writes if value == ELEMENT_BACKGROUND
                and any(n.startswith("??_7") for n in self.named.get(self.dword(a - 4), ()))]

    def element_tables(self):
        return [a for a, value in self.writes if value == self.element_vtable]


def check_element(p, c, name, alone, vbptrs, kind, arguments, space, members=()):
    print(name)
    place = (10, 20, 110, 220)
    given = {"pointer": (BUFFER,), "value": place}.get(kind, ()) + arguments
    # (the lobby's dialogs have their replacements in namespace ui)
    ctor, *_ = (p.one(f"?{name}_Construct{at}") for at in (GAME_SPACE, UI_SPACE)
                if any(n.startswith(f"?{name}_Construct{at}") for n in p.address))
    hooks = [f"?{name}_Destroy{at}" for at in (GAME_SPACE, UI_SPACE)
             if any(n.startswith(f"?{name}_Destroy{at}") for n in p.address)]
    if hooks:
        dtor = p.one(hooks[0])
    else:
        # (the original's is folded into the base class's; ours may be inlined)
        dtor = p.one(f"??1{name}{space}") if any(n.startswith(f"??1{name}{space}") for n in p.address) else None
    expected = kind if isinstance(kind, tuple) else place if kind else (0, 0, 800, 600)
    element, far = OBJECT + alone, OBJECT + alone + FAR
    members = [OBJECT + member for member in members]

    def destroyed():
        """The elements destroyed, in order (a destructor may store the vtable twice)."""
        tables = p.element_tables()
        return [a for i, a in enumerate(tables) if a not in tables[i + 1:] and a < HEAP]

    def built():
        """The elements constructed in the object itself (not in blocks it owns)."""
        return [a for a in p.built() if a < HEAP]

    def freed():
        return [block for what, block in p.events if what == "delete" and block != 0]

    def virtual_calls(at):
        vtable = p.dword(at)
        c.expect(f"the element has the class's vtable ({p.names.get(vtable)})", p.is_named(vtable, f"??_7{name}{space}"))
        focus = p.call(p.dword(vtable + SLOT_ACCEPTS_FOCUS), at) & 0xFF
        c.expect("AcceptsFocus answers for the class", focus == (name not in ("CScreenGroup", "CScreen")))
        screen = p.call(p.dword(vtable + SLOT_GET_SCREEN), at)
        c.expect("GetScreen finds the object from the element", screen == (OBJECT if name == "CScreen" else 0))

    def prepare():
        p.reset()
        p.uc.mem_write(BUFFER, struct.pack("<4i", *place))
        p.uc.mem_write(EMPTY_STRING, bytes(16))
        p.uc.mem_write(SHARED_DATA, bytes(0x2DC))
        p.uc.mem_write(PATCH_SERVER, bytes(16))
        p.uc.mem_write(PATCH_SERVERS, struct.pack("<7I", 0, 0, PATCH_SERVER, 1, 1, 1, 0))

    prepare()
    start = p.heap
    result = p.call(ctor, OBJECT, *given, 1)
    allocated = [size for what, size in p.events if what == "new"]
    first_block, owned = start, len(allocated) - len(freed())  # (a constructor may use a block for a while)
    c.expect("returns this", result == OBJECT)
    c.expect(f"its element constructed, then its members' ({[hex(a - OBJECT) for a in built()]})", built() == [element, *members])
    for v in vbptrs:
        table = p.dword(OBJECT + v)
        c.expect(f"the vbptr at {v:#x} is a compiler's table ({p.names.get(table)})", p.is_named(table, f"??_8{name}{space}"))
        c.expect("whose entry 1 leads to the element", OBJECT + v + p.dword(table + 4) == element)
    c.expect("the displacement correction is 0", p.dword(element - 4) == 0)
    c.expect("the element has the place given", struct.unpack("<4i", p.uc.mem_read(element + 8, 16)) == expected)
    own = p.dword(OBJECT)
    c.expect(f"the class's own vtable ({p.names.get(own)})", p.is_named(own, f"??_7{name}{space}") and own != p.dword(element))
    around = bytes(p.uc.mem_read(OBJECT - 0x100, 0x100)) + bytes(p.uc.mem_read(element + ELEMENT_BYTES, 0x100))
    c.expect("nothing written around the object", all(b == FILL for b in around))
    virtual_calls(element)
    p.call(p.dword(p.dword(element)), element, 1)
    c.expect("the members' elements destroyed, then its own", destroyed() == [*reversed(members), element] and not built())
    c.expect("every block freed once, the object last", len(freed()) == owned + 1 == len(set(freed())) and freed()[-1] == OBJECT
             and all(b >= first_block for b in freed()[:-1]))

    # A part of a larger object, whose element (built by it) lies FAR further away.
    prepare()
    p.uc.mem_write(TABLES, b"".join(struct.pack("<4i", -4, far - OBJECT - v, 0, 0) for v in vbptrs))
    for i, v in enumerate(vbptrs):
        p.uc.mem_write(OBJECT + v, struct.pack("<I", TABLES + 16 * i))
    p.uc.mem_write(far, struct.pack("<I", p.element_vtable) + bytes(ELEMENT_BYTES - 4))
    p.call(ctor, OBJECT, *given, 0)
    c.expect("flag 0: only the members' elements constructed", built() == members and not {a for a in p.element_tables() if a < HEAP} - set(members))
    c.expect("flag 0: the vbptrs are still the larger object's",
             all(p.dword(OBJECT + v) == TABLES + 16 * i for i, v in enumerate(vbptrs)))
    c.expect("flag 0: the displacement correction is the distance", p.dword(far - 4) == FAR)
    c.expect("flag 0: the far element has the place given", struct.unpack("<4i", p.uc.mem_read(far + 8, 16)) == expected)
    c.expect("flag 0: nothing written where the element would lie alone",
             all(b == FILL for b in p.uc.mem_read(element, FAR - 4)))
    virtual_calls(far)  # through the thunks that use the correction
    if dtor is None:
        print(f"  built, {owned} block(s) owned, called through its vtables, deleted, built as a part")
        return
    p.call(dtor, element)  # `this`: where the element of a complete object of the class would be
    c.expect("destructor of the part: only the members' elements destroyed", destroyed() == members[::-1] and not built())
    c.expect("destructor of the part: its own blocks freed, nothing else", len(freed()) == owned == len(set(freed()))
             and OBJECT not in freed())
    print(f"  built, {owned} block(s) owned, called through its vtables, deleted, built and destroyed as a part")


class ThreadProgram(ElementProgram):
    """The program for the thread and application classes. Stand-ins: the two
    Windows functions an application's constructor calls, the loader of
    wininet.dll (each internet handle's constructor calls it) and DebugLog.
    The handles' constructors and destructors run and are counted in
    `events`."""

    def __init__(self):
        super().__init__()
        self.uc.mem_write(self.one("?g_importGetCurrentThread@"), struct.pack("<I", CURRENT_THREAD))
        self.uc.mem_write(self.one("?g_importGetCurrentThreadId@"), struct.pack("<I", CURRENT_THREAD_ID))
        self.image = bytes(self.uc.mem_read(self.base, len(self.image)))
        self.internet = {self.one(f"?{name}@game@s3re@@"): (event, popped) for name, event, popped in (
            ("Win32_CWininetLoader_Construct", "internet", 0),)}
        self.handle_destructor = self.one("??1CInternetHandle@framework@game@s3re@@")
        self.internet[self.one("?Hooked_DebugLog@")] = ("log", 0)
        self.app = self.one("?g_app@")

    def on_code(self, uc, address, size, data):
        if address == getattr(self, "handle_destructor", None):  # (and it runs)
            self.events.append(("~internet", uc.reg_read(UC_X86_REG_ECX)))
        if address in getattr(self, "internet", ()):
            event, popped = self.internet[address]
            esp, this = uc.reg_read(UC_X86_REG_ESP), uc.reg_read(UC_X86_REG_ECX)
            self.events.append((event, this))
            uc.reg_write(UC_X86_REG_EAX, this)
            uc.reg_write(UC_X86_REG_ESP, esp + 4 + popped)
            uc.reg_write(UC_X86_REG_EIP, self.dword(esp))
            return None
        if address not in (CURRENT_THREAD, CURRENT_THREAD_ID):
            return super().on_code(uc, address, size, data)
        esp = uc.reg_read(UC_X86_REG_ESP)
        uc.reg_write(UC_X86_REG_EAX, 0x1D if address == CURRENT_THREAD_ID else 0xFFFFFFFE)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)
        uc.reg_write(UC_X86_REG_EIP, self.dword(esp))


def check_thread(p, c, name, space, constructor, destructor, alone, queue_alone, vbptrs, kind, vtordisps, is_app):
    print(name)
    ctor, dtor = p.one(f"?{constructor}@game@s3re@@"), p.one(f"?{destructor}@game@s3re@@")
    messaged = queue_alone is not None
    # CGameAppDraw is abstract; its complete object's class is in win32_app_constructors.cpp.
    whole = "CGameAppDrawAlone" if name == "CGameAppDraw" else name
    end = OBJECT + (queue_alone + QUEUE_BYTES if messaged else alone + THREAD_BYTES)

    def prepare():
        p.reset()
        p.uc.mem_write(p.app, bytes(4))
        text(p, BUFFER, b"ftp://host/folder/file")

    given = (BUFFER, 7, 8) if kind == "url" else tuple(0x11110000 + k for k in range(kind))

    def tables(thread, queue, name):
        for at, what in ((thread, "CThread"), (thread + 4, "CWin32Handle")) + (((queue, "CMessageQueue"),) if messaged else ()):
            table = p.dword(at)
            c.expect(f"the {what} part has the class's vtable ({p.names.get(table)})", p.is_named(table, f"??_7{name}{space}"))
        answer = p.call(p.dword(p.dword(thread) + SLOT_IS_MESSAGED), thread)
        c.expect("IsMessagedThread answers for the class", answer == int(messaged))
        if messaged:  # (an unknown message: every class's handler ends with 0)
            c.expect("OnThreadMessage called", p.call(p.dword(p.dword(queue) + SLOT_THREAD_MESSAGE), queue, 0x401, 0, 0) == 0)

    prepare()
    thread, queue = OBJECT + alone, OBJECT + (queue_alone or 0)
    result = p.call(ctor, OBJECT, *given, 1)
    c.expect("returns this", result == OBJECT)
    handles = sorted(at - 4 for what, at in p.events if what == "internet")  # (the loader is the empty base at +4)
    classes = ("CInternetConnection", "CFTPSession") if name == "CFTPThread" else ()
    c.expect("the internet handles constructed", len(handles) == len(classes))
    for at, handle_class in zip(handles, classes):
        c.expect(f"the {handle_class} has its vtable", p.is_named(p.dword(at), f"??_7{handle_class}@framework{GAME_SPACE}"))
    for v in vbptrs:
        table = p.dword(OBJECT + v)
        c.expect(f"the vbptr at {v:#x} is a compiler's table ({p.names.get(table)})", p.is_named(table, f"??_8{whole}{space}"))
        c.expect("whose entry 1 leads to the CThread", OBJECT + v + p.dword(table + 4) == thread)
        c.expect("and entry 2 to the CMessageQueue", not messaged or OBJECT + v + p.dword(table + 8) == queue)
    for at, has in zip((thread, queue), vtordisps):
        c.expect("the displacement correction is 0", not has or p.dword(at - 4) == 0)
    if is_app:
        c.expect("g_app is the object", p.dword(p.app) == OBJECT)
        c.expect("the class's own vtable", p.is_named(p.dword(OBJECT), f"??_7{whole}{space}") and p.dword(OBJECT) != p.dword(thread))
        c.expect("the thread's id", p.dword(thread + 0x14) == 0x1D)
    around = bytes(p.uc.mem_read(OBJECT - 0x100, 0x100)) + bytes(p.uc.mem_read(end, 0x100))
    c.expect("nothing written around the object", all(b == FILL for b in around))
    tables(thread, queue, whole)
    first = p.heap
    p.call(p.dword(p.dword(thread + 4)), thread + 4, 1)
    freed = [block for what, block in p.events if what == "delete" and block != 0]
    c.expect("the object freed once, last", freed.count(OBJECT) == 1 and freed[-1] == OBJECT and len(freed) == len(set(freed)))
    c.expect("each internet handle destroyed once", sorted(at for what, at in p.events if what == "~internet") == handles)
    c.expect("g_app null again", not is_app or p.dword(p.app) == 0)
    c.expect("nothing allocated by the destructor", p.heap == first)

    # A part of a larger object, whose virtual bases lie FAR further away.
    prepare()
    far, far_queue = thread + FAR * 4, queue + FAR * 4
    p.uc.mem_write(TABLES, b"".join(struct.pack("<iIII", -v, far - OBJECT - v, far_queue - OBJECT - v, 0) for v in vbptrs))
    for i, v in enumerate(vbptrs):
        p.uc.mem_write(OBJECT + v, struct.pack("<I", TABLES + 16 * i))
    p.uc.mem_write(far, bytes(THREAD_BYTES))
    p.call(ctor, OBJECT, *given, 0)
    c.expect("flag 0: the vbptrs are still the larger object's",
             all(p.dword(OBJECT + v) == TABLES + 16 * i for i, v in enumerate(vbptrs)))
    for at, has in zip((far, far_queue), vtordisps):
        c.expect("flag 0: the displacement correction is the distance", not has or p.dword(at - 4) == FAR * 4)
    c.expect("flag 0: nothing written where the bases would lie alone",
             all(b == FILL for b in p.uc.mem_read(thread, end - thread)))
    c.expect("flag 0: the CThread's own fields untouched but for the application's",
             p.dword(far + 0x1C) == 0 and p.dword(far + 0x14) == (0x1D if is_app else 0))
    tables(far, far_queue, name)
    # (DirectX's CApplication has no hooked destructor: its base's, at that class's place.)
    p.call(dtor, OBJECT + (THREADS["CWindowedApp"][3] if destructor.startswith("Win32_CWindowedApp") else alone) + 4)
    freed = [block for what, block in p.events if what == "delete" and block != 0]
    c.expect("destructor of the part: the object not freed", OBJECT not in freed and len(freed) == len(set(freed)))
    c.expect("destructor of the part: g_app null", not is_app or p.dword(p.app) == 0)
    print("  built, called through its vtables, deleted, built and destroyed as a part")


class MenuThreadProgram(ElementProgram):
    """The program for Menus::CDrawThread. Stand-ins: the Windows functions
    behind its event, critical section and timer (each gives 0x77)."""

    WINDOWS = {"CreateEventA": 16, "InitializeCriticalSection": 4, "DeleteCriticalSection": 4, "CloseHandle": 4,
               "GetProcAddress": 8, "GetModuleHandleA": 4}

    def __init__(self):
        super().__init__()
        self.windows = {}
        for k, (name, popped) in enumerate(self.WINDOWS.items()):
            self.windows[IMPORTS + 0x820 + 0x10 * k] = (name, popped)
            self.uc.mem_write(self.one(f"?g_import{name}@"), struct.pack("<I", IMPORTS + 0x820 + 0x10 * k))
        self.uc.mem_write(self.one("?g_campaignMission@"), struct.pack("<I", 5))
        self.image = bytes(self.uc.mem_read(self.base, len(self.image)))

    def on_code(self, uc, address, size, data):
        if address not in getattr(self, "windows", ()):
            return super().on_code(uc, address, size, data)
        name, popped = self.windows[address]
        esp = uc.reg_read(UC_X86_REG_ESP)
        self.events.append((name, self.dword(esp + 4)))
        uc.reg_write(UC_X86_REG_EAX, 0x77)
        uc.reg_write(UC_X86_REG_ESP, esp + 4 + popped)
        uc.reg_write(UC_X86_REG_EIP, self.dword(esp))


def check_menu_thread(p, c):
    """Menus::CDrawThread: a thread at +0, a screen at +0x54, the screen's
    element at +0x150. Never a part of a larger object."""
    print("Menus::CDrawThread")
    space = "@menus" + GAME_SPACE
    end, vbptr, element = OBJECT + 0x170, OBJECT + 0x58, OBJECT + 0x150
    ctor = p.one("?MenusDrawThread_Construct@game@s3re@@")
    for through, part in (("the handle part", 4), ("the element", 0x150)):
        p.reset()
        c.expect("returns this", p.call(ctor, OBJECT, 0x11110001, 0x11110002, 0x11110003, 1, 9, 1) == OBJECT)
        fields = [p.dword(OBJECT + at) for at in (0xE8, 0xEC, 0xF0, 0x104, 0x144, 0x14C)]
        c.expect(f"the arguments, the state, the mission and the displacement correction {[hex(v) for v in fields]}",
                 fields == [0x11110001, 0x11110002, 0x11110003, 3, 4, 0])
        c.expect("g_drawThread is the object", p.dword(p.one("?g_drawThread@")) == OBJECT)
        c.expect("one element constructed, at its place", p.built() == [element])
        table = p.dword(vbptr)
        c.expect("the vbptr is the compiler's table and leads to the element",
                 p.is_named(table, "??_8CDrawThread" + space) and vbptr + p.dword(table + 4) == element)
        for at in (0, 4, 0x54, 0x150):
            c.expect(f"the class's vtable at {at:#x}", p.is_named(p.dword(OBJECT + at), "??_7CDrawThread" + space))
        c.expect("the bag's vtables", all("CWin32WaitableBag" in p.names.get(p.dword(OBJECT + at), "") for at in (0x114, 0x118)))
        screen = p.call(p.dword(p.dword(element) + SLOT_GET_SCREEN), element)
        c.expect("GetScreen finds the screen part from the element", screen == OBJECT + 0x54)
        around = bytes(p.uc.mem_read(OBJECT - 0x100, 0x100)) + bytes(p.uc.mem_read(end, 0x100))
        c.expect("nothing written around the object", all(b == FILL for b in around))
        blocks = p.heap
        p.call(p.dword(p.dword(OBJECT + part)), OBJECT + part, 1)
        freed = [block for what, block in p.events if what == "delete" and block != 0]
        c.expect(f"deleted through {through}: the object freed once, last, with its four blocks {[hex(b) for b in freed]}",
                 freed.count(OBJECT) == 1 and freed[-1] == OBJECT and len(freed) == len(set(freed)) == 5)
        c.expect("the element destroyed once", p.element_tables() == [element])
        c.expect("g_drawThread null again", p.dword(p.one("?g_drawThread@")) == 0)
        c.expect("nothing allocated by the destructor", p.heap == blocks)
    print("  built, deleted through both tables")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--calls", action="store_true")
    parser.add_argument("--asm", metavar="CLASS")
    parser.add_argument("--group", choices=("streams", "exceptions", "surfaces", "bags", "elements", "threads"), help="only these classes")
    options = parser.parse_args()
    p = Program()
    if options.asm:
        return disassemble(p, options.asm)
    c = Checks(p, options.calls)
    groups = {"streams": STREAMS, "exceptions": EXCEPTIONS, "surfaces": SURFACES, "bags": BAGS, "elements": ELEMENTS, "threads": THREADS}
    chosen = {group: classes if options.group in (None, group) else {} for group, classes in groups.items()}
    for name, (alone, vbptrs, kind) in chosen["streams"].items():
        check(p, c, name, alone, vbptrs, kind)
    for name, row in chosen["exceptions"].items():
        check_exception(p, c, name, *row)
    for name, row in chosen["surfaces"].items():
        check_surface(p, c, name, *row)
    for element, constructor in chosen["bags"].items():
        check_bag(p, c, element, constructor)
    c.p = p = ElementProgram()
    for name, row in chosen["elements"].items():
        check_element(p, c, name, *row)
    if chosen["threads"]:
        c.p = p = ThreadProgram()
    for name, row in chosen["threads"].items():
        check_thread(p, c, name, *row)
    menu_thread = options.group in (None, "threads")
    if menu_thread:
        c.p = p = MenuThreadProgram()
        check_menu_thread(p, c)
    print(f"{sum(map(len, chosen.values())) + menu_thread} classes, {c.failed} failed check(s)")
    return 1 if c.failed else 0


if __name__ == "__main__":
    sys.exit(main())

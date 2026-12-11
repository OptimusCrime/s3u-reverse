#pragma once

// Compiler-generated class data in S3.EXE's .rdata that our replacements
// store or pass: vtables (class names from the RTTI, re/classes.md),
// virtual-base tables and C++ exception throw information. These are values
// (an object's vtable pointer is set to them), so they are plain constants;
// each address appears only here (see game/global_access.h).

#include <cstdint>

namespace s3re::game {

namespace vtables {
// Win32::*
inline constexpr std::uint32_t kCObject = 0x65d67c;            // Win32::CObject
inline constexpr std::uint32_t kCGameData = 0x658c18;          // CGameData (the world object)
inline constexpr std::uint32_t kCWin32Handle = 0x65d654;       // Win32::CWin32Handle
inline constexpr std::uint32_t kCWaitable = 0x65d3c8;          // Win32::CWaitable
inline constexpr std::uint32_t kCWin32Waitable = 0x65d660;     // Win32::CWin32Waitable
inline constexpr std::uint32_t kCWin32Waitable_sub4 = 0x65d670;  // its CWin32Handle part at +4
inline constexpr std::uint32_t kCWindowBase = 0x65d854;        // Win32::CWindowBase
inline constexpr std::uint32_t kCWindow = 0x65d85c;            // Win32::CWindow
inline constexpr std::uint32_t kCMainWindow = 0x65d870;        // Win32::CMainWindow
inline constexpr std::uint32_t kCDirectXMainWindow = 0x65cc30;  // DirectX::CDirectXMainWindow
inline constexpr std::uint32_t kCGameMainWindow = 0x65c9c8;     // DirectX::CGameMainWindow
inline constexpr std::uint32_t kCSemaphore = 0x65d6ac;          // Win32::CSemaphore
inline constexpr std::uint32_t kCSemaphore_sub4 = 0x65d6a0;     // its CWin32Handle part at +4
inline constexpr std::uint32_t kCMutex = 0x65d6c8;              // Win32::CMutex
inline constexpr std::uint32_t kCMutex_sub4 = 0x65d6bc;         // its CWin32Handle part at +4
inline constexpr std::uint32_t kCApplication = 0x65d78c;        // Win32::CApplication
inline constexpr std::uint32_t kCApplication_vbase = 0x65d764;  // its virtual base (+0x10 in RTTI)
inline constexpr std::uint32_t kCApplication_vbase4 = 0x65d758;  // the virtual base's +4 part
inline constexpr std::uint32_t kCMessageQueue = 0x65d6f4;      // Win32::CMessageQueue
inline constexpr std::uint32_t kCThread = 0x65d710;            // Win32::CThread
inline constexpr std::uint32_t kCThread_sub4 = 0x65d704;       // its waitable part at +4
inline constexpr std::uint32_t kCGameThread = 0x65ca04;        // DirectX::CGameThread
inline constexpr std::uint32_t kCGameThread_sub4 = 0x65c9f8;   // its handle part at +4
inline constexpr std::uint32_t kCGameDrawThread = 0x65ca40;       // DirectX::CGameDrawThread
inline constexpr std::uint32_t kCGameDrawThread_sub4 = 0x65ca34;  // its handle part at +4
inline constexpr std::uint32_t kCDrawThread = 0x656ab0;           // CDrawThread (the in-game draw thread)
inline constexpr std::uint32_t kCDrawThread_sub4 = 0x656aa4;      // its handle part at +4
inline constexpr std::uint32_t kCGameDrawer = 0x65ca7c;           // DirectX::CGameDrawer
inline constexpr std::uint32_t kCDrawer = 0x656aec;               // CDrawer (the in-game drawer)
inline constexpr std::uint32_t kMenusCDrawer = 0x6584f8;          // Menus::priv::CDrawer (the menus' drawer)
// Menus::CDrawThread (ui/menu_draw_thread_lifetime.cpp; wip/netdialogs-r16).
inline constexpr std::uint32_t kMenusCDrawThread = 0x658474;          // Menus::CDrawThread
inline constexpr std::uint32_t kMenusCDrawThread_handle = 0x658468;   // its CWin32Handle part (+4)
inline constexpr std::uint32_t kMenusCDrawThread_screen = 0x65845c;   // its CScreen part (+0x54)
inline constexpr std::uint32_t kMenusCDrawThread_element = 0x6583d8;  // its CScreenElement virtual base
inline constexpr std::uint32_t kMenusCDrawThread_vbtable = 0x6584ec;  // the CScreen part's vbtable (+0x58)
// Menus::priv dialogs whose destructors restore their vtables (ui/menu_dialog_destructors.cpp).
inline constexpr std::uint32_t kCMessageBox = 0x6583b8;               // Menus::priv::CMessageBox
inline constexpr std::uint32_t kCMessageBox_group = 0x6583ac;         // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCMessageBox_element = 0x658328;       // its CScreenElement part
inline constexpr std::uint32_t kCCreditsDialog = 0x658310;            // Menus::priv::CCreditsDialog
inline constexpr std::uint32_t kCCreditsDialog_group = 0x658304;      // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCCreditsDialog_element = 0x658280;    // its CScreenElement part
inline constexpr std::uint32_t kCGameStatsDialog = 0x658268;          // Menus::priv::CGameStatsDialog
inline constexpr std::uint32_t kCGameStatsDialog_group = 0x65825c;    // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCGameStatsDialog_element = 0x6581d8;  // its CScreenElement part
inline constexpr std::uint32_t kCCampaignDialog = 0x657cfc;  // Menus::priv::CCampaignDialog
inline constexpr std::uint32_t kCCampaignDialog_group = 0x657cf0;  // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCCampaignDialog_element = 0x657c6c;  // its CScreenElement part
inline constexpr std::uint32_t kCMapSelectDialog = 0x657fe4;  // Menus::priv::CMapSelectDialog
inline constexpr std::uint32_t kCMapSelectDialog_group = 0x657fd8;  // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCMapSelectDialog_element = 0x657f54;  // its CScreenElement part
inline constexpr std::uint32_t kCMapSelectDialog_functor = 0x657ff4;  // its button functors (+0x25b8, +0x25d0, +0x25e8)
inline constexpr std::uint32_t kCMapSelectDialog_listFunctor = 0x657fec;  // its list functor (+0x2600)
inline constexpr std::uint32_t kCGameSetupDialog = 0x6580b0;  // Menus::priv::CGameSetupDialog
inline constexpr std::uint32_t kCGameSetupDialog_group = 0x6580a4;  // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCGameSetupDialog_element = 0x658020;  // its CScreenElement part
inline constexpr std::uint32_t kCConnectionDialog = 0x657f2c;  // Menus::priv::CConnectionDialog
inline constexpr std::uint32_t kCConnectionDialog_group = 0x657f20;  // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCConnectionDialog_element = 0x657e9c;  // its CScreenElement part
inline constexpr std::uint32_t kCNationSelectDialog = 0x657c54;  // Menus::priv::CNationSelectDialog
inline constexpr std::uint32_t kCNationSelectDialog_group = 0x657c48;  // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCNationSelectDialog_element = 0x657bc4;  // its CScreenElement part
inline constexpr std::uint32_t kWCVectorBase_GameChunkDescription = 0x658554;  // WCVectorBase<GameChunkDescription>
// CGameDrawer's containers (stored by its constructor 0x5b6c80 after the base constructors').
inline constexpr std::uint32_t kWCPtrSList_CSurface = 0x65cae8;                  // +0x10 the surface list
inline constexpr std::uint32_t kWCPtrSList_CPalette = 0x65cad8;                  // +0x28 the palette list
inline constexpr std::uint32_t kWCValOrderedVector_CDirectDrawDevice = 0x65cac4; // +0x40 the devices
inline constexpr std::uint32_t kWCValOrderedVector_CDisplayMode = 0x65cab0;      // +0x5c the display modes
inline constexpr std::uint32_t kCLogicThread = 0x65a14c;       // CLogicThread
inline constexpr std::uint32_t kCLogicThread_sub4 = 0x65a140;  // its handle part at +4
inline constexpr std::uint32_t kCWin32WaitableBag = 0x65733c;  // Win32::CWin32WaitableBag<CWin32Waitable>
inline constexpr std::uint32_t kWaitablePtrSList = 0x65732c;   // its WCPtrSList<CWin32Waitable> at +4
inline constexpr std::uint32_t kWaitablePtrSListIter = 0x65744c;  // WCPtrSListIter<CWin32Waitable> (the bag waits)
inline constexpr std::uint32_t kWaitableValListBase = 0x657430;  // WCValListBase<CWin32Waitable*, ...>
inline constexpr std::uint32_t kWaitableIsvSListBase = 0x657424;  // WCIsvSListBase<WCNIsvSLink<CWin32Waitable*>>
inline constexpr std::uint32_t kWaitablePtrSListBase = 0x657344;  // WCPtrSList<CWin32Waitable> (CLogicThread ctor, before the bag's own; logic-r9)
inline constexpr std::uint32_t kCEvent = 0x65d690;             // Win32::CEvent
inline constexpr std::uint32_t kCEvent_sub4 = 0x65d684;        // its handle part at +4
inline constexpr std::uint32_t kCFile = 0x65d9b8;              // Win32::CFile
inline constexpr std::uint32_t kCFileMapping = 0x65d9c4;       // Win32::CFileMapping
inline constexpr std::uint32_t kCGraphicsData = 0x65d3e4;      // CGraphicsData
// Its view list's vtables: WCValOrderedVector<void*> and the base classes
// the constructor and destructor pass through.
inline constexpr std::uint32_t kMappingViewVector = 0x65d9d0;  // WCValOrderedVector<void*>
inline constexpr std::uint32_t kMappingViewVectorBase = 0x657440;  // WCBareVectorBase<void*>
inline constexpr std::uint32_t kMappingViewVectorRoot = 0x655438;  // the destructor's last vtable
inline constexpr std::uint32_t kCRegistryKey = 0x65d98c;       // Win32::CRegistryKey
inline constexpr std::uint32_t kCRegistryValueInfo = 0x65d984;  // Win32::CRegistryValueInfo
inline constexpr std::uint32_t kCException = 0x65d890;         // Win32::CException
inline constexpr std::uint32_t kCRunTimeError = 0x65d744;      // Win32::CRunTimeError
inline constexpr std::uint32_t kCProgrammingError = 0x65d91c;  // Win32::CProgrammingError
inline constexpr std::uint32_t kCAssertmentFailed = 0x65d8cc;  // Win32::CAssertmentFailed
inline constexpr std::uint32_t kCOutOfMemory = 0x65d8b8;       // Win32::COutOfMemory
// Dirk::CMapFile and its chunk cache (Watcom skip-list dictionaries)
inline constexpr std::uint32_t kCMapFile = 0x658770;               // Dirk::CMapFile
inline constexpr std::uint32_t kChunkDict = 0x658794;              // WCValSkipListDict<unsigned int, void*>
inline constexpr std::uint32_t kReferenceDict = 0x658778;          // WCValSkipListDict<unsigned int, int>
// The skip-list base classes the dictionaries pass through while
// ~CMapFile (0x4a5b50) destroys them.
inline constexpr std::uint32_t kReferenceSkipListBase = 0x6587cc;  // WCSkipListBase<WCSkipListDictKeyVal<uint, int>>
inline constexpr std::uint32_t kChunkSkipListBase = 0x6587b0;      // WCSkipListBase<WCSkipListDictKeyVal<uint, void*>>
// DirectX::*
inline constexpr std::uint32_t kCSimpleSurface = 0x65cda0;      // DirectX::CSimpleSurface
inline constexpr std::uint32_t kCSurface = 0x65cda8;            // DirectX::CSurface
inline constexpr std::uint32_t kCDirectSoundBuffer = 0x65cecc;  // DirectX::CDirectSoundBuffer
inline constexpr std::uint32_t kCDirectSound = 0x65ceb8;        // DirectX::CDirectSound
inline constexpr std::uint32_t kCPrimaryBuffer = 0x65cee0;      // DirectX::CPrimaryBuffer
inline constexpr std::uint32_t kCSecondaryBuffer = 0x65cef4;    // DirectX::CSecondaryBuffer
inline constexpr std::uint32_t kCSoundEffectBuffer = 0x65cf38;  // DirectX::CSoundEffectBuffer
inline constexpr std::uint32_t kCSoundFile = 0x65cf08;          // DirectX::CSoundFile
inline constexpr std::uint32_t kCMemorySoundFile = 0x65cf20;    // DirectX::CMemorySoundFile
inline constexpr std::uint32_t kCSoundEffect = 0x65cf4c;        // DirectX::CSoundEffect
inline constexpr std::uint32_t kCDirectSoundException = 0x65cea4;   // DirectX::CDirectSoundException
inline constexpr std::uint32_t kCAppNotActiveException = 0x65cbb0;  // DirectX::CAppNotActiveException
inline constexpr std::uint32_t kCCDAudio = 0x65d944;               // Win32::CCDAudio
// CSoundEffect's dictionary of duplicate buffers and its iterators
inline constexpr std::uint32_t kEffectBufferDict = 0x65cf54;          // WCValSkipListDict<int, CSoundEffectBuffer>
inline constexpr std::uint32_t kEffectBufferSkipListBase = 0x65cf70;  // WCSkipListBase<...int, CSoundEffectBuffer...>
inline constexpr std::uint32_t kEffectBufferDictIter = 0x65cf8c;      // WCValSkipListDictIter<int, CSoundEffectBuffer>
inline constexpr std::uint32_t kEffectBufferIterBase = 0x65cf94;      // WCSkipListIterBase<...int, CSoundEffectBuffer...>
inline constexpr std::uint32_t kSoundEffectIterBase = 0x65d478;       // WCSkipListIterBase<...uint, CSoundEffect*...>
inline constexpr std::uint32_t kWCValOrderedVector_int = 0x656b58;    // WCValOrderedVector<int>
// CSoundData (Dirk\SoundData.cpp) and its two skip-list dictionaries
inline constexpr std::uint32_t kCSoundData = 0x65d3ec;               // CSoundData
inline constexpr std::uint32_t kSoundEffectDict = 0x65d41c;          // WCValSkipListDict<uint, DirectX::CSoundEffect*>
inline constexpr std::uint32_t kSoundUseDict = 0x65d400;             // WCValSkipListDict<uint, uint>
inline constexpr std::uint32_t kSoundEffectSkipListBase = 0x65d438;  // WCSkipListBase<...CSoundEffect...>
inline constexpr std::uint32_t kSoundUseSkipListBase = 0x65d454;     // WCSkipListBase<...uint, uint...>
inline constexpr std::uint32_t kStringVector = 0x655440;             // WCValOrderedVector<String>
inline constexpr std::uint32_t kSoundEffectDictIter = 0x65d470;      // WCValSkipListDictIter<uint, CSoundEffect*>
inline constexpr std::uint32_t kUIntVector = 0x656d44;               // WCValOrderedVector<unsigned int>
inline constexpr std::uint32_t kUIntVectorBase = 0x657170;           // its base, set before the destructor
inline constexpr std::uint32_t kCLandscapeSurface = 0x65a520;   // CLandscapeSurface
// UI
inline constexpr std::uint32_t kCScreenElement = 0x655a68;  // CScreenElement
inline constexpr std::uint32_t kCStaticControl = 0x6560d8;  // CStaticControl
inline constexpr std::uint32_t kCStaticText = 0x65615c;     // CStaticText
inline constexpr std::uint32_t kCStaticImage = 0x6561e0;    // CStaticImage
inline constexpr std::uint32_t kCStaticFrame = 0x656264;    // CStaticFrame
inline constexpr std::uint32_t kCStaticColorIndexedFrame = 0x6562e8;  // CStaticColorIndexedFrame
// Controls with the virtual base CScreenElement: the class's own vtable and
// the one its constructor stores in the virtual base (game/ui/controls.cpp).
inline constexpr std::uint32_t kCControl = 0x655d28;              // CControl
inline constexpr std::uint32_t kCControl_element = 0x655ca4;      // its CScreenElement part
inline constexpr std::uint32_t kCButton = 0x655f00;               // CButton
inline constexpr std::uint32_t kCButton_element = 0x655e7c;       // its CScreenElement part
inline constexpr std::uint32_t kCImageButton = 0x655f94;          // CImageButton
inline constexpr std::uint32_t kCImageButton_element = 0x655f10;  // its CScreenElement part
inline constexpr std::uint32_t kCTextButton = 0x6560c8;           // CTextButton
inline constexpr std::uint32_t kCTextButton_element = 0x656044;   // its CScreenElement part
inline constexpr std::uint32_t kCAnimatedButton = 0x656034;          // CAnimatedButton
inline constexpr std::uint32_t kCAnimatedButton_element = 0x655fb0;  // its CScreenElement part
inline constexpr std::uint32_t kCScreenGroup = 0x655b70;           // CScreenGroup
inline constexpr std::uint32_t kCScreenGroup_element = 0x655aec;   // its CScreenElement part
// CScreenGroup's members: the children vector and the three modal stacks.
inline constexpr std::uint32_t kWCValOrderedVector_CScreenElementP = 0x655b9c;  // WCValOrderedVector<CScreenElement*>
inline constexpr std::uint32_t kWCStack_CScreenElementP = 0x655b8c;  // WCStack<CScreenElement*, WCValSList<..>>
inline constexpr std::uint32_t kWCStack_bool = 0x655b7c;             // WCStack<bool, WCValSList<bool>>
inline constexpr std::uint32_t kCGroupControl = 0x655e64;           // CGroupControl
inline constexpr std::uint32_t kCGroupControl_group = 0x655e58;     // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCGroupControl_element = 0x655dd4;   // its CScreenElement part
inline constexpr std::uint32_t kCScreen = 0x655c80;                 // CScreen
inline constexpr std::uint32_t kCScreen_element = 0x655bfc;         // its CScreenElement part
inline constexpr std::uint32_t kWCQueue_MsgConsole = 0x655c8c;      // WCQueue<MsgConsole, WCValSList<MsgConsole>> (CScreen +0x7c)
// CNetThreadBase (net/net_thread_base.cpp; the base of CNetThread and CNetBounceThread)
inline constexpr std::uint32_t kCNetThreadBase = 0x65752c;         // its own vtable (+0)
inline constexpr std::uint32_t kCNetThreadBase_sub4 = 0x657520;    // its handle part at +4
// CNetBounceThread (net/net_session_small.cpp)
inline constexpr std::uint32_t kCNetBounceThread = 0x6576d0;       // its own vtable (+0)
inline constexpr std::uint32_t kCNetBounceThread_sub4 = 0x6576c4;  // its handle part at +4
// Menus::CNetThread (net/menu_net_thread.cpp)
inline constexpr std::uint32_t kMenuCNetThread = 0x6572fc;         // its own vtable (+0)
inline constexpr std::uint32_t kMenuCNetThread_sub4 = 0x6572f0;    // its handle part at +4
inline constexpr std::uint32_t kWaitableValListBase_Menu = 0x657354;  // its bag's list as the base (~CNetThread)
// Lobby::*
inline constexpr std::uint32_t kCMemoryBlock = 0x65d4f4;    // Lobby::CMemoryBlock
inline constexpr std::uint32_t kCLMMessageBlock = 0x65d4fc;  // Lobby::CLMMessageBlock
inline constexpr std::uint32_t kCLMGeneric = 0x65d52c;      // Lobby::CLMGeneric
inline constexpr std::uint32_t kCLMMessageId = 0x65d534;               // Lobby::CLMMessageId
inline constexpr std::uint32_t kCLMAcknowledgeMessages = 0x65d53c;     // Lobby::CLMAcknowledgeMessages
inline constexpr std::uint32_t kCLMMinMissingAcknowledge = 0x65d544;   // Lobby::CLMMinMissingAcknowledge
inline constexpr std::uint32_t kCLMCloseConnection = 0x65d54c;         // Lobby::CLMCloseConnection
inline constexpr std::uint32_t kCLMOpenConnection = 0x65d554;          // Lobby::CLMOpenConnection
inline constexpr std::uint32_t kCLMAdjustConnectionTimeout = 0x65d55c;  // Lobby::CLMAdjustConnectionTimeout
inline constexpr std::uint32_t kCPlayerIndex = 0x65d5ec;    // Lobby::priv::CPlayerIndex
inline constexpr std::uint32_t kCDataError = 0x65d4b8;      // Lobby::priv::CDataError
inline constexpr std::uint32_t kCSyncError = 0x65d4cc;      // Lobby::priv::CSyncError
// Network helper types (net/net_help_types.cpp)
inline constexpr std::uint32_t kCLMPlayerdata = 0x658568;   // Dirk::priv::CLMPlayerdata
inline constexpr std::uint32_t kCRequestType = 0x658570;    // CRequestType
inline constexpr std::uint32_t kCEventFile = 0x658578;      // CEventFile
inline constexpr std::uint32_t kCReparseError = 0x65d4e0;   // Lobby::priv::CReparseError
// Lobby::CLM* messages of Dirk\Lobby.cpp (net/lobby_messages.cpp, wip/lobby-r14)
inline constexpr std::uint32_t kCLMLogon = 0x65d308;                  // Lobby::CLMLogon
inline constexpr std::uint32_t kCLMResult = 0x65d310;                 // Lobby::CLMResult
inline constexpr std::uint32_t kCLMLogout = 0x65d318;                 // Lobby::CLMLogout
inline constexpr std::uint32_t kCLMChatMessage2 = 0x65d320;           // Lobby::CLMChatMessage2
inline constexpr std::uint32_t kCLMChatCommand = 0x65d328;            // Lobby::CLMChatCommand
inline constexpr std::uint32_t kCLMRemoveGroupFromGroup = 0x65d340;   // Lobby::CLMRemoveGroupFromGroup
inline constexpr std::uint32_t kCLMRemovePlayerFromGroup = 0x65d350;  // Lobby::CLMRemovePlayerFromGroup
inline constexpr std::uint32_t kCLMCheckFileVersion = 0x65d358;       // Lobby::CLMCheckFileVersion
inline constexpr std::uint32_t kCLMGetTextMessage = 0x65d360;         // Lobby::CLMGetTextMessage
inline constexpr std::uint32_t kCLMGetImageList = 0x65d370;           // Lobby::CLMGetImageList
inline constexpr std::uint32_t kCLMAddGroupToGroup = 0x65d330;        // Lobby::CLMAddGroupToGroup (wip/lobby-r15)
inline constexpr std::uint32_t kCLMAddGroupToGroup2 = 0x65d338;       // Lobby::CLMAddGroupToGroup2
inline constexpr std::uint32_t kCLMAddPlayerToGroup = 0x65d348;       // Lobby::CLMAddPlayerToGroup
inline constexpr std::uint32_t kCLMUpdateGroup = 0x65d368;            // Lobby::CLMUpdateGroup
inline constexpr std::uint32_t kCSocketError = 0x65d390;              // Lobby::CSocketError (net/lobby_socket_error.cpp)
inline constexpr std::uint32_t kCUDPSession = 0x65d3a4;              // Lobby::CUDPSession (net/lobby_udp_session.cpp)
inline constexpr std::uint32_t kWCPtrSortedVector_CSocketAddress = 0x65d3b0;  // WCPtrSortedVector<Lobby::CSocketAddress>
inline constexpr std::uint32_t kCAddress = 0x65d388;                  // Lobby::CAddress (net/lobby_socket_address.cpp)
inline constexpr std::uint32_t kCSocketAddress = 0x65d380;            // Lobby::CSocketAddress
inline constexpr std::uint32_t kCSiedlerMainWindow = 0x657238;            // CSiedlerMainWindow
inline constexpr std::uint32_t kWCValSkipListDict_IntHICON = 0x6572b8;    // WCValSkipListDict<int, HICON__*>
// Menus::priv lobby screens (ui/lobby_dialog_destructors.cpp)
inline constexpr std::uint32_t kCLMGameDescription = 0x65718c;            // Menus::priv::CLMGameDescription
inline constexpr std::uint32_t kCLobbyManager = 0x657194;                 // Menus::priv::CLobbyManager
inline constexpr std::uint32_t kCDownloadDialog = 0x656e98;               // Menus::priv::CDownloadDialog
inline constexpr std::uint32_t kCDownloadDialog_ScreenGroup = 0x656e8c;   // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCDownloadDialog_ScreenElement = 0x656e08; // its virtual base CScreenElement
// LobbyClient::* (net/lobby_client_layout.h)
inline constexpr std::uint32_t kCChatMessage = 0x657184;          // LobbyClient::CChatMessage
inline constexpr std::uint32_t kCPrivateChat = 0x65d27c;          // LobbyClient::CPrivateChat
inline constexpr std::uint32_t kLobbyClientCPlayer = 0x65d230;    // LobbyClient::CPlayer
inline constexpr std::uint32_t kLobbyClientCGroup = 0x65d238;     // LobbyClient::CGroup
inline constexpr std::uint32_t kCLMGetLobbyServerList = 0x65d300;  // Lobby::CLMGetLobbyServerList
// Computer players (Rainer\*)
inline constexpr std::uint32_t kCComputerPlayer = 0x65a530;  // CComputerPlayer
inline constexpr std::uint32_t kBlackBoardNote = 0x65a56c;    // BLACK_BOARD_NOTE
inline constexpr std::uint32_t kBlackBoardAgent = 0x65a828;   // BLACK_BOARD_AGENT (the base class)
inline constexpr std::uint32_t kDoBuildHouseNote = 0x65a584;  // T_DO_BUILD_HOUSE_NOTE
inline constexpr std::uint32_t kHouseRequestNote = 0x65a558;        // HOUSE_REQUEST_NOTE
inline constexpr std::uint32_t kHouseGroundRequestNote = 0x65a598;  // HOUSE_GROUND_REQUEST_NOTE
inline constexpr std::uint32_t kLocalWareRequestNote = 0x65a5ac;    // LOCAL_WARE_REQUEST_NOTE
// The agents (made by AI::CreateAgent 0x56f6d0; kinds in ai::AgentKind).
inline constexpr std::uint32_t kLocalWareRequestAgent = 0x65a7f0;    // LOCAL_WARE_REQUEST_AGENT (kind 0)
inline constexpr std::uint32_t kHouseGroundRequestAgent = 0x65a7b8;  // HOUSE_GROUND_REQUEST_AGENT (1)
inline constexpr std::uint32_t kHouseRequestAgent = 0x65a780;        // HOUSE_REQUEST_AGENT (2)
inline constexpr std::uint32_t kGlobalExpandEmpireAgent = 0x65a748;  // GLOBAL_EXPAND_EMPIRE_AGENT (3)
inline constexpr std::uint32_t kDoBuildHouseAgent = 0x65a710;        // T_DO_BUILD_HOUSE_AGENT (4)
inline constexpr std::uint32_t kComputerPlayerAgent = 0x65a6d8;      // COMPUTER_PLAYER_AGENT (5)
inline constexpr std::uint32_t kMapWorkerAgent = 0x65a6a0;           // T_MAP_WORKER_AGENT (6)
inline constexpr std::uint32_t kAttackAgent = 0x65a668;              // T_ATTACK_AGENT (7)
inline constexpr std::uint32_t kEconomyAgent = 0x65a630;             // T_ECONOMY_AGENT (8)
inline constexpr std::uint32_t kSafetyAgent = 0x65a5f8;              // T_SAFETY_AGENT (9)
inline constexpr std::uint32_t kCentrumCheckAgent = 0x65a5c0;        // CCentrumCheckAgent (10)
// Watcom container library
inline constexpr std::uint32_t kWCExcept = 0x655438;                    // WCExcept (base of the containers)
inline constexpr std::uint32_t kWCIsvListBase = 0x655fa4;               // WCIsvListBase
inline constexpr std::uint32_t kWCIterExcept = 0x656a38;                // WCIterExcept (base of the iterators)
inline constexpr std::uint32_t kStringDictIter = 0x658118;              // WCValSkipListDictIter<int, String>
inline constexpr std::uint32_t kWCIsvSListBase_CScreenElementP = 0x655bc4;  // WCIsvSListBase<WCNIsvSLink<CScreenElement*>>
inline constexpr std::uint32_t kWCIsvSListBase_bool = 0x655be0;            // WCIsvSListBase<WCNIsvSLink<bool>>
inline constexpr std::uint32_t kWCValListBase_bool = 0x655bec;             // WCValListBase<bool, WCIsvSListBase<..>, ..>
inline constexpr std::uint32_t kWCValListBase_CScreenElementP = 0x655bd0;  // WCValListBase<CScreenElement*, ..>
inline constexpr std::uint32_t kWCValListBase_MsgConsole = 0x656a4c;      // WCValListBase<MsgConsole, ..> (CScreen's messages)
inline constexpr std::uint32_t kWCIsvSListBase_MsgConsole = 0x656a40;     // WCIsvSListBase<WCNIsvSLink<MsgConsole>>
// WCSkipListIterBase<WCSkipListDictKeyVal<K, V>> (watcom/list_iterators.cpp)
inline constexpr std::uint32_t kWCSkipListIterBase_CExecuteTypes = 0x65778c;  // <unsigned long, WCPtrSortedVector<CExecuteType>>
inline constexpr std::uint32_t kWCSkipListIterBase_CSyncInfo = 0x657794;      // <unsigned long, CNetSession::CSyncInfo>
inline constexpr std::uint32_t kWCSkipListIterBase_IntString = 0x65854c;      // <int, String>
inline constexpr std::uint32_t kWCBareVectorBase_int = 0x655a5c;        // WCBareVectorBase<int>
inline constexpr std::uint32_t kWCVectorBase_int = 0x6559f8;            // WCVectorBase<int>
inline constexpr std::uint32_t kWCBareVectorBase_uint = 0x657158;       // WCBareVectorBase<unsigned int>
inline constexpr std::uint32_t kWCBareVectorBase_ushort = 0x657404;     // WCBareVectorBase<unsigned short>
inline constexpr std::uint32_t kWCValOrderedVector_ushort = 0x657410;  // WCValOrderedVector<unsigned short>
// More WCBareVectorBase<T> instantiations (watcom/bare_vectors.cpp)
inline constexpr std::uint32_t kWCBareVectorBase_voidp = 0x657440;            // WCBareVectorBase<void*>
inline constexpr std::uint32_t kWCBareVectorBase_HFONT = 0x656a14;            // WCBareVectorBase<HFONT__*>
inline constexpr std::uint32_t kWCBareVectorBase_CScreenElementP = 0x655bb8;  // WCBareVectorBase<CScreenElement*>
inline constexpr std::uint32_t kWCBareVectorBase_CColumn = 0x656a20;          // WCBareVectorBase<CListView::CColumn>
inline constexpr std::uint32_t kWCBareVectorBase_CLine = 0x656a2c;            // WCBareVectorBase<CListView::CLine>
inline constexpr std::uint32_t kWCBareVectorBase_CStatusMessage = 0x65702c;   // <LobbyClient::CStatusMessage>
inline constexpr std::uint32_t kWCBareVectorBase_ulong = 0x6576a0;            // WCBareVectorBase<unsigned long>
inline constexpr std::uint32_t kWCBareVectorBase_long = 0x65852c;             // WCBareVectorBase<long>
inline constexpr std::uint32_t kWCBareVectorBase_GameChunkDescription = 0x657e80;
inline constexpr std::uint32_t kWCBareVectorBase_String = 0x655454;           // WCBareVectorBase<String>
inline constexpr std::uint32_t kWCValOrderedVector_String = 0x655440;         // WCValOrderedVector<String>
inline constexpr std::uint32_t kWCBareVectorBase_CPlayer = 0x655a50;          // WCBareVectorBase<Dirk::CPlayer>
inline constexpr std::uint32_t kWCBareVectorBase_CTeam = 0x6559d8;            // WCBareVectorBase<Dirk::CTeam>
inline constexpr std::uint32_t kWCBareVectorBase_CChatMessage = 0x657164;     // <LobbyClient::CChatMessage>
inline constexpr std::uint32_t kWCBareVectorBase_CGroup = 0x657094;           // <LobbyClient::CGroup>
inline constexpr std::uint32_t kWCBareVectorBase_CConnectionShortcut = 0x657364;  // <DirectX::CConnectionShortcut>
inline constexpr std::uint32_t kWCBareVectorBase_CRunningSession = 0x65739c;  // <DirectX::CRunningSession>
// The classes the (capacity, grow) constructors end with.
inline constexpr std::uint32_t kWCOrderedVectorBase_int = 0x656b98;           // WCOrderedVectorBase<int>
inline constexpr std::uint32_t kWCVectorBase_uint = 0x657170;                 // WCVectorBase<unsigned int>
inline constexpr std::uint32_t kWCSortedVectorBase_voidp = 0x6573d4;          // WCSortedVectorBase<void*>
inline constexpr std::uint32_t kWCSortedVectorBase_CRunningSession = 0x6573ec;  // WCSortedVectorBase<DirectX::CRunningSession>
inline constexpr std::uint32_t kWCOrderedVectorBase_uint = 0x6574bc;          // WCOrderedVectorBase<unsigned int>
inline constexpr std::uint32_t kWCSortedVectorBase_ulong = 0x65776c;          // WCSortedVectorBase<unsigned long>
inline constexpr std::uint32_t kWCOrderedVectorBase_voidp = 0x65779c;         // WCOrderedVectorBase<void*>
inline constexpr std::uint32_t kWCPtrSortedVector_CExecuteType = 0x657670;    // WCPtrSortedVector<CExecuteType>
inline constexpr std::uint32_t kWCVectorBase_ulong = 0x65765c;                // WCVectorBase<unsigned long>
inline constexpr std::uint32_t kWCVectorBase_CChatMessage = 0x657108;         // WCVectorBase<LobbyClient::CChatMessage>
inline constexpr std::uint32_t kWCOrderedVectorBase_CChatMessage = 0x65711c;  // <LobbyClient::CChatMessage>
inline constexpr std::uint32_t kWCValOrderedVector_CChatMessage = 0x657144;   // <LobbyClient::CChatMessage>
inline constexpr std::uint32_t kWCSortedVectorBase_CGroup = 0x6570b0;         // <LobbyClient::CGroup>
inline constexpr std::uint32_t kWCVectorBase_CGroup = 0x6571d0;               // WCVectorBase<LobbyClient::CGroup>
inline constexpr std::uint32_t kWCOrderedVectorBase_String = 0x657130;        // WCOrderedVectorBase<String>
inline constexpr std::uint32_t kWCVectorBase_CConnectionShortcut = 0x6574e4;  // <DirectX::CConnectionShortcut>
inline constexpr std::uint32_t kWCVectorBase_CRunningSession = 0x657370;      // <DirectX::CRunningSession>
// Dirk::CTeam's members (game/ui/game_teams.cpp)
inline constexpr std::uint32_t kWCValSortedVector_int = 0x655a0c;             // WCValSortedVector<int> (+8)
inline constexpr std::uint32_t kWCValOrderedVector_CPlayer = 0x656b6c;        // WCValOrderedVector<Dirk::CPlayer> (+0x24)
// wip/watcom-r6: more Watcom instantiations (watcom/*.cpp, msvc6/deleting_destructors.cpp)
inline constexpr std::uint32_t kWCBareVectorBase_CGamePlayerStatus = 0x65a194;  // <Lobby::CGamePlayerStatus>
inline constexpr std::uint32_t kWCValSortedVector_CGamePlayerStatus = 0x65a17c;  // <Lobby::CGamePlayerStatus> (b2-part2)
inline constexpr std::uint32_t kWCBareVectorBase_CDisplayMode = 0x65cb30;       // <DirectX::CDisplayMode>
inline constexpr std::uint32_t kWCBareVectorBase_LobbyPlayer = 0x657070;        // <LobbyClient::CPlayer>
inline constexpr std::uint32_t kWCBareVectorBase_CLMGeneric = 0x65d5e0;         // <Lobby::CLMGeneric>
inline constexpr std::uint32_t kWCBareVectorBase_CPrivateChat = 0x65704c;       // <LobbyClient::CPrivateChat>
inline constexpr std::uint32_t kWCBareVectorBase_CLobbyServer = 0x65d2e0;       // <LobbyClient::priv::CLobbyServer>
inline constexpr std::uint32_t kWCBareVectorBase_CServerData = 0x65d2b8;        // <Lobby::CLMLobbyServerList::CServerData>
inline constexpr std::uint32_t kWCSortedVectorBase_int = 0x655a38;              // WCSortedVectorBase<int>
inline constexpr std::uint32_t kWCValOrderedVector_HFONT = 0x656a00;            // WCValOrderedVector<HFONT__*>
inline constexpr std::uint32_t kWCVectorBase_voidp = 0x6573a8;                  // WCVectorBase<void*>
inline constexpr std::uint32_t kWCOrderedVectorBase_long = 0x658538;            // WCOrderedVectorBase<long>
inline constexpr std::uint32_t kWCSortedVectorBase_uint = 0x65d1b0;             // WCSortedVectorBase<unsigned int>
inline constexpr std::uint32_t kWCVectorBase_String = 0x655a24;                 // WCVectorBase<String>
inline constexpr std::uint32_t kWCVectorBase_CColumn = 0x65690c;                // WCVectorBase<CListView::CColumn>
inline constexpr std::uint32_t kWCVectorBase_CLine = 0x656920;                  // WCVectorBase<CListView::CLine>
inline constexpr std::uint32_t kWCSortedVectorBase_String = 0x656d2c;           // WCSortedVectorBase<String>
inline constexpr std::uint32_t kWCSortedVectorBase_CLobbyServer = 0x65d1ec;     // <LobbyClient::priv::CLobbyServer>
inline constexpr std::uint32_t kWCVectorBase_CLobbyServer = 0x65d1d8;           // <LobbyClient::priv::CLobbyServer>
inline constexpr std::uint32_t kWCVectorBase_CServerData = 0x65d2ec;            // <Lobby::CLMLobbyServerList::CServerData>
inline constexpr std::uint32_t kWCOrderedVectorBase_CServerData = 0x65d3d0;     // <Lobby::CLMLobbyServerList::CServerData>
// WCSkipListBase<WCSkipListDictKeyVal<K, V>> and WCValSkipListDict<K, V>
inline constexpr std::uint32_t kWCSkipListBase_IntScreenElement = 0x656934;     // <int, CScreenElement*>
inline constexpr std::uint32_t kWCSkipListBase_UIntString = 0x657200;           // <unsigned int, String>
inline constexpr std::uint32_t kWCSkipListBase_UIntStringVector = 0x65721c;     // <unsigned int, WCValOrderedVector<String>>
inline constexpr std::uint32_t kWCSkipListBase_IntHICON = 0x6572d4;             // <int, HICON__*>
inline constexpr std::uint32_t kWCSkipListBase_ULongExecuteTypes = 0x6575f4;    // <unsigned long, WCPtrSortedVector<CExecuteType>>
inline constexpr std::uint32_t kWCSkipListBase_ULongSyncInfo = 0x657750;        // <unsigned long, CNetSession::CSyncInfo>
inline constexpr std::uint32_t kWCSkipListBase_IntString = 0x6580d4;            // <int, String>
inline constexpr std::uint32_t kWCSkipListBase_IntHFONT = 0x658814;             // <int, HFONT__*>
inline constexpr std::uint32_t kWCSkipListBase_UIntMessageBlock = 0x65d588;     // <unsigned int, Lobby::CLMMessageBlock>
inline constexpr std::uint32_t kWCSkipListBase_HWNDCDAudio = 0x65d968;          // <HWND__*, Win32::CCDAudio*>
inline constexpr std::uint32_t kWCValSkipListDict_UIntMessageBlock = 0x65d56c;  // WCValSkipListDict<unsigned int, Lobby::CLMMessageBlock>
// WCValListBase<T, WCIsvSListBase<WCNIsvSLink<T>>, ...> and its WCIsvSListBase
inline constexpr std::uint32_t kWCValListBase_CGameThreadP = 0x65c928;
inline constexpr std::uint32_t kWCValListBase_CSurfaceP = 0x65caf8;
inline constexpr std::uint32_t kWCValListBase_CPaletteP = 0x65cb14;
inline constexpr std::uint32_t kWCValListBase_CStatusMessage = 0x65d2d0;
inline constexpr std::uint32_t kWCIsvSListBase_CGameThreadP = 0x65c91c;
inline constexpr std::uint32_t kWCIsvSListBase_CSurfaceP = 0x65cb54;
inline constexpr std::uint32_t kWCIsvSListBase_CPaletteP = 0x65cb08;
inline constexpr std::uint32_t kWCIsvSListBase_CStatusMessage = 0x65d2c4;
// iterators
inline constexpr std::uint32_t kWCPtrSListIter_CWin32Waitable = 0x657464;       // WCPtrSListIter<Win32::CWin32Waitable>
inline constexpr std::uint32_t kWCValListIterBase_CGameThreadP = 0x65cb60;      // WCValListIterBase<CGameThread*, WCPtrSList<..>, ..>
inline constexpr std::uint32_t kWCSkipListIterBase_UIntMessageBlock = 0x65d61c;  // <unsigned int, Lobby::CLMMessageBlock>
inline constexpr std::uint32_t kWCBareVectorBase_CImageDescription = 0x65d2a0;  // <Lobby::CImageDescription>
inline constexpr std::uint32_t kWCBareVectorBase_CSocketAddress = 0x65d2ac;     // <Lobby::CSocketAddress>
inline constexpr std::uint32_t kWCBareVectorBase_CDirectDrawDevice = 0x65cb24;  // <DirectX::CDirectDrawDevice>
inline constexpr std::uint32_t kWCVectorBase_CDirectDrawDevice = 0x65cb88;      // WCVectorBase<DirectX::CDirectDrawDevice> (wip/cursor-r7)
inline constexpr std::uint32_t kWCVectorBase_CDisplayMode = 0x65cb9c;           // WCVectorBase<DirectX::CDisplayMode> (wip/cursor-r7)
inline constexpr std::uint32_t kWCValSkipListDict_UIntString = 0x65719c;        // WCValSkipListDict<unsigned int, String>
inline constexpr std::uint32_t kWCValSkipListDict_IntString = 0x6580b8;         // WCValSkipListDict<int, String>
inline constexpr std::uint32_t kWCValSkipListDict_UIntStringVector = 0x6571e4;  // <unsigned int, WCValOrderedVector<String>>
inline constexpr std::uint32_t kWCValSkipListDict_ULongExecuteTypes = 0x6575d8;  // <unsigned long, WCPtrSortedVector<CExecuteType>>
inline constexpr std::uint32_t kWCValSortedVector_uint = 0x6571b8;             // WCValSortedVector<unsigned int>
inline constexpr std::uint32_t kWCVectorBase_LobbyPlayer = 0x65d254;           // WCVectorBase<LobbyClient::CPlayer>
inline constexpr std::uint32_t kWCBareVectorBase_CLMMessageBlock = 0x65d5b8;    // <Lobby::CLMMessageBlock>
inline constexpr std::uint32_t kWCOrderedVectorBase_CLMMessageBlock = 0x65d624;  // <Lobby::CLMMessageBlock>
inline constexpr std::uint32_t kWCValOrderedVector_CLMMessageBlock = 0x65d5c4;  // WCValOrderedVector<Lobby::CLMMessageBlock> (r20-part5)
inline constexpr std::uint32_t kWCOrderedVectorBase_CLMGeneric = 0x65d504;      // <Lobby::CLMGeneric>
inline constexpr std::uint32_t kWCVectorBase_CLMGeneric = 0x65d5a4;             // <Lobby::CLMGeneric>
inline constexpr std::uint32_t kWCVectorBase_CSocketAddress = 0x65d28c;         // <Lobby::CSocketAddress>
inline constexpr std::uint32_t kWCVectorBase_CImageDescription = 0x65d268;      // <Lobby::CImageDescription>
inline constexpr std::uint32_t kWCBareVectorBase_LobbyPlayerIndex = 0x65d610;   // <Lobby::priv::CPlayerIndex>
inline constexpr std::uint32_t kWCBareVectorBase_NetPlayerIndex = 0x65cd0c;     // <DirectX::CGameNetSession::CPlayerIndex>
inline constexpr std::uint32_t kWCSkipNonTempBase = 0x65d638;                 // WCSkipNonTempBase (the skip lists' base)
inline constexpr std::uint32_t kWCValSkipListDict_HWNDCDAudio = 0x65d94c;      // WCValSkipListDict<HWND__*, Win32::CCDAudio*>
inline constexpr std::uint32_t kWCPtrListBase_CWin32Waitable = 0x657454;       // WCPtrListBase<Win32::CWin32Waitable, WCValSList<..*>>
inline constexpr std::uint32_t kWCValSList_CPaletteP = 0x65cb78;               // WCValSList<DirectX::CPalette*>
inline constexpr std::uint32_t kWCValSList_CSurfaceP = 0x65cb68;               // WCValSList<DirectX::CSurface*>
// session 58 (wip/framework-errors): the framework's other exceptions
inline constexpr std::uint32_t kCHResult = 0x65d8e0;      // Win32::CHResult
inline constexpr std::uint32_t kCMCIException = 0x65d908;  // Win32::CMCIException
inline constexpr std::uint32_t kCMMException = 0x65d8f4;   // Win32::CMMException
inline constexpr std::uint32_t kCTimeout = 0x65d930;       // Win32::CTimeout
// Standard library
inline constexpr std::uint32_t kStdLogicError = 0x65a548;  // std::logic_error
inline constexpr std::uint32_t kStdOutOfRange = 0x65a538;  // std::out_of_range
inline constexpr std::uint32_t kStdLengthError = 0x65db54;  // std::length_error (libs-r11)
inline constexpr std::uint32_t kCrtException = 0x65de1c;  // the C runtime's exception (libs-r11)
inline constexpr std::uint32_t kNonRttiObject = 0x65dbf4;  // __non_rtti_object (libs-r11)
inline constexpr std::uint32_t kBadCast = 0x65dc80;        // bad_cast (libs-r11)
inline constexpr std::uint32_t kBadTypeid = 0x65dc00;      // bad_typeid (libs-r12)
inline constexpr std::uint32_t kTypeInfo = 0x65db8c;       // type_info (host: msvc6/host_crt_eh.cpp)
// ---- wip/ddraw-render: DirectDraw wrappers (Ddraw.cpp). The classes with
// a virtual CSurface base have a vbtable per part and their own vtable in
// the CSurface part.
inline constexpr std::uint32_t kCDirectDraw = 0x65cd80;             // DirectX::CDirectDraw
inline constexpr std::uint32_t kCFlipSurface_vbtable = 0x65cdc4;     // DirectX::CFlipSurface
inline constexpr std::uint32_t kCFlipSurface_base = 0x65cdb8;        // its CSurface part
inline constexpr std::uint32_t kCPrimarySurface_vbtable = 0x65cddc;  // DirectX::CPrimarySurface
inline constexpr std::uint32_t kCPrimarySurface_base = 0x65cdd0;     // its CSurface part
inline constexpr std::uint32_t kCPrimaryFlipSurface_vbtable = 0x65cdfc;       // DirectX::CPrimaryFlipSurface
inline constexpr std::uint32_t kCPrimaryFlipSurface_flipVbtable = 0x65cdf4;   // its CFlipSurface part
inline constexpr std::uint32_t kCPrimaryFlipSurface_base = 0x65cde8;          // its CSurface part
inline constexpr std::uint32_t kCOffscreenSurface = 0x65ce08;       // DirectX::COffscreenSurface
inline constexpr std::uint32_t kCOverlaySurface = 0x65ce18;         // DirectX::COverlaySurface
// CGameDrawer's list iterators (local objects of its surface / palette walks).
inline constexpr std::uint32_t kWCListIterBase = 0x65cb44;          // WCListIterBase (its constructor's)
inline constexpr std::uint32_t kSurfaceListIter = 0x65cb3c;         // WCPtrSListIter<DirectX::CSurface>
inline constexpr std::uint32_t kPaletteListIter = 0x65cb4c;         // WCPtrSListIter<DirectX::CPalette>
// wip/ui-gdi batch: the CScreenElement parts of two controls (an element's
// parent is such a part; CListBox::FillBackground asks for its type).
inline constexpr std::uint32_t kCDropdown_element = 0x656600;  // CDropdown's CScreenElement part (+0x66c)
inline constexpr std::uint32_t kCListBox_element = 0x6564a0;   // CListBox's CScreenElement part (+0x444)
// wip/images-r4 batch: PaintLib (src/s3re/thirdparty/paintlib.cpp).
inline constexpr std::uint32_t kCTextException = 0x65c0cc;
inline constexpr std::uint32_t kCPNGDecoder = 0x65c0fc;     // PaintLib CPNGDecoder (libs-r7)
inline constexpr std::uint32_t kCFileSource = 0x65c1a4;     // PaintLib CFileSource (libs-r7)
inline constexpr std::uint32_t kCAnyBmp = 0x65c0dc;
inline constexpr std::uint32_t kCPicDecoder = 0x65c110;
inline constexpr std::uint32_t kCBmp = 0x65c124;
inline constexpr std::uint32_t kCDataSource = 0x65c608;
// wip/console-r8: the game settings' and the configuration's vectors
inline constexpr std::uint32_t kWCValSortedVector_CTeam = 0x656b80;   // WCValSortedVector<Dirk::CTeam> (settings +0x3c)
inline constexpr std::uint32_t kWCVectorBase_CPlayer = 0x6559e4;      // WCVectorBase<Dirk::CPlayer> (~GameSettings)
// wip/drawer-r9: the DirectInput wrappers (framework/directx_input.cpp)
inline constexpr std::uint32_t kCDirectInputException = 0x65cc4c;   // DirectX::CDirectInputException
inline constexpr std::uint32_t kCDirectPlayException = 0x65ce28;    // DirectX::CDirectPlayException
inline constexpr std::uint32_t kCDirectDrawException = 0x65cd6c;    // DirectX::CDirectDrawException
inline constexpr std::uint32_t kCDirectPlay = 0x65ce3c;             // DirectX::CDirectPlay
inline constexpr std::uint32_t kCPlayer = 0x65ce44;                 // DirectX::CPlayer
inline constexpr std::uint32_t kCInternetHandle = 0x65d994;         // Win32::CInternetHandle
inline constexpr std::uint32_t kCInternetConnection = 0x65d9a0;     // Win32::CInternetConnection
inline constexpr std::uint32_t kCFTPSession = 0x65d9ac;             // Win32::CFTPSession
inline constexpr std::uint32_t kCLocalPlayer = 0x65ce70;            // DirectX::CLocalPlayer
inline constexpr std::uint32_t kCLocalPlayer_waitable = 0x65ce60;   // its Win32::CWaitable part (+0x2c)
inline constexpr std::uint32_t kCLocalPlayer_handle = 0x65ce54;     // its CWin32Handle part (+0x30)
inline constexpr std::uint32_t kCRemotePlayer = 0x65ce90;           // DirectX::CRemotePlayer
inline constexpr std::uint32_t kCDirectInputDevice_construct = 0x65cc84;  // during the constructor
inline constexpr std::uint32_t kCDirectInputDevice_waitable = 0x65cc74;   // its CWaitable part (+4)
inline constexpr std::uint32_t kCDirectInputDevice = 0x65cc6c;      // DirectX::CDirectInputDevice
inline constexpr std::uint32_t kCDirectInputDevice_handle = 0x65cc60;  // its CWin32Handle part (+8)
inline constexpr std::uint32_t kCDIMouse = 0x65cca8;                // DirectX::CDIMouse
inline constexpr std::uint32_t kCDIMouse_waitable = 0x65cc98;       // its CWaitable part (+4)
inline constexpr std::uint32_t kCDIMouse_handle = 0x65cc8c;         // its CWin32Handle part (+8)
inline constexpr std::uint32_t kCMouseSurface = 0x6574f8;           // Dirk::CMouseSurface (graphics/mouse_surface.cpp)
inline constexpr std::uint32_t kCTextSurface = 0x6587f0;            // Dirk::CTextSurface (graphics/text_surface.cpp)
inline constexpr std::uint32_t kWCValSkipListDict_IntHFONT = 0x6587f8;  // its font dictionary (+4)
// wip/listview-r10: WCValSkipListDictIter<int, CScreenElement*> (CListView::OnCellClicked's iterator)
inline constexpr std::uint32_t kListViewCellsIter = 0x656950;
// wip/listview-r10: the control constructors (ui_control_constructors.cpp).
inline constexpr std::uint32_t kCDialog = 0x6569e8;               // CDialog
inline constexpr std::uint32_t kCDialog_group = 0x6569dc;         // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCDialog_element = 0x656958;       // its CScreenElement part
inline constexpr std::uint32_t kCProgressBar = 0x6567f8;          // CProgressBar
inline constexpr std::uint32_t kCProgressBar_group = 0x6567ec;
inline constexpr std::uint32_t kCProgressBar_element = 0x656768;
inline constexpr std::uint32_t kCUpDown = 0x656748;               // CUpDown
inline constexpr std::uint32_t kCUpDown_group = 0x65673c;
inline constexpr std::uint32_t kCUpDown_element = 0x6566b8;
inline constexpr std::uint32_t kCUpDownButtonFunctor = 0x656750;  // its buttons' callback object (+0x208)
inline constexpr std::uint32_t kCListView = 0x6568a0;             // CListView
inline constexpr std::uint32_t kCListView_group = 0x656894;
inline constexpr std::uint32_t kCListView_element = 0x656810;
inline constexpr std::uint32_t kListViewColumns = 0x6568e8;       // WCValOrderedVector<CListView::CColumn> (+0xc8)
inline constexpr std::uint32_t kListViewLines = 0x6568d4;         // WCValOrderedVector<CListView::CLine> (+0xe4)
inline constexpr std::uint32_t kListViewCells = 0x6568b8;         // WCValSkipListDict<int, CScreenElement*> (+0x100)
inline constexpr std::uint32_t kListViewScrollFunctor = 0x6568b0;  // the scroll bar's callback object (+0x4b0)
inline constexpr std::uint32_t kListViewCellFunctor = 0x6568a8;    // the cells' callback object (+0x4c8)
inline constexpr std::uint32_t kCVScrollBar = 0x656480;             // CVScrollBar
inline constexpr std::uint32_t kCVScrollBar_group = 0x656474;
inline constexpr std::uint32_t kCVScrollBar_element = 0x6563f0;
inline constexpr std::uint32_t kCVScrollBarButtonFunctor = 0x656488;  // its buttons' callback object (+0x2b8)
// console-r10: Win32::CTimer (framework/win32_timer.cpp)
inline constexpr std::uint32_t kCTimer = 0x65d6e4;         // Win32::CTimer
inline constexpr std::uint32_t kCTimer_handle = 0x65d6d8;  // its CWin32Handle part (+4)
// drawer-r11: CEventQueueOverflow (logic/event_queue_overflow.cpp)
inline constexpr std::uint32_t kCEventQueueOverflow = 0x656b24;  // CEventQueueOverflow
// wip/dialog-r11: the text control constructors (ui_text_control_constructors.cpp).
inline constexpr std::uint32_t kCStaticSurface = 0x65636c;          // CStaticSurface
inline constexpr std::uint32_t kCEditControl = 0x655dbc;            // CEditControl
inline constexpr std::uint32_t kCEditControl_element = 0x655d38;    // its CScreenElement part (+0x70)
inline constexpr std::uint32_t kCTextView = 0x6565e0;               // CTextView
inline constexpr std::uint32_t kCTextView_group = 0x6565d4;         // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCTextView_element = 0x656550;       // its CScreenElement part (+0x434)
inline constexpr std::uint32_t kCTextViewScrollFunctor = 0x6565e8;  // its scroll bar's callback object (+0x3d8)
inline constexpr std::uint32_t kCListBox = 0x656530;                // CListBox
inline constexpr std::uint32_t kCListBox_group = 0x656524;          // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCListBoxScrollFunctor = 0x656538;   // its scroll bar's callback object (+0x3d8)
inline constexpr std::uint32_t kCDropdown = 0x656690;               // CDropdown
inline constexpr std::uint32_t kCDropdown_group = 0x656684;         // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCDropdownArrowFunctor = 0x6566a0;   // its arrow's callback object (+0x630)
inline constexpr std::uint32_t kCDropdownListFunctor = 0x656698;    // its list's callback object (+0x648)
inline constexpr std::uint32_t kCEventQueue = 0x656b44;             // CEventQueue (our MessageQueue)
inline constexpr std::uint32_t kCEventQueue_handle = 0x656b38;      // its CWin32Handle part (+4)
// libs-r11: the credits scroller (cpp::exo::text::_t_Scroller) and its base cmy::impuls::Taktbar
inline constexpr std::uint32_t kCreditsScroller = 0x65a8f8;
inline constexpr std::uint32_t kCmyTaktbar = 0x65a900;
// framework-r11: Win32::CFileNotFound (framework/win32_describe.cpp)
inline constexpr std::uint32_t kCFileNotFound = 0x65d8a4;  // Win32::CFileNotFound
// WCPtrSListIter<DirectX::CGameThread> (CGameApp's walks over its threads; framework/directx_game_app.cpp)
inline constexpr std::uint32_t kGameThreadListIter = 0x65c938;
// WCValListIterBase<CGameThread*>'s derived iterator (CGameApp::StopThreads)
inline constexpr std::uint32_t kGameThreadValListIter = 0x65c940;
// framework-r11: the application classes' vtables as their destructors
// store them (framework/win32_app_destructors.cpp): the primary one, the
// CThread virtual base's two (its own and its CWin32Handle part's) and the
// CMessageQueue virtual base's.
inline constexpr std::uint32_t kCGameApp = 0x65c8c0;              // DirectX::CGameApp
inline constexpr std::uint32_t kCGameApp_thread = 0x65c898;
inline constexpr std::uint32_t kCGameApp_handle = 0x65c88c;
inline constexpr std::uint32_t kCGameApp_queue = 0x65c87c;
inline constexpr std::uint32_t kCGameAppDraw = 0x65c98c;          // DirectX::CGameAppDraw
inline constexpr std::uint32_t kCGameAppDraw_thread = 0x65c964;
inline constexpr std::uint32_t kCGameAppDraw_handle = 0x65c958;
inline constexpr std::uint32_t kCGameAppDraw_queue = 0x65c948;
inline constexpr std::uint32_t kCMessagedThread_thread = 0x65d7b8;  // Win32::CMessagedThread
inline constexpr std::uint32_t kCMessagedThread_handle = 0x65d7ac;
inline constexpr std::uint32_t kCMessagedThread_queue = 0x65d79c;
inline constexpr std::uint32_t kCWindowedApp = 0x65d830;          // Win32::CWindowedApp
inline constexpr std::uint32_t kCWindowedApp_thread = 0x65d808;
inline constexpr std::uint32_t kCWindowedApp_handle = 0x65d7fc;
inline constexpr std::uint32_t kCWindowedApp_queue = 0x65d7ec;
// CWin32WaitableBag<DirectX::CGameThread> and its WCPtrSList<CGameThread>
inline constexpr std::uint32_t kGameThreadBag = 0x65c8ec;
inline constexpr std::uint32_t kGameThreadPtrSList = 0x65c8dc;
inline constexpr std::uint32_t kGameThreadBagList = 0x65c8f4;  // the bag's list as CGameApp's constructor first stores it
inline constexpr std::uint32_t kDirectXCApplication = 0x65cc08;  // DirectX::CApplication
inline constexpr std::uint32_t kDirectXCApplication_thread = 0x65cbe0;
inline constexpr std::uint32_t kDirectXCApplication_handle = 0x65cbd4;
inline constexpr std::uint32_t kDirectXCApplication_queue = 0x65cbc4;
// framework-r12: Win32::CStructuredException (framework/win32_structured_exception.cpp)
inline constexpr std::uint32_t kCStructuredException = 0x65d738;  // Win32::CStructuredException
// session-r15: DirectX\netsession.cpp (framework/directx_netsession*.cpp)
inline constexpr std::uint32_t kCConnectionShortcut = 0x65ccb0;     // DirectX::CConnectionShortcut
inline constexpr std::uint32_t kCTCPConnectionShortcut = 0x65ccb8;  // DirectX::CTCPConnectionShortcut
inline constexpr std::uint32_t kCGameNetSession = 0x65ccc0;         // DirectX::CGameNetSession
inline constexpr std::uint32_t kNetPlayerIndexVector = 0x65ccf4;    // WCValSortedVector<CGameNetSession::CPlayerIndex>
inline constexpr std::uint32_t kConnectionShortcutVector = 0x6574d0;  // WCValOrderedVector<CConnectionShortcut>
inline constexpr std::uint32_t kCGameLocalPlayer = 0x65cd34;           // DirectX::CGameLocalPlayer
inline constexpr std::uint32_t kCGameLocalPlayer_waitable = 0x65cd24;  // its Win32::CWaitable part (+0x2c)
inline constexpr std::uint32_t kCGameLocalPlayer_handle = 0x65cd18;    // its CWin32Handle part (+0x30)
inline constexpr std::uint32_t kCGameRemotePlayer = 0x65cd58;          // DirectX::CGameRemotePlayer
// lobbyclient-r15: LobbyClient::priv::CHelperThread's virtual bases (net/lobby_helper_thread_lifetime.cpp)
inline constexpr std::uint32_t kCHelperThreadThreadBase = 0x65cfe8;   // at its CThread base
inline constexpr std::uint32_t kCHelperThreadThreadBase2 = 0x65cfdc;  // 4 bytes after it
inline constexpr std::uint32_t kCHelperThreadQueueBase = 0x65cfcc;    // at its CMessageQueue base
// lobbyclient-r15: LobbyClient::priv::CLobbySession and its members (net/lobby_session_lifetime.cpp)
inline constexpr std::uint32_t kCLobbySession = 0x65d0c4;                     // LobbyClient::priv::CLobbySession
inline constexpr std::uint32_t kCLobbySession_messageHandler = 0x65d01c;      // its Lobby::CLMMessageHandler base (+0x48)
inline constexpr std::uint32_t kCLMMessageHandler = 0x65d108;                 // Lobby::CLMMessageHandler
inline constexpr std::uint32_t kWCValSList_CStatusMessage = 0x65d1c8;         // WCValSList<LobbyClient::CStatusMessage>
inline constexpr std::uint32_t kWCQueue_CStatusMessage = 0x65d0d0;            // WCQueue<CStatusMessage, WCValSList<...>>
inline constexpr std::uint32_t kWCOrderedVectorBase_CPrivateChat = 0x6570e0;  // WCOrderedVectorBase<CPrivateChat>
inline constexpr std::uint32_t kWCValOrderedVector_CPrivateChat = 0x657038;   // WCValOrderedVector<CPrivateChat>
inline constexpr std::uint32_t kWCValSortedVector_CGroup = 0x65707c;          // WCValSortedVector<LobbyClient::CGroup>
inline constexpr std::uint32_t kWCValOrderedVector_CSocketAddress = 0x65d0f4; // WCValOrderedVector<Lobby::CSocketAddress>
inline constexpr std::uint32_t kWCValOrderedVector_CServerData = 0x65d0e0;    // WCValOrderedVector<CLMLobbyServerList::CServerData>
inline constexpr std::uint32_t kWCValSortedVector_String = 0x656d04;          // WCValSortedVector<String>
inline constexpr std::uint32_t kWCValOrderedVector_long = 0x65800c;          // WCValOrderedVector<long> (b3-part9)
inline constexpr std::uint32_t kCLobbyClientError = 0x65d21c;                 // LobbyClient::CLobbyClientError
// lobbyclient-r16: LobbyClient::CGroup's vector members (net/lobby_group.cpp)
inline constexpr std::uint32_t kWCValSortedVector_LobbyPlayer = 0x657058;          // WCValSortedVector<LobbyClient::CPlayer>
inline constexpr std::uint32_t kWCValOrderedVector_CImageDescription = 0x65d240;  // WCValOrderedVector<Lobby::CImageDescription>
// session-r16: the lobby protocol (net/protocol_player_state.cpp)
inline constexpr std::uint32_t kWCValSkipListDictIter_MessageBlock = 0x65d5d8;  // WCValSkipListDictIter<unsigned int, Lobby::CLMMessageBlock>
// lobby-r16: Dirk\Lobby.cpp's game status message and message readers
inline constexpr std::uint32_t kCLMGameStatus = 0x65d378;  // Lobby::CLMGameStatus (net/lobby_messages.cpp)
// session-r17: the lobby protocol's constructors (net/protocol_lifetime.cpp)
inline constexpr std::uint32_t kCPlayerProtocol = 0x65d564;  // Lobby::priv::CPlayerProtocol
inline constexpr std::uint32_t kCLobbyProtocol = 0x65d5f4;   // Lobby::CLobbyProtocol
inline constexpr std::uint32_t kWCValOrderedVector_CLMGeneric = 0x65d518;        // WCValOrderedVector<Lobby::CLMGeneric>
inline constexpr std::uint32_t kWCValOrderedVector_LobbyPlayerIndex = 0x65d5fc;  // WCValOrderedVector<Lobby::priv::CPlayerIndex>
// netb-r17: CNetSession and its sync dictionary (net/net_session_lifetime.cpp)
inline constexpr std::uint32_t kCNetSession = 0x657700;                       // CNetSession
inline constexpr std::uint32_t kWCValSkipListDict_ULongSyncInfo = 0x657734;  // WCValSkipListDict<unsigned long, CNetSession::CSyncInfo>
// netb-r17: CNetThread and its command vectors (net/net_thread_construct.cpp)
inline constexpr std::uint32_t kCNetThread = 0x657568;                           // CNetThread
inline constexpr std::uint32_t kCNetThread_sub4 = 0x65755c;                      // its handle part at +4
inline constexpr std::uint32_t kWCPtrOrderedVector_CRequestType = 0x6575c4;      // WCPtrOrderedVector<CRequestType>
inline constexpr std::uint32_t kWCPtrSortedVector_CAnnounceType = 0x6575ac;      // WCPtrSortedVector<CAnnounceType>
inline constexpr std::uint32_t kWCPtrOrderedVector_CAcknowledgeType = 0x657598;  // WCPtrOrderedVector<CAcknowledgeType>
inline constexpr std::uint32_t kWCPtrVectorBase_CAcknowledgeType = 0x657628;     // WCPtrVectorBase<CAcknowledgeType, WCOrderedVectorBase<void*>>
inline constexpr std::uint32_t kWCPtrVectorBase_CAnnounceType = 0x657610;        // WCPtrVectorBase<CAnnounceType, WCSortedVectorBase<void*>>
inline constexpr std::uint32_t kWCPtrVectorBase_CExecuteType = 0x65763c;         // WCPtrVectorBase<CExecuteType, WCSortedVectorBase<void*>>
inline constexpr std::uint32_t kWCValSkipListDictIter_ULongExecuteTypes = 0x657654;  // WCValSkipListDictIter<unsigned long, WCPtrSortedVector<CExecuteType>>
// lobby-r17: LobbyClient::CLobbyClient's constructor (net/lobby_client_construct.cpp)
inline constexpr std::uint32_t kCLobbyClient = 0x65d284;                       // LobbyClient::CLobbyClient
inline constexpr std::uint32_t kWCValSortedVector_CLobbyServer = 0x65d204;     // WCValSortedVector<LobbyClient::priv::CLobbyServer>

// r18-part5: CDirectPlay::EnumSessions 0x5bbd60 (its temporary and its result).
inline constexpr std::uint32_t kWCValSortedVector_CRunningSession = 0x657384;  // WCValSortedVector<DirectX::CRunningSession>
// r18-part5: CDirectPlay::GetPlayers 0x5bbfe0 (its temporary and its result).
inline constexpr std::uint32_t kWCPtrSortedVector_CPlayer = 0x6573bc;  // WCPtrSortedVector<DirectX::CPlayer>
// r18-part4
inline constexpr std::uint32_t kCCampaignEndDialog = 0x657bac;          // Menus::priv::CCampaignEndDialog
inline constexpr std::uint32_t kCCampaignEndDialog_group = 0x657ba0;    // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCCampaignEndDialog_element = 0x657b1c;  // its CScreenElement part
inline constexpr std::uint32_t kWCValSortedVector_ulong = 0x657688;  // WCValSortedVector<unsigned long>
inline constexpr std::uint32_t kWCValSkipListDictIter_ulong_CSyncInfo = 0x657784;  // the sync dictionary's iterator
// r19-part2
inline constexpr std::uint32_t kCCreatePlayerDialog = 0x656de8;          // Menus::priv::CCreatePlayerDialog
inline constexpr std::uint32_t kCCreatePlayerDialog_group = 0x656ddc;    // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCCreatePlayerDialog_element = 0x656d58;  // its CScreenElement part
inline constexpr std::uint32_t kCCreatePlayerDialog_okFunctor = 0x656df0;  // the OK button's member functor (+0x470)
inline constexpr std::uint32_t kCBriefingDialog = 0x657dac;          // Menus::priv::CBriefingDialog (r19-part4)
inline constexpr std::uint32_t kCBriefingDialog_group = 0x657da0;    // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCBriefingDialog_element = 0x657d1c;  // its CScreenElement part
// r20-part4: the CLoadGameDialog constructor 0x47a320
inline constexpr std::uint32_t kCLoadGameDialog = 0x657e54;          // Menus::priv::CLoadGameDialog
inline constexpr std::uint32_t kCLoadGameDialog_group = 0x657e48;    // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCLoadGameDialog_element = 0x657dc4;  // its CScreenElement part
inline constexpr std::uint32_t kLoadGameSelectFunctor = 0x657e64;    // CSelectFunctor<CLoadGameDialog>
inline constexpr std::uint32_t kLoadGameDefaultFunctor = 0x657e5c;   // CDefaultFunctor<CLoadGameDialog>
inline constexpr std::uint32_t kWCValOrderedVector_GameChunkDescription = 0x657e6c;
inline constexpr std::uint32_t kCampaignDefaultFunctor = 0x657d04;  // CDefaultFunctor<CCampaignDialog>
inline constexpr std::uint32_t kCGameLaunchDialog = 0x6581b0;           // Menus::priv::CGameLaunchDialog
inline constexpr std::uint32_t kCGameLaunchDialog_group = 0x6581a4;     // its group part (+0x38)
inline constexpr std::uint32_t kCGameLaunchDialog_element = 0x658120;   // its CScreenElement part
inline constexpr std::uint32_t kGameLaunchDefaultFunctor = 0x6581c0;    // CDefaultFunctor<CGameLaunchDialog>
inline constexpr std::uint32_t kGameLaunchListViewFunctor = 0x6581b8;   // CListViewFunctor<CGameLaunchDialog>
inline constexpr std::uint32_t kConnectionElementFunctor = 0x657f34;   // CFunctor1<CScreenElement*, CConnectionDialog>
inline constexpr std::uint32_t kConnectionSelectFunctor = 0x657f3c;    // CFunctor2<CScreenElement*, int, CConnectionDialog>
// r19-part5
inline constexpr std::uint32_t kCMessageBoxOkFunctor = 0x6583c0;  // CMessageBox's OK functor (+0xd8; OnOk 0x492d40)
// r21-part1
inline constexpr std::uint32_t kCMainMenu = 0x657afc;          // Menus::priv::CMainMenu
inline constexpr std::uint32_t kCMainMenu_group = 0x657af0;    // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCMainMenu_element = 0x657a6c;  // its CScreenElement part
inline constexpr std::uint32_t kCMainMenuFunctor = 0x657b04;   // its member functors (+0x890..+0x950)
// r20-part1 (lobby dialogs)
inline constexpr std::uint32_t kCLogonStatusDialog = 0x656cf4;          // Menus::priv::CLogonStatusDialog
inline constexpr std::uint32_t kCLogonStatusDialog_group = 0x656ce8;    // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCLogonStatusDialog_element = 0x656c64;  // its CScreenElement part
inline constexpr std::uint32_t kCLogonStatusDialog_functor = 0x656cfc;  // its member functors (+0x1f0, +0x208)
inline constexpr std::uint32_t kCLogonDialog = 0x656c3c;           // Menus::priv::CLogonDialog
inline constexpr std::uint32_t kCLogonDialog_group = 0x656c30;     // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCLogonDialog_element = 0x656bac;   // its CScreenElement part
inline constexpr std::uint32_t kCLogonDialog_functor = 0x656c4c;   // its member functors (+0x530, +0x548, +0x560)
inline constexpr std::uint32_t kCLogonDialog_functor578 = 0x656c44;  // the member functor at +0x578 (0x439c20)
inline constexpr std::uint32_t kCDownloadDialog_functor = 0x656ea0;  // its member functors (+0xd8, +0xf0)
inline constexpr std::uint32_t kCCreateGroupDialog = 0x656f48;          // Menus::priv::CCreateGroupDialog
inline constexpr std::uint32_t kCCreateGroupDialog_group = 0x656f3c;    // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCCreateGroupDialog_element = 0x656eb8;  // its CScreenElement part
inline constexpr std::uint32_t kCCreateGroupDialog_functor = 0x656f50;  // its member functors (+0x500, +0x518)
// r20-part1: Menus::priv::CLobbyDialog (its destructor 0x441850, lobby_dialog_destroy.cpp)
inline constexpr std::uint32_t kCLobbyDialog = 0x656ff8;          // Menus::priv::CLobbyDialog
inline constexpr std::uint32_t kCLobbyDialog_group = 0x656fec;    // its CScreenGroup part (+0x38)
inline constexpr std::uint32_t kCLobbyDialog_element = 0x656f68;  // its CScreenElement part (virtual base)
inline constexpr std::uint32_t kWCOrderedVectorBase_CStatusMessage = 0x6570f4;  // <LobbyClient::CStatusMessage>
inline constexpr std::uint32_t kWCSortedVectorBase_LobbyCPlayer = 0x6570c8;     // <LobbyClient::CPlayer>
inline constexpr std::uint32_t kCLobbyDialog_functor1 = 0x657010;  // CFunctor1<CScreenElement*, CLobbyDialog, ..> (its handlers)
inline constexpr std::uint32_t kCLobbyDialog_functor2 = 0x657008;  // CFunctor2<CScreenElement*, int, CLobbyDialog, ..>
inline constexpr std::uint32_t kCLobbyDialog_functor2b = 0x657000; // a second CFunctor2<CScreenElement*, int, CLobbyDialog, ..>
inline constexpr std::uint32_t kWCValOrderedVector_CStatusMessage = 0x657018;  // WCValOrderedVector<LobbyClient::CStatusMessage>
// r20-part3: Menus::priv::CFTPThread (its constructors 0x464a10 / 0x464df0)
inline constexpr std::uint32_t kCFTPThread_thread = 0x657488;   // its Win32::CThread base (virtual, +0xa8)
inline constexpr std::uint32_t kCFTPThread_waitable = 0x65747c;  // the CThread base's second vtable (+0xac)
inline constexpr std::uint32_t kCFTPThread_queue = 0x65746c;    // its Win32::CMessageQueue base (virtual, +0xd0)
// b3-part4: CConsoleThread (its constructor 0x4043d0)
inline constexpr std::uint32_t kCConsoleThread = 0x6553fc;         // CConsoleThread
inline constexpr std::uint32_t kCConsoleThread_thread = 0x6553d4;  // its Win32::CThread base (virtual)
inline constexpr std::uint32_t kCConsoleThread_handle = 0x6553c8;  // the CThread base's second vtable
inline constexpr std::uint32_t kCConsoleThread_queue = 0x6553b8;   // its Win32::CMessageQueue base (virtual)
// c3: CGameSetupDialog::CGameSetupDialog 0x484410
inline constexpr std::uint32_t kGameSetupSelectFunctor = 0x658100;    // CFunctor2<..., CGameSetupDialog> (slot 0 0x4281a0)
inline constexpr std::uint32_t kGameSetupDefaultFunctor = 0x6580f8;   // CFunctor1<..., CGameSetupDialog> (slot 0 0x44cd00)
inline constexpr std::uint32_t kGameSetupListViewFunctor = 0x6580f0;  // CListViewFunctor<CGameSetupDialog> (slot 0 0x499120)
// host-ios: the old iostream library (MSVCIRT; msvc6/host_crt_iostream.cpp).
// The stream classes' vtables sit in their ios part (slot 0: the deleting
// destructor).
inline constexpr std::uint32_t kOldOstream = 0x65da08;            // ostream
inline constexpr std::uint32_t kOldOstreamWithassign = 0x65da18;  // ostream_withassign
inline constexpr std::uint32_t kOldIos = 0x65da34;                // ios
inline constexpr std::uint32_t kOldOfstream = 0x65da40;           // ofstream
inline constexpr std::uint32_t kOldFilebuf = 0x65da68;            // filebuf
inline constexpr std::uint32_t kOldFstream = 0x65da98;            // fstream
inline constexpr std::uint32_t kOldStrstreambuf = 0x65dab0;       // strstreambuf
inline constexpr std::uint32_t kOldOstrstream = 0x65dae0;         // ostrstream
inline constexpr std::uint32_t kOldStreambuf = 0x65dafc;          // streambuf
inline constexpr std::uint32_t kOldIostream = 0x65db2c;           // iostream
inline constexpr std::uint32_t kOldIstream = 0x65db44;            // istream
}  // namespace vtables

// Virtual-base tables (vbptr targets) of the exception classes with a
// virtual base.
namespace vbtables {
inline constexpr std::uint32_t kCException = 0x65d898;         // Win32::CException
inline constexpr std::uint32_t kCRunTimeError = 0x65d884;      // Win32::CRunTimeError
inline constexpr std::uint32_t kCProgrammingError = 0x65d924;  // Win32::CProgrammingError
inline constexpr std::uint32_t kCAssertmentFailed = 0x65d8d4;  // Win32::CAssertmentFailed
inline constexpr std::uint32_t kCOutOfMemory = 0x65d8c0;       // Win32::COutOfMemory
inline constexpr std::uint32_t kCDataError = 0x65d4c0;         // Lobby::priv::CDataError
inline constexpr std::uint32_t kCSyncError = 0x65d4d4;         // Lobby::priv::CSyncError
inline constexpr std::uint32_t kCReparseError = 0x65d4e8;      // Lobby::priv::CReparseError
inline constexpr std::uint32_t kCSocketError = 0x65d398;       // Lobby::CSocketError
// The controls' (set by the most derived constructor; game/ui/controls.cpp).
inline constexpr std::uint32_t kCControl = 0x655d2c;      // CControl
inline constexpr std::uint32_t kCButton = 0x655f04;       // CButton
inline constexpr std::uint32_t kCImageButton = 0x655f98;  // CImageButton
inline constexpr std::uint32_t kCTextButton = 0x6560cc;      // CTextButton
inline constexpr std::uint32_t kCAnimatedButton = 0x656038;  // CAnimatedButton
inline constexpr std::uint32_t kCScreenGroup = 0x655bac;     // CScreenGroup
inline constexpr std::uint32_t kCGroupControl = 0x655e70;          // CGroupControl
inline constexpr std::uint32_t kCGroupControl_group = 0x655e68;    // its CScreenGroup part (+0x3c)
inline constexpr std::uint32_t kCScreen = 0x655c98;                // CScreen
inline constexpr std::uint32_t kCDirectSoundException = 0x65ceac;   // DirectX::CDirectSoundException
inline constexpr std::uint32_t kCAppNotActiveException = 0x65cbb8;  // DirectX::CAppNotActiveException
// session 58 (wip/framework-errors)
inline constexpr std::uint32_t kCHResult = 0x65d8e8;      // Win32::CHResult
inline constexpr std::uint32_t kCFTPThread = 0x6574ac;    // Menus::priv::CFTPThread (r20-part3)
inline constexpr std::uint32_t kCMCIException = 0x65d910;  // Win32::CMCIException
inline constexpr std::uint32_t kCMMException = 0x65d8fc;   // Win32::CMMException
inline constexpr std::uint32_t kCTimeout = 0x65d938;       // Win32::CTimeout
inline constexpr std::uint32_t kCDirectInputException = 0x65cc54;  // DirectX::CDirectInputException (wip/drawer-r9)
inline constexpr std::uint32_t kCDirectPlayException = 0x65ce30;   // DirectX::CDirectPlayException
inline constexpr std::uint32_t kCDirectDrawException = 0x65cd74;   // DirectX::CDirectDrawException
// wip/listview-r10: the controls' vbtables (+4) and their group parts' (+0x3c).
inline constexpr std::uint32_t kCDialog = 0x6569f4;
inline constexpr std::uint32_t kCDialog_group = 0x6569ec;
inline constexpr std::uint32_t kCProgressBar = 0x656804;
inline constexpr std::uint32_t kCProgressBar_group = 0x6567fc;
inline constexpr std::uint32_t kCUpDown = 0x65675c;
inline constexpr std::uint32_t kCUpDown_group = 0x656754;
inline constexpr std::uint32_t kCListView = 0x656900;
inline constexpr std::uint32_t kCListView_group = 0x6568f8;
inline constexpr std::uint32_t kCVScrollBar = 0x656494;
inline constexpr std::uint32_t kCVScrollBar_group = 0x65648c;
// drawer-r11
inline constexpr std::uint32_t kCEventQueueOverflow = 0x656b2c;  // CEventQueueOverflow
// wip/dialog-r11: the text controls' vbtables (+4) and their group parts' (+0x3c).
inline constexpr std::uint32_t kCEditControl = 0x655dc0;
inline constexpr std::uint32_t kCTextView = 0x6565f4;
inline constexpr std::uint32_t kCTextView_group = 0x6565ec;
inline constexpr std::uint32_t kCListBox = 0x656544;
inline constexpr std::uint32_t kCListBox_group = 0x65653c;
inline constexpr std::uint32_t kCDropdown = 0x6566ac;
inline constexpr std::uint32_t kCDropdown_group = 0x6566a4;
// framework-r11
inline constexpr std::uint32_t kCFileNotFound = 0x65d8ac;  // Win32::CFileNotFound
// The application classes' vbptrs (+4; +0 for CMessagedThread) and their
// CMessagedThread base's (+0xc), as the most derived constructor sets them
// (framework/win32_app_constructors.cpp).
inline constexpr std::uint32_t kCMessagedThread = 0x65d7dc;         // Win32::CMessagedThread
inline constexpr std::uint32_t kWin32CApplication = 0x65d790;       // Win32::CApplication
inline constexpr std::uint32_t kCWindowedApp = 0x65d844;            // Win32::CWindowedApp
inline constexpr std::uint32_t kCWindowedApp_messaged = 0x65d838;
inline constexpr std::uint32_t kDirectXCApplication = 0x65cc20;     // DirectX::CApplication
inline constexpr std::uint32_t kDirectXCApplication_messaged = 0x65cc14;
inline constexpr std::uint32_t kCGameApp = 0x65c90c;                // DirectX::CGameApp
inline constexpr std::uint32_t kCGameApp_messaged = 0x65c900;
inline constexpr std::uint32_t kCGameAppDraw = 0x65c9b8;            // DirectX::CGameAppDraw
inline constexpr std::uint32_t kCGameAppDraw_messaged = 0x65c9ac;
// framework-r12
inline constexpr std::uint32_t kCStructuredException = 0x65d74c;  // Win32::CStructuredException
// lobbyclient-r15
inline constexpr std::uint32_t kCHelperThread = 0x65d00c;  // LobbyClient::priv::CHelperThread (0, 0x18, 0x44)
inline constexpr std::uint32_t kCLobbyClientError = 0x65d224;  // LobbyClient::CLobbyClientError
// r18-part4
inline constexpr std::uint32_t kCCampaignEndDialog = 0x657bb8;        // Menus::priv::CCampaignEndDialog (+4)
inline constexpr std::uint32_t kCCampaignEndDialog_group = 0x657bb0;  // its group part (+0x3c)
// r19-part2
inline constexpr std::uint32_t kCCreatePlayerDialog = 0x656dfc;        // Menus::priv::CCreatePlayerDialog (+4)
inline constexpr std::uint32_t kCCreatePlayerDialog_group = 0x656df4;  // its group part (+0x3c)
inline constexpr std::uint32_t kCBriefingDialog = 0x657db8;        // Menus::priv::CBriefingDialog (+4; r19-part4)
inline constexpr std::uint32_t kCBriefingDialog_group = 0x657db0;  // its group part (+0x3c)
// r20-part4
inline constexpr std::uint32_t kCLoadGameDialog = 0x657e90;        // Menus::priv::CLoadGameDialog (+4)
inline constexpr std::uint32_t kCLoadGameDialog_group = 0x657e88;  // its group part (+0x3c)
inline constexpr std::uint32_t kCGameStatsDialog = 0x658274;        // Menus::priv::CGameStatsDialog (+4)
inline constexpr std::uint32_t kCGameStatsDialog_group = 0x65826c;  // its group part (+0x3c)
inline constexpr std::uint32_t kCMainMenu = 0x657b10;        // Menus::priv::CMainMenu (+4; r21-part1)
inline constexpr std::uint32_t kCMainMenu_group = 0x657b08;  // its group part (+0x3c)
inline constexpr std::uint32_t kCCampaignDialog = 0x657d10;        // Menus::priv::CCampaignDialog (+4)
inline constexpr std::uint32_t kCCampaignDialog_group = 0x657d08;  // its group part (+0x3c)
inline constexpr std::uint32_t kCGameLaunchDialog = 0x6581cc;        // Menus::priv::CGameLaunchDialog (+4)
inline constexpr std::uint32_t kCGameLaunchDialog_group = 0x6581c4;  // its group part (+0x3c)
inline constexpr std::uint32_t kCConnectionDialog = 0x657f48;        // Menus::priv::CConnectionDialog (+4)
inline constexpr std::uint32_t kCConnectionDialog_group = 0x657f40;  // its group part (+0x3c)
inline constexpr std::uint32_t kCNationSelectDialog = 0x657c60;        // Menus::priv::CNationSelectDialog (+4)
inline constexpr std::uint32_t kCNationSelectDialog_group = 0x657c58;  // its group part (+0x3c)
// r19-part5
inline constexpr std::uint32_t kCCreditsDialog = 0x65831c;        // Menus::priv::CCreditsDialog (+4)
inline constexpr std::uint32_t kCCreditsDialog_group = 0x658314;  // its group part (+0x3c)
inline constexpr std::uint32_t kCMessageBox = 0x6583cc;        // Menus::priv::CMessageBox (+4)
inline constexpr std::uint32_t kCMessageBox_group = 0x6583c4;  // its group part (+0x3c)
// r20-part1 (lobby dialogs)
inline constexpr std::uint32_t kCLogonStatusDialog = 0x656d20;        // Menus::priv::CLogonStatusDialog (+4)
inline constexpr std::uint32_t kCLogonStatusDialog_group = 0x656d18;  // its group part (+0x3c)
inline constexpr std::uint32_t kCLogonDialog = 0x656c58;        // Menus::priv::CLogonDialog (+4)
inline constexpr std::uint32_t kCLogonDialog_group = 0x656c50;  // its group part (+0x3c)
inline constexpr std::uint32_t kCDownloadDialog = 0x656eac;        // Menus::priv::CDownloadDialog (+4)
inline constexpr std::uint32_t kCDownloadDialog_group = 0x656ea4;  // its group part (+0x3c)
inline constexpr std::uint32_t kCCreateGroupDialog = 0x656f5c;        // Menus::priv::CCreateGroupDialog (+4)
inline constexpr std::uint32_t kCCreateGroupDialog_group = 0x656f54;  // its group part (+0x3c)
inline constexpr std::uint32_t kCMapSelectDialog = 0x658000;        // Menus::priv::CMapSelectDialog (+4)
inline constexpr std::uint32_t kCMapSelectDialog_group = 0x657ff8;  // its group part (+0x3c)
inline constexpr std::uint32_t kCLobbyDialog = 0x6570a4;        // Menus::priv::CLobbyDialog (+4)
inline constexpr std::uint32_t kCLobbyDialog_group = 0x65709c;  // its group part (+0x3c)
inline constexpr std::uint32_t kCConsoleThread = 0x655428;           // CConsoleThread (+4)
inline constexpr std::uint32_t kCConsoleThread_messaged = 0x65541c;  // its CMessagedThread part (+0xc)
inline constexpr std::uint32_t kCGameSetupDialog = 0x65810c;        // Menus::priv::CGameSetupDialog (+4; c3)
inline constexpr std::uint32_t kCGameSetupDialog_group = 0x658104;  // its group part (+0x3c)
// host-ios: the old iostream classes (msvc6/host_crt_iostream.cpp);
// entry 1 is the offset of the virtual base ios.
inline constexpr std::uint32_t kOldOstream = 0x65da0c;            // ostream {0, 8}
inline constexpr std::uint32_t kOldOstreamWithassign = 0x65da1c;  // ostream_withassign {0, 8}
inline constexpr std::uint32_t kOldOfstream = 0x65da44;           // ofstream {0, 8}
inline constexpr std::uint32_t kOldFstream_ostream = 0x65da9c;    // fstream's ostream part (+0xc) {0, 8}
inline constexpr std::uint32_t kOldFstream = 0x65daa4;            // fstream {0, 0x14}
inline constexpr std::uint32_t kOldOstrstream = 0x65dae4;         // ostrstream {0, 8}
inline constexpr std::uint32_t kOldIostream_ostream = 0x65db30;   // iostream's ostream part (+0xc) {0, 8}
inline constexpr std::uint32_t kOldIostream = 0x65db38;           // iostream {0, 0x14}
inline constexpr std::uint32_t kOldIstream = 0x65db48;            // istream {0, 0xc}
}  // namespace vbtables

// _ThrowInfo records passed to _CxxThrowException.
namespace throw_info {
inline constexpr std::uintptr_t kCAssertmentFailed = 0x68edf0;
inline constexpr std::uintptr_t kCOutOfMemory = 0x682f58;
inline constexpr std::uintptr_t kCDataError = 0x68bfd0;
inline constexpr std::uintptr_t kCSyncError = 0x68c170;  // Lobby::priv::CSyncError*
inline constexpr std::uintptr_t kCSocketError = 0x689b98;  // Lobby::CSocketError*
inline constexpr std::uintptr_t kDirectDrawException = 0x66a698;
inline constexpr std::uintptr_t kDirectPlayException = 0x681e60;
inline constexpr std::uintptr_t kDirectSoundException = 0x682dc8;  // DirectX::CDirectSoundException*
inline constexpr std::uintptr_t kAppNotActiveException = 0x67aee8;  // DirectX::CAppNotActiveException*
inline constexpr std::uintptr_t kCTimeoutPointer = 0x674f38;  // Win32::CTimeout* (thrown by the queue waits)
inline constexpr std::uintptr_t kCFileNotFoundPointer = 0x67b828;  // Win32::CFileNotFound* (CFile::Open)
inline constexpr std::uintptr_t kCReparseErrorPointer = 0x68d148;  // Lobby::priv::CReparseError* (session-r17)
// session 58 (wip/framework-errors)
inline constexpr std::uintptr_t kCHResultPointer = 0x68ea98;       // Win32::CHResult* (ThrowWin32Error, ThrowHResult)
inline constexpr std::uintptr_t kCMCIExceptionPointer = 0x68ec98;  // Win32::CMCIException* (ThrowMCIError)
inline constexpr std::uintptr_t kCMMExceptionPointer = 0x682f68;   // Win32::CMMException* (ThrowMMError)
// wip/logic-r8
inline constexpr std::uintptr_t kCEventQueueOverflowPointer = 0x66ed88;  // CEventQueueOverflow* (MessageQueue::Push)
// wip/console-r9
inline constexpr std::uintptr_t kDirectInputException = 0x681ac0;  // DirectX::CDirectInputException* (0x5b9bb0)
// libs-r10: thrown by value by std::bitset::_Xran and the _Doraise virtuals
inline constexpr std::uintptr_t kStdOutOfRange = 0x67ef00;  // std::out_of_range
inline constexpr std::uintptr_t kStdLogicError = 0x67ef78;  // std::logic_error
// libs-r11: the credits code's cmy::exceptions::Exception, thrown by value (1 byte, never initialized)
inline constexpr std::uintptr_t kCmyException = 0x680a10;
inline constexpr std::uintptr_t kStdLengthError = 0x690650;  // std::length_error (its _Doraise)
// libs-r13: PaintLib's CTextException, thrown by value (CPicDecoder::raiseError)
inline constexpr std::uintptr_t kCTextException = 0x680e88;
// framework-r11: what CWindowedApp::OnException rethrows (framework/win32_app_start.cpp)
inline constexpr std::uintptr_t kCExceptionPointer = 0x68e728;  // Win32::CException*
inline constexpr std::uintptr_t kInt = 0x68e718;                // int
inline constexpr std::uintptr_t kChar = 0x68e708;               // char
// framework-r12: Win32::TranslateStructuredException throws a CStructuredException by value
inline constexpr std::uintptr_t kCStructuredException = 0x68e880;
// libs-r12: the RTTI runtime's errors, thrown by value (msvc6/crt_rtti.cpp)
inline constexpr std::uintptr_t kNonRttiObject = 0x690750;  // __non_rtti_object
inline constexpr std::uintptr_t kBadCast = 0x6907b0;        // bad_cast
inline constexpr std::uintptr_t kBadTypeid = 0x690770;      // bad_typeid
// lobbyclient-r15: Lobby::CSocketError* (caught by the lobby client's helper thread)
inline constexpr std::uintptr_t kCSocketErrorPointer = 0x689b98;
// r20-part5: CLobbySession::GetLobbyServer's throw
inline constexpr std::uintptr_t kCLobbyClientErrorPointer = 0x683540;  // LobbyClient::CLobbyClientError*
}  // namespace throw_info

// Type descriptors (catch types).
namespace type_descriptor {
inline constexpr std::uintptr_t kCTimeoutPointer = 0x698e98;  // ".PAVCTimeout@Win32@@" (ExecuteCommands' catch)
inline constexpr std::uintptr_t kCAppNotActiveExceptionPointer = 0x698dd0;  // ".PAVCAppNotActiveException@DirectX@@" (CGameDrawThread::Step's catch)
inline constexpr std::uintptr_t kCHResultPointer = 0x6968d8;  // ".PAVCHResult@Win32@@" (CMapFileStream's catches)
inline constexpr std::uintptr_t kCFileNotFoundPointer = 0x69f908;  // ".PAVCFileNotFound@Win32@@" (CMapFileStream::Open)
// ".PAVCDirectSoundException@DirectX@@" (CSoundData::Open's and Restore's catches)
inline constexpr std::uintptr_t kCDirectSoundExceptionPointer = 0x697510;
// wip/ui-gdi batch: ".?AVCDropdown@@" (CListBox::FillBackground 0x420340 asks typeid(*parent) == it)
inline constexpr std::uintptr_t kCDropdown = 0x6985a8;
// wip/dialog-r8 batch: dynamic_cast operands of the CListView cell getters and CScreenGroup::PushModal.
inline constexpr std::uintptr_t kCScreenElement = 0x6976a0;  // ".?AVCScreenElement@@"
inline constexpr std::uintptr_t kCEditControl = 0x697ce0;    // ".?AVCEditControl@@"
inline constexpr std::uintptr_t kCStaticText = 0x697fa8;     // ".?AVCStaticText@@"
inline constexpr std::uintptr_t kCImageButton = 0x697e60;    // ".?AVCImageButton@@"
inline constexpr std::uintptr_t kCStaticFrame = 0x698230;    // ".?AVCStaticFrame@@"
inline constexpr std::uintptr_t kCUpDown = 0x698750;         // ".?AVCUpDown@@"
inline constexpr std::uintptr_t kCScreenGroup = 0x697960;    // ".?AVCScreenGroup@@"
inline constexpr std::uintptr_t kCControl = 0x697cb8;        // ".?AVCControl@@"
inline constexpr std::uintptr_t kCProgressBar = 0x6987f0;    // ".?AVCProgressBar@@"
// wip/landscape-r8: ".PAVCDirectDrawException@DirectX@@" (CDrawer::DoFlip's catch around the vertical-blank wait)
inline constexpr std::uintptr_t kCDirectDrawExceptionPointer = 0x695e78;
// wip/dialog-r12: ".PAVCException@Win32@@" (CDrawThread::OnStart's third catch)
inline constexpr std::uintptr_t kCWin32ExceptionPointer = 0x695e30;
// wip/console-r9: the catches of GameConfig::DetectDirectX 0x411540
inline constexpr std::uintptr_t kCDirectInputExceptionPointer = 0x695ce8;  // ".PAVCDirectInputException@DirectX@@"
inline constexpr std::uintptr_t kCDirectPlayExceptionPointer = 0x697540;   // ".PAVCDirectPlayException@DirectX@@"
// wip/drawer-r9: ".PAPAVCAppNotActiveException@DirectX@@" (CMouseSurface::SetPosition's catch)
inline constexpr std::uintptr_t kCAppNotActiveExceptionPointerPointer = 0x69c3a0;
// wip/listview-r10: dynamic_cast operands of the CListView cell setters.
inline constexpr std::uintptr_t kCTextButton = 0x697eb0;               // ".?AVCTextButton@@"
inline constexpr std::uintptr_t kCStaticImage = 0x698210;              // ".?AVCStaticImage@@"
inline constexpr std::uintptr_t kCStaticColorIndexedFrame = 0x698250;  // ".?AVCStaticColorIndexedFrame@@"
// wip/drawer-r10: CDrawer::InitSurfaces' dynamic_cast of its back surface
inline constexpr std::uintptr_t kCSimpleSurface = 0x699168;     // ".?AVCSimpleSurface@DirectX@@"
inline constexpr std::uintptr_t kCOffscreenSurface = 0x699190;  // ".?AVCOffscreenSurface@DirectX@@"
// wip/dialog-r11: CStaticSurface's dynamic_cast of the dialog surface's DirectDraw object.
inline constexpr std::uintptr_t kCDirectDraw = 0x698298;  // ".?AVCDirectDraw@DirectX@@"
inline constexpr std::uintptr_t kCGameDrawer = 0x6982c0;  // ".?AVCGameDrawer@DirectX@@"
// framework-r12: the dynamic_cast of CThread::HandleUnhandledException 0x60e5e0.
inline constexpr std::uintptr_t kCThread = 0x695bd0;               // ".?AVCThread@Win32@@"
inline constexpr std::uintptr_t kCMessagedThread = 0x695b18;       // ".?AVCMessagedThread@Win32@@"
// wip/net-r14: CNetSession_RememberRemotePlayer 0x4714d0's dynamic_cast.
inline constexpr std::uintptr_t kDirectXCPlayer = 0x69d010;            // ".?AVCPlayer@DirectX@@"
inline constexpr std::uintptr_t kDirectXCGameRemotePlayer = 0x69d608;  // ".?AVCGameRemotePlayer@DirectX@@"
// wip/netdialogs-r15: dynamic_cast operand of the menu thread.
inline constexpr std::uintptr_t kMenusCDrawer = 0x69f640;  // ".?AVCDrawer@priv@Menus@@"
// lobbyclient-r15: the catches of CHelperThread::OnIdle 0x5c4520.
inline constexpr std::uintptr_t kCSocketErrorPointer = 0x697570;  // ".PAVCSocketError@Lobby@@"
// netdialogs-r17: CLoadGameDialog::OnTabButton 0x47a7d0's dynamic_cast.
inline constexpr std::uintptr_t kCButton = 0x697e48;  // ".?AVCButton@@"
// r18-part7
inline constexpr std::uintptr_t kCMCIExceptionPointer = 0x7a45a0;  // Win32::CMCIException* (catch in CCDAudio::Init)
// r19-part6: CLobbySession::OnConnectionClosed 0x5cc840's dynamic_cast.
inline constexpr std::uintptr_t kLobbyCAddress = 0x7a1ce0;        // ".?AVCAddress@Lobby@@"
inline constexpr std::uintptr_t kLobbyCSocketAddress = 0x7a1d00;  // ".?AVCSocketAddress@Lobby@@"
inline constexpr std::uintptr_t kCLobbyClientErrorPointer = 0x6998d8;  // ".PAVCLobbyClientError@LobbyClient@@" (CLogonStatusDialog::OnPoll)
// r20-part3: CNetThread::UpdatePlayerPresence 0x46e290's dynamic_cast target.
inline constexpr std::uintptr_t kDirectXCRemotePlayer = 0x69d030;  // ".?AVCRemotePlayer@DirectX@@"
// r20-part2: CLobbyDialog::LoadBanner 0x4489d0's catch (by value).
inline constexpr std::uintptr_t kCTextException = 0x69a4b0;  // ".?AVCTextException@@"
// r21-part4: the catches of CLobbyProtocol::ReceiveData 0x6075b0.
inline constexpr std::uintptr_t kCDataErrorPointer = 0x7a3380;     // ".PAVCDataError@priv@Lobby@@"
inline constexpr std::uintptr_t kCSyncErrorPointer = 0x7a33a8;     // ".PAVCSyncError@priv@Lobby@@"
inline constexpr std::uintptr_t kCReparseErrorPointer = 0x7a3cc8;  // ".PAVCReparseError@priv@Lobby@@"
// u1: the catch clauses of Win32::CThread::Execute 0x60e2d0 (besides kCWin32ExceptionPointer).
inline constexpr std::uintptr_t kCStructuredException = 0x7a4330;  // ".?AVCStructuredException@Win32@@"
inline constexpr std::uintptr_t kStdException = 0x7313f0;          // ".?AVexception@@" (MSVC 6.0's exception)
inline constexpr std::uintptr_t kUnsignedInt = 0x7a4320;           // ".I" (unsigned int)
}  // namespace type_descriptor

}  // namespace s3re::game

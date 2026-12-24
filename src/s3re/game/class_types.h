#pragma once

// Forward declarations of the structs that the methods of our classes take
// (tools/class_methods.py, TYPES there), for the headers that declare them.

#include <cstdint>

// A window handle (<windows.h> with STRICT: typedef HWND__* HWND).
struct HWND__;
// A GDI device context (STRICT: typedef HDC__* HDC; ddraw::DeviceContext).
struct HDC__;
// SECURITY_ATTRIBUTES (<windows.h>'s struct tag).
struct _SECURITY_ATTRIBUTES;
// RECT (<windows.h>'s struct tag).
struct tagRECT;

namespace s3re::msvc6 {
struct String;
struct WString;
}  // namespace s3re::msvc6

namespace s3re::thirdparty {
struct CBmp;
struct CDataSource;
struct CFileSource;
struct CPicDecoder;
struct CTextException;
}  // namespace s3re::thirdparty

namespace s3re::watcom {
struct IntVector;
struct StringKeyVal;
struct StringVector;
struct IsvSList;
struct IsvSListIter;
struct SLink;
struct PtrVector;
template <typename T>
struct PointerVector;
struct SkipNonTempBase;
struct VectorBase;
}  // namespace s3re::watcom

namespace s3re::game {
struct CBriefingDialog;
struct CButton;
struct CCampaignDialog;
struct CCampaignEndDialog;
struct CConnectionDialog;
struct CCreateGroupDialog;
struct CCreatePlayerDialog;
struct CCreditsDialog;
struct CDownloadDialog;
struct CDropdown;
struct CGameData;
struct CGameLaunchDialog;
struct CGameSetupDialog;
struct CGameStatsDialog;
struct CLoadGameDialog;
struct CLobbyDialog;
struct CLobbyManager;
struct CLogonDialog;
struct CLogonStatusDialog;
struct CMainMenu;
struct CMapSelectDialog;
struct CMessageBox;
struct CNationSelectDialog;
struct CTextSurface;
struct CUpDown;
struct CVScrollBar;
struct ConsoleThreadFields;
struct DirkPlayer;
struct GameSettings;
struct GameConfig;
struct DrawDataView;
struct ListColumn;
struct ListLine;
struct MenuSharedData;
struct MessageQueue;
struct TerrainGrid;
namespace ai {
struct AiAgentData;
struct AiArea;
struct AiArmyState;
struct AiGridCell;
struct AiLandEvaluation;
struct BlackBoardAgent;
struct BlackBoardNote;
struct ComputerPlayer;
struct EconomyAgent;
struct RequestNote;
struct SafetyAgent;
struct SiteTree;
struct SiteTreeNode;
struct WrappedPos;
}  // namespace ai
namespace credits {
struct CreditsView;
struct FileData;
struct TextLayout;
struct TextStyle;
}  // namespace credits
namespace ddraw {
struct Surface;
struct SurfaceDesc; struct PixelFormat;
using DeviceContext = ::HDC__*;  // as in game/graphics/direct_draw.h
}  // namespace ddraw
namespace fileformats {
struct CMapFile;
}  // namespace fileformats
namespace framework {
struct CAssertmentFailed;
struct CFileNotFound;
struct CCDAudio;
struct CConnectionShortcut;
struct CCriticalSection;
struct CDIMouse;
struct CDirectDraw;
struct CDirectInputDevice;
struct CDirectDrawException;
struct CDirectInputException;
struct CDirectPlayException;
struct CMCIException;
struct CMMException;
struct CDirectPlay;
struct CDirectSound;
struct CDirectSoundBuffer;
struct CDirectSoundException;
struct CEvent;
struct CException;
struct CFTPSession;
struct CFileMapping;
struct CFlipSurface;
struct CGameDrawThread;
struct CGameDrawer;
struct CGameNetSession;
struct CGameThread;
struct CHResult;
struct CInternetHandle;
struct CLMGeneric;
struct CLMMessageBlock;
struct CLandscapeSurface;
struct CLobbyServer;
struct CLocalPlayer;
struct CLock;
struct CMemoryBlock;
struct CMemorySoundFile;
struct CMessageQueue;
struct CMessagedThread;
struct CObject;
struct COffscreenSurface;
struct COverlaySurface;
struct CPlayer;
struct CPrimaryFlipSurface;
struct CPrimarySurface;
struct CRegistryKey;
struct CRegistryValueInfo;
struct CRunningSession;
struct CSimpleSurface;
struct CSoundEffect;
struct CSoundEffectBuffer;
struct CSoundFile;
struct CStructuredException;
struct CSurface;
struct CThread;
struct CTimer;
struct CWin32Waitable;
template <typename T>
struct CWin32WaitableBag;
struct CWin32Handle;
struct CWindowBase;
struct CWindow;
struct CMainWindow;
struct CDirectXMainWindow;
struct CGameMainWindow;
struct CreatePlayerMessage;
struct DirectDrawDevice;
struct DirectPlay4;
struct DirectSound;
struct DirectSoundBuffer;
struct SoundBufferDescription;
struct DirectPlayLobby3;
struct DirectPlayName;
// The "this" of the destructors of an application class Object (the place
// of its CThread part's CWin32Handle; ThreadPlace, thread_layout.h).
template <typename Object>
struct ThreadThis;
// The "this" of an application or messaged-thread class Object's overrides
// of CThread's and of CMessageQueue's virtual functions (thread_layout.h,
// framework_layout.h).
template <typename Object>
struct ThreadOverrideThis;
template <typename Object>
struct QueueOverrideThis;
struct CApplication;
struct CWindowedApp;
struct CDirectXApplication;
struct CGameApp;
struct CGameAppDraw;
struct Guid;
struct LobbyIdObject;
struct PtrSList;
struct SessionDescription;
struct SessionPlayerIndex;
}  // namespace framework
namespace gfx {
struct CDrawThread;
struct CGraphicsData;
struct CMouseSurface;
struct GfxDword;
struct Point16;
struct SequenceFrame;
using ClipRect = ::tagRECT;  // (graphics/gfx_records.h)
}  // namespace gfx
namespace layout {
struct Building;
struct MapEffect;
}  // namespace layout
namespace lobby {
struct CLobbyClientError;
struct CSocketError;
struct CUDPSession;
struct ChatMessage;
struct ChatMessageVector;
struct Group;
struct GroupRecord;
struct GroupVector;
struct HelperThread;
struct ImageDescription;
struct LobbyClient;
struct LobbySession;
struct MessageHandler;
struct Player;
struct PrivateChat;
struct ServerData;
struct SocketAddress;
struct StatusMessage;
struct StatusMessageNode;
}  // namespace lobby
namespace lobby_protocol {
struct LobbyProtocol;
struct PlayerIndex;
struct PlayerProtocol;
}  // namespace lobby_protocol
namespace menus {
struct CDrawThread;
struct CDrawer;
struct CFTPThread;
struct CNetThread;
}  // namespace menus
namespace net {
struct BounceThread;
struct CEventFile;
struct CAcknowledgeType;
struct CExecuteType;
struct CRequestType;
struct MaxExecuteToMessage;
struct CurrentStepMessage;
struct CAnnounceType;
struct NetSession;
struct NetThread;
}  // namespace net
namespace sound {
struct CSoundData;
}  // namespace sound
namespace ui {
struct CAnimatedButton;
struct CControl;
struct CDialog;
struct CEditControl;
struct CGroupControl;
struct CImageButton;
struct CListBox;
struct CListView;
struct CProgressBar;
struct CScreen;
struct CScreenElement;
struct CScreenGroup;
struct CStaticSurface;
struct CStaticText;
struct CTextButton;
struct CTextView;
// The "this" of an override of CScreenElement's virtual functions in Object
// (ui::ElementPlace, screen_element_layout.h).
template <typename Object>
struct ElementThis;
// What the controls notify (ui/functors.h).
template <typename Sender>
struct CFunctor1Base;
template <typename Sender, typename Value>
struct CFunctor2Base;
template <typename Sender, typename Line, typename Column>
struct CFunctor3Base;
using SenderCallback = CFunctor1Base<CScreenElement*>;                           // (sender): a click, a timer tick
using IndexCallback = CFunctor2Base<CScreenElement*, std::int32_t>;              // (sender, index or position)
using CellCallback = CFunctor3Base<CScreenElement*, std::int32_t, std::int32_t>;  // (list view, line, column)
}  // namespace ui
}  // namespace s3re::game

#pragma once

// Forward declarations of the structs that the methods of our classes take
// (tools/class_methods.py, TYPES there), for the headers that declare them.

namespace s3re::msvc6 {
struct String;
struct WString;
}  // namespace s3re::msvc6

namespace s3re::watcom {
struct PtrVector;
struct VectorBase;
}  // namespace s3re::watcom

namespace s3re::game {
struct CGameData;
struct CLobbyManager;
struct DirkPlayer;
struct DrawDataView;
struct ListColumn;
struct MenuSharedData;
struct MessageQueue;
struct TerrainGrid;
namespace ai {
struct AiArea;
struct BlackBoardAgent;
struct BlackBoardNote;
struct SiteTree;
struct SiteTreeNode;
struct WrappedPos;
}  // namespace ai
namespace ddraw {
struct Surface;
struct SurfaceDesc;
}  // namespace ddraw
namespace fileformats {
struct CMapFile;
}  // namespace fileformats
namespace framework {
struct CCriticalSection;
struct CDirectDraw;
struct CDirectPlay;
struct CDirectSoundBuffer;
struct CEvent;
struct CException;
struct CLMGeneric;
struct CLMMessageBlock;
struct CLobbyServer;
struct CPlayer;
struct CRegistryValueInfo;
struct CRunningSession;
struct CSoundEffectBuffer;
struct CStructuredException;
struct CSurface;
struct LobbyIdObject;
struct PtrSList;
struct SessionDescription;
}  // namespace framework
namespace gfx {
struct CGraphicsData;
struct CMouseSurface;
}  // namespace gfx
namespace layout {
struct MapEffect;
}  // namespace layout
namespace lobby {
struct ChatMessage;
struct Group;
struct ImageDescription;
struct LobbySession;
struct Player;
struct SocketAddress;
struct StatusMessage;
}  // namespace lobby
namespace lobby_protocol {
struct PlayerIndex;
}  // namespace lobby_protocol
namespace menus {
struct CDrawThread;
}  // namespace menus
namespace net {
struct NetSession;
}  // namespace net
namespace ui {
struct CScreenElement;
}  // namespace ui
}  // namespace s3re::game

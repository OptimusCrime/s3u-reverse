#pragma once

// Declarations of the classes in the game's vectors and dictionaries, which
// the instances of Watcom's templates are named with
// (watcom/value_vector_vtables.h, value_skip_list_vtables.h).

struct HFONT__;
struct HICON__;
struct HWND__;

namespace s3re::game {
struct CTeam;
struct DirkPlayer;
struct ListColumn;
struct ListLine;
}  // namespace s3re::game
namespace s3re::game::ddraw {
struct SurfaceDesc;
}  // namespace s3re::game::ddraw
namespace s3re::game::fileformats {
struct SaveHeaderChunk;
}  // namespace s3re::game::fileformats
namespace s3re::game::framework {
struct CCDAudio;
struct CConnectionShortcut;
struct CLMGeneric;
struct CLMMessageBlock;
struct CLobbyServer;
struct CPlayer;
struct CRunningSession;
struct CSoundEffect;
struct CSoundEffectBuffer;
struct DirectDrawDevice;
struct SessionPlayerIndex;
}  // namespace s3re::game::framework
namespace s3re::game::lobby {
struct ChatMessage;
struct GamePlayerStatus;
struct Group;
struct ImageDescription;
struct Player;
struct PrivateChat;
struct ServerData;
struct SocketAddress;
struct StatusMessage;
}  // namespace s3re::game::lobby
namespace s3re::game::lobby_protocol {
struct PlayerIndex;
}  // namespace s3re::game::lobby_protocol
namespace s3re::game::net {
struct CAcknowledgeType;
struct CAnnounceType;
struct CExecuteType;
struct CRequestType;
struct SyncInfo;
}  // namespace s3re::game::net
namespace s3re::game::ui {
struct CScreenElement;
}  // namespace s3re::game::ui
namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6

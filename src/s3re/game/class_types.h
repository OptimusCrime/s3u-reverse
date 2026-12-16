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
struct DirkPlayer;
struct DrawDataView;
struct ListColumn;
struct MenuSharedData;
struct TerrainGrid;
namespace ai {
struct AiArea;
struct SiteTree;
struct SiteTreeNode;
struct WrappedPos;
}  // namespace ai
namespace ddraw {
struct SurfaceDesc;
}
namespace fileformats {
struct CMapFile;
}
namespace framework {
struct CCriticalSection;
struct CSurface;
}
namespace gfx {
struct CGraphicsData;
}
namespace layout {
struct MapEffect;
}
namespace menus {
struct CDrawThread;
}
}  // namespace s3re::game

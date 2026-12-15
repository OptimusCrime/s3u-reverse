#pragma once

// Forward declarations of the structs that the methods of our classes take
// (tools/class_methods.py, TYPES there), for the headers that declare them.

namespace s3re::msvc6 {
struct String;
struct WString;
}  // namespace s3re::msvc6

namespace s3re::watcom {
struct VectorBase;
}

namespace s3re::game {
struct CGameData;
struct DrawDataView;
struct TerrainGrid;
namespace fileformats {
struct CMapFile;
}
namespace layout {
struct MapEffect;
}
}  // namespace s3re::game

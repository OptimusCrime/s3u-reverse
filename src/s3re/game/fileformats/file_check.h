#pragma once

// Whether a map or a savegame has everything its loaders use. They copy what the chunks promise without a look, as the
// original's do: S3.EXE crashes with a file that lacks a chunk or has a short one (docs/known_differences.md). The menus
// ask here before they take a file.

namespace s3re::game::fileformats {

struct CMapFile;

// Chunks 1 and 2 and the landscape (or what a random map starts from), and no chunk shorter than its own counts say.
bool IsWholeMap(CMapFile& file);

// A whole map that also has a first team setup (chunk 3), which missions and the tutorial are started with.
bool IsWholeMission(CMapFile& file);

// Every chunk that loading a savegame of its version reads, and the tables no larger than the world's.
bool IsWholeSavegame(CMapFile& file);

}  // namespace s3re::game::fileformats

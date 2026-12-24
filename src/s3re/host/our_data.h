#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

// The direct build's data (host/our_data.cpp, game/global_access.h).

namespace s3re::host {

// Where the host put S3.EXE's image: 0x400000 for the injected-style build
// (S3.EXE itself, or s3re_host.exe's copy at that address); in the direct
// build a block at any address, which the host passes in S3RE_HOST_BLOCK.
std::uintptr_t ImageBase();

// Direct build: fills our variables, constants and the texts that are not
// in our source (game/global_access.h) from the image block, and the
// Windows functions (FillGameImports). Returns whether it did: the injected
// build does nothing.
bool CopyOurData();

// Direct build, after CopyOurData and once our functions are known: fills
// the variables and tables with pointers where a pointer of ours has another
// size than S3.EXE's (64-bit). False if some data has no conversion.
bool WidenOurData();

struct OriginalRange {
    std::uintptr_t address;  // in S3.EXE
    std::size_t bytes;
};

// Direct build: the parts of S3.EXE's data that our variables, constants
// and strings are filled from, by address and without overlaps: what the
// data file holds (host/image_data.h). Complete once RelocateOurData has
// found the strings.
std::vector<OriginalRange> UsedRanges();

// Direct build: changes when a variable, a constant or a text of the game
// is added, moved or resized: a data file with another stamp may lack
// something.
std::uint32_t ContentsStamp();

// Direct build: host/game_imports.cpp, generated.
void FillGameImports();

// Direct build: logs every variable whose red zone (game/global_access.h)
// was written to; called when the program ends.
void CheckVariables();

// Direct build: all S3RE_GLOBAL variables, sorted by original address
// (host/game_variables.cpp, generated).
}  // namespace s3re::host

namespace s3re::game {
struct GameVariableRow;
const GameVariableRow* GameVariables(std::size_t* count);
// Direct build: all texts, sorted by original address (host/game_texts.cpp,
// generated).
// Direct build: all constants, sorted by original address
// (host/game_constants.cpp, generated).
struct GameConstantRow;
const GameConstantRow* GameConstants(std::size_t* count);
struct GameTextRow;
const GameTextRow* GameTexts(std::size_t* count);
// Direct build: gives a string of S3.EXE that only a table of ours points
// to storage of its own, and returns that.
std::uintptr_t AddTableString(std::uintptr_t address, const char* text);
std::vector<host::OriginalRange> TableStrings();
}  // namespace s3re::game

namespace s3re::host {

}  // namespace s3re::host

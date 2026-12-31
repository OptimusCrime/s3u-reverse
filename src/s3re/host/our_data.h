#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

// The game's data (host/our_data.cpp, game/global_access.h).

namespace s3re::host {

// Where S3.EXE's image is: a block at any address, which portable/program.cpp makes.
std::uintptr_t ImageBase();

// Fills our variables, constants and the texts that are not
// in our source (game/global_access.h) from the image block.
// Returns whether it did.
bool CopyOurData();

// After CopyOurData and once our functions are known: fills
// the variables and tables with pointers where a pointer of ours has another
// size than S3.EXE's. False if some data has no conversion.
bool WidenOurData();

struct OriginalRange {
    std::uintptr_t address;  // in S3.EXE
    std::size_t bytes;
};

// Logs every variable whose red zone (game/global_access.h)
// was written to; called when the program ends.
void CheckVariables();

// All S3RE_GLOBAL variables, sorted by original address
// (host/game_variables.cpp, generated).
}  // namespace s3re::host

namespace s3re::game {
struct GameVariableRow;
const GameVariableRow* GameVariables(std::size_t* count);
// All texts, sorted by original address (host/game_texts.cpp,
// generated).
// All constants, sorted by original address
// (host/game_constants.cpp, generated).
struct GameConstantRow;
const GameConstantRow* GameConstants(std::size_t* count);
struct GameTextRow;
const GameTextRow* GameTexts(std::size_t* count);
// Gives a string of S3.EXE that only a table of ours points
// to storage of its own, and returns that.
std::uintptr_t AddTableString(std::uintptr_t address, const char* text);
}  // namespace s3re::game

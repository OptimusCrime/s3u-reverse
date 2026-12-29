#pragma once

// Which function of ours stands for a function of the original, S3.EXE:
//
//   S3RE_FUNCTION(0x00401f60, String::Eos);
//
// The address traces the function back to the original (re/functions.csv has a row for each,
// `python tools/inventory.py check`). In the program it only defines the variable that S3RE_CODE reads
// (game/call.h) and that host/code_targets.cpp uses for the function pointers in the game's tables; the
// linker leaves out every one that nothing uses.

#include "common/word_size.h"
#include "game/call.h"
#include "game/globals.h"

#include <cstdint>

#define S3RE_FUNCTION(address, function) S3RE_EXPORT_CODE(address, function)

// The same for a member function (`S3RE_METHOD(0x004faa70, CGameData::TileSlope);`): no data of the game names
// one, so there is no variable.
#define S3RE_METHOD(address, method) static_assert(true)

// The same for a function our tooling wraps (--seed, --fast, the recorder): `function` is the wrapper, which
// calls ours. Calls go through it with S3RE_CALL_TOOLED (tools/call_lint.py checks that).
#define S3RE_TOOLED_FUNCTION(address, function) S3RE_FUNCTION(address, function)

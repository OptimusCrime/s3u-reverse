#pragma once

// Which function of ours stands for a function of the original, S3.EXE:
//
//   S3RE_FUNCTION(0x00401f60, String::Eos);
//
// The address traces the function back to the original (re/functions.csv has a row for each,
// `python tools/inventory.py check`); in the program it does nothing. For a function our tooling wraps
// (tooling/wrapped.h) it names the wrapper.

#include "game/call.h"
#include "game/globals.h"

#include <cstdint>

#define S3RE_FUNCTION(address, function) static_assert(sizeof(&(function)) != 0)

// The same for a member function (`S3RE_METHOD(0x004faa70, CGameData::TileSlope);`), which may be private.
#define S3RE_METHOD(address, method) static_assert(true)

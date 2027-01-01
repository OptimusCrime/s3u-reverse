#pragma once

// Host mode: the program runs the game with S3.EXE's image as data and none of its code. HostRun (host/game_start.cpp)
// starts the game the way the C runtime's startup did.

// The program's start; does not return.
extern "C" int HostRun();

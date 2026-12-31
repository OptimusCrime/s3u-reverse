#pragma once

// Host mode: the program runs the game with S3.EXE's image as data and none of its code. HostRun (host/game_start.cpp)
// starts the game the way the C runtime's startup did.

#include "game/call.h"

#include <cstddef>
#include <cstdint>

namespace s3re::host {

// Points the function pointers in S3.EXE's data at our functions (host/data_relocation.cpp) and frees the image's
// block.
void Start();

// Our functions for the code addresses in S3.EXE's data, sorted
// (generated: host/code_targets.cpp).
struct CodeAddress {
    std::uintptr_t original;
    const std::uintptr_t* ours;
};
const CodeAddress* CodeTargets(std::size_t* count);

// Our function for the original one at `address`, or 0.
std::uintptr_t CodeTarget(std::uintptr_t address);

// Whether something can be run at this address: false for S3.EXE's code, which isn't there.
bool Provided(std::uintptr_t address);

}  // namespace s3re::host

// The C runtime's startup (WinMainCRTStartup 0x621bc6) for the host:
// initializers, WinMain, exit. Called by s3re_host.exe; does not return.
#ifndef S3RE_PORTABLE
extern "C" __declspec(dllexport) int HostRun();
#else  // (linked in)
extern "C" int HostRun();
#endif

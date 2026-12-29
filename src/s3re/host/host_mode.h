#pragma once

// Host mode: the program runs the game with S3.EXE's image as data and none of its code. The C runtime
// functions the game reaches get versions of ours (S3RE_HOST_CRT), and HostRun (host/game_start.cpp) starts
// the game the way the C runtime's startup did.

#include "game/call.h"

#include <cstdint>
#include <vector>

namespace s3re::host {

// One of the host's C runtime functions: the original function's address and ours.
struct Jump {
    const char* name;
    std::uintptr_t address;
    void* target;
};

// Sorts the host's C runtime functions into the table CodeTarget looks up, for the function pointers in
// S3.EXE's data (host/data_relocation.cpp), and frees the image's block. False if two have one address.
bool Start();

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

// A C runtime function of S3.EXE (status `platform`: not reimplemented) that we provide on top of today's C
// runtime.
struct CrtRegistrar {
    CrtRegistrar(const char* name, std::uintptr_t address, void* function);
};

}  // namespace s3re::host

#define S3RE_HOST_CRT(address, name, function) S3RE_EXPORT_CODE(address, &function)

// The C runtime's startup (WinMainCRTStartup 0x621bc6) for the host:
// initializers, WinMain, exit. Called by s3re_host.exe; does not return.
#ifndef S3RE_PORTABLE
extern "C" __declspec(dllexport) int HostRun();
#else  // (linked in)
extern "C" int HostRun();
#endif

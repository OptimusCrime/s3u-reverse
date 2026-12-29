#pragma once

// Host mode: s3re.dll inside s3re_host.exe instead of S3.EXE (stage 1 of
// docs/standalone_plan.md). The host has copied S3.EXE's image to 0x400000
// as data; here the code section is filled with `int 3`, every hook becomes
// a plain jump to our replacement, the C runtime functions the game reaches
// get host versions (S3RE_HOST_CRT), and HostRun starts the game the way
// the C runtime's startup did.

#include "common/word_size.h"
#include "game/call.h"

#include <cstdint>
#include <vector>

namespace s3re::host {

// True inside s3re_host.exe (the host sets S3RE_HOST before loading us).
bool Active();

// One of the host's C runtime functions: the original function's address and ours.
struct Jump {
    const char* name;
    std::uintptr_t address;
    void* target;
};

// Sorts the host's C runtime functions into the table CodeTarget looks up, for the function pointers in
// S3.EXE's data (host/data_relocation.cpp), and frees the image's block. False if two have one address.
bool Start();

// 64-bit build: our functions for the code addresses in S3.EXE's data, sorted
// (generated: host/code_targets.cpp).
struct CodeAddress {
    std::uintptr_t original;
    const std::uintptr_t* ours;
};
const CodeAddress* CodeTargets(std::size_t* count);

// Direct build: our function for the original one at `address`, or 0.
std::uintptr_t CodeTarget(std::uintptr_t address);

// Whether the host runs something at this address: one of our functions (the
// direct build's tables name them), a jump or a dispatched start (otherwise
// the code there is S3.EXE's, which the host doesn't run).
bool Provided(std::uintptr_t address);

// A C runtime function of S3.EXE (status `platform`: not reimplemented,
// the injected build runs the original) that the host provides on top of
// today's C runtime.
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

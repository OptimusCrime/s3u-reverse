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

// One jump to write: the original function's address and ours.
struct Jump {
    const char* name;
    std::uintptr_t address;
    void* target;
};

// Fills S3.EXE's code section with `int 3`, then writes a `jmp target` at
// every address of `jumps` and of the host's C runtime functions. Where two
// starts lie closer than a jump's 5 bytes, the earlier one keeps its
// `int 3` and is sent on by the breakpoint handler. Any other `int 3`
// reached means original code we don't provide: it is logged with its
// address and the process ends.
//
// The direct build (S3RE_DIRECT_CALLS) calls our functions directly and has
// no code range: the jumps become the table CodeTarget looks up, for the
// function pointers in S3.EXE's data (host/data_relocation.cpp).
bool InstallJumps(std::vector<Jump> jumps);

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

#if S3RE_64BIT()
#define S3RE_HOST_CRT(address, name, function) S3RE_EXPORT_CODE(address, &function)
#else
#define S3RE_HOST_CRT(address, name, function) \
    S3RE_EXPORT_CODE(address, &function); \
    static ::s3re::host::CrtRegistrar s3re_host_crt_##name{#name, address, reinterpret_cast<void*>(&function)}
#endif

// The C runtime's startup (WinMainCRTStartup 0x621bc6) for the host:
// initializers, WinMain, exit. Called by s3re_host.exe; does not return.
#ifndef S3RE_PORTABLE
extern "C" __declspec(dllexport) int __cdecl HostRun();
#else  // (linked in)
extern "C" int __cdecl HostRun();
#endif

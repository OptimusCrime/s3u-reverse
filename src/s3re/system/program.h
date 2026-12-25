#pragma once

// The program, its libraries, errors and what it tells a debugger.

#include <cstdint>

namespace s3re {

// Functions (Windows' own names: system/program.cpp).

// The calling thread's last error, in Windows' numbers.
std::uint32_t LastSystemError();
// Sets it.
void SetLastSystemError(std::uint32_t error);
// The system's text for an error.
std::uint32_t ErrorText(std::uint32_t flags, const void* source, std::uint32_t id, std::uint32_t language,
                        char* buffer, std::uint32_t size, void* arguments);
// Which errors the system shows in windows of its own.
std::uint32_t SetErrorWindows(std::uint32_t mode);
// A text for a debugger; nobody sees it otherwise.
void TellDebugger(const char* text);
// Loads a library of the system.
void* OpenLibrary(const char* name);
// Gives it back.
int CloseLibrary(void* module);
// A function of it by its name.
void* FunctionInLibrary(void* module, const char* name);
// A library that is loaded; null: the program itself.
void* LoadedLibrary(const char* name);
// Its file.
std::uint32_t FileOfLibrary(const void* module, char* buffer, std::uint32_t size);
// Which system this is, as a SystemVersion.
int DescribeSystem(void* info);
// The processors and the size of a memory page.
void DescribeComputer(void* info);
// The user's name.
int NameOfUser(char* buffer, std::uint32_t* size);
// Opens a file with the user's program for it.
int OpenForUser(void* info);
// Gives memory back that the system handed out.
void* FreeSystemMemory(void* memory);
// Starts the system's component library for this thread.
std::int32_t StartComponents(void* reserved);
// Ends that.
void StopComponents();
// Makes an object of a component.
std::int32_t NewComponent(const void* clsid, void* outer, std::uint32_t context, const void* iid, void** out);
// A number nobody else has (16 bytes).
std::int32_t NewUniqueNumber(void* guid);
// That as a text.
std::int32_t TextOfUniqueNumber(const void* uuid, char** text);
// Gives the text back.
std::int32_t FreeUniqueNumberText(char** text);

}  // namespace s3re

#pragma once

// What a HANDLE of the portable Windows functions points to (windows_*.cpp).

#include "windows.h"

#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <mutex>
#include <string>

namespace s3re::portable {

// An object behind handles. DuplicateHandle gives the same pointer again.
struct Object {
    virtual ~Object() = default;
    int handles = 1;

    // For waiting (all under one lock, windows_objects.cpp): whether a wait
    // for it ends now, and what the end of a wait changes.
    virtual bool Signalled() { return false; }
    virtual void Taken() {}
};

// The one lock of all objects, and what is told when one of them changes.
std::mutex& Lock();
std::condition_variable& Changed();
// WaitForMultipleObjects that also ends (with WAIT_OBJECT_0 + count) when `other`,
// asked under the lock, says so.
DWORD WaitForObjectsOr(DWORD count, const HANDLE* handles, BOOL all, DWORD milliseconds,
                       const std::function<bool()>& other);

// Runs `work` on the thread that has the window and waits for it (windows_window.cpp).
void OnWindowThread(const std::function<void()>& work);
// The size of the game's screen (the picture in the window), and a new one.
SIZE GameScreen();
void SetGameScreen(int width, int height);
// For scripts: a message for the game's window as if the mouse was at `at`, and no more
// messages from the real mouse and keyboard. False without a window.
bool GiveToWindow(UINT message, WPARAM wParam, LPARAM lParam, POINT at);
void DropRealInput();
// The movement of the mouse, for DirectInput (direct_input.cpp).
void SetMouseMovement(std::function<void(int x, int y)> moved);
// A resource of S3.EXE: its bytes, or null.
const std::uint8_t* ResourceOf(unsigned type, unsigned name, std::size_t* bytes);

struct File : Object {
    ~File() override;
    int number = -1;  // open()'s; no FILE*, whose buffer has no use here
    std::filesystem::path path;
};

// The object of a handle, or null (with ERROR_INVALID_HANDLE) if it is none
// or of another kind.
template <typename T>
T* ObjectOf(HANDLE handle) {
    T* const object = handle == nullptr || handle == INVALID_HANDLE_VALUE || handle == GetCurrentProcess() ||
                              handle == GetCurrentThread()
                          ? nullptr
                          : dynamic_cast<T*>(static_cast<Object*>(handle));
    if (object == nullptr) {
        SetLastError(ERROR_INVALID_HANDLE);
    }
    return object;
}

// Texts: code page 1252 (the game's) and Unicode.
char32_t WideOf(char c);
std::string Utf8Of(const char* text);
std::string FromUtf8(const std::string& text);
bool SameLetters(const std::string& a, const std::string& b);  // whatever their case

// A path of the game's as the file system has it: an existing file is found
// whatever the case of its letters.
std::filesystem::path FileOf(const char* path);
std::string GamePath(const std::filesystem::path& path);

// Windows' way to hand out a text: its length, or the size it needs.
DWORD CopyOut(const std::string& text, char* buffer, DWORD size);

FILETIME FileTimeOf(std::int64_t secondsSince1970);

// S3RE_PORTABLE_TRACE=1: files opened, objects made and the game's debug texts
// go into the log.
bool Tracing();

// What ExitProcess calls before the program ends.
void SetExitHandler(void (*handler)());
// GetCommandLineA's answer.
void SetCommandLine(int count, char** arguments);

}  // namespace s3re::portable

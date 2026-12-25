// Windows' own functions for drawing_check.cpp, which has our headers.

#include <windows.h>

#include <initializer_list>

void* WindowsFunction(const char* name) {
    for (const wchar_t* const library : {L"gdi32.dll", L"user32.dll"}) {
        if (const FARPROC function = GetProcAddress(LoadLibraryW(library), name)) {
            return reinterpret_cast<void*>(function);
        }
    }
    return nullptr;
}

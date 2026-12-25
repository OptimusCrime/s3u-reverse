// Windows functions the portable program has no replacement for yet: a call
// says which one and ends the program, so that no check passes without it.

#include "windows.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {

[[noreturn]] void NotProvided(const char* name) {
    std::fprintf(stderr, "s3re: the portable program has no %s yet\n", name);
    std::fflush(nullptr);
    std::_Exit(99);
}

}  // namespace

// The videos (no player for them here): each ends as soon as it is played.
BOOL mciGetErrorStringA(DWORD, LPSTR text, UINT size) { return std::snprintf(text, size, "no videos") > 0; }
DWORD mciSendStringA(LPCSTR command, LPSTR result, UINT size, HWND window) {
    constexpr UINT kMciNotify = 0x3b9;  // MM_MCINOTIFY
    constexpr WPARAM kSuccessful = 1;   // MCI_NOTIFY_SUCCESSFUL
    if (result != nullptr && size > 0) {
        std::snprintf(result, size, "0");
    }
    if (std::strncmp(command, "play", 4) == 0 && window != nullptr) {
        PostMessageA(window, kMciNotify, kSuccessful, 1);
    }
    return 0;
}
void RaiseException(DWORD, DWORD, DWORD, const ULONG_PTR*) { NotProvided("RaiseException"); }
BOOL ShellExecuteExA(struct SHELLEXECUTEINFOA*) {
    SetLastError(ERROR_FILE_NOT_FOUND);  // (the manual)
    return FALSE;
}
LONG UuidToStringA(const GUID* id, BYTE** text) {
    unsigned char bytes[16];
    std::memcpy(bytes, id, sizeof(bytes));
    // The first three parts are numbers, lowest byte first; the rest is written as it is.
    static constexpr int kOrder[] = {3, 2, 1, 0, -1, 5, 4, -1, 7, 6, -1, 8, 9, -1, 10, 11, 12, 13, 14, 15};
    std::string out;
    for (const int k : kOrder) {
        char part[3] = "-";
        if (k >= 0) {
            std::snprintf(part, sizeof(part), "%02x", bytes[k]);
        }
        out += part;
    }
    auto* const copy = static_cast<BYTE*>(std::malloc(out.size() + 1));
    std::memcpy(copy, out.c_str(), out.size() + 1);
    *text = copy;
    return 0;
}
LONG RpcStringFreeA(BYTE** text) {
    std::free(*text);
    *text = nullptr;
    return 0;
}

// Windows functions the portable program has no replacement for yet: a call
// says which one and ends the program, so that no check passes without it.

#include "windows.h"

#include "host/films/film_player.h"
#include "objects.h"
#include "platform/platform.h"
#include "shellapi.h"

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

bool g_documentsStayClosed = false;

}  // namespace

void KeepDocumentsClosed() { g_documentsStayClosed = true; }

// Films and spoken briefings: our own player.
BOOL mciGetErrorStringA(DWORD error, LPSTR text, UINT size) { return s3re::films::GetErrorStringA(error, text, size); }
DWORD mciSendStringA(LPCSTR command, LPSTR result, UINT size, HWND window) {
    return s3re::films::SendStringA(command, result, size, window);
}
void RaiseException(DWORD, DWORD, DWORD, const ULONG_PTR*) { NotProvided("RaiseException"); }
// The manual and the tips: "open" with the page's whole path is all the game asks for.
BOOL ShellExecuteExA(SHELLEXECUTEINFOA* info) {
    if (g_documentsStayClosed || info->lpFile == nullptr ||
        !s3re::platform::OpenDocument(s3re::portable::FileOf(info->lpFile).string())) {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return FALSE;
    }
    return TRUE;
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

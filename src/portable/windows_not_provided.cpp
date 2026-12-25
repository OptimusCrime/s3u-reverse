// Films and spoken briefings under Windows' names: our own player.

#include "windows.h"

#include "host/films/film_player.h"

BOOL mciGetErrorStringA(DWORD error, LPSTR text, UINT size) { return s3re::films::GetErrorStringA(error, text, size); }
DWORD mciSendStringA(LPCSTR command, LPSTR result, UINT size, HWND window) {
    return s3re::films::SendStringA(command, result, size, window);
}

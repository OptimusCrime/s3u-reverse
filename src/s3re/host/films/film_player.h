// The player for the game's films and spoken briefings, in place of Windows' MCI players: the
// films' codec is an old 32-bit DLL, which no 64-bit program and no other system can use.
#pragma once

#include <windows.h>

namespace s3re::films {

// mciSendStringA with the commands the game sends (CDrawer::PlayVideo 0x4988d0, StopVideo 0x498d60,
// PlayBriefingAudio 0x4977c0, StopBriefingAudio 0x4979e0). A film fills the 640x480 screen the game
// has set for it.
DWORD __stdcall SendStringA(const char* command, char* answer, UINT size, HWND window);
BOOL __stdcall GetErrorStringA(DWORD error, char* text, UINT size);

// Whether the game is to use it: always in a 64-bit program; in a 32-bit one with S3RE_OWN_FILMS=1.
bool UseOwnFilms();

}  // namespace s3re::films

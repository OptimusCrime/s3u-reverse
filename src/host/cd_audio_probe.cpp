// s3re_cdaudio_probe: runs one scenario of MCI cdaudio commands against GOG's
// _INMM.dll or against our emulated device (cd_audio.cpp) and prints every
// call's result and every MM_MCINOTIFY that arrives, so the two can be
// compared line by line (docs/standalone_plan.md, "Decisions": _INMM.dll is
// replaced by ours and checked against GOG's).
//
//   s3re_cdaudio_probe gog  <game folder>   (GOG's DLL, loaded from there)
//   s3re_cdaudio_probe ours <game folder>
//
// Scenario: open, TMSF, number of tracks, a play with MCI_NOTIFY stopped
// after 1.5 s, a play with notify superseded by a second play with notify,
// a play without notify over one with notify, a play of the last 2 s of
// nothing (a track without a file), then close; after each step 1 s of
// message pumping. Plays track 2 and later.

#include "host/cd_audio.h"

#include <windows.h>

#include <mmsystem.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>

namespace {

using SendFn = s3re::host_exe::SendCommandFn;
SendFn g_send = nullptr;
HWND g_window = nullptr;
DWORD g_start = 0;

LRESULT CALLBACK Proc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == MM_MCINOTIFY) {
        std::printf("  notify wParam %u lParam %ld\n", static_cast<unsigned>(wParam), static_cast<long>(lParam));
        return 0;
    }
    return DefWindowProcA(hwnd, message, wParam, lParam);
}

void Pump(DWORD milliseconds) {
    const DWORD end = GetTickCount() + milliseconds;
    while (static_cast<long>(end - GetTickCount()) > 0) {
        MSG msg;
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            DispatchMessageA(&msg);
        }
        Sleep(10);
    }
}

void Log(const char* format, ...) {
    va_list args;
    va_start(args, format);
    std::vprintf(format, args);
    va_end(args);
    std::printf("\n");
}

MCIERROR Send(const char* what, MCIDEVICEID device, UINT message, DWORD_PTR flags, void* parameters) {
    const MCIERROR result = g_send(device, message, flags, reinterpret_cast<DWORD_PTR>(parameters));
    std::printf("%s: result %lu\n", what, static_cast<unsigned long>(result));
    return result;
}

MCIERROR Play(const char* what, MCIDEVICEID device, int from, int to, bool notify) {
    MCI_PLAY_PARMS play = {};
    play.dwCallback = reinterpret_cast<DWORD_PTR>(g_window);
    play.dwFrom = MCI_MAKE_TMSF(from, 0, 0, 0);
    play.dwTo = MCI_MAKE_TMSF(to, 0, 0, 0);
    return Send(what, device, MCI_PLAY, MCI_FROM | MCI_TO | (notify ? MCI_NOTIFY : 0), &play);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: s3re_cdaudio_probe gog|ours <game folder>\n");
        return 2;
    }
    const std::string gameDir = argv[2];
    SetCurrentDirectoryA(gameDir.c_str());
    if (std::strcmp(argv[1], "gog") == 0) {
        HMODULE dll = LoadLibraryA((gameDir + "\\_INMM.dll").c_str());
        g_send = dll ? reinterpret_cast<SendFn>(GetProcAddress(dll, "mciSendCommandA")) : nullptr;
    } else {
        s3re::host_exe::CdAudioSetup(std::wstring(gameDir.begin(), gameDir.end()), &Log);
        g_send = &s3re::host_exe::CdAudioSendCommand;
    }
    if (g_send == nullptr) {
        std::printf("no mciSendCommandA\n");
        return 1;
    }
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = Proc;
    windowClass.hInstance = GetModuleHandleA(nullptr);
    windowClass.lpszClassName = "s3re_cdaudio_probe";
    RegisterClassA(&windowClass);
    g_window = CreateWindowA("s3re_cdaudio_probe", "", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    g_start = GetTickCount();

    MCI_OPEN_PARMSA open = {};
    open.dwCallback = reinterpret_cast<DWORD_PTR>(g_window);
    open.lpstrDeviceType = "cdaudio";
    Send("open", 0, MCI_OPEN, MCI_OPEN_TYPE | MCI_OPEN_SHAREABLE, &open);
    const MCIDEVICEID device = open.wDeviceID;
    std::printf("device %u\n", device);
    MCI_SET_PARMS set = {};
    set.dwTimeFormat = MCI_FORMAT_TMSF;
    Send("set tmsf", device, MCI_SET, MCI_SET_TIME_FORMAT, &set);
    MCI_STATUS_PARMS status = {};
    status.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
    Send("status tracks", device, MCI_STATUS, MCI_STATUS_ITEM, &status);
    std::printf("tracks %lu\n", static_cast<unsigned long>(status.dwReturn));
    status.dwItem = MCI_STATUS_MODE;
    Send("status mode", device, MCI_STATUS, MCI_STATUS_ITEM, &status);
    std::printf("mode %lu\n", static_cast<unsigned long>(status.dwReturn));

    Play("play 2..3 notify", device, 2, 3, true);
    Pump(1500);
    status.dwItem = MCI_STATUS_MODE;
    Send("status mode (playing)", device, MCI_STATUS, MCI_STATUS_ITEM, &status);
    std::printf("mode %lu\n", static_cast<unsigned long>(status.dwReturn));
    Send("stop", device, MCI_STOP, 0, nullptr);
    Pump(1000);

    Play("play 3..4 notify", device, 3, 4, true);
    Pump(500);
    Play("play 4..5 notify (supersedes)", device, 4, 5, true);
    Pump(1000);
    Play("play 5..6 without notify", device, 5, 6, false);
    Pump(1000);
    Send("stop", device, MCI_STOP, 0, nullptr);
    Pump(500);
    Play("play 2..3 notify, then close", device, 2, 3, true);
    Pump(500);
    Send("close", device, MCI_CLOSE, 0, nullptr);
    Pump(1000);
    std::printf("done\n");
    return 0;
}

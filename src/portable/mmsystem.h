#pragma once

// The CD audio part of <mmsystem.h> (MCI), for systems that don't have it:
// see portable/windows.h. host/cd_audio.h answers these commands.

#include "windows.h"

using MCIDEVICEID = UINT;
using MCIERROR = DWORD;

constexpr DWORD MCIERR_BASE = 256;
constexpr DWORD MCIERR_UNSUPPORTED_FUNCTION = MCIERR_BASE + 18;
constexpr DWORD MCI_NOTIFY = 1;
constexpr DWORD MCI_FROM = 4;
constexpr DWORD MCI_TO = 8;
constexpr DWORD MCI_STATUS_ITEM = 0x100;
constexpr DWORD MCI_OPEN_SHAREABLE = 0x100;
constexpr DWORD MCI_SET_TIME_FORMAT = 0x400;
constexpr DWORD MCI_OPEN_TYPE = 0x2000;
constexpr DWORD MCI_STATUS_NUMBER_OF_TRACKS = 3;
constexpr DWORD MCI_FORMAT_TMSF = 10;
constexpr DWORD MCI_MAKE_TMSF(DWORD track, DWORD minute, DWORD second, DWORD frame) {
    return (track & 0xff) | (minute & 0xff) << 8 | (second & 0xff) << 16 | (frame & 0xff) << 24;
}

#pragma pack(push, 1)
struct MCI_OPEN_PARMSA {
    DWORD_PTR dwCallback;
    MCIDEVICEID wDeviceID;
    LPCSTR lpstrDeviceType;
    LPCSTR lpstrElementName;
    LPCSTR lpstrAlias;
};
struct MCI_PLAY_PARMS {
    DWORD_PTR dwCallback;
    DWORD dwFrom;
    DWORD dwTo;
};
struct MCI_SET_PARMS {
    DWORD_PTR dwCallback;
    DWORD dwTimeFormat;
    DWORD dwAudio;
};
struct MCI_STATUS_PARMS {
    DWORD_PTR dwCallback;
    DWORD_PTR dwReturn;
    DWORD dwItem;
    DWORD dwTrack;
};
#pragma pack(pop)

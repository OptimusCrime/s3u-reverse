#pragma once

// The CD audio part of <mmsystem.h> (MCI), for systems that don't have it:
// see portable/windows.h. host/cd_audio.h answers these commands.

#include "windows.h"

using MCIDEVICEID = UINT;
using MCIERROR = DWORD;

constexpr DWORD MCIERR_BASE = 256;
constexpr DWORD MCIERR_UNSUPPORTED_FUNCTION = MCIERR_BASE + 18;
constexpr DWORD MCIERR_MISSING_PARAMETER = MCIERR_BASE + 17;
constexpr DWORD MCIERR_DEVICE_NOT_READY = MCIERR_BASE + 20;
constexpr DWORD MCIERR_OUTOFRANGE = MCIERR_BASE + 26;
constexpr DWORD MCIERR_BAD_TIME_FORMAT = MCIERR_BASE + 37;
constexpr UINT MCI_OPEN = 0x803;
constexpr UINT MCI_CLOSE = 0x804;
constexpr UINT MCI_PLAY = 0x806;
constexpr UINT MCI_STOP = 0x808;
constexpr UINT MCI_PAUSE = 0x809;
constexpr UINT MCI_SET = 0x80d;
constexpr UINT MCI_STATUS = 0x814;
constexpr UINT MM_MCINOTIFY = 0x3b9;
constexpr DWORD MCI_NOTIFY_SUCCESSFUL = 1;
constexpr DWORD MCI_NOTIFY_SUPERSEDED = 2;
constexpr DWORD MCI_NOTIFY_ABORTED = 4;
constexpr DWORD MCI_OPEN_TYPE_ID = 0x1000;
constexpr DWORD MCI_STATUS_MODE = 4;
constexpr DWORD MCI_STATUS_MEDIA_PRESENT = 5;
constexpr DWORD MCI_STATUS_READY = 7;
constexpr DWORD MCI_STATUS_CURRENT_TRACK = 8;
constexpr DWORD MCI_FORMAT_MILLISECONDS = 0;
constexpr DWORD MCI_FORMAT_MSF = 2;
constexpr DWORD MCI_MODE_STOP = 525;
constexpr DWORD MCI_MODE_PLAY = 526;
constexpr DWORD MCI_TMSF_TRACK(DWORD position) { return position & 0xff; }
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
struct MCI_GENERIC_PARMS {
    DWORD_PTR dwCallback;
};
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

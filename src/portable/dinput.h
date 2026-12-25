#pragma once

// The part of DirectInput (version 3) that the game's code uses, for systems
// that don't have it: see portable/windows.h.

#include "windows.h"

struct DIDEVICEOBJECTDATA {
    DWORD dwOfs;
    DWORD dwData;
    DWORD dwTimeStamp;
    DWORD dwSequence;
};
struct DIPROPHEADER {
    DWORD dwSize;
    DWORD dwHeaderSize;
    DWORD dwObj;
    DWORD dwHow;
};
struct DIPROPDWORD {
    DIPROPHEADER diph;
    DWORD dwData;
};
struct _DIOBJECTDATAFORMAT {
    const GUID* pguid;
    DWORD dwOfs;
    DWORD dwType;
    DWORD dwFlags;
};
using DIOBJECTDATAFORMAT = _DIOBJECTDATAFORMAT;
struct _DIDATAFORMAT {
    DWORD dwSize;
    DWORD dwObjSize;
    DWORD dwFlags;
    DWORD dwDataSize;
    DWORD dwNumObjs;
    DIOBJECTDATAFORMAT* rgodf;
};
using DIDATAFORMAT = _DIDATAFORMAT;

constexpr DWORD DISCL_NONEXCLUSIVE = 2;
constexpr DWORD DISCL_FOREGROUND = 4;
constexpr DWORD DIGDD_PEEK = 1;
constexpr DWORD DIPH_DEVICE = 0;
constexpr HRESULT DIERR_INPUTLOST = static_cast<HRESULT>(0x8007001e);
constexpr HRESULT DIERR_NOTACQUIRED = static_cast<HRESULT>(0x8007000c);
constexpr DWORD DIMOFS_X = 0;
constexpr DWORD DIMOFS_Y = 4;
#define DIPROP_BUFFERSIZE (*reinterpret_cast<const GUID*>(1))

// The interfaces' functions the game calls, at their places in the table.
struct IDirectInputDeviceA : IUnknown {
    virtual HRESULT __stdcall GetCapabilities(void* capabilities) = 0;
    virtual HRESULT __stdcall EnumObjects(void* callback, void* context, DWORD flags) = 0;
    virtual HRESULT __stdcall GetProperty(REFGUID property, DIPROPHEADER* value) = 0;
    virtual HRESULT __stdcall SetProperty(REFGUID property, const DIPROPHEADER* value) = 0;
    virtual HRESULT __stdcall Acquire() = 0;
    virtual HRESULT __stdcall Unacquire() = 0;
    virtual HRESULT __stdcall GetDeviceState(DWORD bytes, void* state) = 0;
    virtual HRESULT __stdcall GetDeviceData(DWORD bytes, DIDEVICEOBJECTDATA* data, DWORD* count, DWORD flags) = 0;
    virtual HRESULT __stdcall SetDataFormat(const DIDATAFORMAT* format) = 0;
    virtual HRESULT __stdcall SetEventNotification(HANDLE event) = 0;
    virtual HRESULT __stdcall SetCooperativeLevel(HWND window, DWORD flags) = 0;
};
struct IDirectInputA : IUnknown {
    virtual HRESULT __stdcall CreateDevice(REFGUID device, IDirectInputDeviceA** result, IUnknown* outer) = 0;
};
HRESULT __stdcall DirectInputCreateA(HINSTANCE instance, DWORD version, IDirectInputA** result, IUnknown* outer);

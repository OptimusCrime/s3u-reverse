#pragma once

// The SDK's DirectInput declarations, in the version S3.EXE uses: DirectX 3
// (CDirectInputDevice::Create 0x5b9ec0 calls DirectInputCreateA with
// 0x300 at 0x5b9f19). The version decides the structs' sizes: with 0x800 a
// DIDEVICEOBJECTDATA would have 20 bytes instead of the 16 that
// CDIMouse::HasBufferedData / ReadBufferedData pass (push 10h, 0x5ba26a).
// Include this header before anything else that includes <dinput.h>.

#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0300
#endif
static_assert(DIRECTINPUT_VERSION == 0x0300, "S3.EXE uses DirectInput 3");

#include <windows.h>

#include <dinput.h>

static_assert(sizeof(DIDEVICEOBJECTDATA) == 16, "CDIMouse passes 16 (0x5ba26a)");
static_assert(sizeof(DIPROPHEADER) == 0x10, "the header size in CreateMouse's DIPROPDWORD (0x404f18)");
static_assert(sizeof(DIPROPDWORD) == 0x14, "CreateMouse's DIPROPDWORD (0x404f18)");
static_assert(sizeof(void*) != 4 || sizeof(DIDATAFORMAT) == 0x18, "c_dfDIMouse's dwSize (0x62ef60)");
static_assert(sizeof(GUID) == 16);

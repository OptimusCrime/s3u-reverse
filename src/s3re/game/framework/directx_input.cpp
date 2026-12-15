// The DirectInput wrappers (DirectX\Dxbase.cpp, DirectX\dinput.cpp; RTTI
// and string names): DirectX::CDirectInputException, the error handler's
// CheckResult, DirectX::CDirectInputDevice and the mouse device
// DirectX::CDIMouse (buffered mouse data, signalled through an event).
//
// CDirectInputException::CDirectInputException (0x005b9160): (hr, where,
//   mostDerived) ret 0Ch: if mostDerived, +4 = vbtable 0x65cc54; the
//   message string("") through two temporaries (allocator bytes: the low
//   byte of mostDerived); CRunTimeError(message, 0) (0x614c60); the message
//   destroyed (split, erase, free; inlined); +0x18 = hr, +0x1c = where,
//   vtable 0x65cc4c; then GetDescription() into a temporary that is
//   destroyed again (a removed log call). EAX = this. The same code as
//   CDirectSoundException's constructor (directx_sound_files.cpp).
// CDirectInputException::GetDescription (0x005b95c0, vtable slot 1):
//   (string* result) ret 4: result = "DirectInput Error " +
//   ErrorCodeToString(hr) + " occured at " + where (the two texts built
//   through the out-of-line constructors 0x407a50 / 0x4078a0, then
//   operator+ 0x4077f0 twice and 0x437480); the five temporaries destroyed
//   with the out-of-line erase. EAX = result.
// CDirectInputException::ErrorCodeToString (0x005b98e0): ECX = result,
//   EDX = the HRESULT (a compiler-generated __fastcall helper, plain ret):
//   the first entry of the (code, name) table 0x79e788..0x79e8d8 with that
//   code gives the name; else "Unknown Error Code #" + _itoa(code, 16)
//   (0x6213aa into a 16-byte buffer, operator+ 0x401c70). EAX = result.
// CDirectPlayException::ErrorCodeToString (0x005c0430, Ddraw.cpp; was
//   Render_sub_5c0430): the same code with the DirectPlay table
//   0x7a03b0..0x7a0520 (46 pairs, DP_OK, DPERR_*).
// The DirectPlay and DirectDraw exceptions are the same class compiled
//   twice more (ddraw-r13; same layout, 0x20 bytes):
//   CDirectPlayException::CDirectPlayException (0x005bfdb0): vbtable
//     0x65ce30, vtable 0x65ce28, its GetDescription called for the removed
//     log; GetDescription (0x005c0110): "DirectPlay Error " (0x7a08dc).
//   CDirectDrawException::CDirectDrawException (0x005be180): vbtable
//     0x65cd74, vtable 0x65cd6c; GetDescription (0x005be4e0): "DirectDraw
//     Error " (0x7a0004); ErrorCodeToString (0x005be800, was
//     Net_sub_5be800): the table 0x79f498..0x79f798 (96 pairs, DD_OK,
//     DDERR_*).
// CDirectInputErrorHandler::CheckResult (0x005b9bb0): (hr, where) ret 8,
//   `this` unused: hr == 0: nothing; hr < 0: a CDirectInputException (0x20
//   bytes, operator new; constructor with (hr, where, 1)) is thrown
//   (ThrowInfo 0x681ac0; a null block is thrown as a null pointer); hr > 0:
//   "Special return code from DirectInput: " + ErrorCodeToString(hr) +
//   " at " + where is built and destroyed again (a removed log call).
//   EAX = hr.
// CDirectInputDevice::CDirectInputDevice (0x005b9d80): CObject(); vtable
//   0x65cc84; CWaitable(+4; 0, 0) (0x60bf50), its vtable 0x65cc74; +0x18 =
//   +0x1c = 0; vtables 0x65cc6c (+0) and 0x65cc60 (+8, the CWin32Handle
//   part). EAX = this.
// ~CDirectInputDevice (0x005b9e40): the vtables again; Release() when the
//   device (+0x1c) is set; ~CWin32Waitable (0x60bfe0) on the handle part
//   (+8); ~CObject. EAX = ~CObject's (callers ignore it).
// CDirectInputDevice::Create (0x005b9ec0): (const GUID& device) ret 4:
//   LoadLibraryA("dinput.dll") and GetProcAddress("DirectInputCreateA"),
//   each failure checked as E_NOINTERFACE ("CDirectInputDevice::Create.1" /
//   ".2"); DirectInputCreateA(application +8 (the instance), 0x300
//   (DIRECTINPUT_VERSION), &+0x18, 0) checked as ".3";
//   IDirectInput::CreateDevice(device, &local, 0) (COM slot 3) checked as
//   ".4"; +0x1c = local; IDirectInput::Release (slot 2); +0x18 = 0. EAX =
//   Release's.
// Release (0x005b9f70): IDirectInputDevice::Release (+0x1c); +0x1c = +0x18
//   = 0; EAX = 0.
// The DI* members call one IDirectInputDevice method with their arguments
//   and return CheckResult(hr, "CDirectInputDevice::<name>") (= hr):
//   DIAcquire 0x5b9f90 (slot 7), DIUnacquire 0x5b9fb0 (8), DIGetDeviceData
//   0x5b9fd0 (10; 4 arguments), DISetCooperativeLevel 0x5ba010 (13; 2),
//   DISetDataFormat 0x5ba040 (11; 1, its error text says
//   "CDirectInputFormat::"), DISetEventNotification 0x5ba070 (12; 1),
//   DISetProperty 0x5ba0a0 (6; 2).
//
// DirectX::CDIMouse::CDIMouse (0x005ba0d0): CDirectInputDevice(); +0x20 =
//   0; vtables 0x65cca8 (+0), 0x65cc98 (+4), 0x65cc8c (+8); +0x20 = a new
//   Win32::CEvent (0x14 bytes; constructor 0x60c510; a null block reports
//   "lpEvent" through ThrowOutOfMemory 0x610960, dinput.cpp line 257);
//   CEvent::Create(0, 0, 0, 0) (0x60c530); the handle part's Set(event's
//   handle (0x618250 on event +4), 0) (0x60bf00). EAX = this.
// ~CDIMouse (0x005ba1c0): the vtables again; the event's deleting
//   destructor through its handle part (+4, slot 0 with 1) when set;
//   ~CDirectInputDevice. EAX = its (callers ignore it).
// CDIMouse::Initialize (0x005ba230): Create(GUID_SysMouse 0x65b388);
//   DISetDataFormat(c_dfDIMouse 0x62ef60); DISetEventNotification(the
//   event's handle). EAX = the last call's.
// CDIMouse::HasBufferedData (0x005ba260): DIGetDeviceData(16 (the size of
//   a DIDEVICEOBJECTDATA), 0, &count, DIGDD_PEEK) with count = -1 (as many
//   as there are); EAX = count != 0.
// CDIMouse::ReadBufferedData (0x005ba290): (data, count, flags) ret 0Ch:
//   DIGetDeviceData(16, data, &count (the argument's own slot), flags);
//   EAX = the count read.
//
// Allocator bytes (docs/reimplementation_notes.md): ErrorCodeToString's
// result and GetDescription's result get the byte of an uninitialized
// local of the original; they are never read (emulator specs ignore them).
// Freed temporaries get 0.

#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "game/call.h"

#include <cstddef>
#include <cstdint>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
char* __cdecl Crt_ultoa(std::uint32_t value, char* buffer, std::uint32_t radix);  // ../msvc6/crt_convert.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::int32_t __fastcall DirectX_CDirectInputErrorHandler_CheckResult(void* /*self*/, void* /*edx*/, std::int32_t hr,
                                                                     const char* where);  // framework/directx_input.cpp
void* __fastcall Win32_CObject_Construct(void* self, void* /*edx*/);                      // framework/win32_classes.cpp
void* __fastcall Win32_CWaitable_Construct(void* self, void* /*edx*/, std::uint32_t handle,
                                           std::uint32_t b);                             // framework/win32_classes.cpp
std::uint32_t __fastcall DirectX_CDirectInputDevice_Release(void* self, void* /*edx*/);  // framework/directx_input.cpp
std::uint32_t __fastcall Win32_CWin32Waitable_Destroy(void* self, void*);    // framework/win32_thread_destructors.cpp
void __fastcall Win32_CObject_Destroy(void* self, void* /*edx*/);            // framework/win32_classes.cpp
std::uint8_t* __cdecl DirectX_GetApplication();                              // framework/directx_gamebase.cpp
std::uint32_t __fastcall Win32_CEvent_Construct(void* self, void* /*edx*/);  // framework/framework_small.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // framework/win32_errors.cpp
std::uint32_t __fastcall Win32_CEvent_Create(void* self, void* /*edx*/, std::uint32_t security,
                                             std::uint32_t manualReset, std::uint32_t initialState,
                                             std::uint32_t name);  // framework/win32_synchronize.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);     // framework/folded_getters.cpp
std::uint32_t __fastcall Win32_CWin32Handle_Set(void* self, void* /*edx*/, std::uint32_t handle,
                                                std::uint32_t owned);  // framework/framework_small.cpp

// win32_exceptions.cpp
void* __fastcall Win32_CRunTimeError_Construct(void* self, void* edx, const msvc6::String* msg,
                                               std::uint32_t mostDerived);

namespace {

using framework::CallEraseAndFree;
using framework::CException;
using framework::CWaitable;
using framework::EraseAndFree;
using framework::MakeEmpty;
using msvc6::String;

#pragma pack(push, 1)
// DirectX::CDirectInputException (0x20 bytes, vtable 0x65cc4c: 0 scalar
// deleting destructor, 1 GetDescription; virtual base Win32::CRunTimeError
// via the vbtable 0x65cc54).
struct CDirectInputException {
    CException base;      // +0x00
    std::int32_t result;  // +0x18 the HRESULT
    const char* where;    // +0x1c the call's name ("CDirectInputDevice::DIAcquire", ...)
};
static_assert(offsetof(CDirectInputException, result) == 0x18);
static_assert(sizeof(CDirectInputException) == 0x20);

// DirectX::CDirectInputDevice (0x20 bytes): a CObject with a CWaitable at
// +4 (whose handle part at +8 is the device's event handle), the
// IDirectInput while Create runs and the IDirectInputDevice.
struct CDirectInputDevice {
    std::uint32_t vtable;  // +0x00
    CWaitable waitable;    // +0x04 (its CWin32Handle at +0x08)
    void* directInput;     // +0x18 IDirectInput (only during Create)
    void* device;          // +0x1c IDirectInputDevice
};
static_assert(offsetof(CDirectInputDevice, waitable) == 0x04);
static_assert(offsetof(CDirectInputDevice, directInput) == 0x18);
static_assert(sizeof(CDirectInputDevice) == 0x20);

// DirectX::CDIMouse (0x24 bytes): the mouse device and the event DirectInput
// signals when buffered data arrives.
struct CDIMouse {
    CDirectInputDevice base;  // +0x00
    std::uint8_t* event;      // +0x20 Win32::CEvent (0x14 bytes; its CWin32Handle at +4)
};
static_assert(offsetof(CDIMouse, event) == 0x20);
#pragma pack(pop)

constexpr std::uintptr_t kObjectConstruct = 0x00610320;    // Win32::CObject::CObject
constexpr std::uintptr_t kObjectDestroy = 0x00610330;      // Win32::CObject::~CObject
constexpr std::uintptr_t kWaitableConstruct = 0x0060bf50;  // Win32::CWaitable::CWaitable(a, b) ret 8
constexpr std::uintptr_t kWaitableDestroy = 0x0060bfe0;    // Win32::CWin32Waitable::~CWin32Waitable (on +4)
constexpr std::uintptr_t kEventConstruct = 0x0060c510;     // Win32::CEvent::CEvent
constexpr std::uintptr_t kEventCreate = 0x0060c530;        // Win32::CEvent::Create(a, b, c, d) ret 10h
constexpr std::uintptr_t kHandleSet = 0x0060bf00;          // Win32::CWin32Handle::Set(handle, owned) ret 8
constexpr std::uintptr_t kGetMember4 = 0x00618250;         // Folded_GetMember4: [ecx+4]
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;   // Win32::ThrowOutOfMemory(ECX text, EDX file, line)
constexpr std::uintptr_t kExceptionConstruct = 0x005b9160;  // CDirectInputException::CDirectInputException
S3RE_CODE_CONSTANT std::uintptr_t kGetDescription = S3RE_CODE(0x005b95c0, DirectX_CDirectInputException_GetDescription);     // CDirectInputException::GetDescription
S3RE_CODE_CONSTANT std::uintptr_t kErrorCodeToString = S3RE_CODE(0x005b98e0, DirectX_CDirectInputException_ErrorCodeToString);  // CDirectInputException::ErrorCodeToString
S3RE_CODE_CONSTANT std::uintptr_t kPlayGetDescription = S3RE_CODE(0x005c0110, DirectX_CDirectPlayException_GetDescription);     // CDirectPlayException::GetDescription
S3RE_CODE_CONSTANT std::uintptr_t kPlayErrorCodeToString = S3RE_CODE(0x005c0430, DirectX_CDirectPlayException_ErrorCodeToString);  // CDirectPlayException::ErrorCodeToString
S3RE_CODE_CONSTANT std::uintptr_t kDrawGetDescription = S3RE_CODE(0x005be4e0, DirectX_CDirectDrawException_GetDescription);     // CDirectDrawException::GetDescription
S3RE_CODE_CONSTANT std::uintptr_t kDrawErrorCodeToString = S3RE_CODE(0x005be800, DirectX_CDirectDrawException_ErrorCodeToString);  // CDirectDrawException::ErrorCodeToString
constexpr std::uintptr_t kCheckResult = 0x005b9bb0;        // CDirectInputErrorHandler::CheckResult
constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
constexpr std::uintptr_t kItoa = 0x006213aa;               // _itoa(value, buffer, radix)
constexpr std::uintptr_t kGetApplication = 0x005b8c00;     // DirectX::GetApplication
constexpr std::uintptr_t kDeviceCreate = 0x005b9ec0;
constexpr std::uintptr_t kDeviceRelease = 0x005b9f70;
constexpr std::uintptr_t kDeviceConstruct = 0x005b9d80;
constexpr std::uintptr_t kDeviceDestroy = 0x005b9e40;
constexpr std::uintptr_t kGetDeviceData = 0x005b9fd0;
constexpr std::uintptr_t kSetDataFormat = 0x005ba040;
constexpr std::uintptr_t kSetEventNotification = 0x005ba070;

constexpr std::int32_t kNoInterface = static_cast<std::int32_t>(0x80004002);  // E_NOINTERFACE
constexpr std::uint32_t kDirectInputVersion = 0x300;
constexpr std::uint32_t kExceptionBytes = 0x20;
constexpr std::uint32_t kEventBytes = 0x14;
constexpr std::uint32_t kEventLine = 257;  // dinput.cpp line of the lpEvent allocation
constexpr std::uint32_t kObjectDataBytes = 16;  // sizeof(DIDEVICEOBJECTDATA)
constexpr std::uint32_t kPeek = 1;              // DIGDD_PEEK
constexpr std::uint32_t kAllItems = 0xffffffff;
constexpr std::int32_t kHexRadix = 16;
constexpr std::uint32_t kItoaBufferBytes = 16;

// COM methods (byte offsets into the interface's vtable).
constexpr std::uint32_t kComRelease = 0x08;
constexpr std::uint32_t kInputCreateDevice = 0x0c;
constexpr std::uint32_t kDeviceSetProperty = 0x18;
constexpr std::uint32_t kDeviceAcquire = 0x1c;
constexpr std::uint32_t kDeviceUnacquire = 0x20;
constexpr std::uint32_t kDeviceGetDeviceData = 0x28;
constexpr std::uint32_t kDeviceSetDataFormat = 0x2c;
constexpr std::uint32_t kDeviceSetEventNotification = 0x30;
constexpr std::uint32_t kDeviceSetCooperativeLevel = 0x34;
constexpr std::uint32_t kSlotDelete = 0;

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Member1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Member2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using Member4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c, std::uint32_t d);

template <typename Fn>
Fn CallAt(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

template <typename Fn>
Fn Method(const void* object, std::uint32_t offset) {
    return *reinterpret_cast<Fn const*>(*static_cast<const std::uint8_t* const*>(object) + offset);
}

std::uint32_t Value(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

CDirectInputDevice* AsDevice(void* self) { return static_cast<CDirectInputDevice*>(self); }
CDIMouse* AsMouse(void* self) { return static_cast<CDIMouse*>(self); }

std::int32_t CheckResult(void* self, std::int32_t hr, const char* where) {
    using Fn = std::int32_t(__fastcall*)(void* self, void* edx, std::int32_t hr, const char* where);
    return S3RE_CALL_AS(kCheckResult, DirectX_CDirectInputErrorHandler_CheckResult, Fn)(self, nullptr, hr, where);
}

String* ErrorCodeToString(String* result, std::int32_t code, std::uintptr_t function = kErrorCodeToString) {
    using Fn = String*(__fastcall*)(String* result, std::int32_t code);
    return CallAt<Fn>(function)(result, code);
}

void* ConstructResultException(void* self, std::int32_t hr, const char* where, std::uint32_t mostDerived,
                               std::uint32_t vbtable, std::uint32_t vtable, std::uintptr_t getDescription);
String* DescribeResultException(const void* self, String* result, const char* head, std::uintptr_t errorCodeToString);

// A DirectInputDevice method with its stack arguments; EAX = the HRESULT.
template <typename... Args>
std::int32_t DeviceCall(CDirectInputDevice* self, std::uint32_t offset, Args... args) {
    using Fn = std::int32_t(__stdcall*)(void* object, Args...);
    return Method<Fn>(self->device, offset)(self->device, args...);
}

}  // namespace

using DIExceptionConstructFn = void*(__fastcall*)(void* self, void* edx, std::int32_t hr, const char* where,
                                                  std::uint32_t mostDerived);
using DIDescribeFn = String*(__fastcall*)(void* self, void* edx, String* result);
using DIErrorCodeToStringFn = String*(__fastcall*)(String* result, std::int32_t code);
using DICheckResultFn = std::int32_t(__fastcall*)(void* self, void* edx, std::int32_t hr, const char* where);
using DIThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using DIStatusFn = std::int32_t(__fastcall*)(void* self, void* edx);
using DICreateFn = std::uint32_t(__fastcall*)(void* self, void* edx, const void* guid);
using DIGetDeviceDataFn = std::int32_t(__fastcall*)(void* self, void* edx, std::uint32_t size, void* data,
                                                    std::uint32_t* count, std::uint32_t flags);
using DIArg1Fn = std::int32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using DIArg2Fn = std::int32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using DIReadFn = std::uint32_t(__fastcall*)(void* self, void* edx, void* data, std::uint32_t count,
                                            std::uint32_t flags);

void* __fastcall DirectX_CDirectInputException_Construct(void* self, void* edx, std::int32_t hr,
                                                         const char* where, std::uint32_t mostDerived);
String* __fastcall DirectX_CDirectInputException_GetDescription(void* self, void* edx, String* result);
void* __fastcall DirectX_CDirectPlayException_Construct(void* self, void* edx, std::int32_t hr, const char* where,
                                                        std::uint32_t mostDerived);
String* __fastcall DirectX_CDirectPlayException_GetDescription(void* self, void* edx, String* result);
void* __fastcall DirectX_CDirectDrawException_Construct(void* self, void* edx, std::int32_t hr, const char* where,
                                                        std::uint32_t mostDerived);
String* __fastcall DirectX_CDirectDrawException_GetDescription(void* self, void* edx, String* result);
String* __fastcall DirectX_CDirectInputException_ErrorCodeToString(String* result, std::int32_t code);
std::int32_t __fastcall DirectX_CDirectInputErrorHandler_CheckResult(void* self, void* edx, std::int32_t hr,
                                                                     const char* where);
std::uint32_t __fastcall DirectX_CDirectInputDevice_Construct(void* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectInputDevice_Destroy(void* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectInputDevice_Create(void* self, void* edx, const void* guid);
std::uint32_t __fastcall DirectX_CDirectInputDevice_Release(void* self, void* edx);
std::int32_t __fastcall DirectX_CDirectInputDevice_DIAcquire(void* self, void* edx);
std::int32_t __fastcall DirectX_CDirectInputDevice_DIUnacquire(void* self, void* edx);
std::int32_t __fastcall DirectX_CDirectInputDevice_DIGetDeviceData(void* self, void* edx, std::uint32_t size,
                                                                   void* data, std::uint32_t* count,
                                                                   std::uint32_t flags);
std::int32_t __fastcall DirectX_CDirectInputDevice_DISetCooperativeLevel(void* self, void* edx, std::uint32_t window,
                                                                         std::uint32_t flags);
std::int32_t __fastcall DirectX_CDirectInputFormat_DISetDataFormat(void* self, void* edx, std::uint32_t format);
std::int32_t __fastcall DirectX_CDirectInputDevice_DISetEventNotification(void* self, void* edx,
                                                                          std::uint32_t event);
std::int32_t __fastcall DirectX_CDirectInputDevice_DISetProperty(void* self, void* edx, std::uint32_t property,
                                                                 std::uint32_t header);
std::uint32_t __fastcall DirectX_CDIMouse_Construct(void* self, void* edx);
std::uint32_t __fastcall DirectX_CDIMouse_Destroy(void* self, void* edx);
std::uint32_t __fastcall DirectX_CDIMouse_Initialize(void* self, void* edx);
std::uint32_t __fastcall DirectX_CDIMouse_HasBufferedData(void* self, void* edx);
std::uint32_t __fastcall DirectX_CDIMouse_ReadBufferedData(void* self, void* edx, void* data, std::uint32_t count,
                                                           std::uint32_t flags);

// ---------------------------------------------------------------------------
// CDirectInputException and CheckResult
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005b9160, DirectX_CDirectInputException_Construct, DIExceptionConstructFn,
          Original_DirectX_CDirectInputException_Construct, DirectX_CDirectInputException_Construct);

// Purpose: constructor of the exception a failed DirectInput call throws
// (keeps the result code and the call's name for the error report).
void* __fastcall DirectX_CDirectInputException_Construct(void* self, void* /*edx*/, std::int32_t hr,
                                                         const char* where, std::uint32_t mostDerived) {
    return ConstructResultException(self, hr, where, mostDerived, vbtables::kCDirectInputException,
                                    vtables::kCDirectInputException, kGetDescription);
}

namespace {

// The constructor shared by the DirectInput, DirectPlay and DirectDraw
// exceptions.
void* ConstructResultException(void* self, std::int32_t hr, const char* where, std::uint32_t mostDerived,
                               std::uint32_t vbtable, std::uint32_t vtable, std::uintptr_t getDescription) {
    CDirectInputException* const exception = static_cast<CDirectInputException*>(self);
    if (mostDerived != 0) {
        exception->base.vbase = vbtable;
    }
    const auto allocator = static_cast<std::uint8_t>(mostDerived);
    String message;
    MakeEmpty(&message, allocator);
    framework::AssignThroughAssigns(&message, texts::kEmpty.c_str(), allocator);
    Win32_CRunTimeError_Construct(self, nullptr, &message, 0);
    EraseAndFree(&message);
    exception->result = hr;
    exception->where = where;
    exception->base.vtable = vtable;
    // The description is made and thrown away (a removed log call).
    String description;
    CallAt<DIDescribeFn>(getDescription)(self, nullptr, &description);
    EraseAndFree(&description);
    return self;
}

// <head> + the code's name + " occured at " + where: the GetDescription
// shared by the three exceptions.
String* DescribeResultException(const void* self, String* result, const char* head, std::uintptr_t errorCodeToString) {
    const CDirectInputException* const exception = static_cast<const CDirectInputException*>(self);
    const std::uint8_t allocator = 0;  // the original's are uninitialized (see the header)
    String at;
    MakeEmpty(&at, allocator);
    framework::AssignThroughConstructors(&at, texts::kDIOccuredAt.c_str(), &allocator);
    String code;
    ErrorCodeToString(&code, exception->result, errorCodeToString);
    String headText;
    MakeEmpty(&headText, allocator);
    framework::AssignThroughConstructors(&headText, head, &allocator);
    String withCode, withAt, whole;
    msvc6::String_ConcatString(&withCode, &headText, &code);
    msvc6::String_ConcatString(&withAt, &withCode, &at);
    msvc6::String_ConcatChars2(&whole, &withAt, exception->where);
    msvc6::String_FromSubstr(result, nullptr, &whole, 0, 0xFFFFFFFFu, &allocator);
    String* const destroyed[] = {&whole, &withAt, &withCode, &headText, &code, &at};
    for (String* s : destroyed) {
        CallEraseAndFree(s);
    }
    return result;
}

}  // namespace

S3RE_HOOK(0x005b95c0, DirectX_CDirectInputException_GetDescription, DIDescribeFn,
          Original_DirectX_CDirectInputException_GetDescription, DirectX_CDirectInputException_GetDescription);

// Purpose: the text of a DirectInput error for the error report:
// "DirectInput Error <name of the code> occured at <call>".
String* __fastcall DirectX_CDirectInputException_GetDescription(void* self, void* /*edx*/, String* result) {
    return DescribeResultException(self, result, texts::kDirectInputError.c_str(), kErrorCodeToString);
}

S3RE_HOOK(0x005bfdb0, DirectX_CDirectPlayException_Construct, DIExceptionConstructFn,
          Original_DirectX_CDirectPlayException_Construct, DirectX_CDirectPlayException_Construct);

// Purpose: constructor of the exception a failed DirectPlay call throws
// (network; keeps the result code and the call's name for the error
// report).
void* __fastcall DirectX_CDirectPlayException_Construct(void* self, void* /*edx*/, std::int32_t hr,
                                                        const char* where, std::uint32_t mostDerived) {
    return ConstructResultException(self, hr, where, mostDerived, vbtables::kCDirectPlayException,
                                    vtables::kCDirectPlayException, kPlayGetDescription);
}

S3RE_HOOK(0x005c0110, DirectX_CDirectPlayException_GetDescription, DIDescribeFn,
          Original_DirectX_CDirectPlayException_GetDescription, DirectX_CDirectPlayException_GetDescription);

// Purpose: the text of a DirectPlay error for the error report:
// "DirectPlay Error <name of the code> occured at <call>".
String* __fastcall DirectX_CDirectPlayException_GetDescription(void* self, void* /*edx*/, String* result) {
    return DescribeResultException(self, result, texts::kDirectPlayError.c_str(), kPlayErrorCodeToString);
}

S3RE_HOOK(0x005be180, DirectX_CDirectDrawException_Construct, DIExceptionConstructFn,
          Original_DirectX_CDirectDrawException_Construct, DirectX_CDirectDrawException_Construct);

// Purpose: constructor of the exception a failed DirectDraw call throws
// (keeps the result code and the call's name for the error report).
void* __fastcall DirectX_CDirectDrawException_Construct(void* self, void* /*edx*/, std::int32_t hr,
                                                        const char* where, std::uint32_t mostDerived) {
    return ConstructResultException(self, hr, where, mostDerived, vbtables::kCDirectDrawException,
                                    vtables::kCDirectDrawException, kDrawGetDescription);
}

S3RE_HOOK(0x005be4e0, DirectX_CDirectDrawException_GetDescription, DIDescribeFn,
          Original_DirectX_CDirectDrawException_GetDescription, DirectX_CDirectDrawException_GetDescription);

// Purpose: the text of a DirectDraw error for the error report:
// "DirectDraw Error <name of the code> occured at <call>".
String* __fastcall DirectX_CDirectDrawException_GetDescription(void* self, void* /*edx*/, String* result) {
    return DescribeResultException(self, result, texts::kDirectDrawError.c_str(), kDrawErrorCodeToString);
}

namespace {

// The (code, name) lookup both ErrorCodeToStrings compile to (identical
// code apart from the table).
template <std::size_t N>
String* NameOfCode(String* result, std::int32_t code, const DSErrorName (&table)[N]) {
    const std::uint8_t allocator = 0;  // the original's are uninitialized (see the header)
    for (const DSErrorName& entry : table) {
        if (entry.code != static_cast<std::uint32_t>(code)) {
            continue;
        }
        MakeEmpty(result, allocator);
        if (entry.text != nullptr) {
            String fromText;
            MakeEmpty(&fromText, allocator);
            msvc6::String_AssignChars(&fromText, nullptr, entry.text, msvc6::detail::Length(entry.text));
            String copy;
            msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu, &allocator);
            msvc6::String_AssignSubstr(result, nullptr, &copy, 0, msvc6::detail::Npos());
            msvc6::String_Tidy(&copy, nullptr, 1);
            msvc6::String_Tidy(&fromText, nullptr, 1);
        }
        return result;
    }
    String unknown;
    MakeEmpty(&unknown, allocator);
    {
        const char* const text = texts::kDIUnknownErrorCode.c_str();
        String fromText;
        MakeEmpty(&fromText, allocator);
        msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
        String copy;
        msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu, &allocator);
        msvc6::String_AssignSubstr(&unknown, nullptr, &copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&copy, nullptr, 1);
        msvc6::String_Tidy(&fromText, nullptr, 1);
    }
    char digits[kItoaBufferBytes];
    using ItoaFn = char*(__cdecl*)(std::int32_t value, char* buffer, std::int32_t radix);
    const char* const hex = S3RE_CALL_AS(kItoa, msvc6::Crt_ultoa, ItoaFn)(code, digits, kHexRadix);
    String whole;
    msvc6::String_ConcatChars(&whole, &unknown, hex);
    MakeEmpty(result, allocator);
    msvc6::String_AssignSubstr(result, nullptr, &whole, 0, 0xFFFFFFFFu);
    CallEraseAndFree(&whole);
    EraseAndFree(&unknown);
    return result;
}

}  // namespace

S3RE_HOOK(0x005b98e0, DirectX_CDirectInputException_ErrorCodeToString, DIErrorCodeToStringFn,
          Original_DirectX_CDirectInputException_ErrorCodeToString,
          DirectX_CDirectInputException_ErrorCodeToString);

// Purpose: the name of a DirectInput result code ("DIERR_INPUTLOST", ...),
// or "Unknown Error Code #<hex>".
String* __fastcall DirectX_CDirectInputException_ErrorCodeToString(String* result, std::int32_t code) {
    return NameOfCode(result, code, g_diErrorNames.get());
}

String* __fastcall DirectX_CDirectPlayException_ErrorCodeToString(String* result, std::int32_t code);

S3RE_HOOK(0x005c0430, DirectX_CDirectPlayException_ErrorCodeToString, DIErrorCodeToStringFn,
          Original_DirectX_CDirectPlayException_ErrorCodeToString,
          DirectX_CDirectPlayException_ErrorCodeToString);

// Purpose: the name of a DirectPlay result code ("DPERR_SENDTOOBIG", ...),
// or "Unknown Error Code #<hex>" (network error reports and the lobby
// dialogs).
String* __fastcall DirectX_CDirectPlayException_ErrorCodeToString(String* result, std::int32_t code) {
    return NameOfCode(result, code, g_dpErrorNames.get());
}

String* __fastcall DirectX_CDirectDrawException_ErrorCodeToString(String* result, std::int32_t code);

S3RE_HOOK(0x005be800, DirectX_CDirectDrawException_ErrorCodeToString, DIErrorCodeToStringFn,
          Original_DirectX_CDirectDrawException_ErrorCodeToString,
          DirectX_CDirectDrawException_ErrorCodeToString);

// Purpose: the name of a DirectDraw result code ("DDERR_SURFACELOST", ...),
// or "Unknown Error Code #<hex>" (for the error report).
String* __fastcall DirectX_CDirectDrawException_ErrorCodeToString(String* result, std::int32_t code) {
    return NameOfCode(result, code, g_ddErrorNames.get());
}

S3RE_HOOK(0x005b9bb0, DirectX_CDirectInputErrorHandler_CheckResult, DICheckResultFn,
          Original_DirectX_CDirectInputErrorHandler_CheckResult, DirectX_CDirectInputErrorHandler_CheckResult);

// Purpose: checks the result of a DirectInput call: a failure becomes the
// game's DirectInput exception (reported by the framework); a special
// success code is let through.
std::int32_t __fastcall DirectX_CDirectInputErrorHandler_CheckResult(void* /*self*/, void* /*edx*/, std::int32_t hr,
                                                                     const char* where) {
    if (hr == 0) {
        return hr;
    }
    if (hr < 0) {
        void* exception = msvc6::GameOperatorNew(kExceptionBytes);
        if (exception != nullptr) {
            exception = S3RE_CALL_AS(kExceptionConstruct, DirectX_CDirectInputException_Construct,
                                     DIExceptionConstructFn)(exception, nullptr, hr, where, 1);
        }
        using ThrowFn = void(__stdcall*)(void* object, const void* info);
        S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(
            &exception, reinterpret_cast<const void*>(throw_info::kDirectInputException));
        return hr;  // not reached
    }
    // A message is built and thrown away (a removed log call).
    String code;
    ErrorCodeToString(&code, hr);
    String withCode, withAt, whole;
    msvc6::String_ConcatCharsLeft(&withCode, texts::kDISpecialReturnCode.c_str(), &code);
    msvc6::String_ConcatChars(&withAt, &withCode, texts::kSpaceAt.c_str());
    msvc6::String_ConcatChars2(&whole, &withAt, where);
    CallEraseAndFree(&whole);
    EraseAndFree(&withAt);
    msvc6::String_Erase(&withCode, nullptr, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&withCode, nullptr, 1);
    CallEraseAndFree(&code);
    return hr;
}

// ---------------------------------------------------------------------------
// CDirectInputDevice
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005b9d80, DirectX_CDirectInputDevice_Construct, DIThisFn, Original_DirectX_CDirectInputDevice_Construct,
          DirectX_CDirectInputDevice_Construct);

// Purpose: constructor of a DirectInput device (no device yet; Create makes
// it).
std::uint32_t __fastcall DirectX_CDirectInputDevice_Construct(void* self, void* /*edx*/) {
    CDirectInputDevice* const device = AsDevice(self);
    S3RE_CALL_AS(kObjectConstruct, Win32_CObject_Construct, ThisFn)(self, nullptr);
    device->vtable = vtables::kCDirectInputDevice_construct;
    S3RE_CALL_AS(kWaitableConstruct, Win32_CWaitable_Construct, Member2Fn)(&device->waitable, nullptr, 0, 0);
    device->waitable.vtable = vtables::kCDirectInputDevice_waitable;
    device->directInput = nullptr;
    device->device = nullptr;
    device->vtable = vtables::kCDirectInputDevice;
    device->waitable.handle.vtable = vtables::kCDirectInputDevice_handle;
    return Value(self);
}

S3RE_HOOK(0x005b9e40, DirectX_CDirectInputDevice_Destroy, DIThisFn, Original_DirectX_CDirectInputDevice_Destroy,
          DirectX_CDirectInputDevice_Destroy);

// Purpose: destructor of a DirectInput device: releases the device and the
// waitable handle part.
std::uint32_t __fastcall DirectX_CDirectInputDevice_Destroy(void* self, void* /*edx*/) {
    CDirectInputDevice* const device = AsDevice(self);
    device->vtable = vtables::kCDirectInputDevice;
    device->waitable.handle.vtable = vtables::kCDirectInputDevice_handle;
    device->waitable.vtable = vtables::kCDirectInputDevice_waitable;
    if (device->device != nullptr) {
        S3RE_CALL_AS(kDeviceRelease, DirectX_CDirectInputDevice_Release, ThisFn)(self, nullptr);
    }
    S3RE_CALL_AS(kWaitableDestroy, Win32_CWin32Waitable_Destroy, ThisFn)(&device->waitable.handle, nullptr);
    return S3RE_CALL_AS(kObjectDestroy, Win32_CObject_Destroy, ThisFn)(self, nullptr);  // (callers ignore EAX)
}

S3RE_HOOK(0x005b9ec0, DirectX_CDirectInputDevice_Create, DICreateFn, Original_DirectX_CDirectInputDevice_Create,
          DirectX_CDirectInputDevice_Create);

// Purpose: opens DirectInput (dinput.dll, loaded at run time) and creates
// the device with the given GUID (the mouse).
std::uint32_t __fastcall DirectX_CDirectInputDevice_Create(void* self, void* /*edx*/, const void* guid) {
    CDirectInputDevice* const device = AsDevice(self);
    void* const module = g_importLoadLibraryA.get()(texts::kDInputDll.c_str());
    if (module == nullptr) {
        CheckResult(self, kNoInterface, texts::kDICreate1.c_str());
    }
    void* const create = g_importGetProcAddress.get()(module, texts::kDirectInputCreateA.c_str());
    if (create == nullptr) {
        CheckResult(self, kNoInterface, texts::kDICreate2.c_str());
    }
    using GetApplicationFn = std::uint8_t*(__cdecl*)();
    const std::uint8_t* const application = S3RE_CALL_AS(kGetApplication, DirectX_GetApplication, GetApplicationFn)();
    const std::uint32_t instance = *reinterpret_cast<const std::uint32_t*>(application + 8);  // raw-ok: DirectX::CApplication +8 (its HINSTANCE)
    using CreateFn = std::int32_t(__stdcall*)(std::uint32_t instance, std::uint32_t version, void** out,
                                              void* outer);
    CheckResult(self, reinterpret_cast<CreateFn>(create)(instance, kDirectInputVersion, &device->directInput, nullptr),
                texts::kDICreate3.c_str());
    void* created;  // uninitialized in the original too
    using CreateDeviceFn = std::int32_t(__stdcall*)(void* object, const void* guid, void** out, void* outer);
    void* const input = device->directInput;
    CheckResult(self, Method<CreateDeviceFn>(input, kInputCreateDevice)(input, guid, &created, nullptr),
                texts::kDICreate4.c_str());
    device->device = created;
    using ReleaseFn = std::uint32_t(__stdcall*)(void* object);
    const std::uint32_t eax = Method<ReleaseFn>(device->directInput, kComRelease)(device->directInput);
    device->directInput = nullptr;
    return eax;
}

S3RE_HOOK(0x005b9f70, DirectX_CDirectInputDevice_Release, DIThisFn, Original_DirectX_CDirectInputDevice_Release,
          DirectX_CDirectInputDevice_Release);

// Purpose: releases the DirectInput device.
std::uint32_t __fastcall DirectX_CDirectInputDevice_Release(void* self, void* /*edx*/) {
    CDirectInputDevice* const device = AsDevice(self);
    DeviceCall(device, kComRelease);
    device->device = nullptr;
    device->directInput = nullptr;
    return 0;
}

S3RE_HOOK(0x005b9f90, DirectX_CDirectInputDevice_DIAcquire, DIStatusFn, Original_DirectX_CDirectInputDevice_DIAcquire,
          DirectX_CDirectInputDevice_DIAcquire);

// Purpose: takes the device (the mouse) for the game.
std::int32_t __fastcall DirectX_CDirectInputDevice_DIAcquire(void* self, void* /*edx*/) {
    return CheckResult(self, DeviceCall(AsDevice(self), kDeviceAcquire), texts::kDIAcquire.c_str());
}

S3RE_HOOK(0x005b9fb0, DirectX_CDirectInputDevice_DIUnacquire, DIStatusFn,
          Original_DirectX_CDirectInputDevice_DIUnacquire, DirectX_CDirectInputDevice_DIUnacquire);

// Purpose: gives the device back to Windows.
std::int32_t __fastcall DirectX_CDirectInputDevice_DIUnacquire(void* self, void* /*edx*/) {
    return CheckResult(self, DeviceCall(AsDevice(self), kDeviceUnacquire), texts::kDIUnacquire.c_str());
}

S3RE_HOOK(0x005b9fd0, DirectX_CDirectInputDevice_DIGetDeviceData, DIGetDeviceDataFn,
          Original_DirectX_CDirectInputDevice_DIGetDeviceData, DirectX_CDirectInputDevice_DIGetDeviceData);

// Purpose: reads (or peeks at) the device's buffered input events.
std::int32_t __fastcall DirectX_CDirectInputDevice_DIGetDeviceData(void* self, void* /*edx*/, std::uint32_t size,
                                                                   void* data, std::uint32_t* count,
                                                                   std::uint32_t flags) {
    return CheckResult(self, DeviceCall(AsDevice(self), kDeviceGetDeviceData, size, data, count, flags),
                       texts::kDIGetDeviceData.c_str());
}

S3RE_HOOK(0x005ba010, DirectX_CDirectInputDevice_DISetCooperativeLevel, DIArg2Fn,
          Original_DirectX_CDirectInputDevice_DISetCooperativeLevel,
          DirectX_CDirectInputDevice_DISetCooperativeLevel);

// Purpose: sets how the device is shared with other programs.
std::int32_t __fastcall DirectX_CDirectInputDevice_DISetCooperativeLevel(void* self, void* /*edx*/,
                                                                         std::uint32_t window, std::uint32_t flags) {
    return CheckResult(self, DeviceCall(AsDevice(self), kDeviceSetCooperativeLevel, window, flags),
                       texts::kDISetCooperativeLevel.c_str());
}

S3RE_HOOK(0x005ba040, DirectX_CDirectInputFormat_DISetDataFormat, DIArg1Fn,
          Original_DirectX_CDirectInputFormat_DISetDataFormat, DirectX_CDirectInputFormat_DISetDataFormat);

// Purpose: sets the format of the device's data (the mouse format).
std::int32_t __fastcall DirectX_CDirectInputFormat_DISetDataFormat(void* self, void* /*edx*/, std::uint32_t format) {
    return CheckResult(self, DeviceCall(AsDevice(self), kDeviceSetDataFormat, format),
                       texts::kDISetDataFormat.c_str());
}

S3RE_HOOK(0x005ba070, DirectX_CDirectInputDevice_DISetEventNotification, DIArg1Fn,
          Original_DirectX_CDirectInputDevice_DISetEventNotification,
          DirectX_CDirectInputDevice_DISetEventNotification);

// Purpose: gives the device the event it signals when new input arrives.
std::int32_t __fastcall DirectX_CDirectInputDevice_DISetEventNotification(void* self, void* /*edx*/,
                                                                          std::uint32_t event) {
    return CheckResult(self, DeviceCall(AsDevice(self), kDeviceSetEventNotification, event),
                       texts::kDISetEventNotification.c_str());
}

S3RE_HOOK(0x005ba0a0, DirectX_CDirectInputDevice_DISetProperty, DIArg2Fn,
          Original_DirectX_CDirectInputDevice_DISetProperty, DirectX_CDirectInputDevice_DISetProperty);

// Purpose: sets a device property (probably the buffer size).
std::int32_t __fastcall DirectX_CDirectInputDevice_DISetProperty(void* self, void* /*edx*/, std::uint32_t property,
                                                                 std::uint32_t header) {
    return CheckResult(self, DeviceCall(AsDevice(self), kDeviceSetProperty, property, header),
                       texts::kDISetProperty.c_str());
}

// ---------------------------------------------------------------------------
// CDIMouse
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005ba0d0, DirectX_CDIMouse_Construct, DIThisFn, Original_DirectX_CDIMouse_Construct,
          DirectX_CDIMouse_Construct);

// Purpose: constructor of the DirectInput mouse: the device and the event
// DirectInput signals for new mouse input.
std::uint32_t __fastcall DirectX_CDIMouse_Construct(void* self, void* /*edx*/) {
    CDIMouse* const mouse = AsMouse(self);
    S3RE_CALL_AS(kDeviceConstruct, DirectX_CDirectInputDevice_Construct, ThisFn)(self, nullptr);
    mouse->event = nullptr;
    mouse->base.vtable = vtables::kCDIMouse;
    mouse->base.waitable.vtable = vtables::kCDIMouse_waitable;
    mouse->base.waitable.handle.vtable = vtables::kCDIMouse_handle;
    void* event = msvc6::GameOperatorNew(kEventBytes);
    if (event != nullptr) {
        event = reinterpret_cast<void*>(
            static_cast<std::uintptr_t>(S3RE_CALL_AS(kEventConstruct, Win32_CEvent_Construct, ThisFn)(event, nullptr)));
    }
    mouse->event = static_cast<std::uint8_t*>(event);
    if (event == nullptr) {
        using ThrowFn = void(__fastcall*)(const char* text, const char* file, std::uint32_t line);
        S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, ThrowFn)(texts::kLpEvent.c_str(),
                                                                         texts::kDInputCpp.c_str(), kEventLine);
    }
    S3RE_CALL_AS(kEventCreate, Win32_CEvent_Create, Member4Fn)(mouse->event, nullptr, 0, 0, 0, 0);
    const std::uint32_t handle = S3RE_CALL_AS(kGetMember4, Folded_GetMember4, ThisFn)(mouse->event + 4, nullptr);
    S3RE_CALL_AS(kHandleSet, Win32_CWin32Handle_Set, Member2Fn)(&mouse->base.waitable.handle, nullptr, handle, 0);
    return Value(self);
}

S3RE_HOOK(0x005ba1c0, DirectX_CDIMouse_Destroy, DIThisFn, Original_DirectX_CDIMouse_Destroy,
          DirectX_CDIMouse_Destroy);

// Purpose: destructor of the DirectInput mouse (deletes its event).
std::uint32_t __fastcall DirectX_CDIMouse_Destroy(void* self, void* /*edx*/) {
    CDIMouse* const mouse = AsMouse(self);
    mouse->base.vtable = vtables::kCDIMouse;
    mouse->base.waitable.vtable = vtables::kCDIMouse_waitable;
    mouse->base.waitable.handle.vtable = vtables::kCDIMouse_handle;
    if (mouse->event != nullptr) {
        void* const handlePart = mouse->event + 4;  // the event's CWin32Handle part
        Method<Member1Fn>(handlePart, kSlotDelete)(handlePart, nullptr, 1);
    }
    return S3RE_CALL_AS(kDeviceDestroy, DirectX_CDirectInputDevice_Destroy, ThisFn)(self,
                                                                                    nullptr);  // (callers ignore EAX)
}

S3RE_HOOK(0x005ba230, DirectX_CDIMouse_Initialize, DIThisFn, Original_DirectX_CDIMouse_Initialize,
          DirectX_CDIMouse_Initialize);

// Purpose: creates the system mouse device in the mouse data format and
// connects it to the event.
std::uint32_t __fastcall DirectX_CDIMouse_Initialize(void* self, void* /*edx*/) {
    CDIMouse* const mouse = AsMouse(self);
    S3RE_CALL_AS(kDeviceCreate, DirectX_CDirectInputDevice_Create, Member1Fn)(self, nullptr,
                                                                              Value(&g_guidSysMouse.get()));
    S3RE_CALL_AS(kSetDataFormat, DirectX_CDirectInputFormat_DISetDataFormat, Member1Fn)(
        self, nullptr, Value(&g_mouseDataFormat.get()));
    const std::uint32_t handle = S3RE_CALL_AS(kGetMember4, Folded_GetMember4, ThisFn)(mouse->event + 4, nullptr);
    return S3RE_CALL_AS(kSetEventNotification, DirectX_CDirectInputDevice_DISetEventNotification, Member1Fn)(
        self, nullptr, handle);
}

S3RE_HOOK(0x005ba260, DirectX_CDIMouse_HasBufferedData, DIThisFn, Original_DirectX_CDIMouse_HasBufferedData,
          DirectX_CDIMouse_HasBufferedData);

// Purpose: whether mouse input is waiting in DirectInput's buffer.
std::uint32_t __fastcall DirectX_CDIMouse_HasBufferedData(void* self, void* /*edx*/) {
    std::uint32_t count = kAllItems;
    S3RE_CALL_AS(kGetDeviceData, DirectX_CDirectInputDevice_DIGetDeviceData, DIGetDeviceDataFn)(
        self, nullptr, kObjectDataBytes, nullptr, &count, kPeek);
    return count != 0 ? 1 : 0;
}

S3RE_HOOK(0x005ba290, DirectX_CDIMouse_ReadBufferedData, DIReadFn, Original_DirectX_CDIMouse_ReadBufferedData,
          DirectX_CDIMouse_ReadBufferedData);

// Purpose: reads up to `count` buffered mouse events; returns how many were
// read.
std::uint32_t __fastcall DirectX_CDIMouse_ReadBufferedData(void* self, void* /*edx*/, void* data, std::uint32_t count,
                                                           std::uint32_t flags) {
    S3RE_CALL_AS(kGetDeviceData, DirectX_CDirectInputDevice_DIGetDeviceData, DIGetDeviceDataFn)(
        self, nullptr, kObjectDataBytes, data, &count, flags);
    return count;
}

}  // namespace s3re::game

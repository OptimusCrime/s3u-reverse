// Compares our own declarations of Windows and DirectX structures with the
// SDK's, in 32 and in 64 bits: Windows reads and writes them, so a wrong size
// or place would show only as a failing call or as damaged memory. Nothing
// here runs.

#include "common/word_size.h"
#include "game/framework/direct_sound.h"
#include "game/framework/thread_layout.h"
#include "game/graphics/direct_draw.h"
#include "system/cd_audio.h"
#include "system/clock.h"
#include "system/exceptions.h"
#include "system/files.h"
#include "system/fonts.h"
#include "system/geometry.h"
#include "system/memory.h"
#include "system/registry.h"
#include "system/version.h"
#include "system/windowing.h"

#include <windows.h>

#include <mmsystem.h>

#include <ddraw.h>
#include <dsound.h>

#include <cstddef>

namespace s3re::game {

namespace {

#define S3RE_SAME_PLACE(ours, member, sdk, sdkMember) \
    static_assert(offsetof(ours, member) == offsetof(sdk, sdkMember) && sizeof(ours::member) == sizeof(sdk::sdkMember))

static_assert(sizeof(ddraw::PixelFormat) == sizeof(DDPIXELFORMAT));

static_assert(sizeof(ddraw::SurfaceDesc) == sizeof(DDSURFACEDESC));
S3RE_SAME_PLACE(ddraw::SurfaceDesc, surface, DDSURFACEDESC, lpSurface);
S3RE_SAME_PLACE(ddraw::SurfaceDesc, dest_overlay, DDSURFACEDESC, ddckCKDestOverlay);
S3RE_SAME_PLACE(ddraw::SurfaceDesc, src_blt, DDSURFACEDESC, ddckCKSrcBlt);
S3RE_SAME_PLACE(ddraw::SurfaceDesc, pixel_format, DDSURFACEDESC, ddpfPixelFormat);
S3RE_SAME_PLACE(ddraw::SurfaceDesc, caps, DDSURFACEDESC, ddsCaps);

static_assert(sizeof(ddraw::BltFx) == sizeof(DDBLTFX));
S3RE_SAME_PLACE(ddraw::BltFx, rotation_angle, DDBLTFX, dwRotationAngle);
S3RE_SAME_PLACE(ddraw::BltFx, z_src_depth, DDBLTFX, dwZSrcConstBitDepth);
S3RE_SAME_PLACE(ddraw::BltFx, alpha_src_depth, DDBLTFX, dwAlphaSrcConstBitDepth);
static_assert(offsetof(ddraw::BltFx, fill_colour) == offsetof(DDBLTFX, dwFillColor));
S3RE_SAME_PLACE(ddraw::BltFx, dest_key, DDBLTFX, ddckDestColorkey);
S3RE_SAME_PLACE(ddraw::BltFx, src_key, DDBLTFX, ddckSrcColorkey);

static_assert(sizeof(ddraw::OverlayFx) == sizeof(DDOVERLAYFX));
S3RE_SAME_PLACE(ddraw::OverlayFx, alpha_src_depth, DDOVERLAYFX, dwAlphaSrcConstBitDepth);
S3RE_SAME_PLACE(ddraw::OverlayFx, src_key, DDOVERLAYFX, dckSrcColorkey);
S3RE_SAME_PLACE(ddraw::OverlayFx, flags, DDOVERLAYFX, dwFlags);

static_assert(sizeof(framework::SoundBufferDescription) == sizeof(DSBUFFERDESC1));
S3RE_SAME_PLACE(framework::SoundBufferDescription, format, DSBUFFERDESC1, lpwfxFormat);

static_assert(sizeof(PixelRect) == sizeof(RECT));
S3RE_SAME_PLACE(PixelRect, left, RECT, left);
S3RE_SAME_PLACE(PixelRect, top, RECT, top);
S3RE_SAME_PLACE(PixelRect, right, RECT, right);
S3RE_SAME_PLACE(PixelRect, bottom, RECT, bottom);
static_assert(sizeof(PixelPoint) == sizeof(POINT));
S3RE_SAME_PLACE(PixelPoint, x, POINT, x);
S3RE_SAME_PLACE(PixelPoint, y, POINT, y);
static_assert(sizeof(PixelSize) == sizeof(SIZE));
S3RE_SAME_PLACE(PixelSize, width, SIZE, cx);
S3RE_SAME_PLACE(PixelSize, height, SIZE, cy);

static_assert(sizeof(FontDescription) == sizeof(LOGFONTA));
S3RE_SAME_PLACE(FontDescription, weight, LOGFONTA, lfWeight);
S3RE_SAME_PLACE(FontDescription, char_set, LOGFONTA, lfCharSet);
S3RE_SAME_PLACE(FontDescription, face, LOGFONTA, lfFaceName);
static_assert(sizeof(FontMetrics) == sizeof(TEXTMETRICA));
S3RE_SAME_PLACE(FontMetrics, height, TEXTMETRICA, tmHeight);
S3RE_SAME_PLACE(FontMetrics, ascent, TEXTMETRICA, tmAscent);
S3RE_SAME_PLACE(FontMetrics, descent, TEXTMETRICA, tmDescent);
S3RE_SAME_PLACE(FontMetrics, external_leading, TEXTMETRICA, tmExternalLeading);
S3RE_SAME_PLACE(FontMetrics, char_set, TEXTMETRICA, tmCharSet);

static_assert(sizeof(FoundFile) == sizeof(WIN32_FIND_DATAA));
S3RE_SAME_PLACE(FoundFile, size_high, WIN32_FIND_DATAA, nFileSizeHigh);
S3RE_SAME_PLACE(FoundFile, name, WIN32_FIND_DATAA, cFileName);
S3RE_SAME_PLACE(FoundFile, short_name, WIN32_FIND_DATAA, cAlternateFileName);

static_assert(sizeof(CalendarTime) == sizeof(SYSTEMTIME));
S3RE_SAME_PLACE(CalendarTime, weekday, SYSTEMTIME, wDayOfWeek);
S3RE_SAME_PLACE(CalendarTime, year, SYSTEMTIME, wYear);
S3RE_SAME_PLACE(CalendarTime, milliseconds, SYSTEMTIME, wMilliseconds);

static_assert(sizeof(FileTime) == sizeof(FILETIME));
S3RE_SAME_PLACE(FileTime, low, FILETIME, dwLowDateTime);

static_assert(sizeof(MemoryRegion) == sizeof(MEMORY_BASIC_INFORMATION));
S3RE_SAME_PLACE(MemoryRegion, start, MEMORY_BASIC_INFORMATION, BaseAddress);
S3RE_SAME_PLACE(MemoryRegion, allocation_start, MEMORY_BASIC_INFORMATION, AllocationBase);
S3RE_SAME_PLACE(MemoryRegion, bytes, MEMORY_BASIC_INFORMATION, RegionSize);
S3RE_SAME_PLACE(MemoryRegion, state, MEMORY_BASIC_INFORMATION, State);
S3RE_SAME_PLACE(MemoryRegion, protection, MEMORY_BASIC_INFORMATION, Protect);

static_assert(sizeof(SystemProperties) == sizeof(SYSTEM_INFO));
S3RE_SAME_PLACE(SystemProperties, page_bytes, SYSTEM_INFO, dwPageSize);
S3RE_SAME_PLACE(SystemProperties, allocation_bytes, SYSTEM_INFO, dwAllocationGranularity);

static_assert(sizeof(WindowClass) == sizeof(WNDCLASSA));
S3RE_SAME_PLACE(WindowClass, procedure, WNDCLASSA, lpfnWndProc);
S3RE_SAME_PLACE(WindowClass, program, WNDCLASSA, hInstance);
S3RE_SAME_PLACE(WindowClass, background, WNDCLASSA, hbrBackground);
S3RE_SAME_PLACE(WindowClass, name, WNDCLASSA, lpszClassName);

static_assert(sizeof(SizedWindowClass) == sizeof(WNDCLASSEXA));
S3RE_SAME_PLACE(SizedWindowClass, procedure, WNDCLASSEXA, lpfnWndProc);
S3RE_SAME_PLACE(SizedWindowClass, name, WNDCLASSEXA, lpszClassName);
S3RE_SAME_PLACE(SizedWindowClass, small_icon, WNDCLASSEXA, hIconSm);

static_assert(sizeof(WindowCreation) == sizeof(CREATESTRUCTA));
S3RE_SAME_PLACE(WindowCreation, menu, CREATESTRUCTA, hMenu);
S3RE_SAME_PLACE(WindowCreation, parent, CREATESTRUCTA, hwndParent);
S3RE_SAME_PLACE(WindowCreation, height, CREATESTRUCTA, cy);
S3RE_SAME_PLACE(WindowCreation, width, CREATESTRUCTA, cx);
S3RE_SAME_PLACE(WindowCreation, y, CREATESTRUCTA, y);
S3RE_SAME_PLACE(WindowCreation, x, CREATESTRUCTA, x);
S3RE_SAME_PLACE(WindowCreation, title, CREATESTRUCTA, lpszName);
S3RE_SAME_PLACE(WindowCreation, extended_style, CREATESTRUCTA, dwExStyle);

static_assert(sizeof(QueuedMessage) == sizeof(MSG));
S3RE_SAME_PLACE(QueuedMessage, window, MSG, hwnd);
S3RE_SAME_PLACE(QueuedMessage, message, MSG, message);
S3RE_SAME_PLACE(QueuedMessage, w, MSG, wParam);
S3RE_SAME_PLACE(QueuedMessage, l, MSG, lParam);

static_assert(sizeof(WindowPainting) == sizeof(PAINTSTRUCT));
S3RE_SAME_PLACE(WindowPainting, area, PAINTSTRUCT, rcPaint);

static_assert(sizeof(SystemVersion) == sizeof(OSVERSIONINFOA));
S3RE_SAME_PLACE(SystemVersion, platform, OSVERSIONINFOA, dwPlatformId);

static_assert(sizeof(ExceptionRecord) == sizeof(EXCEPTION_RECORD));
S3RE_SAME_PLACE(ExceptionRecord, code, EXCEPTION_RECORD, ExceptionCode);
S3RE_SAME_PLACE(ExceptionRecord, address, EXCEPTION_RECORD, ExceptionAddress);
S3RE_SAME_PLACE(ExceptionRecord, details, EXCEPTION_RECORD, ExceptionInformation);

static_assert(sizeof(ProcessorState) == sizeof(CONTEXT));
static_assert(alignof(ProcessorState) == alignof(CONTEXT));
S3RE_SAME_PLACE(ProcessorState, cs, CONTEXT, SegCs);
S3RE_SAME_PLACE(ProcessorState, ds, CONTEXT, SegDs);
S3RE_SAME_PLACE(ProcessorState, es, CONTEXT, SegEs);
S3RE_SAME_PLACE(ProcessorState, fs, CONTEXT, SegFs);
S3RE_SAME_PLACE(ProcessorState, gs, CONTEXT, SegGs);
S3RE_SAME_PLACE(ProcessorState, ss, CONTEXT, SegSs);
S3RE_SAME_PLACE(ProcessorState, flags, CONTEXT, EFlags);
#if S3RE_64BIT()
S3RE_SAME_PLACE(ProcessorState, rip, CONTEXT, Rip);
S3RE_SAME_PLACE(ProcessorState, rsp, CONTEXT, Rsp);
S3RE_SAME_PLACE(ProcessorState, rax, CONTEXT, Rax);
S3RE_SAME_PLACE(ProcessorState, rbx, CONTEXT, Rbx);
S3RE_SAME_PLACE(ProcessorState, rcx, CONTEXT, Rcx);
S3RE_SAME_PLACE(ProcessorState, rdx, CONTEXT, Rdx);
S3RE_SAME_PLACE(ProcessorState, rsi, CONTEXT, Rsi);
S3RE_SAME_PLACE(ProcessorState, rdi, CONTEXT, Rdi);
S3RE_SAME_PLACE(ProcessorState, rbp, CONTEXT, Rbp);
#else
S3RE_SAME_PLACE(ProcessorState, eip, CONTEXT, Eip);
S3RE_SAME_PLACE(ProcessorState, esp, CONTEXT, Esp);
S3RE_SAME_PLACE(ProcessorState, eax, CONTEXT, Eax);
S3RE_SAME_PLACE(ProcessorState, ebx, CONTEXT, Ebx);
S3RE_SAME_PLACE(ProcessorState, ecx, CONTEXT, Ecx);
S3RE_SAME_PLACE(ProcessorState, edx, CONTEXT, Edx);
S3RE_SAME_PLACE(ProcessorState, esi, CONTEXT, Esi);
S3RE_SAME_PLACE(ProcessorState, edi, CONTEXT, Edi);
S3RE_SAME_PLACE(ProcessorState, ebp, CONTEXT, Ebp);
#endif

static_assert(sizeof(ExceptionPointers) == sizeof(EXCEPTION_POINTERS));
S3RE_SAME_PLACE(ExceptionPointers, record, EXCEPTION_POINTERS, ExceptionRecord);
S3RE_SAME_PLACE(ExceptionPointers, state, EXCEPTION_POINTERS, ContextRecord);

static_assert(sizeof(cd_audio::OpenParameters) == sizeof(MCI_OPEN_PARMSA));
S3RE_SAME_PLACE(cd_audio::OpenParameters, alias, MCI_OPEN_PARMSA, lpstrAlias);

static_assert(sizeof(cd_audio::PlayParameters) == sizeof(MCI_PLAY_PARMS));
S3RE_SAME_PLACE(cd_audio::PlayParameters, to, MCI_PLAY_PARMS, dwTo);

static_assert(sizeof(cd_audio::SetParameters) == sizeof(MCI_SET_PARMS));
S3RE_SAME_PLACE(cd_audio::SetParameters, audio, MCI_SET_PARMS, dwAudio);

static_assert(sizeof(cd_audio::StatusParameters) == sizeof(MCI_STATUS_PARMS));
S3RE_SAME_PLACE(cd_audio::StatusParameters, item, MCI_STATUS_PARMS, dwItem);

// The values.
static_assert(kFileReadAccess == GENERIC_READ);
static_assert(kFileWriteAccess == GENERIC_WRITE);
static_assert(kFileShareRead == FILE_SHARE_READ);
static_assert(kFileCreateAlways == CREATE_ALWAYS);
static_assert(kFileOpenExisting == OPEN_EXISTING);
static_assert(kFileNormal == FILE_ATTRIBUTE_NORMAL);
static_assert(kFileSequentialRead == FILE_FLAG_SEQUENTIAL_SCAN);
static_assert(kSeekFromStart == FILE_BEGIN);
static_assert(kSeekFromHere == FILE_CURRENT);
static_assert(kSeekFromEnd == FILE_END);
static_assert(kViewPrivateCopy == FILE_MAP_COPY);
static_assert(kViewRead == FILE_MAP_READ);
static_assert(kPagesInUse == MEM_COMMIT);
static_assert(kPageNoAccess == PAGE_NOACCESS);
static_assert(kPageReadOnly == PAGE_READONLY);
static_assert(kPagePrivateCopy == PAGE_WRITECOPY);
static_assert(kPageCodeReadWrite == PAGE_EXECUTE_READWRITE);
static_assert(kPageCodePrivateCopy == PAGE_EXECUTE_WRITECOPY);
static_assert(kPageGuard == PAGE_GUARD);
static_assert(kWindowCreated == WM_CREATE);
static_assert(kWindowDestroyed == WM_DESTROY);
static_assert(kAnyPlace == static_cast<std::int32_t>(CW_USEDEFAULT));
static_assert(kLeaveInQueue == PM_NOREMOVE);
static_assert(kScreenWidthMetric == SM_CXSCREEN);
static_assert(kScreenHeightMetric == SM_CYSCREEN);
static_assert(kBoxOk == MB_OK);
static_assert(kBoxError == MB_ICONHAND);
static_assert(kBoxInFrontOfAll == MB_SYSTEMMODAL);
static_assert(kRegistryAllAccess == KEY_ALL_ACCESS);
static_assert(fault::kAccessViolation == EXCEPTION_ACCESS_VIOLATION);
static_assert(fault::kFloatDenormalOperand == EXCEPTION_FLT_DENORMAL_OPERAND);
static_assert(fault::kFloatDivisionByZero == EXCEPTION_FLT_DIVIDE_BY_ZERO);
static_assert(fault::kFloatInexactResult == EXCEPTION_FLT_INEXACT_RESULT);
static_assert(fault::kFloatInvalidOperation == EXCEPTION_FLT_INVALID_OPERATION);
static_assert(fault::kFloatOverflow == EXCEPTION_FLT_OVERFLOW);
static_assert(fault::kFloatStackCheck == EXCEPTION_FLT_STACK_CHECK);
static_assert(fault::kFloatUnderflow == EXCEPTION_FLT_UNDERFLOW);
static_assert(fault::kIntegerDivisionByZero == EXCEPTION_INT_DIVIDE_BY_ZERO);
static_assert(fault::kStackOverflow == EXCEPTION_STACK_OVERFLOW);

static_assert(sizeof(framework::CCriticalSection) == sizeof(CRITICAL_SECTION));

#undef S3RE_SAME_PLACE

}  // namespace

}  // namespace s3re::game

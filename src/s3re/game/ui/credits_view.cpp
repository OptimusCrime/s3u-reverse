// The credits dialog's view (Blue Byte's Credits\cpp_exo_text__diverses.h;
// libs-r11). Structures in ui/credits_text.h.
//
//   0x005a4160 CreditsView::Draw() thiscall: the surface's DC (GetDC, slot
//              0x44 of its interface +8; a failure other than
//              DDERR_WASSTILLDRAWING goes through CSurface::CheckResult
//              0x5bf2e0 "CSurface::DDGetDC", and it tries again until one
//              gives 0), the scroller's timer updated with the time
//              (cmy::impuls::Timer::Update 0x59f250, GetTickCount through
//              cmy::impuls::Now 0x59f2b0), the text drawn into (0, 0,
//              width, height) (_t_Scroller::Draw 0x5a1bf0), the DC given
//              back (ReleaseDC, slot 0x68, CheckResult "CSurface::
//              DDReleaseDC"; once more after DDERR_SURFACELOST).
//   0x0059fcd0 FileData::FileData(const char* name) ret 4: fopen(name,
//              "r") (missing: "file klemmt(fehlt?)"), the size by fseek /
//              ftell, malloc(size) ("OutOfMemory"), fread into it (its count
//              becomes the size; the stream's error flag: "file klemmt,
//              lesefehler"), fclose. A throw closes the file (the owner
//              FileHandle, ~FileHandle 0x59fdf0).
//   0x005a1f70 CreditsText::Load(file, HDC, width, height) ret 0x10 -> AL:
//              0 if it ran before; else the file read (FileData, owned until
//              the scanner takes it), every blank run and token of it to
//              TextLayout::AddToken, the DC's font restored, the scanner's
//              data freed, and a new scroller (interval = the layout's frame
//              limit); 1. Its catch of cmy::exceptions::Exception reports
//              ("tokenize", line 0x1ad) and rethrows: ours reports from a
//              __finally after a filter has seen the exception, in the
//              original's order (the try block's objects first, the report,
//              then the file owner), which differs only for an exception
//              nobody catches.
//   0x005a3fc0 CreditsView::Init(CSurface*) ret 4: stores the surface, the
//              time (cmy::impuls::Now), the surface's width and height
//              (GetSurfaceDesc, slot 0x58, CheckResult "CSurface::
//              DDGetSurfaceDesc", once more after DDERR_SURFACELOST), its DC
//              (as Draw), Load of g_gameFolder + "data.dat" (a std::string
//              built by string_concat_cstr 0x401c70 and freed by erase +
//              _Tidy; unwinding: ~string / _Tidy_free), the DC given back,
//              then the scroller's timer: no catch-up, clamp, Restart(time);
//              EAX = Restart's.
// EAX of Draw and FileData is not used by the callers; Load's AL neither
// (CreditsView::Init).

#include "game/call.h"
#include "game/layout.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/credits_text.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <windows.h>

#include <cstdint>
#include <excpt.h>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/directx_surface.cpp
std::int32_t __fastcall DirectX_CSurface_CheckResult(void* self, void*, std::int32_t hr, const char* where);
// ui/credits_debug.cpp
std::uint32_t __fastcall cmy_impuls_Timer_Restart(cmy::Timer* self, void*, std::int32_t now);
std::uint32_t __fastcall cmy_impuls_Timer_Update(cmy::Timer* self, void*, std::int32_t now);
void __fastcall Credits_ReportCaughtException(void* exception, const char* message, const char* file,
                                              std::uint32_t line);
void __fastcall Credits_ReportCreatingException(const char* message, const char* file, std::uint32_t line);
}  // namespace s3re::game

namespace s3re::game::credits {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/credits_fonts.cpp
void __fastcall Credits_Scroller_Draw(Scroller* self, void*, void* dc, const std::int32_t* rect);
// ui/credits_layout.cpp
Scanner* __fastcall Credits_Scanner_Construct(Scanner* self, void*, FileData** source);
Scroller* __fastcall Credits_Scroller_Construct(Scroller* self, void*, TextLayout* layout, std::int32_t interval);
std::uint32_t __fastcall Credits_Scanner_NextToken(Scanner* self, void*);
void __fastcall Credits_TextLayout_AddToken(TextLayout* self, void*, const char* token, std::uint32_t length, void* dc,
                                            std::int32_t width, std::int32_t);
// ui/credits_view.cpp
std::uint32_t __fastcall Credits_CreditsText_Load(CreditsText* self, void*, const char* file, void* dc,
                                                  std::int32_t width, std::int32_t height);
void* __fastcall Credits_FileData_Construct(FileData* self, void*, const char* name);
}  // namespace s3re::game::credits

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void* __cdecl Crt_Malloc(std::uint32_t size);
// msvc6/crt_support.cpp
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);
// msvc6/host_crt_heap.cpp
void HostCrt_Free();
// msvc6/host_crt_stdio.cpp
struct Msvc6File;
Msvc6File* __cdecl HostCrt_Fopen(const char* name, const char* mode);
std::int32_t __cdecl HostCrt_Fseek(Msvc6File* file, std::int32_t offset, std::int32_t origin);
std::int32_t __cdecl HostCrt_Ftell(Msvc6File* file);
std::uint32_t __cdecl HostCrt_Fread(void* buffer, std::uint32_t size, std::uint32_t count, Msvc6File* file);
std::int32_t __cdecl HostCrt_Fclose(Msvc6File* file);
// msvc6/import_thunks.cpp
void Impuls_Now();
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game::credits {

using framework::CSurface;

namespace {

constexpr std::uintptr_t kCheckResult = 0x005bf2e0;   // DirectX::CSurface::CheckResult
constexpr std::uintptr_t kNow = 0x0059f2b0;           // cmy::impuls::Now (GetTickCount)
constexpr std::uintptr_t kTimerUpdate = 0x0059f250;   // cmy::impuls::Timer::Update
constexpr std::uintptr_t kScrollerDraw = 0x005a1bf0;  // _t_Scroller::Draw

constexpr std::uint32_t kGetDCSlot = 0x44;
constexpr std::uint32_t kReleaseDCSlot = 0x68;
constexpr std::int32_t kWasStillDrawing = static_cast<std::int32_t>(0x8876021c);  // DDERR_WASSTILLDRAWING
constexpr std::int32_t kSurfaceLost = static_cast<std::int32_t>(0x887601c2);      // DDERR_SURFACELOST

using GetDCFn = std::int32_t(__stdcall*)(void* iface, void** dc);
using ReleaseDCFn = std::int32_t(__stdcall*)(void* iface, void* dc);
using NowFn = std::int32_t(__stdcall*)();

template <typename Fn>
Fn Slot(void* iface, std::uint32_t offset) {
    const auto* vtable = *static_cast<const std::uintptr_t* const*>(iface);
    return reinterpret_cast<Fn>(vtable[offset / 4]);
}

std::int32_t Check(CSurface* surface, std::int32_t hr, const char* where) {
    return S3RE_CALL(kCheckResult, DirectX_CSurface_CheckResult)(surface, nullptr, hr, where);
}

}  // namespace

using ViewFn = void(__fastcall*)(CreditsView* self, void* edx);
using FileDataConstructFn = void*(__fastcall*)(FileData* self, void* edx, const char* name);
using LoadFn = std::uint32_t(__fastcall*)(CreditsText* self, void* edx, const char* file, void* dc, std::int32_t width,
                                          std::int32_t height);

void __fastcall Credits_CreditsView_Draw(CreditsView* self, void* edx);
void* __fastcall Credits_FileData_Construct(FileData* self, void* edx, const char* name);
std::uint32_t __fastcall Credits_CreditsText_Load(CreditsText* self, void* edx, const char* file, void* dc,
                                                  std::int32_t width, std::int32_t height);

S3RE_HOOK(0x005a4160, Credits_CreditsView_Draw, ViewFn, Original_Credits_CreditsView_Draw, Credits_CreditsView_Draw);
S3RE_HOOK(0x0059fcd0, Credits_FileData_Construct, FileDataConstructFn, Original_Credits_FileData_Construct,
          Credits_FileData_Construct);
S3RE_HOOK(0x005a1f70, Credits_CreditsText_Load, LoadFn, Original_Credits_CreditsText_Load, Credits_CreditsText_Load);
using InitFn = std::uint32_t(__fastcall*)(CreditsView* self, void* edx, CSurface* surface);
std::uint32_t __fastcall Credits_CreditsView_Init(CreditsView* self, void* edx, CSurface* surface);
S3RE_HOOK(0x005a3fc0, Credits_CreditsView_Init, InitFn, Original_Credits_CreditsView_Init, Credits_CreditsView_Init);

// Purpose: Draws one frame of the credits: advances the scrolling by the
// time and draws the visible text onto the dialog's surface.
void __fastcall Credits_CreditsView_Draw(CreditsView* self, void* /*edx*/) {
    CSurface* surface = static_cast<CSurface*>(self->surface);
    void* dc;
    for (;;) {
        void* const iface = surface->simple.surface;
        std::int32_t hr = Slot<GetDCFn>(iface, kGetDCSlot)(iface, &dc);
        if (hr == 0) {
            break;
        }
        if (hr != kWasStillDrawing) {
            hr = Check(surface, hr, texts::kDDGetDC);
        }
        if (hr == 0) {
            break;
        }
    }
    const std::int32_t now = S3RE_CALL_AS(kNow, msvc6::Impuls_Now, NowFn)();
    S3RE_CALL(kTimerUpdate, cmy_impuls_Timer_Update)(&self->text.scroller->timer, nullptr, now);
    const std::int32_t rect[4] = {0, 0, self->width, self->height};
    S3RE_CALL(kScrollerDraw, Credits_Scroller_Draw)(reinterpret_cast<game::credits::Scroller*>(self->text.scroller),
                                                    nullptr, dc, rect);
    surface = static_cast<CSurface*>(self->surface);
    void* iface = surface->simple.surface;
    if (Check(surface, Slot<ReleaseDCFn>(iface, kReleaseDCSlot)(iface, dc), texts::kDDReleaseDC) == kSurfaceLost) {
        iface = surface->simple.surface;
        Check(surface, Slot<ReleaseDCFn>(iface, kReleaseDCSlot)(iface, dc), texts::kDDReleaseDC);
    }
}

namespace {

// The CRT's stdio (platform functions, called where the original does).
constexpr std::uintptr_t kFopen = 0x00621543;
constexpr std::uintptr_t kFseek = 0x00621993;
constexpr std::uintptr_t kFtell = 0x00621810;
constexpr std::uintptr_t kMalloc = 0x00621784;
constexpr std::uintptr_t kFread = 0x0062166d;
constexpr std::uintptr_t kFclose = 0x00621459;
constexpr std::uintptr_t kFree = 0x00621b7e;
constexpr std::uintptr_t kReportCreatingException = 0x0059e7d0;
constexpr std::uintptr_t kReportCaughtException = 0x0059e790;
constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
constexpr std::uintptr_t kFileDataConstruct = 0x0059fcd0;
constexpr std::uintptr_t kScannerConstruct = 0x0059fee0;
constexpr std::uintptr_t kNextToken = 0x0059fe00;
constexpr std::uintptr_t kAddToken = 0x005a0d20;
constexpr std::uintptr_t kScrollerConstruct = 0x005a1b70;

constexpr std::int32_t kSeekSet = 0;
constexpr std::int32_t kSeekEnd = 2;
constexpr std::int32_t kStreamError = 0x20;  // FILE::_flag _IOERR
constexpr std::uint32_t kObjFont = 6;
constexpr std::uint32_t kLineFileMissing = 0x15;
constexpr std::uint32_t kLineOutOfMemory = 0x9f;
constexpr std::uint32_t kLineReadError = 0x1c;
constexpr std::uint32_t kLineTokenize = 0x1ad;
constexpr DWORD kCppException = 0xE06D7363;  // MSVC's C++ exception code

#pragma pack(push, 1)
struct CrtFile {  // the CRT's FILE (only the flags are read)
    std::uint8_t unknown00[0xc];
    std::int32_t flag;  // +0x0c
};
#pragma pack(pop)

using FopenFn = CrtFile*(__cdecl*)(const char* name, const char* mode);
using FseekFn = std::int32_t(__cdecl*)(CrtFile* file, std::int32_t offset, std::int32_t origin);
using FtellFn = std::int32_t(__cdecl*)(CrtFile* file);
using FreadFn = std::int32_t(__cdecl*)(void* buffer, std::int32_t size, std::int32_t count, CrtFile* file);
using FcloseFn = std::int32_t(__cdecl*)(CrtFile* file);
using FreeFn = void(__cdecl*)(void* block);

[[noreturn]] void ThrowCmyException(const char* message, const char* file, std::uint32_t line) {
    S3RE_CALL(kReportCreatingException, Credits_ReportCreatingException)(message, file, line);
    volatile std::uint8_t exception;
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(
        const_cast<std::uint8_t*>(&exception), reinterpret_cast<const void*>(throw_info::kCmyException));
    __assume(0);
}

void Fclose(CrtFile* file) { S3RE_CALL_AS(kFclose, msvc6::HostCrt_Fclose, FcloseFn)(file); }
void Free(void* block) { S3RE_CALL_AS(kFree, msvc6::HostCrt_Free, FreeFn)(block); }

// The file read by FileData's constructor while the handle is owned.
void ReadFileData(FileData* self, CrtFile* file) {
    S3RE_CALL_AS(kFseek, msvc6::HostCrt_Fseek, FseekFn)(file, 0, kSeekEnd);
    const std::int32_t size = S3RE_CALL_AS(kFtell, msvc6::HostCrt_Ftell, FtellFn)(file);
    S3RE_CALL_AS(kFseek, msvc6::HostCrt_Fseek, FseekFn)(file, 0, kSeekSet);
    self->bytes = reinterpret_cast<char*>(S3RE_CALL(kMalloc, msvc6::Crt_Malloc)(size));
    if (self->bytes == nullptr) {
        ThrowCmyException(texts::kOutOfMemoryText.c_str(), texts::kCreditsOwnersSource.c_str(), kLineOutOfMemory);
    }
    self->size = S3RE_CALL_AS(kFread, msvc6::HostCrt_Fread, FreadFn)(self->bytes, 1, size, file);
    if ((file->flag & kStreamError) != 0) {
        ThrowCmyException(texts::kFileStuckReadError.c_str(), texts::kCreditsScanningSource.c_str(), kLineReadError);
    }
}

// Load's exception filter: notes a cmy::exceptions::Exception (and the
// object) for the report of the __finally; never handles it.
struct CaughtNote {
    bool cmy;
    void* object;
};

int NoteCmyException(const EXCEPTION_POINTERS* pointers, CaughtNote* note) {
    const EXCEPTION_RECORD* record = pointers->ExceptionRecord;
    if (record->ExceptionCode == kCppException && record->NumberParameters >= 3 &&
        record->ExceptionInformation[2] == throw_info::kCmyException) {
        note->cmy = true;
        note->object = reinterpret_cast<void*>(record->ExceptionInformation[1]);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

// The try block of Load (states 1..3): the scanner and the font restorer.
struct LoadState {
    Scanner scanner;
    bool scannerBuilt;
    void* previousFont;
    bool fontSaved;
};

void TokenizeFile(CreditsText* self, FileData** owner, const char* file, void* dc, std::int32_t width,
                  std::int32_t height, LoadState& state) {
    S3RE_CALL(kFileDataConstruct, Credits_FileData_Construct)(reinterpret_cast<game::credits::FileData*>(*owner),
                                                              nullptr, file);
    S3RE_CALL(kScannerConstruct, Credits_Scanner_Construct)(reinterpret_cast<game::credits::Scanner*>(&state.scanner),
                                                            nullptr,
                                                            reinterpret_cast<game::credits::FileData**>(owner));
    state.scannerBuilt = true;
    state.previousFont = g_importGetCurrentObject.get()(dc, kObjFont);
    state.fontSaved = true;
    while ((S3RE_CALL(kNextToken, Credits_Scanner_NextToken)(reinterpret_cast<game::credits::Scanner*>(&state.scanner),
                                                             nullptr) &
            0xFF) != 0) {
        if (state.scanner.blankLength > 0) {
            S3RE_CALL(kAddToken, Credits_TextLayout_AddToken)(
                reinterpret_cast<game::credits::TextLayout*>(&self->layout), nullptr, state.scanner.blank,
                static_cast<std::uint32_t>(state.scanner.blankLength), dc, width, height);
        }
        if (state.scanner.tokenLength > 0) {
            S3RE_CALL(kAddToken, Credits_TextLayout_AddToken)(
                reinterpret_cast<game::credits::TextLayout*>(&self->layout), nullptr, state.scanner.token,
                static_cast<std::uint32_t>(state.scanner.tokenLength), dc, width, height);
        }
    }
}

void RestoreFont(void* dc, LoadState& state) {
    state.fontSaved = false;
    if (state.previousFont != nullptr) {
        g_importSelectObject.get()(dc, state.previousFont);
    }
}

void FreeScanner(LoadState& state) {
    state.scannerBuilt = false;
    if (FileData* const data = state.scanner.data) {
        Free(data->bytes);
        msvc6::GameOperatorDelete(data);
    }
}

void FreeOwner(FileData* owner) {
    if (owner != nullptr) {
        Free(owner->bytes);
        msvc6::GameOperatorDelete(owner);
    }
}

}  // namespace

// Purpose: Reads a whole file into memory (the credits text).
void* __fastcall Credits_FileData_Construct(FileData* self, void* /*edx*/, const char* name) {
    CrtFile* const file = S3RE_CALL_AS(kFopen, msvc6::HostCrt_Fopen, FopenFn)(name, texts::kReadMode.c_str());
    __try {
        if (file == nullptr) {
            ThrowCmyException(texts::kFileStuckMissing.c_str(), texts::kCreditsScanningSource.c_str(),
                              kLineFileMissing);
        }
        ReadFileData(self, file);
    } __finally {
        if (_abnormal_termination() && file != nullptr) {
            Fclose(file);  // the FileHandle owner
        }
    }
    Fclose(file);
    return self;
}

// Purpose: Reads the credits text file once and lays it out into pieces,
// then sets up the scroller that moves it.
std::uint32_t __fastcall Credits_CreditsText_Load(CreditsText* self, void* /*edx*/, const char* file, void* dc,
                                                  std::int32_t width, std::int32_t height) {
    if (self->notLoaded == 0) {
        return 0;
    }
    self->notLoaded = 0;
    FileData* owner = static_cast<FileData*>(msvc6::GameOperatorNew(sizeof(FileData)));
    if (owner != nullptr) {
        owner->bytes = nullptr;
    }
    __try {
        CaughtNote note{false, nullptr};
        LoadState state{};
        __try {
            __try {
                TokenizeFile(self, &owner, file, dc, width, height, state);
            } __finally {
                if (_abnormal_termination()) {
                    if (state.fontSaved) {
                        RestoreFont(dc, state);
                    }
                    if (state.scannerBuilt) {
                        FreeScanner(state);
                    }
                    if (note.cmy) {  // the catch block 0x5a20d6, then the rethrow
                        S3RE_CALL(kReportCaughtException, Credits_ReportCaughtException)(
                            note.object, texts::kTokenize.c_str(), texts::kCreditsTextSource.c_str(), kLineTokenize);
                    }
                }
            }
        } __except (NoteCmyException(GetExceptionInformation(), &note)) {
        }
        RestoreFont(dc, state);
        FreeScanner(state);
        Scroller* scroller = static_cast<Scroller*>(msvc6::GameOperatorNew(sizeof(Scroller)));
        if (scroller != nullptr) {
            scroller = S3RE_CALL(kScrollerConstruct, Credits_Scroller_Construct)(
                reinterpret_cast<game::credits::Scroller*>(scroller), nullptr,
                reinterpret_cast<game::credits::TextLayout*>(&self->layout), self->layout.frameLimit);
        }
        self->scroller = scroller;
    } __finally {
        FreeOwner(owner);  // the FileData owner (state 0), also after a throw
    }
    return 1;
}

namespace {

constexpr std::uintptr_t kGetSurfaceDescSlot = 0x58;
constexpr std::uintptr_t kConcatChars = 0x00401c70;   // std::string::string_concat_cstr
constexpr std::uintptr_t kStringErase = 0x00407b10;   // std::string::erase
constexpr std::uintptr_t kStringTidy = 0x00402170;    // std::string::_Tidy
constexpr std::uintptr_t kStringDestroy = 0x00401b60; // std::string::~string
constexpr std::uintptr_t kStringTidyFree = 0x00401d20;
constexpr std::uintptr_t kLoad = 0x005a1f70;          // CreditsText::Load
constexpr std::uintptr_t kTimerRestart = 0x0059f2a0;  // cmy::impuls::Timer::Restart
constexpr std::uint32_t kSurfaceDescBytes = 0x6c;     // DDSURFACEDESC

#pragma pack(push, 1)
struct SurfaceDesc {  // DDSURFACEDESC (only the size and the dimensions are used)
    std::uint32_t size;    // +0x00
    std::uint32_t flags;   // +0x04
    std::uint32_t height;  // +0x08
    std::uint32_t width;   // +0x0c
    std::uint8_t rest[kSurfaceDescBytes - 0x10];
};
#pragma pack(pop)
static_assert(sizeof(SurfaceDesc) == kSurfaceDescBytes);

using GetSurfaceDescFn = std::int32_t(__stdcall*)(void* iface, SurfaceDesc* desc);

// Init's unwind states of the path string (unwind map 0x680e00).
enum class PathState { None, Built, Erasing };

void* GetDCRetrying(CSurface* surface) {
    void* dc;
    for (;;) {
        void* const iface = surface->simple.surface;
        std::int32_t hr = Slot<GetDCFn>(iface, kGetDCSlot)(iface, &dc);
        if (hr == 0) {
            break;
        }
        if (hr != kWasStillDrawing) {
            hr = Check(surface, hr, texts::kDDGetDC);
        }
        if (hr == 0) {
            break;
        }
    }
    return dc;
}

void ReleaseDC(CSurface* surface, void* dc) {
    void* iface = surface->simple.surface;
    if (Check(surface, Slot<ReleaseDCFn>(iface, kReleaseDCSlot)(iface, dc), texts::kDDReleaseDC) == kSurfaceLost) {
        iface = surface->simple.surface;
        Check(surface, Slot<ReleaseDCFn>(iface, kReleaseDCSlot)(iface, dc), texts::kDDReleaseDC);
    }
}

void LoadText(CreditsView* self, void* dc, msvc6::String* path, PathState* state) {
    S3RE_CALL(kConcatChars, msvc6::String_ConcatChars)(path, &g_gameFolder.get(), texts::kCreditsFileName.c_str());
    *state = PathState::Built;
    const char* const name = path->ptr != nullptr ? path->ptr : g_stringNullBuffer.get();
    S3RE_CALL(kLoad, Credits_CreditsText_Load)(reinterpret_cast<game::credits::CreditsText*>(&self->text), nullptr,
                                               name, dc, self->width, self->height);
    *state = PathState::Erasing;
    S3RE_CALL(kStringErase, msvc6::String_Erase)(path, nullptr, 0, g_stringNpos.get());
    *state = PathState::None;
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(path, nullptr, 1);
}

}  // namespace

// Purpose: Prepares the credits view on the dialog's surface: its size,
// the credits text laid out (DATA.DAT's folder + "data.dat"), the
// scroller's timer started.
std::uint32_t __fastcall Credits_CreditsView_Init(CreditsView* self, void* /*edx*/, CSurface* surface) {
    self->surface = surface;
    const std::int32_t now = S3RE_CALL_AS(kNow, msvc6::Impuls_Now, NowFn)();
    SurfaceDesc desc{};
    desc.size = kSurfaceDescBytes;
    void* iface = surface->simple.surface;
    if (Check(surface, Slot<GetSurfaceDescFn>(iface, kGetSurfaceDescSlot)(iface, &desc), texts::kDDGetSurfaceDesc) ==
        kSurfaceLost) {
        iface = surface->simple.surface;
        Check(surface, Slot<GetSurfaceDescFn>(iface, kGetSurfaceDescSlot)(iface, &desc), texts::kDDGetSurfaceDesc);
    }
    self->width = static_cast<std::int32_t>(desc.width);
    self->height = static_cast<std::int32_t>(desc.height);
    void* const dc = GetDCRetrying(static_cast<CSurface*>(self->surface));
    msvc6::String path;
    PathState state = PathState::None;
    __try {
        LoadText(self, dc, &path, &state);
    } __finally {
        if (_abnormal_termination()) {
            if (state == PathState::Built) {
                S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(&path, nullptr);
            } else if (state == PathState::Erasing) {
                S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(&path, nullptr);
            }
        }
    }
    ReleaseDC(static_cast<CSurface*>(self->surface), dc);
    cmy::Timer* const timer = &self->text.scroller->timer;
    timer->catch_up = 0;
    timer->clamp = 1;
    return S3RE_CALL(kTimerRestart, cmy_impuls_Timer_Restart)(timer, nullptr, now);
}

}  // namespace s3re::game::credits

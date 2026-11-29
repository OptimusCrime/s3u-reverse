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
// EAX of Draw and FileData is not used by the callers; Load's AL neither
// (CreditsView::Init).

#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/ui/credits_text.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"

#include <windows.h>

#include <cstdint>
#include <excpt.h>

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

using CheckResultFn = std::int32_t(__fastcall*)(CSurface* surface, void* edx, std::int32_t hr, const char* where);
using GetDCFn = std::int32_t(__stdcall*)(void* iface, void** dc);
using ReleaseDCFn = std::int32_t(__stdcall*)(void* iface, void* dc);
using NowFn = std::int32_t(__stdcall*)();
using TimerUpdateFn = std::uint32_t(__fastcall*)(cmy::Timer* self, void* edx, std::int32_t now);
using ScrollerDrawFn = void(__fastcall*)(Scroller* self, void* edx, void* dc, const std::int32_t* rect);

template <typename Fn>
Fn Slot(void* iface, std::uint32_t offset) {
    const auto* vtable = *static_cast<const std::uintptr_t* const*>(iface);
    return reinterpret_cast<Fn>(vtable[offset / 4]);
}

std::int32_t Check(CSurface* surface, std::int32_t hr, const char* where) {
    return reinterpret_cast<CheckResultFn>(kCheckResult)(surface, nullptr, hr, where);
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
    const std::int32_t now = reinterpret_cast<NowFn>(kNow)();
    reinterpret_cast<TimerUpdateFn>(kTimerUpdate)(&self->text.scroller->timer, nullptr, now);
    const std::int32_t rect[4] = {0, 0, self->width, self->height};
    reinterpret_cast<ScrollerDrawFn>(kScrollerDraw)(self->text.scroller, nullptr, dc, rect);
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
using MallocFn = char*(__cdecl*)(std::int32_t size);
using FreadFn = std::int32_t(__cdecl*)(void* buffer, std::int32_t size, std::int32_t count, CrtFile* file);
using FcloseFn = std::int32_t(__cdecl*)(CrtFile* file);
using FreeFn = void(__cdecl*)(void* block);
using ReportFn = void(__fastcall*)(const char* message, const char* file, std::uint32_t line);
using ReportCaughtFn = void(__fastcall*)(void* exception, const char* message, const char* file, std::uint32_t line);
using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t info);
using ScannerConstructFn = Scanner*(__fastcall*)(Scanner* self, void* edx, FileData** source);
using NextTokenFn = std::uint32_t(__fastcall*)(Scanner* self, void* edx);
using AddTokenFn = void(__fastcall*)(TextLayout* self, void* edx, const char* token, std::uint32_t length, void* dc,
                                     std::int32_t width, std::int32_t height);
using ScrollerConstructFn = Scroller*(__fastcall*)(Scroller* self, void* edx, TextLayout* layout,
                                                   std::int32_t interval);

[[noreturn]] void ThrowCmyException(const char* message, const char* file, std::uint32_t line) {
    reinterpret_cast<ReportFn>(kReportCreatingException)(message, file, line);
    volatile std::uint8_t exception;
    reinterpret_cast<ThrowFn>(kCxxThrowException)(const_cast<std::uint8_t*>(&exception), throw_info::kCmyException);
    __assume(0);
}

void Fclose(CrtFile* file) { reinterpret_cast<FcloseFn>(kFclose)(file); }
void Free(void* block) { reinterpret_cast<FreeFn>(kFree)(block); }

// The file read by FileData's constructor while the handle is owned.
void ReadFileData(FileData* self, CrtFile* file) {
    reinterpret_cast<FseekFn>(kFseek)(file, 0, kSeekEnd);
    const std::int32_t size = reinterpret_cast<FtellFn>(kFtell)(file);
    reinterpret_cast<FseekFn>(kFseek)(file, 0, kSeekSet);
    self->bytes = reinterpret_cast<MallocFn>(kMalloc)(size);
    if (self->bytes == nullptr) {
        ThrowCmyException(texts::kOutOfMemoryText.c_str(), texts::kCreditsOwnersSource.c_str(), kLineOutOfMemory);
    }
    self->size = reinterpret_cast<FreadFn>(kFread)(self->bytes, 1, size, file);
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
    reinterpret_cast<FileDataConstructFn>(kFileDataConstruct)(*owner, nullptr, file);
    reinterpret_cast<ScannerConstructFn>(kScannerConstruct)(&state.scanner, nullptr, owner);
    state.scannerBuilt = true;
    state.previousFont = g_importGetCurrentObject.get()(dc, kObjFont);
    state.fontSaved = true;
    while ((reinterpret_cast<NextTokenFn>(kNextToken)(&state.scanner, nullptr) & 0xFF) != 0) {
        if (state.scanner.blankLength > 0) {
            reinterpret_cast<AddTokenFn>(kAddToken)(&self->layout, nullptr, state.scanner.blank,
                                                    static_cast<std::uint32_t>(state.scanner.blankLength), dc, width,
                                                    height);
        }
        if (state.scanner.tokenLength > 0) {
            reinterpret_cast<AddTokenFn>(kAddToken)(&self->layout, nullptr, state.scanner.token,
                                                    static_cast<std::uint32_t>(state.scanner.tokenLength), dc, width,
                                                    height);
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
    CrtFile* const file = reinterpret_cast<FopenFn>(kFopen)(name, texts::kReadMode.c_str());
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
                        reinterpret_cast<ReportCaughtFn>(kReportCaughtException)(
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
            scroller = reinterpret_cast<ScrollerConstructFn>(kScrollerConstruct)(scroller, nullptr, &self->layout,
                                                                                self->layout.frameLimit);
        }
        self->scroller = scroller;
    } __finally {
        FreeOwner(owner);  // the FileData owner (state 0), also after a throw
    }
    return 1;
}

}  // namespace s3re::game::credits

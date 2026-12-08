// Dirk\nethelp.cpp (b3-part3): CEventFile::Open, the opening of the event
// file of the game's `-record` / `-play` options (re/commands_lockstep.md;
// the other CEventFile members are in net/net_player_setup.cpp).
//
// CEventFile::Open (0x0049db10): thiscall (const string* path, mode) ret 8.
//   The object is an fstream (MSVCIRT, old iostream) with the istream part
//   at +4, the ostream part at +0x10 and a virtual ios base (its offset in
//   the istream's vbtable, entry 1).
//   Mode 0 (read, -play): fstream::open(path, in | nocreate | binary
//     (0xa1), filebuf::openprot). When that fails (ios state != 0): the
//     state is cleared (ios::clear(0) inlined: under the ios lock when
//     LockFlg < 0), then the game folder is tried: tmp = g_gameFolder +
//     path (0x4077f0), open(tmp) again, tmp erased and freed (the inlined
//     erase(0, npos), _Tidy(true)). EH states: 0 while open runs (~string
//     0x401b60 on tmp), 1 during the erase (_Tidy_free 0x401d20). When it
//     still fails: throw new Win32::CFileNotFound(path, 1) (0x611db0; the
//     block freed if the constructor throws, EH state 2; a failed new
//     throws a null pointer), throw info 0x67b828.
//     Then: read(+0x6c, 8) (the header), pos = tellg(), seekg(0, end),
//     +0x78 = tellg() - 8, seekg(pos), +0x74 = operator new(+0x78) (null:
//     Win32::ThrowOutOfMemory("filebuf", nethelp.cpp, 270)), read(+0x74,
//     +0x78), DebugLog("%u, %u", istream gcount (+0xc), +0x78), close,
//     +0x7c = 0.
//   Mode 1 (write, -record): open(path, out | binary (0x82), openprot),
//     ostream::write(+0x6c, 8) on the ostream part (+0x10).
//   Other modes: Win32::ThrowAssertmentFailed("Falscher EventFileMode",
//     nethelp.cpp, 289) (0x6119b0; returns only from a test stub).
//   Finally +0x68 = mode. EAX: not read by the callers (CNetThread::OnStart
//   0x46a710); ours returns the mode.

#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uintptr_t kFstreamOpen = 0x0061d29f;    // fstream::open(name, mode, prot) (MSVCIRT, platform)
constexpr std::uintptr_t kIstreamRead = 0x0061d500;    // istream::read(buffer, n)
constexpr std::uintptr_t kIstreamTellg = 0x0061d496;   // istream::tellg()
constexpr std::uintptr_t kIstreamSeekgDir = 0x0061d42a;  // istream::seekg(offset, dir)
constexpr std::uintptr_t kIstreamSeekg = 0x0061d3c2;   // istream::seekg(pos)
constexpr std::uintptr_t kFstreamClose = 0x0061d2f2;   // fstream::close()
constexpr std::uintptr_t kOstreamWrite = 0x0061d34a;   // ostream::write(buffer, n)
constexpr std::uintptr_t kMtLock = 0x0061d1b5;         // _mtlock (CRT)
constexpr std::uintptr_t kMtUnlock = 0x0061d1c0;       // _mtunlock (CRT)
constexpr std::uintptr_t kConcatString = 0x004077f0;   // string(left + right), __fastcall helper
constexpr std::uintptr_t kCFileNotFoundConstruct = 0x00611db0;  // Win32::CFileNotFound(name, kind)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;        // Win32::ThrowOutOfMemory
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;   // Win32::ThrowAssertmentFailed

constexpr std::uint32_t kReadMode = 0;           // -play
constexpr std::uint32_t kWriteMode = 1;          // -record
constexpr std::uint32_t kOpenRead = 0xa1;        // ios::in | ios::nocreate | ios::binary
constexpr std::uint32_t kOpenWrite = 0x82;       // ios::out | ios::binary
constexpr std::uint32_t kSeekEnd = 2;            // ios::end
constexpr std::uint32_t kHeaderBytes = 8;
constexpr std::uint32_t kFileNotFoundBytes = 0x28;  // sizeof(Win32::CFileNotFound)
constexpr std::uint32_t kFileNotFoundKind = 1;
constexpr std::int32_t kOutOfMemoryLine = 270;
constexpr std::int32_t kWrongModeLine = 289;

#pragma pack(push, 1)
// CEventFile (Dirk\nethelp.cpp; the fields used here).
struct EventFile {
    std::uint32_t vtable;              // +0x00
    std::uint32_t istream_vbtable;     // +0x04 the istream part's vbtable (entry 1: the ios offset)
    std::uint32_t istream_getline;     // +0x08
    std::uint32_t istream_gcount;      // +0x0c bytes of the last read, probably
    std::uint8_t ostream[0x68 - 0x10];  // +0x10 the ostream part, then the ios
    std::uint32_t mode;                // +0x68 1: writing (-record), 0: reading (-play)
    std::uint32_t header[2];           // +0x6c the file header
    std::uint32_t buffer;              // +0x74 the whole file when reading
    std::int32_t size;                 // +0x78 its size
    std::int32_t position;             // +0x7c the read position
};
static_assert(offsetof(EventFile, istream_gcount) == 0x0c);
static_assert(offsetof(EventFile, mode) == 0x68);
static_assert(offsetof(EventFile, header) == 0x6c);
static_assert(offsetof(EventFile, position) == 0x7c);

// ios (MSVCIRT): the fields the inlined clear() touches.
struct Ios {
    std::uint32_t vtable;     // +0x00
    std::uint32_t streambuf;  // +0x04
    std::uint32_t state;      // +0x08
    std::uint8_t unk0c[0x34 - 0x0c];
    std::int32_t lock_flag;   // +0x34 LockFlg (< 0: the stream locks)
    std::uint8_t lock[0x18];  // +0x38 x_lock (a CRITICAL_SECTION)
};
static_assert(offsetof(Ios, state) == 0x08);
static_assert(offsetof(Ios, lock_flag) == 0x34);
#pragma pack(pop)

using OpenFn = std::uint32_t(__fastcall*)(void* self, void* edx, const char* name, std::uint32_t mode,
                                          std::int32_t prot);
using StreamIoFn = std::uint32_t(__fastcall*)(void* self, void* edx, const void* buffer, std::uint32_t n);
using StreamFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using SeekDirFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::int32_t offset, std::uint32_t dir);
using SeekFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t position);
using MtLockFn = std::uint32_t(__cdecl*)(void* criticalSection);
using ConcatFn = msvc6::String*(__fastcall*)(msvc6::String* self, const msvc6::String* left,
                                             const msvc6::String* right);
using FileNotFoundFn = void*(__fastcall*)(void* self, void* edx, const char* name, std::uint32_t kind);
using ThrowFn = void(__fastcall*)(const char* text, const char* file, std::int32_t line);

template <typename F>
F Fn(std::uintptr_t address) {
    return reinterpret_cast<F>(address);
}

void* IstreamOf(EventFile* file) {
    return &file->istream_vbtable;
}

// The virtual ios base, through the istream part's vbtable.
Ios* IosOf(EventFile* file) {
    const auto* vbtable = reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(file->istream_vbtable));
    return reinterpret_cast<Ios*>(reinterpret_cast<std::uintptr_t>(IstreamOf(file)) + vbtable[1]);
}

bool Failed(EventFile* file) {
    return IosOf(file)->state != 0;
}

void Open(EventFile* file, const char* name, std::uint32_t mode) {
    Fn<OpenFn>(kFstreamOpen)(IstreamOf(file), nullptr, name, mode, g_filebufOpenprot.get());
}

// 0x49db75..0x49dba2: ios::clear(0), inlined.
void ClearState(EventFile* file) {
    Ios* const ios = IosOf(file);
    if (ios->lock_flag < 0) {
        Fn<MtLockFn>(kMtLock)(ios->lock);
    }
    ios->state = 0;
    if (ios->lock_flag < 0) {
        Fn<MtLockFn>(kMtUnlock)(ios->lock);
    }
}

// 0x49dba2..0x49dc45: open(g_gameFolder + path), the temporary erased and freed.
void OpenInGameFolder(EventFile* file, const msvc6::String* path) {
    msvc6::String joined;
    Fn<ConcatFn>(kConcatString)(&joined, &g_gameFolder.get(), path);
    framework::UndoOnUnwind([&] { Open(file, msvc6::detail::CStr(&joined), kOpenRead); },
                            [&] { msvc6::String_Destroy(&joined, nullptr); });
    framework::UndoOnUnwind([&] { msvc6::detail::Erase(&joined, 0, msvc6::detail::Npos()); },
                            [&] { msvc6::String_TidyFree(&joined, nullptr); });
    msvc6::String_Tidy(&joined, nullptr, 1);
}

// 0x49dc56..0x49dca0: throw new Win32::CFileNotFound(path, 1).
[[noreturn]] void ThrowFileNotFound(const msvc6::String* path) {
    void* const thrown = framework::ConstructThrownObject(kFileNotFoundBytes, [&](void* block) {
        return Fn<FileNotFoundFn>(kCFileNotFoundConstruct)(block, nullptr, msvc6::detail::CStr(path),
                                                            kFileNotFoundKind);
    });
    framework::ThrowPointer(thrown, throw_info::kCFileNotFoundPointer);
}

// 0x49dca5..0x49dd31: the header, then the rest of the file into a buffer.
void ReadWholeFile(EventFile* file) {
    void* const stream = IstreamOf(file);
    Fn<StreamIoFn>(kIstreamRead)(stream, nullptr, file->header, kHeaderBytes);
    const std::uint32_t start = Fn<StreamFn>(kIstreamTellg)(stream, nullptr);
    Fn<SeekDirFn>(kIstreamSeekgDir)(stream, nullptr, 0, kSeekEnd);
    file->size = static_cast<std::int32_t>(Fn<StreamFn>(kIstreamTellg)(stream, nullptr) - kHeaderBytes);
    Fn<SeekFn>(kIstreamSeekg)(stream, nullptr, start);
    file->buffer = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(msvc6::GameOperatorNew(static_cast<std::uint32_t>(file->size))));
    if (file->buffer == 0) {
        Fn<ThrowFn>(kThrowOutOfMemory)(texts::kFilebufText.c_str(), texts::kNetHelpSourceFile.c_str(),
                                       kOutOfMemoryLine);
    }
    Fn<StreamIoFn>(kIstreamRead)(stream, nullptr, reinterpret_cast<const void*>(file->buffer),
                                 static_cast<std::uint32_t>(file->size));
    GameDebugLog(texts::kEventFileSizesLog, file->istream_gcount, file->size);
    Fn<StreamFn>(kFstreamClose)(stream, nullptr);
    file->position = 0;
}

}  // namespace

// Purpose: Opens the event file of a recorded game: for -play the whole
// file is read into memory (from the game folder if not found as given),
// for -record a new file is started with its header.
std::uint32_t __fastcall CEventFile_Open(std::uintptr_t self, void*, const msvc6::String* path, std::uint32_t mode) {
    EventFile* const file = reinterpret_cast<EventFile*>(self);
    if (mode == kReadMode) {
        Open(file, msvc6::detail::CStr(path), kOpenRead);
        if (Failed(file)) {
            ClearState(file);
            OpenInGameFolder(file, path);
        }
        if (Failed(file)) {
            ThrowFileNotFound(path);
        }
        ReadWholeFile(file);
    } else if (mode == kWriteMode) {
        Open(file, msvc6::detail::CStr(path), kOpenWrite);
        Fn<StreamIoFn>(kOstreamWrite)(file->ostream, nullptr, file->header, kHeaderBytes);
    } else {
        Fn<ThrowFn>(kThrowAssertmentFailed)(texts::kWrongEventFileMode.c_str(), texts::kNetHelpSourceFile.c_str(),
                                            kWrongModeLine);
    }
    file->mode = mode;
    return mode;
}

using EventFileOpenFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, const msvc6::String* path,
                                                   std::uint32_t mode);
S3RE_HOOK_UNVERIFIED(0x0049db10, CEventFile_Open, EventFileOpenFn, Original_CEventFile_Open, CEventFile_Open);

// ---------------------------------------------------------------------------
// Tests (b3-part3; written, not run yet): the event file at kThis in a
// random buffer (game/ui/member_test_kit.h), its istream vbtable pointing
// at an ios at +0x84 (LockFlg random sign). The fstream calls, _mtlock /
// _mtunlock, operator new / delete, DebugLog and the two throwers are
// recording stubs (the throwers return, as the originals' code after them
// is reached then too). open's effect sets the ios state: the first try
// fails in one case of two, the game-folder try always succeeds (the
// CFileNotFound throw is left to the emulator spec). The game folder +
// path concatenation 0x4077f0 is a stub building a string whose text lies
// in the buffer; the erase and _Tidy run. tellg gives 8, then 8 + size.
// Modes 0, 1 and others. Compared: EAX, the calls, the whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kIosOffset = 0x80;   // the vbtable's entry 1: ios at this + 4 + 0x80
constexpr std::size_t kPathAt = 0x0100;    // the path string
constexpr std::size_t kPathText = 0x0140;
constexpr std::size_t kJoinedText = 0x0200;  // the concatenation's text
constexpr std::size_t kNewBlock = 0x3000;
constexpr std::uintptr_t kDebugLog = 0x00428720;

struct OpenChoices {
    bool failFirst;
    bool newFails;
    std::uint32_t size;
    int tells;
};
OpenChoices g_open;

msvc6::String* __fastcall ConcatStub(msvc6::String* self, const msvc6::String* left, const msvc6::String* right) {
    const std::uintptr_t base = kit::Current().base;
    auto* const text = reinterpret_cast<char*>(base + kJoinedText);
    text[-1] = 0;  // unshared
    std::memcpy(text, "C:/x/event.rec", 15);
    self->allocator = 0;
    self->ptr = text;
    self->len = 14;
    self->res = 14;
    const std::uint32_t args[2] = {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(left)),
                                   static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(right))};
    kit::Record(kConcatString, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self)), args, 2, false);
    return self;
}

std::uint32_t OpenEffect(const kit::Call& call, const std::uint32_t*) {
    const std::uintptr_t base = kit::Current().base;
    switch (call.callee) {
    case kFstreamOpen: {
        const bool first = call.args[0] == 0xbe000000u + kPathText;
        auto* const ios = reinterpret_cast<Ios*>(base + kThis + 4 + kIosOffset);
        ios->state = first && g_open.failFirst ? 2 : 0;
        return call.self;
    }
    case kIstreamTellg:
        return kHeaderBytes + (g_open.tells++ == 0 ? 0 : g_open.size);
    case msvc6::kOperatorNew:
        return g_open.newFails ? 0 : static_cast<std::uint32_t>(base + kNewBlock);
    default:
        return call.callee ^ call.self ^ call.args[0];
    }
}

void OpenSetup(test::Rng& r, std::uint8_t* b) {
    g_open.failFirst = r.Chance(1, 2);
    g_open.newFails = r.Chance(1, 8);
    g_open.size = r.Below(0x40);
    g_open.tells = 0;
    kit::Link(b, kThis + 4, kit::kVbTables);
    kit::Put(b, kit::kVbTables + 4, kIosOffset);
    kit::Put(b, kThis + 4 + kIosOffset + 0x34, r.Chance(1, 2) ? 0xffffffffu : r.Below(4));
    kit::Put(b, kPathAt + 4, 0);
    kit::Link(b, kPathAt + 4, kPathText);
    kit::Put(b, kPathAt + 8, 9);
    std::memcpy(b + kPathText, "event.rec", 10);
}

using OpenFnType = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, const msvc6::String* path,
                                              std::uint32_t mode);

void CompareOpen(test::Context& ctx, OpenFnType ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kFstreamOpen, 3>()
        .This<kIstreamRead, 2>()
        .This<kIstreamTellg, 0>()
        .This<kIstreamSeekgDir, 2>()
        .This<kIstreamSeekg, 1>()
        .This<kFstreamClose, 0>()
        .This<kOstreamWrite, 2>()
        .Cdecl<kMtLock, 1>()
        .Cdecl<kMtUnlock, 1>()
        .Cdecl<kDebugLog, 3>()
        .Fast<kThrowOutOfMemory, 1>()
        .Fast<kThrowAssertmentFailed, 1>()
        .Cdecl<msvc6::kOperatorNew, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    test::ScopedJump concat(kConcatString, reinterpret_cast<const void*>(&ConcatStub));
    const auto mode = [](test::Rng& r) { return r.Chance(1, 8) ? 2 + r.Below(3) : r.Below(2); };
    kit::Compare(
        ctx, "CEventFile::Open", cases, OpenSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            return Original_CEventFile_Open(base + kThis, nullptr, reinterpret_cast<const msvc6::String*>(base + kPathAt),
                                            mode(r));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return ours(base + kThis, nullptr, reinterpret_cast<const msvc6::String*>(base + kPathAt), mode(r));
        },
        0, &OpenEffect);  // EAX: not read by the caller
}

// Wrong: the read position left as it was.
std::uint32_t __fastcall WrongOpen(std::uintptr_t self, void* edx, const msvc6::String* path, std::uint32_t mode) {
    const std::int32_t position = reinterpret_cast<EventFile*>(self)->position;
    const std::uint32_t result = CEventFile_Open(self, edx, path, mode);
    reinterpret_cast<EventFile*>(self)->position = position;
    return result;
}

}  // namespace

S3RE_TEST(EventFileOpen_MatchOriginal) {
    CompareOpen(ctx, &CEventFile_Open, 400);
}

S3RE_TEST(EventFileOpen_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareOpen(probe, &WrongOpen, 200);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game

// The constructors of Menus::priv::CFTPThread (Dirk\MenuNetThread.cpp,
// r20-part3), the thread that downloads files from an FTP server for the
// lobby (the download dialog, the lobby banner).
//
// Layout (re/structs.md has no entry; the destructor 0x466280 is in
// menu_net_thread.cpp): +0 vbptr (vbtable 0x6574ac: the virtual bases
// Win32::CThread at +0xa8 and Win32::CMessageQueue at +0xd0), the
// Win32::CMessagedThread part at +0, a Win32::CInternetConnection at +8, a
// Win32::CFTPSession at +0x18, +0x2c the owner (the window to notify,
// probably), strings +0x30 the host and +0x40 the path, +0x50 the file
// names (WCValOrderedVector<String>), +0x6c the file sizes or indices
// (WCValOrderedVector<unsigned>), +0x88 / +0x8c (byte) / +0x90 the progress
// (0), +0x94 the status text ("No problems so far").
//
// CFTPThread::CFTPThread (0x00464a10; caller CDownloadDialog's constructor):
//   thiscall (const String* url, const WCValOrderedVector<String>* files,
//   const vector<unsigned>* sizes, owner, most derived) ret 0x14.
// CFTPThread::CFTPThread (0x00464df0; was CFTPThread::CFTPThread_464df0;
//   caller the lobby banner download 0x448d20): thiscall (const String*
//   url, unsigned value, owner, most derived) ret 0x10: one file, the
//   path's last component; DebugLog "FTP: Start downloading file %s" and
//   "FTP: %s %s %s" (host, directory, file).
// Both: the virtual bases only as the most derived object; the bases and
// members; the vtables through the vbtable (with the vtordisp before the
// CThread part); host = url.substr(6, find("/", 6) - 6) (after "ftp://"),
// path = url.substr(find("/", 6)). EAX = this.
//
// Allocator bytes (the empty allocator object of each string): copied from
// whatever byte the original names, here the low byte of the argument
// whose stack slot it uses (the members' bytes are compared); the
// temporaries' bytes come from uninitialized stack bytes in the second
// constructor (ours: 0; they're never read). The strings and vectors
// aren't destroyed when a callee throws (no unwinding; known difference).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::uint32_t __fastcall String_Find(const ::s3re::msvc6::String* self, void*, const char* s, std::uint32_t pos,
                                     std::uint32_t n);  // msvc6/string_search.cpp
}  // namespace s3re::msvc6
namespace s3re::game {
std::uint32_t __fastcall Win32_CThread_Construct(void* self, void*, std::uint32_t a,
                                                 std::uint32_t b);  // game/framework/framework_helpers.cpp
void* __fastcall Win32_CMessageQueue_Construct(void* self, void*,
                                               std::uint32_t window);  // game/framework/win32_classes.cpp
void* __fastcall Win32_CMessagedThread_Construct(
    void* self, void*, std::uint32_t a, std::uint32_t b,
    std::uint32_t mostDerived);  // game/framework/win32_app_constructors.cpp
void* __fastcall Win32_CInternetConnection_Construct(void* self, void*);  // game/framework/win32_internet.cpp
void* __fastcall Win32_CFTPSession_Construct(void* self, void*,
                                             void* handle);  // game/framework/win32_internet.cpp
std::uint32_t __fastcall WCValOrderedVector_String_IndexCheck(::s3re::watcom::VectorBase* self, void*,
                                                              std::int32_t index);  // game/ui/ui_list_vectors.cpp
}  // namespace s3re::game
namespace s3re::watcom {
::s3re::watcom::VectorBase* __fastcall VectorConstructor_457ea0(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_466110(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall DwordVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                            const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t __fastcall StringVector_InsertAt(::s3re::watcom::PtrVector* self, void*, std::int32_t index,
                                               const ::s3re::msvc6::String* value);  // watcom/string_vector.cpp
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            std::uint32_t value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kThreadCtor = 0x0060df70;          // Win32::CThread::CThread(0, 0)
constexpr std::uintptr_t kMessageQueueCtor = 0x0060d690;    // Win32::CMessageQueue::CMessageQueue(0)
constexpr std::uintptr_t kMessagedThreadCtor = 0x0060f290;  // Win32::CMessagedThread::CMessagedThread(0, 0, 0)
constexpr std::uintptr_t kInternetCtor = 0x00618a50;        // Win32::CInternetConnection::CInternetConnection
constexpr std::uintptr_t kFtpSessionCtor = 0x00619110;      // Win32::CFTPSession::CFTPSession(0)
constexpr std::uintptr_t kStringVectorCtor = 0x00457ea0;    // WCOrderedVectorBase<String>(10, 5)
constexpr std::uintptr_t kUIntVectorCtor = 0x00466110;      // WCOrderedVectorBase<unsigned>(n, grow)
constexpr std::uintptr_t kDwordVectorAssign = 0x00463ab0;   // DwordVector_Assign(other)
constexpr std::uintptr_t kStringFromCstr = 0x00407a50;      // std::string(const char*, const allocator&)
constexpr std::uintptr_t kStringSubstr = 0x004078a0;        // std::string(const string&, pos, n, const allocator&)
constexpr std::uintptr_t kStringFind = 0x00409b40;          // std::string::find(const char*, pos, n)
constexpr std::uintptr_t kStringErase = 0x00407b10;         // std::string::erase(pos, n)
constexpr std::uintptr_t kStringDefault = 0x00407880;       // std::string(const allocator&)
constexpr std::uintptr_t kStringVectorIndex = 0x00428c80;   // WCValOrderedVector<String>::IndexCheck
constexpr std::uintptr_t kStringVectorInsertAt = 0x004148a0;  // WCValOrderedVector<String>::insertAt(i, s*)
constexpr std::uintptr_t kPtrVectorInsertAt = 0x00428d10;     // watcom::PtrVector::insertAt(i, value*)

constexpr std::uint32_t kNpos = 0xffffffffu;
constexpr std::uint32_t kSchemeLength = 6;  // "ftp://"
constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrow = 5;
constexpr std::int32_t kThreadBaseOffset = 0xa8;  // the vtordisp: vbtable entry minus this

#pragma pack(push, 1)
struct FtpThreadView {
    std::uint32_t vbptr;            // +0x00
    std::uint8_t unk004[0x2c - 4];  // the CMessagedThread part, +8 the connection, +0x18 the session
    std::uint32_t owner;            // +0x2c
    String host;                    // +0x30
    String path;                    // +0x40
    VectorBase files;               // +0x50 WCValOrderedVector<String>
    VectorBase sizes;               // +0x6c WCValOrderedVector<unsigned>
    std::uint32_t progress;         // +0x88
    std::uint8_t done;              // +0x8c
    std::uint8_t unk08d[3];
    std::uint32_t total;            // +0x90
    String status;                  // +0x94
};
#pragma pack(pop)
static_assert(offsetof(FtpThreadView, owner) == 0x2c);
static_assert(offsetof(FtpThreadView, files) == 0x50);
static_assert(offsetof(FtpThreadView, sizes) == 0x6c);
static_assert(offsetof(FtpThreadView, progress) == 0x88);
static_assert(offsetof(FtpThreadView, status) == 0x94);
static_assert(sizeof(FtpThreadView) == 0xa4);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using Member4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
const char* CStrOrNull(const String& s) { return s.ptr != nullptr ? s.ptr : g_stringNullBuffer.get(); }

// The slash after "ftp://host": find("/", from, 1).
std::uint32_t FindSlash(const String* s, std::uint32_t from) {
    return S3RE_CALL(kStringFind, msvc6::String_Find)(
        reinterpret_cast<const msvc6::String*>(s), nullptr, reinterpret_cast<const char*>(texts::kSlash.c_str()),
        from, static_cast<std::uint32_t>(std::strlen(texts::kSlash.c_str())));
}

// target = substr; then the temporary emptied (erase) and released.
void AssignPiece(String* target, const String* source, std::uint32_t pos, std::uint32_t n, const void* allocator) {
    String piece{};
    S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr)(reinterpret_cast<msvc6::String*>(&piece), nullptr,
                                                       reinterpret_cast<const msvc6::String*>(source), pos, n,
                                                       reinterpret_cast<const std::uint8_t*>(allocator));
    msvc6::String_AssignSubstr(target, nullptr, &piece, 0, kNpos);
    S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(&piece), nullptr, 0, kNpos);
    msvc6::String_Tidy(&piece, nullptr, 1);
}

// The bases and the members up to +0x6c (both constructors).
void ConstructBases(std::uint32_t self, std::uint32_t owner, std::uint32_t mostDerived, std::uint8_t allocator) {
    auto* const ftp = reinterpret_cast<FtpThreadView*>(static_cast<std::uintptr_t>(self));
    if (mostDerived != 0) {
        ftp->vbptr = vbtables::kCFTPThread;
        S3RE_CALL(kThreadCtor, Win32_CThread_Construct)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(self + 0xa8)), nullptr, 0, 0);
        S3RE_CALL(kMessageQueueCtor, Win32_CMessageQueue_Construct)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(self + 0xd0)), nullptr, 0);
    }
    S3RE_CALL(kMessagedThreadCtor, Win32_CMessagedThread_Construct)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, 0, 0, 0);
    S3RE_CALL(kInternetCtor, Win32_CInternetConnection_Construct)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self + 8)), nullptr);
    S3RE_CALL(kFtpSessionCtor, Win32_CFTPSession_Construct)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self + 0x18)), nullptr, 0);
    ftp->owner = owner;
    ftp->host.allocator = allocator;
    msvc6::String_Tidy(&ftp->host, nullptr, 0);
    ftp->path.allocator = allocator;
    msvc6::String_Tidy(&ftp->path, nullptr, 0);
    S3RE_CALL(kStringVectorCtor, watcom::VectorConstructor_457ea0)(
        reinterpret_cast<watcom::VectorBase*>(&ftp->files), nullptr, kVectorCapacity, kVectorGrow);
    ftp->files.vtable = vtables::kStringVector;
}

// The status text: built in a temporary, copied through a second one.
void SetStatusText(FtpThreadView* ftp, const void* allocator1, const void* allocator2) {
    String text{};
    String copy{};
    S3RE_CALL(kStringFromCstr, msvc6::String_FromText)(
        reinterpret_cast<msvc6::String*>(&text), nullptr,
        reinterpret_cast<const char*>(texts::kFtpNoProblems.c_str()),
        reinterpret_cast<const std::uint8_t*>(allocator1));
    S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr)(reinterpret_cast<msvc6::String*>(&copy), nullptr,
                                                       reinterpret_cast<const msvc6::String*>(&text), 0, kNpos,
                                                       reinterpret_cast<const std::uint8_t*>(allocator2));
    msvc6::String_AssignSubstr(&ftp->status, nullptr, &copy, 0, kNpos);
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&text, nullptr, 1);
}

// The vtables of the virtual bases, through the vbtable.
void SetBaseVtables(std::uint32_t self) {
    const auto* const vbtable = reinterpret_cast<const std::int32_t*>(
        static_cast<std::uintptr_t>(reinterpret_cast<const FtpThreadView*>(static_cast<std::uintptr_t>(self))->vbptr));
    const auto at = [self](std::int32_t offset) {
        return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(self + static_cast<std::uint32_t>(offset)));
    };
    *at(vbtable[1]) = vtables::kCFTPThread_thread;
    *at(vbtable[1] + 4) = vtables::kCFTPThread_waitable;
    *at(vbtable[2]) = vtables::kCFTPThread_queue;
    *at(vbtable[1] - 4) = static_cast<std::uint32_t>(vbtable[1] - kThreadBaseOffset);
}

// host = url.substr(6, slash - 6), path = url.substr(slash).
void SplitUrl(FtpThreadView* ftp, const String* url, const void* allocator) {
    std::uint32_t slash = FindSlash(url, kSchemeLength);
    AssignPiece(&ftp->host, url, kSchemeLength, slash - kSchemeLength, allocator);
    slash = FindSlash(url, kSchemeLength);
    AssignPiece(&ftp->path, url, slash, kNpos, allocator);
}

}  // namespace

using FtpThreadFilesFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, const String* url,
                                                    std::uint32_t files, std::uint32_t sizes, std::uint32_t owner,
                                                    std::uint32_t mostDerived);
using FtpThreadFileFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, const String* url,
                                                   std::uint32_t value, std::uint32_t owner, std::uint32_t mostDerived);
std::uint32_t __fastcall CFTPThread_ConstructFiles(std::uint32_t self, void* edx, const String* url,
                                                   std::uint32_t files, std::uint32_t sizes, std::uint32_t owner,
                                                   std::uint32_t mostDerived);
std::uint32_t __fastcall CFTPThread_ConstructFile(std::uint32_t self, void* edx, const String* url, std::uint32_t value,
                                                  std::uint32_t owner, std::uint32_t mostDerived);

S3RE_HOOK(0x00464a10, CFTPThread_ConstructFiles, FtpThreadFilesFn, Original_CFTPThread_ConstructFiles,
          CFTPThread_ConstructFiles);
S3RE_HOOK(0x00464df0, CFTPThread_ConstructFile, FtpThreadFileFn, Original_CFTPThread_ConstructFile,
          CFTPThread_ConstructFile);

// Purpose: Sets up the lobby's FTP download thread for a list of files on
// one server (the download dialog): splits the ftp:// address into host
// and directory and remembers the file names and their sizes.
std::uint32_t __fastcall CFTPThread_ConstructFiles(std::uint32_t self, void*, const String* url, std::uint32_t files,
                                                   std::uint32_t sizes, std::uint32_t owner,
                                                   std::uint32_t mostDerived) {
    auto* const ftp = reinterpret_cast<FtpThreadView*>(static_cast<std::uintptr_t>(self));
    // The members' allocator bytes: the low byte of `url` (the argument's slot).
    const auto allocator = static_cast<std::uint8_t>(Word(url));
    ConstructBases(self, owner, mostDerived, allocator);
    S3RE_CALL(kUIntVectorCtor, watcom::VectorConstructor_466110)(
        reinterpret_cast<watcom::VectorBase*>(&ftp->sizes), nullptr, 0, 0);
    ftp->sizes.vtable = vtables::kUIntVector;
    S3RE_CALL(kDwordVectorAssign, watcom::DwordVector_Assign)(
        reinterpret_cast<watcom::VectorBase*>(&ftp->sizes), nullptr,
        reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(sizes)));
    ftp->progress = 0;
    ftp->done = 0;
    ftp->total = 0;
    ftp->status.allocator = allocator;
    msvc6::String_Tidy(&ftp->status, nullptr, 0);
    SetStatusText(ftp, &mostDerived, &owner);
    SetBaseVtables(self);
    String unused{};  // an unused local string
    unused.allocator = allocator;
    msvc6::String_Tidy(&unused, nullptr, 0);
    SplitUrl(ftp, url, &url);
    const auto* const list = reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(files));
    for (std::uint32_t i = 0; i < list->length; ++i) {
        const std::uint32_t index = S3RE_CALL(kStringVectorIndex, WCValOrderedVector_String_IndexCheck)(
            reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(files)), nullptr, i);
        S3RE_CALL(kStringVectorInsertAt, watcom::StringVector_InsertAt)(
            reinterpret_cast<watcom::PtrVector*>(&ftp->files), nullptr, ftp->files.length,
            reinterpret_cast<const msvc6::String*>(
                static_cast<std::uintptr_t>(list->data + index * sizeof(String))));
    }
    msvc6::String_Destroy(&unused, nullptr);
    return self;
}

// Purpose: Sets up the lobby's FTP download thread for one file given by
// its full ftp:// address (the lobby banner): host, directory and file
// name are split off the address.
std::uint32_t __fastcall CFTPThread_ConstructFile(std::uint32_t self, void*, const String* url, std::uint32_t value,
                                                  std::uint32_t owner, std::uint32_t mostDerived) {
    auto* const ftp = reinterpret_cast<FtpThreadView*>(static_cast<std::uintptr_t>(self));
    ConstructBases(self, owner, mostDerived, static_cast<std::uint8_t>(Word(url)));
    S3RE_CALL(kUIntVectorCtor, watcom::VectorConstructor_466110)(
        reinterpret_cast<watcom::VectorBase*>(&ftp->sizes), nullptr, kVectorCapacity, kVectorGrow);
    ftp->sizes.vtable = vtables::kUIntVector;
    ftp->progress = 0;
    ftp->total = 0;
    ftp->done = 0;
    S3RE_CALL(kStringDefault, msvc6::String_Default)(reinterpret_cast<msvc6::String*>(&ftp->status), nullptr,
                                                     reinterpret_cast<const std::uint8_t*>(&mostDerived));
    const std::uint8_t uninitialized[2] = {};  // the temporaries' allocators (uninitialized in the original)
    SetStatusText(ftp, &owner, &uninitialized[0]);
    SetBaseVtables(self);
    String directory{};
    String file{};
    S3RE_CALL(kStringDefault, msvc6::String_Default)(reinterpret_cast<msvc6::String*>(&directory), nullptr,
                                                     reinterpret_cast<const std::uint8_t*>(&uninitialized[0]));
    S3RE_CALL(kStringDefault, msvc6::String_Default)(reinterpret_cast<msvc6::String*>(&file), nullptr,
                                                     reinterpret_cast<const std::uint8_t*>(&uninitialized[1]));
    S3RE_CALL(kPtrVectorInsertAt, watcom::WordVectorInsertAt)(reinterpret_cast<watcom::VectorBase*>(&ftp->sizes),
                                                              nullptr, ftp->sizes.length, Word(&value));
    SplitUrl(ftp, url, &url);
    // The file: what follows the path's last slash.
    msvc6::String_AssignSubstr(&file, nullptr, &ftp->path, 0, kNpos);
    while (S3RE_CALL(kStringFind, msvc6::String_Find)(
               reinterpret_cast<const msvc6::String*>(&file), nullptr,
               reinterpret_cast<const char*>(texts::kSlash.c_str()), 0,
               static_cast<std::uint32_t>(std::strlen(texts::kSlash.c_str()))) != kNpos) {
        const std::uint32_t slash = S3RE_CALL(kStringFind, msvc6::String_Find)(
            reinterpret_cast<const msvc6::String*>(&file), nullptr,
            reinterpret_cast<const char*>(texts::kSlash.c_str()), 0,
            static_cast<std::uint32_t>(std::strlen(texts::kSlash.c_str())));
        AssignPiece(&file, &file, slash + 1, kNpos, &url);
    }
    // The path keeps the directory.
    AssignPiece(&ftp->path, &ftp->path, 0, ftp->path.len - file.len, &url);
    GameDebugLog(texts::kFtpStartDownloading, CStrOrNull(*url));
    S3RE_CALL(kStringVectorInsertAt, watcom::StringVector_InsertAt)(
        reinterpret_cast<watcom::PtrVector*>(&ftp->files), nullptr, ftp->files.length,
        reinterpret_cast<const msvc6::String*>(&file));
    const auto* const first = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(
        ftp->files.data + S3RE_CALL(kStringVectorIndex, WCValOrderedVector_String_IndexCheck)(
                              reinterpret_cast<watcom::VectorBase*>(&ftp->files), nullptr, 0) *
                              sizeof(String)));
    GameDebugLog(texts::kFtpThreeStrings, CStrOrNull(ftp->host), CStrOrNull(ftp->path), CStrOrNull(*first));
    // `file` destroyed: erase, then _Tidy(true) inlined.
    S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(&file), nullptr, 0, kNpos);
    if (file.ptr != nullptr) {
        auto* const count = reinterpret_cast<std::uint8_t*>(file.ptr - 1);
        if (*count == 0 || *count == 0xff) {
            msvc6::GameOperatorDelete(count);
        } else {
            --*count;
        }
    }
    file.ptr = nullptr;
    file.len = 0;
    file.res = 0;
    S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(&directory), nullptr, 0, kNpos);
    msvc6::String_Tidy(&directory, nullptr, 1);
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the scene kit. The object at kThis (its vbptr preset when not the
// most derived), the URL a string in the scene ("ftp://host/dir.../file"),
// the file list a WCValOrderedVector<String> in the scene; the Win32 base
// constructors are stubs, the string and vector code runs on the scene heap.
// ---------------------------------------------------------------------------

namespace {

using test::scene::Put32;
using test::scene::SceneAt;
using test::scene::ScenePtr;

constexpr std::size_t kThis = 0x400;     // 0x100 bytes with the virtual bases
constexpr std::size_t kUrl = 0x100;      // String
constexpr std::size_t kUrlText = 0x800;  // refcount byte, then the text
constexpr std::size_t kFiles = 0x120;    // VectorBase
constexpr std::size_t kFileStrings = 0x140;  // up to 6 Strings
constexpr std::size_t kFileTexts = 0xa00;    // 6 x 0x40
constexpr std::size_t kSizes = 0x1c0;        // VectorBase of dwords
constexpr std::size_t kSizesBlock = 0x1e0;

void InstallBaseStubs(test::CalleeStubs& stubs) {
    stubs.Install<2, kThreadCtor>();
    stubs.Install<1, kMessageQueueCtor>();
    stubs.Install<3, kMessagedThreadCtor>();
    stubs.Install<0, kInternetCtor>();
    stubs.Install<1, kFtpSessionCtor>();
}

void PutText(std::size_t at, const char* text, std::uint8_t refcount) {
    auto* const p = reinterpret_cast<char*>(ScenePtr(at));
    p[0] = static_cast<char>(refcount);
    std::strcpy(p + 1, text);
}

void PutString(std::size_t at, std::size_t textAt, const char* text, std::uint8_t refcount, test::Rng& rng) {
    PutText(textAt, text, refcount);
    auto* const s = reinterpret_cast<String*>(ScenePtr(at));
    s->allocator = static_cast<std::uint8_t>(rng.Next32());
    s->ptr = reinterpret_cast<char*>(ScenePtr(textAt + 1));
    s->len = static_cast<std::uint32_t>(std::strlen(text));
    s->res = s->len + rng.Below(4);
}

void RandomName(test::Rng& rng, char* out, std::uint32_t maxLength) {
    const std::uint32_t n = 1 + rng.Below(maxLength);
    for (std::uint32_t k = 0; k < n; ++k) {
        out[k] = static_cast<char>('a' + rng.Below(26));
    }
    out[n] = 0;
}

void SetupFtp(test::Rng& rng, bool withFiles) {
    char url[200] = "ftp://";
    RandomName(rng, url + 6, 12);
    const std::uint32_t depth = rng.Below(4);
    for (std::uint32_t k = 0; k < depth + 1; ++k) {
        std::strcat(url, "/");
        if (k < depth || !rng.Chance(1, 6)) {
            RandomName(rng, url + std::strlen(url), 10);
        }
    }
    PutString(kUrl, kUrlText, url, static_cast<std::uint8_t>(rng.Chance(1, 4) ? 0xff : 0), rng);
    auto* const ftp = reinterpret_cast<FtpThreadView*>(ScenePtr(kThis));
    ftp->vbptr = vbtables::kCFTPThread;
    if (!withFiles) {
        return;
    }
    auto* const files = reinterpret_cast<VectorBase*>(ScenePtr(kFiles));
    files->data = SceneAt(kFileStrings);
    files->length = rng.Below(7);
    files->capacity = 6;
    files->filled = static_cast<std::int32_t>(files->length);
    for (std::uint32_t k = 0; k < 6; ++k) {
        char name[16];
        RandomName(rng, name, 12);
        PutString(kFileStrings + 16 * k, kFileTexts + 0x40 * k, name, static_cast<std::uint8_t>(rng.Below(3)), rng);
    }
    auto* const sizes = reinterpret_cast<VectorBase*>(ScenePtr(kSizes));
    sizes->data = SceneAt(kSizesBlock);
    sizes->length = rng.Below(7);
    sizes->capacity = 8;
    sizes->filled = static_cast<std::int32_t>(sizes->length);
}

template <typename Fn, typename Call>
int CompareFtp(test::Context& ctx, const char* name, bool withFiles, Fn original, Fn ours, Call call, int cases) {
    test::scene::State& state = test::scene::Current();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        SetupFtp(rng, withFiles);
        const std::uint32_t value = rng.Next32();
        const std::uint32_t owner = rng.Next32();
        const std::uint32_t mostDerived = rng.Chance(1, 2) ? 0 : 1 + rng.Below(3);
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        const auto run = [&](Fn fn) {
            test::CalleeStubs stubs;
            InstallBaseStubs(stubs);
            return test::scene::Run(initial.data(), options, [&] { return call(fn, value, owner, mostDerived); },
                                    &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, name, i)) {
            ++failures;
        }
    }
    return failures;
}

int CompareFiles(test::Context& ctx, FtpThreadFilesFn ours, int cases) {
    return CompareFtp(ctx, "CFTPThread(files)", true, Original_CFTPThread_ConstructFiles, ours,
                      [](FtpThreadFilesFn fn, std::uint32_t, std::uint32_t owner, std::uint32_t mostDerived) {
                          return fn(SceneAt(kThis), nullptr, reinterpret_cast<const String*>(ScenePtr(kUrl)),
                                    SceneAt(kFiles), SceneAt(kSizes), owner, mostDerived);
                      },
                      cases);
}

int CompareFile(test::Context& ctx, FtpThreadFileFn ours, int cases) {
    return CompareFtp(ctx, "CFTPThread(file)", false, Original_CFTPThread_ConstructFile, ours,
                      [](FtpThreadFileFn fn, std::uint32_t value, std::uint32_t owner, std::uint32_t mostDerived) {
                          return fn(SceneAt(kThis), nullptr, reinterpret_cast<const String*>(ScenePtr(kUrl)), value,
                                    owner, mostDerived);
                      },
                      cases);
}

// Wrong: the progress not cleared / the owner not stored.
std::uint32_t __fastcall WrongFiles(std::uint32_t self, void* edx, const String* url, std::uint32_t files,
                                    std::uint32_t sizes, std::uint32_t owner, std::uint32_t mostDerived) {
    const std::uint32_t eax = CFTPThread_ConstructFiles(self, edx, url, files, sizes, owner, mostDerived);
    reinterpret_cast<FtpThreadView*>(static_cast<std::uintptr_t>(self))->progress = 1;
    return eax;
}
std::uint32_t __fastcall WrongFile(std::uint32_t self, void* edx, const String* url, std::uint32_t value,
                                   std::uint32_t owner, std::uint32_t mostDerived) {
    const std::uint32_t eax = CFTPThread_ConstructFile(self, edx, url, value, owner, mostDerived);
    reinterpret_cast<FtpThreadView*>(static_cast<std::uintptr_t>(self))->owner = ~owner;
    return eax;
}

}  // namespace

S3RE_TEST(FtpThreadConstruct_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareFiles(ctx, &CFTPThread_ConstructFiles, 2000), 0);
    S3RE_EXPECT_EQ(CompareFile(ctx, &CFTPThread_ConstructFile, 2000), 0);
}

S3RE_TEST(FtpThreadConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareFiles(probe, &WrongFiles, 200) > 0);
    S3RE_EXPECT(CompareFile(probe, &WrongFile, 200) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

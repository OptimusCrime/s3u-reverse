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

#include "game/framework/thread_layout.h"
#include "game/framework/win32_internet_layout.h"
#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/net/ftp_thread_layout.h"
#include "game/debug_log.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
}  // namespace s3re::msvc6
namespace s3re::game {
std::uint32_t __fastcall WCValOrderedVector_String_IndexCheck(::s3re::watcom::VectorBase* self, void*,
                                                              std::int32_t index);  // game/ui/ui_list_vectors.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall DwordVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                            const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t __fastcall StringVector_InsertAt(::s3re::watcom::PtrVector* self, void*, std::int32_t index,
                                               const ::s3re::msvc6::String* value);  // watcom/string_vector.cpp
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            const void* value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kStringVectorIndex = 0x00428c80;   // WCValOrderedVector<String>::IndexCheck
constexpr std::uintptr_t kStringVectorInsertAt = 0x004148a0;  // WCValOrderedVector<String>::insertAt(i, s*)

constexpr std::uint32_t kNpos = 0xffffffffu;
constexpr std::uint32_t kSchemeLength = 6;  // "ftp://"
constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrow = 5;

using menus::CFTPThread;

const char* CStrOrNull(const String& s) { return s.ptr != nullptr ? s.ptr : g_stringNullBuffer.get(); }

// The slash after "ftp://host": find("/", from, 1).
std::uint32_t FindSlash(const String* s, std::uint32_t from) {
    return s->Find(texts::kSlash.c_str(), from, static_cast<std::uint32_t>(std::strlen(texts::kSlash.c_str())));
}

// target = substr; then the temporary emptied (erase) and released.
void AssignPiece(String* target, const String* source, std::uint32_t pos, std::uint32_t n, std::uint8_t allocator) {
    String piece{};
    piece.FromSubstr(source, pos, n, &allocator);
    msvc6::String_AssignSubstr(target, nullptr, &piece, 0, kNpos);
    piece.Erase(0, kNpos);
    msvc6::String_Tidy(&piece, nullptr, 1);
}

// The status text: built in a temporary, copied through a second one.
void SetStatusText(CFTPThread* ftp, std::uint8_t allocator1, std::uint8_t allocator2) {
    String text{};
    String copy{};
    text.FromText(texts::kFtpNoProblems.c_str(), &allocator1);
    copy.FromSubstr(&text, 0, kNpos, &allocator2);
    msvc6::String_AssignSubstr(&ftp->status, nullptr, &copy, 0, kNpos);
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&text, nullptr, 1);
}

// host = url.substr(6, slash - 6), path = url.substr(slash).
void SplitUrl(CFTPThread* ftp, const String* url, std::uint8_t allocator) {
    std::uint32_t slash = FindSlash(url, kSchemeLength);
    AssignPiece(&ftp->host, url, kSchemeLength, slash - kSchemeLength, allocator);
    slash = FindSlash(url, kSchemeLength);
    AssignPiece(&ftp->path, url, slash, kNpos, allocator);
}

}  // namespace

using FtpThreadFilesFn = decltype(&CFTPThread_ConstructFiles);
using FtpThreadFileFn = decltype(&CFTPThread_ConstructFile);

S3RE_HOOK(0x00464a10, CFTPThread_ConstructFiles, FtpThreadFilesFn, Original_CFTPThread_ConstructFiles,
          CFTPThread_ConstructFiles);
S3RE_HOOK(0x00464df0, CFTPThread_ConstructFile, FtpThreadFileFn, Original_CFTPThread_ConstructFile,
          CFTPThread_ConstructFile);

namespace menus {

CFTPThread::CFTPThread(const String* url, const VectorBase* filesToLoad, const VectorBase* sizes,
                       std::uint32_t threadOwner)
    : CThread(0, 0, S3RE_ORIGINAL_VBTABLE(this, 0, kCFTPThread)),
      CMessageQueue(0u),
      CMessagedThread(0, 0),
      session(nullptr),
      owner(threadOwner),
      // The members' allocator bytes: the low byte of `url` (the argument's slot).
      host(msvc6::AllocatorByteFrom(url)),
      path(msvc6::AllocatorByteFrom(url)),
      files(kVectorCapacity, kVectorGrow),
      versions(0, 0),
      progress(0),
      done(0),
      error(0),
      status(msvc6::AllocatorByteFrom(url)) {
    S3RE_PART_FUNCTION(FTPThread_ConstructFilesPart, 28);
    const auto allocator = msvc6::AllocatorByteFrom(url);
    watcom::IntVectorOf(&versions)->Assign(sizes);
    SetStatusText(this, std::uint8_t{1}, static_cast<std::uint8_t>(threadOwner));
    S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kCFTPThread_thread);
    S3RE_ORIGINAL_VTABLE(static_cast<framework::CWin32Handle*>(this), kCFTPThread_waitable);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCFTPThread_queue);
    String unused{};  // an unused local string
    unused.allocator = allocator;
    msvc6::String_Tidy(&unused, nullptr, 0);
    SplitUrl(this, url, allocator);
    for (std::uint32_t i = 0; i < filesToLoad->length; ++i) {
        const std::uint32_t index = S3RE_CALL(kStringVectorIndex, WCValOrderedVector_String_IndexCheck)(
            const_cast<VectorBase*>(filesToLoad), nullptr, i);
        S3RE_CALL(kStringVectorInsertAt, watcom::StringVector_InsertAt)(
            files.Plain(), nullptr, files.length,
            static_cast<const String*>(filesToLoad->data) + index);
    }
    msvc6::String_Destroy(&unused, nullptr);
}

CFTPThread::CFTPThread(const String* url, std::uint32_t value, std::uint32_t threadOwner)
    : CThread(0, 0, S3RE_ORIGINAL_VBTABLE(this, 0, kCFTPThread)),
      CMessageQueue(0u),
      CMessagedThread(0, 0),
      session(nullptr),
      owner(threadOwner),
      // The members' allocator bytes: the low byte of `url` (the argument's slot).
      host(msvc6::AllocatorByteFrom(url)),
      path(msvc6::AllocatorByteFrom(url)),
      files(kVectorCapacity, kVectorGrow),
      versions(kVectorCapacity, kVectorGrow),
      progress(0),
      done(0),
      error(0),
      status(std::uint8_t{1}) {  // (the original's allocator byte: the "most derived" argument)
    S3RE_PART_FUNCTION(FTPThread_ConstructFilePart, 24);
    const auto allocator = msvc6::AllocatorByteFrom(url);
    const std::uint8_t uninitialized[2] = {};  // the temporaries' allocators (uninitialized in the original)
    SetStatusText(this, static_cast<std::uint8_t>(threadOwner), uninitialized[0]);
    S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kCFTPThread_thread);
    S3RE_ORIGINAL_VTABLE(static_cast<framework::CWin32Handle*>(this), kCFTPThread_waitable);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCFTPThread_queue);
    String directory{};
    String file{};
    directory.Default(&uninitialized[0]);
    file.Default(&uninitialized[1]);
    watcom::IntVectorOf(&versions)->InsertAt(versions.length, &value);
    SplitUrl(this, url, allocator);
    // The file: what follows the path's last slash.
    msvc6::String_AssignSubstr(&file, nullptr, &path, 0, kNpos);
    while (file.Find(texts::kSlash.c_str(), 0,
                      static_cast<std::uint32_t>(std::strlen(texts::kSlash.c_str()))) != kNpos) {
        const std::uint32_t slash = file.Find(texts::kSlash.c_str(), 0,
                                               static_cast<std::uint32_t>(std::strlen(texts::kSlash.c_str())));
        AssignPiece(&file, &file, slash + 1, kNpos, allocator);
    }
    // The path keeps the directory.
    AssignPiece(&path, &path, 0, path.len - file.len, allocator);
    GameDebugLog(texts::kFtpStartDownloading, CStrOrNull(*url));
    S3RE_CALL(kStringVectorInsertAt, watcom::StringVector_InsertAt)(
        files.Plain(), nullptr, files.length,
        &file);
    const auto* const first =
        files.data +
        S3RE_CALL(kStringVectorIndex, WCValOrderedVector_String_IndexCheck)(files.Plain(), nullptr, 0);
    GameDebugLog(texts::kFtpThreeStrings, CStrOrNull(host), CStrOrNull(path), CStrOrNull(*first));
    // `file` destroyed: erase, then _Tidy(true) inlined.
    file.Erase(0, kNpos);
    if (file.ptr != nullptr) {
        msvc6::detail::Release(file.ptr);
    }
    file.ptr = nullptr;
    file.len = 0;
    file.res = 0;
    directory.Erase(0, kNpos);
    msvc6::String_Tidy(&directory, nullptr, 1);
}

}  // namespace menus

// The constructors under their second names (S3RE_PART_FUNCTION), with the
// hidden last argument.
extern "C" {
S3RE_CONSTRUCT_PART(CFTPThread, FTPThread_ConstructFilesPart, const String* url, const VectorBase* files,
                    const VectorBase* sizes, std::uint32_t owner, std::uint32_t mostDerived);
S3RE_CONSTRUCT_PART(CFTPThread, FTPThread_ConstructFilePart, const String* url, std::uint32_t value,
                    std::uint32_t owner, std::uint32_t mostDerived);
}

// Purpose: Sets up the lobby's FTP download thread for a list of files on
// one server (the download dialog): splits the ftp:// address into host
// and directory and remembers the file names and their sizes.
CFTPThread* __fastcall CFTPThread_ConstructFiles(CFTPThread* ftp, void*, const String* url, const VectorBase* files,
                                                 const VectorBase* sizes, std::uint32_t owner,
                                                 std::uint32_t mostDerived) {
    return FTPThread_ConstructFilesPart(ftp, S3RE_PART_EDX(nullptr) url, files, sizes, owner, mostDerived);
}

// Purpose: Sets up the lobby's FTP download thread for one file given by
// its full ftp:// address (the lobby banner): host, directory and file
// name are split off the address.
CFTPThread* __fastcall CFTPThread_ConstructFile(CFTPThread* ftp, void*, const String* url, std::uint32_t value,
                                                std::uint32_t owner, std::uint32_t mostDerived) {
    CFTPThread* const self = FTPThread_ConstructFilePart(ftp, S3RE_PART_EDX(nullptr) url, value, owner, mostDerived);
    self->status.allocator = static_cast<std::uint8_t>(mostDerived);  // (the argument's slot)
    return self;
}

}  // namespace s3re::game

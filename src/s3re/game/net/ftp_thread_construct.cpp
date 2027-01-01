// The constructors of the FTP download thread (Dirk\MenuNetThread.cpp).

#include "containers/vector.h"
#include "game/framework/thread_layout.h"
#include "game/framework/win32_internet_layout.h"
#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/net/ftp_thread_layout.h"
#include "game/debug_log.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kSchemeLength = 6;  // "ftp://"

using menus::CFTPThread;

std::size_t FindSlash(const std::string* s, std::size_t from) { return s->find(texts::kSlash.c_str(), from); }

// "ftp://host/path": the host and, from the slash on, the path.
void SplitUrl(CFTPThread* ftp, const std::string* url) {
    const std::size_t slash = FindSlash(url, kSchemeLength);
    ftp->host = url->substr(kSchemeLength, slash - kSchemeLength);
    ftp->path = url->substr(slash);
}

}  // namespace

S3RE_METHOD(0x00464a10, menus::CFTPThread::CFTPThread);
S3RE_METHOD(0x00464df0, menus::CFTPThread::CFTPThread);

namespace menus {

// For a list of files on one server (the download dialog): the ftp:// address gives host and directory.
CFTPThread::CFTPThread(const std::string* url, const containers::Vector<std::string>& filesToLoad,
                       const containers::Vector<std::uint32_t>& sizes, std::uint32_t threadOwner)
    : CThread(0, 0),
      CMessageQueue(nullptr),
      CMessagedThread(0, 0),
      session(nullptr),
      owner(threadOwner),
      host(),
      path(),
      files(filesToLoad),
      versions(sizes),
      progress(0),
      done(0),
      error(0),
      status() {
    status = texts::kFtpNoProblems.c_str();
    SplitUrl(this, url);
}

CFTPThread::CFTPThread(const std::string* url, std::uint32_t value, std::uint32_t threadOwner)
    : CThread(0, 0),
      CMessageQueue(nullptr),
      CMessagedThread(0, 0),
      session(nullptr),
      owner(threadOwner),
      host(),
      path(),
      progress(0),
      done(0),
      error(0),
      status() {
    status = texts::kFtpNoProblems.c_str();
    std::string file;
    versions.Append(value);
    SplitUrl(this, url);
    // The file: what follows the path's last slash.
    file = path;
    file = file.substr(file.rfind('/') + 1);
    path = path.substr(0, path.size() - file.size());
    DebugLog(texts::kFtpStartDownloading, url->c_str());
    files.Append(file);
    DebugLog(texts::kFtpThreeStrings, host.c_str(), path.c_str(), files.At(0).c_str());
}

}  // namespace menus

}  // namespace s3re::game

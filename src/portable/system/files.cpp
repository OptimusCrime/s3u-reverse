// Files, folders and mapped files (system/files.h) with the C++ library
// (docs/portable_plan.md). Paths as the game writes them: backslashes, letters of any
// case, code page 1252.

#include "system/files.h"

#include "log.h"
#include "system/c_library.h"
#include "system/objects.h"
#include "system/texts.h"
#include "system/times.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <fcntl.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
#include <share.h>
#else
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace s3re {
namespace portable {
namespace {

constexpr std::uint32_t kLongestPath = 260;  // of FoundFile::name
constexpr std::uint32_t kFolder = 0x10;      // of FoundFile::attributes

std::string NameOf(const fs::path& path) {
    const auto text = path.u8string();
    return FromUtf8(std::string(text.begin(), text.end()));
}

fs::path PathOfUtf8(const std::string& text) { return fs::path(std::u8string(text.begin(), text.end())); }

struct Mapping : Object {
    fs::path path;  // empty: memory only
    std::size_t bytes = 0;
};

std::mutex g_viewLock;
std::map<const void*, std::unique_ptr<std::uint64_t[]>> g_views;

struct Search : Object {
    std::vector<FoundFile> found;
    std::size_t next = 0;
};

// Windows' patterns: `*` any text, `?` one letter, and "*.*" everything.
bool Matches(const char* pattern, const char* name) {
    if (*pattern == '\0') {
        return *name == '\0';
    }
    if (*pattern == '*') {
        return Matches(pattern + 1, name) || (*name != '\0' && Matches(pattern, name + 1));
    }
    if (*name == '\0') {
        return false;
    }
    return (*pattern == '?' || SameLetters({*pattern}, {*name})) && Matches(pattern + 1, name + 1);
}

// The error for a file that isn't there: whether its folder is.
std::uint32_t WhatIsMissing(const fs::path& path) {
    std::error_code error;
    return path.has_parent_path() && !fs::is_directory(path.parent_path(), error) ? kErrorPathNotFound
                                                                                  : kErrorFileNotFound;
}

int Fail(const std::error_code& error, const fs::path& path) {
    if (error == std::errc::no_such_file_or_directory || error == std::errc::not_a_directory) {
        SetLastSystemError(WhatIsMissing(path));
    } else if (error == std::errc::file_exists) {
        SetLastSystemError(kErrorAlreadyExists);
    } else {
        SetLastSystemError(kErrorAccessDenied);
    }
    return 0;
}

std::uint32_t AttributesOf(const fs::path& path) {
    std::error_code error;
    const fs::file_status status = fs::status(path, error);
    if (!fs::exists(status)) {
        return kNoAttributes;
    }
    const std::uint32_t readOnly =
        (status.permissions() & fs::perms::owner_write) == fs::perms::none ? kFileReadOnly : 0;
    if (fs::is_directory(status)) {
        return kFolder;
    }
    return readOnly != 0 ? readOnly : kFileNormal;
}

FileTime WrittenAt(const fs::path& path) {
#ifdef _WIN32
    struct _stat64 status{};
    _wstat64(path.c_str(), &status);
#else
    struct stat status{};
    stat(path.c_str(), &status);
#endif
    return FileTimeOf(status.st_mtime);
}

// A file by number; -1: failed.
int OpenNumber(const fs::path& path, bool writes, bool makeEmpty) {
#ifdef _WIN32
    int number = -1;
    _wsopen_s(&number, path.c_str(),
              _O_BINARY | _O_NOINHERIT | (writes ? _O_RDWR : _O_RDONLY) | (makeEmpty ? _O_CREAT | _O_TRUNC : 0),
              _SH_DENYNO, _S_IREAD | _S_IWRITE);
    return number;
#else
    return open(path.c_str(), O_CLOEXEC | (writes ? O_RDWR : O_RDONLY) | (makeEmpty ? O_CREAT | O_TRUNC : 0), 0666);
#endif
}

void CloseNumber(int number) {
    if (number >= 0) {
#ifdef _WIN32
        _close(number);
#else
        close(number);
#endif
    }
}

// The bytes read or written, less than `size` only at the file's end or on a full disk; -1: failed.
long long ReadFrom(int number, void* buffer, std::size_t size) {
    std::size_t done = 0;
    while (done < size) {
        const std::size_t part = (std::min)(size - done, static_cast<std::size_t>(1) << 30);
#ifdef _WIN32
        const long long read = _read(number, static_cast<char*>(buffer) + done, static_cast<unsigned>(part));
#else
        const long long read = ::read(number, static_cast<char*>(buffer) + done, part);
#endif
        if (read < 0) {
            return -1;
        }
        if (read == 0) {
            break;
        }
        done += static_cast<std::size_t>(read);
    }
    return static_cast<long long>(done);
}

long long WriteTo(int number, const void* buffer, std::size_t size) {
    std::size_t done = 0;
    while (done < size) {
        const std::size_t part = (std::min)(size - done, static_cast<std::size_t>(1) << 30);
#ifdef _WIN32
        const long long written = _write(number, static_cast<const char*>(buffer) + done, static_cast<unsigned>(part));
#else
        const long long written = ::write(number, static_cast<const char*>(buffer) + done, part);
#endif
        if (written <= 0) {
            return done != 0 ? static_cast<long long>(done) : -1;
        }
        done += static_cast<std::size_t>(written);
    }
    return static_cast<long long>(done);
}

long long Seek(int number, long long offset, int from) {
#ifdef _WIN32
    return _lseeki64(number, offset, from);
#else
    return lseek(number, offset, from);
#endif
}

struct File : Object {
    ~File() override { CloseNumber(number); }
    int number = -1;      // open()'s; no FILE*, whose buffer has no use here
    bool writes = false;  // (a new file is open()ed for writing in any case)
    fs::path path;
};

}  // namespace

fs::path FileOf(const char* path) {
    std::string text = Utf8Of(path);
    std::replace(text.begin(), text.end(), '\\', '/');
    const fs::path asked = PathOfUtf8(text);
    std::error_code error;
    if (asked.empty() || fs::exists(asked, error)) {
        return asked;
    }
    // Step by step: each part as it is, or the entry with the same letters.
    fs::path found = asked.root_path();
    for (const fs::path& part : asked.relative_path()) {
        if (part.empty() || fs::exists(found / part, error)) {
            found /= part;
            continue;
        }
        const std::string name = NameOf(part);
        fs::path match = part;
        for (const auto& entry : fs::directory_iterator(found.empty() ? fs::path(".") : found, error)) {
            if (SameLetters(NameOf(entry.path().filename()), name)) {
                match = entry.path().filename();
                break;
            }
        }
        found /= match;
    }
    return found;
}

std::string GamePath(const fs::path& path) {
    std::string text = NameOf(path);
    std::replace(text.begin(), text.end(), '/', '\\');
    return text;
}

}  // namespace portable

using namespace portable;

void* OpenFileHandle(const char* name, std::uint32_t access, std::uint32_t, void*, std::uint32_t disposition,
                     std::uint32_t, void*) {
    if (Tracing()) {
        S3RE_LOG("open file %s, access %x, how %u", name, access, disposition);
    }
    const fs::path path = FileOf(name);
    std::error_code error;
    const bool exists = fs::exists(path, error);
    if (exists && fs::is_directory(path, error)) {
        SetLastSystemError(kErrorAccessDenied);
        return NoFile();
    }
    if (exists && disposition == kFileCreateNew) {
        SetLastSystemError(kErrorFileExists);
        return NoFile();
    }
    if (!exists && (disposition == kFileOpenExisting || disposition == kFileEmptyExisting)) {
        SetLastSystemError(WhatIsMissing(path));
        return NoFile();
    }
    const bool make = !exists || disposition == kFileCreateAlways || disposition == kFileEmptyExisting;
    const int number = OpenNumber(path, make || (access & kFileWriteAccess) != 0, make);
    if (number < 0) {
        SetLastSystemError(!exists && WhatIsMissing(path) == kErrorPathNotFound ? kErrorPathNotFound
                                                                                : kErrorAccessDenied);
        return NoFile();
    }
    auto* const file = new File;
    file->number = number;
    file->writes = (access & kFileWriteAccess) != 0;
    file->path = path;
    SetLastSystemError(exists && (disposition == kFileCreateAlways || disposition == kFileOpenAlways)
                           ? kErrorAlreadyExists
                           : kErrorNone);
    return static_cast<Object*>(file);
}

int ReadFromFile(void* handle, void* buffer, std::uint32_t size, std::uint32_t* done, void*) {
    auto* const file = ObjectOf<File>(handle);
    if (file == nullptr) {
        return 0;
    }
    const long long read = ReadFrom(file->number, buffer, size);
    if (done != nullptr) {
        *done = read < 0 ? 0 : static_cast<std::uint32_t>(read);
    }
    if (read < 0) {
        SetLastSystemError(kErrorAccessDenied);
        return 0;
    }
    return 1;
}

int WriteToFile(void* handle, const void* buffer, std::uint32_t size, std::uint32_t* done, void*) {
    auto* const file = ObjectOf<File>(handle);
    if (file == nullptr) {
        return 0;
    }
    const long long written = file->writes ? WriteTo(file->number, buffer, size) : -1;
    if (done != nullptr) {
        *done = written < 0 ? 0 : static_cast<std::uint32_t>(written);
    }
    if (written != static_cast<long long>(size)) {
        SetLastSystemError(kErrorAccessDenied);
        return 0;
    }
    return 1;
}

std::uint32_t MoveInFile(void* handle, std::int32_t low, std::int32_t* high, std::uint32_t from) {
    constexpr std::uint32_t kFailed = 0xffffffff;
    auto* const file = ObjectOf<File>(handle);
    if (file == nullptr) {
        return kFailed;
    }
    const long long offset =
        high == nullptr
            ? low
            : static_cast<long long>(static_cast<unsigned long long>(*high) << 32 | static_cast<std::uint32_t>(low));
    const long long place = Seek(file->number, offset,
                                 from == kSeekFromStart  ? SEEK_SET
                                 : from == kSeekFromHere ? SEEK_CUR
                                                         : SEEK_END);
    if (place < 0) {
        SetLastSystemError(kErrorNegativePlace);
        return kFailed;
    }
    if (high != nullptr) {
        *high = static_cast<std::int32_t>(place >> 32);
    }
    SetLastSystemError(kErrorNone);
    return static_cast<std::uint32_t>(place);
}

std::uint32_t SizeOfFile(void* handle, std::uint32_t* high) {
    auto* const file = ObjectOf<File>(handle);
    if (file == nullptr) {
        return 0xffffffff;
    }
    const long long place = Seek(file->number, 0, SEEK_CUR);
    const long long size = Seek(file->number, 0, SEEK_END);
    Seek(file->number, place, SEEK_SET);
    if (high != nullptr) {
        *high = static_cast<std::uint32_t>(size >> 32);
    }
    return static_cast<std::uint32_t>(size);
}

// A mapped file is a copy of it in memory: what the game writes there
// (kViewPrivateCopy) stays private in Windows too.
void* MapFileIntoMemory(void* handle, void*, std::uint32_t, std::uint32_t, std::uint32_t sizeLow, const char*) {
    auto* const mapping = new Mapping;
    mapping->bytes = sizeLow;
    if (handle != NoFile()) {
        auto* const file = ObjectOf<File>(handle);
        if (file == nullptr) {
            delete mapping;
            return nullptr;
        }
        mapping->path = file->path;
        const std::uint32_t size = SizeOfFile(handle, nullptr);
        if (sizeLow == 0) {
            mapping->bytes = size;
        }
    }
    if (mapping->bytes == 0) {
        delete mapping;
        SetLastSystemError(kErrorEmptyFile);
        return nullptr;
    }
    SetLastSystemError(kErrorNone);
    return static_cast<Object*>(mapping);
}

void* ViewMappedFile(void* handle, std::uint32_t access, std::uint32_t, std::uint32_t offset, std::uintptr_t bytes) {
    constexpr std::uint32_t kWrite = 2;
    auto* const mapping = ObjectOf<Mapping>(handle);
    if (mapping == nullptr) {
        return nullptr;
    }
    if (offset >= mapping->bytes || ((access & kWrite) != 0 && !mapping->path.empty())) {
        SetLastSystemError(kErrorAccessDenied);  // (nothing in the game writes a file this way)
        return nullptr;
    }
    const std::size_t size = bytes != 0 ? bytes : mapping->bytes - offset;
    auto view = std::make_unique<std::uint64_t[]>(size / sizeof(std::uint64_t) + 1);
    if (!mapping->path.empty()) {
        const int number = OpenNumber(mapping->path, false, false);
        if (number < 0) {
            SetLastSystemError(kErrorAccessDenied);
            return nullptr;
        }
        Seek(number, offset, SEEK_SET);
        const long long read = ReadFrom(number, view.get(), size);
        CloseNumber(number);
        if (read < static_cast<long long>((std::min)(size, mapping->bytes - offset))) {
            SetLastSystemError(kErrorAccessDenied);
            return nullptr;
        }
    }
    void* const address = view.get();
    std::lock_guard lock(g_viewLock);
    g_views[address] = std::move(view);
    return address;
}

int CloseFileView(const void* view) {
    std::lock_guard lock(g_viewLock);
    if (g_views.erase(view) == 0) {
        SetLastSystemError(kErrorInvalidAddress);
        return 0;
    }
    return 1;
}

void* FindFirst(const char* pattern, void* data) {
    const std::string text(pattern);
    const std::size_t slash = text.find_last_of("\\/:");
    const std::string folder = slash == std::string::npos ? std::string() : text.substr(0, slash + 1);
    std::string name = slash == std::string::npos ? text : text.substr(slash + 1);
    if (name == "*.*") {
        name = "*";
    }
    const fs::path path = folder.empty() ? fs::path(".") : FileOf(folder.c_str());
    std::vector<std::pair<std::string, fs::path>> names;
    if (name == "*") {
        names = {{".", path}, {"..", path / ".."}};
    }
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(path, error)) {
        names.emplace_back(NameOf(entry.path().filename()), entry.path());
    }
    if (error) {
        SetLastSystemError(kErrorPathNotFound);
        return NoFile();
    }
    // Windows' file system gives them in the order of their capital letters.
    std::sort(names.begin(), names.end(),
              [&](const auto& a, const auto& b) { return Capitals(a.first) < Capitals(b.first); });
    auto search = std::make_unique<Search>();
    for (const auto& [entry, where] : names) {
        if (!Matches(name.c_str(), entry.c_str()) || entry.size() >= kLongestPath) {
            continue;
        }
        FoundFile found{};
        found.attributes = AttributesOf(where);
        found.created = found.last_read = found.last_written = WrittenAt(where);
        const std::uintmax_t size = fs::is_regular_file(where, error) ? fs::file_size(where, error) : 0;
        found.size_high = static_cast<std::uint32_t>(static_cast<std::uint64_t>(size) >> 32);
        found.size_low = static_cast<std::uint32_t>(size);
        std::memcpy(found.name, entry.c_str(), entry.size() + 1);
        search->found.push_back(found);
    }
    if (search->found.empty()) {
        SetLastSystemError(kErrorFileNotFound);
        return NoFile();
    }
    *static_cast<FoundFile*>(data) = search->found[0];
    search->next = 1;
    return static_cast<Object*>(search.release());
}

// (Of system/c_library.h, like FileAttributes below.)
bool FindNextFileLike(void* find, FoundFile* data) {
    auto* const search = ObjectOf<Search>(find);
    if (search == nullptr) {
        return false;
    }
    if (search->next >= search->found.size()) {
        SetLastSystemError(kErrorNoMoreFiles);
        return false;
    }
    *data = search->found[search->next++];
    return true;
}

int FindEnd(void* find) { return CloseObject(find); }

std::uint32_t FileAttributes(const char* path) {
    const std::uint32_t attributes = AttributesOf(FileOf(path));
    if (attributes == kNoAttributes) {
        SetLastSystemError(WhatIsMissing(FileOf(path)));
    }
    return attributes;
}

int SetFileFlags(const char* path, std::uint32_t attributes) {
    std::error_code error;
    const fs::path file = FileOf(path);
    if (!fs::exists(file, error)) {
        SetLastSystemError(WhatIsMissing(file));
        return 0;
    }
    if ((attributes & kFileReadOnly) != 0) {
        fs::permissions(file, fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write,
                        fs::perm_options::remove, error);
    } else {
        fs::permissions(file, fs::perms::owner_write, fs::perm_options::add, error);
    }
    return error ? Fail(error, file) : 1;
}

int RemoveFile(const char* path) {
    std::error_code error;
    const fs::path file = FileOf(path);
    const std::uint32_t attributes = AttributesOf(file);
    if (attributes != kNoAttributes && (attributes & (kFileReadOnly | kFolder)) != 0) {
        SetLastSystemError(kErrorAccessDenied);
        return 0;
    }
    if (!fs::remove(file, error)) {
        return Fail(error ? error : std::make_error_code(std::errc::no_such_file_or_directory), file);
    }
    return 1;
}

int MoveFileTo(const char* from, const char* to) {
    std::error_code error;
    const fs::path source = FileOf(from);
    fs::path target = FileOf(to);
    if (!fs::exists(source, error)) {
        SetLastSystemError(WhatIsMissing(source));
        return 0;
    }
    if (fs::exists(target, error)) {
        if (!fs::equivalent(source, target, error)) {
            SetLastSystemError(kErrorAlreadyExists);
            return 0;
        }
        // Itself: it gets other capitals (FileOf gave the name it has).
        const std::string text(to);
        target.replace_filename(PathOfUtf8(Utf8Of(text.substr(text.find_last_of("\\/") + 1).c_str())));
    }
    fs::rename(source, target, error);
    return error ? Fail(error, target) : 1;
}

int CopyFileTo(const char* from, const char* to, int failIfExists) {
    std::error_code error;
    const fs::path source = FileOf(from);
    const fs::path target = FileOf(to);
    if (!fs::exists(source, error)) {
        SetLastSystemError(WhatIsMissing(source));
        return 0;
    }
    if (const std::uint32_t there = AttributesOf(target); there != kNoAttributes) {
        if (failIfExists != 0 || (there & kFileReadOnly) != 0) {
            SetLastSystemError(failIfExists != 0 ? kErrorFileExists : kErrorAccessDenied);
            return 0;
        }
    }
    if (fs::equivalent(source, target, error)) {
        SetLastSystemError(kErrorInUse);
        return 0;
    }
    error.clear();  // (no target yet)
    fs::copy_file(source, target, fs::copy_options::overwrite_existing, error);
    return error ? Fail(error, target) : 1;
}

int CreateFolder(const char* path, void*) {
    std::error_code error;
    const fs::path folder = FileOf(path);
    if (!fs::create_directory(folder, error)) {
        return Fail(error ? error : std::make_error_code(std::errc::file_exists), folder);
    }
    return 1;
}

std::uint32_t WorkingFolder(std::uint32_t size, char* buffer) {
    std::error_code error;
    return CopyOut(GamePath(fs::current_path(error)), buffer, size);
}

int SetWorkingFolder(const char* path) {
    std::error_code error;
    const fs::path folder = FileOf(path);
    fs::current_path(folder, error);
    return error ? Fail(error, folder) : 1;
}

std::uint32_t KindOfDrive(const char* root) {
    std::error_code error;
    constexpr std::uint32_t kNoSuchDrive = 1;
    constexpr std::uint32_t kFixed = 3;
    return fs::exists(FileOf(root), error) ? kFixed : kNoSuchDrive;
}

std::uint32_t TemporaryFolder(std::uint32_t size, char* buffer) {
    std::error_code error;
    std::string folder = GamePath(fs::temp_directory_path(error));
    if (folder.empty() || folder.back() != '\\') {
        folder += '\\';
    }
    return CopyOut(folder, buffer, size);
}

std::uint32_t TemporaryFileName(const char* folder, const char* prefix, std::uint32_t unique, char* buffer) {
    const std::string start = std::string(folder) + "\\" + std::string(prefix).substr(0, 3);
    for (std::uint32_t k = unique != 0 ? unique : MillisecondsSinceStart();; ++k) {
        const std::uint32_t number = k & 0xffff;
        char digits[8];
        std::snprintf(digits, sizeof(digits), "%X", number);
        const std::string name = start + digits + ".tmp";
        if (unique == 0) {
            if (number == 0) {
                continue;
            }
            void* const file = OpenFileHandle(name.c_str(), kFileWriteAccess, 0, nullptr, kFileCreateNew, 0, nullptr);
            if (file == NoFile()) {
                if (LastSystemError() == kErrorFileExists) {
                    continue;
                }
                return 0;
            }
            CloseObject(file);
        }
        std::strcpy(buffer, name.c_str());
        return number;
    }
}

}  // namespace s3re

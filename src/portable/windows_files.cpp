// The file functions of <windows.h> with the C++ library (docs/portable_plan.md).

#include "objects.h"

#include "log.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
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

namespace s3re::portable {

namespace {
void CloseFile(int number);
}

File::~File() {
    CloseFile(number);
}

namespace {

std::string NameOf(const fs::path& path) {
    const auto text = path.u8string();
    return FromUtf8(std::string(text.begin(), text.end()));
}

fs::path PathOfUtf8(const std::string& text) {
    return fs::path(std::u8string(text.begin(), text.end()));
}

struct Mapping : Object {
    fs::path path;  // empty: memory only
    std::size_t bytes = 0;
};

std::mutex g_viewLock;
std::map<const void*, std::unique_ptr<std::uint64_t[]>> g_views;

struct Search : Object {
    std::vector<WIN32_FIND_DATAA> found;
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
    const auto lower = [](char c) { return std::tolower(static_cast<unsigned char>(c)); };
    return (*pattern == '?' || lower(*pattern) == lower(*name)) && Matches(pattern + 1, name + 1);
}

BOOL Fail(const std::error_code& error) {
    if (error == std::errc::no_such_file_or_directory) {
        SetLastError(ERROR_FILE_NOT_FOUND);
    } else if (error == std::errc::file_exists) {
        SetLastError(ERROR_ALREADY_EXISTS);
    } else {
        SetLastError(ERROR_ACCESS_DENIED);
    }
    return FALSE;
}

DWORD AttributesOf(const fs::path& path) {
    std::error_code error;
    const fs::file_status status = fs::status(path, error);
    if (!fs::exists(status)) {
        return INVALID_FILE_ATTRIBUTES;
    }
    const DWORD readOnly = (status.permissions() & fs::perms::owner_write) == fs::perms::none ? FILE_ATTRIBUTE_READONLY : 0;
    constexpr DWORD kDirectory = 0x10;  // FILE_ATTRIBUTE_DIRECTORY
    if (fs::is_directory(status)) {
        return kDirectory;
    }
    return readOnly != 0 ? readOnly : FILE_ATTRIBUTE_NORMAL;
}

FILETIME WrittenAt(const fs::path& path) {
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
int OpenFile(const fs::path& path, bool writes, bool makeEmpty) {
#ifdef _WIN32
    int number = -1;
    _wsopen_s(&number, path.c_str(), _O_BINARY | _O_NOINHERIT | (writes ? _O_RDWR : _O_RDONLY) | (makeEmpty ? _O_CREAT | _O_TRUNC : 0),
              _SH_DENYNO, _S_IREAD | _S_IWRITE);
    return number;
#else
    return open(path.c_str(), O_CLOEXEC | (writes ? O_RDWR : O_RDONLY) | (makeEmpty ? O_CREAT | O_TRUNC : 0), 0666);
#endif
}

void CloseFile(int number) {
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

}  // namespace s3re::portable

using namespace s3re::portable;

HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD, SECURITY_ATTRIBUTES*, DWORD disposition, DWORD, HANDLE) {
    if (Tracing()) {
        S3RE_LOG("CreateFileA(%s, %x, %u)", name, access, disposition);
    }
    const fs::path path = FileOf(name);
    std::error_code error;
    const bool exists = fs::exists(path, error);
    if (exists && fs::is_directory(path, error)) {
        SetLastError(ERROR_ACCESS_DENIED);
        return INVALID_HANDLE_VALUE;
    }
    if (exists && disposition == CREATE_NEW) {
        SetLastError(ERROR_FILE_EXISTS);
        return INVALID_HANDLE_VALUE;
    }
    if (!exists && (disposition == OPEN_EXISTING || disposition == TRUNCATE_EXISTING)) {
        SetLastError(path.has_parent_path() && !fs::exists(path.parent_path(), error) ? ERROR_PATH_NOT_FOUND
                                                                                     : ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    const bool make = !exists || disposition == CREATE_ALWAYS || disposition == TRUNCATE_EXISTING;
    const int number = OpenFile(path, make || (access & GENERIC_WRITE) != 0, make);
    if (number < 0) {
        SetLastError(ERROR_ACCESS_DENIED);
        return INVALID_HANDLE_VALUE;
    }
    auto* const file = new File;
    file->number = number;
    file->path = path;
    SetLastError(exists && (disposition == CREATE_ALWAYS || disposition == OPEN_ALWAYS) ? ERROR_ALREADY_EXISTS
                                                                                       : ERROR_SUCCESS);
    return static_cast<Object*>(file);
}

BOOL ReadFile(HANDLE handle, void* buffer, DWORD size, DWORD* done, void*) {
    auto* const file = ObjectOf<File>(handle);
    if (file == nullptr) {
        return FALSE;
    }
    const long long read = ReadFrom(file->number, buffer, size);
    if (done != nullptr) {
        *done = read < 0 ? 0 : static_cast<DWORD>(read);
    }
    if (read < 0) {
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    return TRUE;
}

BOOL WriteFile(HANDLE handle, LPCVOID buffer, DWORD size, DWORD* done, void*) {
    auto* const file = ObjectOf<File>(handle);
    if (file == nullptr) {
        return FALSE;
    }
    const long long written = WriteTo(file->number, buffer, size);
    if (done != nullptr) {
        *done = written < 0 ? 0 : static_cast<DWORD>(written);
    }
    if (written != static_cast<long long>(size)) {
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    return TRUE;
}

DWORD SetFilePointer(HANDLE handle, LONG low, LONG* high, DWORD from) {
    constexpr DWORD kFailed = 0xffffffff;
    auto* const file = ObjectOf<File>(handle);
    if (file == nullptr) {
        return kFailed;
    }
    const long long offset =
        high == nullptr ? low : static_cast<long long>(static_cast<unsigned long long>(*high) << 32 | static_cast<DWORD>(low));
    const long long place = Seek(file->number, offset, from == FILE_BEGIN ? SEEK_SET : from == FILE_CURRENT ? SEEK_CUR : SEEK_END);
    if (place < 0) {
        SetLastError(131);  // ERROR_NEGATIVE_SEEK
        return kFailed;
    }
    if (high != nullptr) {
        *high = static_cast<LONG>(place >> 32);
    }
    SetLastError(ERROR_SUCCESS);
    return static_cast<DWORD>(place);
}

DWORD GetFileSize(HANDLE handle, DWORD* high) {
    auto* const file = ObjectOf<File>(handle);
    if (file == nullptr) {
        return 0xffffffff;
    }
    const long long place = Seek(file->number, 0, SEEK_CUR);
    const long long size = Seek(file->number, 0, SEEK_END);
    Seek(file->number, place, SEEK_SET);
    if (high != nullptr) {
        *high = static_cast<DWORD>(size >> 32);
    }
    return static_cast<DWORD>(size);
}

BOOL GetFileTime(HANDLE handle, FILETIME* creation, FILETIME* access, FILETIME* write) {
    auto* const file = ObjectOf<File>(handle);
    if (file == nullptr) {
        return FALSE;
    }
    const FILETIME written = WrittenAt(file->path);  // (the only one every system keeps)
    for (FILETIME* const time : {creation, access, write}) {
        if (time != nullptr) {
            *time = written;
        }
    }
    return TRUE;
}

// A mapped file is a copy of it in memory: what the game writes there
// (FILE_MAP_COPY) stays private in Windows too.
HANDLE CreateFileMappingA(HANDLE handle, SECURITY_ATTRIBUTES*, DWORD, DWORD, DWORD sizeLow, LPCSTR) {
    auto* const mapping = new Mapping;
    mapping->bytes = sizeLow;
    if (handle != INVALID_HANDLE_VALUE) {
        auto* const file = ObjectOf<File>(handle);
        if (file == nullptr) {
            delete mapping;
            return nullptr;
        }
        mapping->path = file->path;
        const DWORD size = GetFileSize(handle, nullptr);
        if (sizeLow == 0) {
            mapping->bytes = size;
        }
    }
    if (mapping->bytes == 0) {
        delete mapping;
        SetLastError(1006);  // ERROR_FILE_INVALID: an empty file
        return nullptr;
    }
    SetLastError(ERROR_SUCCESS);
    return static_cast<Object*>(mapping);
}

void* MapViewOfFile(HANDLE handle, DWORD access, DWORD, DWORD offset, SIZE_T bytes) {
    constexpr DWORD kWrite = 2;  // FILE_MAP_WRITE
    auto* const mapping = ObjectOf<Mapping>(handle);
    if (mapping == nullptr) {
        return nullptr;
    }
    if (offset >= mapping->bytes || ((access & kWrite) != 0 && !mapping->path.empty())) {
        SetLastError(ERROR_ACCESS_DENIED);  // (nothing in the game writes a file this way)
        return nullptr;
    }
    const std::size_t size = bytes != 0 ? bytes : mapping->bytes - offset;
    auto view = std::make_unique<std::uint64_t[]>(size / sizeof(std::uint64_t) + 1);
    if (!mapping->path.empty()) {
        const int number = OpenFile(mapping->path, false, false);
        if (number < 0) {
            SetLastError(ERROR_ACCESS_DENIED);
            return nullptr;
        }
        Seek(number, offset, SEEK_SET);
        const long long read = ReadFrom(number, view.get(), size);
        CloseFile(number);
        if (read < static_cast<long long>((std::min)(size, mapping->bytes - offset))) {
            SetLastError(ERROR_ACCESS_DENIED);
            return nullptr;
        }
    }
    void* const address = view.get();
    std::lock_guard lock(g_viewLock);
    g_views[address] = std::move(view);
    return address;
}

BOOL UnmapViewOfFile(LPCVOID view) {
    std::lock_guard lock(g_viewLock);
    if (g_views.erase(view) == 0) {
        SetLastError(487);  // ERROR_INVALID_ADDRESS
        return FALSE;
    }
    return TRUE;
}

HANDLE FindFirstFileA(LPCSTR pattern, WIN32_FIND_DATAA* data) {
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
        SetLastError(ERROR_PATH_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    // Windows' file system gives them in the order of their capital letters.
    const auto capitals = [](std::string s) {
        for (char& c : s) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        return s;
    };
    std::sort(names.begin(), names.end(), [&](const auto& a, const auto& b) { return capitals(a.first) < capitals(b.first); });
    auto search = std::make_unique<Search>();
    for (const auto& [entry, where] : names) {
        if (!Matches(name.c_str(), entry.c_str()) || entry.size() >= MAX_PATH) {
            continue;
        }
        WIN32_FIND_DATAA found{};
        found.dwFileAttributes = AttributesOf(where);
        found.ftCreationTime = found.ftLastAccessTime = found.ftLastWriteTime = WrittenAt(where);
        const std::uintmax_t size = fs::is_regular_file(where, error) ? fs::file_size(where, error) : 0;
        found.nFileSizeHigh = static_cast<DWORD>(static_cast<std::uint64_t>(size) >> 32);
        found.nFileSizeLow = static_cast<DWORD>(size);
        std::memcpy(found.cFileName, entry.c_str(), entry.size() + 1);
        search->found.push_back(found);
    }
    if (search->found.empty()) {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    *data = search->found[0];
    search->next = 1;
    return static_cast<Object*>(search.release());
}

BOOL FindNextFileA(HANDLE find, WIN32_FIND_DATAA* data) {
    auto* const search = ObjectOf<Search>(find);
    if (search == nullptr) {
        return FALSE;
    }
    if (search->next >= search->found.size()) {
        SetLastError(ERROR_NO_MORE_FILES);
        return FALSE;
    }
    *data = search->found[search->next++];
    return TRUE;
}

BOOL FindClose(HANDLE find) {
    return CloseHandle(find);
}

DWORD GetFileAttributesA(LPCSTR path) {
    const DWORD attributes = AttributesOf(FileOf(path));
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        SetLastError(ERROR_FILE_NOT_FOUND);
    }
    return attributes;
}

BOOL SetFileAttributesA(LPCSTR path, DWORD attributes) {
    std::error_code error;
    fs::permissions(FileOf(path), fs::perms::owner_write,
                    (attributes & FILE_ATTRIBUTE_READONLY) != 0 ? fs::perm_options::remove : fs::perm_options::add, error);
    return error ? Fail(error) : TRUE;
}

BOOL DeleteFileA(LPCSTR path) {
    std::error_code error;
    const fs::path file = FileOf(path);
    if (fs::is_directory(file, error)) {
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    if (!fs::remove(file, error)) {
        return Fail(error ? error : std::make_error_code(std::errc::no_such_file_or_directory));
    }
    return TRUE;
}

BOOL MoveFileA(LPCSTR from, LPCSTR to) {
    std::error_code error;
    const fs::path source = FileOf(from);
    const fs::path target = FileOf(to);
    // (a file may be renamed to other capitals)
    if (fs::exists(target, error) && !fs::equivalent(source, target, error)) {
        SetLastError(ERROR_ALREADY_EXISTS);
        return FALSE;
    }
    fs::rename(source, target, error);
    return error ? Fail(error) : TRUE;
}

BOOL CopyFileA(LPCSTR from, LPCSTR to, BOOL failIfExists) {
    std::error_code error;
    fs::copy_file(FileOf(from), FileOf(to),
                  failIfExists != FALSE ? fs::copy_options::none : fs::copy_options::overwrite_existing, error);
    return error ? Fail(error) : TRUE;
}

BOOL CreateDirectoryA(LPCSTR path, SECURITY_ATTRIBUTES*) {
    std::error_code error;
    if (!fs::create_directory(FileOf(path), error)) {
        return Fail(error ? error : std::make_error_code(std::errc::file_exists));
    }
    return TRUE;
}

DWORD GetCurrentDirectoryA(DWORD size, LPSTR buffer) {
    std::error_code error;
    return CopyOut(GamePath(fs::current_path(error)), buffer, size);
}

BOOL SetCurrentDirectoryA(LPCSTR path) {
    std::error_code error;
    fs::current_path(FileOf(path), error);
    return error ? Fail(error) : TRUE;
}

UINT GetDriveTypeA(LPCSTR root) {
    std::error_code error;
    constexpr UINT kNoRoot = 1;  // DRIVE_NO_ROOT_DIR
    constexpr UINT kFixed = 3;   // DRIVE_FIXED
    return fs::exists(FileOf(root), error) ? kFixed : kNoRoot;
}

DWORD GetTempPathA(DWORD size, LPSTR buffer) {
    std::error_code error;
    std::string folder = GamePath(fs::temp_directory_path(error));
    if (folder.empty() || folder.back() != '\\') {
        folder += '\\';
    }
    return CopyOut(folder, buffer, size);
}

UINT GetTempFileNameA(LPCSTR folder, LPCSTR prefix, UINT unique, LPSTR buffer) {
    const std::string start = std::string(folder) + "\\" + std::string(prefix).substr(0, 3);
    for (UINT k = unique != 0 ? unique : GetTickCount();; ++k) {
        const UINT number = k & 0xffff;
        char digits[8];
        std::snprintf(digits, sizeof(digits), "%x", number);
        const std::string name = start + digits + ".tmp";
        if (unique == 0) {
            if (number == 0) {
                continue;
            }
            const HANDLE file = CreateFileA(name.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
            if (file == INVALID_HANDLE_VALUE) {
                if (GetLastError() == ERROR_FILE_EXISTS) {
                    continue;
                }
                return 0;
            }
            CloseHandle(file);
        }
        std::strcpy(buffer, name.c_str());
        return number;
    }
}

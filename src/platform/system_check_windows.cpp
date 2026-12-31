// Windows' side of portable_system_check.exe: the settings functions of system/registry.h with
// the registry itself, and those on files. (Those on texts are s3re/system/languages.cpp's.) Compiled with the
// namespace s3re under another name, next to our own functions.

#include "system/c_library.h"
#include "system/files.h"
#include "system/program.h"
#include "system/registry.h"
#include "system/threads.h"

#include <windows.h>

// A registry of its own in a file; the user's is not touched.
void* OpenWindowsSettings(const char* file) {
    HKEY root = nullptr;
    return RegLoadAppKeyA(file, &root, KEY_ALL_ACCESS, 0, 0) == ERROR_SUCCESS ? root : nullptr;
}

namespace s3re {

namespace {
HKEY Key(RegistryKeyHandle key) { return reinterpret_cast<HKEY>(key); }
HKEY* Key(RegistryKeyHandle* key) { return reinterpret_cast<HKEY*>(key); }
DWORD* Number(std::uint32_t* number) { return reinterpret_cast<DWORD*>(number); }
}  // namespace

std::int32_t OpenSettingsKey(RegistryKeyHandle key, const char* subKey, std::uint32_t options, std::uint32_t sam,
                             RegistryKeyHandle* result) {
    return RegOpenKeyExA(Key(key), subKey, options, sam, Key(result));
}
std::int32_t MakeSettingsKey(RegistryKeyHandle key, const char* subKey, std::uint32_t, const char*,
                             std::uint32_t options, std::uint32_t sam, const void*, RegistryKeyHandle* result,
                             std::uint32_t* disposition) {
    return RegCreateKeyExA(Key(key), subKey, 0, nullptr, options, sam, nullptr, Key(result), Number(disposition));
}
std::int32_t CloseSettingsKey(RegistryKeyHandle key) { return RegCloseKey(Key(key)); }
std::int32_t RemoveSettingsKey(RegistryKeyHandle key, const char* subKey) { return RegDeleteKeyA(Key(key), subKey); }
std::int32_t NameOfSubkey(RegistryKeyHandle key, std::uint32_t index, char* name, std::uint32_t* nameLength,
                          std::uint32_t*, char*, std::uint32_t*, void*) {
    return RegEnumKeyExA(Key(key), index, name, Number(nameLength), nullptr, nullptr, nullptr, nullptr);
}
std::int32_t DescribeSettingsKey(RegistryKeyHandle key, char*, std::uint32_t*, std::uint32_t*, std::uint32_t* subKeys,
                                 std::uint32_t* maxSubKeyLength, std::uint32_t*, std::uint32_t* values,
                                 std::uint32_t* maxValueNameLength, std::uint32_t* maxValueLength, std::uint32_t*,
                                 void*) {
    return RegQueryInfoKeyA(Key(key), nullptr, nullptr, nullptr, Number(subKeys), Number(maxSubKeyLength), nullptr,
                            Number(values), Number(maxValueNameLength), Number(maxValueLength), nullptr, nullptr);
}
std::int32_t ReadSetting(RegistryKeyHandle key, const char* name, std::uint32_t*, std::uint32_t* type, void* data,
                         std::uint32_t* dataSize) {
    return RegQueryValueExA(Key(key), name, nullptr, Number(type), static_cast<BYTE*>(data), Number(dataSize));
}
std::int32_t WriteSetting(RegistryKeyHandle key, const char* name, std::uint32_t, std::uint32_t type, const void* data,
                          std::uint32_t size) {
    return RegSetValueExA(Key(key), name, 0, type, static_cast<const BYTE*>(data), size);
}

void* OpenFileHandle(const char* name, std::uint32_t access, std::uint32_t share, void*, std::uint32_t disposition,
                     std::uint32_t flags, void*) {
    return CreateFileA(name, access, share, nullptr, disposition, flags, nullptr);
}
int ReadFromFile(void* file, void* buffer, std::uint32_t size, std::uint32_t* done, void*) {
    return ReadFile(file, buffer, size, Number(done), nullptr);
}
int WriteToFile(void* file, const void* buffer, std::uint32_t size, std::uint32_t* done, void*) {
    return WriteFile(file, buffer, size, Number(done), nullptr);
}
std::uint32_t SizeOfFile(void* file, std::uint32_t* high) { return GetFileSize(file, Number(high)); }
std::uint32_t MoveInFile(void* file, std::int32_t low, std::int32_t*, std::uint32_t from) {
    return SetFilePointer(file, low, nullptr, from);
}
int CopyFileTo(const char* from, const char* to, int failIfExists) { return CopyFileA(from, to, failIfExists); }
int MoveFileTo(const char* from, const char* to) { return MoveFileA(from, to); }
int RemoveFile(const char* path) { return DeleteFileA(path); }
int SetFileFlags(const char* name, std::uint32_t flags) { return SetFileAttributesA(name, flags); }
int CreateFolder(const char* path, void*) { return CreateDirectoryA(path, nullptr); }
void* FindFirst(const char* pattern, void* data) {
    return FindFirstFileA(pattern, static_cast<WIN32_FIND_DATAA*>(data));
}
bool FindNextFileLike(void* search, FoundFile* data) {
    return FindNextFileA(search, reinterpret_cast<WIN32_FIND_DATAA*>(data)) != 0;
}
int FindEnd(void* search) { return FindClose(search); }
std::uint32_t FileAttributes(const char* path) { return GetFileAttributesA(path); }
int CloseObject(void* handle) { return CloseHandle(handle); }
std::uint32_t LastSystemError() { return GetLastError(); }

}  // namespace s3re

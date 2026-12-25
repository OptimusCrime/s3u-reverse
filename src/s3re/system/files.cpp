// Files, folders and mapped files.
// Each function is the system's own, reached through the original's table of them (game/globals.h).

#include "system/files.h"

#include "game/globals.h"

namespace s3re {

void* OpenFileHandle(const char* name, std::uint32_t access, std::uint32_t share, void* security,
                     std::uint32_t disposition, std::uint32_t flags, void* templateFile) {
    return game::g_importCreateFileA.get()(name, access, share, security, disposition, flags, templateFile);
}
int ReadFromFile(void* file, void* buffer, std::uint32_t size, std::uint32_t* done, void* overlapped) {
    return game::g_importReadFile.get()(file, buffer, size, done, overlapped);
}
int WriteToFile(void* file, const void* buffer, std::uint32_t size, std::uint32_t* done, void* overlapped) {
    return game::g_importWriteFile.get()(file, buffer, size, done, overlapped);
}
std::uint32_t SizeOfFile(void* file, std::uint32_t* high) { return game::g_importGetFileSize.get()(file, high); }
std::uint32_t MoveInFile(void* file, std::int32_t low, std::int32_t* high, std::uint32_t method) {
    return game::g_importSetFilePointer.get()(file, low, high, method);
}
void* MapFileIntoMemory(void* file, void* security, std::uint32_t protect, std::uint32_t sizeHigh,
                        std::uint32_t sizeLow, const char* name) {
    return game::g_importCreateFileMappingA.get()(file, security, protect, sizeHigh, sizeLow, name);
}
void* ViewMappedFile(void* mapping, std::uint32_t access, std::uint32_t offsetHigh, std::uint32_t offsetLow,
                     std::uintptr_t size) {
    return game::g_importMapViewOfFile.get()(mapping, access, offsetHigh, offsetLow, size);
}
int CloseFileView(const void* view) { return game::g_importUnmapViewOfFile.get()(view); }
int CopyFileTo(const char* existing, const char* target, int failIfExists) {
    return game::g_importCopyFileA.get()(existing, target, failIfExists);
}
int MoveFileTo(const char* existing, const char* target) { return game::g_importMoveFileA.get()(existing, target); }
int RemoveFile(const char* path) { return game::g_importDeleteFileA.get()(path); }
int SetFileFlags(const char* name, std::uint32_t attributes) {
    return game::g_importSetFileAttributesA.get()(name, attributes);
}
int CreateFolder(const char* path, void* security) { return game::g_importCreateDirectoryA.get()(path, security); }
void* FindFirst(const char* name, void* data) { return game::g_importFindFirstFileA.get()(name, data); }
int FindEnd(void* find) { return game::g_importFindClose.get()(find); }
std::uint32_t WorkingFolder(std::uint32_t size, char* buffer) {
    return game::g_importGetCurrentDirectoryA.get()(size, buffer);
}
int SetWorkingFolder(const char* path) { return game::g_importSetCurrentDirectoryA.get()(path); }
std::uint32_t TemporaryFolder(std::uint32_t size, char* buffer) {
    return game::g_importGetTempPathA.get()(size, buffer);
}
std::uint32_t TemporaryFileName(const char* folder, const char* prefix, std::uint32_t unique, char* name) {
    return game::g_importGetTempFileNameA.get()(folder, prefix, unique, name);
}
std::uint32_t KindOfDrive(const char* root) { return game::g_importGetDriveTypeA.get()(root); }

}  // namespace s3re

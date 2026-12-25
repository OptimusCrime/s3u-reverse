// The program, its libraries, errors and what it tells a debugger.
// Each function is the system's own, reached through the original's table of them (game/globals.h).

#include "system/program.h"

#include "game/globals.h"

namespace s3re {

std::uint32_t LastSystemError() { return game::g_importGetLastError.get()(); }
void SetLastSystemError(std::uint32_t error) { game::g_importSetLastError.get()(error); }
std::uint32_t ErrorText(std::uint32_t flags, const void* source, std::uint32_t id, std::uint32_t language,
                        char* buffer, std::uint32_t size, void* arguments) {
    return game::g_importFormatMessageA.get()(flags, source, id, language, buffer, size, arguments);
}
std::uint32_t SetErrorWindows(std::uint32_t mode) { return game::g_importSetErrorMode.get()(mode); }
void TellDebugger(const char* text) { game::g_importOutputDebugStringA.get()(text); }
void* OpenLibrary(const char* name) { return game::g_importLoadLibraryA.get()(name); }
int CloseLibrary(void* module) { return game::g_importFreeLibrary.get()(module); }
void* FunctionInLibrary(void* module, const char* name) { return game::g_importGetProcAddress.get()(module, name); }
void* LoadedLibrary(const char* name) { return game::g_importGetModuleHandleA.get()(name); }
std::uint32_t FileOfLibrary(const void* module, char* buffer, std::uint32_t size) {
    return game::g_importGetModuleFileNameA.get()(module, buffer, size);
}
int DescribeSystem(void* info) { return game::g_importGetVersionExA.get()(info); }
void DescribeComputer(void* info) { game::g_importGetSystemInfo.get()(info); }
int NameOfUser(char* buffer, std::uint32_t* size) { return game::g_importGetUserNameA.get()(buffer, size); }
int OpenForUser(void* info) { return game::g_importShellExecuteExA.get()(info); }
void* FreeSystemMemory(void* memory) { return game::g_importLocalFree.get()(memory); }
std::int32_t StartComponents(void* reserved) { return game::g_importCoInitialize.get()(reserved); }
void StopComponents() { game::g_importCoUninitialize.get()(); }
std::int32_t NewComponent(const void* clsid, void* outer, std::uint32_t context, const void* iid, void** out) {
    return game::g_importCoCreateInstance.get()(clsid, outer, context, iid, out);
}
std::int32_t NewUniqueNumber(void* guid) { return game::g_importCoCreateGuid.get()(guid); }
std::int32_t TextOfUniqueNumber(const void* uuid, char** text) {
    return game::g_importUuidToStringA.get()(uuid, text);
}
std::int32_t FreeUniqueNumberText(char** text) { return game::g_importRpcStringFreeA.get()(text); }

}  // namespace s3re

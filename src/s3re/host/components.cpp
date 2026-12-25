// Our own parts of DirectX (host/components.h).

#include "host/components.h"

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS

#include "game/globals.h"
#include "host/direct_play.h"
#include "host/display.h"
#include "log.h"
#include "system/environment_variables.h"

#include <cstdint>

namespace s3re::host {

namespace {

bool g_ownDisplay = false;
bool g_ownNetwork = false;

// The 32-bit build uses Windows' unless the option says otherwise.
bool IsWanted(const char* option) {
    char value[4] = {};
    return sizeof(void*) != 4 || (LauncherOption(option, value, sizeof(value)) == 1 && value[0] == '1');
}

#ifndef S3RE_PORTABLE
game::CoCreateInstanceImport g_windowsCoCreateInstance = nullptr;

std::int32_t __stdcall CreateInstance(const void* classId, void* outer, std::uint32_t context, const void* interfaceId,
                                      void** object) {
    return NewOwnObject(classId, object) ? 0 : g_windowsCoCreateInstance(classId, outer, context, interfaceId, object);
}
#endif

}  // namespace

bool NewOwnObject(const void* classId, void** object) {
    return (g_ownDisplay && NewOwnDisplay(classId, object)) || (g_ownNetwork && NewOwnNetwork(classId, object));
}

void InstallOwnObjects() {
    g_ownDisplay = IsWanted("S3RE_OWN_DISPLAY");
    g_ownNetwork = IsWanted("S3RE_OWN_NETWORK");
    if (g_ownDisplay) {
        PrepareOwnDisplay();
        S3RE_LOG("host: our own DirectDraw");
    }
    if (g_ownNetwork) {
        S3RE_LOG("host: our own DirectPlay");
    }
#ifndef S3RE_PORTABLE
    if (g_ownDisplay || g_ownNetwork) {
        g_windowsCoCreateInstance = game::g_importCoCreateInstance.get();
        game::g_importCoCreateInstance = &CreateInstance;
    }
#endif
}

}  // namespace s3re::host

#endif

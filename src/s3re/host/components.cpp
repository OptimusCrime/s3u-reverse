// Our own parts of DirectX (host/components.h).

#include "host/components.h"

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
}

}  // namespace s3re::host

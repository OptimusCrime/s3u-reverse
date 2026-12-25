// The one wait of system/threads.h that also ends with a message to the thread. (By itself, so
// that the check programs can do without the window.)

#include "system/threads.h"

#include "game/globals.h"

namespace s3re {

// Through the import table as long as only windows_window.cpp's MsgWaitForMultipleObjects can do it.
std::uint32_t WaitForSeveralOrInput(std::uint32_t count, const void* handles, std::int32_t waitAll,
                                    std::uint32_t timeout, std::uint32_t wakeMask) {
    return game::g_importMsgWaitForMultipleObjects.get()(count, handles, waitAll, timeout, wakeMask);
}

}  // namespace s3re

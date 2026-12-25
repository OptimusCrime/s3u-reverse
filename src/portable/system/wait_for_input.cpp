// The one wait of system/threads.h that also ends with a message to the thread. (By itself, so
// that the check programs can do without the window.)

#include "system/threads.h"
#include "system/window_events.h"

namespace s3re {

std::uint32_t WaitForSeveralOrInput(std::uint32_t count, const void* handles, std::int32_t waitAll,
                                    std::uint32_t timeout, std::uint32_t wakeMask) {
    return wakeMask == 0 ? WaitForSeveral(count, handles, waitAll, timeout)
                         : portable::WaitWithMessages(count, static_cast<void* const*>(handles), waitAll, timeout);
}

}  // namespace s3re

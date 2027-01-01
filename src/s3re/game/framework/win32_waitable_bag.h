#pragma once

// What win32_waitable_bag.cpp offers the other files.

#include "game/class_types.h"
#include "game/framework/thread_layout.h"

#include <cstdint>

namespace s3re::game {

framework::CWin32Waitable* Win32_CWin32WaitableBag_WaitForDispatchingMessages(framework::CWaitableBag* self,
                                                                              framework::CMessageQueue* queue,
                                                                              std::uint32_t timeout,
                                                                              std::uint32_t wakeMask);
framework::CWin32Waitable* Win32_CWin32WaitableBag_MsgWaitFor(framework::CWaitableBag* self, std::uint32_t timeout,
                                                              std::uint32_t wakeMask);

}  // namespace s3re::game

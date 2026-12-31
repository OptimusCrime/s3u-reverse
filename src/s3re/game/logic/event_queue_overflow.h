#pragma once

// CEventQueueOverflow (RTTI): the exception thrown when the message queue
// between the logic and the network thread is full.

#include "game/framework/exceptions.h"

#include <string>

namespace s3re::game {

struct CEventQueueOverflow : framework::CRunTimeError {
    explicit CEventQueueOverflow(const std::string& message);  // 0x430410
    std::string Describe() override;                           // 0x430560
};
static_assert(sizeof(void*) != 4 || sizeof(CEventQueueOverflow) == 0x18);

}  // namespace s3re::game

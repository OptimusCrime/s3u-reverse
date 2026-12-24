#pragma once

// CEventQueueOverflow (RTTI): the exception thrown when the message queue
// between the logic and the network thread is full.

#include "game/framework/exceptions.h"

namespace s3re::game {

#pragma pack(push, 1)
struct CEventQueueOverflow : framework::CRunTimeError {
    explicit CEventQueueOverflow(const msvc6::String* message);  // 0x430410
    msvc6::String* Describe(msvc6::String* result) override;     // 0x430560
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(CEventQueueOverflow) == 0x18);

}  // namespace s3re::game

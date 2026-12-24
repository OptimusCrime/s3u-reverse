#pragma once

#include "watcom/isv_slist.h"

#include <cstdint>

namespace s3re::game::ui {

#pragma pack(push, 1)
// A link of a CScreen's message queue (WCQueue<MsgConsole> over a
// WCValSList, the screen's watcom::IsvSList `messages`).
struct MessageLink {
    watcom::SLink* next;
    std::uint32_t message[5];
};
static_assert(sizeof(void*) != 4 || sizeof(MessageLink) == 0x18);
#pragma pack(pop)

}  // namespace s3re::game::ui

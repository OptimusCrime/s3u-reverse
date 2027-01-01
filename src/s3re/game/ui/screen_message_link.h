#pragma once

#include "watcom/isv_slist.h"

#include <cstdint>

namespace s3re::game::ui {

// A link of a CScreen's message queue (WCQueue<MsgConsole> over a
// WCValSList, the screen's watcom::IsvSList `messages`).
struct MessageLink {
    watcom::SLink* next;
    std::uint32_t message[5];
};

}  // namespace s3re::game::ui

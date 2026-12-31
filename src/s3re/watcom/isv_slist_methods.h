#pragma once

// The methods of IsvSList that are functions of other files.

#include "game/call.h"
#include "watcom/isv_slist.h"

#include <cstdint>

namespace s3re::game {

void WCIsvListBase_Destroy(s3re::watcom::IsvSList* self);
std::uint32_t WCIsvList_Insert(s3re::watcom::IsvSList* self, s3re::watcom::SLink* node);
s3re::watcom::SLink* WCIsvSListBase_Find(s3re::watcom::IsvSList* self, std::uint32_t index);

}  // namespace s3re::game

namespace s3re::watcom {

__forceinline void IsvSList::Destroy() {
    return s3re::game::WCIsvListBase_Destroy(this);
}
__forceinline std::uint32_t IsvSList::Insert(s3re::watcom::SLink* node) {
    return s3re::game::WCIsvList_Insert(this, node);
}
__forceinline s3re::watcom::SLink* IsvSList::Find(std::uint32_t index) {
    return s3re::game::WCIsvSListBase_Find(this, index);
}

}  // namespace s3re::watcom

#pragma once

// The key and value pairs of the game's Watcom dictionaries
// (WCSkipListDictKeyVal<K, V>); a pair's size is the distance from a node's
// start to its links.

#include "game/framework/directx_sound_layout.h"
#include "game/framework/framework_layout.h"
#include "game/net/net_session_layout.h"
#include "watcom/skip_list_nodes.h"
#include "watcom/value_skip_list.h"
#include "watcom/value_vector.h"
#include "watcom/vector_base.h"

#include <cstdint>

namespace s3re::watcom {

using DwordKeyVal = KeyValue<std::uint32_t>;  // numbers, handles and pointers
using VectorKeyVal = KeyValue<VectorBase>;    // strings (the menus) or request types (the network)
using SyncInfoKeyVal = KeyValue<game::net::SyncInfo>;
using SoundBufferKeyVal = KeyValue<msvc6::ObjectBytes<game::framework::CSoundEffectBuffer>>;
using MessageBlockKeyVal = KeyValue<msvc6::ObjectBytes<game::framework::CLMMessageBlock>>;
static_assert(sizeof(DwordKeyVal) == 0x08);
static_assert(sizeof(SyncInfoKeyVal) == 0x0c);
static_assert(sizeof(void*) != 4 || sizeof(SoundBufferKeyVal) == 0x14);
static_assert(sizeof(void*) != 4 || sizeof(VectorKeyVal) == 0x20);
static_assert(sizeof(void*) != 4 || sizeof(MessageBlockKeyVal) == 0x28);

}  // namespace s3re::watcom

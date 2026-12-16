#pragma once

// The Watcom containers call their exception base in many places: an empty
// function in this build (0x59f200, folded with every other empty member
// function). The call is kept, so the emulator tests see the original's
// calls.

#include "game/call.h"

#include <cstdint>

namespace s3re::game {
void __cdecl NoOp();  // ai/ai_constant_slots.cpp
}  // namespace s3re::game

namespace s3re::watcom {

// (the result is whatever EAX held; one caller passes it on)
inline std::uint32_t ErrorHook(const void* container) {
    return S3RE_CALL_AS(0x0059f200, game::NoOp, std::uint32_t(__fastcall*)(const void*, void*))(container, nullptr);
}

inline std::uint32_t ErrorHook(std::uintptr_t container) { return ErrorHook(reinterpret_cast<const void*>(container)); }

}  // namespace s3re::watcom

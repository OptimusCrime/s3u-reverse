#pragma once

// The Watcom containers call their exception base in many places: an empty
// function in this build (0x59f200, folded with every other empty member
// function). The call is kept, so the emulator tests see the original's
// calls.

#include "game/call.h"

namespace s3re::game {
void __cdecl NoOp();  // ai/ai_constant_slots.cpp
}  // namespace s3re::game

namespace s3re::watcom {

// Purpose: The containers' and iterators' exception hook (Watcom's WCExcept
// base, shared by every container and iterator class, so any of them): NoOp
// (0x59f200) under this type (S3RE_FOLDED, game/call.h). Does nothing.
inline void __fastcall ContainerErrorHook(const void* /*container*/, void* /*edx*/) {}
S3RE_FOLDED(0x0059f200, game::NoOp, ContainerErrorHook);

inline void ErrorHook(const void* container) {
    S3RE_CALL(0x0059f200, ContainerErrorHook)(container, nullptr);
}

}  // namespace s3re::watcom

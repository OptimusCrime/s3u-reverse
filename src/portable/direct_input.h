#pragma once

// The game's mouse device (direct_input.cpp), which it looks up in a library by its name
// (game/framework/directx_input.cpp).

#include "game/framework/direct_input.h"

namespace s3re::portable {

// A framework::DirectInputCreateFn.
std::int32_t __stdcall CreateMouseInput(void* program, std::uint32_t version, game::framework::DirectInput** result,
                                        void* outer);

}  // namespace s3re::portable

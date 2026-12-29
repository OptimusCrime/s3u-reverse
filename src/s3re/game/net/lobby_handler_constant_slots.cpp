// Two virtual functions of the lobby message handler base class that only
// answer true (final round s3, 2026-12-09). Each body is 5 bytes followed
// by nop padding, which Detours uses (CLAUDE.md "Detours and tiny
// functions"). The originals set only AL and leave the rest of EAX, ECX,
// EDX and the flags as they were; the bodies are their instructions,
// written naked (fix wip/l3, 2026-12-09: callers may compute with the
// leftover bits, which the C++ bodies of round s3 cleared), and the tests
// compare all of EAX, ECX, EDX and the flags.
//
// Lobby::CLMMessageHandler::vf01 (0x005eec30): mov al, 1; ret 4.
// Lobby::CLMMessageHandler::vf02 (0x005eec40): mov al, 1; ret 8.

#include "common/word_size.h"
#include "hooks.h"
#include "msvc6/not_in_64bit.h"

#include <cstdint>

namespace s3re::game {

using NakedFn = void (*)();

}  // namespace s3re::game

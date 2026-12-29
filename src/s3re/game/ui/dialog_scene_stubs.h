#pragma once

// Logging stubs of the UI callees of dialog constructors, for in-process
// tests on the scene kit (test/scene.h; r20-part1: the lobby dialogs).
// Each stub logs (id, `this` and its arguments normalized: scene and heap
// addresses as offsets, stack addresses as one marker); rectangles passed
// by address or by value are logged by contents, strings passed by value
// by contents (allocator byte, length, capacity, a hash of the text) and
// then released as the real callee would (their buffers are on the scene
// heap). A test installs the stubs it needs with test::ScopedJump.

#include "game/call.h"
#include "msvc6/string.h"

#include <cstdint>
#include <cstring>

#pragma once

// The game's scoped lock on a Win32::CCriticalSection (a CRITICAL_SECTION):
// Win32::CLock::CLock (0x0060da00, thiscall (cs) ret 4: stores cs in the
// lock object and enters it through CCriticalSection::Enter 0x60d670) and
// Win32::CLock::~CLock (0x0060da20: leaves it through
// CCriticalSection::Leave 0x60d680). Replacements of functions that hold
// such a lock call the game's two functions, as the original does, so the
// game's other threads see the same locking.

#include "game/framework/framework_layout.h"

namespace s3re::game {

class GameLock {
public:
    explicit GameLock(framework::CCriticalSection* section) { lock_.Lock(section); }
    ~GameLock() { lock_.Unlock(); }
    GameLock(const GameLock&) = delete;
    GameLock& operator=(const GameLock&) = delete;

private:
    framework::CLock lock_{};
};
static_assert(sizeof(void*) != 4 || sizeof(GameLock) == 4, "the game's CLock object is one pointer");

}  // namespace s3re::game

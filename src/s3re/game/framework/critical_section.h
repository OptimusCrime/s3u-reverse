#pragma once

// Holds a lock of the game for as long as it lives: const GameLock locked(section);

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

}  // namespace s3re::game

// What the framework's thread classes do unless a class of the game says otherwise.

#include "game/globals.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t framework::CThread::IsMessagedThread() { return 0; }
std::uint32_t framework::CMessagedThread::IsMessagedThread() { return 1; }
std::uint32_t framework::CThread::Main() { return 0; }
void framework::CThread::OnExit() {}

}  // namespace s3re::game

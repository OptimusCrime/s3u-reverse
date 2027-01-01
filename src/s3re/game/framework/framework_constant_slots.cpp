// What the framework's thread classes do unless a class of the game says otherwise.

#include "game/globals.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

bool framework::CThread::IsMessagedThread() { return false; }
bool framework::CMessagedThread::IsMessagedThread() { return true; }
std::uint32_t framework::CThread::Main() { return 0; }
void framework::CThread::OnExit() {}

}  // namespace s3re::game

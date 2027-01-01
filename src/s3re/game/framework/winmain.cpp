// The program's main function. (The original ran the application without destroying it as a whole; its parts were
// destroyed one by one.)

#include "host/game_start.h"
#include "game/call.h"
#include "game/framework/console_thread_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "log.h"
#include "system/clock.h"
#include "system/windowing.h"

#include <clocale>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <cstring>
#include <vector>

namespace s3re::host {}  // namespace s3re::host
namespace s3re::game {

// Refuses to run from the year 2038 on, sets the C locale to the ANSI code page, then builds the application object and
// runs it until the game is left; returns its exit code.
int S3_WinMain(void* instance, void* /*previous*/, char* commandLine, int showCommand) {
    constexpr std::uint16_t kLastYearPlusOne = 2038;
    CalendarTime now;
    UniversalTime(&now);
    if (now.year >= kLastYearPlusOne) {
        AskUser(nullptr, texts::kYear2038Refusal.c_str(), texts::kTheSettlers3.c_str(), kBoxOk);
        s3re::host::HostExit(-1);
    }
    CConsoleThread application(instance, commandLine, static_cast<std::uint32_t>(showCommand));
    return static_cast<int>(application.Execute());
}

int Hooked_WinMain(void* instance, void* previous, char* commandLine, int showCommand) {
    S3RE_LOG("WinMain(instance=%p, previous=%p, commandLine=\"%s\", showCommand=%d)", instance, previous,
             commandLine != nullptr ? commandLine : "(null)", showCommand);

    const int result = S3_WinMain(instance, previous, commandLine, showCommand);
    S3RE_LOG("WinMain returned %d", result);
    return result;
}

S3RE_FUNCTION(0x0045a120, Hooked_WinMain);

}  // namespace s3re::game

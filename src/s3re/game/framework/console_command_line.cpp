// The switches of the game's command line (the original's Dirk\Console.cpp).

#include "host/game_start.h"
#include "game/framework/console_thread_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "game/call.h"
#include "game/strings.h"

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <cstring>
#include <string>

namespace s3re::host {}  // namespace s3re::host

namespace s3re::game {

namespace {

constexpr std::uint32_t kDetachAlways = 2;  // copy the files to the swap file: always
constexpr std::uint32_t kDetachNever = 1;   //   never

bool Has(const std::string* line, const char* option) { return line->find(option) != std::string::npos; }

void PrintHelp() {
    static const GameText* const kLines[] = {&texts::kHelpTitle,  &texts::kHelpHelp,     &texts::kHelpNoPatch,
                                             &texts::kHelpDetach, &texts::kHelpNoDetach, &texts::kHelpVersion,
                                             &texts::kHelpDemo,   &texts::kHelpPlay,     &texts::kHelpRecord,
                                             &texts::kHelpNetMon, &texts::kHelpDebug,    &texts::kHelpCdAudio};
    for (const GameText* line : kLines) {
        std::cout << line->c_str() << std::endl;
    }
    host::HostExit(0);
}

}  // namespace

// Reads the switches -debug, -netmon, -record, -play, -demo, -detach, -nodetach and -nopatch; -help prints them and
// quits. They are found anywhere in the line: "-play" also matches "-player".
void CConsoleThread::ParseCommandLine() {
    auto* thread = this;
    const char* commandLine = thread->commandLine;
    std::string line;
    if (commandLine != nullptr) {
        line = commandLine;
    }
    if (Has(&line, texts::kOptionDebug.c_str())) {
        g_debugSwitch = 1;
    }
    if (Has(&line, texts::kOptionNetMon.c_str())) {
        g_optionNetMon = 1;
    }
    if (Has(&line, texts::kOptionRecord.c_str())) {
        g_optionRecord = 1;
    }
    if (Has(&line, texts::kOptionPlay.c_str())) {
        g_optionPlay = 1;
    }
    if (Has(&line, texts::kOptionDemo.c_str())) {
        g_optionDemo = 1;
        thread->game_state = 1;
    }
    if (Has(&line, texts::kOptionDetach.c_str())) {
        g_config.get().SetDword2C(kDetachAlways);
    }
    if (Has(&line, texts::kOptionNoDetach.c_str())) {
        g_config.get().SetDword2C(kDetachNever);
    }
    if (Has(&line, texts::kOptionNoPatch.c_str())) {
        g_optionNoPatch = 1;
    }
    if (Has(&line, texts::kOptionHelp.c_str())) {
        PrintHelp();
    }
}

S3RE_METHOD(0x00405e50, CConsoleThread::ParseCommandLine);

}  // namespace s3re::game

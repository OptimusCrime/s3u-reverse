// The spoken mission briefing, played by the system's media player under the alias "siedler3briefing".

#include "game/ui/briefing_audio.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "system/media.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

void SendString(const std::string* command) { SendPlayerText(command->c_str(), nullptr, 0, nullptr); }

}  // namespace

// Starts playing a mission's spoken briefing (an audio file opened as an MCI device) when the briefing dialog opens.
void Menus_PlayBriefingAudio(const std::string* file) {
    const std::string open = texts::kMciOpen.c_str() + *file + texts::kMciAliasBriefing.c_str();
    const std::string play = texts::kMciPlayBriefing.c_str();
    SendString(&open);
    SendString(&play);
}

// Stops and closes the spoken briefing when the briefing dialog closes.
void Menus_StopBriefingAudio(menus::CDrawThread* /*self*/) {
    const std::string stop = texts::kMciStopBriefing.c_str();
    const std::string close = texts::kMciCloseBriefing.c_str();
    SendString(&stop);
    SendString(&close);
}

S3RE_FUNCTION(0x004977c0, Menus_PlayBriefingAudio);
S3RE_FUNCTION(0x004979e0, Menus_StopBriefingAudio);

}  // namespace s3re::game

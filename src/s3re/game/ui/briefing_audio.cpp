// The spoken mission briefing (Dirk\netdialogs.cpp; netdialogs-r17): an
// MCI device with the alias "siedler3briefing".
//
// Menus::PlayBriefingAudio (0x004977c0): (const String* file) ret 4,
//   stdcall. open = ("open " + file (0x408e50)) + " alias
//   siedler3briefing" (0x401c70), taken over by a local (assign 0x401d60;
//   the two temporaries erased 0x407b10 and freed 0x402170); play = a local
//   built from "play siedler3briefing" (assign 0x4021c0), taken over the
//   same way. mciSendStringA(open), mciSendStringA(play) (no return
//   buffer, no window; an empty string as the static empty text 0x6553a0),
//   then both locals are destroyed (play: erase 0x407b10 + _Tidy(true);
//   open: the same erase inlined + _Tidy(true)).
// Menus::StopBriefingAudio (0x004979e0): a member of the menu thread that
// does not use its object (the callers load ECX). The same with "stop
//   siedler3briefing" and "close siedler3briefing", both built through a
//   temporary (assign 0x4021c0, taken over by assign 0x401d60, freed); both
//   destroyed with the erase inlined, "close" first.
// The null checks of the constant texts (always taken) are left out.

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

// Purpose: Starts playing a mission's spoken briefing (an audio file opened
// as an MCI device) when the briefing dialog opens.
void Menus_PlayBriefingAudio(const std::string* file) {
    const std::string open = texts::kMciOpen.c_str() + *file + texts::kMciAliasBriefing.c_str();
    const std::string play = texts::kMciPlayBriefing.c_str();
    SendString(&open);
    SendString(&play);
}

// Purpose: Stops and closes the spoken briefing when the briefing dialog
// closes.
void Menus_StopBriefingAudio(menus::CDrawThread* /*self*/) {
    const std::string stop = texts::kMciStopBriefing.c_str();
    const std::string close = texts::kMciCloseBriefing.c_str();
    SendString(&stop);
    SendString(&close);
}

S3RE_FUNCTION(0x004977c0, Menus_PlayBriefingAudio);
S3RE_FUNCTION(0x004979e0, Menus_StopBriefingAudio);

}  // namespace s3re::game

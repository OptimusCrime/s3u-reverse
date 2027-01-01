// The spoken mission briefing.

#include "game/ui/briefing_audio.h"
#include "registration.h"
#include "system/media.h"

#include <string>

namespace s3re::game {

// Starts playing a mission's spoken briefing when the briefing dialog opens. A file that is missing is not an error.
void Menus_PlayBriefingAudio(const std::string& file) { PlayVoice(file); }

// Ends the spoken briefing when the briefing dialog closes.
void Menus_StopBriefingAudio() { CloseVoice(); }

S3RE_FUNCTION(0x004977c0, Menus_PlayBriefingAudio);
S3RE_FUNCTION(0x004979e0, Menus_StopBriefingAudio);

}  // namespace s3re::game

// Names the file of a savegame slot and saves into it.

#include "game/call.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/format.h"
#include "system/program.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

// Saves under `text`; whether that worked.
std::uint8_t SaveUnder(CLogicThread* thread, const char* text) {
    std::string name = text;
    const auto saved = static_cast<std::uint8_t>(thread->SaveGame(&name));
    return saved;
}

}  // namespace

S3RE_METHOD(0x0050ac40, CLogicThread::SaveGameToSlot);

// Saves the running game into a numbered savegame slot ("slot 3") or, in a multiplayer game, into the shared
// multiplayer save file.
std::uint32_t CLogicThread::SaveGameToSlot(std::uint32_t multiplayer, std::int32_t slot) {
    if (static_cast<std::uint8_t>(multiplayer) == 0) {
        char fileName[32];
        msvc6::Sprintf(fileName, texts::kSlotSaveName.c_str(), slot);
        return SaveUnder(this, fileName);
    }
    std::uint32_t guid[4];
    char* guidText = nullptr;  // (an uninitialized local in the original; UuidToStringA sets it)
    TextOfUniqueNumber(g_gameSettings->GameGuid(guid), &guidText);
    const std::uint8_t saved = SaveUnder(this, texts::kMultiplayerSaveName.c_str());
    FreeUniqueNumberText(&guidText);
    return saved;
}

}  // namespace s3re::game

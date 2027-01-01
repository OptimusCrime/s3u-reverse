// Small getters of the game settings (g_gameSettings) that the simulation calls while a game is set up.

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <iterator>
#include <string>

namespace s3re::game {

// Tells the town placement how many goods and settlers the players start with.
std::uint32_t GameSettings::StartGoods() const { return start_goods; }

// Tells the game start how many minutes the "new game objectives" run.
std::uint32_t GameSettings::NgoTimeout() const { return ngo_timeout; }

// Tells the map loading which colour a player has.
std::uint32_t DirkPlayer::Colour() const { return colour; }

// Gives the name of the map being played (written into savegames and shown in the game launch dialog and the lobby;
// probably the map name).
const std::string& GameSettings::MapName() const { return map_name; }

// Random-map chunk 5 of the settings' map file (tooling/random_map_start.cpp
// builds it like the map dialog).
constexpr std::uint32_t kRandomMapChunk = 5;

// A field of chunk 5, or 0 without the chunk.
template <std::uint32_t fileformats::RandomMapChunk::* Field>
std::uint32_t RandomMapValue(const GameSettings* self) {
    const auto* chunk = static_cast<const fileformats::RandomMapChunk*>(self->map_file->GetChunk(kRandomMapChunk, 0));
    if (chunk == nullptr) {
        return 0;
    }
    const std::uint32_t value = chunk->*Field;
    self->map_file->ReleaseChunk(kRandomMapChunk, 0);
    return value;
}

// The size of the random map being started (0 for a map file), for the game launch dialog.
std::uint32_t GameSettings::RandomMapSize() const {
    return RandomMapValue<&fileformats::RandomMapChunk::map_size>(this);
}

// The symmetry of the random map being started (0 for a map file), for the game launch dialog.
std::uint32_t GameSettings::RandomMapSymmetry() const {
    return RandomMapValue<&fileformats::RandomMapChunk::symmetry>(this);
}

S3RE_METHOD(0x00436ff0, GameSettings::RandomMapSize);
S3RE_METHOD(0x00437020, GameSettings::RandomMapSymmetry);
S3RE_METHOD(0x00412300, GameSettings::StartGoods);
S3RE_METHOD(0x00437470, GameSettings::NgoTimeout);
S3RE_METHOD(0x0049fec0, DirkPlayer::Colour);
S3RE_METHOD(0x00436a60, GameSettings::MapName);

}  // namespace s3re::game

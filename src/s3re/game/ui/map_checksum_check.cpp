// Which maps may be used in a network game: the table of known maps has name patterns (kind 0: the folders, as
// "Multi\*") and single maps with their checksums (kind 1).

#include "game/ui/map_checksum_check.h"
#include "game/strings.h"
#include "game/ui/upper_case.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game::ui {

namespace {

constexpr std::uint32_t kNotFound = 0xffffffffu;

// The exact comparison of a pattern without "*" (0x45e335..0x45e3f6).
bool MatchesExactly(const std::string* mapName, const KnownMapEntry& entry, std::uint32_t checksum) {
    if (UpperCase(OrEmpty(entry.name)) != UpperCase(*mapName)) {
        return false;
    }
    if (entry.checksum == checksum) {
        return true;
    }
    DebugLog(texts::kInvalidMapChecksum, checksum, entry.checksum);
    return false;
}

// The prefix comparison of a pattern with "*" at `wildcard`
// (0x45e15b..0x45e330).
bool MatchesPrefix(const std::string* mapName, const std::string& pattern, std::size_t wildcard) {
    return mapName->size() > wildcard &&
           UpperCase(pattern.substr(0, wildcard)) == UpperCase(mapName->substr(0, wildcard));
}

}  // namespace

// Checks whether a map may be used in a network game: its name matches one of the known folder patterns (kind 0) or a
// known map with the expected checksum (kind 1).
std::uint32_t CheckMapChecksum(void* /*self*/, const std::string* mapName, std::uint32_t checksum, std::uint32_t kind) {
    bool found = false;
    for (std::size_t i = 0; !found && i < kKnownMapCount; ++i) {
        const KnownMapEntry& entry = g_knownMaps.get()[i];
        if (entry.kind != kind) {
            continue;
        }
        const std::string pattern = OrEmpty(entry.name);
        const std::size_t at = pattern.find(texts::kMapWildcard.c_str());
        found =
            at == std::string::npos ? MatchesExactly(mapName, entry, checksum) : MatchesPrefix(mapName, pattern, at);
    }
    return found ? 1 : 0;
}

S3RE_FUNCTION(0x0045dff0, CheckMapChecksum);

}  // namespace s3re::game::ui

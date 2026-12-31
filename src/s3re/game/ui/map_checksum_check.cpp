// The map checksum check of the network game dialogs (Dirk\mainwindow.cpp's
// unit; r19-part3).
//
//   0x0045dff0 CheckMapChecksum                thiscall with an unused `this`
//              (callers pass a local's address), (const std::string* map
//              name, checksum, kind) ret 0xc: AL = 1 when the map is
//              accepted. Walks the known-map table 0x69aba8 (78 entries
//              {name pattern, checksum, kind}) while nothing matched; only
//              entries of the given kind are looked at. The pattern is
//              copied into a local string (string(text), string(that, 0,
//              npos), assign) and searched for "*" (find 0x409b40), then
//              erased and released.
//              - No "*": the upper-case copies (UpperCase 0x444580)
//                of the map name and of string(pattern, npos) are compared
//                (0x441690); equal and the checksum matches: accepted;
//                equal with another checksum: DebugLog("DLG: Invalid map
//                checksum. Map: %x  Expected: %x", checksum, expected).
//              - "*" at position p and the name longer than p: the
//                upper-case copies of the name's and the pattern's first p
//                characters are compared; equal: accepted (no checksum).
//              Callers: the network game dialogs 0x484081 (kind 0, the
//              folder patterns "Single\*", "Multi\*", "User\*") and
//              0x48b204 (kind 1, the known maps).

#include "game/strings.h"
#include "game/ui/upper_case.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game::ui {

namespace {

constexpr std::uint32_t kNotFound = 0xffffffffu;

// The exact comparison of a pattern without "*" (0x45e335..0x45e3f6).
bool MatchesExactly(const msvc6::String* mapName, const KnownMapEntry& entry, std::uint32_t checksum) {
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
bool MatchesPrefix(const msvc6::String* mapName, const msvc6::String& pattern, std::size_t wildcard) {
    return mapName->size() > wildcard &&
           UpperCase(pattern.substr(0, wildcard)) == UpperCase(mapName->substr(0, wildcard));
}

}  // namespace

// Purpose: Checks whether a map may be used in a network game: its name
// matches one of the known folder patterns (kind 0) or a known map with the
// expected checksum (kind 1).
std::uint32_t CheckMapChecksum(void* /*self*/, const msvc6::String* mapName, std::uint32_t checksum,
                               std::uint32_t kind) {
    bool found = false;
    for (std::size_t i = 0; !found && i < kKnownMapCount; ++i) {
        const KnownMapEntry& entry = g_knownMaps.get()[i];
        if (entry.kind != kind) {
            continue;
        }
        const msvc6::String pattern = OrEmpty(entry.name);
        const std::size_t at = pattern.find(texts::kMapWildcard.c_str());
        found =
            at == msvc6::String::npos ? MatchesExactly(mapName, entry, checksum) : MatchesPrefix(mapName, pattern, at);
    }
    return found ? 1 : 0;
}

S3RE_FUNCTION(0x0045dff0, CheckMapChecksum);

}  // namespace s3re::game::ui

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
//              - No "*": the upper-case copies (Lobby_ToUpperCopy 0x444580)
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
//
// The local strings' allocator bytes come from uninitialized stack bytes in
// the original; they stay inside the function's frame (no string leaves
// it), so they are not observable.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_members.cpp
msvc6::String* __fastcall Lobby_ToUpperCopy(const msvc6::String* self, void*, msvc6::String* result);
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string_search.cpp
std::uint32_t __fastcall String_Find(const String* self, void*, const char* s, std::uint32_t pos, std::uint32_t n);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace callee {
constexpr std::uint32_t kToUpperCopy = 0x00444580;   // Lobby_ToUpperCopy
S3RE_CODE_CONSTANT std::uint32_t kCompare = S3RE_CODE(0x00441690, String_CompareString);       // std::string::compare(const string&)
constexpr std::uint32_t kFindChars = 0x00409b40;     // std::string::find(s, pos, n)
}  // namespace callee

constexpr std::uint32_t kNotFound = 0xffffffffu;

msvc6::String* ToUpperCopy(const msvc6::String* source, msvc6::String* result) {
    using Fn = msvc6::String*(__fastcall*)(const msvc6::String*, void*, msvc6::String*);
    return S3RE_CALL(callee::kToUpperCopy, Lobby_ToUpperCopy)(source, nullptr, result);
}

std::int32_t Compare(const msvc6::String* self, const msvc6::String* other) {
    using Fn = std::int32_t(__fastcall*)(const msvc6::String*, void*, const msvc6::String*);
    return reinterpret_cast<Fn>(callee::kCompare)(self, nullptr, other);
}

std::uint32_t FindChars(const msvc6::String* self, const char* s, std::uint32_t pos, std::uint32_t n) {
    using Fn = std::uint32_t(__fastcall*)(const msvc6::String*, void*, const char*, std::uint32_t, std::uint32_t);
    return S3RE_CALL_AS(callee::kFindChars, msvc6::String_Find, Fn)(self, nullptr, s, pos, n);
}

// Releases a local the way the original's inlined destructor does
// (erase(0, npos) 0x407b10, then _Tidy(1)).
void EraseAndTidy(msvc6::String* s) {
    msvc6::String_Erase(s, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(s, nullptr, 1);
}

// string pattern; if (text) pattern = string(string(text), 0, npos)
// (0x45e03f..0x45e0d0 and 0x45e164..0x45e1f5).
void CopyPattern(msvc6::String* pattern, const char* text) {
    const std::uint8_t allocator = 0;  // an uninitialized stack byte in the original
    msvc6::String_Default(pattern, nullptr, &allocator);
    if (text != nullptr) {
        msvc6::String whole;
        msvc6::String_FromText(&whole, nullptr, text, &allocator);
        msvc6::String part;
        msvc6::String_FromSubstr(&part, nullptr, &whole, 0, 0xffffffffu, &allocator);
        msvc6::String_AssignSubstr(pattern, nullptr, &part, 0, g_stringNpos.get());
        msvc6::String_Tidy(&part, nullptr, 1);
        msvc6::String_Tidy(&whole, nullptr, 1);
    }
}

// The exact comparison of a pattern without "*" (0x45e335..0x45e3f6).
bool MatchesExactly(const msvc6::String* mapName, const KnownMapEntry& entry, std::uint32_t checksum) {
    msvc6::String upperName;
    ToUpperCopy(mapName, &upperName);
    msvc6::String text;
    msvc6::String_FromChars(&text, nullptr, entry.name, 0xffffffffu);
    msvc6::String upperText;
    const bool equal = Compare(ToUpperCopy(&text, &upperText), &upperName) == 0;
    msvc6::String_Destroy(&upperText, nullptr);
    msvc6::String_Destroy(&text, nullptr);
    msvc6::String_Destroy(&upperName, nullptr);
    if (!equal) {
        return false;
    }
    if (entry.checksum == checksum) {
        return true;
    }
    GameDebugLog(texts::kInvalidMapChecksum, checksum, entry.checksum);
    return false;
}

// The prefix comparison of a pattern with "*" at `wildcard`
// (0x45e15b..0x45e330).
bool MatchesPrefix(const msvc6::String* mapName, const KnownMapEntry& entry, std::uint32_t wildcard) {
    if (mapName->len <= wildcard) {
        return false;
    }
    msvc6::String pattern;
    CopyPattern(&pattern, entry.name);
    const std::uint8_t allocator = 0;  // an uninitialized stack byte in the original
    msvc6::String namePrefix;
    msvc6::String_FromSubstr(&namePrefix, nullptr, mapName, 0, wildcard, &allocator);
    msvc6::String upperName;
    const msvc6::String* upperNameResult = ToUpperCopy(&namePrefix, &upperName);
    msvc6::String patternPrefix;
    msvc6::String_FromSubstr(&patternPrefix, nullptr, &pattern, 0, wildcard, &allocator);
    msvc6::String upperPattern;
    const bool equal = Compare(ToUpperCopy(&patternPrefix, &upperPattern), upperNameResult) == 0;
    EraseAndTidy(&upperPattern);
    EraseAndTidy(&patternPrefix);
    EraseAndTidy(&upperName);
    msvc6::String_Destroy(&namePrefix, nullptr);
    msvc6::String_Destroy(&pattern, nullptr);
    return equal;
}

}  // namespace

// Purpose: Checks whether a map may be used in a network game: its name
// matches one of the known folder patterns (kind 0) or a known map with the
// expected checksum (kind 1).
std::uint32_t __fastcall CheckMapChecksum(void* /*self*/, void* /*edx*/, const msvc6::String* mapName,
                                          std::uint32_t checksum, std::uint32_t kind) {
    bool found = false;
    for (std::size_t i = 0; !found && i < kKnownMapCount; ++i) {
        const KnownMapEntry& entry = g_knownMaps.get()[i];
        if (entry.kind != kind) {
            continue;
        }
        msvc6::String pattern;
        CopyPattern(&pattern, entry.name);
        const char* wildcard = texts::kMapWildcard.c_str();
        const std::uint32_t at =
            FindChars(&pattern, wildcard, 0, static_cast<std::uint32_t>(std::strlen(wildcard)));
        EraseAndTidy(&pattern);
        found = at == kNotFound ? MatchesExactly(mapName, entry, checksum) : MatchesPrefix(mapName, entry, at);
    }
    return found ? 1 : 0;
}

using CheckMapChecksumFn = std::uint32_t(__fastcall*)(void* self, void* edx, const msvc6::String* mapName,
                                                      std::uint32_t checksum, std::uint32_t kind);
S3RE_HOOK(0x0045dff0, CheckMapChecksum, CheckMapChecksumFn, Original_CheckMapChecksum, CheckMapChecksum);

namespace {

constexpr std::size_t kName = 0x100;
constexpr std::size_t kNameBuffer = 0x200;
constexpr std::size_t kThis = 0x40;

// Writes a map name into the scene: a known entry's name (as it is, with
// changed case, with a suffix or cut short) or a random string.
void PutMapName(test::Rng& rng, std::uint32_t& checksum, std::uint32_t& kind) {
    test::scene::State& state = test::scene::Current();
    const KnownMapEntry& entry = g_knownMaps.get()[rng.Below(static_cast<std::uint32_t>(kKnownMapCount))];
    kind = rng.Chance(1, 8) ? rng.Below(3) : entry.kind;
    checksum = rng.Chance(2, 3) ? entry.checksum : rng.Next32();
    if (rng.Chance(1, 6)) {
        test::scene::PutRandomString(rng, kName, kNameBuffer);
        return;
    }
    char text[96] = {};
    std::strncpy(text, entry.name, 60);
    std::size_t length = std::strlen(text);
    if (char* star = std::strchr(text, '*')) {
        // A folder pattern: a file name in that folder (or the bare folder).
        length = static_cast<std::size_t>(star - text);
        const std::uint32_t extra = rng.Below(12);
        for (std::uint32_t j = 0; j < extra; ++j) {
            text[length++] = static_cast<char>('a' + rng.Below(26));
        }
        text[length] = 0;
    }
    if (rng.Chance(1, 3)) {
        for (std::size_t j = 0; j < length; ++j) {
            if (rng.Chance(1, 2)) {
                const char c = text[j];
                text[j] = (c >= 'a' && c <= 'z') ? static_cast<char>(c - 32)
                          : (c >= 'A' && c <= 'Z') ? static_cast<char>(c + 32)
                                                   : c;
            }
        }
    }
    if (rng.Chance(1, 8) && length > 0) {
        length = rng.Below(static_cast<std::uint32_t>(length));
        text[length] = 0;
    } else if (rng.Chance(1, 8)) {
        text[length++] = 'x';
        text[length] = 0;
    }
    const std::uint8_t count = rng.Chance(3, 4) ? 0 : static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0xff : 1);
    test::scene::PutString(rng, kName, kNameBuffer, static_cast<std::uint32_t>(length), count);
    std::memcpy(state.scene + kNameBuffer + 1, text, length);
}

int CompareCheckMapChecksum(test::Context& ctx, CheckMapChecksumFn ours, int cases) {
    test::scene::State& state = test::scene::Current();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        std::uint32_t checksum = 0;
        std::uint32_t kind = 0;
        PutMapName(rng, checksum, kind);
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        const auto run = [&](CheckMapChecksumFn f) {
            return test::scene::Run(initial.data(), options, [&] {
                auto* name = reinterpret_cast<const msvc6::String*>(test::scene::ScenePtr(kName));
                return f(test::scene::ScenePtr(kThis), nullptr, name, checksum, kind);
            });
        };
        const test::scene::Result a = run(Original_CheckMapChecksum);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xffu, "CheckMapChecksum", i)) {
            ++failures;
        }
    }
    return failures;
}

// Wrong: the checksum of a known map is not checked.
std::uint32_t __fastcall WrongCheckMapChecksum(void* self, void* edx, const msvc6::String* mapName,
                                               std::uint32_t /*checksum*/, std::uint32_t kind) {
    std::uint32_t any = 0;
    for (std::size_t i = 0; i < kKnownMapCount; ++i) {
        if (g_knownMaps.get()[i].kind == kind) {
            any = CheckMapChecksum(self, edx, mapName, g_knownMaps.get()[i].checksum, kind);
            if (any != 0) {
                break;
            }
        }
    }
    return any;
}

}  // namespace

S3RE_TEST(CheckMapChecksum_MatchOriginal) {
    CompareCheckMapChecksum(ctx, &CheckMapChecksum, 3000);
}

S3RE_TEST(CheckMapChecksum_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareCheckMapChecksum(probe, &WrongCheckMapChecksum, 300) > 0);
}

}  // namespace s3re::game::ui

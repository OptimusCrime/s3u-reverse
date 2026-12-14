// Tests of the configuration's registry code (game_config_registry.cpp).
//
// On a random configuration (real strings for the serial, the player name
// and the font name, a real sorted id vector with a few ids) with the
// registry members, rand and GameConfig::WriteCampaigns 0x410910 as recording stubs (the key is
// each function's own local, so only the arguments are logged: names and
// texts by contents). Per case one call may throw: a Win32::CHResult*
// (caught by the try blocks of ReadSerial / ReadCampaigns when it is inside
// one) or, rarely, another type (passes through; caught by the test). Stub
// results come from the case and the call's index, so both versions see the
// same registry as long as they make the same calls. Compared: the log,
// whether it threw, EAX, the configuration's bytes (heap pointers zeroed),
// the texts of its strings and the id vector's fields and contents.

#include "game/framework/game_config_registry.h"

#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/vtables.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
VectorBase* __fastcall VectorConstructor_414410(VectorBase* self, void*, std::uint32_t capacity,
                                                std::uint32_t grow);                     // watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_4145f0(VectorBase* self, void*);              // watcom/bare_vectors.cpp
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void*, std::uint32_t n);  // watcom/string_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall GameConfig_SetCampaignId(GameConfig* self, void*, std::int32_t id,
                                         std::uint32_t add);  // framework/game_config_members.cpp
}  // namespace s3re::game

namespace s3re::game::config_registry {

namespace {

using msvc6::String;

constexpr std::uintptr_t kIntVectorConstruct = 0x00414410;  // WCSortedVectorBase<int>(capacity, grow)
constexpr std::uintptr_t kIntVectorDestruct = 0x004145f0;   // ~WCBareVectorBase<int>
constexpr std::uintptr_t kSetCampaignId = 0x00413f20;       // GameConfig::SetCampaignId (verified)
constexpr std::uintptr_t kKeySetValue = 0x00617c80;         // CRegistryKey::SetValue (verified)
// r20-part1: GameConfig::ReadSettings (console_config_read_settings.cpp) and its callees.
constexpr std::uintptr_t kReadSettings = 0x0040d700;
constexpr std::uintptr_t kReadSerial = 0x0040fb40;
constexpr std::uintptr_t kReadCampaigns = 0x00410370;
constexpr std::uintptr_t kIsValidSerial = 0x00411d10;
constexpr std::uintptr_t kGetValueCount = 0x00617320;
constexpr std::uintptr_t kGetValueInfo = 0x00617350;
constexpr std::uintptr_t kStringVectorResize = 0x0040a580;

struct RegistryTestCase {
    std::uint32_t seed = 0;
    std::uint32_t throwAt = 0;     // the call index that throws (0: none)
    std::uintptr_t throwInfo = 0;  // what it throws
};

RegistryTestCase g_case;
std::vector<std::string>* g_log = nullptr;
std::uint32_t g_callIndex = 0;

std::uint32_t CaseHash(std::uint32_t k) {
    std::uint32_t h = g_case.seed ^ (k * 0x9E3779B9u);
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) {
    return self;
}

void ThrowTestException(std::uintptr_t info) {
    using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&thrown, reinterpret_cast<const void*>(info));
}

std::string TextOf(std::uint32_t text) {
    const auto* p = reinterpret_cast<const char*>(static_cast<std::uintptr_t>(text));
    return p != nullptr ? std::string(p) : std::string("<null>");
}

std::string ContentsOf(std::uint32_t string) {
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(string));
    return s->ptr != nullptr ? std::string(s->ptr, s->len) : std::string();
}

std::string Hex(std::uint32_t v) {
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%x", static_cast<unsigned>(v));
    return buffer;
}

// Logs the call, maybe throws; returns the call's hash.
std::uint32_t LogCall(const std::string& entry) {
    const std::uint32_t index = ++g_callIndex;
    g_log->push_back(entry);
    if (index == g_case.throwAt) {
        ThrowTestException(g_case.throwInfo);
    }
    return CaseHash(index);
}

std::string BytesOf(std::uint32_t data, std::uint32_t size) {
    std::string text;
    const auto* p = reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(data));
    for (std::uint32_t i = 0; i < size && i < 64; ++i) {
        text += Hex(p[i]) + ".";
    }
    return text;
}

// The function under test is not stubbed (WriteCampaigns when it is tested).
std::uintptr_t g_tested = 0;

void InstallRegistryStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    stubs.Install<3, kKeyOpen>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        LogCall("Open " + Hex(a[0]) + " " + TextOf(a[1]) + " " + Hex(a[2]));
        return 0;
    });
    stubs.Install<7, kKeyCreate>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        LogCall("Create " + Hex(a[0]) + " " + TextOf(a[1]) + " " + Hex(a[2]) + " " + Hex(a[3]) + " " + Hex(a[4]) +
                " " + Hex(a[5]) + " " + Hex(a[6]));
        return 0;
    });
    stubs.Install<0, kKeyClose>([](CGameData*, std::uint32_t, A) -> std::uint32_t {
        LogCall("Close");
        return 0;
    });
    stubs.Install<1, kKeyValueExists>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        const std::uint32_t h = LogCall("ValueExists " + TextOf(a[0]));
        // Mostly found; sometimes with garbage in the upper bytes of EAX.
        return ((h & 3) != 0 ? 1u : 0u) | (h & 0xFF00);
    });
    stubs.Install<2, kKeyQueryString>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        const std::uint32_t h = LogCall("QueryString " + ContentsOf(a[1]));
        auto* result = reinterpret_cast<String*>(static_cast<std::uintptr_t>(a[0]));
        framework::MakeEmpty(result, 0);
        static constexpr std::uint32_t kLengths[] = {0, 1, 4, 7, 24, 96, 100, 97};
        const std::uint32_t length = ((h >> 8) & 1) != 0 ? kLengths[(h >> 4) % 8] : (h >> 9) % 120;
        std::string text;
        for (std::uint32_t i = 0; i < length; ++i) {
            text.push_back(static_cast<char>(1 + (CaseHash(h + i) % 255)));
        }
        if (!text.empty()) {
            msvc6::String_AssignChars(result, nullptr, text.data(), static_cast<std::uint32_t>(text.size()));
        }
        return a[0];
    });
    stubs.Install<4, kKeyQueryValue>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        auto* type = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(a[1]));
        auto* data = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(a[2]));
        auto* size = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(a[3]));
        const std::uint32_t h = LogCall("QueryValue " + TextOf(a[0]) + " " + Hex(*size));
        // Mostly a binary value of 54 bytes; sometimes another type or size.
        *type = (h & 7) != 0 ? 3u : (h >> 3) % 5;
        const std::uint32_t written = ((h >> 6) & 7) != 0 ? kCampaignBufferBytes : (h >> 9) % 60;
        for (std::uint32_t i = 0; i < written && i < *size; ++i) {
            data[i] = static_cast<std::uint8_t>(CaseHash(h + i));
        }
        *size = written;
        return 0;
    });
    stubs.Install<1, kKeyQueryDword>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        const std::uint32_t h = LogCall("QueryDword " + ContentsOf(a[0]));
        if (g_tested == kReadSettings && (h & 3) != 0) {
            // Mostly small values (the settings' ranges and their edges).
            return static_cast<std::uint32_t>(static_cast<std::int32_t>((h >> 4) % 20) - 2);
        }
        return h;
    });
    stubs.Install<6, kKeySetString>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        // The by-value string (a[1..4]) belongs to the callee: freed here.
        String value{};
        std::memcpy(&value, &a[1], sizeof(value));
        const std::string text = value.ptr != nullptr ? std::string(value.ptr, value.len) : std::string();
        framework::EraseAndFree(&value);
        LogCall("SetString " + ContentsOf(a[0]) + " [" + text + "] " + Hex(a[5]));
        return 0;
    });
    stubs.Install<2, kKeySetDword>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        LogCall("SetDword " + ContentsOf(a[0]) + " " + Hex(a[1]));
        return 0;
    });
    stubs.Install<0, kRand>([](CGameData*, std::uint32_t, A) -> std::uint32_t { return LogCall("rand") & 0x7FFF; });
    stubs.Install<4, kKeySetValue>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        LogCall("SetValue " + TextOf(a[0]) + " " + Hex(a[1]) + " " + BytesOf(a[2], a[3]) + " " + Hex(a[3]));
        return 0;
    });
    if (g_tested == kReadSettings) {
        stubs.Install<0, kReadSerial>([](CGameData*, std::uint32_t, A) -> std::uint32_t {
            LogCall("ReadSerial");
            return 0;
        });
        stubs.Install<0, kReadCampaigns>([](CGameData*, std::uint32_t, A) -> std::uint32_t {
            LogCall("ReadCampaigns");
            return 0;
        });
        stubs.Install<1, kIsValidSerial>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
            const std::uint32_t h = LogCall("IsValidSerial " + ContentsOf(a[0]));
            return ((h & 1) != 0 ? 1u : 0u) | (h & 0xFF00);
        });
        stubs.Install<0, kGetValueCount>([](CGameData*, std::uint32_t, A) -> std::uint32_t {
            const std::uint32_t h = LogCall("GetValueCount");
            return (h & 15) == 0 ? 0xFFFFFFFFu : (h >> 4) % 5;
        });
        stubs.Install<2, kGetValueInfo>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
            const std::uint32_t h = LogCall("GetValueInfo " + Hex(a[1]));
            auto* info = reinterpret_cast<framework::CRegistryValueInfo*>(static_cast<std::uintptr_t>(a[0]));
            info->vtable = vtables::kCRegistryValueInfo;
            framework::MakeEmpty(&info->name, 0);
            const std::string text = "server" + Hex(h % 1000) + ":3344";
            msvc6::String_AssignChars(&info->name, nullptr, text.data(), static_cast<std::uint32_t>(text.size()));
            info->value = h;
            return a[0];
        });
    }
    if (g_tested != kWriteCampaigns) {
        stubs.Install<0, kWriteCampaigns>([](CGameData*, std::uint32_t, A) -> std::uint32_t {
            LogCall("WriteCampaigns");
            return 0;
        });
    }
}

// The configuration's start: random bytes, three strings and the ids.
struct ConfigStart {
    std::vector<std::uint8_t> bytes;
    std::string serial;
    std::string playerName;
    std::string fontName;
    std::vector<std::int32_t> ids;
};

struct RegistryRun {
    std::vector<std::string> log;
    std::vector<std::uint8_t> config;  // heap pointers zeroed
    std::string serial;
    std::uint8_t count = 0;  // the serial buffer's count byte
    std::string playerName;
    std::string fontName;
    std::vector<std::uint32_t> idFields;  // capacity, filled, length, grow, then the ids
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<std::string> servers;  // ReadSettings: the index server vector's texts
    std::uint32_t groupSet = 0;        // ReadSettings: g_gfxGroupSet after the run
};

// ReadSettings: GetUserNameA through its import slot.
int __stdcall UserNameStub(char* buffer, std::uint32_t* size) {
    const std::uint32_t h = LogCall("GetUserNameA " + Hex(*size));
    if ((h & 7) == 0) {
        return 0;
    }
    const std::string name = "user" + Hex(h % 4096);
    std::memcpy(buffer, name.c_str(), name.size() + 1);
    *size = static_cast<std::uint32_t>(name.size()) + 1;
    return 1;
}

// Clears the stack below the caller, so that the uninitialized locals of
// the original (ReadCampaigns' value types) don't keep values of an earlier
// run.
__declspec(noinline) void ScrubStack() {
    volatile std::uint8_t area[16384];
    for (std::size_t i = 0; i < sizeof(area); ++i) {
        area[i] = 0;
    }
}

bool RunGuarded(ConfigFn fn, GameConfig* config, std::uint32_t* eax) {
    __try {
        *eax = fn(config, nullptr);
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}

void SetText(String* s, const std::string& text) {
    framework::MakeEmpty(s, 0);
    if (!text.empty()) {
        msvc6::String_AssignChars(s, nullptr, text.data(), static_cast<std::uint32_t>(text.size()));
    }
}

std::string TakeText(String* s, std::uint8_t* count = nullptr) {
    std::string text;
    if (s->ptr != nullptr) {
        text.assign(s->ptr, s->len);
        if (count != nullptr) {
            *count = static_cast<std::uint8_t>(s->ptr[-1]);
        }
    }
    msvc6::String_Destroy(s, nullptr);
    s->ptr = nullptr;
    return text;
}

RegistryRun RunRegistry(ConfigFn fn, const ConfigStart& start) {
    RegistryRun run;
    std::vector<std::uint8_t> buffer = start.bytes;
    auto* config = reinterpret_cast<GameConfig*>(buffer.data());
    SetText(&config->serial, start.serial);
    SetText(&config->player_name, start.playerName);
    SetText(&config->font_name, start.fontName);
    S3RE_CALL(kIntVectorConstruct, watcom::VectorConstructor_414410)(
        reinterpret_cast<watcom::VectorBase*>(config->campaign_ids), nullptr, 10, 5);
    auto* ids = reinterpret_cast<watcom::VectorBase*>(config->campaign_ids);
    ids->vtable = vtables::kWCValSortedVector_int;
    for (const std::int32_t id : start.ids) {
        S3RE_CALL(kSetCampaignId, GameConfig_SetCampaignId)(config, nullptr, id, 1);
    }
    config->campaign_ids_changed = start.bytes[offsetof(GameConfig, campaign_ids_changed)];
    auto* servers = reinterpret_cast<watcom::VectorBase*>(config->object3c);
    if (g_tested == kReadSettings) {
        // An empty vector of strings with a random growth step; the group set.
        static const std::uint32_t kGrowth[] = {0, 1, 4, 24};
        servers->vtable = vtables::kWCValOrderedVector_String;
        servers->data = 0;
        servers->capacity = 0;
        servers->filled = 0;
        servers->grow = kGrowth[start.bytes[0x3c] % 4];
        g_gfxGroupSet = start.bytes[0x3d] % 6;
    }

    g_log = &run.log;
    g_callIndex = 0;
    {
        test::CalleeStubs stubs;
        InstallRegistryStubs(stubs);
        const std::uint32_t userNameStub = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&UserNameStub));
        if (g_tested == kReadSettings) {
            test::PatchBytes(g_importGetUserNameA.address(), &userNameStub, 4);
        }
        ScrubStack();
        run.threw = RunGuarded(fn, config, &run.eax);
        if (g_tested == kReadSettings) {
            test::UnpatchBytes(g_importGetUserNameA.address());
        }
    }
    g_log = nullptr;
    if (g_tested == kReadSettings) {
        const auto* entries = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(servers->data));
        for (std::uint32_t i = 0; entries != nullptr && i < servers->length && i < servers->capacity; ++i) {
            run.servers.push_back(entries[i].ptr != nullptr ? std::string(entries[i].ptr, entries[i].len)
                                                           : std::string("<null>"));
        }
        run.servers.push_back(Hex(servers->capacity) + " " + Hex(static_cast<std::uint32_t>(servers->filled)) + " " +
                              Hex(servers->length));
        S3RE_CALL(kStringVectorResize, watcom::StringVector_Resize)(reinterpret_cast<watcom::PtrVector*>(servers),
                                                                    nullptr, 0);
        servers->data = 0;
        run.groupSet = g_gfxGroupSet;
    }

    run.serial = TakeText(&config->serial, &run.count);
    run.playerName = TakeText(&config->player_name);
    run.fontName = TakeText(&config->font_name);
    run.idFields = {ids->capacity, static_cast<std::uint32_t>(ids->filled), ids->length, ids->grow};
    const auto* data = reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(ids->data));
    for (std::uint32_t i = 0; data != nullptr && i < ids->length && i < ids->capacity; ++i) {
        run.idFields.push_back(static_cast<std::uint32_t>(data[i]));
    }
    ids->vtable = vtables::kWCSortedVectorBase_int;
    S3RE_CALL(kIntVectorDestruct, watcom::VectorDestructor_4145f0)(ids, nullptr);
    ids->data = 0;
    run.config = buffer;
    return run;
}

std::string RandomText(test::Rng& rng, std::uint32_t length) {
    std::string text;
    for (std::uint32_t k = 0; k < length; ++k) {
        text.push_back(static_cast<char>(1 + rng.Below(255)));
    }
    return text;
}

int CompareRegistry(test::Context& ctx, ConfigFn original, ConfigFn candidate, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        ConfigStart start;
        start.bytes.resize(sizeof(GameConfig));
        ctx.rng().Fill(start.bytes.data(), start.bytes.size());
        start.bytes[offsetof(GameConfig, serial_unencoded)] = static_cast<std::uint8_t>(ctx.rng().Below(3));
        start.bytes[offsetof(GameConfig, has_mission_cd)] = static_cast<std::uint8_t>(ctx.rng().Chance(1, 2) ? 0 : 1);
        if (ctx.rng().Chance(1, 4)) {
            start.bytes[offsetof(GameConfig, campaign_ids_changed)] = 0;
        }
        start.serial = RandomText(ctx.rng(), ctx.rng().Chance(1, 2) ? 24 : ctx.rng().Below(40));
        start.playerName = RandomText(ctx.rng(), ctx.rng().Below(20));
        start.fontName = RandomText(ctx.rng(), ctx.rng().Below(20));
        const std::uint32_t idCount = ctx.rng().Below(12);
        for (std::uint32_t k = 0; k < idCount; ++k) {
            start.ids.push_back(static_cast<std::int32_t>(ctx.rng().Below(110)) - 5);
        }
        g_case = {};
        g_case.seed = ctx.rng().Next32();
        if (ctx.rng().Chance(2, 3)) {
            // WriteCampaigns makes about 100 rand calls before its second try block.
            g_case.throwAt = 1 + ctx.rng().Below(g_tested == kWriteCampaigns ? 240 : g_tested == kReadSettings ? 110 : 24);
            g_case.throwInfo = ctx.rng().Chance(7, 8) ? throw_info::kCHResultPointer : throw_info::kCTimeoutPointer;
        }
        const RegistryRun expected = RunRegistry(original, start);
        const RegistryRun actual = RunRegistry(candidate, start);
        bool same = S3RE_EXPECT(expected.log == actual.log);
        same = S3RE_EXPECT_EQ(expected.threw, actual.threw) && same;
        same = S3RE_EXPECT(expected.config == actual.config) && same;
        same = S3RE_EXPECT(expected.serial == actual.serial) && same;
        same = S3RE_EXPECT_EQ(expected.count, actual.count) && same;
        same = S3RE_EXPECT(expected.playerName == actual.playerName) && same;
        same = S3RE_EXPECT(expected.fontName == actual.fontName) && same;
        same = S3RE_EXPECT(expected.idFields == actual.idFields) && same;
        same = S3RE_EXPECT(expected.servers == actual.servers) && same;
        same = S3RE_EXPECT_EQ(expected.groupSet, actual.groupSet) && same;
        if (!expected.threw) {
            same = S3RE_EXPECT_EQ(expected.eax, actual.eax) && same;
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: throw at %u, %zu / %zu calls", i,
                     static_cast<unsigned>(g_case.throwAt), expected.log.size(), actual.log.size());
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: drops the serial's last character when a seed was found.
std::uint32_t __fastcall WrongSerialReadShortText(GameConfig* self, void* edx) {
    const std::uint32_t result = GameConfig_ReadSerial(self, edx);
    if (self->serial_unencoded == 0 && self->serial.len > 0) {
        msvc6::String_Erase(&self->serial, nullptr, self->serial.len - 1, 1);
    }
    return result;
}

// Wrong: keeps serial_unencoded after writing.
std::uint32_t __fastcall WrongSerialWriteKeepsFlag(GameConfig* self, void* edx) {
    const std::uint8_t flag = self->serial_unencoded;
    const std::uint32_t result = GameConfig_WriteSerial(self, edx);
    self->serial_unencoded = flag;
    return result;
}

// Wrong: leaves campaign_ids_changed as it was.
std::uint32_t __fastcall WrongCampaignsKeepFlag(GameConfig* self, void* edx) {
    const std::uint8_t flag = self->campaign_ids_changed;
    const std::uint32_t result = GameConfig_ReadCampaigns(self, edx);
    self->campaign_ids_changed = flag;
    return result;
}

// Wrong: leaves campaign_ids_changed set after writing.
std::uint32_t __fastcall WrongWriteCampaignsKeepFlag(GameConfig* self, void* edx) {
    const std::uint8_t flag = self->campaign_ids_changed;
    const std::uint32_t result = GameConfig_WriteCampaigns(self, edx);
    self->campaign_ids_changed = flag;
    return result;
}

// Wrong: the font size stored as the banner id too.
std::uint32_t __fastcall WrongSettingsBanner(GameConfig* self, void* edx) {
    const std::uint32_t banner = self->banner_ids[0];
    self->banner_ids[0] = self->font_size;
    const std::uint32_t result = GameConfig_WriteSettings(self, edx);
    self->banner_ids[0] = banner;
    return result;
}

// Wrong: the second CDAudio flag (+0x5f) taken as != 0 instead of > 1.
std::uint32_t __fastcall WrongReadSettingsCdAudio(GameConfig* self, void* edx) {
    const std::uint32_t result = GameConfig_ReadSettings(self, edx);
    if (self->bytes58[6] != 0) {
        self->bytes58[7] = 1;
    }
    return result;
}

}  // namespace

S3RE_TEST(GameConfigReadSettings_MatchesOriginal) {
    const std::uint32_t groupSet = g_gfxGroupSet;
    g_tested = kReadSettings;
    CompareRegistry(ctx, Original_GameConfig_ReadSettings, &GameConfig_ReadSettings, 1000);
    g_tested = 0;
    g_gfxGroupSet = groupSet;
}

S3RE_TEST(GameConfigReadSettings_ComparisonDetectsWrongImplementation) {
    const std::uint32_t groupSet = g_gfxGroupSet;
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    g_tested = kReadSettings;
    S3RE_EXPECT(CompareRegistry(probe, Original_GameConfig_ReadSettings, &WrongReadSettingsCdAudio, 200) > 0);
    g_tested = 0;
    g_gfxGroupSet = groupSet;
}

S3RE_TEST(GameConfigReadSerial_MatchesOriginal) {
    CompareRegistry(ctx, Original_GameConfig_ReadSerial, &GameConfig_ReadSerial, 1000);
}

S3RE_TEST(GameConfigReadSerial_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareRegistry(probe, Original_GameConfig_ReadSerial, &WrongSerialReadShortText, 200) > 0);
}

S3RE_TEST(GameConfigWriteSerial_MatchesOriginal) {
    CompareRegistry(ctx, Original_GameConfig_WriteSerial, &GameConfig_WriteSerial, 1000);
}

S3RE_TEST(GameConfigWriteSerial_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareRegistry(probe, Original_GameConfig_WriteSerial, &WrongSerialWriteKeepsFlag, 200) > 0);
}

S3RE_TEST(GameConfigReadCampaigns_MatchesOriginal) {
    CompareRegistry(ctx, Original_GameConfig_ReadCampaigns, &GameConfig_ReadCampaigns, 1000);
}

S3RE_TEST(GameConfigReadCampaigns_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareRegistry(probe, Original_GameConfig_ReadCampaigns, &WrongCampaignsKeepFlag, 200) > 0);
}

S3RE_TEST(GameConfigWriteSettings_MatchesOriginal) {
    CompareRegistry(ctx, Original_GameConfig_WriteSettings, &GameConfig_WriteSettings, 1000);
}

S3RE_TEST(GameConfigWriteSettings_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareRegistry(probe, Original_GameConfig_WriteSettings, &WrongSettingsBanner, 200) > 0);
}

S3RE_TEST(GameConfigWriteCampaigns_MatchesOriginal) {
    g_tested = kWriteCampaigns;
    CompareRegistry(ctx, Original_GameConfig_WriteCampaigns, &GameConfig_WriteCampaigns, 1000);
    g_tested = 0;
}

S3RE_TEST(GameConfigWriteCampaigns_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    g_tested = kWriteCampaigns;
    S3RE_EXPECT(CompareRegistry(probe, Original_GameConfig_WriteCampaigns, &WrongWriteCampaignsKeepFlag, 200) > 0);
    g_tested = 0;
}

}  // namespace s3re::game::config_registry

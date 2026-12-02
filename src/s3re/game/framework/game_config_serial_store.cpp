// Reading and writing the configuration's serial number in the registry
// (g_config 0x7a7af0, struct GameConfig in game/globals.h; Dirk\ConsoleInit.cpp).
//
// The serial is kept in two places: the text under the settings key
// HKLM\<g_settingsKeyPath>, value g_serialValueName, and a dword "Seed"
// under HKCR\<g_clsidKeyPath>. The stored text is the serial four times
// over, each byte xor-ed with the low byte of a keystream (start: the seed,
// then seed * 0xFED42531 per byte, wrapping).
//
// GameConfig::ReadSerial (0x0040fb40): () -> EAX of ~CRegistryKey (0).
//   Thiscall. A CRegistryKey on the stack (ctor 0x616430), the text `raw`
//   (empty), seed = rand() (0x61f802). Try block 1 (catch Win32::CHResult*:
//   delete it, go on): Open(HKLM, settings key, KEY_ALL_ACCESS); when
//   ValueExists(serial value name): raw = QueryString(name) (the name as a
//   std::string built through two temporaries). Close. Try block 2 (the
//   same catch): Open(HKCR, CLSID key); when ValueExists("Seed"): found =
//   1, seed = QueryDword("Seed"). Close. Then without a found seed: serial
//   = raw, serial_unencoded = 1; with one: each byte of raw is "decoded"
//   in place (both operator[]s inlined, each _Freeze 0x414490) and serial
//   = raw.substr(0, length / 4). Then raw is destroyed (inlined erase, then
//   _Tidy) and the key (0x616490).
//   **S3.EXE's GOG patch**: the decoding's `xor dl, cl` at 0x40fe72 is two
//   nops (S3_multi.EXE has it), so the bytes are copied onto themselves
//   unchanged and the keystream is computed but unused; ours copies them
//   unchanged as S3.EXE does.
//   The catch blocks: the try block's temporary name string is destroyed
//   (0x401b60) when the throw came from QueryString / QueryDword (the
//   original's unwind map), then the exception is deleted (slot 0 with 1).
//   The code from 0x40fdec on (an inventory row of its own; Ghidra took the
//   second catch's continuation for a function start) is part of this
//   function.
//
// GameConfig::WriteSerial (0x0040ff70): () -> EAX of ~CRegistryKey (0).
//   Thiscall. quad = serial + serial + serial + serial (operator+ 0x4077f0
//   three times, then a copy 0x4078a0, the three temporaries erased
//   0x407b10 and freed). When serial_unencoded: seed = rand(); each byte
//   of quad xor-ed with the keystream (operator[] 0x4142d0 twice per byte:
//   destination first, then source); Create(HKLM, settings key, 0, 0,
//   KEY_ALL_ACCESS, 0, 0) (0x6164a0), SetString(name, copy of quad by value
//   (0x408cc0), 0) (0x617eb0), Close; Create(HKCR, CLSID key, ...),
//   SetDword("Seed", seed) (0x618000), Close; serial_unencoded = 0, +0x188
//   = 1 (so that 0x410910 writes the CLSID key's campaign data again).
//   Then quad erased (0x407b10) and freed, the key destroyed. No try
//   blocks: a registry error passes on to the caller.
//
// Callers: ReadSerial from the registry reader App_sub_40d700, WriteSerial
// from App_sub_40f4a0 (the registry writer). Were App_sub_40fb40 /
// App_sub_40fdec / App_sub_40ff70.
//
// An exception passing through to the caller destroys the live strings and
// the key (__finally blocks in place of the original's unwind maps; the
// key's destructor closes it, which the tests see).

#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uintptr_t kKeyConstruct = 0x00616430;   // Win32::CRegistryKey::CRegistryKey (verified)
constexpr std::uintptr_t kKeyDestroy = 0x00616490;     // ~CRegistryKey (verified)
constexpr std::uintptr_t kKeyCreate = 0x006164a0;      // CRegistryKey::Create (verified)
constexpr std::uintptr_t kKeyOpen = 0x00616900;        // CRegistryKey::Open (verified)
constexpr std::uintptr_t kKeyClose = 0x00616b20;       // CRegistryKey::Close (verified)
constexpr std::uintptr_t kKeyValueExists = 0x00618030; // CRegistryKey::ValueExists (verified)
constexpr std::uintptr_t kKeyQueryString = 0x00617a40; // CRegistryKey::QueryString (verified)
constexpr std::uintptr_t kKeyQueryDword = 0x00617c40;  // CRegistryKey::QueryDword (verified)
constexpr std::uintptr_t kKeySetString = 0x00617eb0;   // CRegistryKey::SetString (verified)
constexpr std::uintptr_t kKeySetDword = 0x00618000;    // CRegistryKey::SetDword (verified)
constexpr std::uintptr_t kRand = 0x0061f802;           // the CRT's rand (verified)

constexpr std::uint32_t kHkeyClassesRoot = 0x80000000;   // HKEY_CLASSES_ROOT (raw-ok: a handle constant)
constexpr std::uint32_t kHkeyLocalMachine = 0x80000002;  // HKEY_LOCAL_MACHINE (raw-ok: a handle constant)
constexpr std::uint32_t kKeyAllAccess = 0xF003F;         // KEY_ALL_ACCESS (an access mask, raw-ok)
constexpr std::uint32_t kKeystreamMultiplier = 0xFED42531;
constexpr std::uint32_t kSerialCopies = 4;               // the stored text holds the serial four times

// The allocator byte the original takes from an uninitialized byte of its
// frame (never copied into the configuration).
constexpr std::uint8_t kFrameAllocator = 0;

// Win32::CRegistryKey: its vtable and the HKEY (0: none open).
struct RegistryKey {
    std::uint32_t vtable;
    std::uint32_t hkey;
};
static_assert(sizeof(RegistryKey) == 8);

template <typename... Args>
std::uint32_t CallKey(std::uintptr_t address, RegistryKey* key, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(RegistryKey*, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(key, nullptr, static_cast<std::uint32_t>(args)...);
}

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

// The inlined c_str(): the text, or the static empty string.
const char* CStr(const String& s) { return s.ptr != nullptr ? s.ptr : g_stringNullBuffer.get(); }

std::uint32_t Npos() { return g_stringNpos.get(); }

// `std::string name(text)` as the original builds it: empty, then through
// two constructed temporaries.
void MakeName(String* name, const char* text) {
    static constexpr std::uint8_t kAllocator = kFrameAllocator;
    framework::MakeEmpty(name, kFrameAllocator);
    framework::AssignThroughConstructors(name, text, &kAllocator);
}

bool ValueExists(RegistryKey* key, const String& name) {
    return (CallKey(kKeyValueExists, key, Word(CStr(name))) & 0xFF) != 0;
}

// The catch clauses of ReadSerial: Win32::CHResult*.
constexpr char kCHResultPointerName[] = ".PAVCHResult@Win32@@";

int CatchCHResult(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCHResultPointer, kCHResultPointerName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// 0x40fba1..0x40fcbd, try block 1: the stored text. The inner __finally is
// the original's unwind action for the name (0x630a48), run when any
// exception leaves the block (before the catch clause runs, or on the way to
// the caller for other types).
void TryReadText(RegistryKey* key, String* raw) {
    String name{};
    bool nameLive = false;
    void* caught = nullptr;
    __try {
        __try {
            CallKey(kKeyOpen, key, kHkeyLocalMachine, Word(CStr(g_settingsKeyPath.get())), kKeyAllAccess);
            if (ValueExists(key, g_serialValueName.get())) {
                MakeName(&name, CStr(g_serialValueName.get()));
                nameLive = true;
                String value;
                const auto* text =
                    reinterpret_cast<const String*>(CallKey(kKeyQueryString, key, Word(&value), Word(&name)));
                msvc6::String_AssignSubstr(raw, nullptr, text, 0, Npos());
                framework::CallEraseAndFree(&value);
                nameLive = false;
                framework::CallEraseAndFree(&name);
            }
        } __finally {
            if (AbnormalTermination() && nameLive) {
                msvc6::String_Destroy(&name, nullptr);
            }
        }
    } __except (CatchCHResult(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
}

// 0x40fcde..0x40fdec, try block 2: the seed (unwind action 0x630a80 for the
// name, as in try block 1).
void TryReadSeed(RegistryKey* key, bool* found, std::uint32_t* seed) {
    String name{};
    bool nameLive = false;
    void* caught = nullptr;
    __try {
        __try {
            CallKey(kKeyOpen, key, kHkeyClassesRoot, Word(CStr(g_clsidKeyPath.get())), kKeyAllAccess);
            if (ValueExists(key, g_seedValueName.get())) {
                *found = true;
                MakeName(&name, CStr(g_seedValueName.get()));
                nameLive = true;
                *seed = CallKey(kKeyQueryDword, key, Word(&name));
                nameLive = false;
                framework::CallEraseAndFree(&name);
            }
        } __finally {
            if (AbnormalTermination() && nameLive) {
                msvc6::String_Destroy(&name, nullptr);
            }
        }
    } __except (CatchCHResult(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
}

// The inlined operator[] of the decoding loop (0x40fe2a): the buffer + i
// after _Freeze, or the static empty string.
char* DecodeSlot(String* s, std::uint32_t i) {
    if (s->len >= i && s->ptr != nullptr) {
        msvc6::String_Freeze(s, nullptr);
        return s->ptr + i;
    }
    return g_stringNullBuffer.get();
}

}  // namespace

// Purpose: At startup, reads the serial number the game stored in the
// registry (with the seed of its encoding); without a seed the serial is
// taken as it is and marked to be stored encoded later.
std::uint32_t __fastcall GameConfig_ReadSerial(GameConfig* self, void*) {
    RegistryKey key;
    CallKey(kKeyConstruct, &key);
    String raw;
    framework::MakeEmpty(&raw, kFrameAllocator);
    // An exception passing through to the caller destroys raw and the key
    // (the original's unwind map).
    __try {
        bool found = false;
        std::uint32_t seed = static_cast<std::uint32_t>(reinterpret_cast<int(__cdecl*)()>(kRand)());

        TryReadText(&key, &raw);
        CallKey(kKeyClose, &key);  // 0x40fcbd
        TryReadSeed(&key, &found, &seed);
        CallKey(kKeyClose, &key);  // 0x40fdec

        if (!found) {
            msvc6::String_AssignSubstr(&self->serial, nullptr, &raw, 0, Npos());
            self->serial_unencoded = 1;
        } else {
            // 0x40fe21: the decoding loop. S3.EXE copies each byte onto
            // itself (its xor with the keystream's low byte is patched out,
            // see the header); the keystream (seed * 0xFED42531 per byte)
            // has no effect.
            for (std::uint32_t i = 0; i < raw.len; ++i) {
                const char* source = DecodeSlot(&raw, i);
                char* target = DecodeSlot(&raw, i);
                *target = *source;
            }
            String serial;
            framework::MakeEmpty(&serial, kFrameAllocator);
            msvc6::String_AssignSubstr(&serial, nullptr, &raw, 0, raw.len / kSerialCopies);
            msvc6::String_AssignSubstr(&self->serial, nullptr, &serial, 0, Npos());
            framework::CallEraseAndFree(&serial);
        }
        (void)seed;
    } __finally {
        if (AbnormalTermination()) {
            msvc6::String_Destroy(&raw, nullptr);
            CallKey(kKeyDestroy, &key);
        }
    }
    framework::EraseAndFree(&raw);
    return CallKey(kKeyDestroy, &key);
}

using SerialFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx);
S3RE_HOOK(0x0040fb40, GameConfig_ReadSerial, SerialFn, Original_GameConfig_ReadSerial, GameConfig_ReadSerial);

// Purpose: Stores the serial number in the registry, encoded under a new
// random seed, if it was read without one (the registry writer calls it
// when the settings are saved).
std::uint32_t __fastcall GameConfig_WriteSerial(GameConfig* self, void*) {
    RegistryKey key;
    CallKey(kKeyConstruct, &key);
    String twice;
    String thrice;
    String fourTimes;
    msvc6::String_ConcatString(&twice, &self->serial, &self->serial);
    msvc6::String_ConcatString(&thrice, &twice, &self->serial);
    msvc6::String_ConcatString(&fourTimes, &thrice, &self->serial);
    String quad;
    static constexpr std::uint8_t kAllocator = kFrameAllocator;
    msvc6::String_FromSubstr(&quad, nullptr, &fourTimes, 0, 0xFFFFFFFFu, &kAllocator);
    framework::CallEraseAndFree(&fourTimes);
    framework::CallEraseAndFree(&thrice);
    framework::CallEraseAndFree(&twice);

    // A registry error passes through to the caller; on the way the
    // original's unwind map (0x630b6d) destroys the live name, quad and the
    // key.
    String name{};
    bool nameLive = false;
    __try {
        if (self->serial_unencoded != 0) {
            const auto seed = static_cast<std::uint32_t>(reinterpret_cast<int(__cdecl*)()>(kRand)());
            std::uint32_t keystream = seed;
            for (std::uint32_t i = 0; i < quad.len; ++i) {
                char* target = msvc6::String_At(&quad, nullptr, i);
                const char* source = msvc6::String_At(&quad, nullptr, i);
                *target = static_cast<char>(*source ^ static_cast<std::uint8_t>(keystream));
                keystream *= kKeystreamMultiplier;
            }

            CallKey(kKeyCreate, &key, kHkeyLocalMachine, Word(CStr(g_settingsKeyPath.get())), 0, 0, kKeyAllAccess,
                    0, 0);
            MakeName(&name, CStr(g_serialValueName.get()));
            nameLive = true;
            String value;  // the by-value argument; SetString frees it
            msvc6::String_FromSubstrDefault(&value, nullptr, &quad, 0, 0xFFFFFFFFu);
            using SetStringFn = std::uint32_t(__fastcall*)(RegistryKey*, void*, std::uint32_t name, String value,
                                                           std::uint32_t expand);
            reinterpret_cast<SetStringFn>(kKeySetString)(&key, nullptr, Word(&name), value, 0);
            nameLive = false;
            framework::CallEraseAndFree(&name);
            CallKey(kKeyClose, &key);

            CallKey(kKeyCreate, &key, kHkeyClassesRoot, Word(CStr(g_clsidKeyPath.get())), 0, 0, kKeyAllAccess, 0,
                    0);
            MakeName(&name, CStr(g_seedValueName.get()));
            nameLive = true;
            CallKey(kKeySetDword, &key, Word(&name), seed);
            nameLive = false;
            framework::CallEraseAndFree(&name);
            CallKey(kKeyClose, &key);

            self->serial_unencoded = 0;
            self->campaign_ids_changed = 1;
        }
    } __finally {
        if (AbnormalTermination()) {
            if (nameLive) {
                msvc6::String_Destroy(&name, nullptr);
            }
            msvc6::String_Destroy(&quad, nullptr);
            CallKey(kKeyDestroy, &key);
        }
    }
    framework::CallEraseAndFree(&quad);
    return CallKey(kKeyDestroy, &key);
}

S3RE_HOOK(0x0040ff70, GameConfig_WriteSerial, SerialFn, Original_GameConfig_WriteSerial, GameConfig_WriteSerial);

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// On a random configuration (a real serial string) with the registry
// members and rand recording stubs (the key is each function's own local,
// so only the arguments are logged: names and texts by contents). Per case
// one call may throw: a Win32::CHResult* (caught by ReadSerial's try blocks
// when it is inside one) or, rarely, another type (passes through both;
// caught by the test). Stub results come from the case and the call's
// index, so both versions see the same registry as long as they make the
// same calls. Compared: the log, whether it threw, EAX, the configuration's
// bytes and its serial's text.

namespace {

struct SerialTestCase {
    std::uint32_t seed = 0;
    std::uint32_t throwAt = 0;     // the call index that throws (0: none)
    std::uintptr_t throwInfo = 0;  // what it throws
};

SerialTestCase g_serialCase;
std::vector<std::string>* g_serialLog = nullptr;
std::uint32_t g_serialCallIndex = 0;

std::uint32_t SerialHash(std::uint32_t k) {
    std::uint32_t h = g_serialCase.seed ^ (k * 0x9E3779B9u);
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}

void* __fastcall SerialTestDummyDelete(void* self, void*, std::uint32_t) {
    return self;
}

void SerialTestThrow(std::uintptr_t info) {
    using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&SerialTestDummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    reinterpret_cast<ThrowFn>(kCxxThrowException)(&thrown, reinterpret_cast<const void*>(info));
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
std::uint32_t SerialTestCall(const std::string& entry) {
    const std::uint32_t index = ++g_serialCallIndex;
    g_serialLog->push_back(entry);
    if (index == g_serialCase.throwAt) {
        SerialTestThrow(g_serialCase.throwInfo);
    }
    return SerialHash(index);
}

void InstallSerialStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    stubs.Install<3, kKeyOpen>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        SerialTestCall("Open " + Hex(a[0]) + " " + TextOf(a[1]) + " " + Hex(a[2]));
        return 0;
    });
    stubs.Install<7, kKeyCreate>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        SerialTestCall("Create " + Hex(a[0]) + " " + TextOf(a[1]) + " " + Hex(a[2]) + " " + Hex(a[3]) + " " +
                       Hex(a[4]) + " " + Hex(a[5]) + " " + Hex(a[6]));
        return 0;
    });
    stubs.Install<0, kKeyClose>([](CGameData*, std::uint32_t, A) -> std::uint32_t {
        SerialTestCall("Close");
        return 0;
    });
    stubs.Install<1, kKeyValueExists>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        const std::uint32_t h = SerialTestCall("ValueExists " + TextOf(a[0]));
        // Mostly found; sometimes with garbage in the upper bytes of EAX.
        return ((h & 3) != 0 ? 1u : 0u) | (h & 0xFF00);
    });
    stubs.Install<2, kKeyQueryString>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        const std::uint32_t h = SerialTestCall("QueryString " + ContentsOf(a[1]));
        auto* result = reinterpret_cast<String*>(static_cast<std::uintptr_t>(a[0]));
        framework::MakeEmpty(result, 0);
        static constexpr std::uint32_t kLengths[] = {0, 1, 4, 7, 24, 96, 100, 97};
        const std::uint32_t length = ((h >> 8) & 1) != 0 ? kLengths[(h >> 4) % 8] : (h >> 9) % 120;
        std::string text;
        for (std::uint32_t i = 0; i < length; ++i) {
            text.push_back(static_cast<char>(1 + (SerialHash(h + i) % 255)));
        }
        if (!text.empty()) {
            msvc6::String_AssignChars(result, nullptr, text.data(), static_cast<std::uint32_t>(text.size()));
        }
        return a[0];
    });
    stubs.Install<1, kKeyQueryDword>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        return SerialTestCall("QueryDword " + ContentsOf(a[0]));
    });
    stubs.Install<6, kKeySetString>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        // The by-value string (a[1..4]) belongs to the callee: freed here.
        String value{};
        std::memcpy(&value, &a[1], sizeof(value));
        const std::string text = value.ptr != nullptr ? std::string(value.ptr, value.len) : std::string();
        framework::EraseAndFree(&value);
        SerialTestCall("SetString " + ContentsOf(a[0]) + " [" + text + "] " + Hex(a[5]));
        return 0;
    });
    stubs.Install<2, kKeySetDword>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
        SerialTestCall("SetDword " + ContentsOf(a[0]) + " " + Hex(a[1]));
        return 0;
    });
    stubs.Install<0, kRand>([](CGameData*, std::uint32_t, A) -> std::uint32_t {
        return SerialTestCall("rand") & 0x7FFF;
    });
}

struct SerialRun {
    std::vector<std::string> log;
    std::vector<std::uint8_t> config;  // the serial's pointer zeroed
    std::string serial;
    std::uint8_t count = 0;  // the serial buffer's count byte
    std::uint32_t eax = 0;
    bool threw = false;
};

bool RunGuardedSerial(SerialFn fn, GameConfig* config, std::uint32_t* eax) {
    __try {
        *eax = fn(config, nullptr);
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}

SerialRun RunSerial(SerialFn fn, const std::vector<std::uint8_t>& start, const std::string& serial) {
    SerialRun run;
    std::vector<std::uint8_t> buffer = start;
    auto* config = reinterpret_cast<GameConfig*>(buffer.data());
    framework::MakeEmpty(&config->serial, 0);
    if (!serial.empty()) {
        msvc6::String_AssignChars(&config->serial, nullptr, serial.data(), static_cast<std::uint32_t>(serial.size()));
    }
    g_serialLog = &run.log;
    g_serialCallIndex = 0;
    {
        test::CalleeStubs stubs;
        InstallSerialStubs(stubs);
        run.threw = RunGuardedSerial(fn, config, &run.eax);
    }
    g_serialLog = nullptr;
    if (config->serial.ptr != nullptr) {
        run.serial.assign(config->serial.ptr, config->serial.len);
        run.count = static_cast<std::uint8_t>(config->serial.ptr[-1]);
    }
    msvc6::String_Destroy(&config->serial, nullptr);
    config->serial.ptr = nullptr;
    run.config = buffer;
    return run;
}

int CompareSerial(test::Context& ctx, SerialFn original, SerialFn candidate, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        std::vector<std::uint8_t> start(sizeof(GameConfig));
        ctx.rng().Fill(start.data(), start.size());
        start[offsetof(GameConfig, serial_unencoded)] = static_cast<std::uint8_t>(ctx.rng().Below(3));
        std::string serial;
        const std::uint32_t length = ctx.rng().Chance(1, 2) ? 24 : ctx.rng().Below(40);
        for (std::uint32_t k = 0; k < length; ++k) {
            serial.push_back(static_cast<char>(1 + ctx.rng().Below(255)));
        }
        g_serialCase = {};
        g_serialCase.seed = ctx.rng().Next32();
        if (ctx.rng().Chance(2, 3)) {
            g_serialCase.throwAt = 1 + ctx.rng().Below(10);
            g_serialCase.throwInfo =
                ctx.rng().Chance(7, 8) ? throw_info::kCHResultPointer : throw_info::kCTimeoutPointer;
        }
        const SerialRun expected = RunSerial(original, start, serial);
        const SerialRun actual = RunSerial(candidate, start, serial);
        bool same = S3RE_EXPECT(expected.log == actual.log);
        same = S3RE_EXPECT_EQ(expected.threw, actual.threw) && same;
        same = S3RE_EXPECT(expected.config == actual.config) && same;
        same = S3RE_EXPECT(expected.serial == actual.serial) && same;
        same = S3RE_EXPECT_EQ(expected.count, actual.count) && same;
        if (!expected.threw) {
            same = S3RE_EXPECT_EQ(expected.eax, actual.eax) && same;
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: throw at %u, %zu / %zu calls", i,
                     static_cast<unsigned>(g_serialCase.throwAt), expected.log.size(), actual.log.size());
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

}  // namespace

S3RE_TEST(GameConfigReadSerial_MatchesOriginal) {
    CompareSerial(ctx, Original_GameConfig_ReadSerial, &GameConfig_ReadSerial, 1000);
}

S3RE_TEST(GameConfigReadSerial_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareSerial(probe, Original_GameConfig_ReadSerial, &WrongSerialReadShortText, 200) > 0);
}

S3RE_TEST(GameConfigWriteSerial_MatchesOriginal) {
    CompareSerial(ctx, Original_GameConfig_WriteSerial, &GameConfig_WriteSerial, 1000);
}

S3RE_TEST(GameConfigWriteSerial_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareSerial(probe, Original_GameConfig_WriteSerial, &WrongSerialWriteKeepsFlag, 200) > 0);
}

}  // namespace s3re::game

// The configuration's registry code (g_config 0x7a7af0, struct GameConfig in
// game/globals.h; Dirk\ConsoleInit.cpp): the serial number, the campaign
// progress and the settings. Tests: game_config_registry_tests.cpp.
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
// from GameConfig::WriteSettings. Were App_sub_40fb40 / App_sub_40fdec /
// App_sub_40ff70.
//
// The campaign progress: two binary values (REG_BINARY, 54 bytes) under the
// settings key, "Campaigns" (missions 0..47) and "CampaignsPlus" (48..95),
// coded with the keystream of the "Seed" in the CLSID key. Mission m is bit
// (m & 7) of byte (m * 7) % 53.
//
// GameConfig::ReadCampaigns (0x00410370): () -> EAX of ~CRegistryKey.
//   Thiscall. A CRegistryKey on the stack, two 54-byte buffers holding the
//   text 0x69743c ("1234567890..."), their sizes 54, found = 0, seed =
//   rand(). The sorted id vector +0x16c emptied (resize(0) 0x429a00, length
//   0). Try block 1 (catch Win32::CHResult*: delete it, go on, as in
//   ReadSerial): Open(HKLM, settings key); for "Campaigns" and
//   "CampaignsPlus": when ValueExists, QueryValue(name, &type, buffer,
//   &size) (0x617810) and found = 1. Close. Without found: on to the end.
//   Try block 2 (the same catch): Open(HKCR, CLSID key); when
//   ValueExists("Seed"): seed = QueryDword(name) (the name through two
//   assigned temporaries, erased and freed after). Close. Then each value
//   whose type is 3 (REG_BINARY) and size 54: its 53 coded bytes xor-ed
//   with the keystream's second byte (keystream >> 8, then * 0xFED42531;
//   one stream through both values, a skipped value takes none of it; this
//   decoding is not patched in S3.EXE), then every mission bit that is set
//   inserted into the vector at the place its sorted find (slot 3, mode 3)
//   gives (no find on an empty vector): "Campaigns" through insertAt
//   0x428d10 with the mission, "CampaignsPlus" with mission + 48 through the
//   same insertAt inlined (resize 0x429a00 for a full vector); +0x188 = 0
//   after each. The end: when HasMissionCD (0x413bc0), SetCampaignId(id, 1)
//   (0x413f20) for ids 0..23. The key destroyed.
//   The original's `type` variables are uninitialized: a value that is
//   missing (or whose QueryValue throws) leaves stack garbage there, which
//   decodes the buffer's template text only if it happens to be 3; ours
//   start at 0 (docs/todo/known-differences.md).
//
// GameConfig::WriteCampaigns (0x00410910; wip/console-r13, was App_sub_410910
//   with the false starts App_sub_410acd / App_sub_410d65, two catch
//   continuations): () -> EAX of ~CRegistryKey. Thiscall. A CRegistryKey on
//   the stack, two 54-byte buffers holding the template text. Only when
//   campaign_ids_changed (+0x188): try block 1 (catch Win32::CHResult*:
//   delete it, found = 0): Open(HKCR, CLSID key); when ValueExists("Seed"):
//   seed = QueryDword(name) (the name through assign(text, n) and
//   string(that, 0, npos) temporaries; erased 0x407b10 and freed after),
//   found = 1. Close. Without found: +0x188 = 0, done. Otherwise for each
//   value ("Campaigns": ids 0..47, "CampaignsPlus": 48..95) and mission m:
//   byte (m * 7) % 53 = rand(), bit (m & 7) set when the sorted id vector
//   holds the id (its find, slot 3, occurrence 0; none on an empty vector),
//   else cleared; drawn again while the byte is 0; then one more find of
//   the id (result unused). The 53 bytes of both coded with the keystream
//   from the seed (as ReadCampaigns decodes them). Try block 2 (the same
//   catch): Open(HKLM, settings key), SetValue(name, REG_BINARY, buffer,
//   54) (0x617c80) for both. Close, +0x188 = 0. Called by WriteSettings.
//
// GameConfig::WriteSettings (0x0040f4a0): () -> EAX of ~CRegistryKey.
//   Thiscall. Create(HKLM, settings key, 0, 0, KEY_ALL_ACCESS, 0, 0),
//   WriteSerial (0x40ff70), then the values: SetString("Playername", copy
//   of +0x14 by value), SetDword "ClanFlag" (byte +0x24), "WaitVBlank"
//   (byte +0x5c), "Resolution" (+0x70), "Intro" (byte +0x60), "GDIMouse"
//   (byte +0x59), "GameZoneSelection" (+0x68); each name a local string
//   built through two constructed temporaries (the first four after
//   _Tidy(false), the others after string() 0x407880), erased (0x407b10)
//   and freed after the call, the last one destroyed (0x401b60). Then with
//   the name globals themselves: SetDword "FirstLogon" (byte +0x6c),
//   SetString "Font" (string(c_str() of +0x134, npos) 0x401a10 by value),
//   SetDword "FontSize" (+0x144), "BannerId" (+0x148), "BannerSubId"
//   (+0x14c), "Newbie" (byte +0x189). Close, WriteCampaigns 0x410910, the
//   key destroyed. No try blocks. Callers: CConsoleThread::OnExit and
//   GameConfig::SetSerial 0x411bc0 (3 calls). Was App_sub_40f4a0.
//
// An exception passing through to the caller destroys the live strings and
// the key (__finally blocks in place of the original's unwind maps; the
// key's destructor closes it, which the tests see).

#include "game/framework/game_config_registry.h"

#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "watcom/ptr_vector.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::uint32_t __cdecl Crt_rand();  // ../msvc6/crt_random.cpp
}  // namespace s3re::msvc6

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index,
                                            std::uint32_t value);  // ../watcom/vector_insert.cpp
}  // namespace s3re::watcom

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CRegistryKey_ValueExists(framework::CRegistryKey* self, void* /*edx*/,
                                                        std::uint32_t name);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Open(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t parent, std::uint32_t subKey,
                                                 std::uint32_t sam);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_QueryString(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t result,
                                                        std::uint32_t name);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_QueryDword(framework::CRegistryKey* self, void* /*edx*/,
                                                       std::uint32_t name);        // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Construct(void* self, void* /*edx*/);  // framework/framework_small.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Close(framework::CRegistryKey* self, void* /*edx*/);      // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Destroy(void* self, void* /*edx*/);    // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Create(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t parent,
                                                   std::uint32_t subKey, std::uint32_t keyClass, std::uint32_t options,
                                                   std::uint32_t sam, std::uint32_t security,
                                                   std::uint32_t disposition);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_SetDword(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t name,
                                                     std::uint32_t value);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_QueryValue(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t name,
                                                       std::uint32_t type, std::uint32_t data,
                                                       std::uint32_t dataSize);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_SetValue(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t name, std::uint32_t type,
                                                     std::uint32_t data,
                                                     std::uint32_t size);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_SetString(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t name,
                                                      msvc6::String value,
                                                      std::uint32_t expand);      // framework/win32_registry.cpp
void NoOp();                                                                      // ai/ai_constant_slots.cpp
std::uint32_t __fastcall GameConfig_HasMissionCD(const GameConfig* self, void*);  // framework/game_config.cpp
void __fastcall GameConfig_SetCampaignId(GameConfig* self, void*, std::int32_t id,
                                         std::uint32_t add);  // framework/game_config_members.cpp
}  // namespace s3re::game

namespace s3re::game::config_registry {

namespace {

using msvc6::String;

constexpr std::uint32_t kHkeyClassesRoot = 0x80000000;   // HKEY_CLASSES_ROOT (raw-ok: a handle constant)
constexpr std::uint32_t kHkeyLocalMachine = 0x80000002;  // HKEY_LOCAL_MACHINE (raw-ok: a handle constant)
constexpr std::uint32_t kKeyAllAccess = 0xF003F;         // KEY_ALL_ACCESS (an access mask, raw-ok)
constexpr std::uint32_t kKeystreamMultiplier = 0xFED42531;
constexpr std::uint32_t kSerialCopies = 4;               // the stored text holds the serial four times
constexpr std::uint32_t kRegBinary = 3;                  // REG_BINARY
constexpr std::int32_t kPlusMissionBase = 48;            // "CampaignsPlus" holds the missions from 48 on
constexpr std::int32_t kUnlockedMissions = 24;           // with HasMissionCD set, missions 0..23 count as done

constexpr std::uintptr_t kWriteSerial = 0x0040ff70;      // GameConfig::WriteSerial (ours)
constexpr std::uintptr_t kHasMissionCD = 0x00413bc0;          // GameConfig::HasMissionCD (verified)
constexpr std::uintptr_t kSetCampaignId = 0x00413f20;    // GameConfig::SetCampaignId (verified)
constexpr std::uintptr_t kVectorResize = 0x00429a00;     // watcom::PtrVector::resize (verified)
constexpr std::uintptr_t kVectorInsertAt = 0x00428d10;   // watcom::PtrVector::insertAt (verified)
constexpr std::uintptr_t kKeySetValue = 0x00617c80;     // CRegistryKey::SetValue (verified)
constexpr std::uintptr_t kErrorHook = 0x0059f200;        // the Watcom containers' (empty) error hook

// The allocator byte the original takes from an uninitialized byte of its
// frame (never copied into the configuration).
constexpr std::uint8_t kFrameAllocator = 0;

// Win32::CRegistryKey: its vtable and the HKEY (0: none open).
struct RegistryKey {
    std::uint32_t vtable;
    std::uint32_t hkey;
};
static_assert(sizeof(RegistryKey) == 8);

template <typename Target, typename... Args>
std::uint32_t CallKey(Target address, RegistryKey* key, Args... args) {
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
    return (CallKey(S3RE_CALL(kKeyValueExists, Win32_CRegistryKey_ValueExists), key, Word(CStr(name))) & 0xFF) != 0;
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
            CallKey(S3RE_CALL(kKeyOpen, Win32_CRegistryKey_Open), key, kHkeyLocalMachine,
                    Word(CStr(g_settingsKeyPath.get())), kKeyAllAccess);
            if (ValueExists(key, g_serialValueName.get())) {
                MakeName(&name, CStr(g_serialValueName.get()));
                nameLive = true;
                String value;
                const auto* text = reinterpret_cast<const String*>(CallKey(
                    S3RE_CALL(kKeyQueryString, Win32_CRegistryKey_QueryString), key, Word(&value), Word(&name)));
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
            CallKey(S3RE_CALL(kKeyOpen, Win32_CRegistryKey_Open), key, kHkeyClassesRoot,
                    Word(CStr(g_clsidKeyPath.get())), kKeyAllAccess);
            if (ValueExists(key, g_seedValueName.get())) {
                *found = true;
                MakeName(&name, CStr(g_seedValueName.get()));
                nameLive = true;
                *seed = CallKey(S3RE_CALL(kKeyQueryDword, Win32_CRegistryKey_QueryDword), key, Word(&name));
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
    CallKey(S3RE_CALL(kKeyConstruct, Win32_CRegistryKey_Construct), &key);
    String raw;
    framework::MakeEmpty(&raw, kFrameAllocator);
    // An exception passing through to the caller destroys raw and the key
    // (the original's unwind map).
    __try {
        bool found = false;
        std::uint32_t seed = static_cast<std::uint32_t>(S3RE_CALL_AS(kRand, msvc6::Crt_rand, int(__cdecl*)())());

        TryReadText(&key, &raw);
        CallKey(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), &key);  // 0x40fcbd
        TryReadSeed(&key, &found, &seed);
        CallKey(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), &key);  // 0x40fdec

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
            CallKey(S3RE_CALL(kKeyDestroy, Win32_CRegistryKey_Destroy), &key);
        }
    }
    framework::EraseAndFree(&raw);
    return CallKey(S3RE_CALL(kKeyDestroy, Win32_CRegistryKey_Destroy), &key);
}

S3RE_HOOK(0x0040fb40, GameConfig_ReadSerial, ConfigFn, Original_GameConfig_ReadSerial, GameConfig_ReadSerial);

// Purpose: Stores the serial number in the registry, encoded under a new
// random seed, if it was read without one (the registry writer calls it
// when the settings are saved).
std::uint32_t __fastcall GameConfig_WriteSerial(GameConfig* self, void*) {
    RegistryKey key;
    CallKey(S3RE_CALL(kKeyConstruct, Win32_CRegistryKey_Construct), &key);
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
            const auto seed = static_cast<std::uint32_t>(S3RE_CALL_AS(kRand, msvc6::Crt_rand, int(__cdecl*)())());
            std::uint32_t keystream = seed;
            for (std::uint32_t i = 0; i < quad.len; ++i) {
                char* target = msvc6::String_At(&quad, nullptr, i);
                const char* source = msvc6::String_At(&quad, nullptr, i);
                *target = static_cast<char>(*source ^ static_cast<std::uint8_t>(keystream));
                keystream *= kKeystreamMultiplier;
            }

            CallKey(S3RE_CALL(kKeyCreate, Win32_CRegistryKey_Create), &key, kHkeyLocalMachine,
                    Word(CStr(g_settingsKeyPath.get())), 0, 0, kKeyAllAccess, 0, 0);
            MakeName(&name, CStr(g_serialValueName.get()));
            nameLive = true;
            String value;  // the by-value argument; SetString frees it
            msvc6::String_FromSubstrDefault(&value, nullptr, &quad, 0, 0xFFFFFFFFu);
            using SetStringFn = std::uint32_t(__fastcall*)(RegistryKey*, void*, std::uint32_t name, String value,
                                                           std::uint32_t expand);
            S3RE_CALL_AS(kKeySetString, Win32_CRegistryKey_SetString, SetStringFn)(&key, nullptr, Word(&name), value,
                                                                                   0);
            nameLive = false;
            framework::CallEraseAndFree(&name);
            CallKey(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), &key);

            CallKey(S3RE_CALL(kKeyCreate, Win32_CRegistryKey_Create), &key, kHkeyClassesRoot,
                    Word(CStr(g_clsidKeyPath.get())), 0, 0, kKeyAllAccess, 0, 0);
            MakeName(&name, CStr(g_seedValueName.get()));
            nameLive = true;
            CallKey(S3RE_CALL(kKeySetDword, Win32_CRegistryKey_SetDword), &key, Word(&name), seed);
            nameLive = false;
            framework::CallEraseAndFree(&name);
            CallKey(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), &key);

            self->serial_unencoded = 0;
            self->campaign_ids_changed = 1;
        }
    } __finally {
        if (AbnormalTermination()) {
            if (nameLive) {
                msvc6::String_Destroy(&name, nullptr);
            }
            msvc6::String_Destroy(&quad, nullptr);
            CallKey(S3RE_CALL(kKeyDestroy, Win32_CRegistryKey_Destroy), &key);
        }
    }
    framework::CallEraseAndFree(&quad);
    return CallKey(S3RE_CALL(kKeyDestroy, Win32_CRegistryKey_Destroy), &key);
}

S3RE_HOOK(0x0040ff70, GameConfig_WriteSerial, ConfigFn, Original_GameConfig_WriteSerial, GameConfig_WriteSerial);

namespace {

// One binary value of the campaign progress and what QueryValue reports.
struct CampaignValue {
    std::uint32_t type;
    std::uint32_t size;
    std::uint8_t bytes[kCampaignBufferBytes];
};

// 0x4103fd..0x4104ac, try block 1 of ReadCampaigns: both binary values.
void TryReadCampaignValues(RegistryKey* key, CampaignValue* campaigns, CampaignValue* plus, bool* found) {
    void* caught = nullptr;
    __try {
        CallKey(S3RE_CALL(kKeyOpen, Win32_CRegistryKey_Open), key, kHkeyLocalMachine,
                Word(CStr(g_settingsKeyPath.get())), kKeyAllAccess);
        if (ValueExists(key, g_campaignsValueName.get())) {
            CallKey(S3RE_CALL(kKeyQueryValue, Win32_CRegistryKey_QueryValue), key,
                    Word(CStr(g_campaignsValueName.get())), Word(&campaigns->type), Word(campaigns->bytes),
                    Word(&campaigns->size));
            *found = true;
        }
        if (ValueExists(key, g_campaignsPlusValueName.get())) {
            CallKey(S3RE_CALL(kKeyQueryValue, Win32_CRegistryKey_QueryValue), key,
                    Word(CStr(g_campaignsPlusValueName.get())), Word(&plus->type), Word(plus->bytes),
                    Word(&plus->size));
            *found = true;
        }
    } __except (CatchCHResult(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
}

// 0x4104c6..0x41068e, try block 2 of ReadCampaigns: the seed (the name's
// unwind action 0x630ba0 while QueryDword runs).
void TryReadCampaignSeed(RegistryKey* key, std::uint32_t* seed) {
    String name{};
    bool nameLive = false;
    void* caught = nullptr;
    __try {
        __try {
            CallKey(S3RE_CALL(kKeyOpen, Win32_CRegistryKey_Open), key, kHkeyClassesRoot,
                    Word(CStr(g_clsidKeyPath.get())), kKeyAllAccess);
            if (ValueExists(key, g_seedValueName.get())) {
                framework::MakeEmpty(&name, kFrameAllocator);
                nameLive = true;
                framework::AssignThroughAssigns(&name, CStr(g_seedValueName.get()), kFrameAllocator);
                *seed = CallKey(S3RE_CALL(kKeyQueryDword, Win32_CRegistryKey_QueryDword), key, Word(&name));
                nameLive = false;
                framework::EraseAndFree(&name);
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

bool IsCampaignValue(const CampaignValue& value) {
    return value.type == kRegBinary && value.size == kCampaignBufferBytes;
}

// 0x4106ba: the coded bytes xor-ed with the keystream's second byte; returns
// the keystream after them.
std::uint32_t DecodeCampaignValue(CampaignValue* value, std::uint32_t keystream) {
    for (std::uint32_t i = 0; i < kCampaignCodedBytes; ++i) {
        value->bytes[i] = static_cast<std::uint8_t>(value->bytes[i] ^ static_cast<std::uint8_t>(keystream >> 8));
        keystream *= kKeystreamMultiplier;
    }
    return keystream;
}

// Mission m is bit (m & 7) of byte (m * 7) % 53.
bool MissionDone(const CampaignValue& value, std::int32_t mission) {
    const std::int32_t byte = (mission * 7) % static_cast<std::int32_t>(kCampaignCodedBytes);
    return (value.bytes[byte] & (1 << (mission & 7))) != 0;
}

watcom::VectorBase* CampaignIds(GameConfig* self) {
    return reinterpret_cast<watcom::VectorBase*>(self->campaign_ids);
}

// The sorted vector's virtual find (slot 3) in its insert-position mode.
constexpr std::uint32_t kFindSlot = 3;
constexpr std::int32_t kFindInsertPosition = 3;

std::int32_t InsertPosition(watcom::VectorBase* ids, const std::int32_t* value) {
    std::int32_t index = 0;
    if (ids->length != 0) {
        using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, const std::int32_t* value,
                                                  std::int32_t occurrence, std::int32_t* index);
        const auto* vtable = reinterpret_cast<const std::uintptr_t*>(static_cast<std::uintptr_t>(ids->vtable));
        reinterpret_cast<FindFn>(vtable[kFindSlot])(ids, nullptr, value, kFindInsertPosition, &index);
    }
    return index;
}

void CallErrorHook(watcom::VectorBase* ids) {
    S3RE_CALL_AS(kErrorHook, NoOp, void(__fastcall*)(void*, void*))(ids, nullptr);
}

// 0x4107f7..0x41089a: WCValOrderedVector<int>::insertAt inlined (as 0x428d10,
// but growing through resize 0x429a00).
void InsertAtInlined(watcom::VectorBase* ids, std::int32_t index, std::int32_t value) {
    if (index > static_cast<std::int32_t>(ids->length)) {
        CallErrorHook(ids);
        index = static_cast<std::int32_t>(ids->length);
    } else if (index < 0) {
        CallErrorHook(ids);
        index = 0;
    }
    if (ids->length == ids->capacity) {
        CallErrorHook(ids);
        if (ids->grow == 0) {
            return;
        }
        const std::uint32_t capacity = ids->capacity + ids->grow;
        using ResizeFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t count);
        if (S3RE_CALL_AS(kVectorResize, watcom::PtrVector_Resize, ResizeFn)(ids, nullptr, capacity) == 0) {
            return;
        }
        if (ids->length > capacity) {
            ids->length = capacity;
        }
    }
    const std::uintptr_t data = ids->data;
    const std::int32_t length = static_cast<std::int32_t>(ids->length);
    auto slot = [data](std::int32_t i) { return reinterpret_cast<std::int32_t*>(data + 4 * i); };
    if (index == length) {
        if (slot(index) != nullptr) {
            *slot(index) = value;
        }
    } else {
        if (slot(length) != nullptr) {
            *slot(length) = *slot(length - 1);
        }
        for (std::int32_t i = length - 2; i >= index; --i) {
            *slot(i + 1) = *slot(i);
        }
        *slot(index) = value;
    }
    ids->length += 1;
    ids->filled += 1;
}

}  // namespace

// Purpose: At startup, reads which campaign missions were won from the
// registry (two coded bit sets) into the configuration's sorted id list.
std::uint32_t __fastcall GameConfig_ReadCampaigns(GameConfig* self, void*) {
    RegistryKey key;
    CallKey(S3RE_CALL(kKeyConstruct, Win32_CRegistryKey_Construct), &key);
    __try {
        CampaignValue campaigns{};
        CampaignValue plus{};
        std::memcpy(campaigns.bytes, texts::kCampaignBufferTemplate.c_str(), kCampaignBufferBytes);
        std::memcpy(plus.bytes, texts::kCampaignBufferTemplate.c_str(), kCampaignBufferBytes);
        campaigns.size = kCampaignBufferBytes;
        plus.size = kCampaignBufferBytes;
        bool found = false;
        std::uint32_t seed = static_cast<std::uint32_t>(S3RE_CALL_AS(kRand, msvc6::Crt_rand, int(__cdecl*)())());

        watcom::VectorBase* ids = CampaignIds(self);
        using ResizeFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t count);
        S3RE_CALL_AS(kVectorResize, watcom::PtrVector_Resize, ResizeFn)(ids, nullptr, 0);
        ids->length = 0;

        TryReadCampaignValues(&key, &campaigns, &plus, &found);
        CallKey(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), &key);  // 0x4104ac
        if (found) {
            TryReadCampaignSeed(&key, &seed);
            CallKey(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), &key);  // 0x41068e

            std::uint32_t keystream = seed;
            if (IsCampaignValue(campaigns)) {
                keystream = DecodeCampaignValue(&campaigns, keystream);
                for (std::int32_t mission = 0; mission < static_cast<std::int32_t>(kMissionsPerValue); ++mission) {
                    if (MissionDone(campaigns, mission)) {
                        const std::int32_t index = InsertPosition(ids, &mission);
                        using InsertAtFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::int32_t index,
                                                                      const std::int32_t* value);
                        S3RE_CALL_AS(kVectorInsertAt, watcom::WordVectorInsertAt, InsertAtFn)(ids, nullptr, index,
                                                                                              &mission);
                    }
                }
                self->campaign_ids_changed = 0;
            }
            if (IsCampaignValue(plus)) {
                DecodeCampaignValue(&plus, keystream);
                for (std::int32_t mission = 0; mission < static_cast<std::int32_t>(kMissionsPerValue); ++mission) {
                    if (MissionDone(plus, mission)) {
                        const std::int32_t id = mission + kPlusMissionBase;
                        InsertAtInlined(ids, InsertPosition(ids, &id), id);
                    }
                }
                self->campaign_ids_changed = 0;
            }
        }

        // 0x4108bc
        using HasMissionCDFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx);
        if ((S3RE_CALL_AS(kHasMissionCD, GameConfig_HasMissionCD, HasMissionCDFn)(self, nullptr) & 0xFF) != 0) {
            using SetIdFn = void(__fastcall*)(GameConfig* self, void* edx, std::int32_t id, std::uint32_t add);
            for (std::int32_t id = 0; id < kUnlockedMissions; ++id) {
                S3RE_CALL_AS(kSetCampaignId, GameConfig_SetCampaignId, SetIdFn)(self, nullptr, id, 1);
            }
        }
    } __finally {
        if (AbnormalTermination()) {
            CallKey(S3RE_CALL(kKeyDestroy, Win32_CRegistryKey_Destroy), &key);
        }
    }
    return CallKey(S3RE_CALL(kKeyDestroy, Win32_CRegistryKey_Destroy), &key);
}

S3RE_HOOK(0x00410370, GameConfig_ReadCampaigns, ConfigFn, Original_GameConfig_ReadCampaigns,
          GameConfig_ReadCampaigns);

namespace {

// 0x410984..0x410acd, try block 1 of WriteCampaigns: the seed (the name's
// unwind action 0x630be3 while QueryDword runs). False when the value is
// missing or the block threw (the catch continuation 0x410aca clears the
// flag).
bool TryReadWriteSeed(RegistryKey* key, std::uint32_t* seed) {
    bool found = false;
    String name{};
    bool nameLive = false;
    void* caught = nullptr;
    __try {
        __try {
            CallKey(S3RE_CALL(kKeyOpen, Win32_CRegistryKey_Open), key, kHkeyClassesRoot,
                    Word(CStr(g_clsidKeyPath.get())), kKeyAllAccess);
            if (ValueExists(key, g_seedValueName.get())) {
                const char* text = CStr(g_seedValueName.get());
                framework::MakeEmpty(&name, kFrameAllocator);
                nameLive = true;
                // Through two temporaries: assign(text, n) (0x4021c0), then
                // string(that, 0, npos, al) (0x4078a0).
                String fromText;
                framework::MakeEmpty(&fromText, kFrameAllocator);
                msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
                String copy;
                static constexpr std::uint8_t kAllocator = kFrameAllocator;
                msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu, &kAllocator);
                msvc6::String_AssignSubstr(&name, nullptr, &copy, 0, Npos());
                msvc6::String_Tidy(&copy, nullptr, 1);
                msvc6::String_Tidy(&fromText, nullptr, 1);
                *seed = CallKey(S3RE_CALL(kKeyQueryDword, Win32_CRegistryKey_QueryDword), key, Word(&name));
                nameLive = false;
                framework::CallEraseAndFree(&name);
                found = true;
            }
        } __finally {
            if (AbnormalTermination() && nameLive) {
                msvc6::String_Destroy(&name, nullptr);
            }
        }
    } __except (CatchCHResult(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
        found = false;
    }
    return found;
}

// The sorted vector's virtual find (slot 3) of an exact value: nonzero when
// the vector holds it (its index written to *index).
std::uint32_t FindId(watcom::VectorBase* ids, const std::int32_t* value, std::int32_t* index) {
    using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, const std::int32_t* value,
                                              std::int32_t occurrence, std::int32_t* index);
    const auto* vtable = reinterpret_cast<const std::uintptr_t*>(static_cast<std::uintptr_t>(ids->vtable));
    return reinterpret_cast<FindFn>(vtable[kFindSlot])(ids, nullptr, value, 0, index);
}

// 0x410ae5 / 0x410bc5: each mission's byte (m * 7) % 53 gets a random value
// (rand's low byte) whose bit (m & 7) says whether the id (m + base) is in
// the list; a byte that comes out 0 is drawn again. Then the original looks
// the id up once more (its result unused).
void EncodeMissionBits(watcom::VectorBase* ids, CampaignValue* value, std::int32_t base) {
    for (std::int32_t mission = 0; mission < static_cast<std::int32_t>(kMissionsPerValue); ++mission) {
        std::uint8_t& slot = value->bytes[(mission * 7) % static_cast<std::int32_t>(kCampaignCodedBytes)];
        const auto bit = static_cast<std::uint8_t>(1 << (mission & 7));
        std::int32_t id = mission + base;
        std::int32_t index = 0;
        do {
            slot = static_cast<std::uint8_t>(S3RE_CALL_AS(kRand, msvc6::Crt_rand, int(__cdecl*)())());
            index = 0;
            if (ids->length != 0 && FindId(ids, &id, &index) != 0) {
                slot = static_cast<std::uint8_t>(slot | bit);
            } else {
                slot = static_cast<std::uint8_t>(slot & ~bit);
            }
        } while (slot == 0);
        index = 0;
        if (ids->length != 0) {
            FindId(ids, &id, &index);
        }
    }
}

// 0x410ce5..0x410d65, try block 2 of WriteCampaigns: both binary values.
void TryWriteCampaignValues(RegistryKey* key, CampaignValue* campaigns, CampaignValue* plus) {
    void* caught = nullptr;
    __try {
        CallKey(S3RE_CALL(kKeyOpen, Win32_CRegistryKey_Open), key, kHkeyLocalMachine,
                Word(CStr(g_settingsKeyPath.get())), kKeyAllAccess);
        CallKey(S3RE_CALL(kKeySetValue, Win32_CRegistryKey_SetValue), key, Word(CStr(g_campaignsValueName.get())),
                kRegBinary, Word(campaigns->bytes), kCampaignBufferBytes);
        CallKey(S3RE_CALL(kKeySetValue, Win32_CRegistryKey_SetValue), key, Word(CStr(g_campaignsPlusValueName.get())),
                kRegBinary, Word(plus->bytes), kCampaignBufferBytes);
    } __except (CatchCHResult(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
}

}  // namespace

// Purpose: Stores which campaign missions were won in the registry (the two
// coded bit sets ReadCampaigns reads), when the list changed and the seed of
// the coding is there.
std::uint32_t __fastcall GameConfig_WriteCampaigns(GameConfig* self, void*) {
    RegistryKey key;
    CallKey(S3RE_CALL(kKeyConstruct, Win32_CRegistryKey_Construct), &key);
    __try {
        CampaignValue campaigns{};
        CampaignValue plus{};
        std::memcpy(campaigns.bytes, texts::kCampaignBufferTemplate.c_str(), kCampaignBufferBytes);
        std::memcpy(plus.bytes, texts::kCampaignBufferTemplate.c_str(), kCampaignBufferBytes);
        if (self->campaign_ids_changed != 0) {
            std::uint32_t seed = 0;  // (only read when found)
            const bool found = TryReadWriteSeed(&key, &seed);
            CallKey(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), &key);  // 0x410acd
            if (found) {
                watcom::VectorBase* ids = CampaignIds(self);
                EncodeMissionBits(ids, &campaigns, 0);
                EncodeMissionBits(ids, &plus, kPlusMissionBase);
                // 0x410ca2: the same keystream as ReadCampaigns' decoding.
                const std::uint32_t keystream = DecodeCampaignValue(&campaigns, seed);
                DecodeCampaignValue(&plus, keystream);
                TryWriteCampaignValues(&key, &campaigns, &plus);
                CallKey(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), &key);  // 0x410d65
            }
            self->campaign_ids_changed = 0;
        }
    } __finally {
        if (AbnormalTermination()) {
            CallKey(S3RE_CALL(kKeyDestroy, Win32_CRegistryKey_Destroy), &key);
        }
    }
    return CallKey(S3RE_CALL(kKeyDestroy, Win32_CRegistryKey_Destroy), &key);
}

S3RE_HOOK(0x00410910, GameConfig_WriteCampaigns, ConfigFn, Original_GameConfig_WriteCampaigns,
          GameConfig_WriteCampaigns);

namespace {

using SetStringFn = std::uint32_t(__fastcall*)(RegistryKey*, void*, std::uint32_t name, String value,
                                               std::uint32_t expand);

// How WriteSettings starts a value name's local string: _Tidy(false), or the
// default constructor 0x407880.
enum class NameStart { Tidy, Construct };

// One "SetDword(name, value)" of WriteSettings with the name in a local
// string: built through two constructed temporaries, erased (0x407b10) and
// freed after the call, or destroyed (0x401b60) for the last one.
void StoreDword(RegistryKey* key, String* name, bool* nameLive, const String& valueName, std::uint32_t value,
                NameStart start, bool destroy) {
    static constexpr std::uint8_t kAllocator = kFrameAllocator;
    if (start == NameStart::Tidy) {
        framework::MakeEmpty(name, kFrameAllocator);
    } else {
        msvc6::String_Default(name, nullptr, &kAllocator);
    }
    *nameLive = true;
    framework::AssignThroughConstructors(name, CStr(valueName), &kAllocator);
    CallKey(S3RE_CALL(kKeySetDword, Win32_CRegistryKey_SetDword), key, Word(name), value);
    *nameLive = false;
    if (destroy) {
        msvc6::String_Destroy(name, nullptr);
    } else {
        framework::CallEraseAndFree(name);
    }
}

}  // namespace

// Purpose: Stores the settings in the registry (player name, display and
// mouse options, font, lobby banner, ...), with the serial number and the
// campaign progress; called when the program ends and from GameConfig::SetSerial 0x411bc0.
std::uint32_t __fastcall GameConfig_WriteSettings(GameConfig* self, void*) {
    RegistryKey key;
    CallKey(S3RE_CALL(kKeyConstruct, Win32_CRegistryKey_Construct), &key);
    // An exception passing through destroys the live name and the key (the
    // original's unwind map 0x630a08).
    String name{};
    bool nameLive = false;
    __try {
        CallKey(S3RE_CALL(kKeyCreate, Win32_CRegistryKey_Create), &key, kHkeyLocalMachine,
                Word(CStr(g_settingsKeyPath.get())), 0, 0, kKeyAllAccess, 0, 0);
        S3RE_CALL_AS(kWriteSerial, GameConfig_WriteSerial, ConfigFn)(self, nullptr);

        MakeName(&name, CStr(g_playerNameValueName.get()));
        nameLive = true;
        String playerName;  // the by-value argument; SetString frees it
        msvc6::String_FromSubstrDefault(&playerName, nullptr, &self->player_name, 0, 0xFFFFFFFFu);
        S3RE_CALL_AS(kKeySetString, Win32_CRegistryKey_SetString, SetStringFn)(&key, nullptr, Word(&name), playerName,
                                                                               0);
        nameLive = false;
        framework::CallEraseAndFree(&name);

        StoreDword(&key, &name, &nameLive, g_clanFlagValueName.get(), self->clan_flag, NameStart::Tidy, false);
        StoreDword(&key, &name, &nameLive, g_waitVBlankValueName.get(), self->bytes58[4], NameStart::Tidy, false);
        StoreDword(&key, &name, &nameLive, g_resolutionValueName.get(), self->screen_layout, NameStart::Tidy, false);
        StoreDword(&key, &name, &nameLive, g_introValueName.get(), self->unk060[0], NameStart::Construct, false);
        StoreDword(&key, &name, &nameLive, g_gdiMouseValueName.get(), self->bytes58[1], NameStart::Construct, false);
        StoreDword(&key, &name, &nameLive, g_gameZoneSelectionValueName.get(), self->game_zone_selection,
                   NameStart::Construct, true);

        CallKey(S3RE_CALL(kKeySetDword, Win32_CRegistryKey_SetDword), &key, Word(&g_firstLogonValueName.get()),
                self->first_logon);
        String fontName;  // by value as well
        msvc6::String_FromChars(&fontName, nullptr, CStr(self->font_name), 0xFFFFFFFFu);  // c_str() 0x411fc0
        S3RE_CALL_AS(kKeySetString, Win32_CRegistryKey_SetString, SetStringFn)(
            &key, nullptr, Word(&g_fontValueName.get()), fontName, 0);
        CallKey(S3RE_CALL(kKeySetDword, Win32_CRegistryKey_SetDword), &key, Word(&g_fontSizeValueName.get()),
                self->font_size);
        CallKey(S3RE_CALL(kKeySetDword, Win32_CRegistryKey_SetDword), &key, Word(&g_bannerIdValueName.get()),
                self->banner_ids[0]);
        CallKey(S3RE_CALL(kKeySetDword, Win32_CRegistryKey_SetDword), &key, Word(&g_bannerSubIdValueName.get()),
                self->banner_ids[1]);
        CallKey(S3RE_CALL(kKeySetDword, Win32_CRegistryKey_SetDword), &key, Word(&g_newbieValueName.get()),
                self->unk189);
        CallKey(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), &key);
        S3RE_CALL_AS(kWriteCampaigns, GameConfig_WriteCampaigns, ConfigFn)(self, nullptr);
    } __finally {
        if (AbnormalTermination()) {
            if (nameLive) {
                msvc6::String_Destroy(&name, nullptr);
            }
            CallKey(S3RE_CALL(kKeyDestroy, Win32_CRegistryKey_Destroy), &key);
        }
    }
    return CallKey(S3RE_CALL(kKeyDestroy, Win32_CRegistryKey_Destroy), &key);
}

S3RE_HOOK(0x0040f4a0, GameConfig_WriteSettings, ConfigFn, Original_GameConfig_WriteSettings,
          GameConfig_WriteSettings);

}  // namespace s3re::game::config_registry

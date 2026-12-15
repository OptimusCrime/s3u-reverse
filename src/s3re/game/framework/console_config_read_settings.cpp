// GameConfig::ReadSettings (0x0040d700, was App_sub_40d700)
// (Dirk\ConsoleInit.cpp; r20-part1). Tests: game_config_registry_tests.cpp
// (the registry kit of the other registry members).
//
// () thiscall on the configuration (g_config; called once by
// CConsoleThread::OnStart 0x40b4b1) -> EAX of ~CRegistryKey (0x616490).
// The registry counterpart of GameConfig::WriteSettings 0x40f4a0. A
// CRegistryKey on the stack (0x616430), then:
//   1. GetUserNameA into a 1024-byte buffer; on success the player name
//      (+0x14) = that text (string(text) 0x407a50, assign 0x401d60, the
//      temporary freed with _Tidy(true)). (The null check of the buffer's
//      address is dead.)
//   2. Try block 1 (catch Win32::CHResult*: delete it, go on):
//      Open(HKLM, g_settingsKeyPath, KEY_ALL_ACCESS), GameConfig::ReadSerial
//      0x40fb40, then each value that ValueExists reports, read through a
//      name string (_Tidy(false) or string() 0x407880, then the global's
//      text through two constructed temporaries), QueryDword 0x617c40 or
//      QueryString 0x617a40, the name erased (0x407b10) and freed:
//        Playername -> +0x14 (string)       ClanFlag -> +0x24 = v != 0
//        NoAlpha: v != 0 clears +0x5a, +0x5b, +0x5d
//        NoFlip: v != 0 sets +0x5a          SystemBackBuffer: sets +0x5a, +0x5b
//        WaitVBlank -> +0x5c = v != 0       GDIMouse -> +0x59 = v != 0
//        Resolution -> +0x70, then outside 0..2 (signed): 0
//        FogSpeed -> +0x74, then not 1, 3, 7 or 15: 7
//        ScrollMode -> +0x78, then not 0 or 1: 0
//        ScrollSpeed -> +0x7c, then "below 1 and above 10": 5 (never true)
//        BuildHelp -> +0x80, then not 0 or 1: 1
//        SoundFormat -> +0x84, then not 1, 2 or 4: 1
//        CDAudio -> +0x5e = v != 0, and CDAudio again -> +0x5f = v > 1
//          (unsigned; the original reads the same value name twice)
//        Intro -> +0x60 = v != 0
//        VideoFormat -> +0x88, then not 0 or 1: 0
//        MessageLevel -> +0x64, then outside 0..9 (signed): 9
//        GameZoneSelection -> +0x68, then +0x68 &= 0x1ff
//        FirstLogon -> +0x6c = v != 0       Font -> +0x134 (string)
//        FontSize -> +0x144                  BannerId / BannerSubId -> +0x148 / +0x14c
//        Mission -> +0x150 = v != 0; then if +0x150 and g_gfxGroupSet == 0: 2
//        Plus -> +0x158 = v != 0; then if +0x158: g_gfxGroupSet 0 -> 3,
//          and (+0x158 again) 2 -> 4
//        Gold -> +0x159, Tips&Tricks -> +0x15a, Newbie -> +0x189 (v != 0)
//        Language -> +0x154, then 7 -> 0, 9 -> 1, 12 -> 3, 15 -> 4,
//          anything else -> -1
//      and GameConfig::ReadCampaigns 0x410370. From Font on the names start
//      with string() 0x407880 (FontSize again with _Tidy(false)).
//   3. Close; unless GameConfig::IsValidSerial 0x411d10 (+4): +0 = 1 and
//      the serial = "" (one temporary).
//   4. The index servers (+0x3c, a WCValOrderedVector<String>): resize(0)
//      0x40a580, length 0. Try block 2 (catch Win32::CHResult*: resize(0),
//      length 0, delete it): Open(HKLM, g_indexServerKeyPath), and for each
//      of the GetValueCount 0x617320 values (signed count) GetValueInfo
//      0x617350 into a local and insertAt(length, its name) 0x4148a0, the
//      local destroyed (0x616320).
//   5. Close; with no server, insertAt(0, g_defaultIndexServer
//      "siedler3svr.bluebyte.de:3344"). The key destroyed.
// An exception passing through (not a CHResult*) destroys the live name or
// value info and the key (__finally blocks in place of the original's
// unwind map, as in game_config_registry.cpp). The allocator bytes of the
// local strings are uninitialized stack bytes in the original (0 in ours);
// none of them leaves the function (assign does not copy it).

#include "game/framework/game_config_registry.h"

#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "game/call.h"
#include "watcom/ptr_vector.h"

#include <windows.h>

#include <cstdint>
#include <initializer_list>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall StringVector_InsertAt(PtrVector* self, void* /*edx*/, std::int32_t index,
                                               const msvc6::String* value);  // ../watcom/string_vector.cpp
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void* /*edx*/,
                                             std::uint32_t n);  // ../watcom/string_vector.cpp
}  // namespace s3re::watcom

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Win32_CRegistryKey_ValueExists(framework::CRegistryKey* self, void* /*edx*/,
                                                        std::uint32_t name);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_QueryDword(framework::CRegistryKey* self, void* /*edx*/,
                                                       std::uint32_t name);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_QueryString(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t result,
                                                        std::uint32_t name);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Open(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t parent, std::uint32_t subKey,
                                                 std::uint32_t sam);                   // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_GetValueCount(framework::CRegistryKey* self, void* /*edx*/);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_GetValueInfo(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t result,
                                                         std::uint32_t index);         // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryValueInfo_Destroy(void* self, void* /*edx*/);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Close(framework::CRegistryKey* self, void* /*edx*/);          // framework/win32_registry.cpp
std::uint32_t __fastcall GameConfig_IsValidSerial(GameConfig* self, void*,
                                                  const msvc6::String* serial);    // framework/game_config_serial.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Construct(void* self, void* /*edx*/);  // framework/framework_small.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Destroy(void* self, void* /*edx*/);    // framework/win32_registry.cpp
}  // namespace s3re::game

namespace s3re::game::config_registry {

namespace {

using msvc6::String;

constexpr std::uint32_t kHkeyLocalMachine = 0x80000002;  // HKEY_LOCAL_MACHINE (raw-ok: a handle constant)
constexpr std::uint32_t kKeyAllAccess = 0xF003F;         // KEY_ALL_ACCESS (an access mask, raw-ok)
constexpr std::uint32_t kUserNameBytes = 0x400;

constexpr std::uintptr_t kReadSerial = 0x0040fb40;       // GameConfig::ReadSerial (ours)
constexpr std::uintptr_t kReadCampaigns = 0x00410370;    // GameConfig::ReadCampaigns (ours)
constexpr std::uintptr_t kIsValidSerial = 0x00411d10;    // GameConfig::IsValidSerial (ours)
constexpr std::uintptr_t kVectorResize = 0x0040a580;     // WCValVector<String>::resize (ours)
constexpr std::uintptr_t kVectorInsertAt = 0x004148a0;   // WCValOrderedVector<String>::insertAt (ours)
constexpr std::uintptr_t kGetValueCount = 0x00617320;    // CRegistryKey::GetValueCount (ours)
constexpr std::uintptr_t kGetValueInfo = 0x00617350;     // CRegistryKey::GetValueInfo (ours)
constexpr std::uintptr_t kValueInfoDestroy = 0x00616320; // ~CRegistryValueInfo (ours)
constexpr std::uintptr_t kStringDefault = 0x00407880;    // string(alloc) (ours)
constexpr std::uintptr_t kStringFromText = 0x00407a50;   // string(text, alloc) (ours)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;     // assign(x, pos, n) (ours)
constexpr std::uintptr_t kTidy = 0x00402170;             // _Tidy(built) (ours)

// The game's settings.
constexpr std::int32_t kMaxResolution = 2;     // screen layouts 0..2
constexpr std::uint32_t kDefaultFogSpeed = 7;
constexpr std::uint32_t kDefaultScrollSpeed = 5;
constexpr std::int32_t kMinScrollSpeed = 1;
constexpr std::int32_t kMaxScrollSpeed = 10;
constexpr std::uint32_t kDefaultSoundFormat = 1;
constexpr std::int32_t kMaxMessageLevel = 9;
constexpr std::uint32_t kGameZoneMask = 0x1ff;
// g_gfxGroupSet (CGraphicsData::Open's group set) by the add-ons found.
constexpr std::uint32_t kGroupSetMission = 2;
constexpr std::uint32_t kGroupSetPlus = 3;
constexpr std::uint32_t kGroupSetMissionAndPlus = 4;

constexpr std::uint8_t kAllocator = 0;  // uninitialized stack bytes in the original
const std::uint8_t kAllocatorByte = kAllocator;

struct RegistryKey {
    std::uint32_t vtable;
    std::uint32_t hkey;
};
static_assert(sizeof(RegistryKey) == 8);

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

template <typename Target, typename... Args>
std::uint32_t CallThis(Target address, const void* self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

const char* CStr(const String& s) { return msvc6::detail::CStr(&s); }

watcom::VectorBase* IndexServers(GameConfig* self) {
    return reinterpret_cast<watcom::VectorBase*>(self->object3c);
}

// The catch clauses: Win32::CHResult*.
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

bool ValueExists(RegistryKey* key, const String& name) {
    return (CallThis(S3RE_CALL(kKeyValueExists, Win32_CRegistryKey_ValueExists), key, Word(CStr(name))) & 0xFF) != 0;
}

// How a block starts its name string.
enum class NameStart { Tidy, Construct };

void StartName(String* name, NameStart start) {
    if (start == NameStart::Tidy) {
        framework::MakeEmpty(name, kAllocator);
    } else {
        CallThis(S3RE_CALL(kStringDefault, msvc6::String_Default), name, Word(&kAllocatorByte));
    }
}

// One dword value: false if it does not exist. The name is destroyed by
// the __finally when QueryDword throws (the original's unwind action).
bool ReadDword(RegistryKey* key, const String& valueName, NameStart start, std::uint32_t* value) {
    if (!ValueExists(key, valueName)) {
        return false;
    }
    const char* text = CStr(valueName);
    String name{};
    bool nameLive = false;
    __try {
        StartName(&name, start);
        nameLive = true;
        framework::AssignThroughConstructors(&name, text, &kAllocatorByte);
        *value = CallThis(S3RE_CALL(kKeyQueryDword, Win32_CRegistryKey_QueryDword), key, Word(&name));
    } __finally {
        if (AbnormalTermination() && nameLive) {
            msvc6::String_Destroy(&name, nullptr);
        }
    }
    framework::CallEraseAndFree(&name);
    return true;
}

// One string value into `target`.
void ReadString(RegistryKey* key, const String& valueName, NameStart start, String* target) {
    if (!ValueExists(key, valueName)) {
        return;
    }
    const char* text = CStr(valueName);
    String name{};
    bool nameLive = false;
    __try {
        StartName(&name, start);
        nameLive = true;
        framework::AssignThroughConstructors(&name, text, &kAllocatorByte);
        String value;
        const auto* read = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(
            CallThis(S3RE_CALL(kKeyQueryString, Win32_CRegistryKey_QueryString), key, Word(&value), Word(&name))));
        CallThis(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), target, Word(read), 0u, msvc6::detail::Npos());
        framework::CallEraseAndFree(&value);
    } __finally {
        if (AbnormalTermination() && nameLive) {
            msvc6::String_Destroy(&name, nullptr);
        }
    }
    framework::CallEraseAndFree(&name);
}

// A flag value: the byte = v != 0 when the value exists.
void ReadFlag(RegistryKey* key, const String& valueName, NameStart start, std::uint8_t* flag) {
    std::uint32_t value = 0;
    if (ReadDword(key, valueName, start, &value)) {
        *flag = value != 0 ? 1 : 0;
    }
}

void ReadNumber(RegistryKey* key, const String& valueName, NameStart start, std::uint32_t* number) {
    std::uint32_t value = 0;
    if (ReadDword(key, valueName, start, &value)) {
        *number = value;
    }
}

bool IsOneOf(std::uint32_t value, std::initializer_list<std::uint32_t> allowed) {
    for (const std::uint32_t a : allowed) {
        if (value == a) {
            return true;
        }
    }
    return false;
}

// 1. (0x40d731..0x40d7b5)
void ReadUserName(GameConfig* self) {
    char buffer[kUserNameBytes];
    std::uint32_t size = kUserNameBytes;
    if (g_importGetUserNameA.get()(buffer, &size) == 0) {
        return;
    }
    String text;
    CallThis(S3RE_CALL(kStringFromText, msvc6::String_FromText), &text, Word(buffer), Word(&kAllocatorByte));
    CallThis(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), &self->player_name, Word(&text), 0u,
             msvc6::detail::Npos());
    CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), &text, 1u);
}

// 2. (0x40d7b5..0x40f2ff), inside try block 1.
void ReadValues(GameConfig* self, RegistryKey* key) {
    using N = NameStart;
    CallThis(S3RE_CALL(kKeyOpen, Win32_CRegistryKey_Open), key, kHkeyLocalMachine, Word(CStr(g_settingsKeyPath.get())),
             kKeyAllAccess);
    CallThis(S3RE_CALL(kReadSerial, config_registry::GameConfig_ReadSerial), self);
    ReadString(key, g_playerNameValueName.get(), N::Tidy, &self->player_name);
    ReadFlag(key, g_clanFlagValueName.get(), N::Tidy, &self->clan_flag);

    std::uint32_t value = 0;
    if (ReadDword(key, g_noAlphaValueName.get(), N::Tidy, &value) && value != 0) {
        self->bytes58[2] = 0;  // +0x5a
        self->bytes58[3] = 0;  // +0x5b
        self->bytes58[5] = 0;  // +0x5d
    }
    if (ReadDword(key, g_noFlipValueName.get(), N::Tidy, &value) && value != 0) {
        self->bytes58[2] = 1;
    }
    if (ReadDword(key, g_systemBackBufferValueName.get(), N::Tidy, &value) && value != 0) {
        self->bytes58[2] = 1;
        self->bytes58[3] = 1;
    }
    ReadFlag(key, g_waitVBlankValueName.get(), N::Tidy, &self->bytes58[4]);  // +0x5c
    ReadFlag(key, g_gdiMouseValueName.get(), N::Tidy, &self->bytes58[1]);    // +0x59

    ReadNumber(key, g_resolutionValueName.get(), N::Tidy, &self->screen_layout);
    if (static_cast<std::int32_t>(self->screen_layout) < 0 ||
        static_cast<std::int32_t>(self->screen_layout) > kMaxResolution) {
        self->screen_layout = 0;
    }
    std::uint32_t& fogSpeed = self->dwords74[0];  // +0x74
    ReadNumber(key, g_fogSpeedValueName.get(), N::Tidy, &fogSpeed);
    if (!IsOneOf(fogSpeed, {1, 3, 7, 15})) {
        fogSpeed = kDefaultFogSpeed;
    }
    std::uint32_t& scrollMode = self->dwords74[1];  // +0x78
    ReadNumber(key, g_scrollModeValueName.get(), N::Tidy, &scrollMode);
    if (!IsOneOf(scrollMode, {0, 1})) {
        scrollMode = 0;
    }
    std::uint32_t& scrollSpeed = self->dwords74[2];  // +0x7c
    ReadNumber(key, g_scrollSpeedValueName.get(), N::Tidy, &scrollSpeed);
    // The original's range check can never be true (below 1 AND above 10).
    if (static_cast<std::int32_t>(scrollSpeed) < kMinScrollSpeed &&
        static_cast<std::int32_t>(scrollSpeed) > kMaxScrollSpeed) {
        scrollSpeed = kDefaultScrollSpeed;
    }
    std::uint32_t& buildHelp = self->dwords74[3];  // +0x80
    ReadNumber(key, g_buildHelpValueName.get(), N::Tidy, &buildHelp);
    if (!IsOneOf(buildHelp, {0, 1})) {
        buildHelp = 1;
    }
    std::uint32_t& soundFormat = self->dwords74[4];  // +0x84
    ReadNumber(key, g_soundFormatValueName.get(), N::Tidy, &soundFormat);
    if (!IsOneOf(soundFormat, {1, 2, 4})) {
        soundFormat = kDefaultSoundFormat;
    }
    ReadFlag(key, g_cdAudioValueName.get(), N::Tidy, &self->bytes58[6]);  // +0x5e
    // The same value name again (0x40e483): +0x5f = CDAudio > 1.
    if (ReadDword(key, g_cdAudioValueName.get(), N::Tidy, &value)) {
        self->bytes58[7] = value > 1 ? 1 : 0;
    }
    ReadFlag(key, g_introValueName.get(), N::Tidy, &self->unk060[0]);  // +0x60
    std::uint32_t& videoFormat = self->dwords74[5];  // +0x88
    ReadNumber(key, g_videoFormatValueName.get(), N::Tidy, &videoFormat);
    if (!IsOneOf(videoFormat, {0, 1})) {
        videoFormat = 0;
    }
    ReadNumber(key, g_messageLevelValueName.get(), N::Tidy, &self->notification_level);
    if (static_cast<std::int32_t>(self->notification_level) < 0 ||
        static_cast<std::int32_t>(self->notification_level) > kMaxMessageLevel) {
        self->notification_level = kMaxMessageLevel;
    }
    ReadNumber(key, g_gameZoneSelectionValueName.get(), N::Tidy, &self->game_zone_selection);
    self->game_zone_selection &= kGameZoneMask;
    ReadFlag(key, g_firstLogonValueName.get(), N::Tidy, &self->first_logon);
    ReadString(key, g_fontValueName.get(), N::Construct, &self->font_name);
    ReadNumber(key, g_fontSizeValueName.get(), N::Tidy, &self->font_size);
    ReadNumber(key, g_bannerIdValueName.get(), N::Construct, &self->banner_ids[0]);
    ReadNumber(key, g_bannerSubIdValueName.get(), N::Construct, &self->banner_ids[1]);

    ReadFlag(key, g_missionValueName.get(), N::Construct, &self->has_mission_cd);
    if (self->has_mission_cd != 0 && g_gfxGroupSet == 0) {
        g_gfxGroupSet = kGroupSetMission;
    }
    ReadFlag(key, g_plusValueName.get(), N::Construct, &self->has_amazons);  // +0x158
    if (self->has_amazons != 0) {
        if (g_gfxGroupSet == 0) {
            g_gfxGroupSet = kGroupSetPlus;
        }
        if (self->has_amazons != 0 && g_gfxGroupSet == kGroupSetMission) {
            g_gfxGroupSet = kGroupSetMissionAndPlus;
        }
    }
    ReadFlag(key, g_goldValueName.get(), N::Construct, &self->gfx_group61);  // +0x159
    ReadFlag(key, g_tipsAndTricksValueName.get(), N::Construct, &self->byte15a);
    ReadFlag(key, g_newbieValueName.get(), N::Construct, &self->unk189);

    ReadNumber(key, g_languageValueName.get(), N::Construct, &self->dword154);
    // 0x40f2b1: the jump table 0x40f478 over 7..15.
    switch (self->dword154) {
    case 7: self->dword154 = 0; break;
    case 9: self->dword154 = 1; break;
    case 12: self->dword154 = 3; break;
    case 15: self->dword154 = 4; break;
    default: self->dword154 = 0xffffffffu; break;
    }
    CallThis(S3RE_CALL(kReadCampaigns, config_registry::GameConfig_ReadCampaigns), self);
}

// 4. (0x40f39d..0x40f402), inside try block 2.
void ReadIndexServerValues(RegistryKey* key, watcom::VectorBase* servers) {
    CallThis(S3RE_CALL(kKeyOpen, Win32_CRegistryKey_Open), key, kHkeyLocalMachine,
             Word(CStr(g_indexServerKeyPath.get())), kKeyAllAccess);
    const auto count =
        static_cast<std::int32_t>(CallThis(S3RE_CALL(kGetValueCount, Win32_CRegistryKey_GetValueCount), key));
    for (std::int32_t i = 0; i < count; ++i) {
        framework::CRegistryValueInfo info;
        bool infoLive = false;
        __try {
            const auto* got = reinterpret_cast<const framework::CRegistryValueInfo*>(
                static_cast<std::uintptr_t>(CallThis(S3RE_CALL(kGetValueInfo, Win32_CRegistryKey_GetValueInfo), key,
                                                     Word(&info), static_cast<std::uint32_t>(i))));
            infoLive = true;
            CallThis(S3RE_CALL(kVectorInsertAt, watcom::StringVector_InsertAt), servers, servers->length,
                     Word(&got->name));
        } __finally {
            if (AbnormalTermination() && infoLive) {
                CallThis(S3RE_CALL(kValueInfoDestroy, Win32_CRegistryValueInfo_Destroy), &info);
            }
        }
        CallThis(S3RE_CALL(kValueInfoDestroy, Win32_CRegistryValueInfo_Destroy), &info);
    }
}

void ReadIndexServers(GameConfig* self, RegistryKey* key) {
    watcom::VectorBase* servers = IndexServers(self);
    CallThis(S3RE_CALL(kVectorResize, watcom::StringVector_Resize), servers, 0u);
    servers->length = 0;
    void* caught = nullptr;
    __try {
        ReadIndexServerValues(key, servers);
    } __except (CatchCHResult(GetExceptionInformation()->ExceptionRecord, &caught)) {
        CallThis(S3RE_CALL(kVectorResize, watcom::StringVector_Resize), servers, 0u);
        servers->length = 0;
        msvc6::DeleteCaughtException(caught);
    }
}

// The body after the key's construction (an exception passing through
// destroys the key in the caller's __finally).
void ReadAll(GameConfig* self, RegistryKey* key) {
    ReadUserName(self);
    void* caught = nullptr;
    __try {
        ReadValues(self, key);
    } __except (CatchCHResult(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
    CallThis(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), key);

    // 3. (0x40f311..0x40f38d)
    if ((self->IsValidSerial(reinterpret_cast<const msvc6::String*>(&self->serial)) & 0xFF) == 0) {
        self->serial_unencoded = 1;
        String empty;
        CallThis(S3RE_CALL(kStringFromText, msvc6::String_FromText), &empty, Word(texts::kEmpty.c_str()),
                 Word(&kAllocatorByte));
        CallThis(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), &self->serial, Word(&empty), 0u,
                 msvc6::detail::Npos());
        CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), &empty, 1u);
    }

    ReadIndexServers(self, key);
    // 5. (0x40f42b..0x40f455)
    CallThis(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), key);
    watcom::VectorBase* servers = IndexServers(self);
    if (servers->length == 0) {
        CallThis(S3RE_CALL(kVectorInsertAt, watcom::StringVector_InsertAt), servers, servers->length,
                 Word(&g_defaultIndexServer.get()));
    }
}

}  // namespace

// Purpose: At startup, reads the settings the game keeps in the registry
// (player name, graphics and sound options, scroll and fog speeds, the
// installed add-ons, the language, the campaign progress and the lobby's
// index servers), correcting values out of range; an invalid serial is
// cleared and marked to be stored again.
std::uint32_t __fastcall GameConfig_ReadSettings(GameConfig* self, void*) {
    RegistryKey key;
    CallThis(S3RE_CALL(kKeyConstruct, Win32_CRegistryKey_Construct), &key);
    __try {
        ReadAll(self, &key);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kKeyDestroy, Win32_CRegistryKey_Destroy), &key);
        }
    }
    return CallThis(S3RE_CALL(kKeyDestroy, Win32_CRegistryKey_Destroy), &key);
}

// The hook (S3RE_HOOK_ALWAYS, for --lobby-server) is registered in
// tooling/lobby_start.cpp: it runs this function, or the original in
// original mode, and then the tooling.

}  // namespace s3re::game::config_registry

// Menus::priv::CGameLaunchDialog::OnIdle (0x0048e180; Dirk\netdialogs.cpp,
// c1). thiscall with one unused argument (ret 4); EAX = the last
// _Tidy(true) 0x402170 of the local message string (the caller, the list
// view's idle functor, ignores it).
//
// The dialog: the draw thread +0xc0 (ShowMessageBox 0x496d50), the menu
// shared data +0xc4 (its lock; CMenuSharedData), the graphics +0xc8
// (TextAddress 0x5faaa0), the group part +0x38 (ShowChild 0x417090), the
// flag +0xcc (probably "a local game": no net status, see also
// UpdatePlayerList), the controls (vbptr at their +4): the Amazons option
// +0x88c, the start button +0x9a0, the game flag toggle +0xa34; the static
// texts (embedded, CStaticText::SetText 0x41c810 with a string by value):
// status +0xac8, map +0xb0c, start goods +0xb50, objective +0xb94.
// Shared data: +0 an object whose +8 is an event handle, +8 the requested
// net state, +0xc the net state, +0x6c the error code, +0x70 the error
// flag, +0x78 the status text id, +0x15c a byte (a lobby game), +0x164 the
// CLobbyManager.
//
//   a local string `message` (allocator: a frame byte; ours 0), _Tidy(false);
//   CheckLobbyConnection 0x490f30;
//   the Amazons control shown when GameSettings::RandomRaceAmazons 0x437450;
//   unless +0xcc (0x48e212), under the lock:
//     for the host (IsHost 0x4318a0) of a lobby game (shared +0x15c): the
//       toggle shown when CLobbyManager::CanToggleGameFlag 0x455280, the
//       start button when CanStartGame 0x4552c0;
//     the requested state (+8), error flag (+0x70) and code (+0x6c) read;
//     the status text = text shared +0x78 (the inlined string(const char*)
//     idiom: 0x407a50, 0x4078a0, assign 0x401d60; the argument's allocator
//     byte is the error flag);
//   then (0x48e393) with the error flag set: a message box by the code
//     (0x88770136 0x9001b, 3 0x900a9, 5 0x90027, 6 0x900ad, 4 0x9009c,
//     8 0x9012e, 0x887700f0 0x900a8, 0x8877014a 0x900a9, 0x8877003c
//     0x900a6; 0x88770118 none; any other "DirectPlay error: " +
//     CDirectPlayException::ErrorCodeToString 0x5c0430 through `message`),
//     then (0x48ec27) under the lock: the flag cleared, DebugLog "DLG:
//     Error %i %i" (net state, requested state), the net state = the
//     requested one, OnCancel 0x48c550 (the element) when it is below 4,
//     the event pulsed (ThrowWin32Error 0x610de0 on failure) - and done;
//     without the error flag, a requested state below 4 is done too;
//   otherwise (0x48ed37) the labels:
//     map: MapName 0x436a60 compared (0x40a0e0) with "\Random": the
//       random map's "%s %s_%i_%s" (text 0x90032, the map name, the size
//       0x436ff0, the symmetry text from the table by 0x437020) through
//       sprintf 0x61f27e; otherwise text 0x90032 + " " + the map name
//       (0x401a10, 0x401c70, 0x4077f0, the argument by 0x4078a0);
//     start goods (0x412300): text 0x90039 + " " + 0x90043..0x90046
//       (0x437480); any other value asserts "Invalid resourcetype" (line
//       4508, ThrowAssertmentFailed 0x6119b0);
//     objective: text 0x90169 + " " + 0x90140 (ByClan 0x435ab0), 0x9013f
//       (Option2A 0x435aa0), 0x90162 + " (" + NgoTimeout 0x437470 ("%i")
//       + " min)" (GoodsObjective 0x437460), else 0x9013e; the last three
//       build the argument by _Tidy(false) + assign, the last one erases
//       its temporaries inline;
//     UpdatePlayerList 0x48fb30;
//   `message` erased inline and freed (0x402170).
// The temporaries' allocator bytes are frame garbage in the original
// (except the status text's); ours 0. Unwinding (funcinfo of 0x63f5dc) is
// not mirrored: the locals leak when a callee throws (the PulseEvent and
// start goods failures throw on purpose and end the game).

#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kCheckLobbyConnection = 0x00490f30;  // CGameLaunchDialog::CheckLobbyConnection
constexpr std::uintptr_t kUpdatePlayerList = 0x0048fb30;      // CGameLaunchDialog::UpdatePlayerList
constexpr std::uintptr_t kOnCancel = 0x0048c550;              // CGameLaunchDialog::OnCancel(element)
constexpr std::uintptr_t kShowChild = 0x00417090;             // CScreenGroup::ShowChild(show, child)
constexpr std::uintptr_t kStaticSetText = 0x0041c810;         // CStaticText::SetText (string by value)
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;        // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kTextAddress = 0x005faaa0;           // CGraphicsData::TextAddress
constexpr std::uintptr_t kGetLock = 0x004672d0;               // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;         // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;           // Win32::CLock::~CLock
constexpr std::uintptr_t kCanToggleGameFlag = 0x00455280;     // CLobbyManager::CanToggleGameFlag
constexpr std::uintptr_t kCanStartGame = 0x004552c0;          // CLobbyManager::CanStartGame
constexpr std::uintptr_t kIsHost = 0x004318a0;                // GameSettings::IsHost
constexpr std::uintptr_t kRandomRaceAmazons = 0x00437450;     // GameSettings::RandomRaceAmazons
constexpr std::uintptr_t kMapName = 0x00436a60;               // GameSettings::MapName(result)
constexpr std::uintptr_t kRandomMapSize = 0x00436ff0;         // GameSettings::RandomMapSize
constexpr std::uintptr_t kRandomMapSymmetry = 0x00437020;     // GameSettings::RandomMapSymmetry
constexpr std::uintptr_t kStartGoods = 0x00412300;            // GameSettings::StartGoods
constexpr std::uintptr_t kByClan = 0x00435ab0;                // GameSettings::ByClan
constexpr std::uintptr_t kOption2A = 0x00435aa0;              // GameSettings::Option2A
constexpr std::uintptr_t kGoodsObjective = 0x00437460;        // GameSettings::GoodsObjective
constexpr std::uintptr_t kNgoTimeout = 0x00437470;            // GameSettings::NgoTimeout
constexpr std::uintptr_t kErrorCodeToString = 0x005c0430;     // CDirectPlayException::ErrorCodeToString (fastcall)
constexpr std::uintptr_t kDebugLog = 0x00428720;              // DebugLog (cdecl)
constexpr std::uintptr_t kSprintf = 0x0061f27e;               // sprintf (cdecl)
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;       // Win32::ThrowWin32Error (fastcall)
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (fastcall)
constexpr std::uintptr_t kStringTidy = 0x00402170;            // std::string::_Tidy(built)
constexpr std::uintptr_t kStringErase = 0x00407b10;           // std::string::erase(pos, n)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;         // std::string::~string
constexpr std::uintptr_t kStringFromText = 0x00407a50;        // string(const char*, const allocator&)
constexpr std::uintptr_t kStringFromCstr = 0x00401a10;        // string(const char*, n)
constexpr std::uintptr_t kStringSubstr = 0x004078a0;          // string(const string&, pos, n, const allocator&)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;          // std::string::assign(const string&, pos, n)
constexpr std::uintptr_t kCompareText = 0x0040a0e0;           // std::string::compare(const char*)
constexpr std::uintptr_t kConcatChars = 0x00401c70;           // string + const char* (fastcall)
constexpr std::uintptr_t kConcatChars2 = 0x00437480;          // its twin in GameParams.cpp's unit
constexpr std::uintptr_t kConcatString = 0x004077f0;          // string + string (fastcall)
constexpr std::uintptr_t kConcatCharsLeft = 0x00408e50;       // const char* + string (fastcall)

// The dialog.
constexpr std::size_t kGroup = 0x38;
constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kSharedData = 0xc4;
constexpr std::size_t kGraphics = 0xc8;
constexpr std::size_t kLocalGame = 0xcc;  // probably: no net status (UpdatePlayerList shows "Player")
constexpr std::size_t kAmazonsControl = 0x88c;
constexpr std::size_t kStartControl = 0x9a0;
constexpr std::size_t kToggleControl = 0xa34;
constexpr std::size_t kStatusText = 0xac8;
constexpr std::size_t kMapLabel = 0xb0c;
constexpr std::size_t kGoodsLabel = 0xb50;
constexpr std::size_t kObjectiveLabel = 0xb94;

// The shared data (CMenuSharedData).
constexpr std::size_t kSharedEvent = 0x00;  // an object whose +8 is an event handle
constexpr std::size_t kEventHandle = 0x08;
constexpr std::size_t kSharedRequestedState = 0x08;
constexpr std::size_t kSharedNetState = 0x0c;
constexpr std::size_t kSharedErrorCode = 0x6c;
constexpr std::size_t kSharedErrorFlag = 0x70;
constexpr std::size_t kSharedStatusText = 0x78;
constexpr std::size_t kSharedLobbyGame = 0x15c;
constexpr std::size_t kSharedLobbyManager = 0x164;

constexpr std::int32_t kStateSetup = 4;  // requested states below this end the launch screen
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kButtonsOk = 1;
constexpr std::uint32_t kPulseEventLine = 289;
constexpr std::uint32_t kInvalidGoodsLine = 4508;

// DirectPlay results (0x88770000 | code) and the game's own net errors.
constexpr std::uint32_t kUserCancelled = 0x88770118u;  // DPERR_USERCANCEL: no message
constexpr std::uint32_t kErrorHostLeft = 0x88770136u;
constexpr std::uint32_t kErrorTimeout = 0x887700f0u;   // DPERR_TIMEOUT
constexpr std::uint32_t kErrorConnectionLost = 0x8877014au;
constexpr std::uint32_t kErrorGameFull = 0x8877003cu;
constexpr std::uint32_t kNetError3 = 3;
constexpr std::uint32_t kNetErrorKicked = 5;
constexpr std::uint32_t kNetError6 = 6;
constexpr std::uint32_t kNetError4 = 4;
constexpr std::uint32_t kNetError8 = 8;

// Text ids.
constexpr std::uint32_t kTextHostLeft = 0x9001b;        // raw-ok: a text id
constexpr std::uint32_t kTextConnectionLost = 0x900a9;  // raw-ok: a text id
constexpr std::uint32_t kTextKicked = 0x90027;          // raw-ok: a text id
constexpr std::uint32_t kTextError6 = 0x900ad;          // raw-ok: a text id
constexpr std::uint32_t kTextError4 = 0x9009c;          // raw-ok: a text id
constexpr std::uint32_t kTextError8 = 0x9012e;          // raw-ok: a text id
constexpr std::uint32_t kTextTimeout = 0x900a8;         // raw-ok: a text id
constexpr std::uint32_t kTextGameFull = 0x900a6;        // raw-ok: a text id
constexpr std::uint32_t kTextMap = 0x90032;             // raw-ok: a text id
constexpr std::uint32_t kTextGoods = 0x90039;           // raw-ok: a text id
constexpr std::uint32_t kGoodsTexts[] = {0x90043, 0x90044, 0x90045, 0x90046};
constexpr std::uint32_t kTextObjective = 0x90169;       // raw-ok: a text id
constexpr std::uint32_t kTextByClan = 0x90140;          // raw-ok: a text id
constexpr std::uint32_t kTextOption2A = 0x9013f;        // raw-ok: a text id
constexpr std::uint32_t kTextGoodsObjective = 0x90162;  // raw-ok: a text id
constexpr std::uint32_t kTextOtherObjective = 0x9013e;  // raw-ok: a text id

constexpr std::size_t kLabelBufferSize = 2048;  // the original's frame buffer (esp+0x168) is about as large
constexpr std::size_t kNumberBufferSize = 112;

using ConcatCharsFn = String*(__fastcall*)(String* result, const String* left, const char* right);
using ConcatStringFn = String*(__fastcall*)(String* result, const String* left, const String* right);
using ConcatCharsLeftFn = String*(__fastcall*)(String* result, const char* left, const String* right);
using ErrorTextFn = String*(__fastcall*)(String* result, std::uint32_t code);
using SetTextFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, String argument);
using ThrowWin32Fn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                       std::uint32_t code, const String* location);
using ThrowAssertFn = void(__fastcall*)(const char* text, const char* file, std::int32_t line);

std::uint32_t Settings() { return static_cast<std::uint32_t>(g_gameSettings.address()); }
std::uint32_t Shared(std::uintptr_t self) { return Field(self, kSharedData); }
bool SettingSet(std::uintptr_t getter) { return (CallThis(getter, Settings()) & 0xff) != 0; }

const char* TextOf(std::uintptr_t self, std::uint32_t id) {
    return reinterpret_cast<const char*>(CallThis(kTextAddress, Field(self, kGraphics), id, kAnyVariant));
}

void Lock(std::uintptr_t self, void* lock) { CallThis(kLockConstruct, lock, CallThis(kGetLock, Shared(self))); }

void EraseAndFree(String* s) {
    CallThis(kStringErase, s, 0u, msvc6::detail::Npos());
    CallThis(kStringTidy, s, 1u);
}

// The same with erase(0, npos) inlined, as the last objective branch does.
void EraseInlineAndFree(String* s) {
    msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
    CallThis(kStringTidy, s, 1u);
}

// The inlined string(const char*) idiom: `out` emptied with `allocator`,
// then for a non-null text: string(text) 0x407a50, string(that, 0, npos)
// 0x4078a0, assign 0x401d60, both temporaries freed.
void AssignText(String* out, std::uint8_t allocator, const char* text) {
    out->allocator = allocator;
    CallThis(kStringTidy, out, 0u);
    if (text == nullptr) {
        return;
    }
    const std::uint8_t frameByte = 0;
    String whole{};
    String part{};
    CallThis(kStringFromText, &whole, text, &frameByte);
    CallThis(kStringSubstr, &part, &whole, 0u, kAll, &frameByte);
    CallThis(kAssignSubstr, out, &part, 0u, msvc6::detail::Npos());
    CallThis(kStringTidy, &part, 1u);
    CallThis(kStringTidy, &whole, 1u);
}

// CStaticText::SetText on the embedded text control; the callee owns (and
// destroys) the by-value argument.
void SetLabel(std::uintptr_t self, std::size_t control, const String& argument) {
    reinterpret_cast<SetTextFn>(kStaticSetText)(self + control, nullptr, argument);
}

// How a label's argument is built from the joined text.
enum class Build { kSubstrConstructor, kTidyAssign };

void BuildArgument(String* argument, const String* text, Build build) {
    if (build == Build::kSubstrConstructor) {
        const std::uint8_t frameByte = 0;
        CallThis(kStringSubstr, argument, text, 0u, kAll, &frameByte);
    } else {
        argument->allocator = 0;
        CallThis(kStringTidy, argument, 0u);
        CallThis(kAssignSubstr, argument, text, 0u, kAll);
    }
}

// --- 0x48e212: the net status under the lock ----------------------------

struct NetStatus {
    std::int32_t requestedState;
    std::uint8_t errorFlag;
    std::uint32_t errorCode;
};

// The host of a lobby game sees the game flag toggle and the start button
// only while the lobby manager allows them.
void ShowHostButtons(std::uintptr_t self) {
    if ((CallThis(kIsHost, Settings()) & 0xff) == 0 || Byte(Shared(self), kSharedLobbyGame) == 0) {
        return;
    }
    const std::uintptr_t toggle = ElementOf(self, kToggleControl);
    const std::uint32_t canToggle = CallThis(kCanToggleGameFlag, Field(Shared(self), kSharedLobbyManager)) & 0xff;
    CallThis(kShowChild, self + kGroup, canToggle, toggle);
    const std::uintptr_t start = ElementOf(self, kStartControl);
    const std::uint32_t canStart = CallThis(kCanStartGame, Field(Shared(self), kSharedLobbyManager)) & 0xff;
    CallThis(kShowChild, self + kGroup, canStart, start);
}

NetStatus ShowNetStatus(std::uintptr_t self) {
    alignas(4) std::uint8_t lock[8] = {};
    Lock(self, lock);
    ShowHostButtons(self);
    const std::uint32_t shared = Shared(self);
    NetStatus status;
    status.requestedState = Int(shared, kSharedRequestedState);
    status.errorFlag = Byte(shared, kSharedErrorFlag);
    status.errorCode = Field(shared, kSharedErrorCode);
    const char* text = TextOf(self, Field(shared, kSharedStatusText));
    String argument{};
    AssignText(&argument, status.errorFlag, text);  // the allocator byte is the flag's frame byte
    SetLabel(self, kStatusText, argument);
    CallThis(kLockDestroy, lock);
    return status;
}

// --- 0x48e39d: the error message ----------------------------------------

// The message text of an error code; 0 for the DirectPlay description.
std::uint32_t ErrorTextId(std::uint32_t code) {
    switch (code) {
        case kErrorHostLeft: return kTextHostLeft;
        case kNetError3: return kTextConnectionLost;
        case kNetErrorKicked: return kTextKicked;
        case kNetError6: return kTextError6;
        case kNetError4: return kTextError4;
        case kNetError8: return kTextError8;
        case kErrorTimeout: return kTextTimeout;
        case kErrorConnectionLost: return kTextConnectionLost;
        case kErrorGameFull: return kTextGameFull;
        default: return 0;
    }
}

void ShowTextMessage(std::uintptr_t self, std::uint32_t id) {
    const char* text = TextOf(self, id);
    String box{};
    AssignText(&box, 0, text);
    CallThis(kShowMessageBox, Field(self, kDrawThread), &box, kButtonsOk);
    EraseAndFree(&box);
}

// 0x48eb87: "DirectPlay error: " + the code's name, kept in `message`.
void ShowDirectPlayError(std::uintptr_t self, std::uint32_t code, String* message) {
    String name{};
    String joined{};
    const String* text = reinterpret_cast<ErrorTextFn>(kErrorCodeToString)(&name, code);
    const String* full =
        reinterpret_cast<ConcatCharsLeftFn>(kConcatCharsLeft)(&joined, texts::kDirectPlayErrorPrefix.c_str(), text);
    CallThis(kAssignSubstr, message, full, 0u, msvc6::detail::Npos());
    EraseAndFree(&joined);
    EraseAndFree(&name);
    CallThis(kShowMessageBox, Field(self, kDrawThread), message, kButtonsOk);
}

void ReportError(std::uintptr_t self, std::uint32_t code, String* message) {
    if (code == kUserCancelled) {
        return;
    }
    const std::uint32_t id = ErrorTextId(code);
    if (id != 0) {
        ShowTextMessage(self, id);
    } else {
        ShowDirectPlayError(self, code, message);
    }
}

// 0x48ec27: under the lock the error is acknowledged: the flag cleared, the
// net state set to the requested one (the screen closed below state 4) and
// the shared event pulsed.
void AcknowledgeError(std::uintptr_t self) {
    alignas(4) std::uint8_t lock[8] = {};
    Lock(self, lock);
    Byte(Shared(self), kSharedErrorFlag) = 0;
    CallCdecl(kDebugLog, texts::kDlgErrorLog.c_str(), Field(Shared(self), kSharedNetState),
              Field(Shared(self), kSharedRequestedState));
    Field(Shared(self), kSharedNetState) = Field(Shared(self), kSharedRequestedState);
    if (Int(Shared(self), kSharedRequestedState) < kStateSetup) {
        CallThis(kOnCancel, self, ElementOf(self, 0));
    }
    const std::uint32_t object = Field(Shared(self), kSharedEvent);
    String location{};
    bool built = false;
    if (g_importPulseEvent.get()(reinterpret_cast<void*>(static_cast<std::uintptr_t>(Field(object, kEventHandle)))) ==
        0) {
        CallThis(kStringFromCstr, &location, texts::kEmpty.c_str(), kAll);
        built = true;
        const std::uint32_t lastError = g_importGetLastError.get()();
        reinterpret_cast<ThrowWin32Fn>(kThrowWin32Error)(texts::kVerifyPulseEvent.c_str(),
                                                         texts::kSynchronizeIpp.c_str(), kPulseEventLine, lastError,
                                                         &location);
    }
    if (built) {
        CallThis(kStringDestroy, &location);
    }
    CallThis(kLockDestroy, lock);
}

// --- 0x48ed37: the labels -----------------------------------------------

// 0x48edc2: "<map text> <name>_<size>_<symmetry>".
void ShowRandomMapLabel(std::uintptr_t self) {
    String map{};
    const auto* name = reinterpret_cast<const String*>(CallThis(kMapName, Settings(), &map));
    const char* chars = name->ptr != nullptr ? name->ptr : &g_stringNullBuffer.get()[0];
    const std::uint32_t symmetry = CallThis(kRandomMapSymmetry, Settings());
    const char* symmetryText = TextOf(self, (&g_randomMapSymmetryTexts.get()[0])[symmetry]);
    const std::uint32_t size = CallThis(kRandomMapSize, Settings());
    const char* title = TextOf(self, kTextMap);
    char buffer[kLabelBufferSize];
    CallCdecl(kSprintf, buffer, texts::kRandomMapLabelFormat.c_str(), title, chars, size, symmetryText);
    EraseAndFree(&map);
    String argument{};
    AssignText(&argument, 0, buffer);
    SetLabel(self, kMapLabel, argument);
}

// 0x48eeff: "<map text> <map name>".
void ShowNamedMapLabel(std::uintptr_t self) {
    String map{};
    String title{};
    String spaced{};
    String joined{};
    String argument{};
    const auto* name = reinterpret_cast<const String*>(CallThis(kMapName, Settings(), &map));
    CallThis(kStringFromCstr, &title, TextOf(self, kTextMap), kAll);
    const String* left = reinterpret_cast<ConcatCharsFn>(kConcatChars)(&spaced, &title, texts::kSpace.c_str());
    const String* text = reinterpret_cast<ConcatStringFn>(kConcatString)(&joined, left, name);
    BuildArgument(&argument, text, Build::kSubstrConstructor);
    SetLabel(self, kMapLabel, argument);
    EraseAndFree(&joined);
    EraseAndFree(&spaced);
    EraseAndFree(&title);
    EraseAndFree(&map);
}

void ShowMapLabel(std::uintptr_t self) {
    String map{};
    const auto* name = reinterpret_cast<const String*>(CallThis(kMapName, Settings(), &map));
    const bool random = CallThis(kCompareText, name, texts::kRandomMapPath.c_str()) == 0;
    EraseAndFree(&map);
    if (random) {
        ShowRandomMapLabel(self);
    } else {
        ShowNamedMapLabel(self);
    }
}

// "<title> <value>" (TextAddress, string(text, npos) 0x401a10, + " "
// 0x401c70, + value 0x437480) on a label.
void ShowTitledLabel(std::uintptr_t self, std::size_t control, std::uint32_t titleId, std::uint32_t valueId,
                     Build build, bool eraseInline) {
    String title{};
    String spaced{};
    String joined{};
    String argument{};
    CallThis(kStringFromCstr, &title, TextOf(self, titleId), kAll);
    const String* left = reinterpret_cast<ConcatCharsFn>(kConcatChars)(&spaced, &title, texts::kSpace.c_str());
    const char* value = TextOf(self, valueId);
    const String* text = reinterpret_cast<ConcatCharsFn>(kConcatChars2)(&joined, left, value);
    BuildArgument(&argument, text, build);
    SetLabel(self, control, argument);
    if (eraseInline) {
        EraseInlineAndFree(&joined);
        EraseInlineAndFree(&spaced);
        EraseInlineAndFree(&title);
    } else {
        EraseAndFree(&joined);
        EraseAndFree(&spaced);
        EraseAndFree(&title);
    }
}

// 0x48f02a: the start goods.
void ShowGoodsLabel(std::uintptr_t self) {
    const std::uint32_t goods = CallThis(kStartGoods, Settings());
    if (goods >= sizeof(kGoodsTexts) / sizeof(kGoodsTexts[0])) {
        reinterpret_cast<ThrowAssertFn>(kThrowAssertmentFailed)(texts::kInvalidResourceType.c_str(),
                                                                texts::kNetdialogsFile.c_str(), kInvalidGoodsLine);
        return;
    }
    ShowTitledLabel(self, kGoodsLabel, kTextGoods, kGoodsTexts[goods], Build::kSubstrConstructor, false);
}

// 0x48f6be: "<objective> <goods objective> (<minutes> min)".
void ShowTimedObjectiveLabel(std::uintptr_t self) {
    char minutes[kNumberBufferSize];
    CallCdecl(kSprintf, minutes, texts::kIntFormat.c_str(), CallThis(kNgoTimeout, Settings()));
    String title{};
    String spaced{};
    String joined{};
    String opened{};
    String counted{};
    String closed{};
    String argument{};
    CallThis(kStringFromCstr, &title, TextOf(self, kTextObjective), kAll);
    const String* a = reinterpret_cast<ConcatCharsFn>(kConcatChars)(&spaced, &title, texts::kSpace.c_str());
    const char* value = TextOf(self, kTextGoodsObjective);
    const String* b = reinterpret_cast<ConcatCharsFn>(kConcatChars2)(&joined, a, value);
    const String* c = reinterpret_cast<ConcatCharsFn>(kConcatChars)(&opened, b, texts::kOpenParenthesis.c_str());
    const String* d = reinterpret_cast<ConcatCharsFn>(kConcatChars)(&counted, c, minutes);
    const String* e = reinterpret_cast<ConcatCharsFn>(kConcatChars)(&closed, d, texts::kMinutesClose.c_str());
    BuildArgument(&argument, e, Build::kTidyAssign);
    SetLabel(self, kObjectiveLabel, argument);
    EraseAndFree(&closed);
    EraseAndFree(&counted);
    EraseAndFree(&opened);
    EraseAndFree(&joined);
    EraseAndFree(&spaced);
    EraseAndFree(&title);
}

// 0x48f487: the game's objective.
void ShowObjectiveLabel(std::uintptr_t self) {
    if (SettingSet(kByClan)) {
        ShowTitledLabel(self, kObjectiveLabel, kTextObjective, kTextByClan, Build::kSubstrConstructor, false);
    } else if (SettingSet(kOption2A)) {
        ShowTitledLabel(self, kObjectiveLabel, kTextObjective, kTextOption2A, Build::kTidyAssign, false);
    } else if (SettingSet(kGoodsObjective)) {
        ShowTimedObjectiveLabel(self);
    } else {
        ShowTitledLabel(self, kObjectiveLabel, kTextObjective, kTextOtherObjective, Build::kTidyAssign, true);
    }
}

}  // namespace

std::uint32_t __fastcall CGameLaunchDialog_OnIdle(std::uintptr_t self, void* edx, std::uint32_t unused);
using OnIdleFn = decltype(&CGameLaunchDialog_OnIdle);

S3RE_HOOK_UNVERIFIED(0x0048e180, CGameLaunchDialog_OnIdle, OnIdleFn, Original_CGameLaunchDialog_OnIdle,
                     CGameLaunchDialog_OnIdle);

// Purpose: The game launch screen's idle step: shows the net status and
// reports net errors (closing the screen when the connection is gone),
// shows which options the host may change, and refreshes the map, start
// goods and objective labels and the player list.
std::uint32_t __fastcall CGameLaunchDialog_OnIdle(std::uintptr_t self, void*, std::uint32_t) {
    String message{};
    message.allocator = 0;
    CallThis(kStringTidy, &message, 0u);
    CallThis(kCheckLobbyConnection, self);
    const std::uintptr_t amazons = ElementOf(self, kAmazonsControl);
    CallThis(kShowChild, self + kGroup, CallThis(kRandomRaceAmazons, Settings()) & 0xff, amazons);

    bool refresh = true;
    if (Byte(self, kLocalGame) == 0) {
        const NetStatus status = ShowNetStatus(self);
        if (status.errorFlag != 0) {
            ReportError(self, status.errorCode, &message);
            AcknowledgeError(self);
            refresh = false;
        } else if (status.requestedState < kStateSetup) {
            refresh = false;
        }
    }
    if (refresh) {
        ShowMapLabel(self);
        ShowGoodsLabel(self);
        ShowObjectiveLabel(self);
        CallThis(kUpdatePlayerList, self);
    }

    msvc6::detail::Erase(&message, 0, msvc6::detail::Npos());
    return CallThis(kStringTidy, &message, 1u);
}

}  // namespace s3re::game

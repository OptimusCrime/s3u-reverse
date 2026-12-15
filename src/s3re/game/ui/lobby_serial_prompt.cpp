// The lobby log-on's serial number prompt (between Dirk\GameParams.cpp and
// Dirk\LobbyDialogs.cpp; r18-part1).
//
// Lobby_AskSerial (0x00439540, was Lobby_sub_439540): (String* result)
//   ret 4 -> result, thiscall on a lobby dialog (vbptr +4, CGraphicsData
//   +0xc4, the menu thread +0xc8); called by 0x43a130.
//   The serial = g_config's (GameConfig::SerialNumber 0x411a90 into a
//   temporary, assign(x, 0, npos) 0x401d60, the temporary destroyed with
//   erase(0, npos) 0x407b10 and _Tidy(true) 0x402170). When it is empty
//   (compare("") 0x40a0e0), a loop: the prompt text 0x90004 (TextAddress
//   0x5faaa0, all variants; copied through string(const char*, alloc)
//   0x407a50 and string(x, 0, -1, alloc) 0x4078a0 into a local emptied by
//   _Tidy(false); no text: empty) is shown with an input field for the
//   serial (Menus::CDrawThread::ShowMessageBox3 0x496f20 (&text, &serial,
//   15)) and destroyed (erase, _Tidy(true)).
//   - Result 1 and a valid serial (GameConfig::IsValidSerial 0x411d10):
//     GameConfig::SetSerial 0x411bc0 stores it; done.
//   - Result 1, invalid: the message 0x90017 (built the same way) is shown
//     (ShowMessageBox 0x496d50 (&text, 1)), destroyed; ask again.
//   - Another result: PostCommand(1, 0) 0x416140 to the virtual base
//     (this + 4 + vbtable[1]); then the stored serial is cleared
//     (SetSerial with a local made by string(alloc) 0x407880 and assigned
//     a copy of "" through two constructed temporaries; erase, _Tidy) and
//     the serial set to "" (a temporary string(""), assign(x, 0, npos),
//     _Tidy(true)).
//   Finally the result is constructed as a copy (string(x, 0, -1) 0x408cc0)
//   and the serial destroyed (~string 0x401b60).
//   The allocator bytes of the locals and the allocator arguments are
//   uninitialized stack bytes in the original (0 in ours); they reach only
//   locals (the result's allocator byte is the low byte of the serial
//   local's stack address, as 0x408cc0 makes it; frame-dependent in both)
//   (docs/reimplementation_notes.md, "Uninitialized stack data in general").
//
// Lobby_ForgetLogin (0x004399d0, was Lobby_sub_4399d0): (bool close) ret 4,
//   thiscall on the same dialog; called with 0 by 0x4394fb and with 1 by
//   the stub 0x439f30 (which returns its EAX). Nothing when `close` is 0.
//   Otherwise PostCommand(1, 0) to the virtual base, then two empty
//   strings, each a copy of "" through two temporaries (assign(s, n)
//   0x4021c0, assign(x, 0, -1) 0x401d60, the local assign(x, 0, npos); the
//   temporaries freed with _Tidy(true)), the second built first, are
//   stored as the lobby login (GameConfig::SetLobbyLogin 0x412380 (0,
//   &first, &second, 0)). The first is destroyed with erase(0, npos)
//   0x407b10 and the inlined release, the second with erase and _Tidy(true)
//   (its EAX is the function's). EAX with `close` 0: the upper bytes of
//   the SEH chain pointer with the low byte 0 (ours 0; the only such caller
//   ignores it).

#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_AssignChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_Default(String* self, void*, const std::uint8_t* allocator);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
String* __fastcall String_FromSubstrDefault(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
std::int32_t __fastcall String_CompareText(const String* self, void*, const char* s);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config.cpp
msvc6::String* __fastcall GameConfig_SerialNumber(const GameConfig* self, void*, msvc6::String* out);
// framework/game_config_lobby.cpp
std::uint32_t __fastcall GameConfig_SetSerial(GameConfig* self, void*, const msvc6::String* serial);
void __fastcall GameConfig_SetLobbyLogin(GameConfig* self, void*, std::uint32_t flag, const msvc6::String* a,
                                         const msvc6::String* b, std::uint32_t c);
// framework/game_config_serial.cpp
std::uint32_t __fastcall GameConfig_IsValidSerial(GameConfig* self, void*, const msvc6::String* serial);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, std::uint32_t a, std::uint32_t c);
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox3(menus::CDrawThread* self, void*, std::uint32_t a, std::uint32_t b,
                                                        std::uint32_t c);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(ui::CScreenElement* self, void*, std::uint32_t a, std::uint32_t b);

namespace {

using msvc6::String;

constexpr std::uintptr_t kSerialNumber = 0x00411a90;    // GameConfig::SerialNumber(out) (ours)
constexpr std::uintptr_t kIsValidSerial = 0x00411d10;   // GameConfig::IsValidSerial (ours)
constexpr std::uintptr_t kSetSerial = 0x00411bc0;       // GameConfig::SetSerial (ours)
constexpr std::uintptr_t kTextAddress = 0x005faaa0;     // CGraphicsData::TextAddress (ours)
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;  // Menus::CDrawThread::ShowMessageBox (ours)
constexpr std::uintptr_t kShowInputBox = 0x00496f20;    // Menus::CDrawThread::ShowMessageBox3 (ours)
constexpr std::uintptr_t kPostCommand = 0x00416140;     // CScreenElement::PostCommand (ours)
constexpr std::uintptr_t kCompareText = 0x0040a0e0;     // compare(const char*) (ours)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;    // assign(x, pos, n) (ours)
constexpr std::uintptr_t kConstructText = 0x00407a50;   // string(const char*, alloc) (ours)
constexpr std::uintptr_t kConstructSubstr = 0x004078a0; // string(x, pos, n, alloc) (ours)
constexpr std::uintptr_t kConstructEmpty = 0x00407880;  // string(alloc) (ours)
constexpr std::uintptr_t kConstructCopy = 0x00408cc0;   // string(x, pos, n) (ours)
constexpr std::uintptr_t kErase = 0x00407b10;           // erase(pos, n) (ours)
constexpr std::uintptr_t kTidy = 0x00402170;            // _Tidy(built) (ours)
constexpr std::uintptr_t kDestroy = 0x00401b60;         // ~string (ours)
constexpr std::uint32_t kPromptText = 0x90004;   // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::uint32_t kInvalidText = 0x90017;  // raw-ok: a text id
constexpr std::int32_t kAllVariants = -1;
constexpr std::uint32_t kAll = 0xffffffffu;  // the literal -1 the original pushes as n
constexpr std::uint32_t kInputFlags = 15;    // ShowMessageBox3's third argument
constexpr std::uint32_t kInputOk = 1;        // ShowMessageBox3's result for OK
constexpr std::uint32_t kShowFlag = 1;       // ShowMessageBox's second argument
constexpr std::uint32_t kCancelCommand = 1;  // PostCommand(1, 0)
constexpr std::uint8_t kAllocator = 0;       // uninitialized stack bytes in the original
const std::uint8_t kAllocatorByte = kAllocator;

const void* Config() { return &g_config.get(); }

#pragma pack(push, 1)
struct SerialPromptOwner {
    std::uint8_t unk000[4];
    std::uintptr_t vbptr;       // 0x04: the virtual base's vbtable
    std::uint8_t unk008[0xbc];
    std::uintptr_t graphics;    // 0xc4: CGraphicsData
    std::uintptr_t drawThread;  // 0xc8: the menu thread (Menus::CDrawThread)
};
#pragma pack(pop)
static_assert(offsetof(SerialPromptOwner, vbptr) == 0x04);
static_assert(offsetof(SerialPromptOwner, graphics) == 0xc4);
static_assert(offsetof(SerialPromptOwner, drawThread) == 0xc8);

template <typename R, typename F, typename... Args>
R CallThis(F address, const void* self, Args... args) {
    using Fn = R(__fastcall*)(const void*, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

void Tidy(String* s, std::uint32_t built) { CallThis<void>(S3RE_CALL(kTidy, msvc6::String_Tidy), s, built); }

void Empty(String* s) {
    s->allocator = kAllocator;
    Tidy(s, 0);
}

// erase(0, npos), then _Tidy(true): how the function destroys its locals.
void EraseAndTidy(String* s) {
    CallThis<String*>(S3RE_CALL(kErase, msvc6::String_Erase), s, 0u, msvc6::detail::Npos());
    Tidy(s, 1);
}

// `text` copied into `out` through two constructed temporaries.
void CopyTextInto(String* out, const char* text) {
    String first;
    CallThis<String*>(S3RE_CALL(kConstructText, msvc6::String_FromText), &first, text, &kAllocatorByte);
    String second;
    CallThis<String*>(S3RE_CALL(kConstructSubstr, msvc6::String_FromSubstr), &second,
                      static_cast<const String*>(&first), 0u, kAll, &kAllocatorByte);
    CallThis<String*>(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), out, static_cast<const String*>(&second),
                      0u, msvc6::detail::Npos());
    Tidy(&second, 1);
    Tidy(&first, 1);
}

// The text `id` in a local emptied first (no text: empty).
void LoadText(const SerialPromptOwner* owner, std::uint32_t id, String* out) {
    const char* text = CallThis<const char*>(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress),
                                             reinterpret_cast<const void*>(owner->graphics), id, kAllVariants);
    Empty(out);
    if (text != nullptr) {
        CopyTextInto(out, text);
    }
}

std::uintptr_t Element(const SerialPromptOwner* owner) {
    const std::int32_t displacement = reinterpret_cast<const std::int32_t*>(owner->vbptr)[1];
    return reinterpret_cast<std::uintptr_t>(&owner->vbptr) + displacement;
}

// Asks for the serial until a valid one is entered (stored) or the prompt
// is cancelled (the stored serial cleared, `serial` set to "").
void PromptForSerial(SerialPromptOwner* owner, String* serial) {
    const void* config = Config();
    const void* drawThread = reinterpret_cast<const void*>(owner->drawThread);
    for (;;) {
        String prompt;
        LoadText(owner, kPromptText, &prompt);
        const bool ok = CallThis<std::uint32_t>(S3RE_CALL(kShowInputBox, MenuDrawThread_ShowMessageBox3), drawThread,
                                                static_cast<const String*>(&prompt), serial, kInputFlags) == kInputOk;
        EraseAndTidy(&prompt);
        if (!ok) {
            break;
        }
        if (static_cast<std::uint8_t>(CallThis<std::uint32_t>(S3RE_CALL(kIsValidSerial, GameConfig_IsValidSerial),
                                                              config, static_cast<const String*>(serial))) != 0) {
            CallThis<std::uint32_t>(S3RE_CALL(kSetSerial, GameConfig_SetSerial), config,
                                    static_cast<const String*>(serial));
            return;
        }
        String message;
        LoadText(owner, kInvalidText, &message);
        CallThis<std::uint32_t>(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox), drawThread,
                                static_cast<const String*>(&message), kShowFlag);
        EraseAndTidy(&message);
    }
    CallThis<std::uint32_t>(S3RE_CALL(kPostCommand, CScreenElement_PostCommand),
                            reinterpret_cast<const void*>(Element(owner)), kCancelCommand, 0u);
    String cleared;
    CallThis<String*>(S3RE_CALL(kConstructEmpty, msvc6::String_Default), &cleared, &kAllocatorByte);
    CopyTextInto(&cleared, texts::kEmpty.c_str());
    CallThis<std::uint32_t>(S3RE_CALL(kSetSerial, GameConfig_SetSerial), config, static_cast<const String*>(&cleared));
    EraseAndTidy(&cleared);
    String empty;
    CallThis<String*>(S3RE_CALL(kConstructText, msvc6::String_FromText), &empty, texts::kEmpty.c_str(),
                      &kAllocatorByte);
    CallThis<String*>(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), serial, static_cast<const String*>(&empty),
                      0u, msvc6::detail::Npos());
    Tidy(&empty, 1);
}

}  // namespace

// Purpose: Returns the CD-key serial for logging on to the lobby: the
// stored one, or one the player is asked for (an invalid entry is refused
// and asked again; cancelling closes the dialog and leaves it empty).
String* __fastcall Lobby_AskSerial(std::uintptr_t self, void*, String* result) {
    auto* owner = reinterpret_cast<SerialPromptOwner*>(self);
    String serial;
    Empty(&serial);
    {
        String stored;
        String* text = CallThis<String*>(S3RE_CALL(kSerialNumber, GameConfig_SerialNumber), Config(), &stored);
        CallThis<String*>(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), &serial,
                          static_cast<const String*>(text), 0u, msvc6::detail::Npos());
        EraseAndTidy(&stored);
    }
    if (CallThis<std::int32_t>(S3RE_CALL(kCompareText, msvc6::String_CompareText), &serial, texts::kEmpty.c_str()) ==
        0) {
        PromptForSerial(owner, &serial);
    }
    CallThis<String*>(S3RE_CALL(kConstructCopy, msvc6::String_FromSubstrDefault), result,
                      static_cast<const String*>(&serial), 0u, kAll);
    CallThis<std::uint32_t>(S3RE_CALL(kDestroy, msvc6::String_Destroy), &serial);
    return result;
}

namespace {

constexpr std::uintptr_t kAssignChars = 0x004021c0;   // assign(s, n) (ours)
constexpr std::uintptr_t kSetLobbyLogin = 0x00412380; // GameConfig::SetLobbyLogin (ours)
constexpr std::uint32_t kCloseCommand = 1;            // PostCommand(1, 0)

// A copy of "" in `out` (emptied first) through two temporaries.
void CopyEmptyText(String* out) {
    Empty(out);
    const char* empty = texts::kEmpty.c_str();
    String first;
    Empty(&first);
    CallThis<String*>(S3RE_CALL(kAssignChars, msvc6::String_AssignChars), &first, empty, msvc6::detail::Length(empty));
    String second;
    Empty(&second);
    CallThis<String*>(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), &second, static_cast<const String*>(&first),
                      0u, kAll);
    CallThis<String*>(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), out, static_cast<const String*>(&second),
                      0u, msvc6::detail::Npos());
    Tidy(&second, 1);
    Tidy(&first, 1);
}

}  // namespace

// Purpose: Probably closes the lobby log-on dialog and forgets the stored
// lobby login (name and password set to empty).
std::uint32_t __fastcall Lobby_ForgetLogin(std::uintptr_t self, void*, std::uint32_t close) {
    if (static_cast<std::uint8_t>(close) == 0) {
        return 0;  // the original: the SEH chain pointer's upper bytes (unused)
    }
    auto* owner = reinterpret_cast<SerialPromptOwner*>(self);
    CallThis<std::uint32_t>(S3RE_CALL(kPostCommand, CScreenElement_PostCommand),
                            reinterpret_cast<const void*>(Element(owner)), kCloseCommand, 0u);
    String second;
    CopyEmptyText(&second);
    String first;
    CopyEmptyText(&first);
    CallThis<std::uint32_t>(S3RE_CALL(kSetLobbyLogin, GameConfig_SetLobbyLogin), Config(), 0u,
                            static_cast<const String*>(&first), static_cast<const String*>(&second), 0u);
    CallThis<String*>(S3RE_CALL(kErase, msvc6::String_Erase), &first, 0u, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(&first);
    CallThis<String*>(S3RE_CALL(kErase, msvc6::String_Erase), &second, 0u, msvc6::detail::Npos());
    return CallThis<std::uint32_t>(S3RE_CALL(kTidy, msvc6::String_Tidy), &second, 1u);
}

using AskSerialFn = String*(__fastcall*)(std::uintptr_t self, void* edx, String* result);
using ForgetLoginFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t close);
S3RE_HOOK(0x00439540, Lobby_AskSerial, AskSerialFn, Original_Lobby_AskSerial, Lobby_AskSerial);
S3RE_HOOK(0x004399d0, Lobby_ForgetLogin, ForgetLoginFn, Original_Lobby_ForgetLogin, Lobby_ForgetLogin);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the owner in the scene (vbptr to a vbtable in the
// scene), the GameConfig members recording stubs (SerialNumber hands out an
// empty or a short stored serial; IsValidSerial random; SetSerial records
// the string), TextAddress null or a text of the scene, ShowMessageBox3 a
// stub that records the prompt and the serial, may type a new serial into
// it (a buffer of the scene or empty) and returns 1 most of the time (the
// loop ends after a few rounds: IsValidSerial turns true), ShowMessageBox
// and PostCommand recording stubs. Compared: the result (EAX normalized),
// the scene, the heap and the call log.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kVbTable = 0x100;
constexpr std::size_t kGraphics = 0x200;
constexpr std::size_t kThread = 0x300;
constexpr std::size_t kResult = 0x400;
constexpr std::size_t kStoredChars = 0x500;  // count byte before
constexpr std::size_t kTypedChars = 0x580;   // count byte before
constexpr std::size_t kText = 0x600;

void LogString(const String* s) {
    scene::Log({s->len, s->ptr == nullptr ? 0u : 1u});
    for (std::uint32_t i = 0; s->ptr != nullptr && i < s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
}

void PutShortText(String* out, std::size_t chars, test::Rng& rng) {
    static constexpr std::uint8_t kCounts[] = {0, 1, 2, 0xff};
    std::uint8_t* p = scene::ScenePtr(chars);
    p[-1] = kCounts[rng.Below(4)];
    const std::uint32_t length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(24);
    for (std::uint32_t i = 0; i < length; ++i) {
        p[i] = static_cast<std::uint8_t>('0' + rng.Below(10));
    }
    p[length] = 0;
    out->ptr = reinterpret_cast<char*>(p);
    out->len = length;
    out->res = length + rng.Below(4);
}

String* __fastcall SerialNumberStub(const void* config, void*, String* out) {
    scene::Log({static_cast<std::uint32_t>(kSerialNumber), config == Config() ? 1u : 0u,
                scene::Norm(scene::Address(out))});
    test::Rng& rng = scene::Current().rng;
    if (rng.Chance(2, 3)) {
        out->ptr = nullptr;
        out->len = 0;
        out->res = 0;
    } else {
        PutShortText(out, kStoredChars, rng);
    }
    return out;
}

std::uint32_t __fastcall IsValidStub(const void* config, void*, const String* serial) {
    scene::Log({static_cast<std::uint32_t>(kIsValidSerial), config == Config() ? 1u : 0u,
                scene::Norm(scene::Address(serial))});
    LogString(serial);
    return 0x1a2b3c00u | (scene::Current().rng.Chance(1, 3) ? 1u : 0u);
}

std::uint32_t __fastcall SetSerialStub(const void* config, void*, const String* serial) {
    scene::Log({static_cast<std::uint32_t>(kSetSerial), config == Config() ? 1u : 0u,
                scene::Norm(scene::Address(serial))});
    LogString(serial);
    return 0x5e70000u;
}

const char* __fastcall TextStub(const void* graphics, void*, std::uint32_t id, std::int32_t variant) {
    scene::Log({static_cast<std::uint32_t>(kTextAddress), scene::Norm(scene::Address(graphics)), id,
                static_cast<std::uint32_t>(variant)});
    if (scene::Current().rng.Chance(1, 5)) {
        return nullptr;
    }
    return reinterpret_cast<const char*>(scene::SceneAt(kText));
}

// The serial typed in: replaced by a buffer of the scene (a string the
// box owns, as far as the test goes) or kept.
std::uint32_t __fastcall InputStub(const void* thread, void*, const String* text, String* serial,
                                   std::uint32_t flags) {
    scene::Log({static_cast<std::uint32_t>(kShowInputBox), scene::Norm(scene::Address(thread)),
                scene::Norm(scene::Address(text)), scene::Norm(scene::Address(serial)), flags});
    LogString(text);
    LogString(serial);
    test::Rng& rng = scene::Current().rng;
    if (rng.Chance(1, 2)) {
        PutShortText(serial, kTypedChars, rng);
    }
    return rng.Chance(1, 5) ? rng.Below(4) : kInputOk;
}

std::uint32_t __fastcall ShowStub(const void* thread, void*, const String* text, std::uint32_t flag) {
    scene::Log({static_cast<std::uint32_t>(kShowMessageBox), scene::Norm(scene::Address(thread)),
                scene::Norm(scene::Address(text)), flag});
    LogString(text);
    return 0x5b0c0000u ^ flag;
}

std::uint32_t __fastcall PostStub(const void* element, void*, std::uint32_t command, std::uint32_t value) {
    scene::Log({static_cast<std::uint32_t>(kPostCommand), scene::Norm(scene::Address(element)), command, value});
    return 0x9057c000u ^ command;
}

void Compare(test::Context& ctx, AskSerialFn ours, int cases) {
    test::ScopedJump serialNumber(kSerialNumber, reinterpret_cast<const void*>(&SerialNumberStub));
    test::ScopedJump isValid(kIsValidSerial, reinterpret_cast<const void*>(&IsValidStub));
    test::ScopedJump setSerial(kSetSerial, reinterpret_cast<const void*>(&SetSerialStub));
    test::ScopedJump textAddress(kTextAddress, reinterpret_cast<const void*>(&TextStub));
    test::ScopedJump input(kShowInputBox, reinterpret_cast<const void*>(&InputStub));
    test::ScopedJump show(kShowMessageBox, reinterpret_cast<const void*>(&ShowStub));
    test::ScopedJump post(kPostCommand, reinterpret_cast<const void*>(&PostStub));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + 0x04, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, 0x40 + 4 * fill.Below(16));
        scene::Put32(kThis + 0xc4, scene::SceneAt(kGraphics));
        scene::Put32(kThis + 0xc8, scene::SceneAt(kThread));
        if (fill.Chance(1, 5)) {
            s[kText] = 0;
        } else {
            scene::PutText(fill, kText);
        }
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        auto* result = reinterpret_cast<String*>(scene::ScenePtr(kResult));
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(initial, options, [&] {
            const std::uint32_t eax = scene::Norm(scene::Address(Original_Lobby_AskSerial(self, nullptr, result)));
            result->allocator = 0;  // the low byte of the serial local's (stack) address (0x408cc0)
            return eax;
        });
        const scene::Result b =
            scene::Run(initial, options, [&] {
                const std::uint32_t eax = scene::Norm(scene::Address(ours(self, nullptr, result)));
                result->allocator = 0;
                return eax;
            });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "Lobby_AskSerial", i)) {
            return;
        }
    }
}

// Wrong: an invalid serial is accepted (stored without asking again).
String* __fastcall WrongAskSerial(std::uintptr_t self, void*, String* result) {
    auto* owner = reinterpret_cast<SerialPromptOwner*>(self);
    String serial;
    Empty(&serial);
    String stored;
    String* text = CallThis<String*>(kSerialNumber, Config(), &stored);
    CallThis<String*>(kAssignSubstr, &serial, static_cast<const String*>(text), 0u, msvc6::detail::Npos());
    EraseAndTidy(&stored);
    if (serial.len == 0) {
        String prompt;
        LoadText(owner, kPromptText, &prompt);
        CallThis<std::uint32_t>(kShowInputBox, reinterpret_cast<const void*>(owner->drawThread),
                                static_cast<const String*>(&prompt), &serial, kInputFlags);
        EraseAndTidy(&prompt);
        CallThis<std::uint32_t>(kSetSerial, Config(),
                                static_cast<const String*>(&serial));
    }
    CallThis<String*>(kConstructCopy, result, static_cast<const String*>(&serial), 0u, kAll);
    CallThis<std::uint32_t>(kDestroy, &serial);
    return result;
}

}  // namespace

std::uint32_t __fastcall SetLoginStub(const void* config, void*, std::uint32_t flag, const String* first,
                                      const String* second, std::uint32_t last) {
    scene::Log({static_cast<std::uint32_t>(kSetLobbyLogin), config == Config() ? 1u : 0u, flag,
                scene::Norm(scene::Address(first)) != 0 ? 1u : 0u, last});
    LogString(first);
    LogString(second);
    return 0x10910000u;
}

void CompareForget(test::Context& ctx, ForgetLoginFn ours, int cases) {
    test::ScopedJump setLogin(kSetLobbyLogin, reinterpret_cast<const void*>(&SetLoginStub));
    test::ScopedJump post(kPostCommand, reinterpret_cast<const void*>(&PostStub));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(scene::Current().scene, scene::kSceneBytes);
        scene::Put32(kThis + 0x04, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, 0x40 + 4 * fill.Below(16));
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t close = fill.Chance(1, 3) ? (fill.Next32() & 0xffffff00u) : fill.Next32();
        const std::uint32_t eaxMask = (close & 0xff) != 0 ? 0xffffffffu : 0;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(
            initial, options, [&] { return scene::Norm(Original_Lobby_ForgetLogin(self, nullptr, close)) & eaxMask; });
        const scene::Result b =
            scene::Run(initial, options, [&] { return scene::Norm(ours(self, nullptr, close)) & eaxMask; });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "Lobby_ForgetLogin", i)) {
            return;
        }
    }
}

// Wrong: the login stored with the first argument 1.
std::uint32_t __fastcall WrongForgetLogin(std::uintptr_t self, void*, std::uint32_t close) {
    if (static_cast<std::uint8_t>(close) == 0) {
        return 0;
    }
    auto* owner = reinterpret_cast<SerialPromptOwner*>(self);
    CallThis<std::uint32_t>(kPostCommand, reinterpret_cast<const void*>(Element(owner)), kCloseCommand, 0u);
    String second;
    CopyEmptyText(&second);
    String first;
    CopyEmptyText(&first);
    CallThis<std::uint32_t>(kSetLobbyLogin, Config(), 1u, static_cast<const String*>(&first),
                            static_cast<const String*>(&second), 0u);
    CallThis<String*>(kErase, &first, 0u, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(&first);
    CallThis<String*>(kErase, &second, 0u, msvc6::detail::Npos());
    return CallThis<std::uint32_t>(kTidy, &second, 1u);
}

S3RE_TEST(LobbySerialPrompt_MatchOriginal) {
    Compare(ctx, &Lobby_AskSerial, 3000);
    CompareForget(ctx, &Lobby_ForgetLogin, 500);
}

S3RE_TEST(LobbySerialPrompt_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongAskSerial, 300);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context forget(ctx.name(), 2, /*quiet=*/true);
    CompareForget(forget, &WrongForgetLogin, 100);
    S3RE_EXPECT(forget.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

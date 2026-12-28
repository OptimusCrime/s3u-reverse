// The plain field accessors of the game's configuration object (g_config
// 0x7a7af0, struct GameConfig in game/globals.h; Dirk\ConsoleInit.cpp and
// Dirk\DGlobals.cpp). Each is one or two instructions followed by nop
// padding, which Detours uses (CLAUDE.md, "Detours and tiny functions").
// What the fields mean is mostly unknown; the names give the offsets.
//
// Dword getters: () -> the dword at +0x28 (0x004120a0), +0x78 (0x00412310),
//   +0x7c (0x00412320), +0x80 (0x00412330), +0x94 (0x00412370).
// Folded dword getters (also called on the game settings 0x7a7a18 and menu
//   objects, so named by offset as in folded_getters.cpp): +0x84
//   (0x00412340), +0x8c (0x00412350), +0x90 (0x00412360).
// Dword setters: (value) ret 4: +0x28 (0x004120b0), +0x2c (0x004120c0);
//   EAX = value.
// Byte getters: () -> AL = the byte at +0x30 (0x004120d0), +0x38
//   (0x004120f0), +0x39 (0x00412100), +0x24 (0x00412270), +0x58..+0x5b
//   (0x00412290, 0x004122a0, 0x004122b0, 0x004122c0), +0x5c (0x004122e0),
//   +0x5d (0x004122d0), +0x5e (0x00412810), +0x5f (0x00412820), +0x6c
//   (0x00412800), +0x15a (0x00414020). The rest of EAX is the caller's in
//   the original; ours zero-extends (the callers test AL or store it as a
//   byte).
// Byte setters: (value) ret 4: +0x24 (0x00412280), +0x5c (0x004122f0),
//   +0x189 (0x00414040); EAX: AL = the byte (the rest is the caller's EAX
//   in the original, zero in ours).
// Address getters: () -> this + 0x3c (0x00412110), this + 0x14 (the string
//   0x412130 sets; 0x00412120).
// GameConfig::HasDirectPlay (0x004120e0): () -> 1 if the dword at +0x34 is
//   not 0, else 0 (CConsoleThread::OnStart logs "DirectPlay 6.0 nicht
//   installiert" when it is 0).
// GameConfig::FontSize (0x004131a0): () -> the dword +0x144 (Dialog::Init
//   scales the dialog fonts by it). Was App_sub_4131a0.
// GameConfig::FindCDByValue (0x004131b0): (int which) ret 4 -> EAX of
//   GameConfig::FindCD 0x4131d0 called with the address of its own copy of
//   `which` (FindCD may store the CD it found there; the copy is dropped).
//   Callers: Menus::CDrawThread::IsCDPresent / PromptForCD, CLogicThread::
//   OnStart, FindCD itself (for each CD of a group) and App_sub_409270. Was
//   App_sub_4131b0.

#include "game/framework/main_window_layout.h"
#include "game/globals.h"
#include "game/graphics/text_surface.h"
#include "game/net/ftp_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

using ConfigFieldGetFn = std::uint32_t(__fastcall*)(const GameConfig* self, void* edx);

// Purpose: Reads a dword setting of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_Dword28(const GameConfig* self, void*) {
    return self->dword28;
}

// Purpose: The setting for scrolling: with the right button (0) or at the screen's edges (1).
std::uint32_t __fastcall GameConfig_ScrollMode(const GameConfig* self, void*) {
    return self->scroll_mode;
}

// Purpose: The scrolling speed set by the player.
std::uint32_t __fastcall GameConfig_ScrollSpeed(const GameConfig* self, void*) {
    return self->scroll_speed;
}

// Purpose: Whether the best building sites are marked (setting "BuildHelp").
std::uint32_t __fastcall GameConfig_BuildHelp(const GameConfig* self, void*) {
    return self->build_help;
}

// Purpose: The bits per pixel of the menus' display mode.
std::uint32_t __fastcall GameConfig_ColorBits(const GameConfig* self, void*) {
    return self->color_bits;
}

// Purpose: Reads a dword field of an object (the same code serves the configuration, the game
// settings and menu objects).
std::uint32_t __fastcall GetMemberDword84(const GameConfig* self, void*) {
    return self->sound_format;  // +0x84
}

// The same function (0x412340) under the types of two of its callers
// (S3RE_FOLDED, game/call.h):
// Purpose: The configuration's sound format (registry "SoundFormat": 1, 2 or
// 4, GameConfig::ReadSettings; CSoundData::Open's format).
std::uint32_t __fastcall GameConfig_SoundFormat(const GameConfig* self, void*) {
    return self->sound_format;  // +0x84
}
S3RE_FOLDED(0x00412340, GetMemberDword84, GameConfig_SoundFormat);

// Purpose: The map or savegame the game settings start.
fileformats::CMapFile* __fastcall GameSettings_MapFile(const GameSettings* self, void*) {
    return self->map_file;
}
S3RE_FOLDED(0x00412340, GetMemberDword84, GameSettings_MapFile);

// Purpose: Reads a dword field of an object (the same code serves the configuration, the game
// settings and menu objects).
std::uint32_t __fastcall GetMemberDword8C(const GameConfig* self, void*) {
    return self->window_width;  // +0x8c
}

// Purpose: Reads a dword field of an object (the same code serves the configuration, the game
// settings and menu objects).
std::uint32_t __fastcall GetMemberDword90(const GameConfig* self, void*) {
    return self->window_height;  // +0x90
}

// 0x412350 and 0x412360 under the types of their other callers:
// Purpose: The bytes per row of a text surface.
std::uint32_t __fastcall CTextSurface_GetPitch(const CTextSurface* self, void*) {
    return self->pitch;
}
S3RE_FOLDED(0x00412350, GetMemberDword8C, CTextSurface_GetPitch);

// Purpose: The code of the error an FTP thread caught.
std::uint32_t __fastcall CFTPThread_GetError(const menus::CFTPThread* self, void*) {
    return self->error;
}
S3RE_FOLDED(0x00412360, GetMemberDword90, CFTPThread_GetError);

// Purpose: Stores a dword setting of the game's configuration (meaning not known yet).
void __fastcall GameConfig_SetDword28(GameConfig* self, void*, std::uint32_t value) {
    self->dword28 = value;
}

// Purpose: Stores a dword setting of the game's configuration (meaning not known yet).
void __fastcall GameConfig_SetDword2C(GameConfig* self, void*, std::uint32_t value) {
    self->dword2c = value;
}

// Purpose: Reads a flag of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_HasDirectDraw(const GameConfig* self, void*) {
    return self->has_direct_draw;
}

// The same function (0x4120d0) under the main window's type (S3RE_FOLDED,
// game/call.h; the method CSiedlerMainWindow::IsRightButtonHeld):
// Purpose: Whether the right mouse button is held with the cursor clipped
// (+0x30).
std::uint32_t __fastcall CSiedlerMainWindow_IsRightButtonHeld(const CSiedlerMainWindow* self, void*) {
    return self->unk30;
}
S3RE_FOLDED(0x004120d0, GameConfig_HasDirectDraw, CSiedlerMainWindow_IsRightButtonHeld);

std::uint32_t __fastcall DirkPlayer_Byte60(DirkPlayer* self, void*);  // game/net/net_player_setup.cpp

// DirkPlayer::Byte60 (0x49f4c0) under the configuration's type (S3RE_FOLDED;
// the method GameConfig::GetByte60):
// Purpose: The configuration's "Intro" setting (+0x60, a byte).
std::uint32_t __fastcall GameConfig_Byte60(const GameConfig* self, void*) {
    return self->unk060[0];
}
S3RE_FOLDED(0x0049f4c0, DirkPlayer_Byte60, GameConfig_Byte60);

// Purpose: Reads a flag of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_HasDirectInput(const GameConfig* self, void*) {
    return self->has_direct_input;
}

// Purpose: Reads a flag of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_Byte39(const GameConfig* self, void*) {
    return self->winsock_works;
}

// Purpose: Reads a flag of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_Byte24(const GameConfig* self, void*) {
    return self->clan_flag;
}

// Purpose: Reads a flag of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_Byte58(const GameConfig* self, void*) {
    return self->bytes58[0];
}

// Purpose: Reads a flag of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_Byte59(const GameConfig* self, void*) {
    return self->bytes58[1];
}

// Purpose: Reads a flag of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_Byte5A(const GameConfig* self, void*) {
    return self->bytes58[2];
}

// Purpose: Reads a flag of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_Byte5B(const GameConfig* self, void*) {
    return self->bytes58[3];
}

// Purpose: Reads a flag of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_Byte5C(const GameConfig* self, void*) {
    return self->bytes58[4];
}

// Purpose: Reads a flag of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_Byte5D(const GameConfig* self, void*) {
    return self->bytes58[5];
}

// Purpose: Reads a flag of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_Byte5E(const GameConfig* self, void*) {
    return self->bytes58[6];
}

// Purpose: Reads a flag of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_Byte5F(const GameConfig* self, void*) {
    return self->bytes58[7];
}

// Purpose: Reads a flag of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_Byte6C(const GameConfig* self, void*) {
    return self->first_logon;
}

// Purpose: Reads a flag of the game's configuration (meaning not known yet).
std::uint32_t __fastcall GameConfig_Byte15A(const GameConfig* self, void*) {
    return self->byte15a;
}

// Purpose: Stores a flag of the game's configuration.
void __fastcall GameConfig_SetByte24(GameConfig* self, void*, std::uint32_t value) {
    self->clan_flag = static_cast<std::uint8_t>(value);
}

// Purpose: Stores a flag of the game's configuration.
std::uint32_t __fastcall GameConfig_SetByte5C(GameConfig* self, void*, std::uint32_t value) {
    self->bytes58[4] = static_cast<std::uint8_t>(value);
    return self->bytes58[4];
}

// Purpose: Stores a flag of the game's configuration (the campaign flag GetMemberByte189 reads).
void __fastcall GameConfig_SetByte189(GameConfig* self, void*, std::uint32_t value) {
    self->unk189 = static_cast<std::uint8_t>(value);
}

// Purpose: Gives the address of the configuration's list of index servers (strings).
const watcom::VectorBase* __fastcall GameConfig_Object3C(const GameConfig* self, void*) {
    return &self->index_servers;
}

// Purpose: Gives the address of the configuration's string at +0x14.
const msvc6::String* __fastcall GameConfig_String14(const GameConfig* self, void*) {
    return &self->player_name;
}

// Purpose: Whether DirectPlay (needed for multiplayer) was found at startup.
std::uint32_t __fastcall GameConfig_HasDirectPlay(const GameConfig* self, void*) {
    return self->directplay != 0 ? 1 : 0;
}

// Purpose: The base height of the dialog fonts (15 unless the registry
// says otherwise, probably).
std::uint32_t __fastcall GameConfig_FontSize(const GameConfig* self, void*) {
    return self->font_size;
}

// Purpose: Looks for the game CD `which` (or a group of them, -1..-3) by
// value; GameConfig::FindCD 0x4131d0 does the work and may change its copy.
std::uint32_t __fastcall GameConfig_FindCDByValue(GameConfig* self, void*, std::int32_t which) {
    using FindFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx, std::int32_t* which);
    return self->FindCD(&which);
}


S3RE_HOOK(0x004120a0, GameConfig_Dword28, decltype(&GameConfig_Dword28), Original_GameConfig_Dword28, GameConfig_Dword28);
S3RE_HOOK(0x00412310, GameConfig_ScrollMode, decltype(&GameConfig_ScrollMode), Original_GameConfig_ScrollMode, GameConfig_ScrollMode);
S3RE_HOOK(0x00412320, GameConfig_ScrollSpeed, decltype(&GameConfig_ScrollSpeed), Original_GameConfig_ScrollSpeed, GameConfig_ScrollSpeed);
S3RE_HOOK(0x00412330, GameConfig_BuildHelp, decltype(&GameConfig_BuildHelp), Original_GameConfig_BuildHelp, GameConfig_BuildHelp);
S3RE_HOOK(0x00412370, GameConfig_ColorBits, decltype(&GameConfig_ColorBits), Original_GameConfig_ColorBits, GameConfig_ColorBits);
S3RE_HOOK(0x00412340, GetMemberDword84, decltype(&GetMemberDword84), Original_GetMemberDword84, GetMemberDword84);
S3RE_HOOK(0x00412350, GetMemberDword8C, decltype(&GetMemberDword8C), Original_GetMemberDword8C, GetMemberDword8C);
S3RE_HOOK(0x00412360, GetMemberDword90, decltype(&GetMemberDword90), Original_GetMemberDword90, GetMemberDword90);
S3RE_HOOK(0x004120b0, GameConfig_SetDword28, decltype(&GameConfig_SetDword28), Original_GameConfig_SetDword28, GameConfig_SetDword28);
S3RE_HOOK(0x004120c0, GameConfig_SetDword2C, decltype(&GameConfig_SetDword2C), Original_GameConfig_SetDword2C, GameConfig_SetDword2C);
S3RE_HOOK(0x004120d0, GameConfig_HasDirectDraw, decltype(&GameConfig_HasDirectDraw), Original_GameConfig_HasDirectDraw, GameConfig_HasDirectDraw);
S3RE_HOOK(0x004120f0, GameConfig_HasDirectInput, decltype(&GameConfig_HasDirectInput), Original_GameConfig_HasDirectInput, GameConfig_HasDirectInput);
S3RE_HOOK(0x00412100, GameConfig_Byte39, decltype(&GameConfig_Byte39), Original_GameConfig_Byte39, GameConfig_Byte39);
S3RE_HOOK(0x00412270, GameConfig_Byte24, decltype(&GameConfig_Byte24), Original_GameConfig_Byte24, GameConfig_Byte24);
S3RE_HOOK(0x00412290, GameConfig_Byte58, decltype(&GameConfig_Byte58), Original_GameConfig_Byte58, GameConfig_Byte58);
S3RE_HOOK(0x004122a0, GameConfig_Byte59, decltype(&GameConfig_Byte59), Original_GameConfig_Byte59, GameConfig_Byte59);
S3RE_HOOK(0x004122b0, GameConfig_Byte5A, decltype(&GameConfig_Byte5A), Original_GameConfig_Byte5A, GameConfig_Byte5A);
S3RE_HOOK(0x004122c0, GameConfig_Byte5B, decltype(&GameConfig_Byte5B), Original_GameConfig_Byte5B, GameConfig_Byte5B);
S3RE_HOOK(0x004122e0, GameConfig_Byte5C, decltype(&GameConfig_Byte5C), Original_GameConfig_Byte5C, GameConfig_Byte5C);
S3RE_HOOK(0x004122d0, GameConfig_Byte5D, decltype(&GameConfig_Byte5D), Original_GameConfig_Byte5D, GameConfig_Byte5D);
S3RE_HOOK(0x00412810, GameConfig_Byte5E, decltype(&GameConfig_Byte5E), Original_GameConfig_Byte5E, GameConfig_Byte5E);
S3RE_HOOK(0x00412820, GameConfig_Byte5F, decltype(&GameConfig_Byte5F), Original_GameConfig_Byte5F, GameConfig_Byte5F);
S3RE_HOOK(0x00412800, GameConfig_Byte6C, decltype(&GameConfig_Byte6C), Original_GameConfig_Byte6C, GameConfig_Byte6C);
S3RE_HOOK(0x00414020, GameConfig_Byte15A, decltype(&GameConfig_Byte15A), Original_GameConfig_Byte15A, GameConfig_Byte15A);
S3RE_HOOK(0x00412280, GameConfig_SetByte24, decltype(&GameConfig_SetByte24), Original_GameConfig_SetByte24, GameConfig_SetByte24);
using ConfigFieldSetFn = decltype(&GameConfig_SetByte5C);
S3RE_HOOK(0x004122f0, GameConfig_SetByte5C, ConfigFieldSetFn, Original_GameConfig_SetByte5C, GameConfig_SetByte5C);
S3RE_HOOK(0x00414040, GameConfig_SetByte189, decltype(&GameConfig_SetByte189), Original_GameConfig_SetByte189, GameConfig_SetByte189);
S3RE_HOOK(0x00412110, GameConfig_Object3C, decltype(&GameConfig_Object3C), Original_GameConfig_Object3C, GameConfig_Object3C);
S3RE_HOOK(0x00412120, GameConfig_String14, decltype(&GameConfig_String14), Original_GameConfig_String14, GameConfig_String14);
S3RE_HOOK(0x004120e0, GameConfig_HasDirectPlay, decltype(&GameConfig_HasDirectPlay), Original_GameConfig_HasDirectPlay, GameConfig_HasDirectPlay);
S3RE_HOOK(0x004131a0, GameConfig_FontSize, decltype(&GameConfig_FontSize), Original_GameConfig_FontSize, GameConfig_FontSize);
using FindCDByValueFn = decltype(&GameConfig_FindCDByValue);
S3RE_HOOK(0x004131b0, GameConfig_FindCDByValue, FindCDByValueFn, Original_GameConfig_FindCDByValue,
          GameConfig_FindCDByValue);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

enum class Kind { Get32, Get8, Set32, Set8, Address, Folded };

struct Accessor {
    const char* name;
    Kind kind;
    const void* original;
    const void* ours;
};

// Wrong versions for the harness check.
std::uint32_t __fastcall WrongDword28(const GameConfig* self, void*) {
    return self->dword2c;
}
std::uint32_t __fastcall WrongSetByte5C(GameConfig* self, void*, std::uint32_t value) {
    self->bytes58[5] = static_cast<std::uint8_t>(value);
    return value & 0xff;
}
std::uint32_t __fastcall WrongHasDirectPlay(const GameConfig* self, void*) {
    return self->directplay;
}

template <typename T>
const void* Fn(T function) {
    return reinterpret_cast<const void*>(test::AnyFunction(function).address());
}

std::vector<Accessor> Accessors() {
    return {
        {"GameConfig_Dword28", Kind::Get32, Fn(Original_GameConfig_Dword28), Fn(&GameConfig_Dword28)},
        {"GameConfig_ScrollMode", Kind::Get32, Fn(Original_GameConfig_ScrollMode), Fn(&GameConfig_ScrollMode)},
        {"GameConfig_ScrollSpeed", Kind::Get32, Fn(Original_GameConfig_ScrollSpeed), Fn(&GameConfig_ScrollSpeed)},
        {"GameConfig_BuildHelp", Kind::Get32, Fn(Original_GameConfig_BuildHelp), Fn(&GameConfig_BuildHelp)},
        {"GameConfig_ColorBits", Kind::Get32, Fn(Original_GameConfig_ColorBits), Fn(&GameConfig_ColorBits)},
        {"GetMemberDword84", Kind::Folded, Fn(Original_GetMemberDword84), Fn(&GetMemberDword84)},
        {"GetMemberDword8C", Kind::Folded, Fn(Original_GetMemberDword8C), Fn(&GetMemberDword8C)},
        {"GetMemberDword90", Kind::Folded, Fn(Original_GetMemberDword90), Fn(&GetMemberDword90)},
        {"GameConfig_SetDword28", Kind::Set32, Fn(Original_GameConfig_SetDword28), Fn(&GameConfig_SetDword28)},
        {"GameConfig_SetDword2C", Kind::Set32, Fn(Original_GameConfig_SetDword2C), Fn(&GameConfig_SetDword2C)},
        {"GameConfig_HasDirectDraw", Kind::Get8, Fn(Original_GameConfig_HasDirectDraw), Fn(&GameConfig_HasDirectDraw)},
        {"GameConfig_HasDirectInput", Kind::Get8, Fn(Original_GameConfig_HasDirectInput), Fn(&GameConfig_HasDirectInput)},
        {"GameConfig_Byte39", Kind::Get8, Fn(Original_GameConfig_Byte39), Fn(&GameConfig_Byte39)},
        {"GameConfig_Byte24", Kind::Get8, Fn(Original_GameConfig_Byte24), Fn(&GameConfig_Byte24)},
        {"GameConfig_Byte58", Kind::Get8, Fn(Original_GameConfig_Byte58), Fn(&GameConfig_Byte58)},
        {"GameConfig_Byte59", Kind::Get8, Fn(Original_GameConfig_Byte59), Fn(&GameConfig_Byte59)},
        {"GameConfig_Byte5A", Kind::Get8, Fn(Original_GameConfig_Byte5A), Fn(&GameConfig_Byte5A)},
        {"GameConfig_Byte5B", Kind::Get8, Fn(Original_GameConfig_Byte5B), Fn(&GameConfig_Byte5B)},
        {"GameConfig_Byte5C", Kind::Get8, Fn(Original_GameConfig_Byte5C), Fn(&GameConfig_Byte5C)},
        {"GameConfig_Byte5D", Kind::Get8, Fn(Original_GameConfig_Byte5D), Fn(&GameConfig_Byte5D)},
        {"GameConfig_Byte5E", Kind::Get8, Fn(Original_GameConfig_Byte5E), Fn(&GameConfig_Byte5E)},
        {"GameConfig_Byte5F", Kind::Get8, Fn(Original_GameConfig_Byte5F), Fn(&GameConfig_Byte5F)},
        {"GameConfig_Byte6C", Kind::Get8, Fn(Original_GameConfig_Byte6C), Fn(&GameConfig_Byte6C)},
        {"GameConfig_Byte15A", Kind::Get8, Fn(Original_GameConfig_Byte15A), Fn(&GameConfig_Byte15A)},
        {"GameConfig_SetByte24", Kind::Set8, Fn(Original_GameConfig_SetByte24), Fn(&GameConfig_SetByte24)},
        {"GameConfig_SetByte5C", Kind::Set8, Fn(Original_GameConfig_SetByte5C), Fn(&GameConfig_SetByte5C)},
        {"GameConfig_SetByte189", Kind::Set8, Fn(Original_GameConfig_SetByte189), Fn(&GameConfig_SetByte189)},
        {"GameConfig_Object3C", Kind::Address, Fn(Original_GameConfig_Object3C), Fn(&GameConfig_Object3C)},
        {"GameConfig_String14", Kind::Address, Fn(Original_GameConfig_String14), Fn(&GameConfig_String14)},
        {"GameConfig_HasDirectPlay", Kind::Get32, Fn(Original_GameConfig_HasDirectPlay), Fn(&GameConfig_HasDirectPlay)},
        {"GameConfig_FontSize", Kind::Get32, Fn(Original_GameConfig_FontSize), Fn(&GameConfig_FontSize)},
    };
}

using FoldedGetFn = std::uint32_t(__fastcall*)(const void* self, void* edx);

// Every accessor on random objects (getters compare EAX, AL for the byte
// ones; setters also the object afterwards).
bool CompareAccessors(test::Context& ctx, const std::vector<Accessor>& accessors, int cases) {
    std::vector<std::uint8_t> a(0x200), b(0x200);
    for (const Accessor& accessor : accessors) {
        for (int i = 0; i < cases; ++i) {
            ctx.rng().Fill(a.data(), a.size());
            b = a;
            const std::uint32_t value = ctx.rng().Next32();
            std::uint32_t ea = 0, eb = 0;
            std::uint32_t mask = 0xffffffff;
            switch (accessor.kind) {
            case Kind::Get32:
            case Kind::Get8:
            case Kind::Folded:
                ea = reinterpret_cast<FoldedGetFn>(accessor.original)(a.data(), nullptr);
                eb = reinterpret_cast<FoldedGetFn>(accessor.ours)(b.data(), nullptr);
                mask = accessor.kind == Kind::Get8 ? 0xff : 0xffffffff;
                break;
            case Kind::Address:
                ea = reinterpret_cast<FoldedGetFn>(accessor.original)(a.data(), nullptr) -
                     static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(a.data()));
                eb = reinterpret_cast<FoldedGetFn>(accessor.ours)(b.data(), nullptr) -
                     static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(b.data()));
                break;
            case Kind::Set32:
            case Kind::Set8:
                ea = reinterpret_cast<ConfigFieldSetFn>(accessor.original)(reinterpret_cast<GameConfig*>(a.data()),
                                                                          nullptr, value);
                eb = reinterpret_cast<ConfigFieldSetFn>(accessor.ours)(reinterpret_cast<GameConfig*>(b.data()),
                                                                      nullptr, value);
                mask = accessor.kind == Kind::Set8 ? 0xff : 0xffffffff;
                break;
            }
            if (!S3RE_EXPECT_EQ(ea & mask, eb & mask) || !S3RE_EXPECT_MEM_EQ(a.data(), b.data(), a.size())) {
                ctx.Fail(__FILE__, __LINE__, "  %s case %d", accessor.name, i);
                return false;
            }
        }
    }
    return true;
}

// FindCDByValue with FindCD 0x4131d0 replaced by a recording stub that
// reads the value through the pointer it gets, overwrites it (as FindCD
// does when it finds a CD) and returns a mix of it: compared are EAX, the
// stub's ECX and the value it read.
std::uint32_t CompareFindCDByValue(test::Context& ctx, FindCDByValueFn candidate, int cases) {
    std::uint32_t failures = 0;
    std::vector<std::uint8_t> config(0x200);
    for (int i = 0; i < cases; ++i) {
        const auto which = static_cast<std::int32_t>(ctx.rng().Chance(1, 2) ? ctx.rng().Below(8) - 3 : ctx.rng().Next32());
        std::uint32_t results[2] = {};
        std::vector<test::StubCall> calls[2];
        for (int run = 0; run < 2; ++run) {
            test::CalleeStubs stubs;
            stubs.SetWorld(reinterpret_cast<CGameData*>(config.data()));
            stubs.Install<1, 0x004131d0>([](CGameData*, std::uint32_t, const std::uint32_t* args) {
                auto* value = reinterpret_cast<std::int32_t*>(static_cast<std::uintptr_t>(args[0]));
                const auto read = static_cast<std::uint32_t>(*value);
                *value = 7;
                return read * 2654435761u;
            });
            const FindCDByValueFn fn = run == 0 ? Original_GameConfig_FindCDByValue : candidate;
            results[run] = fn(reinterpret_cast<GameConfig*>(config.data()), nullptr, which);
            calls[run] = stubs.Take();
            for (test::StubCall& call : calls[run]) {
                call.args[0] = 0;  // the address of the function's own copy (its stack)
            }
        }
        if (!S3RE_EXPECT_EQ(results[0], results[1]) || !S3RE_EXPECT(calls[0] == calls[1])) {
            ctx.Fail(__FILE__, __LINE__, "  FindCDByValue(%d)", which);
            ++failures;
        }
    }
    return failures;
}

// Wrong: passes which + 1.
std::uint32_t __fastcall WrongFindCDByValue(GameConfig* self, void* edx, std::int32_t which) {
    return GameConfig_FindCDByValue(self, edx, which + 1);
}

}  // namespace

S3RE_TEST(GameConfigFindCDByValue_MatchesOriginal) {
    CompareFindCDByValue(ctx, &GameConfig_FindCDByValue, 300);
}

S3RE_TEST(GameConfigFindCDByValue_ComparisonDetectsWrongImplementation) {
    test::Context quiet("wrong", 5, true);
    S3RE_EXPECT(CompareFindCDByValue(quiet, &WrongFindCDByValue, 50) > 0);
}

S3RE_TEST(GameConfigFields_MatchOriginal) {
    CompareAccessors(ctx, Accessors(), 300);
}

S3RE_TEST(GameConfigFields_ComparisonDetectsWrongImplementation) {
    const struct {
        const char* name;
        const void* wrong;
    } kWrong[] = {
        {"GameConfig_Dword28", reinterpret_cast<const void*>(&WrongDword28)},
        {"GameConfig_SetByte5C", reinterpret_cast<const void*>(&WrongSetByte5C)},
        {"GameConfig_HasDirectPlay", reinterpret_cast<const void*>(&WrongHasDirectPlay)},
    };
    for (const auto& wrong : kWrong) {
        std::vector<Accessor> accessors;
        for (Accessor accessor : Accessors()) {
            if (std::strcmp(accessor.name, wrong.name) == 0) {
                accessor.ours = wrong.wrong;
                accessors.push_back(accessor);
            }
        }
        test::Context quiet("wrong", 5, true);
        if (!S3RE_EXPECT(accessors.size() == 1 && !CompareAccessors(quiet, accessors, 300))) {
            ctx.Fail(__FILE__, __LINE__, "  the wrong %s was not caught", wrong.name);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

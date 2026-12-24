// Member getters that the linker shares between classes (identical code is
// folded into one function, so the names are by field offset).
//
// GetMemberDword64 (0x0049f510): thiscall () -> dword at this+0x64 (mov
//   eax, [ecx+0x64]; ret). Callers use it on the config object 0x7a7af0
//   (NotifyLocalPlayer: the notification level setting, probably), on the
//   game settings and on menu/network objects.
// GetMemberByte189 (0x00414030): thiscall () -> byte at this+0x189 in AL
//   (mov al, [ecx+0x189]; ret; the rest of EAX is the caller's, but every
//   caller uses only AL; ours returns the byte zero-extended). Callers:
//   MinerJobDig 0x4fa220 and UpdateSoldier 0x50e9f0 on the config object
//   (next to the campaign mission number), menu code 0x474010, 0x475640.
// GetMemberDword10 (0x0049f4d0), GetMemberDword14 (0x0049f590),
// GetMemberDword5C (0x0049f350): thiscall () -> the dword at +0x10, +0x14,
//   +0x5c (session 55). On a DirkPlayer: +0x10, the party +0x14 and the
//   type +0x5c (GameSettings::SaveSetup's getters); +0x10 is also the error
//   code of a CMapFile stream (CMapFile::GetError tail-jumps to 0x49f4d0),
//   and network and menu objects use them.
// GetMemberDword70 (0x0049dec0, was Net_sub_49dec0; wip/logic-r4): thiscall
//   () -> the dword at +0x70. On the config object the screen layout
//   setting (Render_sub_4c6d40 passes it to SetScreenLayout); network and
//   menu code use it on their objects.
// GetMemberByte68 (0x0049f580): thiscall () -> the byte at +0x68 in AL (the
//   rest of EAX is the caller's; all three callers, 0x4336ac, 0x47199c,
//   0x48df64, use only AL; ours zero-extends). On a DirkPlayer: the
//   race byte.
// Dirk::CPlayer::SavedValues (0x0049fed0): thiscall (a*, b*, c*) ret 0xc:
//   *a = +0xa8, *b = +0xac, *c = +0xb0. EAX ends as the dword at +0xb0;
//   its three callers (0x4336c8, 0x471a0b, 0x48dfc3) don't read it, ours
//   returns the same value anyway.
// Folded_GetMember4 (0x00618250, Win32\Registry.cpp's unit; wip/console-r13):
//   thiscall () -> the dword at +4 (132 direct call sites, e.g. a CFile's
//   handle (CWin32Handle +4); also slot 1 of PaintLib's CTextException
//   vtable and the target of the adjustor thunks 0x5dc1b0 / 0x601500).
// All bodies are followed by nop padding, which Detours uses (CLAUDE.md,
// "Detours and tiny functions").

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/framework/win32_internet_layout.h"
#include "game/globals.h"
#include "game/net/event_file_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/net_help_layout.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Purpose: Reads a dword setting of an object (the same code serves several classes), e.g. the
// notification level in the game's configuration.
std::uint32_t __fastcall GetMemberDword64(const DirkPlayer* self, void*) {
    return self->race;
}

// Purpose: Reads a byte setting of an object (the same code serves several classes), e.g. a flag in
// the game's configuration that the mines and soldiers check together with the campaign mission.
// The original only loads AL; every caller uses only AL (test al, al, or a byte argument), so the
// upper bytes are zero here.
std::uint8_t __fastcall GetMemberByte189(const GameConfig* self, void*) {
    return self->unk189;
}

// Purpose: Reads a dword field of an object (the same code serves many classes), e.g. the
// Windows handle of a file or another handle object.
std::uint32_t __fastcall Folded_GetMember4(const framework::LobbyIdObject* self, void*) {
    return self->id;
}

// Purpose: Reads a dword field of an object (the same code serves several classes): a player
// setup's +0x10 value for the savegame, the error code of a map file's stream.
std::uint32_t __fastcall GetMemberDword10(const DirkPlayer* self, void*) {
    return self->value10;
}

// Purpose: Reads a dword field of an object (several classes), e.g. a player setup's party.
std::uint32_t __fastcall GetMemberDword14(const DirkPlayer* self, void*) {
    return self->party;
}

// Purpose: Reads a dword field of an object (several classes), e.g. a player setup's type (human,
// computer).
std::uint32_t __fastcall GetMemberDword5C(const DirkPlayer* self, void*) {
    return self->type;
}

// Purpose: Reads a dword field of an object (several classes), e.g. the screen layout setting of
// the game's configuration.
std::uint32_t __fastcall GetMemberDword70(const DirkPlayer* self, void*) {
    return self->party70;
}

// Purpose: Reads a byte field of an object (several classes), e.g. a player setup's race byte.
// The original only loads AL; every caller uses only AL, so the upper bytes are zero here.
std::uint8_t __fastcall GetMemberByte68(const DirkPlayer* self, void*) {
    return self->race_byte;
}

using SavedValuesFn = std::uint32_t(__fastcall*)(DirkPlayer* self, void* edx, std::uint32_t* a, std::uint32_t* b,
                                                 std::uint32_t* c);

// Purpose: Gives three values of a player setup that the savegame and the setup dialogs store
// (probably start-position data from the map).
std::uint32_t __fastcall DirkPlayer_SavedValues(DirkPlayer* self, void*, std::uint32_t* a, std::uint32_t* b,
                                                     std::uint32_t* c) {
    *a = self->saved_values[0];
    *b = self->saved_values[1];
    *c = self->saved_values[2];
    return self->saved_values[2];
}

S3RE_HOOK(0x00618250, Folded_GetMember4, decltype(&Folded_GetMember4), Original_Folded_GetMember4, Folded_GetMember4);

// The same function (0x618250) as the handle getters of the classes whose
// +4 is a handle or a pointer (S3RE_FOLDED, game/call.h; the methods
// GetHandle / GetData of class_methods.py's SHARED_GETTERS):
// Purpose: A window's handle (CWindowBase +4).
HWND __fastcall CWindowBase_GetHandle(const framework::CWindowBase* self, void*) {
    return self->window;
}
S3RE_FOLDED(0x00618250, Folded_GetMember4, CWindowBase_GetHandle);

// Purpose: The Windows handle of a handle object (a file, an event, a thread).
framework::Win32Handle __fastcall CWin32Handle_GetHandle(const framework::CWin32Handle* self, void*) {
    return self->handle;
}
S3RE_FOLDED(0x00618250, Folded_GetMember4, CWin32Handle_GetHandle);

// Purpose: The open registry key (null: none).
HKEY __fastcall CRegistryKey_GetHandle(const framework::CRegistryKey* self, void*) {
    return self->key;
}
S3RE_FOLDED(0x00618250, Folded_GetMember4, CRegistryKey_GetHandle);

// Purpose: The WinINet handle of an internet handle object.
void* __fastcall CInternetHandle_GetHandle(const framework::CInternetHandle* self, void*) {
    return self->handle;
}
S3RE_FOLDED(0x00618250, Folded_GetMember4, CInternetHandle_GetHandle);

// Purpose: The bytes of a memory block (the lobby's buffers).
std::uint8_t* __fastcall CMemoryBlock_GetData(const framework::CMemoryBlock* self, void*) {
    return self->data;
}
S3RE_FOLDED(0x00618250, Folded_GetMember4, CMemoryBlock_GetData);

// The lobby's records, whose +4 is an id, and a player setup:
// Purpose: A lobby group's id.
std::uint32_t __fastcall LobbyGroup_GetId(const lobby::Group* self, void*) { return self->id; }
S3RE_FOLDED(0x00618250, Folded_GetMember4, LobbyGroup_GetId);

// Purpose: A lobby player's id.
std::uint32_t __fastcall LobbyPlayer_GetId(const lobby::Player* self, void*) { return self->id; }
S3RE_FOLDED(0x00618250, Folded_GetMember4, LobbyPlayer_GetId);

// Purpose: The value of a lobby status message (0: the request failed; the
// reason of a disconnection).
std::uint32_t __fastcall StatusMessage_GetValue(const lobby::StatusMessage* self, void*) { return self->value; }
S3RE_FOLDED(0x00618250, Folded_GetMember4, StatusMessage_GetValue);

// Purpose: A chat message's first number.
std::uint32_t __fastcall ChatMessage_GetMember4(const lobby::ChatMessage* self, void*) { return self->unk04; }
S3RE_FOLDED(0x00618250, Folded_GetMember4, ChatMessage_GetMember4);

// Purpose: The second id of a player setup ("SLOT: Ids").
std::uint32_t __fastcall DirkPlayer_NetPlayerId(const DirkPlayer* self, void*) { return self->id04; }
S3RE_FOLDED(0x00618250, Folded_GetMember4, DirkPlayer_NetPlayerId);

// The other getters under the types of their other callers:
// Purpose: How much the game's configuration wants to be told (0x4fec10).
std::uint32_t __fastcall GameConfig_NotificationLevel(const GameConfig* self, void*) {
    return self->notification_level;
}
S3RE_FOLDED(0x0049f510, GetMemberDword64, GameConfig_NotificationLevel);

// Purpose: The bytes an FTP session has received.
std::uint32_t __fastcall CFTPSession_BytesReceived(const framework::CFTPSession* self, void*) {
    return self->bytesReceived;
}
S3RE_FOLDED(0x0049f4d0, GetMemberDword10, CFTPSession_BytesReceived);

// Purpose: The number kept with a network request (when it was sent).
std::uint32_t __fastcall CRequestType_GetValue(const net::CRequestType* self, void*) { return self->value; }
S3RE_FOLDED(0x0049f4d0, GetMemberDword10, CRequestType_GetValue);

// Purpose: The address a block of protocol messages goes to or came from.
lobby::SocketAddress* __fastcall CLMMessageBlock_GetAddress(const framework::CLMMessageBlock* self, void*) {
    return self->key;
}
S3RE_FOLDED(0x0049f590, GetMemberDword14, CLMMessageBlock_GetAddress);

// Purpose: The screen layout of the game's configuration.
std::uint32_t __fastcall GameConfig_ScreenLayout(const GameConfig* self, void*) { return self->screen_layout; }
S3RE_FOLDED(0x0049dec0, GetMemberDword70, GameConfig_ScreenLayout);

// Purpose: The last step in the header of a recorded game's event file.
std::uint32_t __fastcall CEventFile_GetLastStep(const net::CEventFile* self, void*) { return self->header[1]; }
S3RE_FOLDED(0x0049dec0, GetMemberDword70, CEventFile_GetLastStep);

S3RE_HOOK(0x0049f4d0, GetMemberDword10, decltype(&GetMemberDword10), Original_GetMemberDword10, GetMemberDword10);
S3RE_HOOK(0x0049f590, GetMemberDword14, decltype(&GetMemberDword14), Original_GetMemberDword14, GetMemberDword14);
S3RE_HOOK(0x0049f350, GetMemberDword5C, decltype(&GetMemberDword5C), Original_GetMemberDword5C, GetMemberDword5C);
S3RE_HOOK(0x0049dec0, GetMemberDword70, decltype(&GetMemberDword70), Original_GetMemberDword70, GetMemberDword70);
S3RE_HOOK(0x0049f580, GetMemberByte68, decltype(&GetMemberByte68), Original_GetMemberByte68, GetMemberByte68);
S3RE_HOOK(0x0049fed0, DirkPlayer_SavedValues, decltype(&DirkPlayer_SavedValues), Original_DirkPlayer_SavedValues,
          DirkPlayer_SavedValues);
S3RE_HOOK(0x0049f510, GetMemberDword64, decltype(&GetMemberDword64), Original_GetMemberDword64, GetMemberDword64);
S3RE_HOOK(0x00414030, GetMemberByte189, decltype(&GetMemberByte189), Original_GetMemberByte189, GetMemberByte189);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

S3RE_TEST(GetMemberDword64_MatchesOriginal) {
    std::vector<std::uint8_t> object(0x200);
    for (int i = 0; i < 1000; ++i) {
        ctx.rng().Fill(object.data(), object.size());
        S3RE_EXPECT_EQ(Original_GetMemberDword64(test::AnyPointer(object.data()), nullptr), GetMemberDword64(test::AnyPointer(object.data()), nullptr));
    }
}

S3RE_TEST(GetMemberByte189_MatchesOriginal) {
    std::vector<std::uint8_t> object(0x200);
    for (int i = 0; i < 1000; ++i) {
        ctx.rng().Fill(object.data(), object.size());
        S3RE_EXPECT_EQ(Original_GetMemberByte189(test::AnyPointer(object.data()), nullptr),
                       GetMemberByte189(test::AnyPointer(object.data()), nullptr));
    }
}

namespace {

// The folded getters on random objects; `mask` is the part of EAX compared.
template <typename Getter>
void CompareFolded(test::Context& ctx, Getter original, Getter ours, std::uint32_t mask) {
    std::vector<std::uint8_t> object(0x200);
    for (int i = 0; i < 1000; ++i) {
        ctx.rng().Fill(object.data(), object.size());
        if (!S3RE_EXPECT_EQ(original(test::AnyPointer(object.data()), nullptr) & mask, ours(test::AnyPointer(object.data()), nullptr) & mask)) {
            return;
        }
    }
}

void CompareSavedValues(test::Context& ctx, SavedValuesFn ours) {
    std::vector<std::uint8_t> object(0x200);
    for (int i = 0; i < 1000; ++i) {
        ctx.rng().Fill(object.data(), object.size());
        std::uint32_t a[4] = {}, b[4] = {};
        ctx.rng().Fill(a, sizeof(a));
        std::memcpy(b, a, sizeof(a));
        // The outputs may overlap (the same address twice).
        const std::uint32_t pick = ctx.rng().Below(3);
        const std::uint32_t ea =
            Original_DirkPlayer_SavedValues(reinterpret_cast<DirkPlayer*>(object.data()), nullptr, &a[0], &a[1 + pick % 2], &a[pick]);
        const std::uint32_t eb = ours(test::AnyPointer(object.data()), nullptr, &b[0], &b[1 + pick % 2], &b[pick]);
        if (!S3RE_EXPECT(ea == eb && std::memcmp(a, b, sizeof(a)) == 0)) {
            return;
        }
    }
}

// Wrong: the second output gets the third value.
std::uint32_t __fastcall WrongSavedValues(DirkPlayer* self, void*, std::uint32_t* a, std::uint32_t* b,
                                          std::uint32_t* c) {
    *a = self->saved_values[0];
    *b = self->saved_values[2];
    *c = self->saved_values[2];
    return self->saved_values[2];
}

}  // namespace

S3RE_TEST(Folded_GetMember4_MatchesOriginal) {
    CompareFolded(ctx, Original_Folded_GetMember4, &Folded_GetMember4, 0xffffffff);
}
S3RE_TEST(GetMemberDword10_MatchesOriginal) {
    CompareFolded(ctx, Original_GetMemberDword10, &GetMemberDword10, 0xffffffff);
}
S3RE_TEST(GetMemberDword14_MatchesOriginal) {
    CompareFolded(ctx, Original_GetMemberDword14, &GetMemberDword14, 0xffffffff);
}
S3RE_TEST(GetMemberDword5C_MatchesOriginal) {
    CompareFolded(ctx, Original_GetMemberDword5C, &GetMemberDword5C, 0xffffffff);
}
S3RE_TEST(GetMemberDword70_MatchesOriginal) {
    CompareFolded(ctx, Original_GetMemberDword70, &GetMemberDword70, 0xffffffff);
}
S3RE_TEST(GetMemberByte68_MatchesOriginal) {
    CompareFolded(ctx, Original_GetMemberByte68, &GetMemberByte68, 0xff);
}
S3RE_TEST(FoldedGetters_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareFolded(probe, Original_GetMemberDword10, &GetMemberDword14, 0xffffffff);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(DirkPlayer_SavedValues_MatchesOriginal) {
    CompareSavedValues(ctx, &DirkPlayer_SavedValues);
}
S3RE_TEST(DirkPlayer_SavedValues_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareSavedValues(probe, &WrongSavedValues);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

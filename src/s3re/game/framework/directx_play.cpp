// The DirectPlay wrapper of the framework (DirectX\Ddraw.cpp range, names
// from RTTI and the "where" strings): DirectX::CDirectPlay, which owns the
// IDirectPlay4A and IDirectPlayLobby3A interfaces and turns every failed
// call into a CDirectPlayException (ThrowIfDPFailed 0x5bb890), and the
// network player record DirectX::CPlayer. Layouts: framework_layout.h;
// COM slots are byte offsets into the interface's vtable (dplay.h /
// dplobby.h: IDirectPlay4 and IDirectPlayLobby3).
//
// CDirectPlay:
//   CDirectPlay (0x005c0700): play, lobby, version = 0; vtable 0x65ce3c.
//     EAX = this.
//   ~CDirectPlay (0x005c0740): vtable; Release (0x5c2030, the folded
//     IUnknown::Release of +4 that sets +4 = 0) if play is set; DPLDisconnect
//     if lobby is set. EAX: DPLDisconnect's, else the 0 tested.
//   Connect (0x005c0770, was Render_sub_5c0770): DPConnect; try {
//     DPLConnect } catch (...) { Release; throw; } (the try state is set only
//     after DPConnect). EAX: DPLConnect's.
//   Disconnect (0x005c07d0, was Render_sub_5c07d0): DPLDisconnect, then
//     Release. EAX = Release's.
//   DPConnect (0x005c07f0): CoCreateInstance(CLSID_DirectPlay 0x65b4d8, 0,
//     CLSCTX_ALL, IID_IDirectPlay4A 0x65b4c8, &local) checked as
//     "CDirectPlay::DPConnect"; version = 4; play = local. `local` starts as
//     the stack slot that held ECX (this): a creator that succeeds without
//     writing it leaves `this` in play (kept). EAX: ThrowIfDPFailed's.
//   DPLConnect (0x005c0830, was Render_sub_5c0830): the same with
//     CLSID_DirectPlayLobby 0x65b598 and IID_IDirectPlayLobby3A 0x65b568
//     into lobby, checked as "CDirectPlay::DPLConnect" (version unchanged).
//   DPLDisconnect (0x005c0870, was Render_sub_5c0870): IUnknown::Release of
//     lobby (not checked, no null test), lobby = 0. EAX = Release's.
//   DPLConnectApplication (0x005c0af0, was Render_sub_5c0af0): (flags) ret
//     4: IDirectPlayLobby::Connect(flags, &slot, 0) (slot 0x0c) into the
//     argument's own stack slot, checked as ".1"; QueryInterface(
//     IID_IDirectPlay4A, &local) of that IDirectPlay2 (slot 0, `local` the
//     slot that held ECX) checked as ".2"; IUnknown::Release of the
//     IDirectPlay2; play = local. EAX = Release's.
//   The DP* and DPL* wrappers call one IDirectPlay4A (play) or
//     IDirectPlayLobby3A (lobby) method with their arguments and check its
//     result as "CDirectPlay::<name>". EAX: ThrowIfDPFailed's. DPEnumConnections
//     0x5c0890 (4 arguments, slot 0x8c), DPInitializeConnection 0x5c08d0
//     (2, 0x98), DPGetSessionDesc 0x5c0900 (2, 0x58), DPSetSessionDesc
//     0x5c0930 (2, 0x7c), DPDestroyPlayer 0x5c0960 (1, 0x24; DebugLog
//     "DPLAY: DestroyPlayer %x" first), DPSetPlayerData 0x5c09a0 (4, 0x74),
//     DPGetPlayerData 0x5c09e0 (4, 0x50), DPGetCaps 0x5c0a20 (2, 0x38);
//     lobby: DPLCreateCompoundAddress 0x5c0a50 (4, 0x38),
//     DPLGetConnectionSettings 0x5c0a90 (3, 0x20), DPLSetConnectionSettings
//     0x5c0ac0 (3, 0x30).
//   The original passes this + 4 in ECX to ThrowIfDPFailed, which is
//   stdcall and ignores it.
//
// CPlayer:
//   CPlayer() (0x005c0b50): directPlay, id = 0, both strings empty with the
//     top byte of ECX as allocator byte (an uninitialized local sharing the
//     saved ECX's slot); vtable 0x65ce44. EAX = this.
//   CPlayer(id, string name0c, string name1c) (0x005c0bb0, was
//     CPlayer_5c0bb0) ret 0x24: id; directPlay = 0; both strings made empty
//     (allocator byte: the low byte of id) and assigned the by-value
//     arguments (assign(x, 0, -1)); vtable; the arguments destroyed (split,
//     erase, free). EAX = this.
//   ~CPlayer (0x005c0d20): vtable; Clear (0x5c0ef0) if id is set; the
//     strings at +0x1c and +0xc destroyed (split, erase, free; inlined).
//     EAX = 0.
//   SetDirectPlay (0x005c0ee0, was Net_sub_5c0ee0) (p) ret 4: directPlay =
//     p. EAX = p.
//   GetName (0x005c0f20, was Net_sub_5c0f20): EAX = &name0c (4 bytes; the
//     int 3 padding after it takes the Detours jump).
//   GetPlayerData (0x005c0f30, slot 2) and SetPlayerData (0x005c0f50, was
//     Net_sub_5c0f50) (data, size, flags) ret 0xc: DPGetPlayerData /
//     DPSetPlayerData of directPlay with (id, data, size, flags). EAX: theirs.
//   GetDirectPlayVersion (0x005c0f70, was Net_sub_5c0f70): EAX =
//     directPlay->version (the original jumps to the folded getter 0x601270
//     with ECX = directPlay).
//   operator== (0x005c0f80) (const CPlayer& o) ret 4: AL = (id == o.id), the
//     upper bytes of EAX those of id.
//   operator< (0x005c0fa0) (const CPlayer& o) ret 4: case-folded copies of
//     both name0c (0x444580, a copy passed through the CRT's multi-byte
//     case mapping 0x61febf per character; o's first) compared with compare(0,
//     len, o's text (null: ""), o's len) (0x40a140); less: AL = 1; else the
//     same with name1c; else AL = (id < o.id) unsigned. The copies are
//     destroyed with the out-of-line erase (0x407b10) and _Tidy. The upper
//     bytes of EAX are those of the last call's result when a name decides
//     (callers, the Watcom sorted vector, test AL only; the specs mask EAX
//     to AL); 0 when the ids decide.

#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/directx_sound.h"

#include <windows.h>

#include <cstdint>
#include <initializer_list>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game::ui {
msvc6::String* __fastcall Lobby_ToUpperCopy(const msvc6::String* self, void*,
                                            msvc6::String* result);  // ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::int32_t __fastcall String_CompareChars(const String* self, void* /*edx*/, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);  // ../msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __stdcall DirectX_ThrowIfDPFailed(std::int32_t hr, const char* where);  // graphics/directx_surface.cpp
std::uint32_t __fastcall DirectX_CPlayer_Clear(framework::CPlayer* self, void* /*edx*/);            // framework/framework_helpers.cpp

namespace {

using framework::CDirectPlay;
using framework::CPlayer;
using framework::EraseAndFree;
using msvc6::String;

constexpr std::uintptr_t kThrowIfDPFailed = 0x005bb890;   // DirectX::ThrowIfDPFailed (hr, where) stdcall
constexpr std::uintptr_t kRelease = 0x005c2030;           // the folded Release of +4 (CDirectSoundBuffer::Release)
constexpr std::uintptr_t kDebugLog = 0x00428720;          // DebugLog (cdecl, printf style)
constexpr std::uintptr_t kPlayerClear = 0x005c0ef0;       // DirectX::CPlayer::Clear
constexpr std::uintptr_t kStringCopyOf = 0x00444580;      // Lobby_ToUpperCopy: upper-case copy of ECX into (result)
constexpr std::uintptr_t kStringCompare = 0x0040a140;     // std::string::compare(pos, n0, s, count)
const std::uintptr_t kGuidDirectPlay = g_clsidDirectPlay.address();
const std::uintptr_t kGuidDirectPlay4A = g_iidDirectPlay4A.address();
const std::uintptr_t kGuidDirectPlayLobby = g_clsidDirectPlayLobby.address();
const std::uintptr_t kGuidDirectPlayLobby3A = g_iidDirectPlayLobby3A.address();
constexpr std::uint32_t kAllContexts = 7;                 // CLSCTX_ALL
constexpr std::uint32_t kPlayVersion = 4;                 // IDirectPlay4

// COM methods (byte offsets into the interface's vtable).
constexpr std::uint32_t kQueryInterface = 0x00;
constexpr std::uint32_t kComRelease = 0x08;
constexpr std::uint32_t kPlayDestroyPlayer = 0x24;
constexpr std::uint32_t kPlayGetCaps = 0x38;
constexpr std::uint32_t kPlayGetPlayerData = 0x50;
constexpr std::uint32_t kPlayGetSessionDesc = 0x58;
constexpr std::uint32_t kPlaySetPlayerData = 0x74;
constexpr std::uint32_t kPlaySetSessionDesc = 0x7c;
constexpr std::uint32_t kPlayEnumConnections = 0x8c;
constexpr std::uint32_t kPlayInitializeConnection = 0x98;
constexpr std::uint32_t kLobbyConnect = 0x0c;
constexpr std::uint32_t kLobbyGetConnectionSettings = 0x20;
constexpr std::uint32_t kLobbySetConnectionSettings = 0x30;
constexpr std::uint32_t kLobbyCreateCompoundAddress = 0x38;

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);

CDirectPlay* AsPlay(void* self) { return static_cast<CDirectPlay*>(self); }
CPlayer* AsPlayer(void* self) { return static_cast<CPlayer*>(self); }

void* SlotValue(const void* self) { return const_cast<void*>(self); }

template <typename Fn>
Fn ComMethod(void* object, std::uint32_t offset) {
    return *reinterpret_cast<Fn*>(*static_cast<std::uint8_t**>(object) + offset);
}

// A COM method with its stack arguments; EAX = the HRESULT.
template <typename... Args>
std::int32_t ComCall(void* object, std::uint32_t offset, Args... args) {
    using Fn = std::int32_t(__stdcall*)(void* object, Args...);
    return ComMethod<Fn>(object, offset)(object, args...);
}

std::uint32_t ThrowIfFailed(std::int32_t hr, const char* where) {
    using Fn = std::uint32_t(__stdcall*)(std::int32_t hr, const char* where);
    return S3RE_CALL_AS(kThrowIfDPFailed, DirectX_ThrowIfDPFailed, Fn)(hr, where);
}

std::uint32_t ReleasePlay(void* self) {
    return S3RE_CALL_AS(kRelease, DirectX_CDirectSoundBuffer_Release, ThisFn)(self, nullptr);
}

const void* Guid(std::uintptr_t address) { return reinterpret_cast<const void*>(address); }

// CoCreateInstance(clsid, 0, CLSCTX_ALL, iid, &local), checked; `local`
// starts as `self` (the original's uninitialized local shares the slot of
// the saved ECX).
// EAX: ThrowIfDPFailed's.
std::uint32_t CreateChecked(void* self, std::uintptr_t clsid, std::uintptr_t iid, const char* where, void** created) {
    void* local = SlotValue(self);
    const std::int32_t hr = g_importCoCreateInstance.get()(Guid(clsid), nullptr, kAllContexts, Guid(iid), &local);
    const std::uint32_t result = ThrowIfFailed(hr, where);
    *created = local;
    return result;
}

}  // namespace

using DPThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using DPCtorFn = void*(__fastcall*)(void* self, void* edx);
using PlayerCtorFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t id, String name0c, String name1c);

void* __fastcall DirectX_CDirectPlay_Construct(void* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectPlay_Destroy(void* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectPlay_Connect(framework::CDirectPlay* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectPlay_Disconnect(framework::CDirectPlay* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectPlay_DPConnect(framework::CDirectPlay* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectPlay_DPLConnect(framework::CDirectPlay* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectPlay_DPLDisconnect(framework::CDirectPlay* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectPlay_DPLConnectApplication(framework::CDirectPlay* self, void* edx, std::uint32_t flags);
std::uint32_t __fastcall DirectX_CDirectPlay_DPEnumConnections(framework::CDirectPlay* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                               std::uint32_t c, std::uint32_t d);
std::uint32_t __fastcall DirectX_CDirectPlay_DPInitializeConnection(framework::CDirectPlay* self, void* edx, std::uint32_t a,
                                                                    std::uint32_t b);
std::uint32_t __fastcall DirectX_CDirectPlay_DPGetSessionDesc(framework::CDirectPlay* self, void* edx, std::uint32_t a, std::uint32_t b);
std::uint32_t __fastcall DirectX_CDirectPlay_DPSetSessionDesc(framework::CDirectPlay* self, void* edx, std::uint32_t a, std::uint32_t b);
std::uint32_t __fastcall DirectX_CDirectPlay_DPDestroyPlayer(framework::CDirectPlay* self, void* edx, std::uint32_t id);
std::uint32_t __fastcall DirectX_CDirectPlay_DPSetPlayerData(framework::CDirectPlay* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                             std::uint32_t c, std::uint32_t d);
std::uint32_t __fastcall DirectX_CDirectPlay_DPGetPlayerData(framework::CDirectPlay* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                             std::uint32_t c, std::uint32_t d);
std::uint32_t __fastcall DirectX_CDirectPlay_DPGetCaps(framework::CDirectPlay* self, void* edx, std::uint32_t a, std::uint32_t b);
std::uint32_t __fastcall DirectX_CDirectPlay_DPLCreateCompoundAddress(framework::CDirectPlay* self, void* edx, std::uint32_t a,
                                                                      std::uint32_t b, std::uint32_t c,
                                                                      std::uint32_t d);
std::uint32_t __fastcall DirectX_CDirectPlay_DPLGetConnectionSettings(framework::CDirectPlay* self, void* edx, std::uint32_t a,
                                                                      std::uint32_t b, std::uint32_t c);
std::uint32_t __fastcall DirectX_CDirectPlay_DPLSetConnectionSettings(framework::CDirectPlay* self, void* edx, std::uint32_t a,
                                                                      std::uint32_t b, std::uint32_t c);
void* __fastcall DirectX_CPlayer_ConstructDefault(void* self, void* edx);
void* __fastcall DirectX_CPlayer_Construct(void* self, void* edx, std::uint32_t id, String name0c, String name1c);
std::uint32_t __fastcall DirectX_CPlayer_Destroy(void* self, void* edx);
std::uint32_t __fastcall DirectX_CPlayer_SetDirectPlay(framework::CPlayer* self, void* edx, std::uint32_t directPlay);
std::uint32_t __fastcall DirectX_CPlayer_GetName(framework::CPlayer* self, void* edx);
std::uint32_t __fastcall DirectX_CPlayer_GetPlayerData(framework::CPlayer* self, void* edx, std::uint32_t data, std::uint32_t size,
                                                       std::uint32_t flags);
std::uint32_t __fastcall DirectX_CPlayer_SetPlayerData(framework::CPlayer* self, void* edx, std::uint32_t data, std::uint32_t size,
                                                       std::uint32_t flags);
std::uint32_t __fastcall DirectX_CPlayer_GetDirectPlayVersion(framework::CPlayer* self, void* edx);
std::uint32_t __fastcall DirectX_CPlayer_Equals(framework::CPlayer* self, void* edx, const void* other);
std::uint32_t __fastcall DirectX_CPlayer_Less(framework::CPlayer* self, void* edx, const void* other);

// ---------------------------------------------------------------------------
// CDirectPlay
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005c0700, DirectX_CDirectPlay_Construct, DPCtorFn, Original_DirectX_CDirectPlay_Construct,
          DirectX_CDirectPlay_Construct);

// Purpose: constructor of the DirectPlay object (nothing created yet; the
// game makes one to check whether DirectPlay is installed and one per
// network session).
void* __fastcall DirectX_CDirectPlay_Construct(void* self, void* /*edx*/) {
    CDirectPlay* const play = AsPlay(self);
    play->play = nullptr;
    play->lobby = nullptr;
    play->version = 0;
    play->vtable = vtables::kCDirectPlay;
    return self;
}

S3RE_HOOK(0x005c0740, DirectX_CDirectPlay_Destroy, DPThisFn, Original_DirectX_CDirectPlay_Destroy,
          DirectX_CDirectPlay_Destroy);

// Purpose: destructor of the DirectPlay object (releases both interfaces).
std::uint32_t __fastcall DirectX_CDirectPlay_Destroy(void* self, void* /*edx*/) {
    CDirectPlay* const play = AsPlay(self);
    play->vtable = vtables::kCDirectPlay;
    if (play->play != nullptr) {
        ReleasePlay(self);
    }
    if (play->lobby == nullptr) {
        return 0;
    }
    return DirectX_CDirectPlay_DPLDisconnect(reinterpret_cast<framework::CDirectPlay*>(self), nullptr);
}

namespace {

// catch (...) { Release; throw; }: releases the IDirectPlay4A and lets every
// exception pass (ours in a __finally while the exception unwinds, after
// the inner frames).
int ReleaseOnException(void* self) {
    ReleasePlay(self);
    return EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace

S3RE_HOOK(0x005c0770, DirectX_CDirectPlay_Connect, decltype(&DirectX_CDirectPlay_Connect), Original_DirectX_CDirectPlay_Connect,
          DirectX_CDirectPlay_Connect);

// Purpose: creates the DirectPlay and DirectPlayLobby interfaces (at
// start-up to see whether DirectPlay is installed, and for network play);
// when the lobby interface fails, the DirectPlay interface is released again.
std::uint32_t __fastcall DirectX_CDirectPlay_Connect(framework::CDirectPlay* self, void* /*edx*/) {
    DirectX_CDirectPlay_DPConnect(self, nullptr);  // outside the try: its exception passes untouched
    std::uint32_t result;
    __try {
        result = DirectX_CDirectPlay_DPLConnect(self, nullptr);
    } __finally {
        if (AbnormalTermination()) {
            ReleaseOnException(self);
        }
    }
    return result;
}

S3RE_HOOK(0x005c07d0, DirectX_CDirectPlay_Disconnect, decltype(&DirectX_CDirectPlay_Disconnect), Original_DirectX_CDirectPlay_Disconnect,
          DirectX_CDirectPlay_Disconnect);

// Purpose: releases the DirectPlayLobby and DirectPlay interfaces.
std::uint32_t __fastcall DirectX_CDirectPlay_Disconnect(framework::CDirectPlay* self, void* /*edx*/) {
    DirectX_CDirectPlay_DPLDisconnect(self, nullptr);
    return ReleasePlay(self);
}

S3RE_HOOK(0x005c07f0, DirectX_CDirectPlay_DPConnect, decltype(&DirectX_CDirectPlay_DPConnect), Original_DirectX_CDirectPlay_DPConnect,
          DirectX_CDirectPlay_DPConnect);

// Purpose: creates the IDirectPlay4A interface through COM.
std::uint32_t __fastcall DirectX_CDirectPlay_DPConnect(framework::CDirectPlay* self, void* /*edx*/) {
    void* created;
    const std::uint32_t result =
        CreateChecked(self, kGuidDirectPlay, kGuidDirectPlay4A, texts::kDPConnect.c_str(), &created);
    self->version = kPlayVersion;
    self->play = created;
    return result;
}

S3RE_HOOK(0x005c0830, DirectX_CDirectPlay_DPLConnect, decltype(&DirectX_CDirectPlay_DPLConnect), Original_DirectX_CDirectPlay_DPLConnect,
          DirectX_CDirectPlay_DPLConnect);

// Purpose: creates the IDirectPlayLobby3A interface through COM (lobby
// launches and connection addresses).
std::uint32_t __fastcall DirectX_CDirectPlay_DPLConnect(framework::CDirectPlay* self, void* /*edx*/) {
    void* created;
    const std::uint32_t result =
        CreateChecked(self, kGuidDirectPlayLobby, kGuidDirectPlayLobby3A, texts::kDPLConnect.c_str(), &created);
    self->lobby = created;
    return result;
}

S3RE_HOOK(0x005c0870, DirectX_CDirectPlay_DPLDisconnect, decltype(&DirectX_CDirectPlay_DPLDisconnect), Original_DirectX_CDirectPlay_DPLDisconnect,
          DirectX_CDirectPlay_DPLDisconnect);

// Purpose: releases the IDirectPlayLobby3A interface.
std::uint32_t __fastcall DirectX_CDirectPlay_DPLDisconnect(framework::CDirectPlay* self, void* /*edx*/) {
    void* const lobby = self->lobby;
    const auto result = static_cast<std::uint32_t>(ComCall(lobby, kComRelease));
    self->lobby = nullptr;
    return result;
}

S3RE_HOOK(0x005c0af0, DirectX_CDirectPlay_DPLConnectApplication, decltype(&DirectX_CDirectPlay_DPLConnectApplication),
          Original_DirectX_CDirectPlay_DPLConnectApplication, DirectX_CDirectPlay_DPLConnectApplication);

// Purpose: connects to the session a lobby application launched the game
// for (IDirectPlayLobby::Connect) and keeps its IDirectPlay4A.
std::uint32_t __fastcall DirectX_CDirectPlay_DPLConnectApplication(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t flags) {
    CDirectPlay* const play = self;
    // The original receives the IDirectPlay2 in the argument's own slot.
    void* connection = reinterpret_cast<void*>(static_cast<std::uintptr_t>(flags));
    ThrowIfFailed(ComCall(play->lobby, kLobbyConnect, flags, &connection, static_cast<void*>(nullptr)),
                  texts::kDPLConnect1.c_str());
    void* local = SlotValue(self);
    ThrowIfFailed(ComCall(connection, kQueryInterface, Guid(kGuidDirectPlay4A), &local), texts::kDPLConnect2.c_str());
    const auto result = static_cast<std::uint32_t>(ComCall(connection, kComRelease));
    play->play = local;
    return result;
}

namespace {

std::uint32_t PlayCall(void* self, std::uint32_t slot, const char* where, std::uint32_t a, std::uint32_t b) {
    return ThrowIfFailed(ComCall(AsPlay(self)->play, slot, a, b), where);
}

std::uint32_t PlayCall(void* self, std::uint32_t slot, const char* where, std::uint32_t a, std::uint32_t b,
                       std::uint32_t c, std::uint32_t d) {
    return ThrowIfFailed(ComCall(AsPlay(self)->play, slot, a, b, c, d), where);
}

template <typename... Args>
std::uint32_t LobbyCall(void* self, std::uint32_t slot, const char* where, Args... args) {
    return ThrowIfFailed(ComCall(AsPlay(self)->lobby, slot, args...), where);
}

}  // namespace

S3RE_HOOK(0x005c0890, DirectX_CDirectPlay_DPEnumConnections, decltype(&DirectX_CDirectPlay_DPEnumConnections), Original_DirectX_CDirectPlay_DPEnumConnections,
          DirectX_CDirectPlay_DPEnumConnections);

// Purpose: lists the available connection types (TCP/IP, IPX, modem, ...).
std::uint32_t __fastcall DirectX_CDirectPlay_DPEnumConnections(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a,
                                                               std::uint32_t b, std::uint32_t c, std::uint32_t d) {
    return PlayCall(self, kPlayEnumConnections, texts::kDPEnumConnections.c_str(), a, b, c, d);
}

S3RE_HOOK(0x005c08d0, DirectX_CDirectPlay_DPInitializeConnection, decltype(&DirectX_CDirectPlay_DPInitializeConnection),
          Original_DirectX_CDirectPlay_DPInitializeConnection, DirectX_CDirectPlay_DPInitializeConnection);

// Purpose: binds DirectPlay to the chosen connection.
std::uint32_t __fastcall DirectX_CDirectPlay_DPInitializeConnection(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a,
                                                                    std::uint32_t b) {
    return PlayCall(self, kPlayInitializeConnection, texts::kDPInitializeConnection.c_str(), a, b);
}

S3RE_HOOK(0x005c0900, DirectX_CDirectPlay_DPGetSessionDesc, decltype(&DirectX_CDirectPlay_DPGetSessionDesc), Original_DirectX_CDirectPlay_DPGetSessionDesc,
          DirectX_CDirectPlay_DPGetSessionDesc);

// Purpose: reads the session description of the open network session.
std::uint32_t __fastcall DirectX_CDirectPlay_DPGetSessionDesc(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a,
                                                              std::uint32_t b) {
    return PlayCall(self, kPlayGetSessionDesc, texts::kDPGetSessionDesc.c_str(), a, b);
}

S3RE_HOOK(0x005c0930, DirectX_CDirectPlay_DPSetSessionDesc, decltype(&DirectX_CDirectPlay_DPSetSessionDesc), Original_DirectX_CDirectPlay_DPSetSessionDesc,
          DirectX_CDirectPlay_DPSetSessionDesc);

// Purpose: changes the session description (host).
std::uint32_t __fastcall DirectX_CDirectPlay_DPSetSessionDesc(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a,
                                                              std::uint32_t b) {
    return PlayCall(self, kPlaySetSessionDesc, texts::kDPSetSessionDesc.c_str(), a, b);
}

S3RE_HOOK(0x005c0960, DirectX_CDirectPlay_DPDestroyPlayer, decltype(&DirectX_CDirectPlay_DPDestroyPlayer), Original_DirectX_CDirectPlay_DPDestroyPlayer,
          DirectX_CDirectPlay_DPDestroyPlayer);

// Purpose: removes a player from the network session.
std::uint32_t __fastcall DirectX_CDirectPlay_DPDestroyPlayer(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t id) {
    S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, void(__cdecl*)(const char*, ...))(texts::kDPDestroyPlayerLog.c_str(), id);
    return ThrowIfFailed(ComCall(self->play, kPlayDestroyPlayer, id), texts::kDPDestroyPlayer.c_str());
}

S3RE_HOOK(0x005c09a0, DirectX_CDirectPlay_DPSetPlayerData, decltype(&DirectX_CDirectPlay_DPSetPlayerData), Original_DirectX_CDirectPlay_DPSetPlayerData,
          DirectX_CDirectPlay_DPSetPlayerData);

// Purpose: stores data with a player of the session.
std::uint32_t __fastcall DirectX_CDirectPlay_DPSetPlayerData(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a,
                                                             std::uint32_t b, std::uint32_t c, std::uint32_t d) {
    return PlayCall(self, kPlaySetPlayerData, texts::kDPSetPlayerData.c_str(), a, b, c, d);
}

S3RE_HOOK(0x005c09e0, DirectX_CDirectPlay_DPGetPlayerData, decltype(&DirectX_CDirectPlay_DPGetPlayerData), Original_DirectX_CDirectPlay_DPGetPlayerData,
          DirectX_CDirectPlay_DPGetPlayerData);

// Purpose: reads the data stored with a player of the session.
std::uint32_t __fastcall DirectX_CDirectPlay_DPGetPlayerData(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a,
                                                             std::uint32_t b, std::uint32_t c, std::uint32_t d) {
    return PlayCall(self, kPlayGetPlayerData, texts::kDPGetPlayerData.c_str(), a, b, c, d);
}

S3RE_HOOK(0x005c0a20, DirectX_CDirectPlay_DPGetCaps, decltype(&DirectX_CDirectPlay_DPGetCaps), Original_DirectX_CDirectPlay_DPGetCaps,
          DirectX_CDirectPlay_DPGetCaps);

// Purpose: reads DirectPlay's capabilities (message sizes, latency).
std::uint32_t __fastcall DirectX_CDirectPlay_DPGetCaps(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a, std::uint32_t b) {
    return PlayCall(self, kPlayGetCaps, texts::kDPGetCaps.c_str(), a, b);
}

S3RE_HOOK(0x005c0a50, DirectX_CDirectPlay_DPLCreateCompoundAddress, decltype(&DirectX_CDirectPlay_DPLCreateCompoundAddress),
          Original_DirectX_CDirectPlay_DPLCreateCompoundAddress, DirectX_CDirectPlay_DPLCreateCompoundAddress);

// Purpose: builds a DirectPlay address (e.g. an IP address for TCP/IP)
// through the lobby interface.
std::uint32_t __fastcall DirectX_CDirectPlay_DPLCreateCompoundAddress(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a,
                                                                      std::uint32_t b, std::uint32_t c,
                                                                      std::uint32_t d) {
    return LobbyCall(self, kLobbyCreateCompoundAddress, texts::kDPLCreateCompoundAddress.c_str(), a, b, c, d);
}

S3RE_HOOK(0x005c0a90, DirectX_CDirectPlay_DPLGetConnectionSettings, decltype(&DirectX_CDirectPlay_DPLGetConnectionSettings),
          Original_DirectX_CDirectPlay_DPLGetConnectionSettings, DirectX_CDirectPlay_DPLGetConnectionSettings);

// Purpose: reads the connection settings a lobby launch passed.
std::uint32_t __fastcall DirectX_CDirectPlay_DPLGetConnectionSettings(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a,
                                                                      std::uint32_t b, std::uint32_t c) {
    return LobbyCall(self, kLobbyGetConnectionSettings, texts::kDPLGetConnectionSettings.c_str(), a, b, c);
}

S3RE_HOOK(0x005c0ac0, DirectX_CDirectPlay_DPLSetConnectionSettings, decltype(&DirectX_CDirectPlay_DPLSetConnectionSettings),
          Original_DirectX_CDirectPlay_DPLSetConnectionSettings, DirectX_CDirectPlay_DPLSetConnectionSettings);

// Purpose: changes the connection settings of a lobby launch.
std::uint32_t __fastcall DirectX_CDirectPlay_DPLSetConnectionSettings(framework::CDirectPlay* self, void* /*edx*/, std::uint32_t a,
                                                                      std::uint32_t b, std::uint32_t c) {
    return LobbyCall(self, kLobbySetConnectionSettings, texts::kDPLSetConnectionSettings.c_str(), a, b, c);
}

// ---------------------------------------------------------------------------
// CPlayer
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005c0b50, DirectX_CPlayer_ConstructDefault, DPCtorFn, Original_DirectX_CPlayer_ConstructDefault,
          DirectX_CPlayer_ConstructDefault);

// Purpose: constructor of an empty network player record.
void* __fastcall DirectX_CPlayer_ConstructDefault(void* self, void* /*edx*/) {
    CPlayer* const player = AsPlayer(self);
    // The original's allocator object shares the stack slot of the saved
    // ECX; the byte it copies is the top byte of `this`.
    const auto allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(self) >> 24);
    player->directPlay = nullptr;
    player->id = 0;
    for (String* name : {&player->name0c, &player->name1c}) {
        name->allocator = allocator;
        name->ptr = nullptr;
        name->len = 0;
        name->res = 0;
    }
    player->vtable = vtables::kCPlayer;
    return self;
}

S3RE_HOOK(0x005c0bb0, DirectX_CPlayer_Construct, PlayerCtorFn, Original_DirectX_CPlayer_Construct,
          DirectX_CPlayer_Construct);

// Purpose: constructor of a network player record from its DirectPlay id
// and its two names (taken by value and destroyed here).
void* __fastcall DirectX_CPlayer_Construct(void* self, void* /*edx*/, std::uint32_t id, String name0c,
                                           String name1c) {
    CPlayer* const player = AsPlayer(self);
    const auto allocator = static_cast<std::uint8_t>(id);  // the argument's slot, reused by the compiler
    player->id = id;
    player->directPlay = nullptr;
    framework::MakeEmpty(&player->name0c, allocator);
    msvc6::String_AssignSubstr(&player->name0c, nullptr, &name0c, 0, 0xFFFFFFFFu);
    framework::MakeEmpty(&player->name1c, allocator);
    msvc6::String_AssignSubstr(&player->name1c, nullptr, &name1c, 0, 0xFFFFFFFFu);
    player->vtable = vtables::kCPlayer;
    EraseAndFree(&name0c);
    EraseAndFree(&name1c);
    return self;
}

S3RE_HOOK(0x005c0d20, DirectX_CPlayer_Destroy, DPThisFn, Original_DirectX_CPlayer_Destroy, DirectX_CPlayer_Destroy);

// Purpose: destructor of a network player record (clears a registered
// player first, then frees both names).
std::uint32_t __fastcall DirectX_CPlayer_Destroy(void* self, void* /*edx*/) {
    CPlayer* const player = AsPlayer(self);
    player->vtable = vtables::kCPlayer;
    if (player->id != 0) {
        S3RE_CALL_AS(kPlayerClear, DirectX_CPlayer_Clear, ThisFn)(self, nullptr);
    }
    EraseAndFree(&player->name1c);
    EraseAndFree(&player->name0c);
    return 0;
}

S3RE_HOOK(0x005c0ee0, DirectX_CPlayer_SetDirectPlay, decltype(&DirectX_CPlayer_SetDirectPlay), Original_DirectX_CPlayer_SetDirectPlay,
          DirectX_CPlayer_SetDirectPlay);

// Purpose: attaches the session's DirectPlay object to a player record.
std::uint32_t __fastcall DirectX_CPlayer_SetDirectPlay(framework::CPlayer* self, void* /*edx*/, std::uint32_t directPlay) {
    self->directPlay = reinterpret_cast<CDirectPlay*>(static_cast<std::uintptr_t>(directPlay));
    return directPlay;
}

S3RE_HOOK(0x005c0f20, DirectX_CPlayer_GetName, decltype(&DirectX_CPlayer_GetName), Original_DirectX_CPlayer_GetName, DirectX_CPlayer_GetName);

// Purpose: the player's name (the string at +0xc).
std::uint32_t __fastcall DirectX_CPlayer_GetName(framework::CPlayer* self, void* /*edx*/) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&self->name0c));
}

S3RE_HOOK(0x005c0f30, DirectX_CPlayer_GetPlayerData, decltype(&DirectX_CPlayer_GetPlayerData), Original_DirectX_CPlayer_GetPlayerData,
          DirectX_CPlayer_GetPlayerData);

// Purpose: reads the data DirectPlay keeps for this player.
std::uint32_t __fastcall DirectX_CPlayer_GetPlayerData(framework::CPlayer* self, void* /*edx*/, std::uint32_t data,
                                                       std::uint32_t size, std::uint32_t flags) {
    CPlayer* const player = self;
    return DirectX_CDirectPlay_DPGetPlayerData(reinterpret_cast<framework::CDirectPlay*>(player->directPlay), nullptr, player->id, data, size, flags);
}

S3RE_HOOK(0x005c0f50, DirectX_CPlayer_SetPlayerData, decltype(&DirectX_CPlayer_SetPlayerData), Original_DirectX_CPlayer_SetPlayerData,
          DirectX_CPlayer_SetPlayerData);

// Purpose: stores data with this player in DirectPlay.
std::uint32_t __fastcall DirectX_CPlayer_SetPlayerData(framework::CPlayer* self, void* /*edx*/, std::uint32_t data,
                                                       std::uint32_t size, std::uint32_t flags) {
    CPlayer* const player = self;
    return DirectX_CDirectPlay_DPSetPlayerData(reinterpret_cast<framework::CDirectPlay*>(player->directPlay), nullptr, player->id, data, size, flags);
}

S3RE_HOOK(0x005c0f70, DirectX_CPlayer_GetDirectPlayVersion, decltype(&DirectX_CPlayer_GetDirectPlayVersion), Original_DirectX_CPlayer_GetDirectPlayVersion,
          DirectX_CPlayer_GetDirectPlayVersion);

// Purpose: probably the DirectPlay interface version of the player's
// session (CDirectPlay +0xc, 4 once connected).
std::uint32_t __fastcall DirectX_CPlayer_GetDirectPlayVersion(framework::CPlayer* self, void* /*edx*/) {
    return self->directPlay->version;
}

S3RE_HOOK(0x005c0f80, DirectX_CPlayer_Equals, decltype(&DirectX_CPlayer_Equals), Original_DirectX_CPlayer_Equals,
          DirectX_CPlayer_Equals);

// Purpose: two player records are the same player when their DirectPlay
// ids match (the Watcom sorted vector of players).
std::uint32_t __fastcall DirectX_CPlayer_Equals(framework::CPlayer* self, void* /*edx*/, const void* other) {
    const std::uint32_t id = self->id;
    const bool equal = id == static_cast<const CPlayer*>(other)->id;
    return (id & 0xffffff00u) | (equal ? 1u : 0u);
}

namespace {

// fold(this's name) < fold(other's name), as the original: both
// case-folded copies made (the other's first), compared, both destroyed.
bool NameLess(const String* mine, const String* theirs) {
    using CopyFn = String*(__fastcall*)(const String* self, void* edx, String* result);
    using CompareFn = std::int32_t(__fastcall*)(const String* self, void* edx, std::uint32_t pos, std::uint32_t n0,
                                                const char* s, std::uint32_t count);
    String theirCopy, myCopy;
    S3RE_CALL_AS(kStringCopyOf, ui::Lobby_ToUpperCopy, CopyFn)(theirs, nullptr, &theirCopy);
    S3RE_CALL_AS(kStringCopyOf, ui::Lobby_ToUpperCopy, CopyFn)(mine, nullptr, &myCopy);
    const char* const text = msvc6::detail::CStr(&theirCopy);  // null: the static empty string
    const bool less = S3RE_CALL_AS(kStringCompare, msvc6::String_CompareChars, CompareFn)(
                          &myCopy, nullptr, 0, myCopy.len, text, theirCopy.len) < 0;
    framework::CallEraseAndFree(&myCopy);
    framework::CallEraseAndFree(&theirCopy);
    return less;
}

}  // namespace

S3RE_HOOK(0x005c0fa0, DirectX_CPlayer_Less, decltype(&DirectX_CPlayer_Less), Original_DirectX_CPlayer_Less, DirectX_CPlayer_Less);

// Purpose: the order of the Watcom sorted vector of players: by name
// (ignoring case), then by the second name, then by DirectPlay id (true
// as soon as one step says less; the steps don't test "greater").
std::uint32_t __fastcall DirectX_CPlayer_Less(framework::CPlayer* self, void* /*edx*/, const void* other) {
    const CPlayer* const mine = self;
    const CPlayer* const theirs = static_cast<const CPlayer*>(other);
    if (NameLess(&mine->name0c, &theirs->name0c)) {
        return 1;
    }
    if (NameLess(&mine->name1c, &theirs->name1c)) {
        return 1;
    }
    return mine->id < theirs->id ? 1u : 0u;
}

}  // namespace s3re::game

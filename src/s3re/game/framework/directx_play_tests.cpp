// Differential tests of the DirectPlay wrapper (directx_play.cpp).
//
// DirectPlayWrapper: CDirectPlay and the simple CPlayer members on a
// 0x80-byte buffer: the CDirectPlay at +0, a CPlayer at +0x20 whose
// directPlay points at it. Fake COM objects (one vtable for IDirectPlay4A,
// one for IDirectPlayLobby3A) log every call (slot, arguments; pointers
// into the buffer relative to it, stack pointers as a marker, GUIDs by
// their first dword) and return scripted HRESULTs; CoCreateInstance (the
// import slot patched) and the out parameters hand out the fakes or leave
// the caller's local alone. ThrowIfDPFailed is a stub that logs (hr,
// where) and returns a scripted value, except for Connect, where the real
// one throws the game's CDirectPlayException; the run is guarded with SEH
// and the throw and the release in the catch (...) path are compared.
// Compared: the log, EAX (`this` and the fakes by name), the buffer.
//
// DirectPlayPlayer: CPlayer's constructors, destructor and operator< with
// random names (heap buffers with random reference counts, or none).
// Compared: EAX, the objects' strings by contents, the rest of the bytes,
// the count bytes of surviving buffers; operator< by AL.

#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/exceptions.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

using msvc6::String;

using DPThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using DPArg1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using DPArg2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using DPArg3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);
using DPArg4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                            std::uint32_t d);
using PlayerCtorFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t id, String name0c, String name1c);
using PlayerCompareFn = std::uint32_t(__fastcall*)(void* self, void* edx, const void* other);

#define S3RE_DP_FUNCTIONS(X)                                                \
    X(DirectX_CDirectPlay_Construct)                                       \
    X(DirectX_CDirectPlay_Destroy)                                         \
    X(DirectX_CDirectPlay_Connect)                                         \
    X(DirectX_CDirectPlay_Disconnect)                                      \
    X(DirectX_CDirectPlay_DPConnect)                                       \
    X(DirectX_CDirectPlay_DPLConnect)                                      \
    X(DirectX_CDirectPlay_DPLDisconnect)                                   \
    X(DirectX_CDirectPlay_DPLConnectApplication)                           \
    X(DirectX_CDirectPlay_DPEnumConnections)                               \
    X(DirectX_CDirectPlay_DPInitializeConnection)                          \
    X(DirectX_CDirectPlay_DPGetSessionDesc)                                \
    X(DirectX_CDirectPlay_DPSetSessionDesc)                                \
    X(DirectX_CDirectPlay_DPDestroyPlayer)                                 \
    X(DirectX_CDirectPlay_DPSetPlayerData)                                 \
    X(DirectX_CDirectPlay_DPGetPlayerData)                                 \
    X(DirectX_CDirectPlay_DPGetCaps)                                       \
    X(DirectX_CDirectPlay_DPLCreateCompoundAddress)                        \
    X(DirectX_CDirectPlay_DPLGetConnectionSettings)                        \
    X(DirectX_CDirectPlay_DPLSetConnectionSettings)                        \
    X(DirectX_CPlayer_ConstructDefault)                                    \
    X(DirectX_CPlayer_SetDirectPlay)                                       \
    X(DirectX_CPlayer_GetName)                                             \
    X(DirectX_CPlayer_GetPlayerData)                                       \
    X(DirectX_CPlayer_SetPlayerData)                                       \
    X(DirectX_CPlayer_GetDirectPlayVersion)                                \
    X(DirectX_CPlayer_Equals)                                              \
    X(DirectX_CPlayer_Construct)                                           \
    X(DirectX_CPlayer_Destroy)                                             \
    X(DirectX_CPlayer_Less)

void* __fastcall DirectX_CDirectPlay_Construct(s3re::game::framework::CDirectPlay* self, void* edx);
void __fastcall DirectX_CDirectPlay_Destroy(s3re::game::framework::CDirectPlay* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectPlay_Connect(framework::CDirectPlay* self, void* edx);
void __fastcall DirectX_CDirectPlay_Disconnect(framework::CDirectPlay* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectPlay_DPConnect(framework::CDirectPlay* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectPlay_DPLConnect(framework::CDirectPlay* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectPlay_DPLDisconnect(framework::CDirectPlay* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectPlay_DPLConnectApplication(framework::CDirectPlay* self, void* edx, std::uint32_t flags);
std::uint32_t __fastcall DirectX_CDirectPlay_DPEnumConnections(framework::CDirectPlay* self, void* edx, const framework::Guid* application, std::uintptr_t callback,
                                                               framework::CGameNetSession* context, std::uint32_t flags);
std::uint32_t __fastcall DirectX_CDirectPlay_DPInitializeConnection(framework::CDirectPlay* self, void* edx, const void* connection,
                                                                    std::uint32_t flags);
std::uint32_t __fastcall DirectX_CDirectPlay_DPGetSessionDesc(framework::CDirectPlay* self, void* edx, framework::SessionDescription* description, std::uint32_t* size);
std::uint32_t __fastcall DirectX_CDirectPlay_DPSetSessionDesc(framework::CDirectPlay* self, void* edx, const framework::SessionDescription* description, std::uint32_t flags);
std::uint32_t __fastcall DirectX_CDirectPlay_DPDestroyPlayer(framework::CDirectPlay* self, void* edx, std::uint32_t id);
std::uint32_t __fastcall DirectX_CDirectPlay_DPSetPlayerData(framework::CDirectPlay* self, void* edx, std::uint32_t player, const void* data,
                                                             std::uint32_t size, std::uint32_t flags);
std::uint32_t __fastcall DirectX_CDirectPlay_DPGetPlayerData(framework::CDirectPlay* self, void* edx, std::uint32_t player, void* data,
                                                             std::uint32_t* size, std::uint32_t flags);
std::uint32_t __fastcall DirectX_CDirectPlay_DPGetCaps(framework::CDirectPlay* self, void* edx, void* caps, std::uint32_t flags);
std::uint32_t __fastcall DirectX_CDirectPlay_DPLCreateCompoundAddress(framework::CDirectPlay* self, void* edx, const void* elements,
                                                                      std::uint32_t count, void* address,
                                                                      std::uint32_t* size);
std::uint32_t __fastcall DirectX_CDirectPlay_DPLGetConnectionSettings(framework::CDirectPlay* self, void* edx, std::uint32_t application,
                                                                      void* settings, std::uint32_t* size);
std::uint32_t __fastcall DirectX_CDirectPlay_DPLSetConnectionSettings(framework::CDirectPlay* self, void* edx, std::uint32_t flags,
                                                                      std::uint32_t application, const void* settings);
framework::CPlayer* __fastcall DirectX_CPlayer_ConstructDefault(s3re::game::framework::CPlayer* self, void* edx);
framework::CPlayer* __fastcall DirectX_CPlayer_Construct(s3re::game::framework::CPlayer* self, void* edx, std::uint32_t id, String name0c, String name1c);
void __fastcall DirectX_CPlayer_Destroy(s3re::game::framework::CPlayer* self, void* edx);
void __fastcall DirectX_CPlayer_SetDirectPlay(framework::CPlayer* self, void* edx, s3re::game::framework::CDirectPlay* directPlay);
const msvc6::String* __fastcall DirectX_CPlayer_GetName(framework::CPlayer* self, void* edx);
std::uint32_t __fastcall DirectX_CPlayer_GetPlayerData(framework::CPlayer* self, void* edx, void* data, std::uint32_t* size,
                                                       std::uint32_t flags);
void __fastcall DirectX_CPlayer_SetPlayerData(framework::CPlayer* self, void* edx, const void* data, std::uint32_t size,
                                                       std::uint32_t flags);
std::uint32_t __fastcall DirectX_CPlayer_GetDirectPlayVersion(framework::CPlayer* self, void* edx);
std::uint32_t __fastcall DirectX_CPlayer_Equals(framework::CPlayer* self, void* edx, const s3re::game::framework::CPlayer* other);
std::uint32_t __fastcall DirectX_CPlayer_Less(framework::CPlayer* self, void* edx, const s3re::game::framework::CPlayer* other);

#define S3RE_DP_DECLARE(name) extern decltype(&name) Original_##name;
S3RE_DP_FUNCTIONS(S3RE_DP_DECLARE)
#undef S3RE_DP_DECLARE

namespace {

using framework::CPlayer;

// ---------------------------------------------------------------------------
// The wrapper test
// ---------------------------------------------------------------------------

constexpr std::uint32_t kBufferBytes = 0x80;
constexpr std::uint32_t kPlayerAt = 0x20;
constexpr std::uintptr_t kThrowIfDPFailed = 0x005bb890;
constexpr std::uintptr_t kImportCoCreateInstance = g_importCoCreateInstance.original();

std::vector<std::uint32_t>* g_log = nullptr;
std::vector<std::int32_t> g_results;
std::size_t g_nextResult = 0;
const std::uint8_t* g_base = nullptr;
std::uint32_t g_writeMask = 0;  // bit k: the k-th out parameter is written

struct FakeCom {
    void* const* vtable;
    std::uint32_t id;
};
void* g_playVtable[0x30] = {};
void* g_lobbyVtable[0x30] = {};
FakeCom g_play{g_playVtable, 0xfa01};
FakeCom g_lobby{g_lobbyVtable, 0xfa02};
FakeCom g_connection{g_playVtable, 0xfa03};  // the IDirectPlay2 of a lobby connection
FakeCom g_queried{g_playVtable, 0xfa04};     // its IDirectPlay4A

std::int32_t NextResult() {
    return g_nextResult < g_results.size() ? g_results[g_nextResult++] : 0;
}

bool OnStack(std::uintptr_t p) {
    const auto* const tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    return p >= reinterpret_cast<std::uintptr_t>(tib->StackLimit) && p < reinterpret_cast<std::uintptr_t>(tib->StackBase);
}

// A value as logged: buffer pointers relative, stack pointers as a marker,
// GUIDs (in S3.EXE's .rdata) by their first dword, the fakes by id.
std::uint32_t Arg(std::uint32_t value) {
    const auto p = static_cast<std::uintptr_t>(value);
    if (p >= reinterpret_cast<std::uintptr_t>(g_base) && p < reinterpret_cast<std::uintptr_t>(g_base) + kBufferBytes) {
        return 0xb0000000u | static_cast<std::uint32_t>(p - reinterpret_cast<std::uintptr_t>(g_base));
    }
    for (const FakeCom* fake : {&g_play, &g_lobby, &g_connection, &g_queried}) {
        if (p == reinterpret_cast<std::uintptr_t>(fake)) {
            return fake->id;
        }
    }
    for (std::uintptr_t guid : {g_clsidDirectPlay.address(), g_iidDirectPlay4A.address(),
                                g_clsidDirectPlayLobby.address(), g_iidDirectPlayLobby3A.address()}) {
        if (p == guid) {
            return 0x6a000000u ^ *reinterpret_cast<const std::uint32_t*>(p);
        }
    }
    if (OnStack(p)) {
        return 0x57ac0000;
    }
    return value;
}

void Log(std::initializer_list<std::uint32_t> words) {
    g_log->insert(g_log->end(), words);
}

void WriteOut(void* out, const FakeCom* fake) {
    const bool write = (g_writeMask & 1) != 0;
    g_writeMask = (g_writeMask >> 1) | 0x80000000u;
    if (write && out != nullptr) {
        *static_cast<const void**>(out) = fake;
    }
}

std::uint32_t U(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

template <std::uint32_t Slot>
std::int32_t __stdcall Fake0(FakeCom* self) {
    Log({Slot, self->id});
    return NextResult();
}
template <std::uint32_t Slot>
std::int32_t __stdcall Fake1(FakeCom* self, std::uint32_t a) {
    Log({Slot, self->id, Arg(a)});
    return NextResult();
}
template <std::uint32_t Slot>
std::int32_t __stdcall Fake2(FakeCom* self, std::uint32_t a, std::uint32_t b) {
    Log({Slot, self->id, Arg(a), Arg(b)});
    return NextResult();
}
template <std::uint32_t Slot>
std::int32_t __stdcall Fake3(FakeCom* self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    Log({Slot, self->id, Arg(a), Arg(b), Arg(c)});
    return NextResult();
}
template <std::uint32_t Slot>
std::int32_t __stdcall Fake4(FakeCom* self, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d) {
    Log({Slot, self->id, Arg(a), Arg(b), Arg(c), Arg(d)});
    return NextResult();
}
// QueryInterface(iid, out) and IDirectPlayLobby::Connect(flags, out, outer).
std::int32_t __stdcall FakeQueryInterface(FakeCom* self, const void* iid, void** out) {
    Log({0x100, self->id, Arg(U(iid)), Arg(U(out)), out != nullptr ? Arg(U(*out)) : 0});
    WriteOut(out, &g_queried);
    return NextResult();
}
std::int32_t __stdcall FakeLobbyConnect(FakeCom* self, std::uint32_t flags, void** out, void* outer) {
    Log({0x10c, self->id, flags, Arg(U(out)), out != nullptr ? Arg(U(*out)) : 0, Arg(U(outer))});
    WriteOut(out, &g_connection);
    return NextResult();
}
std::int32_t __stdcall FakeCoCreateInstance(const void* clsid, void* outer, std::uint32_t context, const void* iid,
                                            void** out) {
    Log({0xc0c0, Arg(U(clsid)), Arg(U(outer)), context, Arg(U(iid)), Arg(U(out)), out != nullptr ? Arg(U(*out)) : 0});
    WriteOut(out, clsid == static_cast<const void*>(g_clsidDirectPlay.get()) ? &g_play : &g_lobby);
    return NextResult();
}

void InstallVtables() {
    g_playVtable[0] = reinterpret_cast<void*>(&FakeQueryInterface);
    g_playVtable[2] = reinterpret_cast<void*>(&Fake0<0x08>);
    g_playVtable[0x24 / 4] = reinterpret_cast<void*>(&Fake1<0x24>);
    g_playVtable[0x38 / 4] = reinterpret_cast<void*>(&Fake2<0x38>);
    g_playVtable[0x50 / 4] = reinterpret_cast<void*>(&Fake4<0x50>);
    g_playVtable[0x58 / 4] = reinterpret_cast<void*>(&Fake2<0x58>);
    g_playVtable[0x74 / 4] = reinterpret_cast<void*>(&Fake4<0x74>);
    g_playVtable[0x7c / 4] = reinterpret_cast<void*>(&Fake2<0x7c>);
    g_playVtable[0x8c / 4] = reinterpret_cast<void*>(&Fake4<0x8c>);
    g_playVtable[0x98 / 4] = reinterpret_cast<void*>(&Fake2<0x98>);
    g_lobbyVtable[2] = reinterpret_cast<void*>(&Fake0<0x208>);
    g_lobbyVtable[0x0c / 4] = reinterpret_cast<void*>(&FakeLobbyConnect);
    g_lobbyVtable[0x20 / 4] = reinterpret_cast<void*>(&Fake3<0x220>);
    g_lobbyVtable[0x30 / 4] = reinterpret_cast<void*>(&Fake3<0x230>);
    g_lobbyVtable[0x38 / 4] = reinterpret_cast<void*>(&Fake4<0x238>);
}

enum Op : std::uint32_t {
    kCtor, kDtor, kConnect, kDisconnect, kDPConnect, kDPLConnect, kDPLDisconnect, kConnectApplication,
    kEnumConnections, kInitializeConnection, kGetSessionDesc, kSetSessionDesc, kDestroyPlayer, kSetPlayerData,
    kGetPlayerData, kGetCaps, kCreateCompoundAddress, kGetConnectionSettings, kSetConnectionSettings,
    kPlayerCtorDefault, kPlayerSetDirectPlay, kPlayerGetName, kPlayerGetData, kPlayerSetData, kPlayerVersion,
    kPlayerEquals, kOpCount
};

struct Functions {
    DPThisFn ctor, dtor, connect, disconnect, dpConnect, dplConnect, dplDisconnect;
    DPArg1Fn connectApplication;
    DPArg4Fn enumConnections;
    DPArg2Fn initializeConnection, getSessionDesc, setSessionDesc;
    DPArg1Fn destroyPlayer;
    DPArg4Fn setPlayerData, getPlayerData;
    DPArg2Fn getCaps;
    DPArg4Fn createCompoundAddress;
    DPArg3Fn getConnectionSettings, setConnectionSettings;
    DPThisFn playerCtorDefault;
    DPArg1Fn playerSetDirectPlay;
    DPThisFn playerGetName;
    DPArg3Fn playerGetData, playerSetData;
    DPThisFn playerVersion;
    PlayerCompareFn playerEquals;
};

Functions Originals() {
    return {reinterpret_cast<DPThisFn>(Original_DirectX_CDirectPlay_Construct), test::AnyFunction(Original_DirectX_CDirectPlay_Destroy),
            test::AnyFunction(Original_DirectX_CDirectPlay_Connect), test::AnyFunction(Original_DirectX_CDirectPlay_Disconnect),
            test::AnyFunction(Original_DirectX_CDirectPlay_DPConnect), test::AnyFunction(Original_DirectX_CDirectPlay_DPLConnect),
            test::AnyFunction(Original_DirectX_CDirectPlay_DPLDisconnect), test::AnyFunction(Original_DirectX_CDirectPlay_DPLConnectApplication),
            test::AnyFunction(Original_DirectX_CDirectPlay_DPEnumConnections), test::AnyFunction(Original_DirectX_CDirectPlay_DPInitializeConnection),
            test::AnyFunction(Original_DirectX_CDirectPlay_DPGetSessionDesc), test::AnyFunction(Original_DirectX_CDirectPlay_DPSetSessionDesc),
            test::AnyFunction(Original_DirectX_CDirectPlay_DPDestroyPlayer), test::AnyFunction(Original_DirectX_CDirectPlay_DPSetPlayerData),
            test::AnyFunction(Original_DirectX_CDirectPlay_DPGetPlayerData), test::AnyFunction(Original_DirectX_CDirectPlay_DPGetCaps),
            test::AnyFunction(Original_DirectX_CDirectPlay_DPLCreateCompoundAddress),
            test::AnyFunction(Original_DirectX_CDirectPlay_DPLGetConnectionSettings),
            test::AnyFunction(Original_DirectX_CDirectPlay_DPLSetConnectionSettings),
            reinterpret_cast<DPThisFn>(Original_DirectX_CPlayer_ConstructDefault),
            test::AnyFunction(Original_DirectX_CPlayer_SetDirectPlay), test::AnyFunction(Original_DirectX_CPlayer_GetName),
            test::AnyFunction(Original_DirectX_CPlayer_GetPlayerData), test::AnyFunction(Original_DirectX_CPlayer_SetPlayerData),
            test::AnyFunction(Original_DirectX_CPlayer_GetDirectPlayVersion), test::AnyFunction(Original_DirectX_CPlayer_Equals)};
}

Functions Ours() {
    return {reinterpret_cast<DPThisFn>(&DirectX_CDirectPlay_Construct),
            test::AnyFunction(&DirectX_CDirectPlay_Destroy),
            test::AnyFunction(&DirectX_CDirectPlay_Connect),
            test::AnyFunction(&DirectX_CDirectPlay_Disconnect),
            test::AnyFunction(&DirectX_CDirectPlay_DPConnect),
            test::AnyFunction(&DirectX_CDirectPlay_DPLConnect),
            test::AnyFunction(&DirectX_CDirectPlay_DPLDisconnect),
            test::AnyFunction(&DirectX_CDirectPlay_DPLConnectApplication),
            test::AnyFunction(&DirectX_CDirectPlay_DPEnumConnections),
            test::AnyFunction(&DirectX_CDirectPlay_DPInitializeConnection),
            test::AnyFunction(&DirectX_CDirectPlay_DPGetSessionDesc),
            test::AnyFunction(&DirectX_CDirectPlay_DPSetSessionDesc),
            test::AnyFunction(&DirectX_CDirectPlay_DPDestroyPlayer),
            test::AnyFunction(&DirectX_CDirectPlay_DPSetPlayerData),
            test::AnyFunction(&DirectX_CDirectPlay_DPGetPlayerData),
            test::AnyFunction(&DirectX_CDirectPlay_DPGetCaps),
            test::AnyFunction(&DirectX_CDirectPlay_DPLCreateCompoundAddress),
            test::AnyFunction(&DirectX_CDirectPlay_DPLGetConnectionSettings),
            test::AnyFunction(&DirectX_CDirectPlay_DPLSetConnectionSettings),
            reinterpret_cast<DPThisFn>(&DirectX_CPlayer_ConstructDefault),
            test::AnyFunction(&DirectX_CPlayer_SetDirectPlay),
            test::AnyFunction(&DirectX_CPlayer_GetName),
            test::AnyFunction(&DirectX_CPlayer_GetPlayerData),
            test::AnyFunction(&DirectX_CPlayer_SetPlayerData),
            test::AnyFunction(&DirectX_CPlayer_GetDirectPlayVersion),
            test::AnyFunction(&DirectX_CPlayer_Equals)};
}

struct Run {
    std::vector<std::uint32_t> log;
    std::uint8_t buffer[kBufferBytes];
    std::uint32_t eax = 0;
    bool threw = false;
    std::uint32_t throwInfo = 0;
};

int CatchFilter(EXCEPTION_POINTERS* info, Run* run) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    run->threw = true;
    run->throwInfo = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
    return EXCEPTION_EXECUTE_HANDLER;
}

std::uint32_t Call(const Functions& f, std::uint32_t op, std::uint8_t* buffer, const std::uint32_t a[4]) {
    void* const play = buffer;
    void* const player = buffer + kPlayerAt;
    switch (op) {
        case kCtor: return f.ctor(play, nullptr);
        case kDtor: return f.dtor(play, nullptr);
        case kConnect: return f.connect(play, nullptr);
        case kDisconnect: return f.disconnect(play, nullptr);
        case kDPConnect: return f.dpConnect(play, nullptr);
        case kDPLConnect: return f.dplConnect(play, nullptr);
        case kDPLDisconnect: return f.dplDisconnect(play, nullptr);
        case kConnectApplication: return f.connectApplication(play, nullptr, a[0]);
        case kEnumConnections: return f.enumConnections(play, nullptr, a[0], a[1], a[2], a[3]);
        case kInitializeConnection: return f.initializeConnection(play, nullptr, a[0], a[1]);
        case kGetSessionDesc: return f.getSessionDesc(play, nullptr, a[0], a[1]);
        case kSetSessionDesc: return f.setSessionDesc(play, nullptr, a[0], a[1]);
        case kDestroyPlayer: return f.destroyPlayer(play, nullptr, a[0]);
        case kSetPlayerData: return f.setPlayerData(play, nullptr, a[0], a[1], a[2], a[3]);
        case kGetPlayerData: return f.getPlayerData(play, nullptr, a[0], a[1], a[2], a[3]);
        case kGetCaps: return f.getCaps(play, nullptr, a[0], a[1]);
        case kCreateCompoundAddress: return f.createCompoundAddress(play, nullptr, a[0], a[1], a[2], a[3]);
        case kGetConnectionSettings: return f.getConnectionSettings(play, nullptr, a[0], a[1], a[2]);
        case kSetConnectionSettings: return f.setConnectionSettings(play, nullptr, a[0], a[1], a[2]);
        case kPlayerCtorDefault: return f.playerCtorDefault(player, nullptr);
        case kPlayerSetDirectPlay: return f.playerSetDirectPlay(player, nullptr, a[0]);
        case kPlayerGetName: return f.playerGetName(player, nullptr);
        case kPlayerGetData: return f.playerGetData(player, nullptr, a[0], a[1], a[2]);
        case kPlayerSetData: return f.playerSetData(player, nullptr, a[0], a[1], a[2]);
        case kPlayerVersion: return f.playerVersion(player, nullptr);
        case kPlayerEquals: return f.playerEquals(player, nullptr, buffer + kPlayerAt + a[0] % 4 * 4);
        default: return 0;
    }
}

// The call, with the game's exceptions caught (no objects to unwind here).
void GuardedCall(const Functions& f, std::uint32_t op, const std::uint32_t args[4], Run* run) {
    __try {
        run->eax = Call(f, op, run->buffer, args);
    } __except (CatchFilter(GetExceptionInformation(), run)) {
    }
}

Run RunOp(const Functions& f, std::uint32_t op, const std::uint8_t* start, const std::vector<std::int32_t>& results,
          std::uint32_t writeMask, const std::uint32_t args[4]) {
    Run run;
    std::memcpy(run.buffer, start, kBufferBytes);
    // The CPlayer at +0x20: directPlay = this run's CDirectPlay.
    reinterpret_cast<CPlayer*>(run.buffer + kPlayerAt)->directPlay =
        reinterpret_cast<framework::CDirectPlay*>(run.buffer);
    g_base = run.buffer;
    g_log = &run.log;
    g_results = results;
    g_nextResult = 0;
    g_writeMask = writeMask;
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(nullptr);
        if (op != kConnect) {
            stubs.Install<2, kThrowIfDPFailed>([](CGameData*, std::uint32_t, const std::uint32_t* a) {
                const char* const where = reinterpret_cast<const char*>(a[1]);
                Log({0x5bb890, a[0], where != nullptr ? static_cast<std::uint32_t>(std::strlen(where)) : 0,
                     where != nullptr ? static_cast<std::uint8_t>(where[std::strlen(where) - 1]) : 0u});
                return static_cast<std::uint32_t>(NextResult());
            });
        }
        const void* coCreate = reinterpret_cast<const void*>(&FakeCoCreateInstance);
        test::PatchBytes(kImportCoCreateInstance, &coCreate, 4);
        GuardedCall(f, op, args, &run);
        test::UnpatchBytes(kImportCoCreateInstance);
    }
    // Pointers stored or returned: by name.
    auto* const words = reinterpret_cast<std::uint32_t*>(run.buffer);
    for (std::uint32_t i = 0; i < kBufferBytes / 4; ++i) {
        const std::uint32_t named = Arg(words[i]);
        if (named != 0x57ac0000) {
            words[i] = named;
        }
    }
    run.eax = Arg(run.eax);
    g_log = nullptr;
    return run;
}

std::uint32_t RandomHResult(test::Rng& rng) {
    static constexpr std::uint32_t kCodes[] = {0x88770005, 0x8877000a, 0x80004005, 1, 0x88770118};
    return rng.Chance(2, 3) ? 0 : kCodes[rng.Below(sizeof(kCodes) / sizeof(kCodes[0]))];
}

void Compare(test::Context& ctx, const Functions& ours, int cases) {
    InstallVtables();
    const Functions originals = Originals();
    std::uint8_t start[kBufferBytes];
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start, sizeof(start));
        const std::uint32_t op = rng.Below(kOpCount);
        auto* const words = reinterpret_cast<std::uint32_t*>(start);
        // The CDirectPlay: the interfaces (null where the code tests them),
        // a version.
        const bool checked = op == kDtor || op == kCtor || op == kConnect || op == kDPConnect || op == kDPLConnect;
        words[1] = checked && rng.Chance(1, 3) ? 0 : U(&g_play);
        words[2] = (checked || op == kDisconnect) && rng.Chance(1, 3) ? 0 : U(&g_lobby);
        if (op == kDisconnect && words[2] == 0) {
            words[2] = U(&g_lobby);  // DPLDisconnect doesn't test it
        }
        std::vector<std::int32_t> results(16);
        for (auto& r : results) {
            r = static_cast<std::int32_t>(op == kConnect ? RandomHResult(rng) : rng.Chance(1, 2) ? 0 : rng.Next32());
        }
        std::uint32_t writeMask = rng.Chance(3, 4) ? 0xffffffffu : rng.Next32();
        if (op == kConnectApplication || op == kConnect) {
            // The IDirectPlay2 is called through, and Connect's catch
            // releases the IDirectPlay4A: the first creation must hand one out.
            writeMask |= 1;
        }
        std::uint32_t args[4];
        for (auto& a : args) {
            a = rng.Chance(1, 4) ? rng.Below(8) : rng.Next32();
        }
        const Run a = RunOp(originals, op, start, results, writeMask, args);
        const Run b = RunOp(ours, op, start, results, writeMask, args);
        bool same = S3RE_EXPECT(a.log == b.log);
        same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT_EQ(a.threw, b.threw);
        same &= S3RE_EXPECT_EQ(a.throwInfo, b.throwInfo);
        same &= S3RE_EXPECT_MEM_EQ(a.buffer, b.buffer, kBufferBytes);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %u", n, op);
            return;
        }
    }
}

// Wrong: DPGetCaps calls GetSessionDesc's slot.
std::uint32_t __fastcall WrongGetCaps(framework::CDirectPlay* self, void* edx, void* caps, std::uint32_t flags) {
    return DirectX_CDirectPlay_DPGetSessionDesc(self, edx, test::AnyPointer(caps),
                                                reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(flags)));
}

}  // namespace

S3RE_TEST(DirectPlayWrapper_MatchOriginal) {
    Compare(ctx, Ours(), 6000);
}

S3RE_TEST(DirectPlayWrapper_ComparisonDetectsWrongImplementation) {
    Functions wrong = Ours();
    wrong.getCaps = test::AnyFunction(&WrongGetCaps);
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, wrong, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}

// ---------------------------------------------------------------------------
// The player test
// ---------------------------------------------------------------------------

namespace {

struct StringSpec {
    bool none;
    std::uint32_t length;
    std::uint8_t count;
    std::uint8_t allocator;
    char text[24];
};

StringSpec RandomString(test::Rng& rng, const char* pool) {
    StringSpec spec{};
    spec.none = rng.Chance(1, 8);
    spec.length = rng.Chance(1, 8) ? 0 : 1 + rng.Below(6);
    static constexpr std::uint8_t kCounts[] = {0, 0, 0, 1, 2, 0xfe, 0xff};
    spec.count = kCounts[rng.Below(sizeof(kCounts))];
    spec.allocator = static_cast<std::uint8_t>(rng.Next32());
    for (std::uint32_t k = 0; k < spec.length; ++k) {
        spec.text[k] = pool[rng.Below(static_cast<std::uint32_t>(std::strlen(pool)))];
    }
    spec.text[spec.length] = 0;
    return spec;
}

String Build(const StringSpec& spec) {
    String s{};
    s.allocator = spec.allocator;
    if (spec.none) {
        return s;
    }
    auto* block = static_cast<char*>(msvc6::GameOperatorNew(spec.length + 2));
    block[0] = static_cast<char>(spec.count);
    std::memcpy(block + 1, spec.text, spec.length + 1);
    s.ptr = block + 1;
    s.len = spec.length;
    s.res = spec.length;
    return s;
}

std::vector<std::uint32_t> Contents(const String& s, bool allocator) {
    std::vector<std::uint32_t> words{s.ptr != nullptr ? 1u : 0u, s.len, s.res, allocator ? s.allocator : 0u};
    if (s.ptr != nullptr) {
        words.push_back(static_cast<std::uint8_t>(s.ptr[-1]));
        for (std::uint32_t i = 0; i <= s.len; ++i) {
            words.push_back(static_cast<std::uint8_t>(s.ptr[i]));
        }
    }
    return words;
}

// The count byte of a buffer that survives the call (a shared one), else a
// marker.
std::uint32_t SurvivingCount(const String& before, const StringSpec& spec) {
    if (spec.none || spec.count == 0 || spec.count >= 0xfe) {  // noqa-style: string count byte markers
        return 0xffff;
    }
    return static_cast<std::uint8_t>(before.ptr[-1]);
}

struct PlayerFunctions {
    DPThisFn ctorDefault;
    PlayerCtorFn ctor;
    DPThisFn dtor;
    PlayerCompareFn less;
};

constexpr std::uint32_t kGuard = 8;
constexpr std::uint32_t kPlayerBytes = sizeof(CPlayer);

void ForgetStrings(std::uint8_t* object) {
    CPlayer* const player = reinterpret_cast<CPlayer*>(object);
    player->name0c.ptr = nullptr;
    player->name1c.ptr = nullptr;
}

void ComparePlayers(test::Context& ctx, const PlayerFunctions& ours, int cases) {
    const PlayerFunctions originals{reinterpret_cast<DPThisFn>(Original_DirectX_CPlayer_ConstructDefault), test::AnyFunction(Original_DirectX_CPlayer_Construct),
                                    test::AnyFunction(Original_DirectX_CPlayer_Destroy), test::AnyFunction(Original_DirectX_CPlayer_Less)};
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        const std::uint32_t op = rng.Below(4);
        const char* const pool = rng.Chance(1, 2) ? "ab" : "abcXYZ\x80\xff";
        StringSpec specs[4];
        for (auto& spec : specs) {
            spec = RandomString(rng, pool);
        }
        std::uint8_t a[2][kPlayerBytes + 2 * kGuard], b[2][sizeof(a[0])];
        rng.Fill(a, sizeof(a));
        std::memcpy(b, a, sizeof(a));
        std::uint8_t* const objA = a[0] + kGuard;
        std::uint8_t* const objB = b[0] + kGuard;
        std::uint8_t* const otherA = a[1] + kGuard;
        std::uint8_t* const otherB = b[1] + kGuard;
        String sa[4], sb[4];
        for (int k = 0; k < 4; ++k) {
            sa[k] = Build(specs[k]);
            sb[k] = Build(specs[k]);
        }
        auto* const pa = reinterpret_cast<CPlayer*>(objA);
        auto* const pb = reinterpret_cast<CPlayer*>(objB);
        auto* const qa = reinterpret_cast<CPlayer*>(otherA);
        auto* const qb = reinterpret_cast<CPlayer*>(otherB);
        const std::uint32_t id = rng.Chance(1, 3) ? rng.Below(3) : rng.Next32();
        bool same = true;
        switch (op) {
            case 0: {
                const std::uint32_t ra = originals.ctorDefault(objA, nullptr);
                const std::uint32_t rb = ours.ctorDefault(objB, nullptr);
                same &= S3RE_EXPECT(ra == U(objA) && rb == U(objB));
                // Allocator bytes: the top byte of `this` (equal here: the
                // buffers are on the same stack page in most runs).
                same &= S3RE_EXPECT_EQ(pa->name0c.allocator, static_cast<std::uint8_t>(U(objA) >> 24));
                same &= S3RE_EXPECT_EQ(pb->name0c.allocator, static_cast<std::uint8_t>(U(objB) >> 24));
                pa->name0c.allocator = pb->name0c.allocator = pa->name1c.allocator = pb->name1c.allocator = 0;
                same &= S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
                for (int k = 0; k < 4; ++k) {
                    framework::EraseAndFree(&sa[k]);
                    framework::EraseAndFree(&sb[k]);
                }
                break;
            }
            case 1: {
                const void* ra = reinterpret_cast<void*>(originals.ctor(objA, nullptr, id, sa[0], sa[1]));
                const void* rb = reinterpret_cast<void*>(ours.ctor(objB, nullptr, id, sb[0], sb[1]));
                same &= S3RE_EXPECT(ra == objA && rb == objB);
                same &= S3RE_EXPECT(Contents(pa->name0c, true) == Contents(pb->name0c, true));
                same &= S3RE_EXPECT(Contents(pa->name1c, true) == Contents(pb->name1c, true));
                same &= S3RE_EXPECT_EQ(SurvivingCount(sa[0], specs[0]), SurvivingCount(sb[0], specs[0]));
                same &= S3RE_EXPECT_EQ(SurvivingCount(sa[1], specs[1]), SurvivingCount(sb[1], specs[1]));
                ForgetStrings(objA);
                ForgetStrings(objB);
                same &= S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
                for (int k = 2; k < 4; ++k) {
                    framework::EraseAndFree(&sa[k]);
                    framework::EraseAndFree(&sb[k]);
                }
                break;
            }
            case 2: {
                pa->name0c = sa[0];
                pa->name1c = sa[1];
                pb->name0c = sb[0];
                pb->name1c = sb[1];
                pa->id = pb->id = id;
                pa->directPlay = pb->directPlay = nullptr;
                const std::uint32_t ra = originals.dtor(objA, nullptr);
                const std::uint32_t rb = ours.dtor(objB, nullptr);
                same &= S3RE_EXPECT_EQ(ra, rb);
                same &= S3RE_EXPECT(Contents(pa->name0c, true) == Contents(pb->name0c, true));
                same &= S3RE_EXPECT(Contents(pa->name1c, true) == Contents(pb->name1c, true));
                same &= S3RE_EXPECT_EQ(SurvivingCount(sa[0], specs[0]), SurvivingCount(sb[0], specs[0]));
                same &= S3RE_EXPECT_EQ(SurvivingCount(sa[1], specs[1]), SurvivingCount(sb[1], specs[1]));
                ForgetStrings(objA);
                ForgetStrings(objB);
                same &= S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
                for (int k = 2; k < 4; ++k) {
                    framework::EraseAndFree(&sa[k]);
                    framework::EraseAndFree(&sb[k]);
                }
                break;
            }
            default: {
                pa->name0c = sa[0];
                pa->name1c = sa[1];
                pb->name0c = sb[0];
                pb->name1c = sb[1];
                qa->name0c = sa[2];
                qa->name1c = sa[3];
                qb->name0c = sb[2];
                qb->name1c = sb[3];
                const std::uint32_t otherId = rng.Chance(1, 2) ? id : rng.Below(3);
                pa->id = pb->id = id;
                qa->id = qb->id = otherId;
                const std::uint32_t ra = originals.less(objA, nullptr, otherA);
                const std::uint32_t rb = ours.less(objB, nullptr, otherB);
                same &= S3RE_EXPECT_EQ(ra & 0xff, rb & 0xff);
                for (auto* object : {objA, objB, otherA, otherB}) {
                    auto* const p = reinterpret_cast<CPlayer*>(object);
                    for (String* s : {&p->name0c, &p->name1c}) {
                        same &= S3RE_EXPECT(s->ptr == nullptr || s->ptr[s->len] == 0);
                    }
                }
                same &= S3RE_EXPECT(Contents(pa->name0c, true) == Contents(pb->name0c, true));
                same &= S3RE_EXPECT(Contents(qa->name1c, true) == Contents(qb->name1c, true));
                for (auto* object : {objA, objB, otherA, otherB}) {
                    auto* const p = reinterpret_cast<CPlayer*>(object);
                    framework::EraseAndFree(&p->name0c);
                    framework::EraseAndFree(&p->name1c);
                }
                same &= S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
                break;
            }
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %u, id %u", n, op, id);
            return;
        }
    }
}

// Wrong: the second names are not compared.
std::uint32_t __fastcall WrongLess(void* self, void* edx, const s3re::game::framework::CPlayer* other) {
    const auto* const mine = static_cast<const CPlayer*>(self);
    const auto* const theirs = static_cast<const CPlayer*>(other);
    const std::uint32_t result = DirectX_CPlayer_Less(reinterpret_cast<framework::CPlayer*>(self), edx, other);
    if ((result & 0xff) != 0 && mine->id >= theirs->id) {
        return 0;
    }
    return result;
}

}  // namespace

S3RE_TEST(DirectPlayPlayer_MatchOriginal) {
    ComparePlayers(ctx,
                   {reinterpret_cast<DPThisFn>(&DirectX_CPlayer_ConstructDefault), test::AnyFunction(&DirectX_CPlayer_Construct),
                    test::AnyFunction(&DirectX_CPlayer_Destroy), test::AnyFunction(&DirectX_CPlayer_Less)},
                   6000);
}

S3RE_TEST(DirectPlayPlayer_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    ComparePlayers(probe,
                   {reinterpret_cast<DPThisFn>(&DirectX_CPlayer_ConstructDefault), test::AnyFunction(&DirectX_CPlayer_Construct),
                    test::AnyFunction(&DirectX_CPlayer_Destroy), test::AnyFunction(&WrongLess)},
                   2000);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game

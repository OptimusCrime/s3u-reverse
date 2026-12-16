// The connection requests of CMenuSharedData (Dirk\MenuShared.cpp; r20-part2).
// All thiscall with two stack arguments (ret 8), EAX: CMenuSharedData::Unlock's.
// Each holds the shared data's lock (Lock 0x467290 / Unlock 0x4672b0), sets
// the requested net state (+0x0c) and wakes the menu net thread through its
// event (net_to_event +0, the handle at +8): the framework's
// VERIFY(PulseEvent(hHandle)) inlined; on failure an empty location string
// is built from "" (0x7a7868) and Win32::ThrowWin32Error 0x610de0 gets
// "PulseEvent (hHandle)", "Win32\synchronize.ipp", line 289,
// GetLastError() and it; after its (impossible) return the location is
// erased and freed.
//
// CMenuSharedData::RequestOpenConnection (0x00467390): (providerIndex,
//   const string* address). The connection shortcut [IndexCheck 0x4684c0
//   (providerIndex)] of the list +0x18 (0x40 bytes each); when its service
//   provider (GetServiceProvider 0x5bac80) is DPSPGUID_TCPIP (0x65b4f8): a
//   CTCPConnectionShortcut 0x5bacb0 built from a by-value copy of *address
//   (_Tidy(false), assign(address, 0, -1)) becomes the current shortcut
//   (+0x7c, operator= 0x5ba9c0; the local destroyed 0x5ba7b0) and +0xbc =
//   *address; otherwise the list's element [providerIndex] (the inlined
//   WCValOrderedVector::operator[]: an index outside 0..length-1 is clamped
//   with the error hook 0x59f200; an empty list calls the hook twice, grows
//   to one element (resize(1) 0x4685b0 when the capacity is 0; on failure
//   element 0 is used as it is) through its vtable slot 1 (0) and sets
//   length 1) becomes current. Then requested state 2 (open the
//   connection); the session description +0xcc..+0x11b is copied from a
//   default CRunningSession (0x5bb040) and its name +0x11c assigned from
//   the local's, whose inlined destructor follows (_Split 0x4020a0, the
//   inlined erase, _Tidy(true)). Then the pulse.
// CMenuSharedData::RequestCreateSession (0x00467900): (const string*
//   gameName, const string* password). Requested state 5 (host); when
//   the current shortcut's provider is TCP/IP it is replaced by a
//   CTCPConnectionShortcut made from an empty string (string(string(""),
//   0, -1) inlined into the by-value argument); game name +0x12c =
//   *gameName (assign 0x401d60), password +0x14c = *password (the
//   same assign inlined), the lobby group +0x168 cleared (CGroup::Clear
//   0x5dadf0). Then the pulse.
// CMenuSharedData::RequestJoinLobbyGame (0x00467e00): (const CGroup* game,
//   const string* password). Only while the net state (+8) is 0 or 1:
//   requested state 4 (join); the game's host address text
//   (CGroup::GetAddressText 0x5db390 into a local) makes a
//   CTCPConnectionShortcut that becomes current (the text destroyed:
//   erase(0, npos) 0x407b10, _Tidy(true)); the session description is a
//   CRunningSession 0x5bb060 made from the game's GUID (CGroup::GetBlock54
//   0x5db4c0) (copied as above, its name destroyed by erase / _Tidy); game
//   name = "" (through a local: _Tidy(false), assign(ptr, n) 0x4021c0,
//   assign, _Tidy(true)), password = *password, lobby group = *game
//   (CGroup::operator= 0x5db590). Then the pulse.
//
// Unwinding: each function's unwind map (funcinfo 0x675818 / 0x6758e8 /
// 0x675990) is reproduced as a table (state -> parent, action) run by a
// __finally block: the local shortcut, the session's name, the temporaries
// and the location string, in the original's order.
//
// Known differences (uninitialized stack data, docs/reimplementation_notes.md):
// - The strings' allocator bytes are uninitialized frame bytes in the
//   original, ours 0. The by-value argument's first dword (allocator plus
//   three padding bytes) reaches the CTCPConnectionShortcut constructor,
//   which never reads it; the others never leave the frame.
// - RequestOpenConnection's default CRunningSession (0x5bb040) only sets
//   its first dword and its name; the original copies the other 76 bytes of
//   the description (+0xd0..+0x11b of the shared data) from its frame
//   (the leftovers of the destroyed local shortcut and older calls), ours
//   copies zeros. The menu net thread copies the description each step
//   (0x45f655) but opens a session with it only when joining (state 4),
//   which is requested after a session was chosen (0x4676e0's callers
//   write the description first) or by RequestJoinLobbyGame, both of which
//   overwrite it. The tests mask these bytes.

#include "game/framework/netsession_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void* __fastcall DirectX_CTCPConnectionShortcut_Construct(
    void* self, void*, msvc6::String host);  // game/framework/directx_netsession_game.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // game/framework/win32_throwers.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::String;

S3RE_CODE_CONSTANT std::uintptr_t kLock = S3RE_CODE(0x00467290, CMenuSharedData_Lock);                // CMenuSharedData::Lock (ours)
S3RE_CODE_CONSTANT std::uintptr_t kUnlock = S3RE_CODE(0x004672b0, CMenuSharedData_Unlock);              // CMenuSharedData::Unlock (ours)
S3RE_CODE_CONSTANT std::uintptr_t kIndexCheck = S3RE_CODE(0x004684c0, WCValOrderedVector_CConnectionShortcut_IndexCheck);          // WCValOrderedVector<CConnectionShortcut>::IndexCheck
S3RE_CODE_CONSTANT std::uintptr_t kShortcutResize = S3RE_CODE(0x004685b0, WCValOrderedVector_CConnectionShortcut_resize);      // WCValOrderedVector<CConnectionShortcut>::resize
S3RE_CODE_CONSTANT std::uintptr_t kErrorHook = S3RE_CODE(0x0059f200, NoOp);           // the containers' error hook (`ret`)
S3RE_CODE_CONSTANT std::uintptr_t kGetServiceProvider = S3RE_CODE(0x005bac80, DirectX_CConnectionShortcut_GetServiceProvider);  // CConnectionShortcut::GetServiceProvider
constexpr std::uintptr_t kTcpShortcutConstruct = 0x005bacb0;  // CTCPConnectionShortcut(string)
S3RE_CODE_CONSTANT std::uintptr_t kShortcutAssign = S3RE_CODE(0x005ba9c0, DirectX_CConnectionShortcut_Assign);      // CConnectionShortcut::operator=
S3RE_CODE_CONSTANT std::uintptr_t kShortcutDestroy = S3RE_CODE(0x005ba7b0, DirectX_CConnectionShortcut_Destroy);     // ~CConnectionShortcut
S3RE_CODE_CONSTANT std::uintptr_t kSessionDefault = S3RE_CODE(0x005bb040, NetSession_Init_5bb040);      // CRunningSession() (NetSession::Init_5bb040)
S3RE_CODE_CONSTANT std::uintptr_t kSessionFromGuid = S3RE_CODE(0x005bb060, DirectX_CRunningSession_Construct);     // CRunningSession(const GUID*)
S3RE_CODE_CONSTANT std::uintptr_t kSessionDestroy = S3RE_CODE(0x0045f060, DestroyStringMember50_45f060);      // ~CRunningSession (DestroyStringMember50_45f060)
S3RE_CODE_CONSTANT std::uintptr_t kGroupClear = S3RE_CODE(0x005dadf0, LobbyClient_CGroup_Clear);          // LobbyClient::CGroup::Clear
S3RE_CODE_CONSTANT std::uintptr_t kGroupAddressText = S3RE_CODE(0x005db390, LobbyClient_CGroup_GetAddressText);    // LobbyClient::CGroup::GetAddressText
S3RE_CODE_CONSTANT std::uintptr_t kGroupGuid = S3RE_CODE(0x005db4c0, LobbyClient_CGroup_GetBlock54);           // LobbyClient::CGroup::GetBlock54
S3RE_CODE_CONSTANT std::uintptr_t kGroupAssign = S3RE_CODE(0x005db590, LobbyClient_CGroup_Assign);         // LobbyClient::CGroup::operator=
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;     // Win32::ThrowWin32Error
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);      // std::string::_Tidy_free (ours)
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);       // std::string::~string (ours)

constexpr std::uint32_t kLinePulseEvent = 289;   // Win32\synchronize.ipp, CEvent::Pulse
constexpr std::uint32_t kAllChars = 0xffffffffu;  // the literal -1 of the inlined string copies
constexpr std::uint32_t kShortcutBytes = 0x40;   // sizeof(CConnectionShortcut)
constexpr std::uint32_t kSessionBytes = 0x60;    // sizeof(CRunningSession)
constexpr std::uint32_t kDescriptionBytes = 0x50;  // its DPSESSIONDESC2 part (copied to +0xcc)
constexpr std::uint32_t kEventHandle = 8;        // Win32::CEvent: the handle
constexpr std::uint32_t kVectorSlotGrow = 1;     // the shortcut list's vtable slot called on an empty list

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);

std::uintptr_t Addr(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }
std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(Addr(p)); }
std::uint32_t Call0(std::uintptr_t fn, std::uintptr_t self) { return reinterpret_cast<Thiscall0>(fn)(self, nullptr); }
std::uint32_t Call1(std::uintptr_t fn, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Thiscall1>(fn)(self, nullptr, a);
}

MenuSharedData& Shared(std::uintptr_t self) { return *reinterpret_cast<MenuSharedData*>(self); }

// An empty string as the inlined constructors leave it: the allocator byte
// (an uninitialized frame byte in the original, see the header), _Tidy(false).
void MakeEmpty(String* s) {
    s->allocator = 0;
    msvc6::String_Tidy(s, nullptr, 0);
}

bool IsTcpIp(std::uintptr_t shortcut) {
    const auto* provider = reinterpret_cast<const std::uint32_t*>(
        static_cast<std::uintptr_t>(Call0(kGetServiceProvider, shortcut)));
    return std::memcmp(provider, g_dpspGuidTcpip.get(), 16) == 0;
}

// The inlined erase(0, npos) of the session's name (0x467524..0x46758e:
// _Split, memmove, _Grow, _Eos).
void EraseInline(String* name) {
    msvc6::detail::Erase(name, 0, msvc6::detail::Npos());
}

// The description of `session` (a CRunningSession) copied to the shared
// data, its name assigned.
void TakeSession(MenuSharedData& shared, const std::uint8_t* session) {
    std::memcpy(shared.session, session, kDescriptionBytes);
    msvc6::String_AssignSubstr(&shared.session_name, nullptr,
                               reinterpret_cast<const String*>(session + kDescriptionBytes), 0,
                               msvc6::detail::Npos());
}

// The pulse's location string: string(""), then a copy, assigned (0x4675e0,
// 0x467b7c: through string(const char*) 0x407a50; 0x46809f: through
// _Tidy(false) and assign(ptr, n)).
enum class FirstCopy { kFromText, kAssignChars };

struct PulseFrame {
    std::uint32_t flags;  // bit 0: the location is built
    String location;
    String text;  // tmpA
    String copy;  // tmpB
};

void BuildLocation(PulseFrame& f, FirstCopy how, volatile int& state, int textState) {
    const std::uint8_t allocator = 0;  // uninitialized frame bytes in the original
    const char* const empty = texts::kEmpty.c_str();
    if (empty != nullptr) {  // always (a static text)
        if (how == FirstCopy::kFromText) {
            msvc6::String_FromText(&f.text, nullptr, empty, &allocator);
        } else {
            MakeEmpty(&f.text);
            msvc6::String_AssignChars(&f.text, nullptr, empty, msvc6::detail::Length(empty));
        }
        state = textState;
        msvc6::String_FromSubstr(&f.copy, nullptr, &f.text, 0, kAllChars, &allocator);
        state = textState + 1;
        msvc6::String_AssignSubstr(&f.location, nullptr, &f.copy, 0, msvc6::detail::Npos());
        state = textState;
        msvc6::String_Tidy(&f.copy, nullptr, 1);
        state = textState - 1;
        msvc6::String_Tidy(&f.text, nullptr, 1);
    }
}

// VERIFY(PulseEvent(event->hHandle)). `locationState` is the state of the
// built location (its text and copy are the next two), `thrownState` the
// one while ThrowWin32Error runs, `eraseState` the one of the erase after.
void PulseNetThread(MenuSharedData& shared, PulseFrame& f, FirstCopy how, volatile int& state, int locationState,
                    int thrownState, int eraseState) {
    const auto handle = *reinterpret_cast<void* const*>(static_cast<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(shared.net_to_event)) + kEventHandle);
    if (g_importPulseEvent.get()(handle) == 0) {
        MakeEmpty(&f.location);
        state = locationState;
        BuildLocation(f, how, state, locationState + 1);
        f.flags = 1;
        state = thrownState;
        const std::uint32_t error = g_importGetLastError.get()();
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kVerifyPulseEvent.c_str(),
                                                           texts::kSynchronizeIpp.c_str(),
                                                           static_cast<std::int32_t>(kLinePulseEvent), error,
                                                           &f.location);
    }
    state = -1;
    if ((f.flags & 1) != 0) {  // only after ThrowWin32Error returned
        state = eraseState;
        msvc6::String_Erase(&f.location, nullptr, 0, msvc6::detail::Npos());
        state = -1;
        msvc6::String_Tidy(&f.location, nullptr, 1);
    }
}

// The unwind actions shared by the three maps.
enum class Undo { kShortcut, kSession, kTidyFree, kDestroy, kIfBuilt };
struct UnwindEntry {
    int parent;
    Undo action;
    int local;  // which local (per function)
};

void UndoString(Undo action, String* s, const PulseFrame& f) {
    switch (action) {
    case Undo::kTidyFree:
        Call0(kStringTidyFree, Addr(s));
        break;
    case Undo::kDestroy:
        Call0(kStringDestroy, Addr(s));
        break;
    case Undo::kIfBuilt:
        if ((f.flags & 1) != 0) {
            s->Destroy();
        }
        break;
    default:
        break;
    }
}

// ---------------------------------------------------------------------------
// RequestOpenConnection (0x467390)
// ---------------------------------------------------------------------------

struct OpenFrame {
    PulseFrame pulse;
    alignas(4) std::uint8_t local[kSessionBytes];  // the TCP shortcut, later the default session
};

enum OpenLocal { kOpenLocal, kOpenName, kOpenLocation, kOpenText, kOpenCopy };

// The unwind map of funcinfo 0x675818.
constexpr UnwindEntry kOpenUnwind[8] = {
    {-1, Undo::kShortcut, kOpenLocal},      // 0
    {-1, Undo::kSession, kOpenLocal},       // 1
    {-1, Undo::kTidyFree, kOpenName},       // 2
    {-1, Undo::kTidyFree, kOpenLocation},   // 3
    {3, Undo::kTidyFree, kOpenText},        // 4
    {4, Undo::kTidyFree, kOpenCopy},        // 5
    {-1, Undo::kIfBuilt, kOpenLocation},    // 6
    {-1, Undo::kTidyFree, kOpenLocation},   // 7
};

String* OpenString(OpenFrame& f, int local) {
    switch (local) {
    case kOpenName: return reinterpret_cast<String*>(f.local + kDescriptionBytes);
    case kOpenLocation: return &f.pulse.location;
    case kOpenText: return &f.pulse.text;
    default: return &f.pulse.copy;
    }
}

void UnwindOpen(OpenFrame& f, int state) {
    for (int s = state; s >= 0; s = kOpenUnwind[s].parent) {
        const UnwindEntry& e = kOpenUnwind[s];
        if (e.action == Undo::kShortcut) {
            reinterpret_cast<framework::CConnectionShortcut*>(f.local)->Destroy();
        } else if (e.action == Undo::kSession) {
            Call0(kSessionDestroy, Addr(f.local));
        } else {
            UndoString(e.action, OpenString(f, e.local), f.pulse);
        }
    }
}

// The inlined WCValOrderedVector<CConnectionShortcut>::operator[](index)
// (0x467463..0x4674c4): the element's index.
std::uint32_t ShortcutIndex(watcom::VectorBase& list, std::int32_t index) {
    const auto lastIndex = static_cast<std::int32_t>(list.length - 1);
    if (index >= 0 && index <= lastIndex) {
        return static_cast<std::uint32_t>(index);
    }
    const std::uintptr_t self = Addr(&list);
    if (list.length != 0) {
        const std::int32_t clamped = index < 0 ? 0 : lastIndex;
        Call0(kErrorHook, self);
        return static_cast<std::uint32_t>(clamped);
    }
    Call0(kErrorHook, self);
    Call0(kErrorHook, self);
    if (list.capacity == 0 && Call1(kShortcutResize, self, 1) == 0) {
        return 0;
    }
    const auto* vtable = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(list.vtable));
    Call1(vtable[kVectorSlotGrow], self, 0);
    list.length = 1;
    return 0;
}

std::uint32_t RequestOpenConnection(MenuSharedData* self, std::uint32_t providerIndex, const String* address) {
    MenuSharedData& shared = Shared(reinterpret_cast<std::uintptr_t>(self));
    OpenFrame f;
    f.pulse.flags = 0;
    std::memset(f.local, 0, sizeof(f.local));  // the original's frame leftovers (see the header)
    volatile int state = -1;
    __try {
        reinterpret_cast<MenuSharedData*>(reinterpret_cast<std::uintptr_t>(self))->Lock();
        const std::uint32_t checked = Call1(kIndexCheck, Addr(&shared.shortcuts), providerIndex);
        if (IsTcpIp(shared.shortcuts.data + (checked << 6))) {
            String name;
            MakeEmpty(&name);
            msvc6::String_AssignSubstr(&name, nullptr, address, 0, kAllChars);
            const std::uint32_t made = Word(
                S3RE_CALL(kTcpShortcutConstruct, DirectX_CTCPConnectionShortcut_Construct)(f.local, nullptr, name));
            state = 0;
            Call1(kShortcutAssign, Addr(shared.shortcut), made);
            state = -1;
            reinterpret_cast<framework::CConnectionShortcut*>(f.local)->Destroy();
            msvc6::String_AssignSubstr(&shared.text_bc, nullptr, address, 0, msvc6::detail::Npos());
        } else {
            const std::uint32_t index = ShortcutIndex(shared.shortcuts, static_cast<std::int32_t>(providerIndex));
            Call1(kShortcutAssign, Addr(shared.shortcut), shared.shortcuts.data + (index << 6));
        }
        shared.requested_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
        const auto* session = reinterpret_cast<const std::uint8_t*>(
            static_cast<std::uintptr_t>(Call0(kSessionDefault, Addr(f.local))));
        state = 1;
        TakeSession(shared, session);
        state = 2;
        EraseInline(reinterpret_cast<String*>(f.local + kDescriptionBytes));
        state = -1;
        msvc6::String_Tidy(reinterpret_cast<String*>(f.local + kDescriptionBytes), nullptr, 1);
        PulseNetThread(shared, f.pulse, FirstCopy::kFromText, state, 3, 6, 7);
    } __finally {
        if (AbnormalTermination()) {
            UnwindOpen(f, state);
        }
    }
    return reinterpret_cast<MenuSharedData*>(reinterpret_cast<std::uintptr_t>(self))->Unlock();
}

// ---------------------------------------------------------------------------
// RequestCreateSession (0x467900)
// ---------------------------------------------------------------------------

struct CreateFrame {
    PulseFrame pulse;  // the pulse's text and copy also serve the empty name
    String* argument;  // the by-value argument being built
    alignas(4) std::uint8_t local[kShortcutBytes];
};

enum CreateLocal { kCreateArgument, kCreateText, kCreateCopy, kCreateLocal, kCreateLocation };

// The unwind map of funcinfo 0x6758e8.
constexpr UnwindEntry kCreateUnwind[9] = {
    {-1, Undo::kTidyFree, kCreateArgument},  // 0
    {0, Undo::kTidyFree, kCreateText},       // 1
    {1, Undo::kTidyFree, kCreateCopy},       // 2
    {-1, Undo::kShortcut, kCreateLocal},     // 3
    {-1, Undo::kTidyFree, kCreateLocation},  // 4
    {4, Undo::kTidyFree, kCreateText},       // 5
    {5, Undo::kTidyFree, kCreateCopy},       // 6
    {-1, Undo::kIfBuilt, kCreateLocation},   // 7
    {-1, Undo::kTidyFree, kCreateLocation},  // 8
};

void UnwindCreate(CreateFrame& f, int state) {
    for (int s = state; s >= 0; s = kCreateUnwind[s].parent) {
        const UnwindEntry& e = kCreateUnwind[s];
        if (e.action == Undo::kShortcut) {
            reinterpret_cast<framework::CConnectionShortcut*>(f.local)->Destroy();
            continue;
        }
        String* const s2 = e.local == kCreateArgument ? f.argument
                           : e.local == kCreateText   ? &f.pulse.text
                           : e.local == kCreateCopy   ? &f.pulse.copy
                                                      : &f.pulse.location;
        UndoString(e.action, s2, f.pulse);
    }
}

// The by-value argument = string(string(""), 0, -1) (0x467959..0x467a2c).
void BuildEmptyArgument(CreateFrame& f, String* argument, volatile int& state) {
    f.argument = argument;
    MakeEmpty(argument);
    state = 0;
    const char* const empty = texts::kEmpty.c_str();
    if (empty == nullptr) {  // never (a static text)
        return;
    }
    MakeEmpty(&f.pulse.text);
    msvc6::String_AssignChars(&f.pulse.text, nullptr, empty, msvc6::detail::Length(empty));
    state = 1;
    MakeEmpty(&f.pulse.copy);
    msvc6::String_AssignSubstr(&f.pulse.copy, nullptr, &f.pulse.text, 0, kAllChars);
    state = 2;
    msvc6::String_AssignSubstr(argument, nullptr, &f.pulse.copy, 0, msvc6::detail::Npos());
    state = 1;
    msvc6::String_Tidy(&f.pulse.copy, nullptr, 1);
    state = 0;
    msvc6::String_Tidy(&f.pulse.text, nullptr, 1);
}

std::uint32_t RequestCreateSession(MenuSharedData* self, const String* gameName, const String* password) {
    MenuSharedData& shared = Shared(reinterpret_cast<std::uintptr_t>(self));
    CreateFrame f;
    f.pulse.flags = 0;
    f.argument = nullptr;
    volatile int state = -1;
    __try {
        reinterpret_cast<MenuSharedData*>(reinterpret_cast<std::uintptr_t>(self))->Lock();
        shared.requested_state = static_cast<std::int32_t>(MenuNetState::kCreate);
        if (IsTcpIp(Addr(shared.shortcut))) {
            String name;
            BuildEmptyArgument(f, &name, state);
            state = -1;
            const std::uint32_t made = Word(
                S3RE_CALL(kTcpShortcutConstruct, DirectX_CTCPConnectionShortcut_Construct)(f.local, nullptr, name));
            state = 3;
            Call1(kShortcutAssign, Addr(shared.shortcut), made);
            state = -1;
            reinterpret_cast<framework::CConnectionShortcut*>(f.local)->Destroy();
        }
        msvc6::String_AssignSubstr(&shared.game_name, nullptr, gameName, 0, msvc6::detail::Npos());
        // 0x467a7e: the inlined operator= (assign(x, 0, npos)).
        msvc6::String_AssignSubstr(&shared.password, nullptr, password, 0, msvc6::detail::Npos());
        reinterpret_cast<lobby::Group*>(shared.lobby_group)->Clear();
        PulseNetThread(shared, f.pulse, FirstCopy::kFromText, state, 4, 7, 8);
    } __finally {
        if (AbnormalTermination()) {
            UnwindCreate(f, state);
        }
    }
    return reinterpret_cast<MenuSharedData*>(reinterpret_cast<std::uintptr_t>(self))->Unlock();
}

// ---------------------------------------------------------------------------
// RequestJoinLobbyGame (0x467e00)
// ---------------------------------------------------------------------------

struct JoinFrame {
    PulseFrame pulse;
    String text;  // the host address, then the GUID's room, then the empty name
    alignas(4) std::uint8_t local[kSessionBytes];  // the TCP shortcut, then the session
};

enum JoinLocal { kJoinText, kJoinLocal, kJoinName, kJoinLocation, kJoinPulseText, kJoinPulseCopy };

// The unwind map of funcinfo 0x675990.
constexpr UnwindEntry kJoinUnwind[11] = {
    {-1, Undo::kDestroy, kJoinText},        // 0
    {0, Undo::kShortcut, kJoinLocal},       // 1
    {-1, Undo::kTidyFree, kJoinText},       // 2
    {-1, Undo::kSession, kJoinLocal},       // 3
    {-1, Undo::kTidyFree, kJoinName},       // 4
    {-1, Undo::kTidyFree, kJoinText},       // 5
    {-1, Undo::kTidyFree, kJoinLocation},   // 6
    {6, Undo::kTidyFree, kJoinPulseText},   // 7
    {7, Undo::kTidyFree, kJoinPulseCopy},   // 8
    {-1, Undo::kIfBuilt, kJoinLocation},    // 9
    {-1, Undo::kTidyFree, kJoinLocation},   // 10
};

void UnwindJoin(JoinFrame& f, int state) {
    for (int s = state; s >= 0; s = kJoinUnwind[s].parent) {
        const UnwindEntry& e = kJoinUnwind[s];
        if (e.action == Undo::kShortcut) {
            reinterpret_cast<framework::CConnectionShortcut*>(f.local)->Destroy();
            continue;
        }
        if (e.action == Undo::kSession) {
            Call0(kSessionDestroy, Addr(f.local));
            continue;
        }
        String* const s2 = e.local == kJoinText        ? &f.text
                           : e.local == kJoinName      ? reinterpret_cast<String*>(f.local + kDescriptionBytes)
                           : e.local == kJoinLocation  ? &f.pulse.location
                           : e.local == kJoinPulseText ? &f.pulse.text
                                                       : &f.pulse.copy;
        UndoString(e.action, s2, f.pulse);
    }
}

std::uint32_t RequestJoinLobbyGame(MenuSharedData* self, std::uintptr_t game, const String* password) {
    MenuSharedData& shared = Shared(reinterpret_cast<std::uintptr_t>(self));
    JoinFrame f;
    f.pulse.flags = 0;
    volatile int state = -1;
    __try {
        reinterpret_cast<MenuSharedData*>(reinterpret_cast<std::uintptr_t>(self))->Lock();
        if (shared.net_state != static_cast<std::int32_t>(MenuNetState::kNone) &&
            shared.net_state != static_cast<std::int32_t>(MenuNetState::kIdle)) {
            __leave;
        }
        shared.requested_state = static_cast<std::int32_t>(MenuNetState::kJoin);
        const auto* host = reinterpret_cast<const String*>(
            static_cast<std::uintptr_t>(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(reinterpret_cast<lobby::Group*>(game)->GetAddressText(&f.text)))));
        state = 0;
        String name;
        MakeEmpty(&name);
        msvc6::String_AssignSubstr(&name, nullptr, host, 0, kAllChars);
        const std::uint32_t made = Word(
            S3RE_CALL(kTcpShortcutConstruct, DirectX_CTCPConnectionShortcut_Construct)(f.local, nullptr, name));
        state = 1;
        Call1(kShortcutAssign, Addr(shared.shortcut), made);
        state = 0;
        reinterpret_cast<framework::CConnectionShortcut*>(f.local)->Destroy();
        state = 2;
        msvc6::String_Erase(&f.text, nullptr, 0, msvc6::detail::Npos());
        state = -1;
        msvc6::String_Tidy(&f.text, nullptr, 1);
        // 0x467ee1: the session from the game's GUID (written over the text's slot).
        const std::uint32_t guid = reinterpret_cast<lobby::Group*>(game)->GetBlock54(Word(&f.text));
        Call1(kSessionFromGuid, Addr(f.local), guid);
        auto* const sessionName = reinterpret_cast<String*>(f.local + kDescriptionBytes);
        state = 3;
        TakeSession(shared, f.local);
        state = 4;
        msvc6::String_Erase(sessionName, nullptr, 0, msvc6::detail::Npos());
        state = -1;
        msvc6::String_Tidy(sessionName, nullptr, 1);
        // 0x467f72: game name = "".
        const char* const empty = texts::kEmpty.c_str();
        if (empty != nullptr) {  // always (a static text)
            MakeEmpty(&f.text);
            msvc6::String_AssignChars(&f.text, nullptr, empty, msvc6::detail::Length(empty));
            state = 5;
            msvc6::String_AssignSubstr(&shared.game_name, nullptr, &f.text, 0, msvc6::detail::Npos());
            state = -1;
            msvc6::String_Tidy(&f.text, nullptr, 1);
        }
        msvc6::String_AssignSubstr(&shared.password, nullptr, password, 0, msvc6::detail::Npos());
        reinterpret_cast<lobby::Group*>(shared.lobby_group)->Assign(static_cast<std::uint32_t>(game));
        PulseNetThread(shared, f.pulse, FirstCopy::kAssignChars, state, 6, 9, 10);
    } __finally {
        if (AbnormalTermination()) {
            UnwindJoin(f, state);
        }
    }
    return reinterpret_cast<MenuSharedData*>(reinterpret_cast<std::uintptr_t>(self))->Unlock();
}

}  // namespace

using RequestOpenConnectionFn = std::uint32_t(__fastcall*)(MenuSharedData* self, void* edx, std::uint32_t providerIndex,
                                                           const String* address);
using RequestCreateSessionFn = std::uint32_t(__fastcall*)(MenuSharedData* self, void* edx, const String* gameName,
                                                          const String* password);
using RequestJoinLobbyGameFn = std::uint32_t(__fastcall*)(MenuSharedData* self, void* edx, std::uintptr_t game,
                                                          const String* password);

std::uint32_t __fastcall CMenuSharedData_RequestOpenConnection(MenuSharedData* self, void* edx,
                                                               std::uint32_t providerIndex, const String* address);
std::uint32_t __fastcall CMenuSharedData_RequestCreateSession(MenuSharedData* self, void* edx, const String* gameName,
                                                              const String* password);
std::uint32_t __fastcall CMenuSharedData_RequestJoinLobbyGame(MenuSharedData* self, void* edx, std::uintptr_t game,
                                                              const String* password);

S3RE_HOOK(0x00467390, CMenuSharedData_RequestOpenConnection, decltype(&CMenuSharedData_RequestOpenConnection),
          Original_CMenuSharedData_RequestOpenConnection, CMenuSharedData_RequestOpenConnection);
S3RE_HOOK(0x00467900, CMenuSharedData_RequestCreateSession, decltype(&CMenuSharedData_RequestCreateSession),
          Original_CMenuSharedData_RequestCreateSession, CMenuSharedData_RequestCreateSession);
S3RE_HOOK(0x00467e00, CMenuSharedData_RequestJoinLobbyGame, decltype(&CMenuSharedData_RequestJoinLobbyGame),
          Original_CMenuSharedData_RequestJoinLobbyGame, CMenuSharedData_RequestJoinLobbyGame);

// Purpose: Asks the menu net thread to open the connection the player
// picked in the connection dialog (for TCP/IP with the typed address),
// forgetting any chosen session.
std::uint32_t __fastcall CMenuSharedData_RequestOpenConnection(MenuSharedData* self, void*, std::uint32_t providerIndex,
                                                               const String* address) {
    return RequestOpenConnection(self, providerIndex, address);
}

// Purpose: Asks the menu net thread to host a new multiplayer game with
// the given game and player names (over TCP/IP: on this machine).
std::uint32_t __fastcall CMenuSharedData_RequestCreateSession(MenuSharedData* self, void*, const String* gameName,
                                                              const String* password) {
    return RequestCreateSession(self, gameName, password);
}

// Purpose: Asks the menu net thread to join a game found in the online
// lobby: its host's address and session become the connection to open.
std::uint32_t __fastcall CMenuSharedData_RequestJoinLobbyGame(MenuSharedData* self, void*, std::uintptr_t game,
                                                              const String* password) {
    return RequestJoinLobbyGame(self, game, password);
}

// For the emulator's self-test (specs/self_test.py): RequestOpenConnection
// with the description's dwSize (+0xcc) left at 1, next to the bytes the
// spec ignores.
std::uint32_t __fastcall WrongRequestOpenConnectionSize(std::uintptr_t self, void* edx, std::uint32_t providerIndex,
                                                        const String* address) {
    const std::uint32_t result = CMenuSharedData_RequestOpenConnection(reinterpret_cast<MenuSharedData*>(self), edx, providerIndex, address);
    Shared(self).session[0] = 1;
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the shared data, its event, the connection shortcut
// list, the argument strings and a lobby group in the scene; the string
// members, GetServiceProvider, the CRunningSession constructors and
// destructor and CGroup::GetBlock54 run for real (ours) on the scene heap;
// every other callee a fake that records into the scene log (results from
// the run's Rng). PulseEvent and GetLastError go through patched import
// slots; PulseEvent fails in a quarter of the cases. The fake
// ThrowWin32Error records its arguments and the location's contents and
// throws (a real Win32::ThrowOutOfMemory) or returns. In a third of the
// cases the n-th fake call throws: the unwinding is compared through the
// destructor fakes and the heap. Masked: RequestOpenConnection's copied
// description bytes +0xd0..+0x11b (the original's frame leftovers, see the
// header). The CTCPConnectionShortcut fake records its by-value string
// without the allocator dword and frees it as the constructor does.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (ours)

constexpr std::size_t kThis = 0x100;        // the shared data (0x2dc bytes)
constexpr std::size_t kEvent = 0x400;       // its CEvent
constexpr std::size_t kShortcuts = 0x500;   // the shortcut list's block (4 elements)
constexpr std::size_t kListVtable = 0x3c0;  // the list's vtable (scene ThisVtable copy)
constexpr std::size_t kArgument1 = 0x600;   // address / game name (string)
constexpr std::size_t kArgument2 = 0x680;   // player name (string)
constexpr std::size_t kGroup = 0x900;       // the lobby game (CGroup, 0x11c bytes)
constexpr std::size_t kAddressText = 0xa40;  // GetAddressText's text

int g_fakeCalls = 0;
int g_throwAt = -1;

void Step() {
    if (g_fakeCalls++ == g_throwAt) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)("x", "y", 1);
    }
}

std::uint32_t N(std::uintptr_t v) { return scene::Norm(static_cast<std::uint32_t>(v)); }

std::uint32_t Contents(const String* s) {
    std::uint32_t hash = 0x811c9dc5u ^ s->len;
    if (s->ptr != nullptr) {
        for (std::uint32_t i = 0; i < s->len; ++i) {
            hash = (hash ^ static_cast<std::uint8_t>(s->ptr[i])) * 16777619u;
        }
    }
    return hash;
}

std::uint32_t __fastcall FakeLock(std::uintptr_t self, void*) {
    Step();
    scene::Log({static_cast<std::uint32_t>(kLock), N(self)});
    return scene::Current().rng.Next32();
}
std::uint32_t __fastcall FakeUnlock(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kUnlock), N(self)});
    return scene::Current().rng.Next32();
}
std::uint32_t __fastcall FakeIndexCheck(std::uintptr_t self, void*, std::uint32_t index) {
    Step();
    scene::Log({static_cast<std::uint32_t>(kIndexCheck), N(self), index});
    return scene::Current().rng.Below(4);
}
std::uint32_t __fastcall FakeResize(std::uintptr_t self, void*, std::uint32_t count) {
    Step();
    scene::Log({static_cast<std::uint32_t>(kShortcutResize), N(self), count});
    return scene::Current().rng.Chance(1, 2) ? 1u : 0u;
}
std::uint32_t __fastcall FakeTcpShortcut(std::uintptr_t self, void*, String name) {
    scene::Log({static_cast<std::uint32_t>(kTcpShortcutConstruct), N(self), N(Word(name.ptr)), name.len, name.res,
                Contents(&name)});
    msvc6::String_Tidy(&name, nullptr, 1);  // the constructor owns its by-value argument
    Step();
    std::memset(reinterpret_cast<void*>(self), 0x5c, kShortcutBytes);
    return static_cast<std::uint32_t>(self);
}
std::uint32_t __fastcall FakeShortcutAssign(std::uintptr_t self, void*, std::uint32_t from) {
    Step();
    scene::Log({static_cast<std::uint32_t>(kShortcutAssign), N(self), N(from)});
    return static_cast<std::uint32_t>(self);
}
std::uint32_t __fastcall FakeShortcutDestroy(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kShortcutDestroy), N(self)});
    return 0;
}
std::uint32_t __fastcall FakeGroupClear(std::uintptr_t self, void*) {
    Step();
    scene::Log({static_cast<std::uint32_t>(kGroupClear), N(self)});
    return scene::Current().rng.Next32();
}
std::uint32_t __fastcall FakeGroupAssign(std::uintptr_t self, void*, std::uint32_t from) {
    Step();
    scene::Log({static_cast<std::uint32_t>(kGroupAssign), N(self), N(from)});
    return static_cast<std::uint32_t>(self);
}
// GetAddressText(result): the text at kAddressText into a new string.
std::uint32_t __fastcall FakeAddressText(std::uintptr_t self, void*, std::uint32_t result) {
    Step();
    scene::Log({static_cast<std::uint32_t>(kGroupAddressText), N(self), N(result)});
    auto* const s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(result));
    s->allocator = 0;
    msvc6::String_Tidy(s, nullptr, 0);
    const auto* text = reinterpret_cast<const char*>(scene::ScenePtr(kAddressText));
    msvc6::String_AssignChars(s, nullptr, text, msvc6::detail::Length(text));
    return result;
}
std::uint32_t __fastcall FakeThrowWin32Error(const char* expression, const char* file, std::uint32_t line,
                                             std::uint32_t error, const String* location) {
    scene::Log({0x610de0u, N(Word(expression)), N(Word(file)), line, error, N(Word(location->ptr)), location->len,
                location->res, Contents(location)});
    if (scene::Current().rng.Chance(1, 2)) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)("x", "y", 2);
    }
    return 0;
}
int __stdcall FakePulseEvent(void* handle) {
    scene::Log({0x6550d4u, N(Addr(handle))});
    return scene::Current().rng.Chance(1, 4) ? 0 : 1;
}
std::uint32_t __stdcall FakeGetLastError() {
    scene::Log({0x6550e8u});
    return scene::Current().rng.Below(200);
}

// The patches of one comparison (restored by the destructors).
struct Fakes {
    test::ScopedJump lock{kLock, reinterpret_cast<const void*>(&FakeLock)};
    test::ScopedJump unlock{kUnlock, reinterpret_cast<const void*>(&FakeUnlock)};
    test::ScopedJump index{kIndexCheck, reinterpret_cast<const void*>(&FakeIndexCheck)};
    test::ScopedJump resize{kShortcutResize, reinterpret_cast<const void*>(&FakeResize)};
    test::ScopedJump tcp{kTcpShortcutConstruct, reinterpret_cast<const void*>(&FakeTcpShortcut)};
    test::ScopedJump assign{kShortcutAssign, reinterpret_cast<const void*>(&FakeShortcutAssign)};
    test::ScopedJump destroy{kShortcutDestroy, reinterpret_cast<const void*>(&FakeShortcutDestroy)};
    test::ScopedJump clear{kGroupClear, reinterpret_cast<const void*>(&FakeGroupClear)};
    test::ScopedJump groupAssign{kGroupAssign, reinterpret_cast<const void*>(&FakeGroupAssign)};
    test::ScopedJump address{kGroupAddressText, reinterpret_cast<const void*>(&FakeAddressText)};
    test::ScopedJump thrower{kThrowWin32Error, reinterpret_cast<const void*>(&FakeThrowWin32Error)};
    Fakes() {
        const auto pulse = static_cast<std::uint32_t>(Addr(reinterpret_cast<const void*>(&FakePulseEvent)));
        const auto lastError = static_cast<std::uint32_t>(Addr(reinterpret_cast<const void*>(&FakeGetLastError)));
        test::PatchBytes(g_importPulseEvent.address(), &pulse, 4);
        test::PatchBytes(g_importGetLastError.address(), &lastError, 4);
        scene::ThisSlot(4 * kVectorSlotGrow, 1);
    }
    ~Fakes() {
        test::UnpatchBytes(g_importGetLastError.address());
        test::UnpatchBytes(g_importPulseEvent.address());
    }
};

// A connection shortcut's service provider: TCP/IP or another GUID.
void PutProvider(test::Rng& rng, std::size_t shortcut) {
    if (rng.Chance(1, 2)) {
        std::memcpy(scene::ScenePtr(shortcut + 4), g_dpspGuidTcpip.get(), 16);
    } else if (rng.Chance(1, 2)) {  // differs in one byte
        std::memcpy(scene::ScenePtr(shortcut + 4), g_dpspGuidTcpip.get(), 16);
        scene::ScenePtr(shortcut + 4)[rng.Below(16)] ^= static_cast<std::uint8_t>(1 + rng.Below(255));
    }
}

void SetupScene(test::Rng& rng) {
    rng.Fill(scene::Current().scene, scene::kSceneBytes);
    auto& shared = *reinterpret_cast<MenuSharedData*>(scene::ScenePtr(kThis));
    shared.net_to_event = reinterpret_cast<framework::CEvent*>(static_cast<std::uintptr_t>(scene::SceneAt(kEvent)));
    shared.net_state = static_cast<std::int32_t>(rng.Chance(1, 4) ? rng.Below(7) : rng.Below(2));
    shared.shortcuts.vtable = scene::SceneAt(kListVtable);
    std::memcpy(scene::ScenePtr(kListVtable), scene::ThisVtable(), 8);
    shared.shortcuts.data = scene::SceneAt(kShortcuts);
    shared.shortcuts.capacity = rng.Chance(1, 3) ? 0 : rng.Below(5);
    shared.shortcuts.length = rng.Chance(1, 3) ? 0 : rng.Below(5);
    for (std::size_t k = 0; k < 4; ++k) {
        PutProvider(rng, kShortcuts + kShortcutBytes * k);
    }
    PutProvider(rng, kThis + offsetof(MenuSharedData, shortcut));
    scene::PutRandomString(rng, kArgument1, kArgument1 + 0x20);
    scene::PutRandomString(rng, kArgument2, kArgument2 + 0x20);
    scene::PutRandomString(rng, kThis + offsetof(MenuSharedData, text_bc), 0xb00);
    scene::PutRandomString(rng, kThis + offsetof(MenuSharedData, session_name), 0xb40);
    scene::PutRandomString(rng, kThis + offsetof(MenuSharedData, game_name), 0xb80);
    scene::PutRandomString(rng, kThis + offsetof(MenuSharedData, password), 0xbc0);
    scene::PutText(rng, kAddressText);
}

enum class Which { kOpen, kCreate, kJoin };

struct Functions {
    RequestOpenConnectionFn open = &CMenuSharedData_RequestOpenConnection;
    RequestCreateSessionFn create = &CMenuSharedData_RequestCreateSession;
    RequestJoinLobbyGameFn join = &CMenuSharedData_RequestJoinLobbyGame;
};

std::uint32_t Invoke(Which which, bool original, const Functions& f, std::uint32_t index) {
    const std::uintptr_t self = scene::SceneAt(kThis);
    const auto* a1 = reinterpret_cast<const String*>(scene::ScenePtr(kArgument1));
    const auto* a2 = reinterpret_cast<const String*>(scene::ScenePtr(kArgument2));
    switch (which) {
    case Which::kOpen:
        return (original ? Original_CMenuSharedData_RequestOpenConnection : f.open)(test::AnyPointer(self), nullptr, index, a1);
    case Which::kCreate:
        return (original ? Original_CMenuSharedData_RequestCreateSession : f.create)(test::AnyPointer(self), nullptr, a1, a2);
    default:
        return (original ? Original_CMenuSharedData_RequestJoinLobbyGame : f.join)(test::AnyPointer(self), nullptr,
                                                                                   scene::SceneAt(kGroup), a2);
    }
}

int Compare(test::Context& ctx, Which which, const Functions& f, int cases) {
    static const char* const kNames[] = {"RequestOpenConnection", "RequestCreateSession", "RequestJoinLobbyGame"};
    const int before = ctx.failures();
    Fakes fakes;
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        SetupScene(fill);
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        const auto index = static_cast<std::uint32_t>(fill.Range(-2, 5));
        const int throwAt = fill.Chance(1, 3) ? static_cast<int>(fill.Below(10)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](bool original) {
            scene::Result result = scene::Run(initial, options, [&] {
                g_fakeCalls = 0;
                g_throwAt = throwAt;
                return Invoke(which, original, f, index);
            });
            if (which == Which::kOpen) {  // the copied frame leftovers (see the header)
                std::memset(result.scene.data() + kThis + offsetof(MenuSharedData, session) + 4, 0,
                            kDescriptionBytes - 4);
            }
            return result;
        };
        const scene::Result a = run(true);
        const scene::Result b = run(false);
        if (!scene::Same(ctx, a, b, 0xffffffffu, kNames[static_cast<int>(which)], i)) {
            break;
        }
    }
    return ctx.failures() - before;
}

// Deliberately wrong versions.
std::uint32_t __fastcall WrongOpen(std::uintptr_t self, void* edx, std::uint32_t index, const String* address) {
    // "Session selected" requested instead of "connection open".
    const std::uint32_t result = CMenuSharedData_RequestOpenConnection(test::AnyPointer(self), edx, index, address);
    Shared(self).requested_state = static_cast<std::int32_t>(MenuNetState::kSessionSelected);
    return result;
}
std::uint32_t __fastcall WrongCreate(MenuSharedData* self, void* edx, const String* gameName,
                                     const String* password) {
    return CMenuSharedData_RequestCreateSession(self, edx, password, gameName);  // names swapped
}
std::uint32_t __fastcall WrongJoin(std::uintptr_t self, void* edx, std::uintptr_t game, const String* password) {
    Shared(self).net_state = static_cast<std::int32_t>(MenuNetState::kNone);  // the state check ignored
    return CMenuSharedData_RequestJoinLobbyGame(test::AnyPointer(self), edx, game, password);
}

}  // namespace

S3RE_TEST(MenuSharedRequests_MatchOriginal) {
    const Functions ours;
    for (const Which which : {Which::kOpen, Which::kCreate, Which::kJoin}) {
        S3RE_EXPECT_EQ(Compare(ctx, which, ours, 1500), 0);
    }
}

S3RE_TEST(MenuSharedRequests_ComparisonDetectsWrongImplementation) {
    Functions wrong;
    wrong.open = test::AnyFunction(&WrongOpen);
    wrong.create = &WrongCreate;
    wrong.join = test::AnyFunction(&WrongJoin);
    for (const Which which : {Which::kOpen, Which::kCreate, Which::kJoin}) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        S3RE_EXPECT(Compare(probe, which, wrong, 300) > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

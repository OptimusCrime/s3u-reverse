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
//   CRunningSession 0x5bb060 made from the game's GUID (CGroup::GetGuid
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

#include "game/framework/running_session.h"
#include "game/framework/netsession_layout.h"
#include "game/framework/thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "system/program.h"
#include "system/threads.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
namespace s3re::game {
void __fastcall DestroyStringMember50_45f060(s3re::game::framework::CRunningSession* self, void*);  // 0x45f060
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_IndexCheck(s3re::watcom::VectorBase* self, void*, std::int32_t index);  // 0x4684c0
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_resize(s3re::watcom::VectorBase* self, void*, std::uint32_t n);  // 0x4685b0
void __cdecl NoOp();  // 0x59f200
}  // namespace s3re::game
namespace s3re::game::framework {
struct CRunningSession;
}  // namespace s3re::game::framework
namespace s3re::watcom {
struct VectorBase;
}  // namespace s3re::watcom

namespace s3re::game {
s3re::game::framework::CConnectionShortcut* __fastcall DirectX_CTCPConnectionShortcut_Construct(
    s3re::game::framework::CConnectionShortcut* self, void*, msvc6::String host);  // game/framework/directx_netsession_game.cpp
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
constexpr std::uintptr_t kTcpShortcutConstruct = 0x005bacb0;  // CTCPConnectionShortcut(string)
S3RE_CODE_CONSTANT std::uintptr_t kShortcutAssign = S3RE_CODE(0x005ba9c0, DirectX_CConnectionShortcut_Assign);      // CConnectionShortcut::operator=
S3RE_CODE_CONSTANT std::uintptr_t kShortcutDestroy = S3RE_CODE(0x005ba7b0, DirectX_CConnectionShortcut_Destroy);     // ~CConnectionShortcut
S3RE_CODE_CONSTANT std::uintptr_t kSessionDestroy = S3RE_CODE(0x0045f060, DestroyStringMember50_45f060);      // ~CRunningSession (DestroyStringMember50_45f060)
S3RE_CODE_CONSTANT std::uintptr_t kGroupClear = S3RE_CODE(0x005dadf0, LobbyClient_CGroup_Clear);          // LobbyClient::CGroup::Clear
S3RE_CODE_CONSTANT std::uintptr_t kGroupAddressText = S3RE_CODE(0x005db390, LobbyClient_CGroup_GetAddressText);    // LobbyClient::CGroup::GetAddressText
S3RE_CODE_CONSTANT std::uintptr_t kGroupAssign = S3RE_CODE(0x005db590, LobbyClient_CGroup_Assign);         // LobbyClient::CGroup::operator=
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;     // Win32::ThrowWin32Error

constexpr std::uint32_t kLinePulseEvent = 289;   // Win32\synchronize.ipp, CEvent::Pulse
constexpr std::uint32_t kAllChars = 0xffffffffu;  // the literal -1 of the inlined string copies
constexpr std::uint32_t kShortcutBytes = 0x40;   // sizeof(CConnectionShortcut)
constexpr std::uint32_t kVectorSlotGrow = 1;     // the shortcut list's vtable slot called on an empty list

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);

MenuSharedData& Shared(MenuSharedData* self) { return *self; }

// An empty string as the inlined constructors leave it: the allocator byte
// (an uninitialized frame byte in the original, see the header), _Tidy(false).
void MakeEmpty(String* s) {
    s->allocator = 0;
    msvc6::String_Tidy(s, nullptr, 0);
}

bool IsTcpIp(framework::CConnectionShortcut* shortcut) {
    return std::memcmp(shortcut->GetServiceProvider(), g_dpspGuidTcpip.get(), sizeof(framework::Guid)) == 0;
}

// Room for the two records that use the same stack slot in turn: the TCP
// shortcut, later the session.
union LocalRecord {
    msvc6::ObjectBytes<framework::CConnectionShortcut> shortcut;
    framework::CRunningSession session;
};

// The inlined erase(0, npos) of the session's name (0x467524..0x46758e:
// _Split, memmove, _Grow, _Eos).
void EraseInline(String* name) {
    msvc6::detail::Erase(name, 0, msvc6::detail::Npos());
}

// The description of `session` (a CRunningSession) copied to the shared
// data, its name assigned.
void TakeSession(MenuSharedData& shared, const framework::CRunningSession& session) {
    shared.session.desc = session.desc;
    msvc6::String_AssignSubstr(&shared.session.name, nullptr, &session.name, 0, msvc6::detail::Npos());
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
    if (PulseSignal(shared.net_to_event->handle) == 0) {
        MakeEmpty(&f.location);
        state = locationState;
        BuildLocation(f, how, state, locationState + 1);
        f.flags = 1;
        state = thrownState;
        const std::uint32_t error = LastSystemError();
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
        s->TidyFree();
        break;
    case Undo::kDestroy:
        s->Destroy();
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
    LocalRecord local;  // the TCP shortcut, later the default session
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
    case kOpenName: return &f.local.session.name;
    case kOpenLocation: return &f.pulse.location;
    case kOpenText: return &f.pulse.text;
    default: return &f.pulse.copy;
    }
}

void UnwindOpen(OpenFrame& f, int state) {
    for (int s = state; s >= 0; s = kOpenUnwind[s].parent) {
        const UnwindEntry& e = kOpenUnwind[s];
        if (e.action == Undo::kShortcut) {
            f.local.shortcut->Destroy();
        } else if (e.action == Undo::kSession) {
            S3RE_CALL(kSessionDestroy, DestroyStringMember50_45f060)(&f.local.session, nullptr);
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
    if (list.length != 0) {
        const std::int32_t clamped = index < 0 ? 0 : lastIndex;
        watcom::ErrorHook(&list);
        return static_cast<std::uint32_t>(clamped);
    }
    watcom::ErrorHook(&list);
    watcom::ErrorHook(&list);
    if (list.capacity == 0 && S3RE_CALL(kShortcutResize, WCValOrderedVector_CConnectionShortcut_resize)(&list, nullptr, 1) == 0) {
        return 0;
    }
    list.LengthChanged();
    list.length = 1;
    return 0;
}

std::uint32_t RequestOpenConnection(MenuSharedData* self, std::uint32_t providerIndex, const String* address) {
    MenuSharedData& shared = *self;
    OpenFrame f;
    f.pulse.flags = 0;
    std::memset(&f.local, 0, sizeof(f.local));  // the original's frame leftovers (see the header)
    volatile int state = -1;
    S3RE_TRY {
        self->Lock();
        const std::uint32_t checked = S3RE_CALL(kIndexCheck, WCValOrderedVector_CConnectionShortcut_IndexCheck)(
            shared.shortcuts->Plain(), nullptr, static_cast<std::int32_t>(providerIndex));
        if (IsTcpIp(shared.shortcuts->Elements() + checked)) {
            String name;
            MakeEmpty(&name);
            msvc6::String_AssignSubstr(&name, nullptr, address, 0, kAllChars);
            const framework::CConnectionShortcut* const made = S3RE_CALL(kTcpShortcutConstruct, DirectX_CTCPConnectionShortcut_Construct)(f.local.shortcut.get(), nullptr, name);
            state = 0;
            shared.shortcut->Assign(made);
            state = -1;
            f.local.shortcut->Destroy();
            msvc6::String_AssignSubstr(&shared.text_bc, nullptr, address, 0, msvc6::detail::Npos());
        } else {
            const std::uint32_t index =
                ShortcutIndex(*shared.shortcuts->Plain(), static_cast<std::int32_t>(providerIndex));
            shared.shortcut->Assign(shared.shortcuts->Elements() + index);
        }
        shared.requested_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
        f.local.session.ConstructEmpty();
        state = 1;
        TakeSession(shared, f.local.session);
        state = 2;
        EraseInline(&f.local.session.name);
        state = -1;
        msvc6::String_Tidy(&f.local.session.name, nullptr, 1);
        PulseNetThread(shared, f.pulse, FirstCopy::kFromText, state, 3, 6, 7);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            UnwindOpen(f, state);
        }
    } S3RE_END;
    return self->Unlock();
}

// ---------------------------------------------------------------------------
// RequestCreateSession (0x467900)
// ---------------------------------------------------------------------------

struct CreateFrame {
    PulseFrame pulse;  // the pulse's text and copy also serve the empty name
    String* argument;  // the by-value argument being built
    msvc6::ObjectBytes<framework::CConnectionShortcut> local;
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
            f.local->Destroy();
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
    MenuSharedData& shared = *self;
    CreateFrame f;
    f.pulse.flags = 0;
    f.argument = nullptr;
    volatile int state = -1;
    S3RE_TRY {
        self->Lock();
        shared.requested_state = static_cast<std::int32_t>(MenuNetState::kCreate);
        if (IsTcpIp(shared.shortcut.get())) {
            String name;
            BuildEmptyArgument(f, &name, state);
            state = -1;
            const framework::CConnectionShortcut* const made = S3RE_CALL(kTcpShortcutConstruct, DirectX_CTCPConnectionShortcut_Construct)(f.local.get(), nullptr, name);
            state = 3;
            shared.shortcut->Assign(made);
            state = -1;
            f.local->Destroy();
        }
        msvc6::String_AssignSubstr(&shared.game_name, nullptr, gameName, 0, msvc6::detail::Npos());
        // 0x467a7e: the inlined operator= (assign(x, 0, npos)).
        msvc6::String_AssignSubstr(&shared.password, nullptr, password, 0, msvc6::detail::Npos());
        shared.lobby_group->Clear();
        PulseNetThread(shared, f.pulse, FirstCopy::kFromText, state, 4, 7, 8);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            UnwindCreate(f, state);
        }
    } S3RE_END;
    return self->Unlock();
}

// ---------------------------------------------------------------------------
// RequestJoinLobbyGame (0x467e00)
// ---------------------------------------------------------------------------

struct JoinFrame {
    PulseFrame pulse;
    union {
        String text;           // the host address, later the empty name
        framework::Guid guid;  // in between: the game's GUID
    };
    LocalRecord local;  // the TCP shortcut, then the session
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
            f.local.shortcut->Destroy();
            continue;
        }
        if (e.action == Undo::kSession) {
            S3RE_CALL(kSessionDestroy, DestroyStringMember50_45f060)(&f.local.session, nullptr);
            continue;
        }
        String* const s2 = e.local == kJoinText        ? &f.text
                           : e.local == kJoinName      ? &f.local.session.name
                           : e.local == kJoinLocation  ? &f.pulse.location
                           : e.local == kJoinPulseText ? &f.pulse.text
                                                       : &f.pulse.copy;
        UndoString(e.action, s2, f.pulse);
    }
}

std::uint32_t RequestJoinLobbyGame(MenuSharedData* self, lobby::Group* game, const String* password) {
    MenuSharedData& shared = *self;
    JoinFrame f;
    f.pulse.flags = 0;
    volatile int state = -1;
    S3RE_TRY {
        self->Lock();
        if (shared.net_state != static_cast<std::int32_t>(MenuNetState::kNone) &&
            shared.net_state != static_cast<std::int32_t>(MenuNetState::kIdle)) {
            S3RE_LEAVE;
        }
        shared.requested_state = static_cast<std::int32_t>(MenuNetState::kJoin);
        const auto* host =
            game->GetAddressText(&f.text);
        state = 0;
        String name;
        MakeEmpty(&name);
        msvc6::String_AssignSubstr(&name, nullptr, host, 0, kAllChars);
        const framework::CConnectionShortcut* const made = S3RE_CALL(kTcpShortcutConstruct, DirectX_CTCPConnectionShortcut_Construct)(f.local.shortcut.get(), nullptr, name);
        state = 1;
        shared.shortcut->Assign(made);
        state = 0;
        f.local.shortcut->Destroy();
        state = 2;
        msvc6::String_Erase(&f.text, nullptr, 0, msvc6::detail::Npos());
        state = -1;
        msvc6::String_Tidy(&f.text, nullptr, 1);
        // 0x467ee1: the session from the game's GUID (written over the text's slot).
        const framework::Guid* const guid = game->GetGuid(&f.guid);
        f.local.session.Construct(guid);
        String* const sessionName = &f.local.session.name;
        state = 3;
        TakeSession(shared, f.local.session);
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
        shared.lobby_group->Assign(game);
        PulseNetThread(shared, f.pulse, FirstCopy::kAssignChars, state, 6, 9, 10);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            UnwindJoin(f, state);
        }
    } S3RE_END;
    return self->Unlock();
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
void __fastcall CMenuSharedData_RequestCreateSession(MenuSharedData* self, void* edx, const String* gameName,
                                                              const String* password);
void __fastcall CMenuSharedData_RequestJoinLobbyGame(MenuSharedData* self, void* edx, lobby::Group* game,
                                                              const String* password);

S3RE_HOOK(0x00467390, CMenuSharedData_RequestOpenConnection, decltype(&CMenuSharedData_RequestOpenConnection),
          Original_CMenuSharedData_RequestOpenConnection, CMenuSharedData_RequestOpenConnection);
S3RE_HOOK(0x00467900, CMenuSharedData_RequestCreateSession,decltype(&CMenuSharedData_RequestCreateSession),
          Original_CMenuSharedData_RequestCreateSession, CMenuSharedData_RequestCreateSession);
S3RE_HOOK(0x00467e00, CMenuSharedData_RequestJoinLobbyGame,decltype(&CMenuSharedData_RequestJoinLobbyGame),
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
void __fastcall CMenuSharedData_RequestCreateSession(MenuSharedData* self, void*, const String* gameName,
                                                              const String* password) {
    RequestCreateSession(self, gameName, password);
}

// Purpose: Asks the menu net thread to join a game found in the online
// lobby: its host's address and session become the connection to open.
void __fastcall CMenuSharedData_RequestJoinLobbyGame(MenuSharedData* self, void*, lobby::Group* game,
                                                              const String* password) {
    RequestJoinLobbyGame(self, game, password);
}

// For the emulator's self-test (specs/self_test.py): RequestOpenConnection
// with the description's dwSize (+0xcc) left at 1, next to the bytes the
// spec ignores.
std::uint32_t __fastcall WrongRequestOpenConnectionSize(MenuSharedData* self, void* edx, std::uint32_t providerIndex,
                                                        const String* address) {
    const std::uint32_t result = CMenuSharedData_RequestOpenConnection(self, edx, providerIndex, address);
    Shared(self).session.desc.size = 1;
    return result;
}

}  // namespace s3re::game

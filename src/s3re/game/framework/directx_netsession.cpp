// The DirectPlay connection and session records of DirectX\netsession.cpp
// (session-r15; RTTI names, member names ours). Layouts in
// netsession_layout.h.
//
// DirectX::CConnectionShortcut (0x40 bytes, vtable 0x65ccb0: slot 0 the
// scalar deleting destructor): a connection (service provider) as
// IDirectPlay4::EnumConnections reports it.
//   CConnectionShortcut() 0x5ba300: the GUID from 0x65c0b8 (GUID_NULL), no
//     connection data, two empty strings whose allocator bytes are the high
//     byte of `this` (the byte of the pushed ECX the compiler reads), flags
//     0, the vtable. EAX = this.
//   scalar deleting destructor 0x5ba360 (flags) ret 4. EAX = this.
//   CConnectionShortcut(const GUID* provider, data, size, const DPNAME* name,
//     flags) 0x5ba380 ret 0x14: size; connection = 0; shortName (allocator
//     byte: the low byte of `name`) = name's short name when not null,
//     longName (allocator byte: the low byte of &longName) = the long name
//     when not null (both through two temporary strings, which leave the
//     same single buffer); flags; the vtable; the GUID; connection = new
//     (size) (null: ThrowOutOfMemory("lpConnection", netsession.cpp, 57)),
//     a copy of data. The frame destroys longName and shortName (0x401b60)
//     when the throw unwinds it. EAX = this.
//   CConnectionShortcut(const CConnectionShortcut&) 0x5ba5f0 ret 4: the
//     GUID, connection = 0, the size, the two strings (allocator bytes: the
//     low byte of the other's address) assigned from the other's (pos 0, n
//     0xFFFFFFFF), flags, vtable; when the other has connection data, a new
//     block of the size (ThrowOutOfMemory line 72) with a copy. Unwinding as
//     above. EAX = this.
//   ~CConnectionShortcut 0x5ba7b0: the vtable, operator delete of the
//     connection data (also when null), the long name, then the short name
//     destroyed (erase, then _Tidy(true), inlined). EAX = 0.
//   SameConnection 0x5ba970 (const CConnectionShortcut* other) ret 4: AL =
//     both have no connection data, or both have the same size and bytes.
//   operator= 0x5ba9c0 (other) ret 4: nothing for itself; otherwise the
//     connection data freed (connection = 0), the GUID, size, both strings
//     assigned (pos 0, npos), flags, and a new copy of the other's data
//     (ThrowOutOfMemory line 116). No exception frame. EAX = this.
//   GetShortName 0x5bac70: EAX = &shortName. GetServiceProvider 0x5bac80:
//     EAX = &serviceProvider.
// DirectX::CTCPConnectionShortcut (vtable 0x65ccb8):
//   scalar deleting destructor 0x5bac90 (flags) ret 4: ~CConnectionShortcut
//     through the thunk 0x460110, operator delete on bit 0. EAX = this.
//
// DirectX::CRunningSession (the SessionDesc of framework_layout.h: a
// DPSESSIONDESC2 and the session name):
//   CRunningSession(const GUID* instance) 0x5bb060 ret 4: the name empty
//     (allocator byte: the low byte of `instance`), the description zeroed,
//     dwSize = 0x50, guidInstance = *instance. EAX = this.
//   GetInstance 0x5bb200: EAX = &GUID_NULL (0x65c0b8) when dwSize is 0,
//     else &guidInstance.
//   GetName 0x5bb210 (std::string* out) ret 4: out constructed as a copy of
//     the name (allocator byte: the low byte of `out`). EAX = out.
//   operator== 0x5bb340 (other) ret 4: AL = both empty (dwSize 0), or both
//     not and the same guidApplication and guidInstance.
//   operator< 0x5bb3a0 (other) ret 4: AL = the name compares below the
//     other's (memcmp of the common length, then the shorter first). This
//     side's text pointer is read as it is (a null buffer with a length
//     would fault, in the original too); the other's null buffer reads as
//     the static empty string.
// DirectX::CGameNetSession:
//   IsLobbyConnected 0x5bb800: AL = the byte +0x4d (as stored).
//
// Callers of the bool members read AL only (asm_tools eax-use); ours
// return 0 / 1.

#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "game/call.h"
#include "game/fileformats/map_file_test_support.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __cdecl JmpThunk_460110();  // ../msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);                        // framework/win32_errors.cpp
std::uint32_t __fastcall DirectX_CConnectionShortcut_Destroy(s3re::game::framework::CConnectionShortcut* self, void*);  // framework/directx_netsession.cpp

namespace {

using framework::CConnectionShortcut;
using framework::Guid;
using framework::CRunningSession;
using msvc6::String;

// DirectPlay's DPNAME.
struct DirectPlayName {
    std::uint32_t size;      // +0x00
    std::uint32_t flags;     // +0x04
    const char* shortName;   // +0x08 lpszShortNameA
    const char* longName;    // +0x0c lpszLongNameA
};

constexpr std::uintptr_t kShortcutDestroyThunk = 0x00460110;  // jmp ~CConnectionShortcut
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;      // Win32::ThrowOutOfMemory (never returns)

constexpr std::uint32_t kLineConstructor = 57;
constexpr std::uint32_t kLineCopy = 72;
constexpr std::uint32_t kLineAssign = 116;
constexpr std::uint32_t kWholeString = 0xFFFFFFFFu;

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using ThrowOutOfMemoryFn = void(__fastcall*)(const char* name, const char* file, std::uint32_t line);

std::uint8_t LowByte(const void* p) {
    return static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(p));
}

CConnectionShortcut* AsShortcut(void* self) { return static_cast<CConnectionShortcut*>(self); }
CRunningSession* AsSession(void* self) { return static_cast<CRunningSession*>(self); }

// A string member as its constructor leaves it: the allocator byte, no
// buffer.
void InitString(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

void AssignText(String* s, const char* text) {
    msvc6::String_AssignChars(s, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
}

// The connection data: a new block of the shortcut's size with a copy of
// `data` (null from operator new: ThrowOutOfMemory, which never returns).
void CopyConnection(CConnectionShortcut* shortcut, const void* data, std::uint32_t line) {
    void* const block = msvc6::GameOperatorNew(shortcut->connectionSize);
    shortcut->connection = block;
    if (block == nullptr) {
        S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, ThrowOutOfMemoryFn)(
            texts::kLpConnection.c_str(), texts::kNetsessionFile.c_str(), line);
    }
    std::memcpy(shortcut->connection, data, shortcut->connectionSize);
}

// The constructors' exception frames: a throw after both strings exist
// destroys the long name, then the short name (0x401b60), while the
// exception unwinds (a __finally: after the inner frames, as the original's
// unwind actions).
int UnwindNames(CConnectionShortcut* shortcut) {
    shortcut->longName.Destroy();
    shortcut->shortName.Destroy();
    return EXCEPTION_CONTINUE_SEARCH;
}

void CopyConnectionUnwindingNames(CConnectionShortcut* shortcut, const void* data, std::uint32_t line) {
    __try {
        CopyConnection(shortcut, data, line);
    } __finally {
        if (AbnormalTermination()) {
            UnwindNames(shortcut);
        }
    }
}

void DeleteBlock(void* block) { msvc6::GameOperatorDelete(block); }

}  // namespace

// ---------------------------------------------------------------------------
// DirectX::CConnectionShortcut
// ---------------------------------------------------------------------------

// Purpose: an empty connection record (no service provider, no data).
void* __fastcall DirectX_CConnectionShortcut_ConstructEmpty(s3re::game::framework::CConnectionShortcut* self, void*) {
    CConnectionShortcut* const shortcut = self;
    // The allocator bytes: the compiler reads byte 3 of the pushed ECX.
    const auto allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(self) >> 24);
    std::memcpy(&shortcut->serviceProvider, &g_guidNull, sizeof(Guid));
    shortcut->connection = nullptr;
    shortcut->connectionSize = 0;
    InitString(&shortcut->shortName, allocator);
    InitString(&shortcut->longName, allocator);
    shortcut->flags = 0;
    shortcut->vtable = vtables::kCConnectionShortcut;
    return self;
}

// Purpose: destroys a connection record and frees it when asked.
void* __fastcall DirectX_CConnectionShortcut_ScalarDeletingDestructor(framework::CConnectionShortcut* self, void*, std::uint32_t flags) {
    self->Destroy();
    if ((flags & 1) != 0) {
        DeleteBlock(self);
    }
    return self;
}

// Purpose: the record of one DirectPlay connection as EnumConnections
// reports it (service provider, address data, names, flags).
void* __fastcall DirectX_CConnectionShortcut_Construct(s3re::game::framework::CConnectionShortcut* self, void*, const Guid* provider, const void* data,
                                                       std::uint32_t size, const DirectPlayName* name,
                                                       std::uint32_t flags) {
    CConnectionShortcut* const shortcut = self;
    shortcut->connectionSize = size;
    shortcut->connection = nullptr;
    InitString(&shortcut->shortName, LowByte(name));
    if (name->shortName != nullptr) {
        AssignText(&shortcut->shortName, name->shortName);
    }
    InitString(&shortcut->longName, LowByte(&shortcut->longName));
    if (name->longName != nullptr) {
        AssignText(&shortcut->longName, name->longName);
    }
    shortcut->flags = flags;
    shortcut->vtable = vtables::kCConnectionShortcut;
    shortcut->serviceProvider = *provider;
    CopyConnectionUnwindingNames(shortcut, data, kLineConstructor);
    return self;
}

// Purpose: copy constructor of a connection record (with its own copy of
// the address data).
void* __fastcall DirectX_CConnectionShortcut_CopyConstruct(s3re::game::framework::CConnectionShortcut* self, void*, const CConnectionShortcut* other) {
    CConnectionShortcut* const shortcut = self;
    shortcut->serviceProvider = other->serviceProvider;
    shortcut->connection = nullptr;
    shortcut->connectionSize = other->connectionSize;
    InitString(&shortcut->shortName, LowByte(other));
    msvc6::String_AssignSubstr(&shortcut->shortName, nullptr, &other->shortName, 0, kWholeString);
    InitString(&shortcut->longName, LowByte(other));
    msvc6::String_AssignSubstr(&shortcut->longName, nullptr, &other->longName, 0, kWholeString);
    shortcut->vtable = vtables::kCConnectionShortcut;
    shortcut->flags = other->flags;
    if (other->connection != nullptr) {
        CopyConnectionUnwindingNames(shortcut, other->connection, kLineCopy);
    }
    return self;
}

// Purpose: destructor of a connection record (frees the address data and
// the names).
std::uint32_t __fastcall DirectX_CConnectionShortcut_Destroy(s3re::game::framework::CConnectionShortcut* self, void*) {
    CConnectionShortcut* const shortcut = self;
    shortcut->vtable = vtables::kCConnectionShortcut;
    DeleteBlock(shortcut->connection);
    msvc6::String_Destroy(&shortcut->longName, nullptr);
    msvc6::String_Destroy(&shortcut->shortName, nullptr);
    return 0;
}

// Purpose: whether two connection records hold the same address data.
bool __fastcall DirectX_CConnectionShortcut_SameConnection(framework::CConnectionShortcut* self, void*, const CConnectionShortcut* other) {
    const CConnectionShortcut* const shortcut = self;
    if (shortcut->connection == nullptr) {
        return other->connection == nullptr;
    }
    if (other->connection == nullptr || shortcut->connectionSize != other->connectionSize) {
        return false;
    }
    return std::memcmp(shortcut->connection, other->connection, shortcut->connectionSize) == 0;
}

// Purpose: assignment of a connection record (with its own copy of the
// address data).
s3re::game::framework::CConnectionShortcut* __fastcall DirectX_CConnectionShortcut_Assign(framework::CConnectionShortcut* self, void*, const CConnectionShortcut* other) {
    CConnectionShortcut* const shortcut = self;
    if (shortcut == other) {
        return self;
    }
    DeleteBlock(shortcut->connection);
    shortcut->connection = nullptr;
    shortcut->serviceProvider = other->serviceProvider;
    shortcut->connectionSize = other->connectionSize;
    const std::uint32_t npos = msvc6::detail::Npos();
    msvc6::String_AssignSubstr(&shortcut->shortName, nullptr, &other->shortName, 0, npos);
    msvc6::String_AssignSubstr(&shortcut->longName, nullptr, &other->longName, 0, msvc6::detail::Npos());
    shortcut->flags = other->flags;
    if (other->connection != nullptr) {
        CopyConnection(shortcut, other->connection, kLineAssign);
    }
    return self;
}

// Purpose: the connection's short name (as shown in the connection list,
// probably).
String* __fastcall DirectX_CConnectionShortcut_GetShortName(framework::CConnectionShortcut* self, void*) {
    return &self->shortName;
}

// Purpose: the connection's service provider GUID.
Guid* __fastcall DirectX_CConnectionShortcut_GetServiceProvider(framework::CConnectionShortcut* self, void*) {
    return &self->serviceProvider;
}

// Purpose: destroys a TCP/IP connection record and frees it when asked.
void* __fastcall DirectX_CTCPConnectionShortcut_ScalarDeletingDestructor(void* self, void*, std::uint32_t flags) {
    S3RE_CALL_AS(kShortcutDestroyThunk, msvc6::JmpThunk_460110, ThisFn)(self, nullptr);
    if ((flags & 1) != 0) {
        DeleteBlock(self);
    }
    return self;
}

using CtorFn = void*(__fastcall*)(s3re::game::framework::CConnectionShortcut* self, void* edx);
using ScalarDtorFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t flags);
using ShortcutCtorFn = void*(__fastcall*)(s3re::game::framework::CConnectionShortcut* self, void* edx, const Guid* provider, const void* data,
                                          std::uint32_t size, const DirectPlayName* name, std::uint32_t flags);
using ShortcutCopyFn = void*(__fastcall*)(s3re::game::framework::CConnectionShortcut* self, void* edx, const CConnectionShortcut* other);
using ShortcutDtorFn = std::uint32_t(__fastcall*)(s3re::game::framework::CConnectionShortcut* self, void* edx);

S3RE_HOOK(0x005ba300, DirectX_CConnectionShortcut_ConstructEmpty, decltype(&DirectX_CConnectionShortcut_ConstructEmpty),
          Original_DirectX_CConnectionShortcut_ConstructEmpty, DirectX_CConnectionShortcut_ConstructEmpty);
S3RE_HOOK(0x005ba360, DirectX_CConnectionShortcut_ScalarDeletingDestructor, decltype(&DirectX_CConnectionShortcut_ScalarDeletingDestructor),
          Original_DirectX_CConnectionShortcut_ScalarDeletingDestructor,
          DirectX_CConnectionShortcut_ScalarDeletingDestructor);
S3RE_HOOK(0x005ba380, DirectX_CConnectionShortcut_Construct, decltype(&DirectX_CConnectionShortcut_Construct),
          Original_DirectX_CConnectionShortcut_Construct, DirectX_CConnectionShortcut_Construct);
S3RE_HOOK(0x005ba5f0, DirectX_CConnectionShortcut_CopyConstruct, decltype(&DirectX_CConnectionShortcut_CopyConstruct),
          Original_DirectX_CConnectionShortcut_CopyConstruct, DirectX_CConnectionShortcut_CopyConstruct);
S3RE_HOOK(0x005ba7b0, DirectX_CConnectionShortcut_Destroy, decltype(&DirectX_CConnectionShortcut_Destroy), Original_DirectX_CConnectionShortcut_Destroy,
          DirectX_CConnectionShortcut_Destroy);
S3RE_HOOK(0x005ba970, DirectX_CConnectionShortcut_SameConnection, decltype(&DirectX_CConnectionShortcut_SameConnection),
          Original_DirectX_CConnectionShortcut_SameConnection, DirectX_CConnectionShortcut_SameConnection);
S3RE_HOOK(0x005ba9c0, DirectX_CConnectionShortcut_Assign, decltype(&DirectX_CConnectionShortcut_Assign), Original_DirectX_CConnectionShortcut_Assign,
          DirectX_CConnectionShortcut_Assign);
S3RE_HOOK(0x005bac70, DirectX_CConnectionShortcut_GetShortName, decltype(&DirectX_CConnectionShortcut_GetShortName),
          Original_DirectX_CConnectionShortcut_GetShortName, DirectX_CConnectionShortcut_GetShortName);
S3RE_HOOK(0x005bac80, DirectX_CConnectionShortcut_GetServiceProvider, decltype(&DirectX_CConnectionShortcut_GetServiceProvider),
          Original_DirectX_CConnectionShortcut_GetServiceProvider, DirectX_CConnectionShortcut_GetServiceProvider);
S3RE_HOOK(0x005bac90, DirectX_CTCPConnectionShortcut_ScalarDeletingDestructor, ScalarDtorFn,
          Original_DirectX_CTCPConnectionShortcut_ScalarDeletingDestructor,
          DirectX_CTCPConnectionShortcut_ScalarDeletingDestructor);

// ---------------------------------------------------------------------------
// DirectX::CRunningSession
// ---------------------------------------------------------------------------

// Purpose: an empty session record for a session instance GUID.
void* __fastcall DirectX_CRunningSession_Construct(s3re::game::framework::CRunningSession* self, void*, const Guid* instance) {
    CRunningSession* const session = self;
    InitString(&session->name, LowByte(instance));
    session->desc = {};
    session->desc.size = sizeof(session->desc);
    session->desc.instance = *instance;
    return self;
}

// Purpose: the session's instance GUID (GUID_NULL for an empty record).
const void* __fastcall DirectX_CRunningSession_GetInstance(s3re::game::framework::CRunningSession* self, void*) {
    CRunningSession* const session = self;
    if (session->desc.size == 0) {
        return &g_guidNull;
    }
    return &session->desc.instance;
}

// Purpose: a copy of the session's name.
String* __fastcall DirectX_CRunningSession_GetName(s3re::game::framework::CRunningSession* self, void*, String* out) {
    InitString(out, LowByte(out));
    msvc6::String_AssignSubstr(out, nullptr, &self->name, 0, kWholeString);
    return out;
}

// Purpose: whether two session records describe the same session (same
// application and instance GUIDs; two empty records are equal).
bool __fastcall DirectX_CRunningSession_Equals(s3re::game::framework::CRunningSession* self, void*, const CRunningSession* other) {
    const CRunningSession* const session = self;
    if (session->desc.size == 0) {
        return other->desc.size == 0;
    }
    if (other->desc.size == 0) {
        return false;
    }
    return std::memcmp(&session->desc.application, &other->desc.application, sizeof(Guid)) == 0 &&
           std::memcmp(&session->desc.instance, &other->desc.instance, sizeof(Guid)) == 0;
}

// Purpose: the order of the session list: by name.
bool __fastcall DirectX_CRunningSession_Less(s3re::game::framework::CRunningSession* self, void*, const CRunningSession* other) {
    const CRunningSession* const session = self;
    const char* const otherText = msvc6::detail::CStr(&other->name);
    const std::uint32_t common = session->name.len < other->name.len ? session->name.len : other->name.len;
    // This side's pointer as it is (see the file comment).
    const int compared = std::memcmp(session->name.ptr, otherText, common);
    if (compared != 0) {
        return compared < 0;
    }
    return session->name.len < other->name.len;
}

// Purpose: whether the session's connection came from the DirectPlay lobby
// (probably; set by 0x5bb630).
std::uint8_t __fastcall DirectX_CGameNetSession_IsLobbyConnected(framework::CGameNetSession* self, void*) {
    return reinterpret_cast<const framework::CGameNetSession*>(self)->lobbyConnected;  // the byte as stored
}

using SessionCtorFn = void*(__fastcall*)(s3re::game::framework::CRunningSession* self, void* edx, const Guid* instance);
using SessionInstanceFn = const void*(__fastcall*)(s3re::game::framework::CRunningSession* self, void* edx);
using SessionNameFn = String*(__fastcall*)(s3re::game::framework::CRunningSession* self, void* edx, String* out);
using SessionCompareFn = bool(__fastcall*)(void* self, void* edx, const CRunningSession* other);

S3RE_HOOK(0x005bb060, DirectX_CRunningSession_Construct, decltype(&DirectX_CRunningSession_Construct), Original_DirectX_CRunningSession_Construct,
          DirectX_CRunningSession_Construct);
S3RE_HOOK(0x005bb200, DirectX_CRunningSession_GetInstance, decltype(&DirectX_CRunningSession_GetInstance),
          Original_DirectX_CRunningSession_GetInstance, DirectX_CRunningSession_GetInstance);
S3RE_HOOK(0x005bb210, DirectX_CRunningSession_GetName, decltype(&DirectX_CRunningSession_GetName), Original_DirectX_CRunningSession_GetName,
          DirectX_CRunningSession_GetName);
S3RE_HOOK(0x005bb340, DirectX_CRunningSession_Equals, decltype(&DirectX_CRunningSession_Equals), Original_DirectX_CRunningSession_Equals,
          DirectX_CRunningSession_Equals);
S3RE_HOOK(0x005bb3a0, DirectX_CRunningSession_Less, decltype(&DirectX_CRunningSession_Less), Original_DirectX_CRunningSession_Less,
          DirectX_CRunningSession_Less);
S3RE_HOOK(0x005bb800, DirectX_CGameNetSession_IsLobbyConnected, decltype(&DirectX_CGameNetSession_IsLobbyConnected),
          Original_DirectX_CGameNetSession_IsLobbyConnected, DirectX_CGameNetSession_IsLobbyConnected);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: each case runs one member through the original and ours on the
// same scene (test/scene.h: a deterministic fake heap; strings and data in
// the scene). Compared: EAX (AL for the bool members; addresses relative),
// the throw, the heap calls, the scene and the heap blocks.
// ---------------------------------------------------------------------------

namespace {

using test::scene::Put32;
using test::scene::SceneAt;
using test::scene::ScenePtr;

constexpr std::size_t kSelf = 0x100;       // a CConnectionShortcut / CRunningSession
constexpr std::size_t kOther = 0x200;      // the other one
constexpr std::size_t kName = 0x300;       // DPNAME
constexpr std::size_t kTexts = 0x340;      // two texts of 0x40 bytes
constexpr std::size_t kGuid = 0x3d0;       // a GUID
constexpr std::size_t kData = 0x400;       // connection data (below 0x100 bytes)
constexpr std::size_t kOtherData = 0x500;  // the other's connection data
constexpr std::size_t kBuffers = 0x800;    // string buffers, 0x80 each
constexpr std::size_t kOut = 0xc00;        // an out string

struct Op {
    const char* name;
    std::uintptr_t original;
    std::uintptr_t ours;
    std::uint32_t eaxMask;
    void (*setup)(test::Rng& rng);
    std::uint32_t (*call)(std::uintptr_t fn, test::Rng& rng);
};

template <typename Fn>
std::uintptr_t Addr(Fn fn) {
    return reinterpret_cast<std::uintptr_t>(fn);
}

using Fn0 = std::uint32_t(__fastcall*)(std::uint32_t self, std::uint32_t edx);
using Fn1 = std::uint32_t(__fastcall*)(std::uint32_t self, std::uint32_t edx, std::uint32_t a);
using Fn5 = std::uint32_t(__fastcall*)(std::uint32_t self, std::uint32_t edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c, std::uint32_t d, std::uint32_t e);

std::uint32_t g_args[5];
std::uint32_t g_connectionSize = 0;

// A connection size that no string buffer has (the fake heap fails it).
std::uint32_t ConnectionSize(test::Rng& rng) {
    std::uint32_t size = rng.Below(0xf0);
    while ((size & 31) == 1) {  // string buffers are (n | 31) + 2 bytes
        ++size;
    }
    return size;
}

void RandomShortcut(test::Rng& rng, std::size_t at, std::size_t data, std::size_t buffers) {
    rng.Fill(ScenePtr(at), 0x40);
    test::scene::PutRandomString(rng, at + 0x1c, buffers);
    test::scene::PutRandomString(rng, at + 0x2c, buffers + 0x80);
    const std::uint32_t size = rng.Chance(1, 5) ? rng.Below(4) : ConnectionSize(rng);
    rng.Fill(ScenePtr(data), size);
    Put32(at + 0x14, rng.Chance(1, 4) ? 0 : SceneAt(data));
    Put32(at + 0x18, size);
}

void SetupShortcuts(test::Rng& rng) {
    RandomShortcut(rng, kSelf, kData, kBuffers);
    RandomShortcut(rng, kOther, kOtherData, kBuffers + 0x100);
    if (rng.Chance(1, 3)) {  // the same data
        std::memcpy(ScenePtr(kOtherData), ScenePtr(kData), 0x100);
        std::memcpy(ScenePtr(kOther + 0x18), ScenePtr(kSelf + 0x18), 4);
    }
    // DPNAME with two texts or nulls.
    test::scene::PutText(rng, kTexts);
    test::scene::PutText(rng, kTexts + 0x40);
    Put32(kName + 8, rng.Chance(1, 4) ? 0 : SceneAt(kTexts));
    Put32(kName + 12, rng.Chance(1, 4) ? 0 : SceneAt(kTexts + 0x40));
    rng.Fill(ScenePtr(kGuid), 16);
    g_connectionSize = ConnectionSize(rng);
}

void RandomSession(test::Rng& rng, std::size_t at, std::size_t buffer) {
    rng.Fill(ScenePtr(at), 0x60);
    if (rng.Chance(1, 4)) {
        Put32(at, 0);
    }
    test::scene::PutRandomString(rng, at + 0x50, buffer);
}

void SetupSessions(test::Rng& rng) {
    RandomSession(rng, kSelf, kBuffers);
    RandomSession(rng, kOther, kBuffers + 0x80);
    if (rng.Chance(1, 2)) {  // same GUIDs
        std::memcpy(ScenePtr(kOther + 8), ScenePtr(kSelf + 8), 0x20);
        if (rng.Chance(1, 2)) {
            ScenePtr(kOther + 8)[rng.Below(0x20)] ^= 1;
        }
    }
    if (rng.Chance(1, 2)) {  // names with a common prefix
        const std::uint32_t self = test::scene::Get32(kSelf + 0x54);
        const std::uint32_t other = test::scene::Get32(kOther + 0x54);
        if (self != 0 && other != 0) {
            const std::uint32_t n = test::scene::Get32(kSelf + 0x58) < test::scene::Get32(kOther + 0x58)
                                        ? test::scene::Get32(kSelf + 0x58)
                                        : test::scene::Get32(kOther + 0x58);
            std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(other)),
                        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), n);
        }
    }
    // This side's null buffer must not have a length (the original reads it).
    if (test::scene::Get32(kSelf + 0x54) == 0) {
        Put32(kSelf + 0x58, 0);
    }
    rng.Fill(ScenePtr(kGuid), 16);
    rng.Fill(ScenePtr(kOut), 16);
}

std::uint32_t Call0(std::uintptr_t fn, test::Rng&) { return reinterpret_cast<Fn0>(fn)(SceneAt(kSelf), 0); }
std::uint32_t CallOther(std::uintptr_t fn, test::Rng&) {
    return reinterpret_cast<Fn1>(fn)(SceneAt(kSelf), 0, SceneAt(kOther));
}
std::uint32_t CallSelfAssign(std::uintptr_t fn, test::Rng&) {
    return reinterpret_cast<Fn1>(fn)(SceneAt(kSelf), 0, SceneAt(kSelf));
}
std::uint32_t CallFlags(std::uintptr_t fn, test::Rng&) {
    return reinterpret_cast<Fn1>(fn)(SceneAt(kSelf), 0, g_args[0]);
}
std::uint32_t CallConstruct(std::uintptr_t fn, test::Rng&) {
    return reinterpret_cast<Fn5>(fn)(SceneAt(kSelf), 0, SceneAt(kGuid), SceneAt(kData), g_connectionSize,
                                     SceneAt(kName), g_args[0]);
}
std::uint32_t CallGuid(std::uintptr_t fn, test::Rng&) {
    return reinterpret_cast<Fn1>(fn)(SceneAt(kSelf), 0, SceneAt(kGuid));
}
std::uint32_t CallOut(std::uintptr_t fn, test::Rng&) {
    return reinterpret_cast<Fn1>(fn)(SceneAt(kSelf), 0, SceneAt(kOut));
}

const Op* Ops(std::size_t* count, bool wrong);

int Compare(test::Context& ctx, bool wrong, int cases) {
    std::size_t count = 0;
    const Op* ops = Ops(&count, wrong);
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        const Op& op = ops[rng.Below(static_cast<std::uint32_t>(count))];
        rng.Fill(test::scene::Current().scene, test::scene::kSceneBytes);
        for (std::uint32_t& arg : g_args) {
            arg = rng.Next32();
        }
        op.setup(rng);
        std::memcpy(initial.data(), test::scene::Current().scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        if (rng.Chance(1, 4)) {
            options.failSize = g_connectionSize;
        }
        if (rng.Chance(1, 8)) {
            options.failSize = test::scene::Get32(kOther + 0x18);
        }
        const auto run = [&](std::uintptr_t fn) {
            return test::scene::Run(initial.data(), options, [&] { return op.call(fn, rng); });
        };
        const test::scene::Result a = run(op.original);
        const test::scene::Result b = run(op.ours);
        if (!test::scene::Same(ctx, a, b, op.eaxMask, op.name, i)) {
            ++failures;
        }
    }
    return failures;
}

// Wrong versions: the assignment forgets the flags; operator< compares the
// lengths first.
void* __fastcall WrongAssign(framework::CConnectionShortcut* self, void* edx, const CConnectionShortcut* other) {
    const std::uint32_t flags = AsShortcut(self)->flags;
    DirectX_CConnectionShortcut_Assign(self, edx, other);
    if (self != other) {
        AsShortcut(self)->flags = flags;
    }
    return self;
}

bool __fastcall WrongLess(framework::CGameNetSession* self, void* edx, const CRunningSession* other) {
    if (AsSession(self)->name.len != other->name.len) {
        return AsSession(self)->name.len < other->name.len;
    }
    return DirectX_CRunningSession_Less(reinterpret_cast<s3re::game::framework::CRunningSession*>(self), edx, other);
}

const Op* Ops(std::size_t* count, bool wrong) {
    static Op ops[] = {
        {"ConstructEmpty", 0, Addr(&DirectX_CConnectionShortcut_ConstructEmpty), ~0u, SetupShortcuts, Call0},
        {"ShortcutScalarDtor", 0, Addr(&DirectX_CConnectionShortcut_ScalarDeletingDestructor), ~0u, SetupShortcuts,
         CallFlags},
        {"ShortcutConstruct", 0, Addr(&DirectX_CConnectionShortcut_Construct), ~0u, SetupShortcuts, CallConstruct},
        {"ShortcutCopy", 0, Addr(&DirectX_CConnectionShortcut_CopyConstruct), ~0u, SetupShortcuts, CallOther},
        {"ShortcutDestroy", 0, Addr(&DirectX_CConnectionShortcut_Destroy), ~0u, SetupShortcuts, Call0},
        {"SameConnection", 0, Addr(&DirectX_CConnectionShortcut_SameConnection), 0xFF, SetupShortcuts, CallOther},
        {"ShortcutAssign", 0, Addr(&DirectX_CConnectionShortcut_Assign), ~0u, SetupShortcuts, CallOther},
        {"ShortcutSelfAssign", 0, Addr(&DirectX_CConnectionShortcut_Assign), ~0u, SetupShortcuts, CallSelfAssign},
        {"GetShortName", 0, Addr(&DirectX_CConnectionShortcut_GetShortName), ~0u, SetupShortcuts, Call0},
        {"GetServiceProvider", 0, Addr(&DirectX_CConnectionShortcut_GetServiceProvider), ~0u, SetupShortcuts, Call0},
        {"TcpScalarDtor", 0, Addr(&DirectX_CTCPConnectionShortcut_ScalarDeletingDestructor), ~0u, SetupShortcuts,
         CallFlags},
        {"SessionConstruct", 0, Addr(&DirectX_CRunningSession_Construct), ~0u, SetupSessions, CallGuid},
        {"SessionGetInstance", 0, Addr(&DirectX_CRunningSession_GetInstance), ~0u, SetupSessions, Call0},
        {"SessionGetName", 0, Addr(&DirectX_CRunningSession_GetName), ~0u, SetupSessions, CallOut},
        {"SessionEquals", 0, Addr(&DirectX_CRunningSession_Equals), 0xFF, SetupSessions, CallOther},
        {"SessionLess", 0, Addr(&DirectX_CRunningSession_Less), 0xFF, SetupSessions, CallOther},
        {"IsLobbyConnected", 0, Addr(&DirectX_CGameNetSession_IsLobbyConnected), 0xFF, SetupSessions, Call0},
    };
    // The originals (trampolines are set after the static initializers ran).
    const std::uintptr_t originals[] = {
        Addr(Original_DirectX_CConnectionShortcut_ConstructEmpty),
        Addr(Original_DirectX_CConnectionShortcut_ScalarDeletingDestructor),
        Addr(Original_DirectX_CConnectionShortcut_Construct),
        Addr(Original_DirectX_CConnectionShortcut_CopyConstruct),
        Addr(Original_DirectX_CConnectionShortcut_Destroy),
        Addr(Original_DirectX_CConnectionShortcut_SameConnection),
        Addr(Original_DirectX_CConnectionShortcut_Assign),
        Addr(Original_DirectX_CConnectionShortcut_Assign),
        Addr(Original_DirectX_CConnectionShortcut_GetShortName),
        Addr(Original_DirectX_CConnectionShortcut_GetServiceProvider),
        Addr(Original_DirectX_CTCPConnectionShortcut_ScalarDeletingDestructor),
        Addr(Original_DirectX_CRunningSession_Construct),
        Addr(Original_DirectX_CRunningSession_GetInstance),
        Addr(Original_DirectX_CRunningSession_GetName),
        Addr(Original_DirectX_CRunningSession_Equals),
        Addr(Original_DirectX_CRunningSession_Less),
        Addr(Original_DirectX_CGameNetSession_IsLobbyConnected),
    };
    static_assert(sizeof(ops) / sizeof(ops[0]) == sizeof(originals) / sizeof(originals[0]));
    static Op wrongOps[2];
    for (std::size_t i = 0; i < sizeof(ops) / sizeof(ops[0]); ++i) {
        ops[i].original = originals[i];
    }
    if (wrong) {
        wrongOps[0] = ops[6];
        wrongOps[0].ours = Addr(&WrongAssign);
        wrongOps[1] = ops[15];
        wrongOps[1].ours = Addr(&WrongLess);
        *count = 2;
        return wrongOps;
    }
    *count = sizeof(ops) / sizeof(ops[0]);
    return ops;
}

}  // namespace

S3RE_TEST(DirectXConnectionShortcut_MatchOriginal) {
    Compare(ctx, false, 8000);
}

S3RE_TEST(DirectXConnectionShortcut_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, true, 400) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

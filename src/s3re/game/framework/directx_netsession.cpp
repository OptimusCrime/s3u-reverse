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
//     flags) 0x5ba380 ret 0x14: size; connection = 0; shortName = name's short name when not null,
//     longName = the long name
//     when not null (both through two temporary strings, which leave the
//     same single buffer); flags; the vtable; the GUID; connection = new
//     (size) (null: ThrowOutOfMemory("lpConnection", netsession.cpp, 57)),
//     a copy of data. The frame destroys longName and shortName (0x401b60)
//     when the throw unwinds it. EAX = this.
//   CConnectionShortcut(const CConnectionShortcut&) 0x5ba5f0 ret 4: the
//     GUID, connection = 0, the size, the two strings assigned from the other's (pos 0, n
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
//    , the description zeroed,
//     dwSize = 0x50, guidInstance = *instance. EAX = this.
//   GetInstance 0x5bb200: EAX = &GUID_NULL (0x65c0b8) when dwSize is 0,
//     else &guidInstance.
//   GetName 0x5bb210 (std::string* out) ret 4: out constructed as a copy of
//     the name. EAX = out.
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

#include "game/framework/running_session.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "game/call.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <new>

// Our replacements called here.
namespace s3re::msvc6 {
void JmpThunk_460110();  // ../msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using framework::CConnectionShortcut;
using framework::Guid;
using framework::CRunningSession;
using msvc6::String;

// A connection's own copy of its address data (null: none).
void* CopyOfBytes(const void* data, std::uint32_t size) {
    if (data == nullptr) {
        return nullptr;
    }
    void* const copy = msvc6::GameOperatorNew(size);
    std::memcpy(copy, data, size);
    return copy;
}

}  // namespace

// ---------------------------------------------------------------------------
// DirectX::CConnectionShortcut
// ---------------------------------------------------------------------------

// Purpose: the record of one DirectPlay connection as EnumConnections
// reports it (service provider, address data, names, flags).
framework::CConnectionShortcut::CConnectionShortcut() = default;

framework::CConnectionShortcut::CConnectionShortcut(const Guid* provider, const void* data, std::uint32_t size,
                                                    const DirectPlayName* name, std::uint32_t connectionFlags)
    : serviceProvider(*provider), connection(CopyOfBytes(data, size)), connectionSize(size), flags(connectionFlags) {
    if (name->shortName != nullptr) {
        shortName = name->shortName;
    }
    if (name->longName != nullptr) {
        longName = name->longName;
    }
}

framework::CConnectionShortcut::CConnectionShortcut(const CConnectionShortcut& other)
    : serviceProvider(other.serviceProvider), connection(CopyOfBytes(other.connection, other.connectionSize)),
      connectionSize(other.connectionSize), shortName(other.shortName), longName(other.longName), flags(other.flags) {
}

framework::CConnectionShortcut::~CConnectionShortcut() noexcept(false) {
    msvc6::GameOperatorDelete(connection);
}

// Purpose: whether two connection records hold the same address data.
bool framework::CConnectionShortcut::SameConnection(const CConnectionShortcut& other) const {
    if (connection == nullptr) {
        return other.connection == nullptr;
    }
    if (other.connection == nullptr || connectionSize != other.connectionSize) {
        return false;
    }
    return std::memcmp(connection, other.connection, connectionSize) == 0;
}

// Purpose: assignment of a connection record (with its own copy of the
// address data).
framework::CConnectionShortcut& framework::CConnectionShortcut::operator=(const CConnectionShortcut& other) {
    if (this != &other) {
        void* const copy = CopyOfBytes(other.connection, other.connectionSize);
        msvc6::GameOperatorDelete(connection);
        connection = copy;
        connectionSize = other.connectionSize;
        serviceProvider = other.serviceProvider;
        shortName = other.shortName;
        longName = other.longName;
        flags = other.flags;
    }
    return *this;
}

// Purpose: the connection's short name (as shown in the connection list,
// probably).
String* framework::CConnectionShortcut::GetShortName() {
    return &shortName;
}

// Purpose: the connection's service provider GUID.
Guid* framework::CConnectionShortcut::GetServiceProvider() {
    return &serviceProvider;
}

S3RE_METHOD(0x005ba300, framework::CConnectionShortcut::CConnectionShortcut);
S3RE_METHOD(0x005ba380, framework::CConnectionShortcut::CConnectionShortcut);
S3RE_METHOD(0x005ba5f0, framework::CConnectionShortcut::CConnectionShortcut);
S3RE_METHOD(0x005ba7b0, framework::CConnectionShortcut::~CConnectionShortcut);
S3RE_METHOD(0x005ba970, framework::CConnectionShortcut::SameConnection);
S3RE_METHOD(0x005ba9c0, framework::CConnectionShortcut::operator=);
S3RE_METHOD(0x005bac70, framework::CConnectionShortcut::GetShortName);
S3RE_METHOD(0x005bac80, framework::CConnectionShortcut::GetServiceProvider);

// ---------------------------------------------------------------------------
// DirectX::CRunningSession
// ---------------------------------------------------------------------------

// Purpose: an empty session record for a session instance GUID.
framework::CRunningSession::CRunningSession(const Guid& instance) {
    desc.size = sizeof(desc);
    desc.instance = instance;
}

// Purpose: the record of a session DirectPlay describes, with a copy of its
// name.
framework::CRunningSession::CRunningSession(const SessionDescription* found) {
    if (found != nullptr) {
        desc = *found;
        name = desc.name != nullptr ? desc.name : texts::kEmpty.c_str();
    }
}

// Purpose: the session's instance GUID (GUID_NULL for an empty record).
const void* framework::CRunningSession::GetInstance() {
    CRunningSession* const session = this;
    if (session->desc.size == 0) {
        return &g_guidNull;
    }
    return &session->desc.instance;
}

// Purpose: a copy of the session's name.
String* framework::CRunningSession::GetName(String* out) {
    *out = name;
    return out;
}

// Purpose: whether two session records describe the same session (same
// application and instance GUIDs; two empty records are equal).
bool framework::CRunningSession::Equals(const CRunningSession* other) {
    const CRunningSession* const session = this;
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
bool framework::CRunningSession::Less(const CRunningSession* other) {
    const CRunningSession* const session = this;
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
std::uint8_t framework::CGameNetSession::IsLobbyConnected() {
    return lobbyConnected;  // the byte as stored
}

S3RE_METHOD(0x0045ffd0, framework::CRunningSession::CRunningSession);  // the copy
S3RE_METHOD(0x005bb040, framework::CRunningSession::CRunningSession);
S3RE_METHOD(0x005bb060, framework::CRunningSession::CRunningSession);
S3RE_METHOD(0x005bb0b0, framework::CRunningSession::CRunningSession);
S3RE_METHOD(0x005be000, framework::CRunningSession::operator=);
S3RE_METHOD(0x005bb200, framework::CRunningSession::GetInstance);
S3RE_METHOD(0x005bb210, framework::CRunningSession::GetName);
S3RE_METHOD(0x005bb340, framework::CRunningSession::Equals);
S3RE_METHOD(0x005bb3a0, framework::CRunningSession::Less);
S3RE_METHOD(0x005bb800, framework::CGameNetSession::IsLobbyConnected);

}  // namespace s3re::game

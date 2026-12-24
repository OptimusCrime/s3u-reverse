#pragma once

// The DirectPlay records of DirectX\netsession.cpp that the network menus
// work with: DirectX::CConnectionShortcut (a service provider) and
// DirectX::CRunningSession (a session and its name). CMenuSharedData and
// Menus::CNetThread hold them, and functions take them by value (no member
// points into the object, so a bitwise move is a move).

#include "game/class_types.h"
#include "game/framework/guid.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

struct DirectPlayName;

#pragma pack(push, 1)

// DirectX::CConnectionShortcut (0x40 bytes, vtable 0x65ccb0): one DirectPlay
// connection (service provider) as EnumConnections reports it, with a copy
// of its connection data (the DirectPlay address to InitializeConnection
// with). A real C++ virtual class (docs/virtual_classes_plan.md).
struct CConnectionShortcut {
    CConnectionShortcut();                                  // 0x5ba300
    CConnectionShortcut(const Guid* provider, const void* data, std::uint32_t size, const DirectPlayName* name,
                        std::uint32_t connectionFlags);     // 0x5ba380
    CConnectionShortcut(const CConnectionShortcut& other);  // 0x5ba5f0
    CConnectionShortcut& operator=(const CConnectionShortcut&) = delete;  // Assign 0x5ba9c0
    virtual ~CConnectionShortcut() noexcept(false);         // slot 0 (0x5ba360); 0x5ba7b0
    S3RE_GAME_HEAP_OPERATORS

    // (the vptr)                    // +0x00
    Guid serviceProvider;            // +0x04 the service provider's GUID
    void* connection;                // +0x14 lpConnection, operator new'd copy of the address (0: none)
    std::uint32_t connectionSize;    // +0x18
    msvc6::String shortName;         // +0x1c the DPNAME's short name
    msvc6::String longName;          // +0x2c the DPNAME's long name
    std::uint32_t flags;             // +0x3c EnumConnections' flags

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CConnectionShortcut* Assign(const s3re::game::framework::CConnectionShortcut* other);
    void* Construct(const s3re::game::framework::Guid* provider, const void* data, std::uint32_t size, const s3re::game::framework::DirectPlayName* name, std::uint32_t flags);
    const s3re::game::framework::CConnectionShortcut* ConstructEmpty();
    s3re::game::framework::CConnectionShortcut* CopyConstruct(const s3re::game::framework::CConnectionShortcut* other);
    void Destroy();
    s3re::game::framework::Guid* GetServiceProvider();
    s3re::msvc6::String* GetShortName();
    bool SameConnection(const s3re::game::framework::CConnectionShortcut* other);
    s3re::game::framework::CConnectionShortcut* ScalarDeletingDestructor(std::uint32_t flags);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CConnectionShortcut, connection) == 0x14);
static_assert(sizeof(void*) != 4 || offsetof(CConnectionShortcut, shortName) == 0x1c);
static_assert(sizeof(void*) != 4 || offsetof(CConnectionShortcut, longName) == 0x2c);
static_assert(sizeof(void*) != 4 || sizeof(CConnectionShortcut) == 0x40);

// DirectX::CTCPConnectionShortcut (vtable 0x65ccb8): a TCP/IP connection to
// a host. Its destructor is CConnectionShortcut's (a jump, 0x460110).
struct CTCPConnectionShortcut : CConnectionShortcut {
    explicit CTCPConnectionShortcut(const msvc6::String& host);    // 0x5bacb0
    ~CTCPConnectionShortcut() noexcept(false) override = default;  // slot 0: 0x5bac90
};
static_assert(sizeof(CTCPConnectionShortcut) == sizeof(CConnectionShortcut));

// DirectPlay's DPNAME.
struct DirectPlayName {
    std::uint32_t size;      // +0x00
    std::uint32_t flags;     // +0x04
    const char* shortName;   // +0x08 lpszShortNameA
    const char* longName;    // +0x0c lpszLongNameA
};
static_assert(sizeof(void*) != 4 || sizeof(DirectPlayName) == 0x10);

// The system message DPMSG_CREATEPLAYERORGROUP (the start of it).
struct CreatePlayerMessage {
    std::uint32_t type;             // +0x00 DPSYS_CREATEPLAYERORGROUP
    std::uint32_t player_type;      // +0x04 DPPLAYERTYPE_*
    std::uint32_t id;               // +0x08
    std::uint32_t current_players;  // +0x0c
    const void* data;               // +0x10
    std::uint32_t data_size;        // +0x14
    DirectPlayName name;            // +0x18
};
static_assert(sizeof(void*) != 4 || offsetof(CreatePlayerMessage, name) == 0x18);

// DirectPlay's DPSESSIONDESC2; the four dwUser fields as the game uses them.
struct SessionDescription {
    std::uint32_t size;             // +0x00 dwSize; 0: an empty record
    std::uint32_t flags;            // +0x04 DPSESSION_*
    Guid instance;                  // +0x08 guidInstance
    Guid application;               // +0x18 guidApplication
    std::uint32_t max_players;      // +0x28
    std::uint32_t current_players;  // +0x2c
    const char* name;               // +0x30 lpszSessionNameA
    const char* password;           // +0x34 lpszPasswordA
    std::uint32_t reserved[2];      // +0x38
    std::uint32_t build[2];         // +0x40 dwUser1 and 2: the host's g_buildInfo
    std::uint32_t version;          // +0x48 dwUser3: the host's version (major * 100 + minor)
    std::uint32_t options;          // +0x4c dwUser4: bit 0 an Amazons game
};
static_assert(sizeof(void*) != 4 || sizeof(SessionDescription) == 0x50);

// DirectX::CRunningSession (no vtable): a session as EnumSessions reports
// it, with a copy of its name.
struct CRunningSession {
    SessionDescription desc;  // +0x00
    msvc6::String name;       // +0x50

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CRunningSession* Assign(const s3re::game::framework::CRunningSession* x);
    void* Construct(const s3re::game::framework::Guid* instance);
    s3re::game::framework::CRunningSession* ConstructEmpty();
    s3re::game::framework::CRunningSession* ConstructFromDescription(const s3re::game::framework::SessionDescription* desc);
    s3re::game::framework::CRunningSession* CopyConstruct(const s3re::game::framework::CRunningSession* other);
    bool Equals(const s3re::game::framework::CRunningSession* other);
    const void* GetInstance();
    s3re::msvc6::String* GetName(s3re::msvc6::String* out);
    bool Less(const s3re::game::framework::CRunningSession* other);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CRunningSession) == 0x60);

#pragma pack(pop)

}  // namespace s3re::game::framework
#include "game/framework/connection_shortcut_methods.h"
#include "game/framework/running_session_methods.h"

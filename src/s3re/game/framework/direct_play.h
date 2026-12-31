#pragma once

// The DirectPlay interfaces the game uses (dplay.h and dplobby.h of the
// DirectX SDK, which today's Windows SDK no longer has): the methods in the
// order of their vtables. The return values are HRESULTs. Methods the game
// doesn't call have no parameters here.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game::framework {

// IUnknown.
struct IUnknownVirtuals {
    virtual std::int32_t QueryInterface(const void* id, void** object) = 0;  // +0x00
    virtual std::uint32_t AddRef() = 0;                                      // +0x04
    virtual std::uint32_t Release() = 0;                                     // +0x08
};

// IDirectPlay4A. The callbacks are the addresses of functions (CallAddress).
struct DirectPlay4 : IUnknownVirtuals {
    virtual std::int32_t AddPlayerToGroup() = 0;  // +0x0c
    virtual std::int32_t Close() = 0;             // +0x10
    virtual std::int32_t CreateGroup() = 0;       // +0x14
    virtual std::int32_t CreatePlayer(std::uint32_t* id, const DirectPlayName* name, void* event, const void* data,
                                      std::uint32_t size, std::uint32_t flags) = 0;  // +0x18
    virtual std::int32_t DeletePlayerFromGroup() = 0;                                // +0x1c
    virtual std::int32_t DestroyGroup() = 0;                                         // +0x20
    virtual std::int32_t DestroyPlayer(std::uint32_t id) = 0;                        // +0x24
    virtual std::int32_t EnumGroupPlayers() = 0;                                     // +0x28
    virtual std::int32_t EnumGroups() = 0;                                           // +0x2c
    virtual std::int32_t EnumPlayers(const Guid* instance, std::uintptr_t callback, CGameNetSession* context,
                                     std::uint32_t flags) = 0;  // +0x30
    virtual std::int32_t EnumSessions(const SessionDescription* description, std::uint32_t timeout,
                                      std::uintptr_t callback, void* context, std::uint32_t flags) = 0;  // +0x34
    virtual std::int32_t GetCaps(void* caps, std::uint32_t flags) = 0;                                   // +0x38
    virtual std::int32_t GetGroupData() = 0;                                                             // +0x3c
    virtual std::int32_t GetGroupName() = 0;                                                             // +0x40
    virtual std::int32_t GetMessageCount(std::uint32_t player, std::uint32_t* count) = 0;                // +0x44
    virtual std::int32_t GetPlayerAddress() = 0;                                                         // +0x48
    virtual std::int32_t GetPlayerCaps() = 0;                                                            // +0x4c
    virtual std::int32_t GetPlayerData(std::uint32_t player, void* data, std::uint32_t* size,
                                       std::uint32_t flags) = 0;                                    // +0x50
    virtual std::int32_t GetPlayerName() = 0;                                                       // +0x54
    virtual std::int32_t GetSessionDesc(SessionDescription* description, std::uint32_t* size) = 0;  // +0x58
    virtual std::int32_t Initialize() = 0;                                                          // +0x5c
    virtual std::int32_t Open(SessionDescription* description, std::uint32_t flags) = 0;            // +0x60
    virtual std::int32_t Receive(std::uint32_t* from, std::uint32_t* to, std::uint32_t flags, void* data,
                                 std::uint32_t* size) = 0;  // +0x64
    virtual std::int32_t Send(std::uint32_t from, std::uint32_t to, std::uint32_t flags, const void* data,
                              std::uint32_t size) = 0;  // +0x68
    virtual std::int32_t SetGroupData() = 0;            // +0x6c
    virtual std::int32_t SetGroupName() = 0;            // +0x70
    virtual std::int32_t SetPlayerData(std::uint32_t player, const void* data, std::uint32_t size,
                                       std::uint32_t flags) = 0;                                          // +0x74
    virtual std::int32_t SetPlayerName() = 0;                                                             // +0x78
    virtual std::int32_t SetSessionDesc(const SessionDescription* description, std::uint32_t flags) = 0;  // +0x7c
    virtual std::int32_t AddGroupToGroup() = 0;                                                           // +0x80
    virtual std::int32_t CreateGroupInGroup() = 0;                                                        // +0x84
    virtual std::int32_t DeleteGroupFromGroup() = 0;                                                      // +0x88
    virtual std::int32_t EnumConnections(const Guid* application, std::uintptr_t callback, CGameNetSession* context,
                                         std::uint32_t flags) = 0;                               // +0x8c
    virtual std::int32_t EnumGroupsInGroup() = 0;                                                // +0x90
    virtual std::int32_t GetGroupConnectionSettings() = 0;                                       // +0x94
    virtual std::int32_t InitializeConnection(const void* connection, std::uint32_t flags) = 0;  // +0x98
};

// IDirectPlayLobby3A.
struct DirectPlayLobby3 : IUnknownVirtuals {
    virtual std::int32_t Connect(std::uint32_t flags, IUnknownVirtuals** directPlay, void* outer) = 0;  // +0x0c
    virtual std::int32_t CreateAddress() = 0;                                                           // +0x10
    virtual std::int32_t EnumAddress() = 0;                                                             // +0x14
    virtual std::int32_t EnumAddressTypes() = 0;                                                        // +0x18
    virtual std::int32_t EnumLocalApplications() = 0;                                                   // +0x1c
    virtual std::int32_t GetConnectionSettings(std::uint32_t application, void* settings,
                                               std::uint32_t* size) = 0;  // +0x20
    virtual std::int32_t ReceiveLobbyMessage() = 0;                       // +0x24
    virtual std::int32_t RunApplication() = 0;                            // +0x28
    virtual std::int32_t SendLobbyMessage() = 0;                          // +0x2c
    virtual std::int32_t SetConnectionSettings(std::uint32_t flags, std::uint32_t application,
                                               const void* settings) = 0;  // +0x30
    virtual std::int32_t SetLobbyMessageEvent() = 0;                       // +0x34
    virtual std::int32_t CreateCompoundAddress(const void* elements, std::uint32_t count, void* address,
                                               std::uint32_t* size) = 0;  // +0x38
};

}  // namespace s3re::game::framework

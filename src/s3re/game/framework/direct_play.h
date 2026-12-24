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
    virtual std::int32_t __stdcall QueryInterface(const void* id, void** object) = 0;  // +0x00
    virtual std::uint32_t __stdcall AddRef() = 0;                                      // +0x04
    virtual std::uint32_t __stdcall Release() = 0;                                     // +0x08
};

// IDirectPlay4A. The callbacks are code addresses (S3RE_CODE): in the hooked
// game DirectPlay calls the original's.
struct DirectPlay4 : IUnknownVirtuals {
    virtual std::int32_t __stdcall AddPlayerToGroup() = 0;  // +0x0c
    virtual std::int32_t __stdcall Close() = 0;             // +0x10
    virtual std::int32_t __stdcall CreateGroup() = 0;       // +0x14
    virtual std::int32_t __stdcall CreatePlayer(std::uint32_t* id, const DirectPlayName* name, void* event,
                                                const void* data, std::uint32_t size, std::uint32_t flags) = 0;  // +0x18
    virtual std::int32_t __stdcall DeletePlayerFromGroup() = 0;          // +0x1c
    virtual std::int32_t __stdcall DestroyGroup() = 0;                   // +0x20
    virtual std::int32_t __stdcall DestroyPlayer(std::uint32_t id) = 0;  // +0x24
    virtual std::int32_t __stdcall EnumGroupPlayers() = 0;               // +0x28
    virtual std::int32_t __stdcall EnumGroups() = 0;                     // +0x2c
    virtual std::int32_t __stdcall EnumPlayers(const Guid* instance, std::uintptr_t callback, CGameNetSession* context,
                                               std::uint32_t flags) = 0;  // +0x30
    virtual std::int32_t __stdcall EnumSessions(const SessionDescription* description, std::uint32_t timeout, std::uintptr_t callback,
                                                void* context, std::uint32_t flags) = 0;  // +0x34
    virtual std::int32_t __stdcall GetCaps(void* caps, std::uint32_t flags) = 0;          // +0x38
    virtual std::int32_t __stdcall GetGroupData() = 0;                                    // +0x3c
    virtual std::int32_t __stdcall GetGroupName() = 0;                                    // +0x40
    virtual std::int32_t __stdcall GetMessageCount(std::uint32_t player, std::uint32_t* count) = 0;  // +0x44
    virtual std::int32_t __stdcall GetPlayerAddress() = 0;                                           // +0x48
    virtual std::int32_t __stdcall GetPlayerCaps() = 0;                                              // +0x4c
    virtual std::int32_t __stdcall GetPlayerData(std::uint32_t player, void* data, std::uint32_t* size,
                                                 std::uint32_t flags) = 0;                           // +0x50
    virtual std::int32_t __stdcall GetPlayerName() = 0;                                              // +0x54
    virtual std::int32_t __stdcall GetSessionDesc(SessionDescription* description, std::uint32_t* size) = 0;       // +0x58
    virtual std::int32_t __stdcall Initialize() = 0;                                                 // +0x5c
    virtual std::int32_t __stdcall Open(SessionDescription* description, std::uint32_t flags) = 0;   // +0x60
    virtual std::int32_t __stdcall Receive(std::uint32_t* from, std::uint32_t* to, std::uint32_t flags, void* data,
                                           std::uint32_t* size) = 0;                                 // +0x64
    virtual std::int32_t __stdcall Send(std::uint32_t from, std::uint32_t to, std::uint32_t flags, const void* data,
                                        std::uint32_t size) = 0;                                     // +0x68
    virtual std::int32_t __stdcall SetGroupData() = 0;                                               // +0x6c
    virtual std::int32_t __stdcall SetGroupName() = 0;                                               // +0x70
    virtual std::int32_t __stdcall SetPlayerData(std::uint32_t player, const void* data, std::uint32_t size,
                                                 std::uint32_t flags) = 0;                           // +0x74
    virtual std::int32_t __stdcall SetPlayerName() = 0;                                              // +0x78
    virtual std::int32_t __stdcall SetSessionDesc(const SessionDescription* description, std::uint32_t flags) = 0;  // +0x7c
    virtual std::int32_t __stdcall AddGroupToGroup() = 0;                                            // +0x80
    virtual std::int32_t __stdcall CreateGroupInGroup() = 0;                                         // +0x84
    virtual std::int32_t __stdcall DeleteGroupFromGroup() = 0;                                       // +0x88
    virtual std::int32_t __stdcall EnumConnections(const Guid* application, std::uintptr_t callback, CGameNetSession* context,
                                                   std::uint32_t flags) = 0;                         // +0x8c
    virtual std::int32_t __stdcall EnumGroupsInGroup() = 0;                                          // +0x90
    virtual std::int32_t __stdcall GetGroupConnectionSettings() = 0;                                 // +0x94
    virtual std::int32_t __stdcall InitializeConnection(const void* connection, std::uint32_t flags) = 0;  // +0x98
};

// IDirectPlayLobby3A.
struct DirectPlayLobby3 : IUnknownVirtuals {
    virtual std::int32_t __stdcall Connect(std::uint32_t flags, IUnknownVirtuals** directPlay, void* outer) = 0;  // +0x0c
    virtual std::int32_t __stdcall CreateAddress() = 0;          // +0x10
    virtual std::int32_t __stdcall EnumAddress() = 0;            // +0x14
    virtual std::int32_t __stdcall EnumAddressTypes() = 0;       // +0x18
    virtual std::int32_t __stdcall EnumLocalApplications() = 0;  // +0x1c
    virtual std::int32_t __stdcall GetConnectionSettings(std::uint32_t application, void* settings,
                                                         std::uint32_t* size) = 0;  // +0x20
    virtual std::int32_t __stdcall ReceiveLobbyMessage() = 0;                       // +0x24
    virtual std::int32_t __stdcall RunApplication() = 0;                            // +0x28
    virtual std::int32_t __stdcall SendLobbyMessage() = 0;                          // +0x2c
    virtual std::int32_t __stdcall SetConnectionSettings(std::uint32_t flags, std::uint32_t application,
                                                         const void* settings) = 0;  // +0x30
    virtual std::int32_t __stdcall SetLobbyMessageEvent() = 0;                       // +0x34
    virtual std::int32_t __stdcall CreateCompoundAddress(const void* elements, std::uint32_t count, void* address,
                                                         std::uint32_t* size) = 0;   // +0x38
};

}  // namespace s3re::game::framework

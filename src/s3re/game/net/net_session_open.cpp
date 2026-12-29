// CNetSession: creating or joining a DirectPlay session (Dirk\Net.cpp,
// wip/net-r16). thiscall; CNetSession is a DirectX::CGameNetSession (a
// CDirectPlay: +0xc the DirectPlay interface version).
//
// CNetSession::OpenGame (0x0046ff80; was Net_sub_46ff80; callers
//   Menus::CNetThread::OpenSession 0x4605f0 and Menu_sub_4611e0):
//   (CRunningSession* session, const string* name, const string* password,
//   bool private) ret 0x10: a zeroed DPCAPS (dwSize 0x28) filled by
//   CDirectPlay::DPGetCaps(caps, 1) 0x5c0a20; a zeroed DPSESSIONDESC2:
//   dwSize 0x50, flags DPSESSION_MIGRATEHOST | KEEPALIVE (0x44), the
//   game's application GUID (0x6970f8), max players =
//   GameSettings::HumanPlayerCount 0x435ac0, the name and password (their
//   buffers, or the empty string 0x6553a0), user data: the build info
//   (0x7a8000, two dwords), the version (0x6970f0) and
//   GameSettings::RandomRaceAmazons 0x437450 (AL) as 0 / 1. With
//   interface version 4 or more (signed) and without DPCAPS_GUARANTEED
//   SUPPORTED (0x40): DPSESSION_DIRECTPLAYPROTOCOL (0x2000); private:
//   DPSESSION_PRIVATE (0x200). Without a session: CGameNetSession::Open(
//   desc, DPOPEN_CREATE) 0x5bb840; with one: its instance GUID
//   (CRunningSession::GetInstance 0x5bb200) and Open(desc, DPOPEN_JOIN).
//   EAX: Open's.

#include "game/framework/running_session.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/tables.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kGetCaps = 0x005c0a20;           // DirectX::CDirectPlay::DPGetCaps (ours)
constexpr std::uintptr_t kHumanPlayerCount = 0x00435ac0;  // GameSettings::HumanPlayerCount (ours)
constexpr std::uintptr_t kRandomRaceAmazons = 0x00437450;  // GameSettings::RandomRaceAmazons (ours; AL)
constexpr std::uintptr_t kGetInstance = 0x005bb200;       // DirectX::CRunningSession::GetInstance (ours)
constexpr std::uintptr_t kOpen = 0x005bb840;              // DirectX::CGameNetSession::Open (ours)

constexpr std::uint32_t kCapsBytes = 0x28;
constexpr std::uint32_t kDescBytes = sizeof(framework::SessionDescription);  // 0x50
constexpr std::uint32_t kGetCapsFlags = 1;
constexpr std::uint32_t kCapsGuaranteedSupported = 0x40;      // DPCAPS_GUARANTEEDSUPPORTED
constexpr std::uint32_t kSessionMigrateHost = 0x04;           // DPSESSION_MIGRATEHOST
constexpr std::uint32_t kSessionKeepAlive = 0x40;             // DPSESSION_KEEPALIVE
constexpr std::uint32_t kSessionPrivate = 0x200;              // DPSESSION_PRIVATE
constexpr std::uint32_t kSessionDirectPlayProtocol = 0x2000;  // DPSESSION_DIRECTPLAYPROTOCOL
constexpr std::uint32_t kOpenJoin = 1;                        // DPOPEN_JOIN
constexpr std::uint32_t kOpenCreate = 2;                      // DPOPEN_CREATE
constexpr std::int32_t kProtocolVersion = 4;                  // IDirectPlay4

struct DpCaps {  // DPCAPS
    std::uint32_t size;
    std::uint32_t flags;
    std::uint32_t rest[8];
};
static_assert(sizeof(DpCaps) == kCapsBytes);
static_assert(sizeof(void*) != 4 || sizeof(framework::SessionDescription) == kDescBytes);

// c_str() of a std::string: its buffer, or the static empty string.
const char* TextOf(const msvc6::String* text) {
    return text->ptr != nullptr ? text->ptr : g_stringNullBuffer.get();
}

}  // namespace

using OpenGameFn = std::uint32_t(__fastcall*)(net::NetSession* self, void* edx, framework::CRunningSession* session,
                                              const msvc6::String* name, const msvc6::String* password,
                                              std::uint32_t isPrivate);
std::uint32_t __fastcall CNetSession_OpenGame(net::NetSession* self, void* edx, s3re::game::framework::CRunningSession* session,
                                              const msvc6::String* name, const msvc6::String* password,
                                              std::uint32_t isPrivate);

S3RE_HOOK(0x0046ff80, CNetSession_OpenGame, decltype(&CNetSession_OpenGame), Original_CNetSession_OpenGame, CNetSession_OpenGame);

// Purpose: Creates the game's DirectPlay session (as the host) or joins a
// listed one, with the game's application GUID, name, password and version.
std::uint32_t __fastcall CNetSession_OpenGame(net::NetSession* self, void*, s3re::game::framework::CRunningSession* session,
                                              const msvc6::String* name, const msvc6::String* password,
                                              std::uint32_t isPrivate) {
    DpCaps caps{};
    caps.size = kCapsBytes;
    self->DPGetCaps(&caps, kGetCapsFlags);
    framework::SessionDescription desc{};
    desc.size = kDescBytes;
    desc.flags = kSessionMigrateHost | kSessionKeepAlive;
    desc.application = g_applicationGuid.get();
    desc.max_players =
        g_gameSettings->HumanPlayerCount();
    desc.name = TextOf(name);
    desc.password = TextOf(password);
    desc.build[0] = g_buildInfo.get()[0];
    desc.build[1] = g_buildInfo.get()[1];
    desc.version = static_cast<std::uint32_t>(g_versionNumber.get());
    desc.options = (static_cast<std::uint32_t>(g_gameSettings->RandomRaceAmazons()) & 0xff) != 0 ? 1 : 0;
    const auto* const netSession = self;
    if (static_cast<std::int32_t>(netSession->version) >= kProtocolVersion && (caps.flags & kCapsGuaranteedSupported) == 0) {
        desc.flags |= kSessionDirectPlayProtocol;
    }
    if ((isPrivate & 0xff) != 0) {
        desc.flags |= kSessionPrivate;
    }
    if (session == 0) {
        return self->Open(&desc, kOpenCreate);
    }
    std::memcpy(&desc.instance, session->GetInstance(), sizeof(desc.instance));
    return self->Open(&desc, kOpenJoin);
}

}  // namespace s3re::game

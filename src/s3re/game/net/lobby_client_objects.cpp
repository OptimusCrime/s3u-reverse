// Constructors and small members of the lobby client's objects (Dirk\
// lobbyclient.cpp and the code around it; layouts in lobby_client_layout.h).
// All thiscall; names are ours.
//
// Lobby::CLMGetLobbyServerList::CLMGetLobbyServerList (0x005e16f0): the
//   generic message constructor CLMGeneric(5) (0x601e80), then the vtable
//   0x65d300. EAX = this.
// CHelperThread's scalar deleting destructor, entered through its
//   Win32::CThread base (0x005e1690) (flags) ret 4: the object starts 0x1c
//   bytes before ECX; ~CHelperThread (0x5c44a0) on the base, the member at
//   object + 0x44 destroyed (0x5befd0), ~CThread (0x60dff0) on the base,
//   operator delete on the object when flags & 1. EAX = the object.
// CLobbySession::SendLocked (0x005cba60) (message) ret 4: under the
//   session's lock (Win32::CLock on +0x4c, a local; unlocked on unwind too),
//   unless IsConnectionLost (0x5cb7d0), the message handed to the server
//   connection (+0x54: 0x6091c0 (+0x58, message)). EAX: ~CLock's.
// CPlayer::CPlayer() (0x005d9e20) and CPlayer(id) (0x005d9ec0) ret 4: id
//   (+4; 0 for the first), +8 = 0, two empty strings (+0xc, +0x1c), the
//   address record (+0x2c: 0x5ec9f0 (0, 0); the strings are destroyed on
//   unwind), +0x50 = 0, the vtable 0x65d230. EAX = this. The strings'
//   allocator bytes: CPlayer(id) takes them from its argument's slot (the
//   id's low byte, replicated); CPlayer() from an uninitialized local of its
//   frame (not reproducible: ours are 0, docs/reimplementation_notes.md;
//   the in-process test and the emulator spec leave out bytes +0xc and
//   +0x1c).
// CGroup::InsertVector9c (0x005db790) (value) ret 4: the index from the
//   vector at +0x9c's base_find_with_index (vtable slot 3: value, 3, &index)
//   when it has entries (+0xb0), else 0; then insert-at (0x5e04e0: index,
//   value) on the vector. EAX: the insert's.
// CChatMessage::operator== (0x005dc460) (other) ret 4: dwords +4 and +8
//   equal and the strings at +0xc equal (compare of min(length) bytes of
//   both buffers, the other's null buffer read as "", then the lengths).
//   EAX 1 or 0.
// CLobbyClient::NewSession (0x005dcbd0): the old session (+4) deleted
//   (its vtable slot 1 with 1), +4 = 0, bytes +0xb1 and +0xb0 = 0; a new
//   CLobbySession (operator new 0x24c, constructor 0x5c4930, the block freed
//   when the constructor throws); none: Win32::ThrowOutOfMemory ("lpSession",
//   lobbyclient.cpp, 2730). Then its SetVector60 (0x5c5040) with +8. EAX:
//   SetVector60's (no caller reads it).

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void* __fastcall Lobby_CSocketAddress_Construct(void* self, void*, std::uint32_t address,
                                                std::uint32_t port);  // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Construct(void* self, void*,
                                                    std::uint32_t id);  // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall LobbyClient_CHelperThread_Destroy(void* self,
                                                           void*);  // game/net/lobby_helper_thread_lifetime.cpp
std::uint32_t __fastcall Win32_CThread_Destroy(void* self, void*);  // game/framework/win32_thread_destructors.cpp
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);  // game/framework/win32_locks.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_AdjustPlayerTimeout(
    void* self, void* edx, std::uint32_t key, std::uint32_t value);  // game/net/protocol_lifetime.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);     // game/framework/win32_locks.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
void LobbyClient_CLobbySession_Construct();                 // game/net/lobby_session_construct.cpp (naked)
}  // namespace s3re::game
namespace s3re::msvc6 {
void __cdecl JmpThunk_5befd0();  // msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::uint32_t index,
                                                    std::uint32_t value);  // watcom/lobby_vector_members.cpp
void __fastcall LobbyClient_CLobbySession_SetVector60(game::lobby::LobbySession* self, void*,
                                                      std::uint32_t other);  // watcom/lobby_containers.cpp
}  // namespace s3re::watcom

namespace s3re::game {

using lobby::LobbyClient;
using lobby::LobbySession;
using lobby::Player;

using Obj0Fn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Obj1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

std::uint32_t __fastcall Lobby_CLMGetLobbyServerList_Construct(void* self, void* edx);
std::uint32_t __fastcall LobbyClient_CHelperThread_DeletingDestructor(void* self, void* edx, std::uint32_t flags);
std::uint32_t __fastcall LobbyClient_CLobbySession_SendLocked(game::lobby::LobbySession* self, void* edx, std::uint32_t message);
std::uint32_t __fastcall LobbyClient_CPlayer_Construct(void* self, void* edx);
std::uint32_t __fastcall LobbyClient_CPlayer_ConstructWithId(void* self, void* edx, std::uint32_t id);
std::uint32_t __fastcall LobbyClient_CGroup_InsertVector9c(lobby::Group* self, void* edx, std::uint32_t value);
std::uint32_t __fastcall LobbyClient_CChatMessage_Equal(lobby::ChatMessage* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall LobbyClient_CLobbyClient_NewSession(lobby::LobbyClient* self, void* edx);

namespace {

constexpr std::uintptr_t kCLMGenericConstruct = 0x00601e80;  // Lobby::CLMGeneric::CLMGeneric(id)
constexpr std::uint32_t kGetLobbyServerListId = 5;
constexpr std::uintptr_t kHelperThreadDestroy = 0x005c44a0;  // CHelperThread::~CHelperThread
constexpr std::uintptr_t kMember44Destroy = 0x005befd0;      // destructor of the member at +0x44
constexpr std::uintptr_t kThreadDestroy = 0x0060dff0;        // Win32::CThread::~CThread
constexpr std::uint32_t kHelperThreadBase = 0x1c;            // the CThread base's offset in the object
constexpr std::uint32_t kHelperThreadMember44 = 0x44;
constexpr std::uintptr_t kLockConstruct = 0x0060da00;        // Win32::CLock::CLock(section)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;          // Win32::CLock::~CLock
constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;
constexpr std::uintptr_t kConnectionSend = 0x006091c0;       // the server connection's send (not identified)
constexpr std::uintptr_t kAddressConstruct = 0x005ec9f0;     // Lobby::CAddress (a, b)
constexpr std::uintptr_t kVectorInsertAt = 0x005e04e0;       // the vector's insert-at (index, value)
constexpr std::uint32_t kSlotFindWithIndex = 3;
constexpr std::uint32_t kFindInsertPoint = 3;                // base_find_with_index's mode (as passed)
constexpr std::uint32_t kGroupVector9c = 0x9c;
constexpr std::uint32_t kGroupVector9cCount = 0xb0;
constexpr std::uintptr_t kSessionConstruct = 0x005c4930;     // CLobbySession::CLobbySession
constexpr std::uint32_t kSessionBytes = 0x24c;
constexpr std::uintptr_t kSessionSetVector60 = 0x005c5040;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory (never returns)
constexpr std::uint32_t kNewSessionLine = 2730;
constexpr std::uint32_t kSlotDeletingDestructor = 1;
constexpr std::uint32_t kDeleteFlag = 1;

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* Pointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }
std::uint8_t* Bytes(void* p) { return static_cast<std::uint8_t*>(p); }
std::uint32_t& At(void* p, std::uint32_t offset) { return *reinterpret_cast<std::uint32_t*>(Bytes(p) + offset); }

std::uint32_t VirtualSlot(void* object, std::uint32_t slot) {
    return static_cast<std::uint32_t>((*static_cast<const std::uintptr_t* const*>(object))[slot]);
}

void EmptyString(msvc6::String& s, std::uint8_t allocator) {
    s.allocator = allocator;
    s.ptr = nullptr;
    s.len = 0;
    s.res = 0;
}

// The constructors' body after the id: the strings, the address record
// (strings destroyed when it throws), +0x50, the vtable.
std::uint32_t BuildPlayer(Player* player, std::uint32_t id, std::uint8_t allocator) {
    player->id = id;
    player->unk08 = 0;
    EmptyString(player->name, allocator);
    EmptyString(player->text1c, allocator);
    __try {
        S3RE_CALL(kAddressConstruct, Lobby_CSocketAddress_Construct)(player->address, nullptr, 0, 0);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::String_Destroy(&player->text1c, nullptr);
            msvc6::String_Destroy(&player->name, nullptr);
        }
    }
    player->unk50 = 0;
    player->vtable = vtables::kLobbyClientCPlayer;
    return Word(player);
}

// new CLobbySession, freed when its constructor throws.
void* NewSession() {
    void* const block = msvc6::GameOperatorNew(kSessionBytes);
    if (block == nullptr) {
        return nullptr;
    }
    void* session = nullptr;
    __try {
        session = Pointer(S3RE_CALL_AS(kSessionConstruct, LobbyClient_CLobbySession_Construct, Obj0Fn)(block, nullptr));
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(block);
        }
    }
    return session;
}

}  // namespace

S3RE_HOOK(0x005e16f0, Lobby_CLMGetLobbyServerList_Construct, Obj0Fn, Original_Lobby_CLMGetLobbyServerList_Construct,
          Lobby_CLMGetLobbyServerList_Construct);

// Purpose: constructor of the lobby message that asks for the list of
// lobby servers.
std::uint32_t __fastcall Lobby_CLMGetLobbyServerList_Construct(void* self, void* /*edx*/) {
    S3RE_CALL(kCLMGenericConstruct, Lobby_CLMGeneric_Construct)(self, nullptr, kGetLobbyServerListId);
    At(self, 0) = vtables::kCLMGetLobbyServerList;
    return Word(self);
}

S3RE_HOOK(0x005e1690, LobbyClient_CHelperThread_DeletingDestructor, Obj1Fn,
          Original_LobbyClient_CHelperThread_DeletingDestructor, LobbyClient_CHelperThread_DeletingDestructor);

// Purpose: deletes the lobby client's helper thread object (called through
// its thread base).
std::uint32_t __fastcall LobbyClient_CHelperThread_DeletingDestructor(void* self, void* /*edx*/,
                                                                     std::uint32_t flags) {
    std::uint8_t* const object = Bytes(self) - kHelperThreadBase;
    S3RE_CALL(kHelperThreadDestroy, LobbyClient_CHelperThread_Destroy)(self, nullptr);
    S3RE_CALL_AS(kMember44Destroy, msvc6::JmpThunk_5befd0, Obj0Fn)(object + kHelperThreadMember44, nullptr);
    S3RE_CALL(kThreadDestroy, Win32_CThread_Destroy)(self, nullptr);
    if ((flags & kDeleteFlag) != 0) {
        msvc6::GameOperatorDelete(object);
    }
    return Word(object);
}

S3RE_HOOK(0x005cba60, LobbyClient_CLobbySession_SendLocked, decltype(&LobbyClient_CLobbySession_SendLocked), Original_LobbyClient_CLobbySession_SendLocked,
          LobbyClient_CLobbySession_SendLocked);

// Purpose: sends a message to the lobby server, unless the connection is
// lost (CLobbyClient::Forward_5cba60 0x5dd730).
std::uint32_t __fastcall LobbyClient_CLobbySession_SendLocked(game::lobby::LobbySession* self, void* /*edx*/, std::uint32_t message) {
    LobbySession* const session = reinterpret_cast<LobbySession*>(self);
    std::uint32_t lock = 0;  // Win32::CLock (one dword)
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(&lock, nullptr, Pointer(session->lock));
    __try {
        if (static_cast<std::uint8_t>(
                self->IsConnectionLost()) == 0) {
            S3RE_CALL(kConnectionSend, Lobby_CLobbyProtocol_AdjustPlayerTimeout)(
                Pointer(session->connection), nullptr, session->connectionArg, message);
        }
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
        }
    }
    return S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
}

S3RE_HOOK(0x005d9e20, LobbyClient_CPlayer_Construct, Obj0Fn, Original_LobbyClient_CPlayer_Construct,
          LobbyClient_CPlayer_Construct);

// Purpose: constructor of an empty lobby player record.
std::uint32_t __fastcall LobbyClient_CPlayer_Construct(void* self, void* /*edx*/) {
    return BuildPlayer(static_cast<Player*>(self), 0, 0);  // allocator bytes: see the header
}

S3RE_HOOK(0x005d9ec0, LobbyClient_CPlayer_ConstructWithId, Obj1Fn, Original_LobbyClient_CPlayer_ConstructWithId,
          LobbyClient_CPlayer_ConstructWithId);

// Purpose: constructor of a lobby player record for a player id.
std::uint32_t __fastcall LobbyClient_CPlayer_ConstructWithId(void* self, void* /*edx*/, std::uint32_t id) {
    return BuildPlayer(static_cast<Player*>(self), id, static_cast<std::uint8_t>(id));  // the id's slot
}

S3RE_HOOK(0x005db790, LobbyClient_CGroup_InsertVector9c, decltype(&LobbyClient_CGroup_InsertVector9c), Original_LobbyClient_CGroup_InsertVector9c,
          LobbyClient_CGroup_InsertVector9c);

// Purpose: inserts a value into the group's sorted vector at +0x9c at its
// place (probably the group's member list).
std::uint32_t __fastcall LobbyClient_CGroup_InsertVector9c(lobby::Group* self, void* /*edx*/, std::uint32_t value) {
    std::uint8_t* const vector = Bytes(self) + kGroupVector9c;
    std::int32_t index = 0;
    if (At(self, kGroupVector9cCount) != 0) {
        using FindFn = std::uint32_t(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t, std::int32_t*);
        reinterpret_cast<FindFn>(VirtualSlot(vector, kSlotFindWithIndex))(vector, nullptr, value, kFindInsertPoint,
                                                                         &index);
    }
    return S3RE_CALL(kVectorInsertAt, watcom::LobbyPlayerVector_InsertAt)(
        reinterpret_cast<watcom::VectorBase*>(vector), nullptr, static_cast<std::uint32_t>(index), value);
}

S3RE_HOOK(0x005dc460, LobbyClient_CChatMessage_Equal, decltype(&LobbyClient_CChatMessage_Equal), Original_LobbyClient_CChatMessage_Equal,
          LobbyClient_CChatMessage_Equal);

// Purpose: whether two lobby chat messages are the same (sender, kind and
// text).
std::uint32_t __fastcall LobbyClient_CChatMessage_Equal(lobby::ChatMessage* self, void* /*edx*/, std::uint32_t other) {
    const auto* const a = reinterpret_cast<const lobby::ChatMessage*>(self);
    const auto* const b = static_cast<const lobby::ChatMessage*>(Pointer(other));
    if (a->unk04 != b->unk04 || a->unk08 != b->unk08) {
        return 0;
    }
    const char* const bText = b->text.ptr != nullptr ? b->text.ptr : g_stringNullBuffer.get();
    const std::uint32_t n = a->text.len < b->text.len ? a->text.len : b->text.len;
    if (n != 0 && std::memcmp(a->text.ptr, bText, n) != 0) {
        return 0;
    }
    return a->text.len == b->text.len ? 1 : 0;
}

S3RE_HOOK(0x005dcbd0, LobbyClient_CLobbyClient_NewSession, decltype(&LobbyClient_CLobbyClient_NewSession), Original_LobbyClient_CLobbyClient_NewSession,
          LobbyClient_CLobbyClient_NewSession);

// Purpose: replaces the lobby client's session by a fresh one (before a
// login), handing it the client's saved vector.
std::uint32_t __fastcall LobbyClient_CLobbyClient_NewSession(lobby::LobbyClient* self, void* /*edx*/) {
    LobbyClient* const client = reinterpret_cast<LobbyClient*>(self);
    if (client->session != 0) {
        void* const old = Pointer(client->session);
        reinterpret_cast<Obj1Fn>(VirtualSlot(old, kSlotDeletingDestructor))(old, nullptr, kDeleteFlag);
    }
    client->session = 0;
    client->unkB1 = 0;
    client->loggedIn = 0;
    client->session = Word(NewSession());
    if (client->session == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
            texts::kLpSession.c_str(), texts::kLobbyClientSourceFile.c_str(), kNewSessionLine);
    }
    return S3RE_CALL_AS(kSessionSetVector60, watcom::LobbyClient_CLobbySession_SetVector60, Obj1Fn)(
        Pointer(client->session), nullptr, Word(client->vector08));
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyClientObjects: each function on an object at world + 0x40 (random
// bytes) with recording callee stubs; vtable calls go to recording
// functions of ours (a vtable at world + 0x700). Compared: EAX (pointers
// into the world relative), the calls (ECX of the CLock calls, a stack
// local, left out), the world bytes (CPlayer(): the allocator bytes left
// out). CChatMessage::operator== on messages with texts in the world.
// operator new / delete are real; the deleting destructor and NewSession
// get their blocks from them (compared by the calls and the block bytes).

namespace {

constexpr std::uint32_t kWorldBytes = 0x800;
constexpr std::uint32_t kObjectAt = 0x40;
constexpr std::uint32_t kOtherAt = 0x400;
constexpr std::uint32_t kVtableAt = 0x700;

enum : int { kServerList, kHelperDelete, kSendLocked, kPlayer, kPlayerId, kInsert9c, kChatEqual, kNewSession, kOps };

std::uint32_t g_results[4];
std::uint8_t* g_world = nullptr;
std::vector<std::uint32_t>* g_log = nullptr;

std::uint32_t Relative(std::uint32_t value) {
    return value - Word(g_world) < kWorldBytes ? value - Word(g_world) : value;
}

std::uint32_t __fastcall FakeFind(void* self, void*, std::uint32_t value, std::uint32_t mode, std::int32_t* index) {
    g_log->insert(g_log->end(), {0xf1d, Relative(Word(self)), Relative(value), mode,
                                 static_cast<std::uint32_t>(*index)});
    *index = static_cast<std::int32_t>(g_results[2]);
    return g_results[3];
}

std::uint32_t __fastcall FakeDelete(void* self, void*, std::uint32_t flags) {
    g_log->insert(g_log->end(), {0xde1, Relative(Word(self)), flags});
    return g_results[3];
}

struct Run {
    std::uint32_t eax = 0;
    std::vector<test::StubCall> calls;
    std::vector<std::uint32_t> log;
    std::vector<std::uint8_t> world;
    std::vector<std::uint8_t> block;  // the helper thread's / the new session's block, at the end
};

struct Inputs {
    std::uint32_t arg;
    std::uint32_t flags;
    bool hasSession;
    std::uint32_t results[4];
};

Run RunOne(void* fn, int op, const std::vector<std::uint8_t>& start, const Inputs& in) {
    Run run;
    run.world = start;
    std::uint8_t* const base = run.world.data();
    std::uint8_t* const object = base + kObjectAt;
    std::memcpy(g_results, in.results, sizeof(g_results));
    g_world = base;
    g_log = &run.log;
    const std::uint32_t vtable = Word(base + kVtableAt);
    At(base + kVtableAt, 4 * kSlotDeletingDestructor) = Word(reinterpret_cast<void*>(&FakeDelete));
    At(base + kVtableAt, 4 * kSlotFindWithIndex) = Word(reinterpret_cast<void*>(&FakeFind));
    std::uint8_t* block = nullptr;
    void* self = object;
    std::uint32_t arg = in.arg;
    switch (op) {
    case kHelperDelete:
        block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(0x100));
        std::memcpy(block, base, 0x100);
        self = block + kHelperThreadBase;
        arg = in.flags;
        break;
    case kInsert9c:
        At(object, kGroupVector9c) = vtable;
        break;
    case kSendLocked:
        At(object, 0x54) = Word(base + kOtherAt);  // the connection (ECX of its call): in the world
        break;
    case kChatEqual: {
        // Texts at world + 0x600 / + 0x680 (the other's: sometimes null),
        // lengths 0..7, the second text a copy of the first now and then.
        auto* const a = reinterpret_cast<lobby::ChatMessage*>(object);
        auto* const b = reinterpret_cast<lobby::ChatMessage*>(base + kOtherAt);
        a->text.ptr = reinterpret_cast<char*>(base + 0x600);
        a->text.len = in.results[0] % 8;
        b->text.ptr = in.results[1] % 5 == 0 ? nullptr : reinterpret_cast<char*>(base + 0x680);
        b->text.len = b->text.ptr == nullptr ? (in.results[1] % 3 == 0 ? 0 : a->text.len)
                                             : (in.results[1] % 2 == 0 ? a->text.len : in.results[2] % 8);
        if (in.results[2] % 2 == 0) {
            std::memcpy(base + 0x680, base + 0x600, 8);
        }
        if (in.results[3] % 2 == 0) {
            b->unk04 = a->unk04;
            b->unk08 = a->unk08;
        }
        arg = Word(b);
        break;
    }
    case kNewSession:
        At(object, 4) = in.hasSession ? Word(base + kOtherAt) : 0;
        At(base + kOtherAt, 0) = vtable;
        break;
    default:
        break;
    }
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(block != nullptr ? block : base));
        const auto r0 = [](CGameData*, std::uint32_t, const std::uint32_t*) { return g_results[0]; };
        stubs.Install<1, kCLMGenericConstruct>(r0);
        stubs.Install<0, kHelperThreadDestroy>(r0);
        stubs.Install<0, kMember44Destroy>(r0);
        stubs.Install<0, kThreadDestroy>(r0);
        stubs.Install<1, kLockConstruct>(r0);
        stubs.Install<0, kLockDestroy>([](CGameData*, std::uint32_t, const std::uint32_t*) { return g_results[1]; });
        stubs.Install<0, kIsConnectionLost>([](CGameData*, std::uint32_t, const std::uint32_t*) {
            return g_results[2] % 3 == 0 ? g_results[2] | 1 : g_results[2] & 0xFFFFFF00u;
        });
        stubs.Install<2, kConnectionSend>(r0);
        stubs.Install<2, kAddressConstruct>(r0);
        stubs.Install<2, kVectorInsertAt>(r0);
        stubs.Install<0, kSessionConstruct>([](CGameData* world, std::uint32_t self, const std::uint32_t*) {
            // The constructor returns this (self is ECX minus the world), or, here, 0 now and then.
            return g_results[1] % 4 == 0 ? 0u : self + Word(world);
        });
        stubs.Install<1, kSessionSetVector60>(r0);
        // fastcall (text, file) + line: one stack slot; the stub returns
        // (the real one throws); ECX (a text address) left out below.
        stubs.Install<1, kThrowOutOfMemory>(r0);
        if (op == kServerList || op == kPlayer || op == kNewSession) {
            run.eax = reinterpret_cast<Obj0Fn>(fn)(self, nullptr);  // no stack arguments
        } else {
            run.eax = reinterpret_cast<Obj1Fn>(fn)(self, nullptr, arg);
        }
        run.calls = stubs.Take();
    }
    g_log = nullptr;
    for (auto& call : run.calls) {
        if (call.callee == kLockConstruct || call.callee == kLockDestroy) {
            call.self = 0;  // a stack local
        }
        if (call.callee == kSessionSetVector60 || call.callee == kSessionConstruct) {
            call.self = 0;  // the new session's block (operator new): compared by its bytes
            call.args[0] = Relative(call.args[0]);
        }
        if (call.callee == kThrowOutOfMemory) {
            call.self = 0;  // "lpSession" (a global): not relative to the world
        }
    }
    if (op == kNewSession) {
        const std::uint32_t session = At(object, 4);
        if (session != 0 && session - Word(base) >= kWorldBytes) {
            msvc6::GameOperatorDelete(Pointer(session));  // the stub constructor left it uninitialized
            At(object, 4) = 1;
        }
    }
    if (op == kHelperDelete) {
        if ((in.flags & kDeleteFlag) == 0) {
            run.block.assign(block, block + 0x100);
            msvc6::GameOperatorDelete(block);
        }
        run.eax = run.eax == Word(block) ? 0x20000000 : run.eax;
    } else {
        run.eax = Relative(run.eax);
    }
    std::memset(base + kVtableAt, 0, 0x20);
    if (op == kInsert9c) {
        At(object, kGroupVector9c) = 0;
    }
    if (op == kNewSession) {
        At(base + kOtherAt, 0) = 0;
    }
    if (op == kSendLocked) {
        At(object, 0x54) = 0;  // absolute (set above)
    }
    if (op == kChatEqual) {
        reinterpret_cast<lobby::ChatMessage*>(object)->text.ptr = nullptr;  // absolute (set above)
        reinterpret_cast<lobby::ChatMessage*>(base + kOtherAt)->text.ptr = nullptr;
    }
    if (op == kPlayer) {
        object[0xc] = 0;  // the allocator bytes (see the header)
        object[0x1c] = 0;
    }
    return run;
}

struct Op {
    const char* name;
    void* original;
    void* ours;
};

void Compare(test::Context& ctx, const Op* ops, int cases, int onlyOp = -1) {
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        const int drawn = static_cast<int>(rng.Below(kOps));
        const int op = onlyOp >= 0 ? onlyOp : drawn;
        Inputs in{};
        in.arg = rng.Next32();
        in.flags = rng.Next32();
        in.hasSession = rng.Chance(2, 3);
        for (auto& r : in.results) {
            r = rng.Next32();
        }
        if (rng.Chance(1, 3)) {
            std::memset(start.data() + kObjectAt + kGroupVector9cCount, 0, 4);
        }
        const Run a = RunOne(ops[op].original, op, start, in);
        const Run b = RunOne(ops[op].ours, op, start, in);
        bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT(a.log == b.log);
        same &= S3RE_EXPECT(a.world == b.world);
        same &= S3RE_EXPECT(a.block == b.block);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  %s case %d", ops[op].name, n);
            return;
        }
    }
}

#define S3RE_OP(fn) {#fn, reinterpret_cast<void*>(Original_##fn), reinterpret_cast<void*>(&fn)}

// Wrong: the texts compared without the length check.
std::uint32_t __fastcall WrongChatEqual(void* self, void* /*edx*/, std::uint32_t other) {
    const auto* const a = static_cast<const lobby::ChatMessage*>(self);
    const auto* const b = static_cast<const lobby::ChatMessage*>(Pointer(other));
    if (a->unk04 != b->unk04 || a->unk08 != b->unk08) {
        return 0;
    }
    const char* const bText = b->text.ptr != nullptr ? b->text.ptr : g_stringNullBuffer.get();
    const std::uint32_t n = a->text.len < b->text.len ? a->text.len : b->text.len;
    return n == 0 || std::memcmp(a->text.ptr, bText, n) == 0 ? 1 : 0;
}

}  // namespace

S3RE_TEST(LobbyClientObjects_MatchOriginal) {
    const Op ops[kOps] = {S3RE_OP(Lobby_CLMGetLobbyServerList_Construct),
                          S3RE_OP(LobbyClient_CHelperThread_DeletingDestructor),
                          S3RE_OP(LobbyClient_CLobbySession_SendLocked),
                          S3RE_OP(LobbyClient_CPlayer_Construct),
                          S3RE_OP(LobbyClient_CPlayer_ConstructWithId),
                          S3RE_OP(LobbyClient_CGroup_InsertVector9c),
                          S3RE_OP(LobbyClient_CChatMessage_Equal),
                          S3RE_OP(LobbyClient_CLobbyClient_NewSession)};
    Compare(ctx, ops, 4000);
}

S3RE_TEST(LobbyClientObjects_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Op ops[kOps] = {};
    ops[kChatEqual] = {"WrongChatEqual", reinterpret_cast<void*>(Original_LobbyClient_CChatMessage_Equal),
                       reinterpret_cast<void*>(&WrongChatEqual)};
    Compare(probe, ops, 400, kChatEqual);
    S3RE_EXPECT(probe.failures() > 0);
}

#undef S3RE_OP
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

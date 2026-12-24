// Small constructors, initializers and clean-up members of the framework,
// network and lobby classes (batch 26). All are thiscall (ECX = the object)
// unless noted; names are ours where the RTTI has none.
//
// DirectX_CPlayerIndex_ConstructFromId (0x005bd200): (a, b) +0 = a, +4 = b; EAX =
//   this. ret 8. DirectX\netsession.cpp (probably a pair/key constructor).
// LobbyClient_CStatusMessage_ConstructEmpty (0x005dc810): () +0, +4, +8 = 0; EAX =
//   this. Dirk\lobbyclient.cpp (probably an empty vector/list header).
// Lobby::priv::CPlayerIndex::CPlayerIndex (0x006065f0): (a) +4 = a, +8 = 0,
//   vtable 0x65d5ec; EAX = this. ret 4.
// Lobby::CMemoryBlock::CMemoryBlock (0x00600e00): () +4, +8, +0xc = 0,
//   vtable 0x65d4f4; EAX = this.
// Lobby_CGamePlayerStatus_Construct (0x005ec1e0): () +0..+0x14 = 0; EAX = this.
// Credits_TextStyle_Construct (0x005a0960): () +0x10, +0x14, +4 = 0, +0 =
//   0x69fff0 (the face "Times New Roman"), +8 = 0xc, +0xc = 0xff; EAX = this. Credits\cpp_exo_text.cpp.
// Win32::CFile::CFile (0x006195c0): () CWin32Handle(0, 0), vtable
//   0x65d9b8; EAX = this.
// DirectX_CRunningSession_ConstructEmpty (0x005bb040): () byte +0x50 = the top byte of
//   ECX (the original stores an uninitialized local that shares its stack
//   slot with the saved ECX: an empty allocator object), +0x54, +0x58,
//   +0x5c = 0, +0 = 0; EAX = this.
// Lobby_CImageDescription_Construct (0x005ebfb0): () +0, +4 = 0, byte +8 = the top byte of
//   ECX (same allocator leftover), +0xc, +0x10, +0x14 = 0; EAX = this.
// Lobby_FreeBlock_601250 (0x00601250): () operator delete(+4), then +4,
//   +0xc, +8 = 0; EAX = 0. Dirk\protocol.cpp.
// DirectX::CPlayer::vf01 (0x005c0ef0), our DirectX_CPlayer_Clear: () +4,
//   +8 = 0; the strings at +0x1c and +0xc are assigned "" (0x7a7868) with
//   0x413d70; EAX = the last assign's result (this + 0xc).
// Win32::CWin32Handle::vf01 (0x0060bf20), our Win32_CWin32Handle_Close: ()
//   if the handle +4 is not 0 and +8 == 1 (the object owns it), CloseHandle
//   (import 0x655180); then +4 = +8 = 0. EAX = CloseHandle's result if it
//   was called, else the handle that was read.
// Win32::CThread::CThread (0x0060df70): (a, b) CWin32Waitable(0, 0), +0x14 = 0,
//   +0x1c = a, +0x18 = 1, +0x20 = b, +0x24 = 0, vtables +0 = 0x65d710 and
//   +4 = 0x65d704; EAX = this. ret 8.

#include "game/framework/framework_layout.h"
#include "game/net/protocol_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "game/framework/running_session.h"
#include "game/call.h"
#include "game/framework/netsession_layout.h"
#include "game/framework/thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "msvc6/virtual_class.h"
#include "watcom/error_hook.h"
#include "watcom/vector_lifetime.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/wstring.h"
#include "msvc6/leftover_register.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void NoOp();  // ai/ai_constant_slots.cpp

// win32_classes.cpp
s3re::game::framework::CWin32Handle* __fastcall Win32_CWin32Handle_Construct(s3re::game::framework::CWin32Handle* self, void* edx, void* handle, std::uint32_t b);
s3re::game::framework::CWin32Waitable* __fastcall Win32_CWin32Waitable_Construct(s3re::game::framework::CWin32Waitable* self, void* edx, void* handle, std::uint32_t b);

namespace {

using framework::CPlayer;
using lobby_protocol::PlayerIndex;
using framework::CMemoryBlock;
using framework::CThread;
using framework::CWin32Handle;
using framework::CRunningSession;

template <typename T>
T* As(void* self) {
    return static_cast<T*>(self);
}

#pragma pack(push, 1)
// The credits screen's text record (0x5a0960).
struct CreditsTextStyle {
    const char* font;    // +0x00 probably a default font or palette (an address in .data)
    std::uint32_t unk04;   // +0x04
    std::uint32_t size;    // +0x08 probably the size (12)
    std::uint32_t colour;  // +0x0c probably the colour (255)
    std::uint32_t unk10;   // +0x10
    std::uint32_t unk14;   // +0x14
};
static_assert(sizeof(void*) != 4 || offsetof(CreditsTextStyle, unk14) == 0x14);

// The network helper record destroyed by 0x49ec80 (members only).
struct NetHelpRecord {
    std::uint8_t unk00[0x18];
    msvc6::String text18;        // +0x18
    msvc6::WString wide28;       // +0x28
    msvc6::ObjectBytes<watcom::WCValOrderedVector<unsigned short>> vector38;  // +0x38
    std::uint8_t unk54[0xbc - 0x54];
    msvc6::String textBc;        // +0xbc
};
static_assert(offsetof(NetHelpRecord, text18) == 0x18);
static_assert(sizeof(void*) != 4 || offsetof(NetHelpRecord, wide28) == 0x28);
static_assert(sizeof(void*) != 4 || offsetof(NetHelpRecord, vector38) == 0x38);
static_assert(sizeof(void*) != 4 || offsetof(NetHelpRecord, textBc) == 0xbc);
#pragma pack(pop)

}  // namespace

using ObjFn = std::uint32_t(__fastcall*)(void* self, void* edx);
::s3re::game::framework::SessionPlayerIndex* __fastcall DirectX_CPlayerIndex_ConstructFromId(::s3re::game::framework::SessionPlayerIndex* self, void* edx, std::uint32_t id,
        ::s3re::game::framework::CPlayer* player);
::s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_ConstructEmpty(::s3re::game::lobby::StatusMessage* self, void* edx);
s3re::game::lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_Construct(s3re::game::lobby_protocol::PlayerIndex* self, void* edx, s3re::game::lobby::SocketAddress* a);
s3re::game::framework::CMemoryBlock* __fastcall Lobby_CMemoryBlock_Construct(s3re::game::framework::CMemoryBlock* self, void* edx);
std::uint32_t* __fastcall Lobby_CGamePlayerStatus_Construct(std::uint32_t* self, void* edx);
credits::TextStyle* __fastcall Credits_TextStyle_Construct(s3re::game::credits::TextStyle* self, void* edx);
s3re::game::framework::CFile* __fastcall Win32_CFile_Construct(s3re::game::framework::CFile* self, void* edx);
s3re::game::framework::CRunningSession* __fastcall DirectX_CRunningSession_ConstructEmpty(s3re::game::framework::CRunningSession* self, void* edx);
::s3re::game::lobby::ImageDescription* __fastcall Lobby_CImageDescription_Construct(::s3re::game::lobby::ImageDescription* self, void* edx);
void __fastcall Lobby_FreeBlock_601250(s3re::game::framework::CMemoryBlock* self, void* edx);
std::uint32_t __fastcall DirectX_CPlayer_Clear(framework::CPlayer* self, void* edx);
std::uint32_t __fastcall Win32_CWin32Handle_Close(framework::CWin32Handle* self, void* edx);
s3re::game::framework::CThread* __fastcall Win32_CThread_Construct(s3re::game::framework::CThread* self, void* edx, std::uint32_t a, std::uint32_t b);

using Obj2Fn = decltype(&DirectX_CPlayerIndex_ConstructFromId);
S3RE_HOOK(0x005bd200, DirectX_CPlayerIndex_ConstructFromId, Obj2Fn, Original_DirectX_CPlayerIndex_ConstructFromId,
          DirectX_CPlayerIndex_ConstructFromId);

// Purpose: Constructor of a network session's table entry: a player's id
// and the player (DirectX::CGameNetSession::CPlayerIndex; CAcknowledgeType's is folded with it).
::s3re::game::framework::SessionPlayerIndex* __fastcall DirectX_CPlayerIndex_ConstructFromId(::s3re::game::framework::SessionPlayerIndex* self, void* /*edx*/, std::uint32_t id,
        ::s3re::game::framework::CPlayer* player) {
    self->id = id;
    self->player = player;
    return self;
}

S3RE_HOOK(0x005dc810, LobbyClient_CStatusMessage_ConstructEmpty, decltype(&LobbyClient_CStatusMessage_ConstructEmpty), Original_LobbyClient_CStatusMessage_ConstructEmpty,
          LobbyClient_CStatusMessage_ConstructEmpty);

// Purpose: Constructor of an empty lobby status message
// (LobbyClient::CStatusMessage).
::s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_ConstructEmpty(::s3re::game::lobby::StatusMessage* self, void* /*edx*/) {
    self->kind = 0;
    self->value = 0;
    self->id = 0;
    return self;
}

S3RE_HOOK(0x006065f0, Lobby_CPlayerIndex_Construct, decltype(&Lobby_CPlayerIndex_Construct), Original_Lobby_CPlayerIndex_Construct,
          Lobby_CPlayerIndex_Construct);

// Purpose: Constructor of the online lobby's player index (a player number
// with one more field).
s3re::game::lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_Construct(s3re::game::lobby_protocol::PlayerIndex* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key) {
    return ::new (self) PlayerIndex(key);
}

lobby_protocol::PlayerIndex::PlayerIndex(lobby::SocketAddress* key_) {
    S3RE_ORIGINAL_VTABLE(this, kCPlayerIndex);
    key = key_;
    protocol = nullptr;
}

S3RE_HOOK(0x00600e00, Lobby_CMemoryBlock_Construct, decltype(&Lobby_CMemoryBlock_Construct), Original_Lobby_CMemoryBlock_Construct,
          Lobby_CMemoryBlock_Construct);

// Purpose: Constructor of an empty memory block of the online lobby code.
s3re::game::framework::CMemoryBlock* __fastcall Lobby_CMemoryBlock_Construct(CMemoryBlock* block, void* /*edx*/) {
    return ::new (block) CMemoryBlock();
}

framework::CMemoryBlock::CMemoryBlock() {
    S3RE_ORIGINAL_VTABLE(this, kCMemoryBlock);
    data = nullptr;
    reserved = 0;
    used = 0;
}

S3RE_HOOK(0x005ec1e0, Lobby_CGamePlayerStatus_Construct, decltype(&Lobby_CGamePlayerStatus_Construct), Original_Lobby_CGamePlayerStatus_Construct,
          Lobby_CGamePlayerStatus_Construct);

// Purpose: Constructor of an empty Lobby::CGamePlayerStatus (six numbers;
// also a server's statistics).
std::uint32_t* __fastcall Lobby_CGamePlayerStatus_Construct(std::uint32_t* self, void* /*edx*/) {
    for (std::size_t k = 0; k < 6; ++k) {
        self[k] = 0;
    }
    return self;
}

S3RE_HOOK(0x005a0960, Credits_TextStyle_Construct, decltype(&Credits_TextStyle_Construct), Original_Credits_TextStyle_Construct, Credits_TextStyle_Construct);

// Purpose: Sets up a text record of the credits screen with its defaults
// (face "Times New Roman", height 12, colour 255).
credits::TextStyle* __fastcall Credits_TextStyle_Construct(s3re::game::credits::TextStyle* self, void* /*edx*/) {
    CreditsTextStyle* const style = As<CreditsTextStyle>(self);
    style->unk10 = 0;
    style->unk14 = 0;
    style->font = texts::kTimesNewRoman.c_str();
    style->unk04 = 0;
    style->size = 12;
    style->colour = 255;
    return self;
}

S3RE_HOOK(0x006195c0, Win32_CFile_Construct, decltype(&Win32_CFile_Construct), Original_Win32_CFile_Construct, Win32_CFile_Construct);

// Purpose: Constructor of the framework's file object (a Windows handle
// wrapper without a file yet).
s3re::game::framework::CFile* __fastcall Win32_CFile_Construct(framework::CFile* self, void* /*edx*/) {
    return ::new (self) framework::CFile();
}

framework::CFile::CFile() : CWin32Handle(nullptr, 0) {
    S3RE_ORIGINAL_VTABLE(this, kCFile);
}

S3RE_HOOK(0x005bb040, DirectX_CRunningSession_ConstructEmpty, decltype(&DirectX_CRunningSession_ConstructEmpty), Original_DirectX_CRunningSession_ConstructEmpty, DirectX_CRunningSession_ConstructEmpty);

// Purpose: Empties a network-session record (probably the constructor of a
// container with an allocator byte at +0x50).
s3re::game::framework::CRunningSession* __fastcall DirectX_CRunningSession_ConstructEmpty(CRunningSession* session, void* /*edx*/) {
    session->name.allocator = msvc6::AllocatorByteFrom(session, msvc6::LeftoverByte::High);
    session->name.ptr = nullptr;
    session->name.len = 0;
    session->name.res = 0;
    session->desc.size = 0;
    return session;
}

S3RE_HOOK(0x005ebfb0, Lobby_CImageDescription_Construct, decltype(&Lobby_CImageDescription_Construct), Original_Lobby_CImageDescription_Construct, Lobby_CImageDescription_Construct);

// Purpose: Constructor of an empty Lobby::CImageDescription.
::s3re::game::lobby::ImageDescription* __fastcall Lobby_CImageDescription_Construct(::s3re::game::lobby::ImageDescription* self, void* /*edx*/) {
    self->id = 0;
    self->second = 0;
    self->name.allocator = msvc6::AllocatorByteFrom(self, msvc6::LeftoverByte::High);
    self->name.ptr = nullptr;
    self->name.len = 0;
    self->name.res = 0;
    return self;
}

S3RE_HOOK(0x00601250, Lobby_FreeBlock_601250,decltype(&Lobby_FreeBlock_601250), Original_Lobby_FreeBlock_601250, Lobby_FreeBlock_601250);

// Purpose: Frees the buffer of a lobby memory block and empties it.
void __fastcall Lobby_FreeBlock_601250(CMemoryBlock* block, void* /*edx*/) {
    msvc6::GameOperatorDelete(block->data);
    block->data = nullptr;
    block->used = 0;
    block->reserved = 0;
}

S3RE_HOOK(0x005c0ef0, DirectX_CPlayer_Clear, decltype(&DirectX_CPlayer_Clear), Original_DirectX_CPlayer_Clear, DirectX_CPlayer_Clear);

// EAX: the first name's address, as the assignment leaves it (no caller
// reads it).
std::uint32_t framework::CPlayer::Clear() {
    directPlay = nullptr;
    id = 0;
    const char* empty = texts::kEmpty;
    msvc6::String_AssignTextOrEmpty(&name1c, nullptr, empty);
    return msvc6::PointerLeftover(msvc6::String_AssignTextOrEmpty(&name0c, nullptr, empty));
}

// Purpose: Resets a network player record: two ids to 0 and both names
// (probably player and computer name) to the empty string.
std::uint32_t __fastcall DirectX_CPlayer_Clear(framework::CPlayer* self, void* /*edx*/) {
    return self->CPlayer::Clear();
}

S3RE_HOOK(0x0060bf20, Win32_CWin32Handle_Close, decltype(&Win32_CWin32Handle_Close), Original_Win32_CWin32Handle_Close, Win32_CWin32Handle_Close);

// Purpose: Closes the Windows handle a framework object owns (events,
// threads, files) and forgets it.
std::uint32_t __fastcall Win32_CWin32Handle_Close(framework::CWin32Handle* self, void* /*edx*/) {
    return self->CWin32Handle::Close();
}

std::uint32_t framework::CWin32Handle::Close() {
    // EAX: the handle itself when nothing is closed, else CloseHandle's result.
    std::uint32_t result = msvc6::PointerLeftover(handle);
    if (handle != nullptr && owned == 1) {
        result = static_cast<std::uint32_t>(g_importCloseHandle.get()(handle));
    }
    handle = nullptr;
    owned = 0;
    return result;
}

S3RE_HOOK(0x0060df70, Win32_CThread_Construct, decltype(&Win32_CThread_Construct), Original_Win32_CThread_Construct, Win32_CThread_Construct);

// Purpose: Constructor of the framework's thread class (the base of the
// game's logic, draw and network threads); the thread itself is started
// later.
s3re::game::framework::CThread* __fastcall Win32_CThread_Construct(CThread* thread, void* /*edx*/, std::uint32_t a, std::uint32_t b) {
    return ::new (thread) CThread(a, b);
}

framework::CThread::CThread(std::uint32_t a, std::uint32_t b, msvc6::FromMostDerived)
    : CWin32Waitable(nullptr, 0), threadId(0), state(1), unk1c(a), unk20(b), unk24(0) {
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(handlePart, kCThread_sub4);
    S3RE_ORIGINAL_VTABLE(this, kCThread);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Each case: two identical random buffers with the object in the middle; the
// original runs on one, ours on the other; EAX (relative to the object when
// it points into the buffer) and every byte must match. The functions that
// free memory get fresh blocks from the game's heap (both sides). The CPlayer
// strings are set up as the empty strings or fresh heap strings.

namespace {

using Call2Fn = std::uint32_t(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t);
struct FrameworkFunctions {
    Call2Fn setPair;
    ObjFn zero3;
    decltype(&Lobby_CPlayerIndex_Construct) playerIndex;
    ObjFn memoryBlock;
    ObjFn zero6;
    ObjFn credits;
    ObjFn file;
    ObjFn netInit;
    ObjFn lobbyInit;
    ObjFn freeBlock;
    ObjFn playerClear;
    ObjFn close;
    Call2Fn thread;
};

FrameworkFunctions OriginalFramework() {
    return {test::AnyFunction(Original_DirectX_CPlayerIndex_ConstructFromId),
            test::AnyFunction(Original_LobbyClient_CStatusMessage_ConstructEmpty), Original_Lobby_CPlayerIndex_Construct,
            test::AnyFunction(Original_Lobby_CMemoryBlock_Construct), test::AnyFunction(Original_Lobby_CGamePlayerStatus_Construct),
            test::AnyFunction(Original_Credits_TextStyle_Construct), test::AnyFunction(Original_Win32_CFile_Construct),
            test::AnyFunction(Original_DirectX_CRunningSession_ConstructEmpty), test::AnyFunction(Original_Lobby_CImageDescription_Construct),
            test::AnyFunction(Original_Lobby_FreeBlock_601250), reinterpret_cast<ObjFn>(Original_DirectX_CPlayer_Clear),
            reinterpret_cast<ObjFn>(Original_Win32_CWin32Handle_Close), test::AnyFunction(Original_Win32_CThread_Construct)};
}

FrameworkFunctions OurFramework() {
    return {test::AnyFunction(&DirectX_CPlayerIndex_ConstructFromId), test::AnyFunction(&LobbyClient_CStatusMessage_ConstructEmpty),
            &Lobby_CPlayerIndex_Construct, test::AnyFunction(&Lobby_CMemoryBlock_Construct), test::AnyFunction(&Lobby_CGamePlayerStatus_Construct),
            test::AnyFunction(&Credits_TextStyle_Construct), test::AnyFunction(&Win32_CFile_Construct), test::AnyFunction(&DirectX_CRunningSession_ConstructEmpty), test::AnyFunction(&Lobby_CImageDescription_Construct),
            test::AnyFunction(&Lobby_FreeBlock_601250), reinterpret_cast<ObjFn>(&DirectX_CPlayer_Clear), reinterpret_cast<ObjFn>(&Win32_CWin32Handle_Close),
            test::AnyFunction(&Win32_CThread_Construct)};
}

constexpr int kOps = 14;
constexpr std::size_t kGuard = 16;
constexpr std::size_t kObject = 0x60;

// Prepares op-specific object contents (identical for both sides apart
// from the heap blocks, which are fresh per side).
void Prepare(int op, std::uint8_t* object, test::Rng& rng, std::uint32_t mode) {
    switch (op) {
        case 10:
            As<CMemoryBlock>(object)->data =
                (mode & 1) != 0 ? nullptr : static_cast<std::uint8_t*>(msvc6::GameOperatorNew(8 + (mode & 0x30)));
            break;
        case 11: {
            // Both strings: empty (null), or a fresh unshared buffer with text.
            CPlayer* const player = As<CPlayer>(object);
            for (msvc6::String* const string : {&player->name0c, &player->name1c}) {
                auto& s = *string;
                if ((mode & (string == &player->name0c ? 1u : 2u)) != 0) {
                    s.ptr = nullptr;
                    s.len = 0;
                    s.res = 0;
                } else {
                    const std::uint32_t length = rng.Below(40);
                    auto* block = static_cast<char*>(msvc6::GameOperatorNew(length + 2));
                    block[0] = 0;
                    for (std::uint32_t k = 0; k < length; ++k) {
                        block[1 + k] = static_cast<char>('a' + k % 26);
                    }
                    block[1 + length] = 0;
                    s.ptr = block + 1;
                    s.len = length;
                    s.res = length;
                }
            }
            break;
        }
        case 12:
            if ((mode & 3) == 0) {
                As<CWin32Handle>(object)->handle = 0;
            }
            if ((mode & 4) != 0) {
                As<CWin32Handle>(object)->owned = 1;
            }
            break;
        default:
            break;
    }
}

std::uint32_t Run(const FrameworkFunctions& f, int op, std::uint8_t* object, const std::uint32_t* args) {
    switch (op) {
        case 1: return f.setPair(object, nullptr, args[0], args[1]);
        case 2: return f.zero3(object, nullptr);
        case 3: return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
            f.playerIndex(reinterpret_cast<lobby_protocol::PlayerIndex*>(object), nullptr, test::AnyPointer(args[0]))));
        case 4: return f.memoryBlock(object, nullptr);
        case 5: return f.zero6(object, nullptr);
        case 6: return f.credits(object, nullptr);
        case 7: return f.file(object, nullptr);
        case 8: return f.netInit(object, nullptr);
        case 9: return f.lobbyInit(object, nullptr);
        case 10: return f.freeBlock(object, nullptr);
        case 11: return f.playerClear(object, nullptr);
        case 12: return f.close(object, nullptr);
        default: return f.thread(object, nullptr, args[0], args[1]);
    }
}

std::uint32_t Relative(std::uint32_t value, const std::uint8_t* object) {
    const auto base = reinterpret_cast<std::uint32_t>(object);
    return value - base < kObject ? value - base : value;
}

void CompareFramework(test::Context& ctx, const FrameworkFunctions& candidate, int cases) {
    const FrameworkFunctions original = OriginalFramework();
    std::vector<std::uint8_t> a(kGuard * 2 + kObject), b(a.size());
    for (int i = 0; i < cases; ++i) {
        // (Op 0, ~CExecuteType, moved to net/net_help_types.cpp.)
        const int op = 1 + static_cast<int>(ctx.rng().Below(kOps - 1));
        const std::uint32_t mode = ctx.rng().Next32();
        std::uint32_t args[2] = {ctx.rng().Next32(), ctx.rng().Next32()};
        ctx.rng().Fill(a.data(), a.size());
        b = a;
        std::uint8_t* objectA = a.data() + kGuard;
        std::uint8_t* objectB = b.data() + kGuard;
        HANDLE handles[2] = {nullptr, nullptr};
        test::Rng rngA = ctx.rng();
        test::Rng rngB = ctx.rng();
        Prepare(op, objectA, rngA, mode);
        Prepare(op, objectB, rngB, mode);
        if (op == 12 && (mode & 3) != 0) {
            // Real handles, so CloseHandle succeeds (and the leftover ones
            // are closed below when the object doesn't own them).
            handles[0] = CreateEventA(nullptr, FALSE, FALSE, nullptr);
            handles[1] = CreateEventA(nullptr, FALSE, FALSE, nullptr);
            As<CWin32Handle>(objectA)->handle = handles[0];
            As<CWin32Handle>(objectB)->handle = handles[1];
        }
        std::uint32_t ra = Run(original, op, objectA, args);
        std::uint32_t rb = Run(candidate, op, objectB, args);
        if (op == 12 && handles[0] != nullptr) {
            const bool owned = (mode & 4) != 0;
            if (!owned) {
                CloseHandle(handles[0]);
                CloseHandle(handles[1]);
                ra = ra == reinterpret_cast<std::uint32_t>(handles[0]) ? 0x4a4a : ra;
                rb = rb == reinterpret_cast<std::uint32_t>(handles[1]) ? 0x4a4a : rb;
            }
        }
        if (op == 10) {
            ra = rb = 0;
        }
        bool same = S3RE_EXPECT_EQ(Relative(ra, objectA), Relative(rb, objectB));
        same &= S3RE_EXPECT_MEM_EQ(a.data(), b.data(), a.size());
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, op %d, mode %08x", i, op, mode);
            return;
        }
    }
}

framework::CThread* __fastcall WrongThread(CThread* self, void* edx, std::uint32_t a, std::uint32_t b) {
    framework::CThread* const r = Win32_CThread_Construct(self, edx, a, b);
    self->state = 0;  // wrong: not marked as "1"
    return r;
}

framework::CRunningSession* __fastcall WrongNetInit(CRunningSession* self, void* edx) {
    framework::CRunningSession* const r = DirectX_CRunningSession_ConstructEmpty(self, edx);
    self->name.allocator = static_cast<std::uint8_t>(msvc6::AllocatorByteFrom(self, msvc6::LeftoverByte::High) ^
                                                     0x5a);  // wrong: not the top byte of ECX
    return r;
}

}  // namespace

S3RE_TEST(FrameworkHelpers_MatchOriginal) {
    CompareFramework(ctx, OurFramework(), 20000);
}

S3RE_TEST(FrameworkHelpers_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 2; ++k) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        FrameworkFunctions wrong = OurFramework();
        if (k == 0) {
            wrong.thread = test::AnyFunction(&WrongThread);
        } else {
            wrong.netInit = test::AnyFunction(&WrongNetInit);
        }
        CompareFramework(probe, wrong, 3000);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

// ---------------------------------------------------------------------------
// DirkPlayer_Destruct (0x0049ec80)
// ---------------------------------------------------------------------------
//
// () thiscall, the DirkPlayer destructor (game_settings_layout.h;
// members only, no vtable of its own; Dirk\
// nethelp.cpp, 26 callers): in this order
//   - ~string of +0xbc (inlined: erase(), then _Tidy(true));
//   - a Watcom vector at +0x38: vtable 0x657404; if its buffer +0x40 is not
//     null, NoOp 0x59f200 (the inlined element clean-up of a trivial type)
//     and operator delete(buffer); then the base vtable 0x655438 (WCExcept);
//   - a string of 16-bit characters at +0x28 (ptr +0x2c): its buffer's
//     count byte (the byte before the text) is decremented, or the block
//     (text - 2) is freed when the count is 0 or 0xff; +0x2c..+0x34 = 0;
//   - ~string of +0x18 (inlined the same way).
// EAX is not used by callers.

void __fastcall DirkPlayer_Destruct(s3re::game::DirkPlayer* self, void* edx);

namespace {

}  // namespace

using DestroyMembersFn = decltype(&DirkPlayer_Destruct);
S3RE_HOOK(0x0049ec80, DirkPlayer_Destruct, DestroyMembersFn, Original_DirkPlayer_Destruct,
          DirkPlayer_Destruct);

// Purpose: Destructor of a network helper record with three texts and a
// list (probably a message or session description of the network code).
void __fastcall DirkPlayer_Destruct(s3re::game::DirkPlayer* self, void* /*edx*/) {
    NetHelpRecord* const record = As<NetHelpRecord>(self);
    msvc6::String_Destroy(&record->textBc, nullptr);
    watcom::DestroyInPlace(record->vector38.get());
    msvc6::WString& wide = record->wide28;
    if (wide.ptr != nullptr) {
        std::uint8_t& count = wide.ReferenceCount();
        if (count != 0 && count != 0xff) {
            --count;
        } else {
            msvc6::GameOperatorDelete(wide.Block());
        }
    }
    record->wide28.ptr = nullptr;
    record->wide28.len = 0;
    record->wide28.res = 0;
    msvc6::String_Destroy(&record->text18, nullptr);
}

#if S3RE_WITH_TESTS
namespace {

constexpr std::size_t kNetObject = 0xd0;

struct NetBuffers {
    char* narrow[2] = {};   // buffers of the strings at +0xbc / +0x18 (text pointers)
    std::uint8_t* wide = nullptr;
};

// Sets up one side's object: strings with a fresh buffer (count from
// `counts`), or none; the vector buffer; the wide string buffer.
NetBuffers PrepareNet(std::uint8_t* object, std::uint32_t mode, const std::uint8_t* counts, std::uint32_t length) {
    NetBuffers buffers;
    NetHelpRecord* const record = As<NetHelpRecord>(object);
    msvc6::String* const strings[2] = {&record->textBc, &record->text18};
    for (int k = 0; k < 2; ++k) {
        auto& s = *strings[k];
        if ((mode >> k) & 1) {
            s.ptr = nullptr;
            s.len = 0;
            s.res = 0;
            continue;
        }
        auto* block = static_cast<char*>(msvc6::GameOperatorNew(length + 2));
        block[0] = static_cast<char>(counts[k]);
        for (std::uint32_t c = 0; c < length; ++c) {
            block[1 + c] = static_cast<char>('a' + (c + k) % 26);
        }
        block[1 + length] = 0;
        s.ptr = block + 1;
        s.len = length;
        s.res = length;
        buffers.narrow[k] = s.ptr;
    }
    record->vector38->Plain()->data = ((mode >> 2) & 1) != 0 ? nullptr : msvc6::GameOperatorNew(24);
    if (((mode >> 3) & 1) != 0) {
        record->wide28.ptr = nullptr;
    } else {
        auto* block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(16));
        block[1] = counts[2];
        buffers.wide = block + 2;
        record->wide28.ptr = reinterpret_cast<std::uint16_t*>(buffers.wide);
    }
    return buffers;
}

void CompareSetupDestruct(test::Context& ctx, DestroyMembersFn candidate, int cases) {
    std::uint8_t a[kNetObject], b[kNetObject];
    static constexpr std::uint8_t kCounts[] = {0, 0, 1, 2, 0xfe, 0xff};
    for (int i = 0; i < cases; ++i) {
        const std::uint32_t mode = ctx.rng().Next32();
        const std::uint8_t counts[3] = {kCounts[ctx.rng().Below(6)], kCounts[ctx.rng().Below(6)],
                                        kCounts[ctx.rng().Below(6)]};
        const std::uint32_t length = ctx.rng().Below(40);
        ctx.rng().Fill(a, sizeof(a));
        std::memcpy(b, a, sizeof(b));
        const NetBuffers ba = PrepareNet(a, mode, counts, length);
        const NetBuffers bb = PrepareNet(b, mode, counts, length);
        Original_DirkPlayer_Destruct(reinterpret_cast<s3re::game::DirkPlayer*>(a), nullptr);
        candidate(reinterpret_cast<s3re::game::DirkPlayer*>(b), nullptr);
        bool same = true;
        // Count bytes of the buffers that survive (shared ones are only
        // released): the strings' buffers are freed or split away; compare
        // the counts where the original kept the block.
        for (int k = 0; k < 2; ++k) {
            const std::uint8_t count = counts[k];
            if (ba.narrow[k] != nullptr && count != 0 && count != 0xff) {
                same &= S3RE_EXPECT_EQ(static_cast<std::uint8_t>(ba.narrow[k][-1]),
                                       static_cast<std::uint8_t>(bb.narrow[k][-1]));
            }
        }
        if (ba.wide != nullptr && counts[2] != 0 && counts[2] != 0xff) {
            same &= S3RE_EXPECT_EQ(ba.wide[-1], bb.wide[-1]);
        }
        // The freed vector buffers differ.
        As<NetHelpRecord>(a)->vector38->data = As<NetHelpRecord>(b)->vector38->data = nullptr;
        same &= S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, mode %08x", i, mode);
            return;
        }
    }
}

void __fastcall WrongNetDestroy(s3re::game::DirkPlayer* self, void* edx) {
    DirkPlayer_Destruct(self, edx);
    As<NetHelpRecord>(self)->vector38->Plain()->vtable = 0;  // wrong: not the library base's vtable
}

}  // namespace

S3RE_TEST(DirkPlayer_Destruct_MatchOriginal) {
    CompareSetupDestruct(ctx, &DirkPlayer_Destruct, 5000);
}

S3RE_TEST(DirkPlayer_Destruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareSetupDestruct(probe, &WrongNetDestroy, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

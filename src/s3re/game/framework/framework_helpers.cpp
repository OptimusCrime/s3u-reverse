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

#include "game/ui/credits_text.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/threads.h"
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

}  // namespace

using ObjFn = std::uint32_t(__fastcall*)(void* self, void* edx);
::s3re::game::framework::SessionPlayerIndex* __fastcall DirectX_CPlayerIndex_ConstructFromId(::s3re::game::framework::SessionPlayerIndex* self, void* edx, std::uint32_t id,
        ::s3re::game::framework::CPlayer* player);
::s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_ConstructEmpty(::s3re::game::lobby::StatusMessage* self, void* edx);
s3re::game::lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_Construct(s3re::game::lobby_protocol::PlayerIndex* self, void* edx, s3re::game::lobby::SocketAddress* a);
s3re::game::framework::CMemoryBlock* __fastcall Lobby_CMemoryBlock_Construct(s3re::game::framework::CMemoryBlock* self, void* edx);
std::uint32_t* __fastcall Lobby_CGamePlayerStatus_Construct(std::uint32_t* numbers, void* edx);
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
std::uint32_t* __fastcall Lobby_CGamePlayerStatus_Construct(std::uint32_t* numbers, void* /*edx*/) {
    for (std::size_t k = 0; k < 6; ++k) {
        numbers[k] = 0;
    }
    return numbers;
}

S3RE_HOOK(0x005a0960, Credits_TextStyle_Construct, decltype(&Credits_TextStyle_Construct), Original_Credits_TextStyle_Construct, Credits_TextStyle_Construct);

// Purpose: Sets up a text record of the credits screen with its defaults
// (face "Times New Roman", height 12, colour 255).
credits::TextStyle* __fastcall Credits_TextStyle_Construct(s3re::game::credits::TextStyle* self, void* /*edx*/) {
    self->font = nullptr;
    self->next = nullptr;
    self->face = texts::kTimesNewRoman.c_str();
    self->flags = 0;
    self->height = 12;
    self->color = 255;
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
        result = static_cast<std::uint32_t>(CloseObject(handle));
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
    DirkPlayer* const record = self;
    msvc6::String_Destroy(&record->textBC, nullptr);
    watcom::DestroyVectorOf<watcom::WCValOrderedVector<unsigned short>>(&record->keys);
    msvc6::WString& wide = record->wtext28;
    if (wide.ptr != nullptr) {
        std::uint8_t& count = wide.ReferenceCount();
        if (count != 0 && count != 0xff) {
            --count;
        } else {
            msvc6::GameOperatorDelete(wide.Block());
        }
    }
    record->wtext28.ptr = nullptr;
    record->wtext28.len = 0;
    record->wtext28.res = 0;
    msvc6::String_Destroy(&record->text18, nullptr);
}

}  // namespace s3re::game

// LobbyClient::priv::CLobbySession's members that hand out a copy of one of
// its Watcom vectors (Dirk\lobbyclient.cpp; layout lobby::LobbySession in
// lobby_client_layout.h; lobbyclient-r17). thiscall with a hidden result
// pointer (ret 4, EAX = the result); names are ours.
//
// TakeChatMessages (0x005c6160): EBP frame. A local
// WCValOrderedVector<CChatMessage> (WCBareVectorBase ctor 0x458a60 with
// capacity 10, length 0, grow 5, vtable 0x657144); the session's critical
// section entered (0x60d670 on +0x4c); in a try block: the local assigned
// the chat messages (+0x154; the inlined operator=: unless the same object,
// bare_resize(0) 0x44e980 and, when that returned non-zero and the length
// is above 0, length = 0; then assign 0x44e480), then the messages'
// bare_resize(0) and their length = 0; catch(...) leaves the section and
// rethrows. The section left (0x60d680). The result built as a copy of the
// local (ctor 0x458a60 with capacity 0, length = grow = 0, vtable 0x657144,
// base_construct 0x44e750, grow = the local's, length = the local's when the
// result got a block, else 0); the local destroyed inline (vtable 0x657164;
// with a block: the error hook 0x59f200, slot 0 (0) of each of the `filled`
// (signed) 0x20-byte elements, operator delete).
// Unwinding (EH map 0x6838d8): the local by ~WCValOrderedVector 0x44cbe0;
// during base_construct the result's ~WCBareVectorBase 0x458d80 first;
// during the local's inline destruction the local's ~WCSkipNonTempBase
// 0x423a10 and then the finished result's 0x44cbe0.
//
// GetPrivateChats (0x005c9e20): the same shape for the private chats
// (+0x138): the local WCValOrderedVector<CPrivateChat> (ctor 0x5df8d0,
// vtable 0x657038) gets each chat i < the chats' length (re-read each
// round) by insert-at 0x5df950 (at the local's length; the element at the
// chats' block + base_index_check(i) 0x44db00 * 0x17c, the block read after
// the check); no lock. The result: ctor 0x5df8d0 (0), base_construct
// 0x44e680; the local destroyed inline (vtable 0x65704c, 0x17c-byte
// elements). Unwinding (EH map 0x684150): the local by 0x44cb20; during
// base_construct the result's 0x5dfd90 first; during the inline
// destruction 0x423a10 on the local, then 0x44cb20 on the result.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"
#include "watcom/except.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {
void NoOp();                                                               // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyChatMessageVector_CopyPart(VectorBase* self, void*, const VectorBase* from);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyPrivateChatVector_CopyPart(VectorBase* self, void*, const VectorBase* from);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_44cbe0(VectorBase* self, void*);  // watcom/vectors_lobby.cpp
std::uint32_t __fastcall ElementVectorDestructor_44cb20(VectorBase* self, void*);  // watcom/vectors_lobby.cpp
std::uint32_t __fastcall ElementVectorDestructor_458d80(VectorBase* self, void*);  // watcom/vectors_lobby.cpp
std::uint32_t __fastcall ElementVectorDestructor_5dfd90(VectorBase* self, void*);  // watcom/vectors_lobby.cpp
void __fastcall WCSkipNonTempBase_Destroy(::s3re::watcom::WCExcept* self, void*);  // watcom/list_iterators.cpp
std::uint32_t __fastcall LobbyChatMessageVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/lobby_record_vectors.cpp
void* __fastcall LobbyChatMessageVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                                       const s3re::watcom::VectorBase* from);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyPrivateChatVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                         std::uint32_t index);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall PrivateChatVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::uint32_t index,
                                                    const s3re::game::lobby::PrivateChat* value);  // watcom/lobby_vector_members.cpp
}  // namespace s3re::watcom

namespace s3re::game {

using lobby::LobbySession;

using SessionResultFn = watcom::VectorBase*(__fastcall*)(lobby::LobbySession* self, void* edx, watcom::VectorBase* result);

s3re::game::lobby::ChatMessageVector* __fastcall LobbyClient_CLobbySession_TakeChatMessages(lobby::LobbySession* self, void* edx, s3re::game::lobby::ChatMessageVector* result);
s3re::game::lobby::PrivateChatVector* __fastcall LobbyClient_CLobbySession_GetPrivateChats(lobby::LobbySession* self, void* edx, lobby::PrivateChatVector* result);

namespace {

constexpr std::uintptr_t kSectionEnter = 0x0060d670;  // Win32::CCriticalSection::Enter
constexpr std::uintptr_t kSectionLeave = 0x0060d680;  // Win32::CCriticalSection::Leave
constexpr std::uintptr_t kErrorHook = 0x0059f200;     // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kSkipBaseDestroy = 0x00423a10;  // WCSkipNonTempBase::~WCSkipNonTempBase

constexpr std::uintptr_t kChatResize = 0x0044e980;         // WCValVector<CChatMessage>::bare_resize
constexpr std::uintptr_t kChatAssign = 0x0044e480;         // WCValVector<CChatMessage>::assign
S3RE_CODE_CONSTANT std::uintptr_t kChatBaseConstruct = S3RE_CODE(0x0044e750, LobbyChatMessageVector_CopyPart);  // WCValVector<CChatMessage>::base_construct
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x0044cbe0, ElementVectorDestructor_44cbe0);        // ~WCValOrderedVector<CChatMessage>
S3RE_CODE_CONSTANT std::uintptr_t kChatBareDestroy = S3RE_CODE(0x00458d80, ElementVectorDestructor_458d80);    // ~WCBareVectorBase<CChatMessage>

constexpr std::uintptr_t kPrivateIndexCheck = 0x0044db00;     // base_index_check
constexpr std::uintptr_t kPrivateInsertAt = 0x005df950;       // WCValOrderedVector<CPrivateChat>::InsertAt
S3RE_CODE_CONSTANT std::uintptr_t kPrivateBaseConstruct = S3RE_CODE(0x0044e680, LobbyPrivateChatVector_CopyPart);  // WCValVector<CPrivateChat>::base_construct
S3RE_CODE_CONSTANT std::uintptr_t kPrivateDestroy = S3RE_CODE(0x0044cb20, ElementVectorDestructor_44cb20);        // ~WCValOrderedVector<CPrivateChat>
S3RE_CODE_CONSTANT std::uintptr_t kPrivateBareDestroy = S3RE_CODE(0x005dfd90, ElementVectorDestructor_5dfd90);    // ~WCBareVectorBase<CPrivateChat>

constexpr std::uint32_t kLocalCapacity = 10;
constexpr std::uint32_t kLocalGrow = 5;
constexpr std::uint32_t kChatMessageBytes = 0x20;
constexpr std::uint32_t kPrivateChatBytes = 0x17c;

// One element type's functions.
struct VectorKind {
    watcom::VectorBase* (*construct)(watcom::VectorBase* self, std::uint32_t capacity, std::uint32_t grow);  // WCValOrderedVector<T>
    std::uint32_t (*destroyInline)(watcom::VectorBase* self);  // its destructor, inlined in the original
    std::uint32_t(__fastcall* baseConstruct)(watcom::VectorBase* self, void*, const watcom::VectorBase* from);  // WCValVector<T>::base_construct
    std::uint32_t(__fastcall* destroy)(watcom::VectorBase* self, void*);      // ~WCValOrderedVector<T>
    std::uint32_t(__fastcall* bareDestroy)(watcom::VectorBase* self, void*);  // ~WCBareVectorBase<T>
};

VectorKind Chats() {
    return {&watcom::ConstructVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>, std::uint32_t, std::uint32_t>,
            &watcom::DestroyVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>,
            S3RE_CALL(kChatBaseConstruct, watcom::LobbyChatMessageVector_CopyPart),
            S3RE_CALL(kChatDestroy, watcom::ElementVectorDestructor_44cbe0),
            S3RE_CALL(kChatBareDestroy, watcom::ElementVectorDestructor_458d80)};
}
VectorKind PrivateChats() {
    return {&watcom::ConstructVectorOf<watcom::WCValOrderedVector<lobby::PrivateChat>, std::uint32_t, std::uint32_t>,
            &watcom::DestroyVectorOf<watcom::WCValOrderedVector<lobby::PrivateChat>>,
            S3RE_CALL(kPrivateBaseConstruct, watcom::LobbyPrivateChatVector_CopyPart),
            S3RE_CALL(kPrivateDestroy, watcom::ElementVectorDestructor_44cb20),
            S3RE_CALL(kPrivateBareDestroy, watcom::ElementVectorDestructor_5dfd90)};
}

// Where an exception would leave the function (the EH map's states).
enum class Stage { None, LocalBuilt, ResultBuilding, LocalDestroying };

// The returned copy of the local, then the local destroyed.
void BuildResult(const VectorKind& kind, watcom::VectorBase* local, watcom::VectorBase* result,
                 volatile Stage* stage) {
    kind.construct(result, 0, 0);
    *stage = Stage::ResultBuilding;
    kind.baseConstruct(result, nullptr, local);
    result->grow = local->grow;
    result->length = result->data != 0 ? local->length : 0;
    *stage = Stage::LocalDestroying;
    kind.destroyInline(local);
}

// The unwinding of the EH maps 0x6838d8 / 0x684150.
void Unwind(const VectorKind& kind, Stage stage, watcom::VectorBase* local, watcom::VectorBase* result) {
    switch (stage) {
    case Stage::None:
        break;
    case Stage::LocalBuilt:
        kind.destroy(local, nullptr);
        break;
    case Stage::ResultBuilding:
        kind.bareDestroy(result, nullptr);
        kind.destroy(local, nullptr);
        break;
    case Stage::LocalDestroying:
        S3RE_CALL(kSkipBaseDestroy, watcom::WCSkipNonTempBase_Destroy)(watcom::VectorOf<watcom::WCExcept>(local), nullptr);
        kind.destroy(result, nullptr);
        break;
    }
}

// The try block of TakeChatMessages (the section left on the way out by
// its catch(...)).
void TakeUnderSection(LobbySession* session, watcom::VectorBase* local) {
    auto* const messages = &session->chatMessages;
    S3RE_TRY {
        if (local != messages) {  // the inlined operator=
            if (S3RE_CALL(kChatResize, watcom::LobbyChatMessageVector_BareResize)(
                    local, nullptr, 0) != 0 &&
                local->length > 0) {
                local->length = 0;
            }
            S3RE_CALL(kChatAssign, watcom::LobbyChatMessageVector_Assign)(
                local, nullptr, messages);
        }
        S3RE_CALL(kChatResize, watcom::LobbyChatMessageVector_BareResize)(
            messages, nullptr, 0);
        messages->length = 0;
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            session->lock->Leave();
        }
    } S3RE_END;
    session->lock->Leave();
}

void TakeChatMessages(LobbySession* session, watcom::VectorBase* local, lobby::ChatMessageVector* result,
                      volatile Stage* stage) {
    Chats().construct(local, kLocalCapacity, kLocalGrow);
    *stage = Stage::LocalBuilt;
    session->lock->Enter();
    TakeUnderSection(session, local);
    BuildResult(Chats(), local, result, stage);
}

void GetPrivateChats(LobbySession* session, watcom::VectorBase* local, lobby::PrivateChatVector* result,
                     volatile Stage* stage) {
    PrivateChats().construct(local, kLocalCapacity, kLocalGrow);
    *stage = Stage::LocalBuilt;
    auto* const chats = &session->privateChats;
    for (std::uint32_t i = 0; i < chats->length; ++i) {
        const std::uint32_t index = S3RE_CALL(kPrivateIndexCheck, watcom::LobbyPrivateChatVector_FixIndex)(
            chats, nullptr, i);
        S3RE_CALL(kPrivateInsertAt, watcom::PrivateChatVector_InsertAt)(
            local, nullptr, local->length,
            chats->Elements() + index);
    }
    BuildResult(PrivateChats(), local, result, stage);
}

}  // namespace

S3RE_HOOK(0x005c6160, LobbyClient_CLobbySession_TakeChatMessages, decltype(&LobbyClient_CLobbySession_TakeChatMessages),
          Original_LobbyClient_CLobbySession_TakeChatMessages, LobbyClient_CLobbySession_TakeChatMessages);
S3RE_HOOK(0x005c9e20, LobbyClient_CLobbySession_GetPrivateChats, decltype(&LobbyClient_CLobbySession_GetPrivateChats),
          Original_LobbyClient_CLobbySession_GetPrivateChats, LobbyClient_CLobbySession_GetPrivateChats);

// Purpose: hands the lobby screen the chat messages received since the last
// call (a copy) and empties the session's list.
s3re::game::lobby::ChatMessageVector* __fastcall LobbyClient_CLobbySession_TakeChatMessages(lobby::LobbySession* self, void* /*edx*/, s3re::game::lobby::ChatMessageVector* result) {
    watcom::VectorBase local;
    volatile Stage stage = Stage::None;
    S3RE_TRY {
        TakeChatMessages(self, &local, result, &stage);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Unwind(Chats(), stage, &local, result);
        }
    } S3RE_END;
    return result;
}

// Purpose: a copy of the session's open private chats (for the lobby
// screen).
s3re::game::lobby::PrivateChatVector* __fastcall LobbyClient_CLobbySession_GetPrivateChats(lobby::LobbySession* self, void* /*edx*/, lobby::PrivateChatVector* result) {
    watcom::VectorBase local;
    volatile Stage stage = Stage::None;
    S3RE_TRY {
        GetPrivateChats(self, &local, result, &stage);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Unwind(PrivateChats(), stage, &local, result);
        }
    } S3RE_END;
    return result;
}

}  // namespace s3re::game

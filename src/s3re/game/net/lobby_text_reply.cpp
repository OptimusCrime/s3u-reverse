// LobbyClient::priv::CLobbySession::vf34_sub48, ours OnTextMessage
// (0x005d8270) (Dirk\lobbyclient.cpp; r18-part6): thiscall on the
// Lobby::CLMMessageHandler base (+0x48 of the session) (sender, message)
// ret 8. The handler of the lobby server's answer to GetTextMessage
// (0x5cb4d0, lobby_session_logout.cpp): it stores the text and its
// arguments for the id GetTextMessage asked for.
//
// - ASSERT(lpFrom == lpServer): when the sender is not the session's server
//   connection (+0x58), the inlined assertion builds the file string
//   ("E:\Siedler3\Dirk\lobbyclient.cpp" 0x7a1888: _Tidy(false) 0x402170,
//   a temporary _Tidy(false) + assign(text, strlen) 0x4021c0, a second
//   temporary copied from it (0x4078a0 (first, 0, npos)), the file string
//   assign(second, 0, npos) 0x401d60, both temporaries _Tidy(true)) and the
//   condition string ("lpFrom == lpServer" 0x7a1d78: _Tidy(false); a
//   temporary from the C string 0x407a50, a second copied from it 0x4078a0,
//   assign 0x401d60, both _Tidy(true)), then Lobby::ThrowDataError
//   (0x5ffcc0, ECX the condition, EDX the file, line 2050). Never returns.
//   Every string's allocator byte is the sender's low byte, except the two
//   temporaries of the condition string (uninitialized frame bytes; they
//   are never copied or compared, so not observable).
// - The message's id (Lobby::ReadMessageDword 0x5e9b60) compared with the id
//   asked for (+0x1a4): different -> EAX the id, nothing else.
// - Equal: the text (CLMMessage21::GetText 0x5e9fc0 into a local string)
//   assigned to the name (+0x1a8; 0x401d60 (text, 0, npos)), the local
//   destroyed (erase(0, npos) 0x407b10, _Tidy(true)); the argument list
//   (CLMTextList::GetTextList 0x5ea0f0 into a local WCValVector<String>)
//   assigned to +0x1b8 (operator= inlined as in GetTextMessage: unless the
//   same object, resize(0) 0x40a580 and, when non-zero with a length,
//   length 0; base_copy 0x40a380; grow copied; the length copied with a
//   block, else 0); the local's vtable set to WCVectorBase<String>
//   (0x655a24) and its base destructor 0x414770 called. EAX: that
//   destructor's.
// Unwinding (EH map 0x6867d8, 13 states): the assertion's strings by stage
// (the file with _Tidy(true) 0x401d20 until the condition string exists,
// then with ~string 0x401b60; the temporaries with 0x401d20; the condition
// string 0x401d20 while it is built, 0x401b60 during the throw); on the
// main path the text local (0x401b60, 0x401d20 while it is destroyed) and
// the list local (~WCValOrderedVector<String> 0x409d50).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
std::uint32_t __fastcall StringVector_Resize(::s3re::watcom::PtrVector* self, void*,
                                             std::uint32_t n);  // watcom/string_vector.cpp
void __fastcall StringVector_BaseCopy(::s3re::watcom::VectorBase* self, void*,
                                      const ::s3re::watcom::VectorBase* from);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_409d50(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_414770(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
std::uint32_t __fastcall LobbyGroupVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::uint32_t indexArg,
                                                   std::uint32_t value);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyGroupVector_Resize(::s3re::watcom::VectorBase* self, void*,
                                                 std::uint32_t n);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyGroupVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                   std::uint32_t index);  // watcom/lobby_record_vectors.cpp
void __fastcall VectorAssignFull_5df650(void* self, void*, std::uint32_t other);  // watcom/lobby_containers.cpp
std::uint32_t __fastcall ElementVectorDestructor_5dd9c0(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall StringVectorDestructor_44cf50(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
}  // namespace s3re::watcom
namespace s3re::game {
::s3re::watcom::VectorBase* __fastcall Lobby_CLMTextList_GetTextList(
    void* self, void*, ::s3re::watcom::VectorBase* result);             // game/net/lobby_message_readers.cpp
std::uint32_t __fastcall Lobby_ReadMessageDword(void* self, void*);     // game/net/lobby_socket_address.cpp
void NoOp();                                                            // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall GetMemberDword2C(std::uintptr_t self, void*);  // game/net/net_help_types.cpp
void __fastcall LobbyClient_CGroup_SetBlock84(void* self, void*,
                                              std::uint32_t source);           // game/net/lobby_client_records.cpp
void* __fastcall Lobby_ReadGamePlayerStatus(void* self, void*, void* result);  // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Destroy(void* self, void*);        // game/net/lobby_group.cpp
void __fastcall DestroyStringMember14_450ae0(void* self, void*);               // game/framework/string_members.cpp
void* __fastcall Lobby_CGroupEntry_Construct(void* self, void*);               // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall LobbyClient_CGroup_ConstructFull(void* self, void*, std::uint32_t id, std::uint32_t unk28,
                                                          std::uint32_t name, std::uint32_t text,
                                                          std::uint32_t unk2c, std::uint32_t entry,
                                                          std::uint32_t data,
                                                          std::uint32_t size);  // game/net/lobby_group.cpp
void __fastcall Lobby_ThrowSyncError(const ::s3re::msvc6::String* text, const ::s3re::msvc6::String* file,
                                     std::int32_t line);  // game/framework/win32_exceptions.cpp
void* __fastcall Lobby_CGroupEntry_Copy(void* self, void*,
                                        const void* other);            // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_ReadMessageDword12(void* self, void*);  // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_ReadMessageDword8(void* self, void*);   // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_ReadMessageDword4(void* self, void*);   // game/net/lobby_socket_address.cpp
void __fastcall Lobby_SetSessionFields(void* selfPtr, void*, std::uint32_t flags, const ::s3re::msvc6::String* a,
                                       const ::s3re::msvc6::String* b, std::uint32_t, std::uint32_t d,
                                       std::uint32_t e, const void* record, const void* bytes,
                                       std::uint32_t count);  // game/net/lobby_session_set_fields.cpp
std::uint32_t __fastcall LobbyClient_CGroup_SetSettings78(void* self, void*, std::uint32_t a, std::uint32_t b,
                                                          std::uint32_t c);  // game/net/lobby_client_records.cpp
void __fastcall Lobby_HideGroup(void* self, void*, const void* group);       // game/net/lobby_hide_group.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_Update_608ec0(void* self, void*,
                                                            std::uint32_t index);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_GetPlayerCount(void* self, void*);   // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_Update_608ea0(void* self, void*,
                                                            std::uint32_t index);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_GetPlayerKeyAt(void* self, void*,
                                                             std::uint32_t index);  // game/net/protocol_index.cpp
void* __fastcall Lobby_CLMMessage35_GetTexts(const void* self, void*,
                                             void* result);  // game/net/lobby_message_fields.cpp
std::uint32_t __fastcall WCValOrderedVector_String_IndexCheck(::s3re::watcom::VectorBase* self, void*,
                                                              std::int32_t index);  // game/ui/ui_list_vectors.cpp
std::uint32_t __fastcall LobbyClient_CChatMessage_ConstructFull(
    void* self, void*, std::uint32_t unk04, std::uint32_t unk08, const ::s3re::msvc6::String* text,
    std::uint32_t unk1c);  // game/net/lobby_chat_message.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_AddChatMessage(
    ::s3re::game::lobby::LobbySession* self, void*, std::uint32_t message);    // game/net/lobby_chat_log.cpp
std::uint32_t __fastcall LobbyClient_CChatMessage_Destroy(void* self, void*);  // game/net/lobby_chat_message.cpp
::s3re::msvc6::String* __fastcall Lobby_CLMMessage21_GetText(void* self, void*,
                                                             ::s3re::msvc6::String* result);  // lobby_message_fields.cpp
std::uint32_t __fastcall Lobby_CLMRemoveGroupFromGroup_GetDword4(void* self, void*);  // lobby_message_fields.cpp
std::uint32_t __fastcall Lobby_CLMRemoveGroupFromGroup_GetDword8(void* self, void*);  // lobby_message_fields.cpp
std::uint32_t __fastcall Lobby_CLMMessage18_GetDword4(void* self, void*);             // lobby_message_fields.cpp
void Lobby_CLMLobbyServerList_GetServers();  // game/net/lobby_get_servers.cpp (naked)
}  // namespace s3re::game

namespace s3re::game {

using lobby::LobbySession;
using lobby::VectorOf;

using TextReplyFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t sender, std::uint32_t message);

std::uint32_t __fastcall LobbyClient_CLobbySession_vf34_sub48(void* self, void* edx, std::uint32_t sender,
                                                             std::uint32_t message);
std::uint32_t __fastcall LobbyClient_CLobbySession_vf18_sub48(void* self, void* edx, std::uint32_t sender,
                                                             std::uint32_t message);
std::uint32_t __fastcall LobbyClient_CLobbySession_vf29_sub48(void* self, void* edx, std::uint32_t sender,
                                                             std::uint32_t message);
std::uint32_t __fastcall LobbyClient_CLobbySession_vf22_sub48(void* self, void* edx, std::uint32_t sender,
                                                             std::uint32_t message);
std::uint32_t __fastcall LobbyClient_CLobbySession_vf27_sub48(void* self, void* edx, std::uint32_t sender,
                                                             std::uint32_t message);
std::uint32_t __fastcall LobbyClient_CLobbySession_vf21_sub48(void* self, void* edx, std::uint32_t sender,
                                                             std::uint32_t message);
std::uint32_t __fastcall LobbyClient_CLobbySession_vf37_sub48(void* self, void* edx, std::uint32_t sender,
                                                             std::uint32_t message);
std::uint32_t __fastcall LobbyClient_CLobbySession_vf36_sub48(void* self, void* edx, std::uint32_t sender,
                                                             std::uint32_t message);
std::uint32_t __fastcall LobbyClient_CLobbySession_vf39_sub48(void* self, void* edx, std::uint32_t sender,
                                                             std::uint32_t message);
std::uint32_t __fastcall LobbyClient_CLobbySession_vf35_sub48(void* self, void* edx, std::uint32_t sender,
                                                             std::uint32_t message);
std::uint32_t __fastcall LobbyClient_CLobbySession_vf31_sub48(void* self, void* edx, std::uint32_t sender,
                                                             std::uint32_t message);

namespace {


constexpr std::uintptr_t kStringTidy = 0x00402170;           // std::string::_Tidy(bool)
constexpr std::uintptr_t kStringAssignText = 0x004021c0;     // std::string::assign(const char*, n)
constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;   // std::string::assign(const string&, pos, n)
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);       // std::string::_Tidy(true), out of line
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);        // std::string::~string
constexpr std::uintptr_t kStringSubstr = 0x004078a0;         // std::string(const string&, pos, n, alloc)
constexpr std::uintptr_t kStringFromText = 0x00407a50;       // std::string(const char*, alloc)
constexpr std::uintptr_t kStringErase = 0x00407b10;          // std::string::erase(pos, n)
S3RE_CODE_CONSTANT std::uintptr_t kThrowDataError = S3RE_CODE(0x005ffcc0, Lobby_ThrowDataError);       // Lobby::ThrowDataError (fastcall, line)
S3RE_CODE_CONSTANT std::uintptr_t kReadMessageDword = S3RE_CODE(0x005e9b60, Lobby_ReadMessageDword);     // Lobby::ReadMessageDword (the message's id)
constexpr std::uintptr_t kGetText = 0x005e9fc0;              // Lobby::CLMMessage21::GetText (hidden result)
constexpr std::uintptr_t kGetTextList = 0x005ea0f0;          // Lobby::CLMTextList::GetTextList (hidden result)
constexpr std::uintptr_t kStringVectorResize = 0x0040a580;   // WCValVector<String>::resize
constexpr std::uintptr_t kStringVectorBaseCopy = 0x0040a380;  // WCBareVectorBase<String>::base_copy
constexpr std::uintptr_t kStringBareDestroy = 0x00414770;    // ~WCBareVectorBase<String>
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorDestroy = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);  // ~WCValOrderedVector<String> (the EH map's)

constexpr std::int32_t kAssertLine = 2050;  // ASSERT(lpFrom == lpServer)'s line in lobbyclient.cpp

using Fn0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Fn2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Fn3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c);
using Fn4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c, std::uint32_t d);
using ThrowFn = void(__fastcall*)(const msvc6::String* text, const msvc6::String* file, std::int32_t line);

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* AsPointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

std::uint32_t Call(std::uintptr_t fn, std::uint32_t self) { return reinterpret_cast<Fn0>(fn)(self, nullptr); }
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Fn1>(fn)(self, nullptr, a);
}
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Fn2>(fn)(self, nullptr, a, b);
}
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return reinterpret_cast<Fn3>(fn)(self, nullptr, a, b, c);
}
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                   std::uint32_t d) {
    return reinterpret_cast<Fn4>(fn)(self, nullptr, a, b, c, d);
}

using Fn8 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c, std::uint32_t d, std::uint32_t e, std::uint32_t f,
                                       std::uint32_t g, std::uint32_t h);

// The assertion's frame: the two strings and their temporaries.
struct AssertFrame {
    msvc6::String text;       // the condition
    msvc6::String file;       // the source file
    msvc6::String fileFirst;  // the file's temporaries
    msvc6::String fileSecond;
    msvc6::String textSecond;  // the condition's temporaries
    msvc6::String textFirst;
};

// The EH map's stages of the assertion (0x6867d8 states 0..7).
enum AssertStage : int {
    kNone = -1,
    kFileBuilt = 0,
    kFileFirstBuilt = 1,
    kFileSecondBuilt = 2,
    kFileDone = 3,
    kTextBuilt = 4,
    kTextFirstBuilt = 5,
    kTextSecondBuilt = 6,
    kThrowing = 7,
};

void UnwindAssert(int stage, AssertFrame* frame) {
    switch (stage) {
    case kFileSecondBuilt:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->fileSecond),
                                                           nullptr);
        [[fallthrough]];
    case kFileFirstBuilt:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->fileFirst),
                                                           nullptr);
        [[fallthrough]];
    case kFileBuilt:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->file),
                                                           nullptr);
        return;
    case kTextSecondBuilt:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->textSecond),
                                                           nullptr);
        [[fallthrough]];
    case kTextFirstBuilt:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->textFirst),
                                                           nullptr);
        [[fallthrough]];
    case kTextBuilt:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->text),
                                                           nullptr);
        S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame->file), nullptr);
        return;
    case kThrowing:
        S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame->text), nullptr);
        [[fallthrough]];
    case kFileDone:
        S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame->file), nullptr);
        return;
    default:
        return;
    }
}

// How the condition string's first temporary is made.
enum class ConditionTemp { FromText, TidyAssign };

// One inlined ASSERT of Dirk\lobbyclient.cpp: the file and condition
// strings (each through two temporaries) and the thrower.
struct AssertSite {
    const char* condition;
    ConditionTemp conditionTemp;
    std::uintptr_t thrower;  // Lobby::ThrowDataError 0x5ffcc0 or ThrowSyncError 0x600170
    std::int32_t line;
    ConditionTemp fileTemp = ConditionTemp::TidyAssign;  // how the file string's first temporary is made
    bool stringsByDefault = false;  // the two strings default-constructed (0x407880) instead of _Tidy(false)
};

// The string's start: _Tidy(false) with the allocator byte, or the default
// constructor (0x407880; the original passes an uninitialized frame byte).
void StartString(msvc6::String* string, std::uint8_t allocator, bool byDefault) {
    if (byDefault) {
        S3RE_CALL(0x00407880, msvc6::String_Default)(reinterpret_cast<msvc6::String*>(string), nullptr,
                                                     reinterpret_cast<const std::uint8_t*>(&allocator));
    } else {
        string->allocator = allocator;
        S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(string), nullptr, 0);
    }
}

// `target` (already _Tidy(false)) = `text` through a temporary made from the
// C string and a copy of it; the stages of the first and second temporary.
void AssignThroughTemporaries(msvc6::String* target, msvc6::String* first, msvc6::String* second, const char* text,
                              std::uint8_t allocator, bool fromText, int firstStage, int secondStage, int doneStage,
                              volatile int* stage) {
    const std::uint32_t npos = msvc6::detail::Npos();
    // The temporaries' allocator arguments are uninitialized frame bytes in
    // the original (never copied anywhere observable).
    std::uint8_t temporaryAllocator = 0;
    if (fromText) {
        S3RE_CALL(kStringFromText, msvc6::String_FromText)(
            reinterpret_cast<msvc6::String*>(first), nullptr, reinterpret_cast<const char*>(text),
            reinterpret_cast<const std::uint8_t*>(&temporaryAllocator));
    } else {
        first->allocator = allocator;
        S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(first), nullptr, 0);
        S3RE_CALL(kStringAssignText, msvc6::String_AssignChars)(reinterpret_cast<msvc6::String*>(first), nullptr,
                                                                reinterpret_cast<const char*>(text),
                                                                static_cast<std::uint32_t>(std::strlen(text)));
    }
    *stage = firstStage;
    S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr)(reinterpret_cast<msvc6::String*>(second), nullptr,
                                                       reinterpret_cast<const msvc6::String*>(first), 0, npos,
                                                       reinterpret_cast<const std::uint8_t*>(&temporaryAllocator));
    *stage = secondStage;
    S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr)(reinterpret_cast<msvc6::String*>(target), nullptr,
                                                               reinterpret_cast<const msvc6::String*>(second), 0,
                                                               npos);
    *stage = firstStage;
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(second), nullptr, 1);
    *stage = doneStage;
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(first), nullptr, 1);
}

void BuildAssertStrings(AssertFrame* frame, const AssertSite& site, std::uint8_t allocator, volatile int* stage) {
    StartString(&frame->file, allocator, site.stringsByDefault);
    *stage = kFileBuilt;
    AssignThroughTemporaries(&frame->file, &frame->fileFirst, &frame->fileSecond,
                             texts::kLobbyClientSourceFile.c_str(), allocator,
                             site.fileTemp == ConditionTemp::FromText, kFileFirstBuilt,
                             kFileSecondBuilt, kFileBuilt, stage);
    *stage = kFileDone;
    StartString(&frame->text, allocator, site.stringsByDefault);
    *stage = kTextBuilt;
    AssignThroughTemporaries(&frame->text, &frame->textFirst, &frame->textSecond, site.condition, allocator,
                             site.conditionTemp == ConditionTemp::FromText, kTextFirstBuilt, kTextSecondBuilt,
                             kTextBuilt, stage);
}

// A failed ASSERT: throws (the thrower never returns). `allocator`: the
// strings' allocator byte (the original's: a frame byte holding the
// function's first argument).
void AssertFailed(const AssertSite& site, std::uint8_t allocator) {
    AssertFrame frame{};
    volatile int stage = kNone;
    __try {
        BuildAssertStrings(&frame, site, allocator, &stage);
        stage = kThrowing;
        reinterpret_cast<ThrowFn>(site.thrower)(&frame.text, &frame.file, site.line);
    } __finally {
        if (AbnormalTermination()) {
            UnwindAssert(stage, &frame);
        }
    }
}

// ASSERT(lpFrom == lpServer) of the handler.
void AssertFromServer(std::uint8_t allocator) {
    AssertFailed({texts::kLpFromIsServer.c_str(), ConditionTemp::FromText, kThrowDataError, kAssertLine}, allocator);
}

// The received text into the session's text string.
void TakeText(LobbySession* session, std::uint32_t message) {
    msvc6::String local;
    const std::uint32_t text =
        Address(S3RE_CALL(kGetText, Lobby_CLMMessage21_GetText)(AsPointer(message), nullptr, &local));
    volatile bool destroying = false;
    __try {
        S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr)(
            reinterpret_cast<msvc6::String*>(&session->text), nullptr,
            reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(text)), 0, msvc6::detail::Npos());
        destroying = true;
        S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(&local), nullptr, 0,
                                                     msvc6::detail::Npos());
        S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&local), nullptr, 1);
    } __finally {
        if (AbnormalTermination()) {
            Call(destroying ? kStringTidyFree : kStringDestroy, Address(&local));
        }
    }
}

// WCValVector<String>::operator= inlined.
void AssignStrings(watcom::VectorBase* target, const watcom::VectorBase* source) {
    if (target == source) {
        return;
    }
    if (S3RE_CALL(kStringVectorResize, watcom::StringVector_Resize)(reinterpret_cast<watcom::PtrVector*>(target),
                                                                    nullptr, 0) != 0 &&
        target->length > 0) {
        target->length = 0;
    }
    S3RE_CALL(kStringVectorBaseCopy, watcom::StringVector_BaseCopy)(
        reinterpret_cast<watcom::VectorBase*>(target), nullptr,
        reinterpret_cast<const watcom::VectorBase*>(source));
    target->grow = source->grow;
    target->length = target->data != 0 ? source->length : 0;
}

// The received arguments into the session's list; EAX the local list's
// destructor's.
std::uint32_t TakeArguments(LobbySession* session, std::uint32_t message) {
    watcom::VectorBase local;
    const std::uint32_t list = Address(S3RE_CALL(kGetTextList, Lobby_CLMTextList_GetTextList)(
        AsPointer(message), nullptr, reinterpret_cast<watcom::VectorBase*>(&local)));
    __try {
        AssignStrings(VectorOf(session->textArguments), static_cast<const watcom::VectorBase*>(AsPointer(list)));
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kStringVectorDestroy, watcom::StringVectorDestructor_409d50)(
                reinterpret_cast<watcom::VectorBase*>(&local), nullptr);
        }
    }
    local.vtable = vtables::kWCVectorBase_String;
    return S3RE_CALL(kStringBareDestroy, watcom::StringVectorDestructor_414770)(
        reinterpret_cast<watcom::VectorBase*>(&local), nullptr);
}

}  // namespace

S3RE_HOOK(0x005d8270, LobbyClient_CLobbySession_vf34_sub48, TextReplyFn, Original_LobbyClient_CLobbySession_vf34_sub48,
          LobbyClient_CLobbySession_vf34_sub48);

// Purpose: receives the lobby server's answer to a text-message request
// (GetTextMessage): when it is the text asked for, keeps its text and
// arguments for GetTextMessage to hand out.
std::uint32_t __fastcall LobbyClient_CLobbySession_vf34_sub48(void* self, void* /*edx*/, std::uint32_t sender,
                                                             std::uint32_t message) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    if (sender != session->connectionArg) {
        AssertFromServer(static_cast<std::uint8_t>(sender));
    }
    const std::uint32_t id = S3RE_CALL(kReadMessageDword, Lobby_ReadMessageDword)(AsPointer(message), nullptr);
    if (id != session->textId) {
        return id;
    }
    TakeText(session, message);
    return TakeArguments(session, message);
}

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kThrowSyncError = S3RE_CODE(0x00600170, Lobby_ThrowSyncError);  // Lobby::ThrowSyncError (fastcall, line)
constexpr std::uintptr_t kGroupInsertAt = 0x004591f0;   // WCValOrderedVector<CGroup>::insertAt (index, value)
constexpr std::int32_t kNotVisibleLine = 2470;          // ASSERT(! vVisibleGroups.contains (group))'s line
constexpr std::uint32_t kFindExact = 0;     // the vector's slot 3 mode of contains
constexpr std::uint32_t kFindInsert = 3;    // the mode giving the insertion position
constexpr std::uint32_t kFindSlot = 3;      // the vector's slot (+0xc): find (value, mode, &index)

// The CGroup's visible-groups vector.
#pragma pack(push, 1)
struct GroupVisibleFields {
    std::uint8_t unk000[0xb8];
    watcom::VectorBase visibleGroups;  // +0xb8 WCValOrderedVector<CGroup> (sorted through slot 3)
};
#pragma pack(pop)
static_assert(offsetof(GroupVisibleFields, visibleGroups) == 0xb8);

using FindFn = std::uint32_t(__fastcall*)(watcom::VectorBase* self, void* edx, std::uint32_t value,
                                          std::uint32_t mode, std::uint32_t* index);

std::uint32_t Find(watcom::VectorBase* vector, std::uint32_t value, std::uint32_t mode, std::uint32_t* index) {
    const auto* const vtable = static_cast<const std::uintptr_t*>(AsPointer(vector->vtable));
    return reinterpret_cast<FindFn>(vtable[kFindSlot])(vector, nullptr, value, mode, index);
}

}  // namespace

using AddVisibleGroupFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t group);
std::uint32_t __fastcall LobbyClient_CGroup_AddVisibleGroup(void* self, void* edx, std::uint32_t group);

S3RE_HOOK(0x005db880, LobbyClient_CGroup_AddVisibleGroup, AddVisibleGroupFn, Original_LobbyClient_CGroup_AddVisibleGroup,
          LobbyClient_CGroup_AddVisibleGroup);

// Purpose: adds a group to this group's sorted list of visible groups
// (asserting that it isn't there yet); used by the lobby protocol's group
// list handlers (vf07 / vf08).
std::uint32_t __fastcall LobbyClient_CGroup_AddVisibleGroup(void* self, void* /*edx*/, std::uint32_t group) {
    watcom::VectorBase* const groups = &static_cast<GroupVisibleFields*>(self)->visibleGroups;
    if (groups->length != 0) {
        std::uint32_t found = 0;
        if (Find(groups, group, kFindExact, &found) != 0) {
            AssertFailed({texts::kNotVisibleGroup.c_str(), ConditionTemp::TidyAssign, kThrowSyncError, kNotVisibleLine},
                         static_cast<std::uint8_t>(group));
        }
    }
    std::uint32_t position = 0;
    if (groups->length > 0) {
        Find(groups, group, kFindInsert, &position);
    }
    return S3RE_CALL(kGroupInsertAt, watcom::LobbyGroupVector_InsertAt)(
        reinterpret_cast<watcom::VectorBase*>(groups), nullptr, position, group);
}

// CLobbySession::vf31_sub48 (0x005d96b0) (sender, message) ret 8 on the
// CLMMessageHandler base (r18-part6): ASSERT(lpFrom == lpServer) as in
// vf34 (the condition's first temporary by _Tidy(false) + assign; line
// 2123); then for each group i of the session's groups (+0x11c, 0x11c-byte
// CGroup elements; the length re-read each round): the element at the
// inlined operator[] (i) (as in Logon: out of range with elements clamped
// after the error hook 0x59f200; none: the hook twice, then unless the
// capacity is 0 and resize(1) 0x44e400 fails, slot 1 (0) and length 1;
// index 0); when its +0x2c (0x49d8f0) has bit 7 set: the element again,
// Lobby::ReadGamePlayerStatus (0x5ebf10 on the message, into a local) and
// CGroup::SetBlock84 (0x5dc1c0) on the element with it. EAX: 0 without
// groups, else the handler's this (+0x48).

namespace {

constexpr std::int32_t kGroupStatusLine = 2123;  // vf31's ASSERT(lpFrom == lpServer)
constexpr std::uintptr_t kErrorHook = 0x0059f200;     // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kGroupResize = 0x0044e400;   // WCValVector<CGroup>::resize
constexpr std::uintptr_t kGroupFlags = 0x0049d8f0;    // GetMemberDword2C (the group's flags)
constexpr std::uintptr_t kReadPlayerStatus = 0x005ebf10;  // Lobby::ReadGamePlayerStatus (hidden result)
constexpr std::uintptr_t kGroupSetBlock84 = 0x005dc1c0;   // LobbyClient::CGroup::SetBlock84
constexpr std::uint32_t kGroupBytes = 0x11c;
constexpr std::uint32_t kGroupPublishedFlag = 0x80;   // bit 7 of the group's +0x2c (raw-ok: a flag)
constexpr std::uint32_t kStatusBytes = 0x14;          // the status local's frame room (+0x68..+0x7c)


// WCValVector<CGroup>::operator[] (i), inlined: the index used.
std::uint32_t GroupIndex(watcom::VectorBase* groups, std::int32_t i) {
    const std::uint32_t length = groups->length;
    const std::int32_t last = static_cast<std::int32_t>(length - 1);
    if (i >= 0 && i <= last) {
        return static_cast<std::uint32_t>(i);
    }
    if (length != 0) {
        const std::uint32_t index = i < 0 ? 0 : static_cast<std::uint32_t>(last);
        S3RE_CALL_AS(kErrorHook, NoOp, Fn0)(Address(groups), nullptr);
        return index;
    }
    S3RE_CALL_AS(kErrorHook, NoOp, Fn0)(Address(groups), nullptr);
    S3RE_CALL_AS(kErrorHook, NoOp, Fn0)(Address(groups), nullptr);
    if (groups->capacity == 0 && S3RE_CALL(kGroupResize, watcom::LobbyGroupVector_Resize)(
                                     reinterpret_cast<watcom::VectorBase*>(groups), nullptr, 1) == 0) {
        return 0;
    }
    const auto* const vtable = static_cast<const std::uintptr_t*>(AsPointer(groups->vtable));
    reinterpret_cast<Fn1>(vtable[1])(Address(groups), nullptr, 0);
    groups->length = 1;
    return 0;
}

std::uint32_t GroupAt(watcom::VectorBase* groups, std::int32_t i) {
    const std::uint32_t index = GroupIndex(groups, i);
    return groups->data + index * kGroupBytes;
}

}  // namespace

S3RE_HOOK(0x005d96b0, LobbyClient_CLobbySession_vf31_sub48, TextReplyFn, Original_LobbyClient_CLobbySession_vf31_sub48,
          LobbyClient_CLobbySession_vf31_sub48);

// Purpose: probably the lobby server's player-status update for the game
// groups: every group whose flag bit 7 is set takes the status from the
// message.
std::uint32_t __fastcall LobbyClient_CLobbySession_vf31_sub48(void* self, void* /*edx*/, std::uint32_t sender,
                                                             std::uint32_t message) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    if (sender != session->connectionArg) {
        AssertFailed({texts::kLpFromIsServer.c_str(), ConditionTemp::TidyAssign, kThrowDataError, kGroupStatusLine},
                     static_cast<std::uint8_t>(sender));
    }
    watcom::VectorBase* const groups = VectorOf(session->groups11c);
    if (groups->length == 0) {
        return 0;
    }
    for (std::uint32_t i = 0; i < groups->length; ++i) {
        const std::uint32_t group = GroupAt(groups, static_cast<std::int32_t>(i));
        if ((S3RE_CALL(kGroupFlags, GetMemberDword2C)(group, nullptr) & kGroupPublishedFlag) != 0) {
            const std::uint32_t target = GroupAt(groups, static_cast<std::int32_t>(i));
            std::uint8_t status[kStatusBytes];
            S3RE_CALL(kGroupSetBlock84, LobbyClient_CGroup_SetBlock84)(
                AsPointer(target), nullptr,
                Address(S3RE_CALL(kReadPlayerStatus, Lobby_ReadGamePlayerStatus)(AsPointer(message), nullptr,
                                                                                 status)));
        }
    }
    return Address(self);
}

// CLobbySession::vf35_sub48 (0x005d7d60) (sender, message) ret 8 on the
// CLMMessageHandler base (r18-part6):
// - ASSERT(lpFrom == lpServer) (line 2040): here both strings' first
//   temporaries come from the C string (0x407a50), and the two strings'
//   allocator bytes are uninitialized frame bytes (ours: 0; only seen by
//   ThrowDataError's copies; known difference).
// - The group the message names, found inline (FindGroup): two strings
//   default-constructed (0x407880; allocator bytes uninitialized frame
//   bytes, ours 0, never observable: the CGroup constructor copies their
//   text) and assigned "" through two temporaries each (0x407a50, 0x4078a0,
//   0x401d60); a local Lobby::CGroupEntry (0x5e3aa0); a local CGroup
//   (CGroup_full 0x5da8a0 (the message's id, 0, &second, &first, 0,
//   &entry, 0, 0)); with groups (+0x11c length), their slot 3 (&group, 1,
//   &index) gives the index when non-zero, else -1; the CGroup destroyed
//   (0x5dac50), the entry's address host string (+0x14, 0x401b60), then
//   both strings (erase(0, npos) 0x407b10 + _Tidy(true)).
// - ASSERT(index != -1) (line 2043; strings by string_from_cstr 0x401a10
//   (text, -1); ThrowSyncError).
// - The message's id list (0x5e9b70 into a local WCValSortedVector<
//   unsigned>) assigned to the group (CGroup::AssignVectorD4 0x5dbe30 on
//   the element at base_index_check 0x44d600 (index)); the local destroyed
//   (0x457a10). EAX: that destructor's.
// Unwinding (EH map 0x6866e0, 27 states) by stage, as in the original.

namespace {

constexpr std::int32_t kGroupIdsLine = 2040;     // vf35's ASSERT(lpFrom == lpServer)
constexpr std::int32_t kGroupFoundLine = 2043;   // vf35's ASSERT(index != -1)
constexpr std::uintptr_t kStringDefault = 0x00407880;   // std::string(const allocator&)
constexpr std::uintptr_t kStringFromCString = 0x00401a10;  // std::string(const char*, n)
constexpr std::uintptr_t kEntryConstruct = 0x005e3aa0;  // Lobby::CGroupEntry::CGroupEntry
S3RE_CODE_CONSTANT std::uintptr_t kEntryDestroy = S3RE_CODE(0x00450ae0, DestroyStringMember14_450ae0);    // ~CGroupEntry (the EH map's)
constexpr std::uintptr_t kGroupConstruct = 0x005da8a0;  // LobbyClient::CGroup::CGroup_full (8 arguments)
constexpr std::uintptr_t kGroupDestroy = 0x005dac50;    // LobbyClient::CGroup::~CGroup
constexpr std::uintptr_t kGroupIndexCheck = 0x0044d600;  // WCValOrderedVector<CGroup>::base_index_check
S3RE_CODE_CONSTANT std::uintptr_t kReadIdList = S3RE_CODE(0x005e9b70, Lobby_CLMIdList_GetIds);      // Lobby_sub_5e9b70 (hidden WCValSortedVector<unsigned>)
S3RE_CODE_CONSTANT std::uintptr_t kGroupAssignIds = S3RE_CODE(0x005dbe30, LobbyClient_CGroup_AssignVectorD4);  // LobbyClient::CGroup::AssignVectorD4
S3RE_CODE_CONSTANT std::uintptr_t kIdListDestroy = S3RE_CODE(0x00457a10, VectorDestructor_457a10);   // ~WCValSortedVector<unsigned int>
constexpr std::uint32_t kFindGroupMode = 1;             // the groups' slot 3 mode used to find the group
constexpr std::uint32_t kEntryHostOffset = 0x14;        // the entry's address host string
constexpr std::uint32_t kNotFound = 0xFFFFFFFF;         // index -1
constexpr std::uint32_t kAllChars = 0xFFFFFFFF;         // the -1 string_from_cstr gets as length

// The find block's frame.
struct FindFrame {
    msvc6::String first;    // +0x18 in the original's frame
    msvc6::String second;   // +0x28
    msvc6::String firstA;   // +0x5c / +0x6c: the first string's temporaries
    msvc6::String firstB;
    msvc6::String secondA;  // +0x4c / +0x3c: the second string's
    msvc6::String secondB;
    std::uint8_t entry[0x48];   // Lobby::CGroupEntry
    std::uint8_t group[0x11c];  // LobbyClient::CGroup
};

// The EH map's stages of the find block (0x6866e0 states 10..21).
enum FindStage : int {
    kFindNone = -1,
    kFirstBuilt = 10,
    kFirstABuilt = 11,
    kFirstBBuilt = 12,
    kFirstDone = 13,
    kSecondBuilt = 14,
    kSecondABuilt = 15,
    kSecondBBuilt = 16,
    kSecondDone = 17,
    kEntryBuilt = 18,
    kGroupBuilt = 19,
    kErasingSecond = 20,
    kErasingFirst = 21,
};

void UnwindFind(int stage, FindFrame* frame) {
    switch (stage) {
    case kFirstBBuilt:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->firstB),
                                                           nullptr);
        [[fallthrough]];
    case kFirstABuilt:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->firstA),
                                                           nullptr);
        [[fallthrough]];
    case kFirstBuilt:
    case kErasingFirst:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->first),
                                                           nullptr);
        return;
    case kGroupBuilt:
        S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy)(frame->group, nullptr);
        [[fallthrough]];
    case kEntryBuilt:
        S3RE_CALL(kEntryDestroy, DestroyStringMember14_450ae0)(frame->entry, nullptr);
        [[fallthrough]];
    case kSecondDone:
        S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame->second),
                                                         nullptr);
        S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame->first), nullptr);
        return;
    case kSecondBBuilt:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->secondB),
                                                           nullptr);
        [[fallthrough]];
    case kSecondABuilt:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->secondA),
                                                           nullptr);
        [[fallthrough]];
    case kSecondBuilt:
    case kErasingSecond:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->second),
                                                           nullptr);
        [[fallthrough]];
    case kFirstDone:
        S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame->first), nullptr);
        return;
    default:
        return;
    }
}

void FindGroupSteps(FindFrame* frame, LobbySession* session, std::uint32_t message, std::int32_t parent,
                    bool firstByTidy, std::uintptr_t readId, std::uint32_t* index, volatile int* stage) {
    std::uint8_t allocator = 0;  // the original's: uninitialized frame bytes
    const char* const empty = texts::kEmpty.c_str();
    if (firstByTidy) {  // vf21: _Tidy(false) (its allocator byte an uninitialized frame byte)
        frame->first.allocator = allocator;
        S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&frame->first), nullptr, 0);
    } else {
        S3RE_CALL(kStringDefault, msvc6::String_Default)(reinterpret_cast<msvc6::String*>(&frame->first), nullptr,
                                                         reinterpret_cast<const std::uint8_t*>(&allocator));
    }
    *stage = kFirstBuilt;
    AssignThroughTemporaries(&frame->first, &frame->firstA, &frame->firstB, empty, 0, true, kFirstABuilt,
                             kFirstBBuilt, kFirstBuilt, stage);
    *stage = kFirstDone;
    S3RE_CALL(kStringDefault, msvc6::String_Default)(reinterpret_cast<msvc6::String*>(&frame->second), nullptr,
                                                     reinterpret_cast<const std::uint8_t*>(&allocator));
    *stage = kSecondBuilt;
    AssignThroughTemporaries(&frame->second, &frame->secondA, &frame->secondB, empty, 0, true, kSecondABuilt,
                             kSecondBBuilt, kSecondBuilt, stage);
    *stage = kSecondDone;
    const std::uint32_t entry =
        Address(S3RE_CALL(kEntryConstruct, Lobby_CGroupEntry_Construct)(frame->entry, nullptr));
    *stage = kEntryBuilt;
    const std::uint32_t id = Call(readId, message);
    S3RE_CALL(kGroupConstruct, LobbyClient_CGroup_ConstructFull)(
        frame->group, nullptr, id, 0, Address(&frame->second), Address(&frame->first), 0, entry, 0, 0);
    *stage = kGroupBuilt;
    watcom::VectorBase* groups = VectorOf(session->groups11c);
    if (parent >= 0) {  // vf36 / vf37: among the visible groups of the parent group
        const std::uint32_t at = S3RE_CALL(kGroupIndexCheck, watcom::LobbyGroupVector_FixIndex)(
            reinterpret_cast<watcom::VectorBase*>(groups), nullptr, static_cast<std::uint32_t>(parent));
        groups = &static_cast<GroupVisibleFields*>(AsPointer(groups->data + at * kGroupBytes))->visibleGroups;
    }
    std::uint32_t found = 0;
    *index = kNotFound;
    if (groups->length > 0) {
        if (Find(groups, Address(frame->group), kFindGroupMode, &found) != 0) {
            *index = found;
        }
    }
    *stage = kEntryBuilt;
    S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy)(frame->group, nullptr);
    *stage = kSecondDone;
    S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(
        reinterpret_cast<msvc6::String*>(frame->entry + kEntryHostOffset), nullptr);
    *stage = kErasingSecond;
    S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(&frame->second), nullptr, 0,
                                                 msvc6::detail::Npos());
    *stage = kFirstDone;
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&frame->second), nullptr, 1);
    *stage = kErasingFirst;
    S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(&frame->first), nullptr, 0,
                                                 msvc6::detail::Npos());
    *stage = kFindNone;
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&frame->first), nullptr, 1);
}

// The index of the group with the message's id (read by ReadMessageDword) in the session's groups
// (-1: none).
std::uint32_t FindGroup(LobbySession* session, std::uint32_t message, std::int32_t parent = -1,
                        bool firstByTidy = false, std::uintptr_t readId = kReadMessageDword) {
    FindFrame frame;
    volatile int stage = kFindNone;
    std::uint32_t index = kNotFound;
    __try {
        FindGroupSteps(&frame, session, message, parent, firstByTidy, readId, &index, &stage);
    } __finally {
        if (AbnormalTermination()) {
            UnwindFind(stage, &frame);
        }
    }
    return index;
}

// ASSERT(index != -1): strings by string_from_cstr, ThrowSyncError.
void AssertGroupFound(std::int32_t line) {
    msvc6::String file;
    msvc6::String text;
    volatile int stage = kFindNone;
    __try {
        S3RE_CALL(kStringFromCString, msvc6::String_FromChars)(
            reinterpret_cast<msvc6::String*>(&file), nullptr,
            reinterpret_cast<const char*>(texts::kLobbyClientSourceFile.c_str()), kAllChars);
        stage = 0;
        S3RE_CALL(kStringFromCString, msvc6::String_FromChars)(
            reinterpret_cast<msvc6::String*>(&text), nullptr,
            reinterpret_cast<const char*>(texts::kIndexFound.c_str()), kAllChars);
        stage = 1;
        S3RE_CALL(kThrowSyncError, Lobby_ThrowSyncError)(&text, &file, line);
    } __finally {
        if (AbnormalTermination()) {
            if (stage >= 1) {
                S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&text), nullptr);
            }
            if (stage >= 0) {
                S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&file), nullptr);
            }
        }
    }
}

// A handler that stores a list from the message in the named group (vf35,
// vf39): the reader (hidden result), the group's setter, the local list's
// destructor, the assertions' lines.
struct GroupListHandler {
    std::uintptr_t readList;
    std::uintptr_t assign;
    std::uintptr_t destroyList;
    std::int32_t senderLine;
    std::int32_t foundLine;
};

S3RE_CODE_CONSTANT GroupListHandler kGroupIdsHandler{kReadIdList, kGroupAssignIds, kIdListDestroy, kGroupIdsLine,
                                            kGroupFoundLine};

std::uint32_t AssignGroupList(watcom::VectorBase* groups, std::uint32_t index, std::uint32_t message,
                              const GroupListHandler& handler) {
    watcom::VectorBase list;
    const std::uint32_t read = Call(handler.readList, message, Address(&list));
    __try {
        const std::uint32_t at = S3RE_CALL(kGroupIndexCheck, watcom::LobbyGroupVector_FixIndex)(
            reinterpret_cast<watcom::VectorBase*>(groups), nullptr, index);
        Call(handler.assign, groups->data + at * kGroupBytes, read);
    } __finally {
        if (AbnormalTermination()) {
            Call(handler.destroyList, Address(&list));
        }
    }
    return Call(handler.destroyList, Address(&list));
}

std::uint32_t HandleGroupList(void* self, std::uint32_t sender, std::uint32_t message,
                              const GroupListHandler& handler, std::int32_t foundLine) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    if (sender != session->connectionArg) {
        AssertFailed({texts::kLpFromIsServer.c_str(), ConditionTemp::FromText, kThrowDataError, handler.senderLine,
                      ConditionTemp::FromText},
                     0);
    }
    const std::uint32_t index = FindGroup(session, message);
    if (index == kNotFound) {
        AssertGroupFound(foundLine);
    }
    return AssignGroupList(VectorOf(session->groups11c), index, message, handler);
}

}  // namespace

S3RE_HOOK(0x005d7d60, LobbyClient_CLobbySession_vf35_sub48, TextReplyFn, Original_LobbyClient_CLobbySession_vf35_sub48,
          LobbyClient_CLobbySession_vf35_sub48);

// Purpose: probably the lobby server's id list of a group (its players or
// subgroups): stored in the session's copy of that group.
std::uint32_t __fastcall LobbyClient_CLobbySession_vf35_sub48(void* self, void* /*edx*/, std::uint32_t sender,
                                                             std::uint32_t message) {
    return HandleGroupList(self, sender, message, kGroupIdsHandler, kGroupIdsHandler.foundLine);
}

// CLobbySession::vf39_sub48 (0x005d4e50) (sender, message) ret 8: as vf35
// (lines 1909 and 1912), with the message's image list
// (Lobby::CLMImageList::GetImageList 0x5ec000 into a local
// WCValOrderedVector<CImageDescription>, destroyed by 0x5dd760) stored by
// CGroup::SetVector100 (0x5dbf00).

namespace {

S3RE_CODE_CONSTANT GroupListHandler kGroupImagesHandler{S3RE_CODE(0x005ec000, Lobby_CLMImageList_GetImageList), S3RE_CODE(0x005dbf00, LobbyClient_CGroup_SetVector100), S3RE_CODE(0x005dd760, ElementVectorDestructor_5dd760), 1909, 1912};

}  // namespace

S3RE_HOOK(0x005d4e50, LobbyClient_CLobbySession_vf39_sub48, TextReplyFn, Original_LobbyClient_CLobbySession_vf39_sub48,
          LobbyClient_CLobbySession_vf39_sub48);

// Purpose: probably the lobby server's image list of a group: stored in
// the session's copy of that group.
std::uint32_t __fastcall LobbyClient_CLobbySession_vf39_sub48(void* self, void* /*edx*/, std::uint32_t sender,
                                                             std::uint32_t message) {
    return HandleGroupList(self, sender, message, kGroupImagesHandler, kGroupImagesHandler.foundLine);
}

// CLobbySession::vf36_sub48 (0x005d8a50) (sender, message) ret 8 on the
// CLMMessageHandler base (r18-part6): ASSERT(lpFrom == lpServer) as in vf35
// (line 2080); then for each group i of the session (the length re-read):
// the message's group searched among group i's visible groups (+0xb8 of
// the element at base_index_check (i); FindGroup with a parent); when
// found: Lobby::CLMUpdateGroup::GetGroup (0x5ea900, a local entry) copied
// into a CGroupEntry (0x5e3af0), its three texts (GetText3 0x5ea720,
// GetText2 0x5ea580, GetText1 0x5ea450, locals), the visible group
// (base_index_check twice) updated by Lobby_sub_5dbf80 with the fields
// (the getters 0x5eb160, 0x5eb180, 0x5eb1a0, 0x5eae00, GetCount 0x5eac10:
// (dword4, text1, text2, text3, dword8, dword12, &entry, 0x5eae00's,
// count)); the texts destroyed (erase + _Tidy(true)),
// then the entries' host strings (+0x14, 0x401b60). EAX: the group count
// last read. Unwinding (EH map 0x686930) by stage.

namespace {

constexpr std::int32_t kUpdateGroupLine = 2080;  // vf36's ASSERT(lpFrom == lpServer)
S3RE_CODE_CONSTANT std::uintptr_t kUpdateGetGroup = S3RE_CODE(0x005ea900, Lobby_CLMUpdateGroup_GetGroup);  // Lobby::CLMUpdateGroup::GetGroup (hidden result)
constexpr std::uintptr_t kEntryCopy = 0x005e3af0;       // Lobby::CGroupEntry::CGroupEntry_copy
S3RE_CODE_CONSTANT std::uintptr_t kGotEntryDestroy = S3RE_CODE(0x00455170, DestroyStringMember14_455170);  // the EH map's destructor of GetGroup's result
S3RE_CODE_CONSTANT std::uintptr_t kUpdateGetText3 = S3RE_CODE(0x005ea720, Lobby_CLMUpdateGroup_GetText3);
S3RE_CODE_CONSTANT std::uintptr_t kUpdateGetText2 = S3RE_CODE(0x005ea580, Lobby_CLMUpdateGroup_GetText2);
S3RE_CODE_CONSTANT std::uintptr_t kUpdateGetText1 = S3RE_CODE(0x005ea450, Lobby_CLMUpdateGroup_GetText1);
S3RE_CODE_CONSTANT std::uintptr_t kUpdateGetCount = S3RE_CODE(0x005eac10, Lobby_CLMUpdateGroup_GetCount);
S3RE_CODE_CONSTANT std::uintptr_t kUpdateField5eae00 = S3RE_CODE(0x005eae00, Lobby_CLMUpdateGroup_GetUserDescriptionData);  // Lobby_sub_5eae00 (a getter)
constexpr std::uintptr_t kReadDword12 = 0x005eb1a0;
constexpr std::uintptr_t kReadDword8 = 0x005eb180;
constexpr std::uintptr_t kReadDword4 = 0x005eb160;
constexpr std::uintptr_t kGroupUpdate = 0x005dbf80;     // Lobby_sub_5dbf80 (the visible group's update)

// The message class's readers (vf36: CLMUpdateGroup, its group copied into
// a CGroupEntry; vf37: CLMMessage33, the group passed as read).
struct UpdateReaders {
    std::uintptr_t getGroup;     // hidden result (an entry)
    std::uintptr_t gotDestroy;   // the EH map's destructor of that result
    bool copyGroup;              // copied into a CGroupEntry (0x5e3af0) and that copy passed
    std::uintptr_t getText3;
    std::uintptr_t getText2;
    std::uintptr_t getText1;
    std::uintptr_t getCount;
    std::uintptr_t getField;
    std::int32_t senderLine;
};

S3RE_CODE_CONSTANT UpdateReaders kUpdateGroupReaders{kUpdateGetGroup, kGotEntryDestroy, true, kUpdateGetText3,
                                            kUpdateGetText2, kUpdateGetText1, kUpdateGetCount,
                                            kUpdateField5eae00, kUpdateGroupLine};
S3RE_CODE_CONSTANT UpdateReaders kMessage33Readers{S3RE_CODE(0x005eb670, Lobby_CLMMessage33_GetGroup), kEntryDestroy, false, S3RE_CODE(0x005eb490, Lobby_CLMMessage33_GetText3), S3RE_CODE(0x005eb2f0, Lobby_CLMMessage33_GetText2),
                                          S3RE_CODE(0x005eb1c0, Lobby_CLMMessage33_GetText1), S3RE_CODE(0x005eb9c0, Lobby_CLMMessage33_GetCount), S3RE_CODE(0x005ebbb0, Lobby_CLMMessage33_GetUserDescriptionData), 2102};

struct UpdateFrame {
    std::uint8_t got[0x48];    // GetGroup's result (+0x104)
    std::uint8_t entry[0x48];  // the copy (+0xbc)
    msvc6::String text3;       // +0x5c
    msvc6::String text2;       // +0x6c
    msvc6::String text1;       // +0x4c
};

enum UpdateStage : int {
    kUpdateNone = -1,
    kGotBuilt = 22,
    kCopyBuilt = 23,
    kText3Built = 24,
    kText2Built = 25,
    kText1Built = 26,
    kErasingText1 = 27,
    kErasingText2 = 28,
    kErasingText3 = 29,
};

void UnwindUpdate(int stage, UpdateFrame* frame, const UpdateReaders& readers) {
    switch (stage) {
    case kErasingText1:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->text1),
                                                           nullptr);
        S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame->text2), nullptr);
        S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame->text3), nullptr);
        break;
    case kErasingText2:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->text2),
                                                           nullptr);
        S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame->text3), nullptr);
        break;
    case kErasingText3:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&frame->text3),
                                                           nullptr);
        break;
    case kText1Built:
        S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame->text1), nullptr);
        [[fallthrough]];
    case kText2Built:
        S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame->text2), nullptr);
        [[fallthrough]];
    case kText3Built:
        S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame->text3), nullptr);
        break;
    case kCopyBuilt:
    case kGotBuilt:
        break;
    default:
        return;
    }
    if (stage != kGotBuilt && readers.copyGroup) {
        S3RE_CALL(kEntryDestroy, DestroyStringMember14_450ae0)(frame->entry, nullptr);
    }
    Call(readers.gotDestroy, Address(frame->got));
}

void UpdateVisibleGroupSteps(UpdateFrame* frame, watcom::VectorBase* groups, std::uint32_t parent,
                             std::uint32_t found, std::uint32_t message, const UpdateReaders& readers,
                             volatile int* stage) {
    const std::uint32_t got = Call(readers.getGroup, message, Address(frame->got));
    *stage = kGotBuilt;
    std::uint32_t group = got;
    if (readers.copyGroup) {
        S3RE_CALL(kEntryCopy, Lobby_CGroupEntry_Copy)(frame->entry, nullptr, AsPointer(got));
        group = Address(frame->entry);
        *stage = kCopyBuilt;
    }
    const std::uint32_t text3 = Call(readers.getText3, message, Address(&frame->text3));
    *stage = kText3Built;
    const std::uint32_t text2 = Call(readers.getText2, message, Address(&frame->text2));
    *stage = kText2Built;
    const std::uint32_t text1 = Call(readers.getText1, message, Address(&frame->text1));
    *stage = kText1Built;
    const std::uint32_t at = S3RE_CALL(kGroupIndexCheck, watcom::LobbyGroupVector_FixIndex)(
        reinterpret_cast<watcom::VectorBase*>(groups), nullptr, parent);
    auto* const visible =
        &static_cast<GroupVisibleFields*>(AsPointer(groups->data + at * kGroupBytes))->visibleGroups;
    const std::uint32_t atVisible = S3RE_CALL(kGroupIndexCheck, watcom::LobbyGroupVector_FixIndex)(
        reinterpret_cast<watcom::VectorBase*>(visible), nullptr, found);
    const std::uint32_t target = visible->data + atVisible * kGroupBytes;
    // The message's fields, pushed as they are read: the update's arguments.
    const std::uint32_t count = Call(readers.getCount, message);
    const std::uint32_t field = Call(readers.getField, message);
    const std::uint32_t d12 = S3RE_CALL(kReadDword12, Lobby_ReadMessageDword12)(AsPointer(message), nullptr);
    const std::uint32_t d8 = S3RE_CALL(kReadDword8, Lobby_ReadMessageDword8)(AsPointer(message), nullptr);
    const std::uint32_t d4 = S3RE_CALL(kReadDword4, Lobby_ReadMessageDword4)(AsPointer(message), nullptr);
    S3RE_CALL(kGroupUpdate, Lobby_SetSessionFields)(
        AsPointer(target), nullptr, d4, reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(text1)),
        reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(text2)), text3, d8, d12,
        AsPointer(group), AsPointer(field), count);
    const std::uint32_t npos = msvc6::detail::Npos();
    *stage = kErasingText1;
    S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(&frame->text1), nullptr, 0,
                                                 npos);
    *stage = kText2Built;
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&frame->text1), nullptr, 1);
    *stage = kErasingText2;
    S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(&frame->text2), nullptr, 0,
                                                 npos);
    *stage = kText3Built;
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&frame->text2), nullptr, 1);
    *stage = kErasingText3;
    S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(&frame->text3), nullptr, 0,
                                                 npos);
    *stage = readers.copyGroup ? kCopyBuilt : kGotBuilt;
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&frame->text3), nullptr, 1);
    if (readers.copyGroup) {
        *stage = kGotBuilt;
        S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(
            reinterpret_cast<msvc6::String*>(frame->entry + kEntryHostOffset), nullptr);
    }
    *stage = kUpdateNone;
    S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(
        reinterpret_cast<msvc6::String*>(frame->got + kEntryHostOffset), nullptr);
}

void UpdateVisibleGroup(watcom::VectorBase* groups, std::uint32_t parent, std::uint32_t found,
                        std::uint32_t message, const UpdateReaders& readers) {
    UpdateFrame frame;
    volatile int stage = kUpdateNone;
    __try {
        UpdateVisibleGroupSteps(&frame, groups, parent, found, message, readers, &stage);
    } __finally {
        if (AbnormalTermination()) {
            UnwindUpdate(stage, &frame, readers);
        }
    }
}

}  // namespace

namespace {

std::uint32_t UpdateVisibleGroups(void* self, std::uint32_t sender, std::uint32_t message,
                                  const UpdateReaders& readers) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    if (sender != session->connectionArg) {
        AssertFailed({texts::kLpFromIsServer.c_str(), ConditionTemp::FromText, kThrowDataError, readers.senderLine,
                      ConditionTemp::FromText},
                     0);
    }
    watcom::VectorBase* const groups = VectorOf(session->groups11c);
    std::uint32_t length = groups->length;
    for (std::uint32_t i = 0; i < length; length = groups->length) {
        const std::uint32_t found = FindGroup(session, message, static_cast<std::int32_t>(i));
        if (found != kNotFound) {
            UpdateVisibleGroup(groups, i, found, message, readers);
        }
        ++i;
    }
    return length;
}

}  // namespace

S3RE_HOOK(0x005d8a50, LobbyClient_CLobbySession_vf36_sub48, TextReplyFn, Original_LobbyClient_CLobbySession_vf36_sub48,
          LobbyClient_CLobbySession_vf36_sub48);

// Purpose: probably the lobby server's update of a group: every group that
// shows it among its visible groups gets the new data.
std::uint32_t __fastcall LobbyClient_CLobbySession_vf36_sub48(void* self, void* /*edx*/, std::uint32_t sender,
                                                             std::uint32_t message) {
    return UpdateVisibleGroups(self, sender, message, kUpdateGroupReaders);
}

// CLobbySession::vf37_sub48 (0x005d9090) (sender, message) ret 8: as vf36
// (line 2102) with Lobby::CLMMessage33's readers (GetGroup 0x5eb670, its
// result destroyed by ~CGroupEntry 0x450ae0 and passed without a copy;
// GetText3 0x5eb490, GetText2 0x5eb2f0, GetText1 0x5eb1c0, GetCount
// 0x5eb9c0, Lobby_sub_5ebbb0).

S3RE_HOOK(0x005d9090, LobbyClient_CLobbySession_vf37_sub48, TextReplyFn, Original_LobbyClient_CLobbySession_vf37_sub48,
          LobbyClient_CLobbySession_vf37_sub48);

// Purpose: probably another group update from the lobby server (message
// 33), applied like vf36's to every group that shows the group.
std::uint32_t __fastcall LobbyClient_CLobbySession_vf37_sub48(void* self, void* /*edx*/, std::uint32_t sender,
                                                             std::uint32_t message) {
    return UpdateVisibleGroups(self, sender, message, kMessage33Readers);
}

// CLobbySession::vf21_sub48 (0x005d8580) (sender, message) ret 8 on the
// CLMMessageHandler base (r18-part6): ASSERT(lpFrom == lpServer) as in vf35
// (line 2065); then for each group i of the session (the length re-read):
// the message's group searched among group i's visible groups (FindGroup
// with a parent; here the first string is made by _Tidy(false)); when
// found: the visible group (base_index_check twice) gets
// CGroup::SetSettings78 (0x5dbf60) with the message's getters (0x5eb160,
// 0x5eb180, 0x5eb1a0: (dword4, dword8, dword12)). EAX: 0 without groups,
// else the handler's this.

namespace {

constexpr std::int32_t kGroupSettingsLine = 2065;  // vf21's ASSERT(lpFrom == lpServer)
constexpr std::uintptr_t kGroupSetSettings = 0x005dbf60;  // LobbyClient::CGroup::SetSettings78

}  // namespace

S3RE_HOOK(0x005d8580, LobbyClient_CLobbySession_vf21_sub48, TextReplyFn, Original_LobbyClient_CLobbySession_vf21_sub48,
          LobbyClient_CLobbySession_vf21_sub48);

// Purpose: probably the lobby server's new settings of a group: applied to
// every group that shows it among its visible groups.
std::uint32_t __fastcall LobbyClient_CLobbySession_vf21_sub48(void* self, void* /*edx*/, std::uint32_t sender,
                                                             std::uint32_t message) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    if (sender != session->connectionArg) {
        AssertFailed({texts::kLpFromIsServer.c_str(), ConditionTemp::FromText, kThrowDataError, kGroupSettingsLine,
                      ConditionTemp::FromText},
                     0);
    }
    watcom::VectorBase* const groups = VectorOf(session->groups11c);
    if (groups->length == 0) {
        return 0;
    }
    for (std::uint32_t i = 0; i < groups->length; ++i) {
        const std::uint32_t found = FindGroup(session, message, static_cast<std::int32_t>(i), true);
        if (found == kNotFound) {
            continue;
        }
        const std::uint32_t at = S3RE_CALL(kGroupIndexCheck, watcom::LobbyGroupVector_FixIndex)(
            reinterpret_cast<watcom::VectorBase*>(groups), nullptr, i);
        auto* const visible =
            &static_cast<GroupVisibleFields*>(AsPointer(groups->data + at * kGroupBytes))->visibleGroups;
        const std::uint32_t atVisible = S3RE_CALL(kGroupIndexCheck, watcom::LobbyGroupVector_FixIndex)(
            reinterpret_cast<watcom::VectorBase*>(visible), nullptr, found);
        const std::uint32_t target = visible->data + atVisible * kGroupBytes;
        const std::uint32_t d12 = S3RE_CALL(kReadDword12, Lobby_ReadMessageDword12)(AsPointer(message), nullptr);
        const std::uint32_t d8 = S3RE_CALL(kReadDword8, Lobby_ReadMessageDword8)(AsPointer(message), nullptr);
        const std::uint32_t d4 = S3RE_CALL(kReadDword4, Lobby_ReadMessageDword4)(AsPointer(message), nullptr);
        S3RE_CALL(kGroupSetSettings, LobbyClient_CGroup_SetSettings78)(AsPointer(target), nullptr, d4, d8, d12);
    }
    return Address(self);
}

// CLobbySession::vf27_sub48 (0x005d5360) (sender, message) ret 8 on the
// CLMMessageHandler base (r18-part6), the CLMRemoveGroupFromGroup handler:
// - ASSERT(lpFrom == lpServer) (line 1921; both strings default-constructed
//   by 0x407880, their first temporaries from the C string);
// - the parent group (CLMRemoveGroupFromGroup::GetDword4 0x5e4970) found
//   inline (FindGroup);
// - ASSERT(index != -1) (line 1924): the file string default-constructed
//   and assigned through two temporaries, the condition by string_from_cstr
//   (0x401a10); ThrowSyncError;
// - two strings "" (string_from_cstr), a local CGroupEntry, a local CGroup
//   (CGroup_full with GetDword8 0x5e4bc0's id); Lobby_sub_5dbb60 (&group)
//   on the parent (base_index_check (index)); the CGroup, the entry's host
//   string and both strings destroyed;
// - DebugLog "LOB: OnRemoveGroupFromGroup %i %i" (GetDword4, GetDword8; read
//   in the order GetDword8, GetDword4). EAX: GetDword4's (DebugLog is a
//   bare ret).

namespace {

constexpr std::int32_t kRemoveGroupLine = 1921;
constexpr std::int32_t kRemoveParentFoundLine = 1924;
S3RE_CODE_CONSTANT std::uintptr_t kRemoveParentId = S3RE_CODE(0x005e4970, Lobby_CLMRemoveGroupFromGroup_GetDword4);  // Lobby::CLMRemoveGroupFromGroup::GetDword4
constexpr std::uintptr_t kRemoveChildId = 0x005e4bc0;   // Lobby::CLMRemoveGroupFromGroup::GetDword8
constexpr std::uintptr_t kGroupRemoveVisible = 0x005dbb60;  // Lobby_sub_5dbb60 (const CGroup&)
constexpr std::uintptr_t kDebugLog = 0x00428720;

// An ASSERT whose file string is default-constructed and assigned through
// two temporaries and whose condition string comes from string_from_cstr
// (vf27's ASSERT(index != -1), vf22's third).
void AssertWithCStringCondition(const char* condition, std::uintptr_t thrower, std::int32_t line) {
    AssertFrame frame{};
    volatile int stage = kNone;
    __try {
        std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
        S3RE_CALL(kStringDefault, msvc6::String_Default)(reinterpret_cast<msvc6::String*>(&frame.file), nullptr,
                                                         reinterpret_cast<const std::uint8_t*>(&allocator));
        stage = kFileBuilt;
        AssignThroughTemporaries(&frame.file, &frame.fileFirst, &frame.fileSecond,
                                 texts::kLobbyClientSourceFile.c_str(), 0, true, kFileFirstBuilt, kFileSecondBuilt,
                                 kFileBuilt, &stage);
        stage = kFileDone;
        S3RE_CALL(kStringFromCString, msvc6::String_FromChars)(reinterpret_cast<msvc6::String*>(&frame.text),
                                                               nullptr, reinterpret_cast<const char*>(condition),
                                                               kAllChars);
        stage = kThrowing;
        reinterpret_cast<ThrowFn>(thrower)(&frame.text, &frame.file, line);
    } __finally {
        if (AbnormalTermination()) {
            UnwindAssert(stage, &frame);
        }
    }
}

struct RemoveFrame {
    msvc6::String first;   // +0x4c
    msvc6::String second;  // +0x3c
    std::uint8_t entry[0x48];
    std::uint8_t group[0x11c];
};

enum RemoveStage : int { kRemoveNone = -1, kRemoveFirst = 28, kRemoveSecond = 29, kRemoveEntry = 30, kRemoveGroup = 31 };

void RemoveFromParentSteps(RemoveFrame* frame, watcom::VectorBase* groups, std::uint32_t index,
                           std::uint32_t message, volatile int* stage) {
    const char* const empty = texts::kEmpty.c_str();
    S3RE_CALL(kStringFromCString, msvc6::String_FromChars)(
        reinterpret_cast<msvc6::String*>(&frame->first), nullptr, reinterpret_cast<const char*>(empty), kAllChars);
    *stage = kRemoveFirst;
    S3RE_CALL(kStringFromCString, msvc6::String_FromChars)(reinterpret_cast<msvc6::String*>(&frame->second),
                                                           nullptr, reinterpret_cast<const char*>(empty),
                                                           kAllChars);
    *stage = kRemoveSecond;
    const std::uint32_t entry =
        Address(S3RE_CALL(kEntryConstruct, Lobby_CGroupEntry_Construct)(frame->entry, nullptr));
    *stage = kRemoveEntry;
    const std::uint32_t id =
        S3RE_CALL(kRemoveChildId, Lobby_CLMRemoveGroupFromGroup_GetDword8)(AsPointer(message), nullptr);
    S3RE_CALL(kGroupConstruct, LobbyClient_CGroup_ConstructFull)(
        frame->group, nullptr, id, 0, Address(&frame->second), Address(&frame->first), 0, entry, 0, 0);
    *stage = kRemoveGroup;
    const std::uint32_t at = S3RE_CALL(kGroupIndexCheck, watcom::LobbyGroupVector_FixIndex)(
        reinterpret_cast<watcom::VectorBase*>(groups), nullptr, index);
    S3RE_CALL(kGroupRemoveVisible, Lobby_HideGroup)(AsPointer(groups->data + at * kGroupBytes), nullptr,
                                                    frame->group);
    *stage = kRemoveEntry;
    S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy)(frame->group, nullptr);
    *stage = kRemoveSecond;
    S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(
        reinterpret_cast<msvc6::String*>(frame->entry + kEntryHostOffset), nullptr);
    *stage = kRemoveFirst;
    S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame->second), nullptr);
    *stage = kRemoveNone;
    S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame->first), nullptr);
}

void RemoveFromParent(watcom::VectorBase* groups, std::uint32_t index, std::uint32_t message) {
    RemoveFrame frame;
    volatile int stage = kRemoveNone;
    __try {
        RemoveFromParentSteps(&frame, groups, index, message, &stage);
    } __finally {
        if (AbnormalTermination()) {
            switch (stage) {
            case kRemoveGroup:
                S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy)(frame.group, nullptr);
                [[fallthrough]];
            case kRemoveEntry:
                S3RE_CALL(kEntryDestroy, DestroyStringMember14_450ae0)(frame.entry, nullptr);
                [[fallthrough]];
            case kRemoveSecond:
                S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame.second),
                                                                 nullptr);
                [[fallthrough]];
            case kRemoveFirst:
                S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&frame.first),
                                                                 nullptr);
                break;
            default:
                break;
            }
        }
    }
}

}  // namespace

S3RE_HOOK(0x005d5360, LobbyClient_CLobbySession_vf27_sub48, TextReplyFn, Original_LobbyClient_CLobbySession_vf27_sub48,
          LobbyClient_CLobbySession_vf27_sub48);

// Purpose: the lobby server removed a group from another group: the parent
// group (in the session's list) forgets it.
std::uint32_t __fastcall LobbyClient_CLobbySession_vf27_sub48(void* self, void* /*edx*/, std::uint32_t sender,
                                                             std::uint32_t message) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    if (sender != session->connectionArg) {
        AssertSite site{texts::kLpFromIsServer.c_str(), ConditionTemp::FromText, kThrowDataError, kRemoveGroupLine,
                        ConditionTemp::FromText};
        site.stringsByDefault = true;
        AssertFailed(site, 0);
    }
    const std::uint32_t index = FindGroup(session, message, -1, false, kRemoveParentId);
    if (index == kNotFound) {
        AssertWithCStringCondition(texts::kIndexFound.c_str(), kThrowSyncError, kRemoveParentFoundLine);
    }
    RemoveFromParent(VectorOf(session->groups11c), index, message);
    const std::uint32_t child =
        S3RE_CALL(kRemoveChildId, Lobby_CLMRemoveGroupFromGroup_GetDword8)(AsPointer(message), nullptr);
    const std::uint32_t parent =
        S3RE_CALL(kRemoveParentId, Lobby_CLMRemoveGroupFromGroup_GetDword4)(AsPointer(message), nullptr);
    using DebugLogFn = void(__cdecl*)(const char* format, ...);
    S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, DebugLogFn)(texts::kLogRemoveGroupFromGroup.c_str(), parent, child);
    return parent;  // DebugLog is a bare ret: EAX is still GetDword4's
}

// CLobbySession::vf22_sub48 (0x005cd310) (sender, message) ret 8 on the
// CLMMessageHandler base (r18-part6), the lobby server list's answer to the
// logon:
// - ASSERT(lpFrom == lpServer) (line 1502; strings by _Tidy(false), their
//   allocator bytes uninitialized frame bytes);
// - ASSERT(bProtocolPending) (+0x7d, the logon running; line 1503; strings
//   default-constructed);
// - ASSERT(! bProtocolAnswerReceived) (+0x7e; line 1504; the file string
//   through temporaries, the condition by string_from_cstr);
// - the protocol's Update_608ec0 (sender) on the connection (+0x54); +0x7e =
//   1; the server list (CLMLobbyServerList::GetServers 0x5e1710 into a
//   local, destroyed by 0x5dd9c0) assigned to +0xdc (0x5df650); for each
//   player of the protocol (GetPlayerCount 0x608f70, re-read; signed):
//   Update_608ea0 (GetPlayerKeyAt 0x608f80 (i)); +0x58 = 0. EAX: the last
//   GetPlayerCount.

namespace {

constexpr std::int32_t kServerListLine = 1502;
constexpr std::int32_t kProtocolPendingLine = 1503;
constexpr std::int32_t kAnswerReceivedLine = 1504;
constexpr std::uintptr_t kProtocolUpdateSender = 0x00608ec0;  // Lobby::CLobbyProtocol::Update_608ec0
constexpr std::uintptr_t kGetServers = 0x005e1710;     // Lobby::CLMLobbyServerList::GetServers (hidden result)
constexpr std::uintptr_t kServersAssign = 0x005df650;  // WCValOrderedVector<CServerData>::operator=
constexpr std::uintptr_t kServersDestroy = 0x005dd9c0;  // ~WCValOrderedVector<CServerData>
constexpr std::uintptr_t kPlayerCount = 0x00608f70;    // Lobby::CLobbyProtocol::GetPlayerCount
constexpr std::uintptr_t kPlayerKeyAt = 0x00608f80;    // Lobby::CLobbyProtocol::GetPlayerKeyAt
constexpr std::uintptr_t kProtocolUpdatePlayer = 0x00608ea0;  // Lobby::CLobbyProtocol::Update_608ea0


void TakeServers(LobbySession* session, std::uint32_t message) {
    watcom::VectorBase local;
    const std::uint32_t servers =
        S3RE_CALL_AS(kGetServers, Lobby_CLMLobbyServerList_GetServers, Fn1)(message, nullptr, Address(&local));
    __try {
        S3RE_CALL(kServersAssign, watcom::VectorAssignFull_5df650)(VectorOf(session->serverData), nullptr,
                                                                   servers);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kServersDestroy, watcom::ElementVectorDestructor_5dd9c0)(
                reinterpret_cast<watcom::VectorBase*>(&local), nullptr);
        }
    }
    S3RE_CALL(kServersDestroy, watcom::ElementVectorDestructor_5dd9c0)(
        reinterpret_cast<watcom::VectorBase*>(&local), nullptr);
}

}  // namespace

S3RE_HOOK(0x005cd310, LobbyClient_CLobbySession_vf22_sub48, TextReplyFn, Original_LobbyClient_CLobbySession_vf22_sub48,
          LobbyClient_CLobbySession_vf22_sub48);

// Purpose: the lobby server's answer to the logon (its server list): stores
// the servers and updates the protocol's players.
std::uint32_t __fastcall LobbyClient_CLobbySession_vf22_sub48(void* self, void* /*edx*/, std::uint32_t sender,
                                                             std::uint32_t message) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    if (sender != session->connectionArg) {
        AssertFailed({texts::kLpFromIsServer.c_str(), ConditionTemp::FromText, kThrowDataError, kServerListLine,
                      ConditionTemp::FromText},
                     0);
    }
    if (session->protocolPending == 0) {
        AssertSite site{texts::kProtocolPending.c_str(), ConditionTemp::FromText, kThrowDataError,
                        kProtocolPendingLine, ConditionTemp::FromText};
        site.stringsByDefault = true;
        AssertFailed(site, 0);
    }
    if (session->answerReceived != 0) {
        AssertWithCStringCondition(texts::kNotAnswerReceived.c_str(), kThrowDataError, kAnswerReceivedLine);
    }
    S3RE_CALL(kProtocolUpdateSender, Lobby_CLobbyProtocol_Update_608ec0)(AsPointer(session->connection), nullptr,
                                                                         sender);
    session->answerReceived = 1;
    TakeServers(session, message);
    std::uint32_t count =
        S3RE_CALL(kPlayerCount, Lobby_CLobbyProtocol_GetPlayerCount)(AsPointer(session->connection), nullptr);
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(count); ++i) {
        S3RE_CALL(kProtocolUpdatePlayer, Lobby_CLobbyProtocol_Update_608ea0)(
            AsPointer(session->connection), nullptr,
            S3RE_CALL(kPlayerKeyAt, Lobby_CLobbyProtocol_GetPlayerKeyAt)(AsPointer(session->connection), nullptr,
                                                                         static_cast<std::uint32_t>(i)));
        count =
            S3RE_CALL(kPlayerCount, Lobby_CLobbyProtocol_GetPlayerCount)(AsPointer(session->connection), nullptr);
    }
    session->connectionArg = 0;
    return count;
}

// CLobbySession::vf29_sub48 (0x005ccc50) (sender, message) ret 8 on the
// CLMMessageHandler base (r18-part6), the index server's answer to the
// logon (CLMMessage18):
// - ASSERT(bIndexServer) (+0x114; line 1474; strings by _Tidy(false));
// - ASSERT(lpServer == NULL) (+0x58; line 1475; strings default-constructed);
// - ASSERT(bProtocolPending) (+0x7d; line 1476; default-constructed);
// - ASSERT(! bProtocolAnswerReceived) (+0x7e; line 1477; both strings by
//   string_from_cstr);
// - the protocol's Update_608ec0 (sender); +0x7e = 1; +0x80 = 102; +0xd8 =
//   CLMMessage18::GetDword4 (0x5e83f0); three lists into locals assigned to
//   +0x84 (0x5e8640, operator= 0x5df2b0, ~ 0x44c980), +0xa0 (0x5e8a40,
//   0x5df2b0, ~ 0x409d50), +0xbc (0x5e9220, 0x5de1a0, ~ 0x44caa0); +0x58 =
//   the sender; for each player of the protocol (GetPlayerCount re-read,
//   signed): Update_608ea0 (GetPlayerKeyAt (i)), unless +0xd8 is 0 and the
//   key (read once more for the check) is the sender. EAX: the last
//   GetPlayerCount.

namespace {

constexpr std::int32_t kIndexServerLine = 1474;
constexpr std::int32_t kNoServerLine = 1475;
constexpr std::int32_t kLogonPendingLine = 1476;
constexpr std::int32_t kLogonAnsweredLine = 1477;
constexpr std::uint32_t kLogonAnswerState = 102;  // +0x80 after the answer (meaning not known)


struct ListReader {
    std::uintptr_t read;     // hidden result
    std::uintptr_t assign;   // operator= on the session's list
    std::uintptr_t destroy;  // the local's destructor
};
S3RE_CODE_CONSTANT ListReader kList84{S3RE_CODE(0x005e8640, Lobby_CLMMessage18_GetSortedTexts), S3RE_CODE(0x005df2b0, VectorAssignFull_5df2b0), S3RE_CODE(0x0044c980, StringVectorDestructor_44c980)};
S3RE_CODE_CONSTANT ListReader kListA0{S3RE_CODE(0x005e8a40, Lobby_CLMMessage18_GetEntryTexts), S3RE_CODE(0x005df2b0, VectorAssignFull_5df2b0), S3RE_CODE(0x00409d50, StringVectorDestructor_409d50)};
S3RE_CODE_CONSTANT ListReader kListBc{S3RE_CODE(0x005e9220, Lobby_CLMMessage18_GetEntryIds), S3RE_CODE(0x005de1a0, DwordVector_AssignFull_5de1a0), S3RE_CODE(0x0044caa0, VectorDestructor_44caa0)};
constexpr std::uintptr_t kAnswerDword4 = 0x005e83f0;  // Lobby::CLMMessage18::GetDword4

void TakeList(watcom::VectorBase* target, std::uint32_t message, const ListReader& reader) {
    watcom::VectorBase local;
    const std::uint32_t list = Call(reader.read, message, Address(&local));
    __try {
        Call(reader.assign, Address(target), list);
    } __finally {
        if (AbnormalTermination()) {
            Call(reader.destroy, Address(&local));
        }
    }
    Call(reader.destroy, Address(&local));
}

// An ASSERT with both strings from string_from_cstr (vf29's fourth).
void AssertBothCStrings(const char* condition, std::uintptr_t thrower, std::int32_t line) {
    msvc6::String file;
    msvc6::String text;
    volatile int stage = kFindNone;
    __try {
        S3RE_CALL(kStringFromCString, msvc6::String_FromChars)(
            reinterpret_cast<msvc6::String*>(&file), nullptr,
            reinterpret_cast<const char*>(texts::kLobbyClientSourceFile.c_str()), kAllChars);
        stage = 0;
        S3RE_CALL(kStringFromCString, msvc6::String_FromChars)(
            reinterpret_cast<msvc6::String*>(&text), nullptr, reinterpret_cast<const char*>(condition), kAllChars);
        stage = 1;
        reinterpret_cast<ThrowFn>(thrower)(&text, &file, line);
    } __finally {
        if (AbnormalTermination()) {
            if (stage >= 1) {
                S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&text), nullptr);
            }
            if (stage >= 0) {
                S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&file), nullptr);
            }
        }
    }
}

}  // namespace

S3RE_HOOK(0x005ccc50, LobbyClient_CLobbySession_vf29_sub48, TextReplyFn, Original_LobbyClient_CLobbySession_vf29_sub48,
          LobbyClient_CLobbySession_vf29_sub48);

// Purpose: the index server's answer to the logon: stores its lists, makes
// the sender the session's server and updates the protocol's players.
std::uint32_t __fastcall LobbyClient_CLobbySession_vf29_sub48(void* self, void* /*edx*/, std::uint32_t sender,
                                                             std::uint32_t message) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    if (session->indexServer == 0) {
        AssertFailed({texts::kIndexServer.c_str(), ConditionTemp::FromText, kThrowDataError, kIndexServerLine,
                      ConditionTemp::FromText},
                     0);
    }
    if (session->connectionArg != 0) {
        AssertSite site{texts::kNoServer.c_str(), ConditionTemp::FromText, kThrowDataError, kNoServerLine,
                        ConditionTemp::FromText};
        site.stringsByDefault = true;
        AssertFailed(site, 0);
    }
    if (session->protocolPending == 0) {
        AssertSite site{texts::kProtocolPending.c_str(), ConditionTemp::FromText, kThrowDataError,
                        kLogonPendingLine, ConditionTemp::FromText};
        site.stringsByDefault = true;
        AssertFailed(site, 0);
    }
    if (session->answerReceived != 0) {
        AssertBothCStrings(texts::kNotAnswerReceived.c_str(), kThrowDataError, kLogonAnsweredLine);
    }
    S3RE_CALL(kProtocolUpdateSender, Lobby_CLobbyProtocol_Update_608ec0)(AsPointer(session->connection), nullptr,
                                                                         sender);
    session->answerReceived = 1;
    session->answerCode = kLogonAnswerState;
    session->patchDword = S3RE_CALL(kAnswerDword4, Lobby_CLMMessage18_GetDword4)(AsPointer(message), nullptr);
    TakeList(VectorOf(session->patchFiles), message, kList84);
    TakeList(VectorOf(session->patchVersions), message, kListA0);
    TakeList(VectorOf(session->patchIds), message, kListBc);
    session->connectionArg = sender;
    std::uint32_t count =
        S3RE_CALL(kPlayerCount, Lobby_CLobbyProtocol_GetPlayerCount)(AsPointer(session->connection), nullptr);
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(count); ++i) {
        const std::uint32_t at = static_cast<std::uint32_t>(i);
        if (session->patchDword != 0 || S3RE_CALL(kPlayerKeyAt, Lobby_CLobbyProtocol_GetPlayerKeyAt)(
                                            AsPointer(session->connection), nullptr, at) != sender) {
            S3RE_CALL(kProtocolUpdatePlayer, Lobby_CLobbyProtocol_Update_608ea0)(
                AsPointer(session->connection), nullptr,
                S3RE_CALL(kPlayerKeyAt, Lobby_CLobbyProtocol_GetPlayerKeyAt)(AsPointer(session->connection),
                                                                             nullptr, at));
        }
        count =
            S3RE_CALL(kPlayerCount, Lobby_CLobbyProtocol_GetPlayerCount)(AsPointer(session->connection), nullptr);
    }
    return count;
}

// CLobbySession::vf18_sub48 (0x005d2420) (sender, message) ret 8 on the
// CLMMessageHandler base (r18-part6), the chat response (CLMMessage35):
// ASSERT(lpFrom == lpServer) (line 1760; strings by _Tidy(false)); then for
// i = 0, 1, ...: the message's texts (GetTexts 0x5e2cf0 into a local; its
// length read, the local's vtable set to WCOrderedVectorBase<String> and
// 0x44cf50 called); while i is below that length: the texts again (a
// local), a local CChatMessage (0x5dc210 (the message's id, 0, &text i
// (IndexCheck 0x428c80), 0)) handed to CLobbySession::AddChatMessage on the session and
// destroyed (0x5dc350), the local's base destructor (vtable
// WCVectorBase<String>, 0x414770); the texts a third time (a local):
// DebugLog "LOB: Chat Response: %s" (text i or ""), the local destroyed
// inline (vtable WCBareVectorBase<String>; with a block: the error hook,
// ~string of the `filled` (signed) elements, operator delete; vtable
// WCExcept). EAX: the last 0x44cf50's.

namespace {

constexpr std::int32_t kChatResponseLine = 1760;
std::uint32_t g_textsLengthEax = 0;  // the last 0x44cf50's EAX (vf18 returns it)
constexpr std::uintptr_t kChatGetTexts = 0x005e2cf0;      // Lobby::CLMMessage35::GetTexts (hidden result)
constexpr std::uintptr_t kOrderedBaseDestroy = 0x0044cf50;  // ~WCBareVectorBase<String> (the 44cf50 one)
constexpr std::uintptr_t kStringIndexCheck = 0x00428c80;  // WCValOrderedVector<String>::IndexCheck
constexpr std::uintptr_t kChatConstruct = 0x005dc210;     // LobbyClient::CChatMessage::CChatMessage
constexpr std::uintptr_t kChatDestroy = 0x005dc350;       // ~CChatMessage
constexpr std::uintptr_t kSessionTakeChat = 0x005cbd00;   // CLobbySession::AddChatMessage (on the session)
S3RE_CODE_CONSTANT std::uintptr_t kTextsInlineDestroy = S3RE_CODE(0x00423a10, WCSkipNonTempBase_Destroy);  // the EH map's action during the inline destruction
constexpr std::uint32_t kStringBytes = 16;

std::uint32_t TextsLength(std::uint32_t message) {
    watcom::VectorBase local;
    const auto* const texts = static_cast<const watcom::VectorBase*>(AsPointer(
        Address(S3RE_CALL(kChatGetTexts, Lobby_CLMMessage35_GetTexts)(AsPointer(message), nullptr, &local))));
    const std::uint32_t length = texts->length;
    local.vtable = vtables::kWCOrderedVectorBase_String;
    g_textsLengthEax = S3RE_CALL(kOrderedBaseDestroy, watcom::StringVectorDestructor_44cf50)(
        reinterpret_cast<watcom::VectorBase*>(&local), nullptr);
    return length;
}

void HandOutChat(LobbySession* session, std::uint32_t message, std::uint32_t i) {
    watcom::VectorBase texts;
    std::uint8_t chat[0x20];
    volatile int stage = -1;
    __try {
        const std::uint32_t list =
            Address(S3RE_CALL(kChatGetTexts, Lobby_CLMMessage35_GetTexts)(AsPointer(message), nullptr, &texts));
        stage = 10;
        const auto* const v = static_cast<const watcom::VectorBase*>(AsPointer(list));
        const std::uint32_t at = S3RE_CALL(kStringIndexCheck, WCValOrderedVector_String_IndexCheck)(
            reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(list)), nullptr, i);
        const std::uint32_t text = v->data + at * kStringBytes;
        const std::uint32_t id = S3RE_CALL(kReadMessageDword, Lobby_ReadMessageDword)(AsPointer(message), nullptr);
        const std::uint32_t made = S3RE_CALL(kChatConstruct, LobbyClient_CChatMessage_ConstructFull)(
            chat, nullptr, id, 0, reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(text)), 0);
        stage = 11;
        S3RE_CALL(kSessionTakeChat, LobbyClient_CLobbySession_AddChatMessage)(
            reinterpret_cast<lobby::LobbySession*>(session), nullptr, made);
        stage = 10;
        S3RE_CALL(kChatDestroy, LobbyClient_CChatMessage_Destroy)(chat, nullptr);
        stage = -1;
    } __finally {
        if (AbnormalTermination()) {
            if (stage == 11) {
                S3RE_CALL(kChatDestroy, LobbyClient_CChatMessage_Destroy)(chat, nullptr);
            }
            if (stage >= 10) {
                S3RE_CALL(kStringVectorDestroy, watcom::StringVectorDestructor_409d50)(
                    reinterpret_cast<watcom::VectorBase*>(&texts), nullptr);
            }
        }
    }
    texts.vtable = vtables::kWCVectorBase_String;
    S3RE_CALL(kStringBareDestroy, watcom::StringVectorDestructor_414770)(
        reinterpret_cast<watcom::VectorBase*>(&texts), nullptr);
}

void LogChat(std::uint32_t message, std::uint32_t i) {
    watcom::VectorBase texts;
    volatile int stage = -1;
    __try {
        const std::uint32_t list =
            Address(S3RE_CALL(kChatGetTexts, Lobby_CLMMessage35_GetTexts)(AsPointer(message), nullptr, &texts));
        stage = 12;
        const auto* const v = static_cast<const watcom::VectorBase*>(AsPointer(list));
        const std::uint32_t at = S3RE_CALL(kStringIndexCheck, WCValOrderedVector_String_IndexCheck)(
            reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(list)), nullptr, i);
        const char* text = static_cast<const msvc6::String*>(AsPointer(v->data + at * kStringBytes))->ptr;
        if (text == nullptr) {
            text = g_stringNullBuffer.get();  // "" (0x6553a0)
        }
        using DebugLogFn = void(__cdecl*)(const char* format, ...);
        S3RE_CALL_AS(0x00428720, Hooked_DebugLog, DebugLogFn)(texts::kLogChatResponse.c_str(), text);
        // The local's destruction, inlined.
        texts.vtable = vtables::kWCBareVectorBase_String;
        stage = 13;
        if (texts.data != 0) {
            S3RE_CALL_AS(kErrorHook, NoOp, Fn0)(Address(&texts), nullptr);
            for (std::int32_t k = 0; k < texts.filled; ++k) {
                S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(
                    reinterpret_cast<msvc6::String*>(
                        static_cast<std::uintptr_t>(texts.data + static_cast<std::uint32_t>(k) * kStringBytes)),
                    nullptr);
            }
            msvc6::GameOperatorDelete(AsPointer(texts.data));
        }
        stage = -1;
        texts.vtable = vtables::kWCExcept;
    } __finally {
        if (AbnormalTermination() && stage >= 12) {
            Call(stage == 13 ? kTextsInlineDestroy : kStringVectorDestroy, Address(&texts));
        }
    }
}

}  // namespace

// Verified by LobbyGroupIds_MatchOriginal (r19-part6: the earlier hang was
// the test's double throw during unwinding, now one throw per run).
S3RE_HOOK(0x005d2420, LobbyClient_CLobbySession_vf18_sub48, TextReplyFn, Original_LobbyClient_CLobbySession_vf18_sub48,
          LobbyClient_CLobbySession_vf18_sub48);

// Purpose: the lobby server's chat response: each of its texts becomes a
// chat message for the session (and is logged).
std::uint32_t __fastcall LobbyClient_CLobbySession_vf18_sub48(void* self, void* /*edx*/, std::uint32_t sender,
                                                             std::uint32_t message) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    if (sender != session->connectionArg) {
        AssertFailed({texts::kLpFromIsServer.c_str(), ConditionTemp::FromText, kThrowDataError, kChatResponseLine,
                      ConditionTemp::FromText},
                     0);
    }
    for (std::uint32_t i = 0; i < TextsLength(message); ++i) {
        HandOutChat(session, message, i);
        LogChat(message, i);
    }
    return g_textsLengthEax;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyTextReply: the handler on a random session in the scene kit's scene
// (self = scene +0x48). Stubs: ReadMessageDword (the asked id 2 times in 3),
// GetText (a random string over a scene buffer), GetTextList (a random
// vector header in the local), the vector members, ThrowDataError (always
// throws a game C++ exception); any stub may throw. The string members run
// for real on the scene heap. The sender is the server 4 times in 5.
// Compared (scene::Same): EAX, the exception, the stub calls, the heap log
// and arena (the assertion's strings), the scene.

namespace {

constexpr std::uint32_t kMessageAt = 0x3000;
constexpr std::uint32_t kTextBufferAt = 0x3100;
constexpr std::uint32_t kNameBufferAt = 0x3200;
constexpr std::uint32_t kCountFrozen = 0xFF;

std::uint32_t g_calls = 0;
std::uint32_t g_throwAt = 0;

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

void ThrowGameException() {
    // One throw per run: a stub reaching g_throwAt while an earlier throw
    // (an assertion or the index check) unwinds would end in terminate().
    g_throwAt = 0;
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(&thrown,
        reinterpret_cast<const void*>(throw_info::kCHResultPointer));
}

void MaybeThrow() {
    if (++g_calls == g_throwAt) {
        ThrowGameException();
    }
}

// A random string: null, or over a scene buffer (count byte, characters, a
// zero at or after its length).
void PutRandomString(msvc6::String* string, std::uint32_t bufferAt) {
    test::Rng& rng = test::scene::Current().rng;
    string->allocator = static_cast<std::uint8_t>(rng.Next32());
    if (rng.Chance(1, 5)) {
        string->ptr = nullptr;
        string->len = 0;
    } else {
        std::uint8_t* const buffer = test::scene::ScenePtr(bufferAt);
        buffer[0] = rng.Chance(1, 3) ? 0 : (rng.Chance(1, 4) ? kCountFrozen : static_cast<std::uint8_t>(rng.Below(4)));
        const std::uint32_t length = rng.Below(20);
        const std::uint32_t zeroAt = length + (rng.Chance(1, 4) ? rng.Below(4) : 0);
        for (std::uint32_t i = 0; i < zeroAt; ++i) {
            buffer[1 + i] = static_cast<std::uint8_t>(1 + rng.Below(255));
        }
        buffer[1 + zeroAt] = 0;
        string->ptr = reinterpret_cast<char*>(buffer + 1);
        string->len = length;
    }
    string->res = string->len + rng.Below(8);
}

void InstallStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    stubs.Install<1, kThrowDataError>([](CGameData*, std::uint32_t, A) -> std::uint32_t {
        ++g_calls;
        ThrowGameException();
        return 0;
    });
    stubs.Install<0, kReadMessageDword>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return rng.Chance(2, 3) ? test::scene::Get32(offsetof(LobbySession, textId)) : rng.Next32();
    });
    stubs.Install<1, kGetText>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        PutRandomString(static_cast<msvc6::String*>(AsPointer(a[0])), kTextBufferAt);
        return a[0];
    });
    stubs.Install<1, kGetTextList>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        auto* const v = static_cast<watcom::VectorBase*>(AsPointer(a[0]));
        v->vtable = rng.Next32();
        v->unk04 = rng.Next32();
        v->data = rng.Chance(1, 3) ? 0 : rng.Next32();
        v->capacity = rng.Next32();
        v->filled = static_cast<std::int32_t>(rng.Below(5));
        v->length = rng.Below(5);
        v->grow = rng.Next32();
        return a[0];
    });
    stubs.Install<1, kStringVectorResize>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return rng.Chance(1, 3) ? 0u : rng.Next32();
    });
    stubs.Install<1, kStringVectorBaseCopy>([](CGameData* w, std::uint32_t self, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        auto* const v = static_cast<watcom::VectorBase*>(AsPointer(Address(w) + self));
        if (Address(v) - Address(w) < test::scene::kSceneBytes) {
            v->data = rng.Chance(1, 3) ? 0 : rng.Next32();
        }
        return rng.Next32();
    });
    stubs.Install<0, kStringBareDestroy>(plain);
    stubs.Install<0, kStringVectorDestroy>(plain);
}

void Compare(test::Context& ctx, void* fn, int cases) {
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        // The session's text: null or over a scene buffer.
        if (rng.Chance(1, 4)) {
            session->text.ptr = nullptr;
            session->text.len = 0;
        } else {
            std::uint8_t* const buffer = initial.data() + kNameBufferAt;
            buffer[0] = rng.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(rng.Next32());
            session->text.len = rng.Below(16);
            buffer[1 + session->text.len] = 0;
            session->text.ptr = reinterpret_cast<char*>(test::scene::SceneAt(kNameBufferAt + 1));
            session->text.res = session->text.len + rng.Below(8);
        }
        const std::uint32_t sender = rng.Chance(4, 5) ? session->connectionArg : rng.Next32();
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(8) : 0;
        auto run = [&](void* f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            return test::scene::Run(initial.data(), options, [&] {
                return reinterpret_cast<TextReplyFn>(f)(test::scene::ScenePtr(offsetof(LobbySession, vtable48)),
                                                        nullptr, sender, test::scene::SceneAt(kMessageAt));
            }, &stubs);
        };
        const test::scene::Result a = run(reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf34_sub48));
        const test::scene::Result b = run(fn);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "vf34_sub48", i)) {
            return;
        }
    }
}

// Wrong: the arguments' length always copied.
std::uint32_t __fastcall WrongTextReply(void* self, void* edx, std::uint32_t sender, std::uint32_t message) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    const std::uint32_t eax = LobbyClient_CLobbySession_vf34_sub48(self, edx, sender, message);
    if (VectorOf(session->textArguments)->data == 0) {
        VectorOf(session->textArguments)->length = 1;
    }
    return eax;
}

// LobbyGroupVisible: AddVisibleGroup on a random CGroup in the scene; the
// vector's vtable the kit's logging one (slot 3 returns found 1 time in 3
// and writes a random index), insertAt and ThrowSyncError stubs (the
// latter always throws), the string members for real. Compared as above.
void CompareAddVisible(test::Context& ctx, void* fn, int cases) {
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(kFindSlot * 4, 3);
    state.thisResult = [](int, std::uint32_t, std::uint32_t* args) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        *static_cast<std::uint32_t*>(AsPointer(args[2])) = rng.Next32();
        return rng.Chance(1, 3) ? (rng.Next32() | 1) : 0u;
    };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const fields = reinterpret_cast<GroupVisibleFields*>(initial.data());
        fields->visibleGroups.vtable = test::scene::ThisVtableAddress();
        fields->visibleGroups.length = rng.Chance(1, 3) ? 0 : rng.Next32();
        const std::uint32_t group = rng.Chance(1, 2) ? test::scene::SceneAt(0x2000) : rng.Next32();
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 4) ? 1 + rng.Below(4) : 0;
        auto run = [&](void* f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            using A = const std::uint32_t*;
            stubs.Install<1, kThrowSyncError>([](CGameData*, std::uint32_t, A) -> std::uint32_t {
                ++g_calls;
                ThrowGameException();
                return 0;
            });
            stubs.Install<2, kGroupInsertAt>([](CGameData*, std::uint32_t, A) {
                MaybeThrow();
                return test::scene::Current().rng.Next32();
            });
            return test::scene::Run(initial.data(), options, [&] {
                return reinterpret_cast<AddVisibleGroupFn>(f)(test::scene::ScenePtr(0), nullptr, group);
            }, &stubs);
        };
        const test::scene::Result a = run(reinterpret_cast<void*>(Original_LobbyClient_CGroup_AddVisibleGroup));
        const test::scene::Result b = run(fn);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "AddVisibleGroup", i)) {
            return;
        }
    }
}

// Wrong: the insertion position searched also in an empty vector.
std::uint32_t __fastcall WrongAddVisible(void* self, void* edx, std::uint32_t group) {
    watcom::VectorBase* const groups = &static_cast<GroupVisibleFields*>(self)->visibleGroups;
    if (groups->length == 0) {
        std::uint32_t position = 0;
        Find(groups, group, kFindInsert, &position);
        return Call(kGroupInsertAt, Address(groups), position, group);
    }
    return LobbyClient_CGroup_AddVisibleGroup(self, edx, group);
}

}  // namespace

S3RE_TEST(LobbyGroupVisible_MatchOriginal) {
    CompareAddVisible(ctx, reinterpret_cast<void*>(&LobbyClient_CGroup_AddVisibleGroup), 3000);
}

S3RE_TEST(LobbyGroupVisible_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAddVisible(probe, reinterpret_cast<void*>(&WrongAddVisible), 300);
    S3RE_EXPECT(probe.failures() > 0);
}

namespace {

// LobbyGroupStatus: vf31_sub48 on a random session (self = scene +0x48);
// the groups vector (length 0..4, capacity sometimes 0) with the kit's
// logging vtable; stubs for the hook, resize, the flags (bit 7 half the
// time; sometimes the length set to 0 or 9 in passing, reaching the
// inlined operator[]'s other paths), the status reader, SetBlock84 and
// ThrowDataError. Compared as above.
void CompareGroupStatus(test::Context& ctx, void* fn, int cases) {
    test::scene::ThisSlot(0x04, 1);
    test::scene::Current().thisResult = [](int, std::uint32_t, std::uint32_t*) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        VectorOf(session->groups11c)->vtable = test::scene::ThisVtableAddress();
        VectorOf(session->groups11c)->data = rng.Chance(1, 6) ? 0 : test::scene::SceneAt(0x1000);
        VectorOf(session->groups11c)->length = rng.Below(5);
        VectorOf(session->groups11c)->capacity = rng.Chance(1, 2) ? 0 : rng.Next32();
        const std::uint32_t sender = rng.Chance(5, 6) ? session->connectionArg : rng.Next32();
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 4) ? 1 + rng.Below(10) : 0;
        auto run = [&](void* f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            using A = const std::uint32_t*;
            auto plain = [](CGameData*, std::uint32_t, A) {
                MaybeThrow();
                return test::scene::Current().rng.Next32();
            };
            stubs.Install<1, kThrowDataError>([](CGameData*, std::uint32_t, A) -> std::uint32_t {
                ++g_calls;
                ThrowGameException();
                return 0;
            });
            stubs.Install<0, kErrorHook>(plain);
            stubs.Install<1, kGroupResize>([](CGameData*, std::uint32_t, A) {
                MaybeThrow();
                test::Rng& r = test::scene::Current().rng;
                return r.Chance(1, 2) ? 0u : r.Next32();
            });
            stubs.Install<0, kGroupFlags>([](CGameData*, std::uint32_t, A) {
                MaybeThrow();
                test::Rng& r = test::scene::Current().rng;
                if (r.Chance(1, 8)) {
                    test::scene::Put32(offsetof(LobbySession, groups11c) + offsetof(watcom::VectorBase, length),
                                       r.Chance(1, 2) ? 0u : 9u);
                }
                return r.Next32();
            });
            stubs.Install<1, kReadPlayerStatus>(plain);
            stubs.Install<1, kGroupSetBlock84>(plain);
            return test::scene::Run(initial.data(), options, [&] {
                return reinterpret_cast<TextReplyFn>(f)(test::scene::ScenePtr(offsetof(LobbySession, vtable48)),
                                                        nullptr, sender, test::scene::SceneAt(kMessageAt));
            }, &stubs);
        };
        const test::scene::Result a = run(reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf31_sub48));
        const test::scene::Result b = run(fn);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "vf31_sub48", i)) {
            return;
        }
    }
}

// Wrong: the assertion's line off by one.
std::uint32_t __fastcall WrongGroupStatus(void* self, void* edx, std::uint32_t sender, std::uint32_t message) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    if (sender != session->connectionArg) {
        AssertFailed({texts::kLpFromIsServer.c_str(), ConditionTemp::TidyAssign, kThrowDataError,
                      kGroupStatusLine + 1},
                     static_cast<std::uint8_t>(sender));
    }
    return LobbyClient_CLobbySession_vf31_sub48(self, edx, sender, message);
}

}  // namespace

S3RE_TEST(LobbyGroupStatus_MatchOriginal) {
    CompareGroupStatus(ctx, reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf31_sub48), 3000);
}

S3RE_TEST(LobbyGroupStatus_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareGroupStatus(probe, reinterpret_cast<void*>(&WrongGroupStatus), 300);
    S3RE_EXPECT(probe.failures() > 0);
}

namespace {

// LobbyGroupIds: vf35_sub48 on a random session (self = scene +0x48); the
// groups vector with the kit's logging vtable (slot 3 finds 1 time in 2
// and writes a random index), stubs for the entry (a random host string
// over a scene buffer), the CGroup, the message readers, the index check,
// the id list, both throwers; the string members for real. Compared as
// above.
void CompareGroupIds(test::Context& ctx, void* original, void* fn, int cases) {
    test::scene::ThisSlot(kFindSlot * 4, 3);
    test::scene::Current().thisResult = [](int, std::uint32_t, std::uint32_t* args) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        *static_cast<std::uint32_t*>(AsPointer(args[2])) = rng.Next32();
        return rng.Chance(1, 2) ? (rng.Next32() | 1) : 0u;
    };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        VectorOf(session->groups11c)->vtable = test::scene::ThisVtableAddress();
        VectorOf(session->groups11c)->data = test::scene::SceneAt(0x1000);
        VectorOf(session->groups11c)->length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(4);
        for (std::uint32_t k = 0; k < 4; ++k) {  // the elements' visible groups (vf36)
            auto* const element = reinterpret_cast<GroupVisibleFields*>(initial.data() + 0x1000 + k * kGroupBytes);
            element->visibleGroups.vtable = test::scene::ThisVtableAddress();
            element->visibleGroups.data = test::scene::SceneAt(0x2000);
            element->visibleGroups.length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(3);
        }
        if (rng.Chance(1, 2)) {
            session->connectionArg = 0;  // vf29 asserts that there is no server yet
        }
        const std::uint32_t sender = rng.Chance(5, 6) ? session->connectionArg : rng.Next32();
        // vf22's and vf29's flags
        session->protocolPending = rng.Chance(5, 6) ? static_cast<std::uint8_t>(1 + rng.Below(255)) : 0;
        session->answerReceived = rng.Chance(5, 6) ? 0 : static_cast<std::uint8_t>(1 + rng.Below(255));
        session->indexServer = rng.Chance(5, 6) ? static_cast<std::uint8_t>(1 + rng.Below(255)) : 0;
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(40) : 0;
        auto run = [&](void* f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            using A = const std::uint32_t*;
            auto plain = [](CGameData*, std::uint32_t, A) {
                MaybeThrow();
                return test::scene::Current().rng.Next32();
            };
            auto thrower = [](CGameData*, std::uint32_t, A) -> std::uint32_t {
                ++g_calls;
                ThrowGameException();
                return 0;
            };
            stubs.Install<1, kThrowDataError>(thrower);
            stubs.Install<1, kThrowSyncError>(thrower);
            stubs.Install<0, kReadMessageDword>(plain);
            stubs.Install<0, kEntryConstruct>([](CGameData* w, std::uint32_t self, A) {
                MaybeThrow();
                const std::uint32_t entry = Address(w) + self;
                PutRandomString(static_cast<msvc6::String*>(AsPointer(entry + kEntryHostOffset)), kTextBufferAt);
                return entry;
            });
            stubs.Install<0, kEntryDestroy>(plain);
            stubs.Install<8, kGroupConstruct>(plain);
            stubs.Install<0, kGroupDestroy>(plain);
            stubs.Install<1, kReadIdList>(plain);
            stubs.Install<1, kGroupIndexCheck>([](CGameData*, std::uint32_t, A) {
                MaybeThrow();
                return test::scene::Current().rng.Below(4);
            });
            stubs.Install<1, kGroupAssignIds>(plain);
            stubs.Install<0, kIdListDestroy>(plain);
            stubs.Install<1, kGroupImagesHandler.readList>(plain);
            auto putString = [](std::uint32_t at, std::uint32_t buffer) {
                PutRandomString(static_cast<msvc6::String*>(AsPointer(at)), buffer);
                return at;
            };
            stubs.Install<1, kUpdateGetGroup>([putString](CGameData*, std::uint32_t, A a) {
                MaybeThrow();
                putString(a[0] + kEntryHostOffset, 0x3400);
                return a[0];
            });
            stubs.Install<1, kEntryCopy>([putString](CGameData* w, std::uint32_t self, A) {
                MaybeThrow();
                putString(Address(w) + self + kEntryHostOffset, 0x3500);
                return Address(w) + self;
            });
            stubs.Install<0, kGotEntryDestroy>(plain);
            stubs.Install<1, kUpdateGetText1>([putString](CGameData*, std::uint32_t, A a) {
                MaybeThrow();
                return putString(a[0], 0x3600);
            });
            stubs.Install<1, kUpdateGetText2>([putString](CGameData*, std::uint32_t, A a) {
                MaybeThrow();
                return putString(a[0], 0x3700);
            });
            stubs.Install<1, kUpdateGetText3>([putString](CGameData*, std::uint32_t, A a) {
                MaybeThrow();
                return putString(a[0], 0x3800);
            });
            stubs.Install<0, kUpdateGetCount>(plain);
            stubs.Install<0, kUpdateField5eae00>(plain);
            stubs.Install<0, kReadDword12>(plain);
            stubs.Install<0, kReadDword8>(plain);
            stubs.Install<0, kReadDword4>(plain);
            stubs.Install<9, kGroupUpdate>(plain);
            stubs.Install<1, kMessage33Readers.getGroup>([putString](CGameData*, std::uint32_t, A a) {
                MaybeThrow();
                putString(a[0] + kEntryHostOffset, 0x3400);
                return a[0];
            });
            stubs.Install<1, kMessage33Readers.getText1>([putString](CGameData*, std::uint32_t, A a) {
                MaybeThrow();
                return putString(a[0], 0x3600);
            });
            stubs.Install<1, kMessage33Readers.getText2>([putString](CGameData*, std::uint32_t, A a) {
                MaybeThrow();
                return putString(a[0], 0x3700);
            });
            stubs.Install<1, kMessage33Readers.getText3>([putString](CGameData*, std::uint32_t, A a) {
                MaybeThrow();
                return putString(a[0], 0x3800);
            });
            stubs.Install<0, kMessage33Readers.getCount>(plain);
            stubs.Install<0, kMessage33Readers.getField>(plain);
            stubs.Install<3, kGroupSetSettings>(plain);
            stubs.Install<0, kRemoveParentId>(plain);
            stubs.Install<0, kRemoveChildId>(plain);
            stubs.Install<1, kGroupRemoveVisible>(plain);
            stubs.Install<1, kProtocolUpdateSender>(plain);
            stubs.Install<1, kGetServers>(plain);
            stubs.Install<1, kServersAssign>(plain);
            stubs.Install<0, kServersDestroy>(plain);
            stubs.Install<0, kPlayerCount>([](CGameData*, std::uint32_t, A) {
                MaybeThrow();
                test::Rng& r = test::scene::Current().rng;
                return r.Chance(1, 4) ? r.Next32() : r.Below(4);
            });
            stubs.Install<1, kPlayerKeyAt>(plain);
            stubs.Install<1, kProtocolUpdatePlayer>(plain);
            stubs.Install<0, kAnswerDword4>([](CGameData*, std::uint32_t, A) {
                MaybeThrow();
                test::Rng& r = test::scene::Current().rng;
                return r.Chance(1, 2) ? 0u : r.Next32();
            });
            stubs.Install<1, kList84.read>(plain);
            stubs.Install<1, kList84.assign>(plain);
            stubs.Install<0, kList84.destroy>(plain);
            stubs.Install<1, kListA0.read>(plain);
            stubs.Install<0, kListA0.destroy>(plain);
            stubs.Install<1, kListBc.read>(plain);
            stubs.Install<1, kListBc.assign>(plain);
            stubs.Install<0, kListBc.destroy>(plain);
            stubs.Install<1, kChatGetTexts>([](CGameData*, std::uint32_t, A a) {
                MaybeThrow();
                test::Rng& r = test::scene::Current().rng;
                auto* const v = static_cast<watcom::VectorBase*>(AsPointer(a[0]));
                v->vtable = r.Next32();
                v->unk04 = r.Next32();
                v->data = r.Chance(1, 5) ? 0 : test::scene::SceneAt(0x3a00);
                v->capacity = r.Next32();
                v->filled = static_cast<std::int32_t>(r.Below(5)) - 1;
                v->length = r.Below(4);
                v->grow = r.Next32();
                for (std::uint32_t k = 0; k < 4; ++k) {
                    PutRandomString(static_cast<msvc6::String*>(AsPointer(test::scene::SceneAt(0x3a00 + k * 16))),
                                    0x3b00 + k * 0x40);
                }
                return a[0];
            });
            stubs.Install<0, kOrderedBaseDestroy>(plain);
            // The index check throws on a vector without a block (as the
            // real one does for an index past the length): reading the
            // element of a null block would fault in both runs.
            stubs.Install<1, kStringIndexCheck>([](CGameData* w, std::uint32_t self, A) {
                MaybeThrow();
                const auto* const v = static_cast<const watcom::VectorBase*>(AsPointer(Address(w) + self));
                if (v->data == 0) {
                    ++g_calls;
                    ThrowGameException();
                }
                return test::scene::Current().rng.Below(4);
            });
            stubs.Install<4, kChatConstruct>(plain);
            stubs.Install<0, kChatDestroy>(plain);
            stubs.Install<1, kSessionTakeChat>(plain);
            stubs.Install<0, kTextsInlineDestroy>(plain);
            stubs.Install<0, kStringBareDestroy>(plain);
            stubs.Install<0, kStringVectorDestroy>(plain);
            stubs.Install<0, kErrorHook>(plain);
            stubs.Install<1, kGroupImagesHandler.assign>(plain);
            stubs.Install<0, kGroupImagesHandler.destroyList>(plain);
            return test::scene::Run(initial.data(), options, [&] {
                return reinterpret_cast<TextReplyFn>(f)(test::scene::ScenePtr(offsetof(LobbySession, vtable48)),
                                                        nullptr, sender, test::scene::SceneAt(kMessageAt));
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(fn);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "group list handler", i)) {
            return;
        }
    }
}

// Wrong: the not-found assertion's line off by one.
std::uint32_t __fastcall WrongGroupIds(void* self, void* edx, std::uint32_t sender, std::uint32_t message) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    if (sender != session->connectionArg) {
        return LobbyClient_CLobbySession_vf35_sub48(self, edx, sender, message);
    }
    return HandleGroupList(self, sender, message, kGroupIdsHandler, kGroupFoundLine + 1);
}

// Wrong: EAX the group count (as vf36) instead of this.
std::uint32_t __fastcall WrongGroupSettings(void* self, void* edx, std::uint32_t sender, std::uint32_t message) {
    const std::uint32_t eax = LobbyClient_CLobbySession_vf21_sub48(self, edx, sender, message);
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    return eax == 0 ? 0 : VectorOf(session->groups11c)->length;
}

// Wrong: the answer flag left as it was.
std::uint32_t __fastcall WrongServerList(void* self, void* edx, std::uint32_t sender, std::uint32_t message) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    const std::uint8_t before = session->answerReceived;
    const std::uint32_t eax = LobbyClient_CLobbySession_vf22_sub48(self, edx, sender, message);
    session->answerReceived = before;
    return eax;
}

// Wrong: the chat response's texts handed out without the log line.
std::uint32_t __fastcall WrongChatResponse(void* self, void* /*edx*/, std::uint32_t sender, std::uint32_t message) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    if (sender != session->connectionArg) {
        AssertFailed({texts::kLpFromIsServer.c_str(), ConditionTemp::FromText, kThrowDataError, kChatResponseLine,
                      ConditionTemp::FromText},
                     0);
    }
    for (std::uint32_t i = 0; i < TextsLength(message); ++i) {
        HandOutChat(session, message, i);
    }
    return g_textsLengthEax;
}

// Wrong: the group count returned plus one.
std::uint32_t __fastcall WrongUpdateGroup(void* self, void* edx, std::uint32_t sender, std::uint32_t message) {
    return LobbyClient_CLobbySession_vf36_sub48(self, edx, sender, message) + 1;
}

}  // namespace

S3RE_TEST(LobbyGroupIds_MatchOriginal) {
    CompareGroupIds(ctx, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf35_sub48),
                    reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf35_sub48), 3000);
    CompareGroupIds(ctx, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf39_sub48),
                    reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf39_sub48), 3000);
    CompareGroupIds(ctx, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf36_sub48),
                    reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf36_sub48), 3000);
    CompareGroupIds(ctx, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf37_sub48),
                    reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf37_sub48), 3000);
    CompareGroupIds(ctx, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf21_sub48),
                    reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf21_sub48), 3000);
    CompareGroupIds(ctx, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf27_sub48),
                    reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf27_sub48), 3000);
    CompareGroupIds(ctx, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf22_sub48),
                    reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf22_sub48), 3000);
    CompareGroupIds(ctx, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf29_sub48),
                    reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf29_sub48), 3000);
    CompareGroupIds(ctx, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf18_sub48),
                    reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf18_sub48), 3000);
}

S3RE_TEST(LobbyGroupIds_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareGroupIds(probe, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf35_sub48),
                    reinterpret_cast<void*>(&WrongGroupIds), 300);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    CompareGroupIds(probe2, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf39_sub48),
                    reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf35_sub48), 300);
    S3RE_EXPECT(probe2.failures() > 0);
    test::Context probe3(ctx.name(), 1, /*quiet=*/true);
    CompareGroupIds(probe3, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf36_sub48),
                    reinterpret_cast<void*>(&WrongUpdateGroup), 300);
    S3RE_EXPECT(probe3.failures() > 0);
    test::Context probe4(ctx.name(), 1, /*quiet=*/true);
    CompareGroupIds(probe4, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf37_sub48),
                    reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf36_sub48), 300);
    S3RE_EXPECT(probe4.failures() > 0);
    test::Context probe5(ctx.name(), 1, /*quiet=*/true);
    CompareGroupIds(probe5, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf21_sub48),
                    reinterpret_cast<void*>(&WrongGroupSettings), 300);
    S3RE_EXPECT(probe5.failures() > 0);
    test::Context probe6(ctx.name(), 1, /*quiet=*/true);
    CompareGroupIds(probe6, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf27_sub48),
                    reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf35_sub48), 300);
    S3RE_EXPECT(probe6.failures() > 0);
    test::Context probe7(ctx.name(), 1, /*quiet=*/true);
    CompareGroupIds(probe7, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf22_sub48),
                    reinterpret_cast<void*>(&WrongServerList), 300);
    S3RE_EXPECT(probe7.failures() > 0);
    test::Context probe8(ctx.name(), 1, /*quiet=*/true);
    CompareGroupIds(probe8, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf29_sub48),
                    reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf22_sub48), 300);
    S3RE_EXPECT(probe8.failures() > 0);
    test::Context probe9(ctx.name(), 1, /*quiet=*/true);
    CompareGroupIds(probe9, reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf18_sub48),
                    reinterpret_cast<void*>(&WrongChatResponse), 300);
    S3RE_EXPECT(probe9.failures() > 0);
}

namespace {

}  // namespace

S3RE_TEST(LobbyTextReply_MatchOriginal) {
    Compare(ctx, reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf34_sub48), 3000);
}

S3RE_TEST(LobbyTextReply_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, reinterpret_cast<void*>(&WrongTextReply), 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

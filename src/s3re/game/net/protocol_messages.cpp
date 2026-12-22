// Lobby protocol messages (Dirk\protocol.cpp): the reading and writing
// members of Lobby::CLMGeneric, the small message classes derived from it,
// and Lobby::CLMMessageBlock (a block of messages waiting to be sent). The
// byte buffer itself (Lobby::CMemoryBlock) and CLMGeneric's constructor
// from an id, SetHeader, Equal and destructor are in lobby_memory_block.cpp.
// All thiscall; names are ours where the RTTI has none.
//
// A message is a CLMGeneric (vtable at +0, its bytes as a CMemoryBlock at
// +4). The bytes start with a four-byte header: the message id (byte 0), a
// zero byte, and the message size including the header (word at +2); the
// payload follows. A failed check throws Lobby's CDataError with the check's
// text, the file "E:\Siedler3\Dirk\protocol.cpp" and the line
// (protocol::CheckFailed, below).
//
// Lobby::CMemoryBlock::CheckedAt (0x00600f10): (index) ret 4: if index >=
//   used: DebugLog("LOB: Data access error! ...", index, used), then
//   (checked again) CheckFailed("iIndex < iUsed", 127). EAX = data + index.
// CLMGeneric::GetHeader (0x00602ff0): (dword* out) ret 4: if the block holds
//   fewer than 4 bytes: CheckFailedFormatted("data.Length () >= 4", 601,
//   "PROT: Die Nachricht umfaßt nicht mindestens den Header. %i", size). The
//   four bytes are read with CheckedAt(0..3); *out = them. EAX = out.
// CLMGeneric::GetSize (0x006021b0): () checks the block holds 4 bytes
//   (CheckFailed line 432) and the header's size word is at least 4 (line
//   433), then EAX = the size word, zero-extended (GetHeader is called twice
//   when the checks pass).
// CLMGeneric::GetId (0x006021a0): () AL = byte 0 of GetHeader. The upper
//   bytes of EAX are those of the address of the original's stack temporary
//   (every caller reads AL only).
// CLMGeneric::GetData (0x00602580): () checks the block holds 4 bytes (line
//   439); EAX = the block (this + 4).
// CLMGeneric::Write (0x006027f0): (const void* p, n) ret 8: the header's
//   size word grows by n (16 bits, wrapping) through SetHeader, then the n
//   bytes are appended. EAX = AppendBytes's (0).
// CLMGeneric::WriteString (0x00602830): (const string* s) ret 4: Write of
//   the text with its terminating zero (the empty buffer 0x6553a0 when the
//   string has none). EAX = Write's.
// CLMGeneric::Read (0x00602850): (void* out, n, int* offset) ret 0Ch: pos =
//   4 + *offset (4 without offset); signed check GetSize() >= pos + n (line
//   503); n bytes from CheckedAt(GetData(), pos) to out; *offset += n.
//   EAX = n.
// CLMGeneric::ReadDword (0x00602e20): (int* offset) ret 4: Read of 4 bytes
//   (into the original's argument slot). EAX = the dword.
// CLMGeneric::ReadString (0x00602af0): (string* result, int* offset) ret 8:
//   the zero-terminated text at pos (as Read) into a local string through a
//   temporary (the empty text when the pointer is null: dead), unsigned check
//   GetSize() >= pos + length + 1 (line 521), *offset += length + 1, *result
//   = the local (its allocator byte is a leftover of the original's frame),
//   then the local is erased (a shared buffer gets copied first, as erase
//   does) and freed. EAX = result.
// CLMGeneric::CLMGeneric(data, size, maxSize) (0x00601ef0): ret 0Ch: an
//   empty CMemoryBlock at +4, vtable 0x65d52c. With data: size 0 means the
//   size word of data's header, which must be at most maxSize (signed;
//   CheckFailedFormatted("iDatasize <= iMaxSize", 411, "Ungültige Länge der
//   Nachricht %i %i", size, maxSize)); then the size bytes are appended
//   (nothing for 0). EAX = this.
// CLMGeneric::CLMGeneric() (0x00601e40), its scalar deleting destructor
//   (0x00601e60).
// CLMMessageId::CLMMessageId(id) (0x006032b0): CLMGeneric(2), vtable
//   0x65d534, Write(&id, 4). CLMMessageId::GetMessageId (0x00603310):
//   check GetSize() - 4 == 4 (line 654), EAX = the dword at CheckedAt(
//   GetData(), 4).
// CLMAcknowledgeMessages() (0x00603560): CLMGeneric(0), vtable 0x65d53c.
// CLMMinMissingAcknowledge(v) (0x00603880): CLMGeneric(1), vtable 0x65d544,
//   Write(&v, 4) unless v is 0.
// CLMGeneric::WriteDword (0x006038e0): (v) Write(&v, 4), EAX = Write's.
// CLMGeneric::GetDwordPayload (0x006038f0): GetMessageId with the check
//   "GetSize () == sizeof (MsgHeader) + sizeof (unsigned int)" (line 735).
// CLMCloseConnection() (0x00603b40): CLMGeneric(3), vtable 0x65d54c.
// CLMOpenConnection(v) (0x00603b60): CLMGeneric(255), vtable 0x65d554,
//   WriteDword(v). CLMAdjustConnectionTimeout(v) (0x00603bc0): the same
//   with id 254 and vtable 0x65d55c.
//
// CLMMessageBlock (vtable 0x65d4fc, layout in framework_layout.h):
// CLMMessageBlock(key, messageId) (0x00601370): ret 8: an empty block,
//   key, the three resend fields 0, vtable; AppendMessageId(messageId) unless
//   it is 0. EAX = this.
// CLMMessageBlock(key, p, n) (0x00601400): ret 0Ch: the same with the n
//   bytes at p as its contents. EAX = this.
// ~CLMMessageBlock (0x006014b0): vtable, Clear, ~CMemoryBlock (EAX = its 0);
//   the scalar deleting destructor (0x006013e0).
// CLMMessageBlock::operator= (0x00601510): (other) ret 4: unless the same
//   object: Clear, the bytes (CMemoryBlock::operator=) and the four fields.
//   EAX = this.
// GetResendAt (0x006017a0): (dword* out) *out = +0x1c, EAX = out.
// SetSent (0x006017b0): (time) +0x18 = +0x1c = time, EAX = time.
// ScheduleResend (0x006017c0): (now) +0x1c = now + delay[resends] (table
//   0x65d498); resends + 1 unless it is above 3 (signed). EAX = resends.
// AppendMessage (0x006017f0): (const CLMGeneric* msg) the message's bytes
//   (GetData) are appended. EAX = Append's.
// AppendMessageId (0x00601d10): (id) a CLMMessageId(id) is appended and
//   destroyed. EAX = ~CLMGeneric's.
// FirstMessageId (0x00601d70): () the first message of the block (a
//   CLMGeneric built from CheckedAt(0) with the header's size, at most the
//   block's size, assigned into a default-constructed one); EAX = its
//   GetMessageId if its id is 2 (a CLMMessageId), else 0.
// Clear (0x00601e20): FreeBlock, the four fields 0, EAX = 0.
// Lobby_sub_603ef0 (0x00603ef0): an unidentified record's reset: +0, +4,
//   +0x14, +0x18 = 0, EAX = this.
//
// Known difference: a failed check throws from inside the function; the
// original's exception frame destroys its temporaries (a ReadString's local
// string, the base object of a half-built message) while the exception
// unwinds, ours leak them. That only happens on the way to the lobby's error
// report (same convention as Lobby_ThrowDataError). The check's own two
// strings are freed as the original's unwinding does (since r21-part4: the
// receive loop 0x6075b0 catches the CDataError and goes on).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/debug_log.h"
#include "game/net/protocol.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// The functions called here.
namespace s3re::game {
s3re::game::framework::CMemoryBlock* __fastcall Lobby_CMemoryBlock_Construct(s3re::game::framework::CMemoryBlock* block, void*);  // 0x600e00
void __fastcall Lobby_FreeBlock_601250(s3re::game::framework::CMemoryBlock* block, void*);  // 0x601250
}  // namespace s3re::game
namespace s3re::game::framework {
struct CMemoryBlock;
}  // namespace s3re::game::framework

namespace s3re::game {

namespace {

using framework::CLMGeneric;
using framework::CLMMessageBlock;
using framework::CMemoryBlock;
using msvc6::String;

// Message ids (header byte 0) of the message classes here.
enum class MessageId : std::uint8_t {
    AcknowledgeMessages = 0,
    MinMissingAcknowledge = 1,
    MessageId = 2,
    CloseConnection = 3,
    AdjustConnectionTimeout = 254,
    OpenConnection = 255,
};

constexpr std::uint32_t kHeaderBytes = 4;          // sizeof (MsgHeader)
constexpr std::int32_t kMaxCountedResends = 3;     // resends stop counting above this
constexpr std::uint32_t kDeleteFlag = 1;           // scalar deleting destructor: free the memory

// The source lines the original's checks report.
constexpr std::int32_t kLineCheckedAt = 127;
constexpr std::int32_t kLineCtorMaxSize = 411;
constexpr std::int32_t kLineSizeHasHeader = 432;
constexpr std::int32_t kLineSizeHeaderSize = 433;
constexpr std::int32_t kLineDataHasHeader = 439;
constexpr std::int32_t kLineRead = 503;
constexpr std::int32_t kLineReadString = 521;
constexpr std::int32_t kLineGetHeader = 601;
constexpr std::int32_t kLineMessageIdSize = 654;
constexpr std::int32_t kLineDwordPayloadSize = 735;

// Game functions called through their S3.EXE addresses.
using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using This1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using This2Fn = s3re::game::framework::CLMMessageBlock*(__fastcall*)(s3re::game::framework::CLMMessageBlock* self, void* edx, std::uint32_t a, std::uint32_t b);
using This3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                          std::uint32_t c);

S3RE_CODE_CONSTANT std::uintptr_t kMemoryBlockConstruct = S3RE_CODE(0x00600e00, Lobby_CMemoryBlock_Construct);
S3RE_CODE_CONSTANT std::uintptr_t kFreeBlock = S3RE_CODE(0x00601250, Lobby_FreeBlock_601250);
S3RE_CODE_CONSTANT std::uintptr_t kGenericDestroy = S3RE_CODE(0x00602190, Lobby_CLMGeneric_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kMessageIdConstruct = S3RE_CODE(0x006032b0, Lobby_CLMMessageId_Construct);
S3RE_CODE_CONSTANT std::uintptr_t kGetMessageId = S3RE_CODE(0x00603310, Lobby_CLMMessageId_GetMessageId);
S3RE_CODE_CONSTANT std::uintptr_t kThrowDataError = S3RE_CODE(0x005ffcc0, Lobby_ThrowDataError);
S3RE_CODE_CONSTANT std::uintptr_t kThrowDataErrorFormatted = S3RE_CODE(0x005fff00, Lobby_ThrowDataErrorFormatted);
S3RE_CODE_CONSTANT std::uintptr_t kStringTidy = S3RE_CODE(0x00402170, String_Tidy);
S3RE_CODE_CONSTANT std::uintptr_t kStringAssignChars = S3RE_CODE(0x004021c0, String_AssignChars);
S3RE_CODE_CONSTANT std::uintptr_t kStringAssignSubstr = S3RE_CODE(0x00401d60, String_AssignSubstr);
S3RE_CODE_CONSTANT std::uintptr_t kStringErase = S3RE_CODE(0x00407b10, String_Erase);

template <typename Fn>
Fn GameFunction(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::uint32_t Call(std::uintptr_t address, void* self) {
    return GameFunction<ThisFn>(address)(self, nullptr);
}

std::uint32_t Call(std::uintptr_t address, void* self, std::uint32_t a) {
    return GameFunction<This1Fn>(address)(self, nullptr, a);
}

framework::CLMMessageBlock* Call(std::uintptr_t address, void* self, std::uint32_t a, std::uint32_t b) {
    return GameFunction<This2Fn>(address)(reinterpret_cast<s3re::game::framework::CLMMessageBlock*>(self), nullptr, a, b);
}

std::uint32_t Call(std::uintptr_t address, void* self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return GameFunction<This3Fn>(address)(self, nullptr, a, b, c);
}

CLMMessageBlock* MessageBlock(framework::CLMMessageBlock* self) {
    return self;
}

// --- the game's std::string members, through their addresses -------------

void StringTidy(String* s, std::uint32_t built) {
    GameFunction<void(__fastcall*)(String*, void*, std::uint32_t)>(kStringTidy)(s, nullptr, built);
}

void StringAssignChars(String* s, const char* text, std::uint32_t n) {
    GameFunction<String*(__fastcall*)(String*, void*, const char*, std::uint32_t)>(kStringAssignChars)(s, nullptr, text, n);
}

void StringAssign(String* s, const String* from, std::uint32_t n) {
    GameFunction<String*(__fastcall*)(String*, void*, const String*, std::uint32_t, std::uint32_t)>(kStringAssignSubstr)(
        s, nullptr, from, 0, n);
}

void StringErase(String* s, std::uint32_t n) {
    GameFunction<String*(__fastcall*)(String*, void*, std::uint32_t, std::uint32_t)>(kStringErase)(s, nullptr, 0, n);
}

// A string holding `text` in one buffer of the game's heap.
void MakeString(String* s, const char* text) {
    *s = String{};
    StringAssignChars(s, text, static_cast<std::uint32_t>(std::strlen(text)));
}

// The original's unwinding of a failed check (r21-part4): the exception
// leaves the frame that built the two strings, which destroys the message
// first, then the file name, each with ~string 0x401b60 (erase, which
// leaves a zero over the first character, then _Tidy(true)).
void FreeCheckStrings(String* message, String* file) {
    S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);
    GameFunction<void(__fastcall*)(String*, void*)>(kStringDestroy)(message, nullptr);
    GameFunction<void(__fastcall*)(String*, void*)>(kStringDestroy)(file, nullptr);
}

}  // namespace

// ---------------------------------------------------------------------------
// The checks
// ---------------------------------------------------------------------------

namespace protocol {

void CheckFailedThrowing(std::uintptr_t thrower, const GameText& text, std::int32_t line) {
    String file;
    String message;
    MakeString(&file, texts::kProtocolFile);
    MakeString(&message, text);
    using ThrowFn = void(__fastcall*)(const String* text, const String* file, std::int32_t line);
    __try {
        GameFunction<ThrowFn>(thrower)(&message, &file, line);
    } __finally {
        FreeCheckStrings(&message, &file);
    }
    __assume(0);  // the thrower never returns
}

void CheckFailed(const GameText& text, std::int32_t line) {
    CheckFailedThrowing(kThrowDataError, text, line);
}

void CheckFailedFormatted(const GameText& text, std::int32_t line, const GameText& format, std::uint32_t a) {
    String file;
    String message;
    MakeString(&file, texts::kProtocolFile);
    MakeString(&message, text);
    using ThrowFn = void(__cdecl*)(const String*, const String*, std::int32_t, const char*, ...);
    __try {
        GameFunction<ThrowFn>(kThrowDataErrorFormatted)(&message, &file, line, format.c_str(), a);
    } __finally {
        FreeCheckStrings(&message, &file);
    }
    __assume(0);
}

void CheckFailedFormatted(const GameText& text, std::int32_t line, const GameText& format, std::uint32_t a,
                          std::uint32_t b) {
    String file;
    String message;
    MakeString(&file, texts::kProtocolFile);
    MakeString(&message, text);
    using ThrowFn = void(__cdecl*)(const String*, const String*, std::int32_t, const char*, ...);
    __try {
        GameFunction<ThrowFn>(kThrowDataErrorFormatted)(&message, &file, line, format.c_str(), a, b);
    } __finally {
        FreeCheckStrings(&message, &file);
    }
    __assume(0);
}

}  // namespace protocol

using GetHeaderFn = std::uint32_t*(__fastcall*)(void* self, void* edx, std::uint32_t* out);
using CheckedAtFn = std::uint8_t*(__fastcall*)(void* self, void* edx, std::uint32_t index);
using GetDataFn = CMemoryBlock*(__fastcall*)(void* self, void* edx);
using WriteFn = std::uint32_t(__fastcall*)(void* self, void* edx, const void* p, std::uint32_t n);
using WriteStringFn = std::uint32_t(__fastcall*)(framework::CLMGeneric* self, void* edx, const String* s);
using ReadFn = std::uint32_t(__fastcall*)(void* self, void* edx, void* out, std::uint32_t n, std::int32_t* offset);
using ReadDwordFn = std::uint32_t(__fastcall*)(framework::CLMGeneric* self, void* edx, std::int32_t* offset);
using ReadStringFn = String*(__fastcall*)(framework::CLMGeneric* self, void* edx, String* result, std::int32_t* offset);
using FromDataFn = std::uint32_t(__fastcall*)(s3re::game::framework::CLMGeneric* self, void* edx, const void* data, std::uint32_t size,
                                              std::int32_t maxSize);
using BlockFromBytesFn = std::uint32_t(__fastcall*)(s3re::game::framework::CLMMessageBlock* self, void* edx, std::uint32_t key, const void* p,
                                                    std::uint32_t n);
using OutFn = std::uint32_t*(__fastcall*)(framework::CLMMessageBlock* self, void* edx, std::uint32_t* out);
using ObjFn = std::uint32_t(__fastcall*)(framework::CLMMessageBlock* self, void* edx, const void* other);

std::uint8_t* __fastcall Lobby_MemoryBlock_CheckedAt(framework::CMemoryBlock* self, void* edx, std::uint32_t index);
std::uint32_t* __fastcall Lobby_CLMGeneric_GetHeader(framework::CLMGeneric* self, void* edx, std::uint32_t* out);
std::uint32_t __fastcall Lobby_CLMGeneric_GetSize(framework::CLMGeneric* self, void* edx);
std::uint32_t __fastcall Lobby_CLMGeneric_GetId(framework::CLMGeneric* self, void* edx);
CMemoryBlock* __fastcall Lobby_CLMGeneric_GetData(framework::CLMGeneric* self, void* edx);
std::uint32_t __fastcall Lobby_CLMGeneric_Write(framework::CLMGeneric* self, void* edx, const void* p, std::uint32_t n);
std::uint32_t __fastcall Lobby_CLMGeneric_WriteString(framework::CLMGeneric* self, void* edx, const String* s);
std::uint32_t __fastcall Lobby_CLMGeneric_Read(framework::CLMGeneric* self, void* edx, void* out, std::uint32_t n,
                                               std::int32_t* offset);
std::uint32_t __fastcall Lobby_CLMGeneric_ReadDword(framework::CLMGeneric* self, void* edx, std::int32_t* offset);
String* __fastcall Lobby_CLMGeneric_ReadString(framework::CLMGeneric* self, void* edx, String* result, std::int32_t* offset);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGeneric_ConstructFromData(s3re::game::framework::CLMGeneric* self, void* edx, const void* data,
                                                            std::uint32_t size, std::int32_t maxSize);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGeneric_ConstructEmpty(s3re::game::framework::CLMGeneric* self, void* edx);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGeneric_ScalarDeletingDestructor(s3re::game::framework::CLMGeneric* self, void* edx, std::uint32_t flags);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMMessageId_Construct(s3re::game::framework::CLMGeneric* self, void* edx, std::uint32_t id);
std::uint32_t __fastcall Lobby_CLMMessageId_GetMessageId(s3re::game::framework::CLMGeneric* self, void* edx);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMAcknowledgeMessages_Construct(s3re::game::framework::CLMGeneric* self, void* edx);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMMinMissingAcknowledge_Construct(s3re::game::framework::CLMGeneric* self, void* edx, std::uint32_t value);
std::uint32_t __fastcall Lobby_CLMGeneric_WriteDword(framework::CLMGeneric* self, void* edx, std::uint32_t value);
std::uint32_t __fastcall Lobby_CLMGeneric_GetDwordPayload(framework::CLMGeneric* self, void* edx);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMCloseConnection_Construct(s3re::game::framework::CLMGeneric* self, void* edx);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMOpenConnection_Construct(s3re::game::framework::CLMGeneric* self, void* edx, std::uint32_t value);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMAdjustConnectionTimeout_Construct(s3re::game::framework::CLMGeneric* self, void* edx, std::uint32_t value);
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_CLMMessageBlock_Construct(s3re::game::framework::CLMMessageBlock* self, void* edx, s3re::game::lobby::SocketAddress* key,
                                                         std::uint32_t messageId);
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_CLMMessageBlock_ConstructFromBytes(s3re::game::framework::CLMMessageBlock* self, void* edx, s3re::game::lobby::SocketAddress* key,
                                                                  const void* p, std::uint32_t n);
void __fastcall Lobby_CLMMessageBlock_Destroy(s3re::game::framework::CLMMessageBlock* self, void* edx);
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_CLMMessageBlock_ScalarDeletingDestructor(s3re::game::framework::CLMMessageBlock* self, void* edx, std::uint32_t flags);
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_CLMMessageBlock_Assign(framework::CLMMessageBlock* self, void* edx, const s3re::game::framework::CLMMessageBlock* other);
std::uint32_t* __fastcall Lobby_CLMMessageBlock_GetResendAt(framework::CLMMessageBlock* self, void* edx, std::uint32_t* out);
void __fastcall Lobby_CLMMessageBlock_SetSent(framework::CLMMessageBlock* self, void* edx, std::uint32_t time);
void __fastcall Lobby_CLMMessageBlock_ScheduleResend(framework::CLMMessageBlock* self, void* edx, std::uint32_t now);
void __fastcall Lobby_CLMMessageBlock_AppendMessage(framework::CLMMessageBlock* self, void* edx, const void* message);
void __fastcall Lobby_CLMMessageBlock_AppendMessageId(framework::CLMMessageBlock* self, void* edx, std::uint32_t id);
std::uint32_t __fastcall Lobby_CLMMessageBlock_FirstMessageId(framework::CLMMessageBlock* self, void* edx);
std::uint32_t __fastcall Lobby_CLMMessageBlock_Clear(framework::CLMMessageBlock* self, void* edx);
void* __fastcall Lobby_ResetRecord_603ef0(void* self, void* edx);

namespace {

std::uint32_t BlockSize(framework::CMemoryBlock* block) {
    return block->Size();
}

std::uint8_t* CheckedAt(void* block, std::uint32_t index) {
    return GameFunction<CheckedAtFn>(protocol::kBlockCheckedAt)(block, nullptr, index);
}

std::uint32_t Header(void* message) {
    std::uint32_t header = 0;
    return *GameFunction<GetHeaderFn>(protocol::kGetHeader)(message, nullptr, &header);
}

std::uint32_t MessageSize(framework::CLMGeneric* message) {
    return message->GetSize();
}

CMemoryBlock* Data(void* message) {
    return GameFunction<GetDataFn>(protocol::kGetData)(message, nullptr);
}

std::uint32_t Write(void* message, const void* p, std::uint32_t n) {
    return GameFunction<WriteFn>(protocol::kWrite)(message, nullptr, p, n);
}

std::uint32_t Read(void* message, void* out, std::uint32_t n, std::int32_t* offset) {
    return GameFunction<ReadFn>(protocol::kRead)(message, nullptr, out, n, offset);
}

std::uint32_t ReadPos(const std::int32_t* offset) {
    return offset != nullptr ? static_cast<std::uint32_t>(*offset) + kHeaderBytes : kHeaderBytes;
}

constexpr std::uint32_t IdNumber(MessageId id) { return static_cast<std::uint32_t>(id); }

}  // namespace

// --- CMemoryBlock ----------------------------------------------------------

S3RE_HOOK(0x00600f10, Lobby_MemoryBlock_CheckedAt, decltype(&Lobby_MemoryBlock_CheckedAt), Original_Lobby_MemoryBlock_CheckedAt,
          Lobby_MemoryBlock_CheckedAt);

// Purpose: The address of byte `index` of a protocol buffer, with a check
// that it lies inside the used bytes (reading a received message).
std::uint8_t* __fastcall Lobby_MemoryBlock_CheckedAt(framework::CMemoryBlock* self, void* /*edx*/, std::uint32_t index) {
    CMemoryBlock* const block = self;
    if (index >= block->used) {
        GameDebugLog(texts::kDataAccessError, index, block->used);
        if (index >= block->used) {
            protocol::CheckFailed(texts::kIndexBelowUsed, kLineCheckedAt);
        }
    }
    return block->data + index;
}

// --- CLMGeneric: the header and the bytes ----------------------------------

S3RE_HOOK(0x00602ff0, Lobby_CLMGeneric_GetHeader, decltype(&Lobby_CLMGeneric_GetHeader), Original_Lobby_CLMGeneric_GetHeader,
          Lobby_CLMGeneric_GetHeader);

// Purpose: Reads a protocol message's header dword (its id and size).
std::uint32_t* __fastcall Lobby_CLMGeneric_GetHeader(framework::CLMGeneric* self, void* /*edx*/, std::uint32_t* out) {
    framework::CMemoryBlock* block = self->block.get();
    if (BlockSize(block) < kHeaderBytes) {
        protocol::CheckFailedFormatted(texts::kDataLengthAtLeast4, kLineGetHeader, texts::kMessageWithoutHeader,
                                       BlockSize(block));
    }
    std::uint8_t bytes[kHeaderBytes];
    for (std::uint32_t i = 0; i < kHeaderBytes; ++i) {
        bytes[i] = *CheckedAt(block, i);
    }
    std::memcpy(out, bytes, kHeaderBytes);
    return out;
}

S3RE_HOOK(0x006021b0, Lobby_CLMGeneric_GetSize, decltype(&Lobby_CLMGeneric_GetSize), Original_Lobby_CLMGeneric_GetSize, Lobby_CLMGeneric_GetSize);

// Purpose: The size of a protocol message from its header (header
// included), with checks that it has a valid header.
std::uint32_t __fastcall Lobby_CLMGeneric_GetSize(framework::CLMGeneric* self, void* /*edx*/) {
    if (BlockSize(self->block.get()) < kHeaderBytes) {
        protocol::CheckFailed(texts::kDataLengthAtLeast4, kLineSizeHasHeader);
    }
    if ((Header(self) >> 16) < kHeaderBytes) {
        protocol::CheckFailed(texts::kHeaderSizeAtLeast4, kLineSizeHeaderSize);
    }
    return Header(self) >> 16;
}

S3RE_HOOK(0x006021a0, Lobby_CLMGeneric_GetId, decltype(&Lobby_CLMGeneric_GetId), Original_Lobby_CLMGeneric_GetId, Lobby_CLMGeneric_GetId);

// Purpose: The id of a protocol message (which kind of message it is).
std::uint32_t __fastcall Lobby_CLMGeneric_GetId(framework::CLMGeneric* self, void* /*edx*/) {
    return Header(self) & 0xFF;  // AL only (see the file header)
}

S3RE_HOOK(0x00602580, Lobby_CLMGeneric_GetData, decltype(&Lobby_CLMGeneric_GetData), Original_Lobby_CLMGeneric_GetData,
          Lobby_CLMGeneric_GetData);

// Purpose: The bytes of a protocol message, checked to hold a header.
CMemoryBlock* __fastcall Lobby_CLMGeneric_GetData(framework::CLMGeneric* self, void* /*edx*/) {
    CMemoryBlock* const block = self->block.get();
    if (BlockSize(block) < kHeaderBytes) {
        protocol::CheckFailed(texts::kDataLengthAtLeast4, kLineDataHasHeader);
    }
    return block;
}

S3RE_HOOK(0x006027f0, Lobby_CLMGeneric_Write, decltype(&Lobby_CLMGeneric_Write), Original_Lobby_CLMGeneric_Write, Lobby_CLMGeneric_Write);

// Purpose: Appends n bytes to a protocol message's payload and adds them to
// the size in its header.
std::uint32_t __fastcall Lobby_CLMGeneric_Write(framework::CLMGeneric* self, void* /*edx*/, const void* p, std::uint32_t n) {
    const std::uint32_t header = Header(self);
    const auto size = static_cast<std::uint16_t>((header >> 16) + n);
    self->SetHeader((header & 0xFFFF) | (static_cast<std::uint32_t>(size) << 16));
    return self->block->AppendBytes(p, n);
}

S3RE_HOOK(0x00602830, Lobby_CLMGeneric_WriteString, decltype(&Lobby_CLMGeneric_WriteString), Original_Lobby_CLMGeneric_WriteString,
          Lobby_CLMGeneric_WriteString);

// Purpose: Appends a text with its terminating zero to a protocol message.
std::uint32_t __fastcall Lobby_CLMGeneric_WriteString(framework::CLMGeneric* self, void* /*edx*/, const String* s) {
    const char* text = s->ptr != nullptr ? s->ptr : &g_stringNullBuffer[0];
    return Write(self, text, s->len + 1);
}

S3RE_HOOK(0x00602850, Lobby_CLMGeneric_Read, decltype(&Lobby_CLMGeneric_Read), Original_Lobby_CLMGeneric_Read, Lobby_CLMGeneric_Read);

// Purpose: Reads n bytes of a protocol message's payload at *offset (0
// without one) and advances the offset (parsing a received message).
std::uint32_t __fastcall Lobby_CLMGeneric_Read(framework::CLMGeneric* self, void* /*edx*/, void* out, std::uint32_t n,
                                               std::int32_t* offset) {
    const std::uint32_t pos = ReadPos(offset);
    if (static_cast<std::int32_t>(MessageSize(self)) < static_cast<std::int32_t>(pos + n)) {
        protocol::CheckFailed(texts::kSizeCoversRead, kLineRead);
    }
    std::memcpy(out, CheckedAt(Data(self), pos), n);
    if (offset != nullptr) {
        *offset += static_cast<std::int32_t>(n);
    }
    return n;
}

S3RE_HOOK(0x00602e20, Lobby_CLMGeneric_ReadDword, decltype(&Lobby_CLMGeneric_ReadDword), Original_Lobby_CLMGeneric_ReadDword,
          Lobby_CLMGeneric_ReadDword);

// Purpose: Reads a dword of a protocol message's payload at *offset.
std::uint32_t __fastcall Lobby_CLMGeneric_ReadDword(framework::CLMGeneric* self, void* /*edx*/, std::int32_t* offset) {
    std::uint32_t value = Address(offset);  // the original reads into its argument slot
    Read(self, &value, sizeof(value), offset);
    return value;
}

S3RE_HOOK(0x00602af0, Lobby_CLMGeneric_ReadString, decltype(&Lobby_CLMGeneric_ReadString), Original_Lobby_CLMGeneric_ReadString,
          Lobby_CLMGeneric_ReadString);

// Purpose: Reads a zero-terminated text of a protocol message's payload at
// *offset into a string.
String* __fastcall Lobby_CLMGeneric_ReadString(framework::CLMGeneric* self, void* /*edx*/, String* result, std::int32_t* offset) {
    String text{};
    StringTidy(&text, 0);
    const std::uint32_t pos = ReadPos(offset);
    const char* chars = reinterpret_cast<const char*>(CheckedAt(Data(self), pos));
    if (chars != nullptr) {
        String copy{};
        StringTidy(&copy, 0);
        StringAssignChars(&copy, chars, static_cast<std::uint32_t>(std::strlen(chars)));
        StringAssign(&text, &copy, static_cast<std::uint32_t>(g_stringNpos));
        StringTidy(&copy, 1);
    } else {
        StringAssignChars(&text, texts::kEmpty, static_cast<std::uint32_t>(std::strlen(texts::kEmpty)));
    }
    const std::uint32_t length = text.len;
    if (MessageSize(self) < pos + length + 1) {
        protocol::CheckFailed(texts::kSizeCoversString, kLineReadString);
    }
    if (offset != nullptr) {
        *offset += static_cast<std::int32_t>(length + 1);
    }
    result->allocator = 0;  // a leftover of the original's frame
    StringTidy(result, 0);
    StringAssign(result, &text, 0xFFFFFFFFu);
    StringErase(&text, static_cast<std::uint32_t>(g_stringNpos));
    StringTidy(&text, 1);
    return result;
}

// --- CLMGeneric: constructors -----------------------------------------------

S3RE_HOOK(0x00601ef0, Lobby_CLMGeneric_ConstructFromData, decltype(&Lobby_CLMGeneric_ConstructFromData), Original_Lobby_CLMGeneric_ConstructFromData,
          Lobby_CLMGeneric_ConstructFromData);

// Purpose: Constructor of a protocol message from received bytes (size 0:
// take the size from their header, which may not exceed maxSize).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGeneric_ConstructFromData(s3re::game::framework::CLMGeneric* self, void* /*edx*/, const void* data,
                                                            std::uint32_t size, std::int32_t maxSize) {
    return ::new (self) CLMGeneric(data, size, maxSize);
}

framework::CLMGeneric::CLMGeneric(const void* data, std::uint32_t size, std::int32_t maxSize) {
    S3RE_ORIGINAL_VTABLE(this, kCLMGeneric);
    S3RE_CALL(kMemoryBlockConstruct, Lobby_CMemoryBlock_Construct)(block.get(), nullptr);
    if (data != nullptr) {
        if (size == 0) {
            std::uint16_t headerSize;
            std::memcpy(&headerSize, static_cast<const std::uint8_t*>(data) + 2, sizeof(headerSize));
            size = headerSize;
            if (static_cast<std::int32_t>(size) > maxSize) {
                protocol::CheckFailedFormatted(texts::kDatasizeWithinMax, kLineCtorMaxSize,
                                               texts::kInvalidMessageLength, size,
                                               static_cast<std::uint32_t>(maxSize));
            }
        }
        if (size != 0) {
            block->AppendBytes(data, size);
        }
    }
}

S3RE_HOOK(0x00601e40, Lobby_CLMGeneric_ConstructEmpty, decltype(&Lobby_CLMGeneric_ConstructEmpty), Original_Lobby_CLMGeneric_ConstructEmpty,
          Lobby_CLMGeneric_ConstructEmpty);

// Purpose: Default constructor of a protocol message (no bytes yet).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGeneric_ConstructEmpty(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return ::new (self) CLMGeneric();
}

framework::CLMGeneric::CLMGeneric() {
    S3RE_ORIGINAL_VTABLE(this, kCLMGeneric);
    S3RE_CALL(kMemoryBlockConstruct, Lobby_CMemoryBlock_Construct)(block.get(), nullptr);
}

S3RE_HOOK(0x00601e60, Lobby_CLMGeneric_ScalarDeletingDestructor, decltype(&Lobby_CLMGeneric_ScalarDeletingDestructor),
          Original_Lobby_CLMGeneric_ScalarDeletingDestructor, Lobby_CLMGeneric_ScalarDeletingDestructor);

// Purpose: Destroys a protocol message and frees it when asked (`delete`).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGeneric_ScalarDeletingDestructor(framework::CLMGeneric* self, void* /*edx*/, std::uint32_t flags) {
    self->Destroy();
    if ((flags & kDeleteFlag) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// --- the message classes ----------------------------------------------------

S3RE_HOOK(0x006032b0, Lobby_CLMMessageId_Construct, decltype(&Lobby_CLMMessageId_Construct), Original_Lobby_CLMMessageId_Construct,
          Lobby_CLMMessageId_Construct);

// Purpose: Constructor of the protocol message that carries a message
// number (id 2).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMMessageId_Construct(s3re::game::framework::CLMGeneric* self, void* /*edx*/, std::uint32_t id) {
    return ::new (self) lobby::CLMMessageId(id);
}

lobby::CLMMessageId::CLMMessageId(std::uint32_t id) : CLMGeneric(IdNumber(MessageId::MessageId)) {
    S3RE_ORIGINAL_VTABLE(this, kCLMMessageId);
    Write(&id, sizeof(id));
}

namespace {

// 0x603310 / 0x6038f0: the dword payload of a message that holds exactly one.
std::uint32_t DwordPayload(framework::CLMGeneric* self, const GameText& check, std::int32_t line) {
    if (MessageSize(self) - kHeaderBytes != sizeof(std::uint32_t)) {
        protocol::CheckFailed(check, line);
    }
    std::uint32_t value;
    std::memcpy(&value, CheckedAt(Data(self), kHeaderBytes), sizeof(value));
    return value;
}

}  // namespace

S3RE_HOOK(0x00603310, Lobby_CLMMessageId_GetMessageId, decltype(&Lobby_CLMMessageId_GetMessageId), Original_Lobby_CLMMessageId_GetMessageId,
          Lobby_CLMMessageId_GetMessageId);

// Purpose: The message number a CLMMessageId carries.
std::uint32_t __fastcall Lobby_CLMMessageId_GetMessageId(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return DwordPayload(self, texts::kMessageIdPayloadSize, kLineMessageIdSize);
}

S3RE_HOOK(0x00603560, Lobby_CLMAcknowledgeMessages_Construct, decltype(&Lobby_CLMAcknowledgeMessages_Construct),
          Original_Lobby_CLMAcknowledgeMessages_Construct, Lobby_CLMAcknowledgeMessages_Construct);

// Purpose: Constructor of the protocol message that acknowledges received
// messages (id 0; the numbers are written by the caller).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMAcknowledgeMessages_Construct(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return ::new (self) lobby::CLMAcknowledgeMessages();
}

lobby::CLMAcknowledgeMessages::CLMAcknowledgeMessages() : CLMGeneric(IdNumber(MessageId::AcknowledgeMessages)) {
    S3RE_ORIGINAL_VTABLE(this, kCLMAcknowledgeMessages);
}

S3RE_HOOK(0x00603880, Lobby_CLMMinMissingAcknowledge_Construct, decltype(&Lobby_CLMMinMissingAcknowledge_Construct),
          Original_Lobby_CLMMinMissingAcknowledge_Construct, Lobby_CLMMinMissingAcknowledge_Construct);

// Purpose: Constructor of the protocol message that names the lowest
// message number still missing an acknowledgement (id 1; no payload for 0).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMMinMissingAcknowledge_Construct(s3re::game::framework::CLMGeneric* self, void* /*edx*/, std::uint32_t value) {
    return ::new (self) lobby::CLMMinMissingAcknowledge(value);
}

lobby::CLMMinMissingAcknowledge::CLMMinMissingAcknowledge(std::uint32_t value)
    : CLMGeneric(IdNumber(MessageId::MinMissingAcknowledge)) {
    S3RE_ORIGINAL_VTABLE(this, kCLMMinMissingAcknowledge);
    if (value != 0) {
        Write(&value, sizeof(value));
    }
}

S3RE_HOOK(0x006038e0, Lobby_CLMGeneric_WriteDword, decltype(&Lobby_CLMGeneric_WriteDword), Original_Lobby_CLMGeneric_WriteDword,
          Lobby_CLMGeneric_WriteDword);

// Purpose: Appends a dword to a protocol message's payload.
std::uint32_t __fastcall Lobby_CLMGeneric_WriteDword(framework::CLMGeneric* self, void* /*edx*/, std::uint32_t value) {
    return Write(self, &value, sizeof(value));
}

S3RE_HOOK(0x006038f0, Lobby_CLMGeneric_GetDwordPayload, decltype(&Lobby_CLMGeneric_GetDwordPayload), Original_Lobby_CLMGeneric_GetDwordPayload,
          Lobby_CLMGeneric_GetDwordPayload);

// Purpose: The dword payload of a protocol message that holds exactly one
// (e.g. a CLMMinMissingAcknowledge's or CLMOpenConnection's value).
std::uint32_t __fastcall Lobby_CLMGeneric_GetDwordPayload(framework::CLMGeneric* self, void* /*edx*/) {
    return DwordPayload(self, texts::kDwordPayloadSize, kLineDwordPayloadSize);
}

S3RE_HOOK(0x00603b40, Lobby_CLMCloseConnection_Construct, decltype(&Lobby_CLMCloseConnection_Construct), Original_Lobby_CLMCloseConnection_Construct,
          Lobby_CLMCloseConnection_Construct);

// Purpose: Constructor of the protocol message that closes a connection
// (id 3).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMCloseConnection_Construct(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return ::new (self) lobby::CLMCloseConnection();
}

lobby::CLMCloseConnection::CLMCloseConnection() : CLMGeneric(IdNumber(MessageId::CloseConnection)) {
    S3RE_ORIGINAL_VTABLE(this, kCLMCloseConnection);
}

S3RE_HOOK(0x00603b60, Lobby_CLMOpenConnection_Construct, decltype(&Lobby_CLMOpenConnection_Construct), Original_Lobby_CLMOpenConnection_Construct,
          Lobby_CLMOpenConnection_Construct);

// Purpose: Constructor of the protocol message that opens a connection
// (id 255, with a dword).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMOpenConnection_Construct(framework::CLMGeneric* self, void* /*edx*/, std::uint32_t value) {
    return ::new (self) lobby::CLMOpenConnection(value);
}

lobby::CLMOpenConnection::CLMOpenConnection(std::uint32_t value) : CLMGeneric(IdNumber(MessageId::OpenConnection)) {
    S3RE_ORIGINAL_VTABLE(this, kCLMOpenConnection);
    WriteDword(value);
}

S3RE_HOOK(0x00603bc0, Lobby_CLMAdjustConnectionTimeout_Construct, decltype(&Lobby_CLMAdjustConnectionTimeout_Construct),
          Original_Lobby_CLMAdjustConnectionTimeout_Construct, Lobby_CLMAdjustConnectionTimeout_Construct);

// Purpose: Constructor of the protocol message that changes a connection's
// timeout (id 254, with the new value).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMAdjustConnectionTimeout_Construct(framework::CLMGeneric* self, void* /*edx*/, std::uint32_t value) {
    return ::new (self) lobby::CLMAdjustConnectionTimeout(value);
}

lobby::CLMAdjustConnectionTimeout::CLMAdjustConnectionTimeout(std::uint32_t value)
    : CLMGeneric(IdNumber(MessageId::AdjustConnectionTimeout)) {
    S3RE_ORIGINAL_VTABLE(this, kCLMAdjustConnectionTimeout);
    WriteDword(value);
}

// --- CLMMessageBlock --------------------------------------------------------

S3RE_HOOK(0x00601370, Lobby_CLMMessageBlock_Construct, decltype(&Lobby_CLMMessageBlock_Construct), Original_Lobby_CLMMessageBlock_Construct,
          Lobby_CLMMessageBlock_Construct);

// Purpose: Constructor of a block of protocol messages to send, starting
// with a message number unless it is 0.
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_CLMMessageBlock_Construct(framework::CLMMessageBlock* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key,
                                                         std::uint32_t messageId) {
    return ::new (self) CLMMessageBlock(key, messageId);
}

framework::CLMMessageBlock::CLMMessageBlock(lobby::SocketAddress* key_, std::uint32_t messageId) {
    S3RE_ORIGINAL_VTABLE(this, kCLMMessageBlock);
    S3RE_CALL(kMemoryBlockConstruct, Lobby_CMemoryBlock_Construct)(block.get(), nullptr);
    key = key_;
    firstSent = 0;
    resendAt = 0;
    resends = 0;
    if (messageId != 0) {
        AppendMessageId(messageId);
    }
}

S3RE_HOOK(0x00601400, Lobby_CLMMessageBlock_ConstructFromBytes, decltype(&Lobby_CLMMessageBlock_ConstructFromBytes),
          Original_Lobby_CLMMessageBlock_ConstructFromBytes, Lobby_CLMMessageBlock_ConstructFromBytes);

// Purpose: Constructor of a block of protocol messages from their bytes
// (probably a received block).
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_CLMMessageBlock_ConstructFromBytes(s3re::game::framework::CLMMessageBlock* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key,
                                                                  const void* p, std::uint32_t n) {
    return ::new (self) CLMMessageBlock(key, p, n);
}

framework::CLMMessageBlock::CLMMessageBlock(lobby::SocketAddress* key_, const void* data, std::uint32_t size) {
    S3RE_ORIGINAL_VTABLE(this, kCLMMessageBlock);
    S3RE_CALL(kMemoryBlockConstruct, Lobby_CMemoryBlock_Construct)(block.get(), nullptr);
    key = key_;
    firstSent = 0;
    resendAt = 0;
    resends = 0;
    block->AppendBytes(data, size);
}

S3RE_HOOK(0x006014b0, Lobby_CLMMessageBlock_Destroy,decltype(&Lobby_CLMMessageBlock_Destroy), Original_Lobby_CLMMessageBlock_Destroy,
          Lobby_CLMMessageBlock_Destroy);

// Purpose: Destructor of a block of protocol messages.
void __fastcall Lobby_CLMMessageBlock_Destroy(framework::CLMMessageBlock* self, void* /*edx*/) {
    self->CLMMessageBlock::~CLMMessageBlock();
}

framework::CLMMessageBlock::~CLMMessageBlock() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCLMMessageBlock);
    Clear();
    block->Destroy();
}

S3RE_HOOK(0x006013e0, Lobby_CLMMessageBlock_ScalarDeletingDestructor, decltype(&Lobby_CLMMessageBlock_ScalarDeletingDestructor),
          Original_Lobby_CLMMessageBlock_ScalarDeletingDestructor, Lobby_CLMMessageBlock_ScalarDeletingDestructor);

// Purpose: Destroys a block of protocol messages and frees it when asked.
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_CLMMessageBlock_ScalarDeletingDestructor(framework::CLMMessageBlock* self, void* /*edx*/,
                                                                        std::uint32_t flags) {
    self->Destroy();
    if ((flags & kDeleteFlag) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

S3RE_HOOK(0x00601510, Lobby_CLMMessageBlock_Assign, decltype(&Lobby_CLMMessageBlock_Assign), Original_Lobby_CLMMessageBlock_Assign,
          Lobby_CLMMessageBlock_Assign);

// Purpose: Assignment of a block of protocol messages (bytes and resend
// state).
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_CLMMessageBlock_Assign(framework::CLMMessageBlock* self, void* /*edx*/, const s3re::game::framework::CLMMessageBlock* other) {
    if (self != other) {
        CLMMessageBlock* const to = self;
        const CLMMessageBlock* const from = other;
        self->Clear();
        to->block->Assign(from->block.get());
        to->key = from->key;
        to->firstSent = from->firstSent;
        to->resendAt = from->resendAt;
        to->resends = from->resends;
    }
    return self;
}

S3RE_HOOK(0x006017a0, Lobby_CLMMessageBlock_GetResendAt, decltype(&Lobby_CLMMessageBlock_GetResendAt), Original_Lobby_CLMMessageBlock_GetResendAt,
          Lobby_CLMMessageBlock_GetResendAt);

// Purpose: When a block of protocol messages is due to be sent again.
std::uint32_t* __fastcall Lobby_CLMMessageBlock_GetResendAt(framework::CLMMessageBlock* self, void* /*edx*/, std::uint32_t* out) {
    *out = self->resendAt;
    return out;
}

S3RE_HOOK(0x006017b0, Lobby_CLMMessageBlock_SetSent,decltype(&Lobby_CLMMessageBlock_SetSent), Original_Lobby_CLMMessageBlock_SetSent,
          Lobby_CLMMessageBlock_SetSent);

// Purpose: Stamps a block of protocol messages with the time it was sent.
void __fastcall Lobby_CLMMessageBlock_SetSent(framework::CLMMessageBlock* self, void* /*edx*/, std::uint32_t time) {
    self->firstSent = time;
    self->resendAt = time;
}

S3RE_HOOK(0x006017c0, Lobby_CLMMessageBlock_ScheduleResend,decltype(&Lobby_CLMMessageBlock_ScheduleResend), Original_Lobby_CLMMessageBlock_ScheduleResend,
          Lobby_CLMMessageBlock_ScheduleResend);

// Purpose: Schedules the next resend of an unacknowledged block of protocol
// messages, waiting longer after each resend (750 ms up to 5 s).
void __fastcall Lobby_CLMMessageBlock_ScheduleResend(framework::CLMMessageBlock* self, void* /*edx*/, std::uint32_t now) {
    CLMMessageBlock* const block = self;
    std::int32_t resends = block->resends;
    // The table is read with any count; the counts that occur are 0..4.
    block->resendAt = static_cast<std::uint32_t>(g_messageResendDelays[resends]) + now;
    if (resends <= kMaxCountedResends) {
        ++resends;
        block->resends = resends;
    }
}

S3RE_HOOK(0x006017f0, Lobby_CLMMessageBlock_AppendMessage,decltype(&Lobby_CLMMessageBlock_AppendMessage), Original_Lobby_CLMMessageBlock_AppendMessage,
          Lobby_CLMMessageBlock_AppendMessage);

// Purpose: Appends a protocol message to a block of messages to send.
void __fastcall Lobby_CLMMessageBlock_AppendMessage(framework::CLMMessageBlock* self, void* /*edx*/, const void* message) {
    CMemoryBlock* const bytes = Data(const_cast<void*>(message));
    self->block->Append(bytes);
}

S3RE_HOOK(0x00601d10, Lobby_CLMMessageBlock_AppendMessageId,decltype(&Lobby_CLMMessageBlock_AppendMessageId),
          Original_Lobby_CLMMessageBlock_AppendMessageId, Lobby_CLMMessageBlock_AppendMessageId);

// Purpose: Appends a message number message (CLMMessageId) to a block of
// messages to send.
void __fastcall Lobby_CLMMessageBlock_AppendMessageId(framework::CLMMessageBlock* self, void* /*edx*/, std::uint32_t id) {
    msvc6::ObjectBytes<CLMGeneric> message;
    S3RE_CALL(kMessageIdConstruct, Lobby_CLMMessageId_Construct)(message.get(), nullptr, id);
    self->AppendMessage(message.get());
    message->Destroy();
}

S3RE_HOOK(0x00601d70, Lobby_CLMMessageBlock_FirstMessageId, decltype(&Lobby_CLMMessageBlock_FirstMessageId), Original_Lobby_CLMMessageBlock_FirstMessageId,
          Lobby_CLMMessageBlock_FirstMessageId);

// Purpose: The message number at the start of a block of protocol messages
// (0 if the block doesn't start with one).
std::uint32_t __fastcall Lobby_CLMMessageBlock_FirstMessageId(framework::CLMMessageBlock* self, void* /*edx*/) {
    msvc6::ObjectBytes<CLMGeneric> first;
    first->ConstructEmpty();
    framework::CMemoryBlock* bytes = self->block.get();
    const std::uint32_t size = BlockSize(bytes);
    msvc6::ObjectBytes<CLMGeneric> parsed;
    parsed->ConstructFromData(CheckedAt(bytes, 0), 0, size);
    first->block->Assign(parsed->block.get());
    parsed->Destroy();
    std::uint32_t id = 0;
    if ((first->GetId() & 0xFF) == static_cast<std::uint32_t>(MessageId::MessageId)) {
        id = S3RE_CALL(kGetMessageId, Lobby_CLMMessageId_GetMessageId)(first.get(), nullptr);
    }
    first->Destroy();
    return id;
}

S3RE_HOOK(0x00601e20, Lobby_CLMMessageBlock_Clear, decltype(&Lobby_CLMMessageBlock_Clear), Original_Lobby_CLMMessageBlock_Clear,
          Lobby_CLMMessageBlock_Clear);

// Purpose: Empties a block of protocol messages and resets its resend
// state.
std::uint32_t __fastcall Lobby_CLMMessageBlock_Clear(framework::CLMMessageBlock* self, void* /*edx*/) {
    CLMMessageBlock* const block = self;
    S3RE_CALL(kFreeBlock, Lobby_FreeBlock_601250)(block->block.get(), nullptr);
    block->key = 0;
    block->firstSent = 0;
    block->resendAt = 0;
    block->resends = 0;
    return 0;
}

S3RE_HOOK(0x00603ef0, Lobby_ResetRecord_603ef0, decltype(&Lobby_ResetRecord_603ef0), Original_Lobby_ResetRecord_603ef0, Lobby_ResetRecord_603ef0);

// Purpose: Resets four fields of a lobby protocol record (which one is not
// known; no caller identified it yet).
void* __fastcall Lobby_ResetRecord_603ef0(void* self, void* /*edx*/) {
    auto* const fields = static_cast<std::uint32_t*>(self);  // raw-ok: unidentified record
    fields[0] = 0;
    fields[1] = 0;
    fields[5] = 0;
    fields[6] = 0;
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Random sequences of operations on three messages and two message blocks
// per side, one side through the originals and one through ours, on the
// game's heap. Only operations whose checks pass are made (the failed checks
// throw; the emulator specs cover them). After every step: EAX, the strings
// and bytes read, and the state of every object (vtables, fields, the used
// bytes; the data pointers themselves differ).

namespace {

struct Ops {
    CheckedAtFn checkedAt;
    GetHeaderFn getHeader;
    ThisFn getSize;
    ThisFn getId;
    GetDataFn getData;
    WriteFn write;
    WriteStringFn writeString;
    ReadFn read;
    ReadDwordFn readDword;
    ReadStringFn readString;
    FromDataFn fromData;
    ThisFn constructEmpty;
    This1Fn genericDelete;
    This1Fn messageId;
    ThisFn getMessageId;
    ThisFn acknowledge;
    This1Fn minMissing;
    This1Fn writeDword;
    ThisFn dwordPayload;
    ThisFn close;
    This1Fn open;
    This1Fn adjust;
    This2Fn blockConstruct;
    BlockFromBytesFn blockFromBytes;
    ThisFn blockDestroy;
    This1Fn blockDelete;
    ObjFn blockAssign;
    OutFn getResendAt;
    This1Fn setSent;
    This1Fn scheduleResend;
    ObjFn appendMessage;
    This1Fn appendMessageId;
    ThisFn firstMessageId;
    ThisFn clear;
    ThisFn resetRecord;
};

Ops OriginalOps() {
    return {reinterpret_cast<CheckedAtFn>(Original_Lobby_MemoryBlock_CheckedAt),
            reinterpret_cast<GetHeaderFn>(Original_Lobby_CLMGeneric_GetHeader),
            reinterpret_cast<ThisFn>(Original_Lobby_CLMGeneric_GetSize),
            reinterpret_cast<ThisFn>(Original_Lobby_CLMGeneric_GetId),
            reinterpret_cast<GetDataFn>(Original_Lobby_CLMGeneric_GetData),
            reinterpret_cast<WriteFn>(Original_Lobby_CLMGeneric_Write),
            Original_Lobby_CLMGeneric_WriteString,
            reinterpret_cast<ReadFn>(Original_Lobby_CLMGeneric_Read),
            Original_Lobby_CLMGeneric_ReadDword,
            Original_Lobby_CLMGeneric_ReadString,
            test::AnyFunction(Original_Lobby_CLMGeneric_ConstructFromData),
            test::AnyFunction(Original_Lobby_CLMGeneric_ConstructEmpty),
            test::AnyFunction(Original_Lobby_CLMGeneric_ScalarDeletingDestructor),
            test::AnyFunction(Original_Lobby_CLMMessageId_Construct),
            test::AnyFunction(Original_Lobby_CLMMessageId_GetMessageId),
            test::AnyFunction(Original_Lobby_CLMAcknowledgeMessages_Construct),
            test::AnyFunction(Original_Lobby_CLMMinMissingAcknowledge_Construct),
            reinterpret_cast<This1Fn>(Original_Lobby_CLMGeneric_WriteDword),
            reinterpret_cast<ThisFn>(Original_Lobby_CLMGeneric_GetDwordPayload),
            test::AnyFunction(Original_Lobby_CLMCloseConnection_Construct),
            test::AnyFunction(Original_Lobby_CLMOpenConnection_Construct),
            test::AnyFunction(Original_Lobby_CLMAdjustConnectionTimeout_Construct),
            test::AnyFunction(Original_Lobby_CLMMessageBlock_Construct),
            test::AnyFunction(Original_Lobby_CLMMessageBlock_ConstructFromBytes),
            test::AnyFunction(Original_Lobby_CLMMessageBlock_Destroy),
            test::AnyFunction(Original_Lobby_CLMMessageBlock_ScalarDeletingDestructor),
            test::AnyFunction(Original_Lobby_CLMMessageBlock_Assign),
            Original_Lobby_CLMMessageBlock_GetResendAt,
            static_cast<This1Fn>(test::AnyFunction(Original_Lobby_CLMMessageBlock_SetSent)),
            static_cast<This1Fn>(test::AnyFunction(Original_Lobby_CLMMessageBlock_ScheduleResend)),
            test::AnyFunction(Original_Lobby_CLMMessageBlock_AppendMessage),
            static_cast<This1Fn>(test::AnyFunction(Original_Lobby_CLMMessageBlock_AppendMessageId)),
            reinterpret_cast<ThisFn>(Original_Lobby_CLMMessageBlock_FirstMessageId),
            reinterpret_cast<ThisFn>(Original_Lobby_CLMMessageBlock_Clear),
            static_cast<ThisFn>(test::AnyFunction(Original_Lobby_ResetRecord_603ef0))};
}

Ops OurOps() {
    return {reinterpret_cast<CheckedAtFn>(&Lobby_MemoryBlock_CheckedAt),
            reinterpret_cast<GetHeaderFn>(&Lobby_CLMGeneric_GetHeader),
            reinterpret_cast<ThisFn>(&Lobby_CLMGeneric_GetSize),
            reinterpret_cast<ThisFn>(&Lobby_CLMGeneric_GetId),
            reinterpret_cast<GetDataFn>(&Lobby_CLMGeneric_GetData),
            reinterpret_cast<WriteFn>(&Lobby_CLMGeneric_Write),
            &Lobby_CLMGeneric_WriteString,
            reinterpret_cast<ReadFn>(&Lobby_CLMGeneric_Read),
            &Lobby_CLMGeneric_ReadDword,
            &Lobby_CLMGeneric_ReadString,
            test::AnyFunction(&Lobby_CLMGeneric_ConstructFromData),
            test::AnyFunction(&Lobby_CLMGeneric_ConstructEmpty),
            test::AnyFunction(&Lobby_CLMGeneric_ScalarDeletingDestructor),
            test::AnyFunction(&Lobby_CLMMessageId_Construct),
            test::AnyFunction(&Lobby_CLMMessageId_GetMessageId),
            test::AnyFunction(&Lobby_CLMAcknowledgeMessages_Construct),
            test::AnyFunction(&Lobby_CLMMinMissingAcknowledge_Construct),
            reinterpret_cast<This1Fn>(&Lobby_CLMGeneric_WriteDword),
            reinterpret_cast<ThisFn>(&Lobby_CLMGeneric_GetDwordPayload),
            test::AnyFunction(&Lobby_CLMCloseConnection_Construct),
            test::AnyFunction(&Lobby_CLMOpenConnection_Construct),
            test::AnyFunction(&Lobby_CLMAdjustConnectionTimeout_Construct),
            test::AnyFunction(&Lobby_CLMMessageBlock_Construct),
            test::AnyFunction(&Lobby_CLMMessageBlock_ConstructFromBytes),
            test::AnyFunction(&Lobby_CLMMessageBlock_Destroy),
            test::AnyFunction(&Lobby_CLMMessageBlock_ScalarDeletingDestructor),
            test::AnyFunction(&Lobby_CLMMessageBlock_Assign),
            &Lobby_CLMMessageBlock_GetResendAt,
            static_cast<This1Fn>(test::AnyFunction(&Lobby_CLMMessageBlock_SetSent)),
            static_cast<This1Fn>(test::AnyFunction(&Lobby_CLMMessageBlock_ScheduleResend)),
            test::AnyFunction(&Lobby_CLMMessageBlock_AppendMessage),
            static_cast<This1Fn>(test::AnyFunction(&Lobby_CLMMessageBlock_AppendMessageId)),
            reinterpret_cast<ThisFn>(&Lobby_CLMMessageBlock_FirstMessageId),
            reinterpret_cast<ThisFn>(&Lobby_CLMMessageBlock_Clear),
            static_cast<ThisFn>(test::AnyFunction(&Lobby_ResetRecord_603ef0))};
}

constexpr int kMessages = 3;
constexpr int kBlocks = 2;

struct Side {
    msvc6::ObjectBytes<CLMGeneric> messages[kMessages];
    msvc6::ObjectBytes<CLMMessageBlock> blocks[kBlocks];
};

std::uint32_t HeaderOf(const CMemoryBlock& block) {
    std::uint32_t header = 0;
    std::memcpy(&header, block.data, 4);
    return header;
}

// The checks of GetSize / GetData pass.
bool HasValidSize(const CLMGeneric& m) {
    return m.block->used >= 4 && (HeaderOf(*m.block) >> 16) >= 4;
}

bool SameBlock(test::Context& ctx, const CMemoryBlock& a, const CMemoryBlock& b) {
    bool same = S3RE_EXPECT_EQ(msvc6::VtableWord(&a), msvc6::VtableWord(&b));
    same &= S3RE_EXPECT_EQ(a.reserved, b.reserved);
    same &= S3RE_EXPECT_EQ(a.used, b.used);
    same &= S3RE_EXPECT_EQ(a.data == nullptr, b.data == nullptr);
    if (same && a.data != nullptr) {
        same &= S3RE_EXPECT_MEM_EQ(a.data, b.data, a.used);
    }
    return same;
}

bool SameSides(test::Context& ctx, const Side& a, const Side& b) {
    bool same = true;
    for (int i = 0; i < kMessages && same; ++i) {
        same &= S3RE_EXPECT_EQ(msvc6::VtableWord(a.messages[i].get()), msvc6::VtableWord(b.messages[i].get()));
        same &= SameBlock(ctx, *a.messages[i]->block, *b.messages[i]->block);
    }
    for (int i = 0; i < kBlocks && same; ++i) {
        same &= S3RE_EXPECT_EQ(msvc6::VtableWord(a.blocks[i].get()), msvc6::VtableWord(b.blocks[i].get()));
        same &= SameBlock(ctx, *a.blocks[i]->block, *b.blocks[i]->block);
        same &= S3RE_EXPECT_EQ(a.blocks[i]->key, b.blocks[i]->key);
        same &= S3RE_EXPECT_EQ(a.blocks[i]->firstSent, b.blocks[i]->firstSent);
        same &= S3RE_EXPECT_EQ(a.blocks[i]->resendAt, b.blocks[i]->resendAt);
        same &= S3RE_EXPECT_EQ(a.blocks[i]->resends, b.blocks[i]->resends);
    }
    return same;
}

bool SameString(test::Context& ctx, const String& a, const String& b) {
    bool same = S3RE_EXPECT_EQ(a.len, b.len);
    same &= S3RE_EXPECT_EQ(a.res, b.res);
    same &= S3RE_EXPECT_EQ(a.ptr == nullptr, b.ptr == nullptr);
    if (same && a.ptr != nullptr) {
        same &= S3RE_EXPECT_MEM_EQ(a.ptr - 1, b.ptr - 1, a.len + 2);  // reference count, text, zero
    }
    return same;
}

void FreeString(String* s) {
    StringTidy(s, 1);
}

// Builds message i on both sides with a random constructor; EAX relative
// to the object on both sides.
void BuildMessage(test::Context& ctx, const Ops& original, const Ops& candidate, Side& a, Side& b, int i,
                  std::uint32_t& ra, std::uint32_t& rb) {
    const std::uint32_t value = ctx.rng().Chance(1, 4) ? 0 : ctx.rng().Next32();
    framework::CLMGeneric* ma = a.messages[i].get();
    framework::CLMGeneric* mb = b.messages[i].get();
    switch (ctx.rng().Below(8)) {
        case 0: ra = original.messageId(ma, nullptr, value); rb = candidate.messageId(mb, nullptr, value); break;
        case 1: ra = original.acknowledge(ma, nullptr); rb = candidate.acknowledge(mb, nullptr); break;
        case 2: ra = original.minMissing(ma, nullptr, value); rb = candidate.minMissing(mb, nullptr, value); break;
        case 3: ra = original.close(ma, nullptr); rb = candidate.close(mb, nullptr); break;
        case 4: ra = original.open(ma, nullptr, value); rb = candidate.open(mb, nullptr, value); break;
        case 5: ra = original.adjust(ma, nullptr, value); rb = candidate.adjust(mb, nullptr, value); break;
        case 6: ra = original.constructEmpty(ma, nullptr); rb = candidate.constructEmpty(mb, nullptr); break;
        default: {
            // From received bytes: a header with a size, then payload.
            std::uint8_t bytes[48];
            ctx.rng().Fill(bytes, sizeof(bytes));
            const std::uint16_t headerSize = static_cast<std::uint16_t>(ctx.rng().Below(40));
            std::memcpy(bytes + 2, &headerSize, 2);
            const std::uint32_t size = ctx.rng().Chance(1, 2) ? 0 : ctx.rng().Below(48);
            const std::int32_t maxSize = static_cast<std::int32_t>(headerSize + ctx.rng().Below(8));
            const void* data = ctx.rng().Chance(1, 8) ? nullptr : bytes;
            ra = original.fromData(ma, nullptr, data, size, maxSize);
            rb = candidate.fromData(mb, nullptr, data, size, maxSize);
            break;
        }
    }
    ra -= Address(ma);
    rb -= Address(mb);
}

void CompareProtocol(test::Context& ctx, const Ops& candidate, int sequences) {
    const Ops original = OriginalOps();
    for (int sequence = 0; sequence < sequences; ++sequence) {
        Side a{};
        Side b{};
        for (int i = 0; i < kMessages; ++i) {
            std::uint32_t ra = 0, rb = 0;
            BuildMessage(ctx, original, candidate, a, b, i, ra, rb);
        }
        for (int i = 0; i < kBlocks; ++i) {
            const std::uint32_t key = ctx.rng().Next32();
            const std::uint32_t id = ctx.rng().Chance(1, 3) ? 0 : ctx.rng().Next32();
            original.blockConstruct(a.blocks[i].get(), nullptr, key, id);
            candidate.blockConstruct(b.blocks[i].get(), nullptr, key, id);
        }
        if (!SameSides(ctx, a, b)) {
            ctx.Fail(__FILE__, __LINE__, "  sequence %d: construction", sequence);
            return;
        }
        for (int step = 0; step < 40; ++step) {
            const int op = static_cast<int>(ctx.rng().Below(24));
            const int i = static_cast<int>(ctx.rng().Below(kMessages));
            const int k = static_cast<int>(ctx.rng().Below(kBlocks));
            CLMGeneric& ma = *a.messages[i];
            CLMGeneric& mb = *b.messages[i];
            CLMMessageBlock& ba = *a.blocks[k];
            CLMMessageBlock& bb = *b.blocks[k];
            const std::uint32_t value = ctx.rng().Next32();
            std::uint32_t ra = 0, rb = 0;
            bool same = true;
            switch (op) {
                case 0:
                    if (ma.block->used == 0) {
                        continue;
                    }
                    {
                        const std::uint32_t index = ctx.rng().Below(ma.block->used);
                        ra = static_cast<std::uint32_t>(original.checkedAt(ma.block.get(), nullptr, index) -
                                                        ma.block->data);
                        rb = static_cast<std::uint32_t>(candidate.checkedAt(mb.block.get(), nullptr, index) -
                                                        mb.block->data);
                    }
                    break;
                case 1: {
                    if (ma.block->used < 4) {
                        continue;
                    }
                    std::uint32_t ha = 0, hb = 0;
                    ra = original.getHeader(&ma, nullptr, &ha) == &ha ? ha : 1;
                    rb = candidate.getHeader(&mb, nullptr, &hb) == &hb ? hb : 2;
                    break;
                }
                case 2:
                    if (!HasValidSize(ma)) {
                        continue;
                    }
                    ra = original.getSize(&ma, nullptr);
                    rb = candidate.getSize(&mb, nullptr);
                    break;
                case 3:
                    if (ma.block->used < 4) {
                        continue;
                    }
                    ra = original.getId(&ma, nullptr) & 0xFF;
                    rb = candidate.getId(&mb, nullptr) & 0xFF;
                    break;
                case 4:
                    if (ma.block->used < 4) {
                        continue;
                    }
                    ra = Address(original.getData(&ma, nullptr)) - Address(&ma);
                    rb = Address(candidate.getData(&mb, nullptr)) - Address(&mb);
                    break;
                case 5: {
                    if (ma.block->used < 4) {
                        continue;
                    }
                    std::uint8_t bytes[24];
                    ctx.rng().Fill(bytes, sizeof(bytes));
                    const std::uint32_t n = ctx.rng().Below(sizeof(bytes) + 1);
                    ra = original.write(&ma, nullptr, bytes, n);
                    rb = candidate.write(&mb, nullptr, bytes, n);
                    break;
                }
                case 6: {
                    if (ma.block->used < 4) {
                        continue;
                    }
                    char text[16];
                    const std::uint32_t length = ctx.rng().Below(sizeof(text));
                    for (std::uint32_t c = 0; c < length; ++c) {
                        text[c] = static_cast<char>('a' + ctx.rng().Below(26));
                    }
                    text[length] = 0;
                    String s{};
                    if (!ctx.rng().Chance(1, 4)) {
                        StringAssignChars(&s, text, length);
                    }
                    ra = original.writeString(&ma, nullptr, &s);
                    rb = candidate.writeString(&mb, nullptr, &s);
                    FreeString(&s);
                    break;
                }
                case 7:
                case 8: {
                    // Only reads inside the header's size and the used bytes.
                    if (!HasValidSize(ma)) {
                        continue;
                    }
                    const std::uint32_t size = HeaderOf(*ma.block) >> 16;
                    const std::uint32_t limit = size < ma.block->used ? size : ma.block->used;
                    const std::uint32_t n = op == 7 ? ctx.rng().Below(9) : 4;
                    if (limit < 4 + n) {
                        continue;
                    }
                    const bool withOffset = ctx.rng().Chance(3, 4);
                    std::int32_t offsetA =
                        withOffset ? static_cast<std::int32_t>(ctx.rng().Below(limit - 4 - n + 1)) : 0;
                    if (4 + static_cast<std::uint32_t>(offsetA) >= ma.block->used) {
                        continue;
                    }
                    std::int32_t offsetB = offsetA;
                    std::uint8_t outA[12] = {}, outB[12] = {};
                    if (op == 7) {
                        ra = original.read(&ma, nullptr, outA, n, withOffset ? &offsetA : nullptr);
                        rb = candidate.read(&mb, nullptr, outB, n, withOffset ? &offsetB : nullptr);
                    } else {
                        ra = original.readDword(&ma, nullptr, withOffset ? &offsetA : nullptr);
                        rb = candidate.readDword(&mb, nullptr, withOffset ? &offsetB : nullptr);
                    }
                    same &= S3RE_EXPECT_MEM_EQ(outA, outB, sizeof(outA));
                    same &= S3RE_EXPECT_EQ(offsetA, offsetB);
                    break;
                }
                case 9: {
                    // ReadString at an offset whose text ends inside the message.
                    if (!HasValidSize(ma) || ma.block->used <= 4) {
                        continue;
                    }
                    const std::uint32_t size = HeaderOf(*ma.block) >> 16;
                    const std::uint32_t start = ctx.rng().Below(ma.block->used - 4);
                    const std::uint8_t* end = static_cast<const std::uint8_t*>(
                        std::memchr(ma.block->data + 4 + start, 0, ma.block->used - 4 - start));
                    if (end == nullptr) {
                        continue;
                    }
                    const std::uint32_t length = static_cast<std::uint32_t>(end - (ma.block->data + 4 + start));
                    if (size < 4 + start + length + 1) {
                        continue;
                    }
                    const bool withOffset = start != 0 || ctx.rng().Chance(1, 2);
                    std::int32_t offsetA = static_cast<std::int32_t>(start);
                    std::int32_t offsetB = offsetA;
                    String sa{}, sb{};
                    ra = Address(original.readString(&ma, nullptr, &sa, withOffset ? &offsetA : nullptr)) - Address(&sa);
                    rb = Address(candidate.readString(&mb, nullptr, &sb, withOffset ? &offsetB : nullptr)) -
                         Address(&sb);
                    same &= SameString(ctx, sa, sb);
                    same &= S3RE_EXPECT_EQ(offsetA, offsetB);
                    FreeString(&sa);
                    FreeString(&sb);
                    break;
                }
                case 10: {
                    // Rebuild a message (the destructor through the scalar deleting one, flag 0).
                    ra = original.genericDelete(&ma, nullptr, 0) - Address(&ma);
                    rb = candidate.genericDelete(&mb, nullptr, 0) - Address(&mb);
                    std::uint32_t builtA = 0, builtB = 0;
                    BuildMessage(ctx, original, candidate, a, b, i, builtA, builtB);
                    ra |= builtA << 4;
                    rb |= builtB << 4;
                    break;
                }
                case 11:
                    if (!HasValidSize(ma) || (HeaderOf(*ma.block) >> 16) != 8 || ma.block->used <= 4) {
                        continue;
                    }
                    if (ctx.rng().Chance(1, 2)) {
                        ra = original.getMessageId(&ma, nullptr);
                        rb = candidate.getMessageId(&mb, nullptr);
                    } else {
                        ra = original.dwordPayload(&ma, nullptr);
                        rb = candidate.dwordPayload(&mb, nullptr);
                    }
                    break;
                case 12:
                    if (ma.block->used < 4) {
                        continue;
                    }
                    ra = original.writeDword(&ma, nullptr, value);
                    rb = candidate.writeDword(&mb, nullptr, value);
                    break;
                case 13: {
                    // A heap message through the deleting destructor (flag 1).
                    void* ha = msvc6::GameOperatorNew(sizeof(CLMGeneric));
                    void* hb = msvc6::GameOperatorNew(sizeof(CLMGeneric));
                    original.messageId(ha, nullptr, value);
                    candidate.messageId(hb, nullptr, value);
                    ra = original.genericDelete(ha, nullptr, 1) == Address(ha);
                    rb = candidate.genericDelete(hb, nullptr, 1) == Address(hb);
                    break;
                }
                case 14: {
                    std::uint8_t bytes[32];
                    ctx.rng().Fill(bytes, sizeof(bytes));
                    const std::uint32_t n = ctx.rng().Below(sizeof(bytes) + 1);
                    const std::uint32_t key = ctx.rng().Next32();
                    original.blockDestroy(&ba, nullptr);
                    candidate.blockDestroy(&bb, nullptr);
                    if (ctx.rng().Chance(1, 2)) {
                        ra = original.blockFromBytes(&ba, nullptr, key, bytes, n) - Address(&ba);
                        rb = candidate.blockFromBytes(&bb, nullptr, key, bytes, n) - Address(&bb);
                    } else {
                        ra = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(original.blockConstruct(&ba, nullptr, key, value)) - Address(&ba));
                        rb = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(candidate.blockConstruct(&bb, nullptr, key, value)) - Address(&bb));
                    }
                    break;
                }
                case 15: {
                    const int other = static_cast<int>(ctx.rng().Below(kBlocks));
                    ra = original.blockAssign(&ba, nullptr, a.blocks[other].get()) - Address(&ba);
                    rb = candidate.blockAssign(&bb, nullptr, b.blocks[other].get()) - Address(&bb);
                    break;
                }
                case 16: {
                    std::uint32_t oa = 0, ob = 0;
                    ra = original.getResendAt(&ba, nullptr, &oa) == &oa ? oa : 1;
                    rb = candidate.getResendAt(&bb, nullptr, &ob) == &ob ? ob : 2;
                    break;
                }
                case 17:
                    ra = original.setSent(&ba, nullptr, value);
                    rb = candidate.setSent(&bb, nullptr, value);
                    break;
                case 18:
                    if (ctx.rng().Chance(1, 4)) {
                        // Any count the table covers (it is only ever 0..4).
                        ba.resends = bb.resends = static_cast<std::int32_t>(ctx.rng().Below(5));
                    }
                    ra = original.scheduleResend(&ba, nullptr, value);
                    rb = candidate.scheduleResend(&bb, nullptr, value);
                    break;
                case 19:
                    if (ma.block->used < 4) {
                        continue;
                    }
                    ra = original.appendMessage(&ba, nullptr, &ma);
                    rb = candidate.appendMessage(&bb, nullptr, &mb);
                    break;
                case 20:
                    ra = original.appendMessageId(&ba, nullptr, value);
                    rb = candidate.appendMessageId(&bb, nullptr, value);
                    break;
                case 21: {
                    // Only blocks whose first message is whole and, if it is
                    // a CLMMessageId, holds 8 bytes.
                    const CMemoryBlock& bytes = *ba.block;
                    if (bytes.used < 4) {
                        continue;
                    }
                    const std::uint32_t header = HeaderOf(bytes);
                    const std::uint32_t size = header >> 16;
                    if (size < 4 || size > bytes.used || ((header & 0xFF) == 2 && size != 8)) {
                        continue;
                    }
                    ra = original.firstMessageId(&ba, nullptr);
                    rb = candidate.firstMessageId(&bb, nullptr);
                    break;
                }
                case 22:
                    ra = original.clear(&ba, nullptr);
                    rb = candidate.clear(&bb, nullptr);
                    break;
                default: {
                    std::uint32_t ra7[7], rb7[7];
                    for (int w = 0; w < 7; ++w) {
                        ra7[w] = rb7[w] = ctx.rng().Next32();
                    }
                    ra = original.resetRecord(ra7, nullptr) - Address(ra7);
                    rb = candidate.resetRecord(rb7, nullptr) - Address(rb7);
                    same &= S3RE_EXPECT_MEM_EQ(ra7, rb7, sizeof(ra7));
                    break;
                }
            }
            same &= S3RE_EXPECT_EQ(ra, rb);
            same &= SameSides(ctx, a, b);
            if (!same) {
                ctx.Fail(__FILE__, __LINE__, "  sequence %d step %d: op %d i=%d k=%d", sequence, step, op, i, k);
                return;
            }
        }
        for (int i = 0; i < kMessages; ++i) {
            Call(kGenericDestroy, a.messages[i].get());
            Call(kGenericDestroy, b.messages[i].get());
        }
        for (int i = 0; i < kBlocks; ++i) {
            original.blockDestroy(a.blocks[i].get(), nullptr);
            candidate.blockDestroy(b.blocks[i].get(), nullptr);
        }
    }
}

std::uint32_t __fastcall WrongScheduleResend(framework::CLMGeneric* self, void* edx, std::uint32_t now) {
    const std::int32_t resends = MessageBlock(reinterpret_cast<framework::CLMMessageBlock*>(self))->resends;
    Lobby_CLMMessageBlock_ScheduleResend(reinterpret_cast<framework::CLMMessageBlock*>(self), edx, now);
    const std::uint32_t result = 0;
    if (resends == 1) {
        MessageBlock(reinterpret_cast<framework::CLMMessageBlock*>(self))->resendAt +=
            1500;  // wrong: the third delay after the first resend
    }
    return result;
}

std::uint32_t __fastcall WrongRead(framework::CLMGeneric* self, void* edx, void* out, std::uint32_t n, std::int32_t* offset) {
    const std::uint32_t result = Lobby_CLMGeneric_Read(self, edx, out, n, offset);
    if (offset != nullptr && n == 0) {
        *offset += 1;  // wrong: advances on an empty read
    }
    return result;
}

}  // namespace

S3RE_TEST(LobbyProtocol_MatchOriginal) {
    CompareProtocol(ctx, OurOps(), 1500);
}

S3RE_TEST(LobbyProtocol_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Ops wrong = OurOps();
        wrong.scheduleResend = test::AnyFunction(&WrongScheduleResend);
        CompareProtocol(probe, wrong, 300);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Ops wrong = OurOps();
        wrong.read = test::AnyFunction(&WrongRead);
        CompareProtocol(probe, wrong, 300);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

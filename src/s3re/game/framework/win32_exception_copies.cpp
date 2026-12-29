// Copy constructors of the framework's exception classes and two folded
// member getters (Win32\Classes.cpp; RTTI names; framework-r11). The
// compiler uses the copy constructors when it copies a thrown exception
// object (catch by value, the error report).
//
// Win32::CException::CException_copy (0x00610690) and
// Win32::CRunTimeError::CRunTimeError_copy (0x00610510): (const CException&
//   other, mostDerived) ret 8: if mostDerived, the virtual-base pointer (+4)
//   = 0x65d898 / 0x65d884; +0 = CObject's vtable 0x65d67c; the message (+8)
//   made empty with the low byte of mostDerived as allocator byte and
//   assigned other's message (assign(x, 0, npos) inlined: shares the buffer
//   when it can); +0 = 0x65d890 / 0x65d744. EAX = this. (Their code for a
//   copy from the object itself, where the message would be its own
//   argument, can't run: a constructor's object is never its argument.)
// GetMemberString1c (0x00613910, a folded getter; callers: the
//   CHResult location and the like): (string* result) ret 4: *result =
//   copy of the string at +0x1c (made empty with the low byte of `result`
//   as allocator byte, then assign(x, 0, npos) inlined). EAX = result.
// GetMemberDword18 (0x00613900, a folded getter): EAX = the dword at +0x18
//   (4 bytes, hooked through the padding after it).

#include "game/framework/exceptions.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "msvc6/allocator_byte.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using framework::CException;
using msvc6::String;

std::uint8_t LowByte(std::uintptr_t value) { return static_cast<std::uint8_t>(value); }

// `target` (not yet constructed) = copy of `source`: the inlined
// "allocator byte, empty, assign(source, 0, npos)".
void CopyString(String* target, std::uint8_t allocator, const String* source) {
    target->allocator = allocator;
    target->ptr = nullptr;
    target->len = 0;
    target->res = 0;
    msvc6::String_AssignSubstr(target, nullptr, source, 0, msvc6::detail::Npos());
}

}  // namespace

using ExceptionCopyFn = void*(__fastcall*)(void* self, void* edx, const s3re::game::framework::CException* other, std::uint32_t mostDerived);

framework::CException* __fastcall Win32_CException_CopyConstruct(s3re::game::framework::CException* self, void* edx, const s3re::game::framework::CException* other, std::uint32_t mostDerived);
s3re::game::framework::CRunTimeError* __fastcall Win32_CRunTimeError_CopyConstruct(s3re::game::framework::CRunTimeError* self, void* edx, const s3re::game::framework::CRunTimeError* other,
                                                   std::uint32_t mostDerived);
String* __fastcall GetMemberString1c(const framework::CHResult* self, void* edx, String* result);
std::uint32_t __fastcall GetMemberDword18(const framework::CHResult* self, void* edx);

// The constructors under their second names, with the most-derived flag
// (S3RE_PART_FUNCTION).
extern "C" {
S3RE_CONSTRUCT_PART(framework::CException, Win32_CException_CopyConstructPart, const framework::CException* other,
                    std::uint32_t mostDerived);
S3RE_CONSTRUCT_PART(framework::CRunTimeError, Win32_CRunTimeError_CopyConstructPart,
                    const framework::CRunTimeError* other, std::uint32_t mostDerived);
}

S3RE_HOOK(0x00610690, Win32_CException_CopyConstruct, decltype(&Win32_CException_CopyConstruct), Original_Win32_CException_CopyConstruct,
          Win32_CException_CopyConstruct);
S3RE_HOOK(0x00610510, Win32_CRunTimeError_CopyConstruct, decltype(&Win32_CRunTimeError_CopyConstruct), Original_Win32_CRunTimeError_CopyConstruct,
          Win32_CRunTimeError_CopyConstruct);
using StringGetterFn = decltype(&GetMemberString1c);
S3RE_HOOK(0x00613910, GetMemberString1c, StringGetterFn, Original_GetMemberString1c, GetMemberString1c);
using DwordGetterFn = decltype(&GetMemberDword18);
S3RE_HOOK(0x00613900, GetMemberDword18, DwordGetterFn, Original_GetMemberDword18, GetMemberDword18);

// Purpose: copies a framework exception (its message).
framework::CException* __fastcall Win32_CException_CopyConstruct(framework::CException* self, void* edx, const framework::CException* other, std::uint32_t mostDerived) {
    Win32_CException_CopyConstructPart(self, S3RE_PART_EDX(edx) other, mostDerived);
    self->message.allocator = LowByte(mostDerived);
    return self;
}

framework::CException::CException(const CException& other)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCException)), CObject(other) {
    S3RE_PART_FUNCTION(Win32_CException_CopyConstructPart, 16);
    CopyString(&message, 0, &other.message);
    S3RE_ORIGINAL_VTABLE(this, kCException);
}

// Purpose: copies a run-time error exception (its message).
framework::CRunTimeError* __fastcall Win32_CRunTimeError_CopyConstruct(framework::CRunTimeError* self, void* edx, const framework::CRunTimeError* other, std::uint32_t mostDerived) {
    Win32_CRunTimeError_CopyConstructPart(self, S3RE_PART_EDX(edx) other, mostDerived);
    self->message.allocator = LowByte(mostDerived);
    return self;
}

framework::CRunTimeError::CRunTimeError(const CRunTimeError& other)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCRunTimeError)), CException(other) {
    S3RE_PART_FUNCTION(Win32_CRunTimeError_CopyConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(this, kCRunTimeError);
}

// Purpose: returns a copy of an object's string member at +0x1c (a getter
// shared by several classes).
String* __fastcall GetMemberString1c(const framework::CHResult* self, void* /*edx*/, String* result) {
    CopyString(result, msvc6::AllocatorByteFrom(result), &self->location);
    return result;
}

// The same function under a lobby player's type (S3RE_FOLDED, game/call.h):
// Purpose: returns a copy of a lobby player's second text.
String* __fastcall LobbyPlayer_GetText1c(const lobby::Player* self, void*, String* result) {
    CopyString(result, msvc6::AllocatorByteFrom(result), &self->text1c);
    return result;
}
S3RE_FOLDED(0x00613910, GetMemberString1c, LobbyPlayer_GetText1c);

// Purpose: returns an object's dword member at +0x18 (a getter shared by
// several classes).
std::uint32_t __fastcall GetMemberDword18(const framework::CHResult* self, void* /*edx*/) {
    return self->code;
}

// The same function for the callers that hold the exception's base class (the
// caught object is a CHResult, or another class with its code there).
// Purpose: returns the error code of a caught exception.
std::uint32_t __fastcall CException_GetCode(const framework::CException* self, void*) {
    return static_cast<const framework::CHResult*>(self)->code;
}
S3RE_FOLDED(0x00613900, GetMemberDword18, CException_GetCode);

}  // namespace s3re::game

// The text functions of the framework's exception classes (vtable slot 1,
// Win32\Classes.cpp and DirectX\Gamebase.cpp; RTTI names) and the
// Win32::CFileNotFound exception (framework-r11). The error report shows
// these texts when an exception reaches the top of a thread.
//
// Layouts: framework_layout.h (CException: +0 vtable, +4 virtual-base
// pointer, +8 message). CFileNotFound (0x28 bytes): a CRunTimeError with
// +0x18 the file name (std::string).
//
// "<text>" + message, one shape compiled eight times ((string* result) ret
// 4; EAX = result):
//   Win32::CException::Describe (0x00611b90): "Unspecified exception
//     occured at " (0x7a4618).
//   Win32::CRunTimeError::Describe (0x00614c90): "CRunTimeError Runtime
//     Error! at: " (0x7a4990).
//   Win32::CProgrammingError::Describe (0x00614f00): "CProgrammingError A
//     programming error occurred at: " (0x7a49b4).
//   Win32::CTimeout::Describe (0x00615270): "CTimeout Timeout elapsed at: "
//     (0x7a4a08).
//   DirectX::CAppNotActiveException::GetDescription (0x005b89e0):
//     "CAppNotActiveException Application is not active at: " (0x79e730).
//   Lobby::priv::CDataError::Describe (0x00600500): "CDataError Data not
//     valid at: " (0x7a33f4).
//   Lobby::priv::CSyncError::Describe (0x00600870): "CSyncError Data not
//     valid or not synced at: " (0x7a343c).
//   Lobby::priv::CReparseError::Describe (0x00600be0): "CReparseError
//     Message should be reparsed at: " (0x7a3498).
//   The head string is built with _Tidy + assign through two temporaries,
//   head + message with operator+ (0x4077f0), the result constructed empty
//   and assigned that (0x401d60, length -1), then the sum and the head are
//   erased (inlined) and freed. Every allocator byte, the result's too, is
//   the low byte of the result pointer (the argument's stack slot).
// Win32::COutOfMemory::Describe (0x00612890): only the text "Not enough
//   memory! Please check/increase your virtual memory settings and disk
//   space!" (0x7a46ac), built the same way, no message.
// Win32::CFileNotFound::Describe (0x006121f0): "File " + name + " not
//   found!": both texts through constructed temporaries (0x407a50,
//   0x4078a0) into strings made empty first (" not found!" first), the two
//   sums with operator+, the result made empty and assigned (length -1),
//   then the sums, "File " and " not found!" erased (0x407b10) and freed.
//   The allocator bytes are uninitialized stack bytes (ours 0; the result's
//   is never read, MSVC 6.0's allocator is an empty class).
// Win32::CFileNotFound::CFileNotFound (0x00611db0): (const char* name,
//   mostDerived) ret 8: if mostDerived, +4 = 0x65d8ac; a message "" (0x7a7868,
//   through two temporaries) for CRunTimeError(message, 0) (0x614c60), the
//   message erased (0x407b10) and freed; +0x18 made empty, and with a name:
//   string(name) through _Tidy + assign and string(that, 0, -1) assigned to
//   it; +0 = 0x65d8a4; then Describe (called directly) into a temporary that
//   is split, erased and freed (the leftover of a removed log call). All
//   allocator bytes are the low byte of mostDerived. EAX = this.
// Win32::CFileNotFound::~CFileNotFound (0x00612060): the name (+0x18) and
//   the message (+8) split, erased and freed (both inlined), then ~CObject
//   (0x610330). Callers ignore EAX.

#include "game/framework/thread_layout.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "game/call.h"
#include "msvc6/virtual_base.h"
#include "game/net/lobby_errors_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using framework::CException;
using framework::CFileNotFound;
using msvc6::String;

constexpr std::uintptr_t kFileNotFoundDescribe = 0x006121f0;
constexpr std::uint32_t kWhole = 0xFFFFFFFFu;  // the length -1 the original pushes (not the npos member)

std::uint8_t LowByte(msvc6::String* pointer) {
    return static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(pointer));
}

// *result = text (+ message): the shape of the five Describe functions and
// COutOfMemory's.
String* DescribeAs(const CException* self, String* result, const char* text, bool withMessage) {
    const std::uint8_t allocator = LowByte(result);  // the original reads it from the argument's slot
    String head;
    framework::MakeEmpty(&head, allocator);
    framework::AssignThroughAssigns(&head, text, allocator);
    if (!withMessage) {
        framework::MakeEmpty(result, allocator);
        msvc6::String_AssignSubstr(result, nullptr, &head, 0, kWhole);
        framework::EraseAndFree(&head);
        return result;
    }
    String sum;
    msvc6::String_ConcatString(&sum, &head, &self->message);
    framework::MakeEmpty(result, allocator);
    msvc6::String_AssignSubstr(result, nullptr, &sum, 0, kWhole);
    framework::EraseAndFree(&sum);
    framework::EraseAndFree(&head);
    return result;
}

}  // namespace

String* __fastcall Win32_CException_Describe(s3re::game::framework::CException* self, void* edx, String* result);
String* __fastcall Win32_CRunTimeError_Describe(s3re::game::framework::CRunTimeError* self, void* edx, String* result);
String* __fastcall Win32_CProgrammingError_Describe(s3re::game::framework::CProgrammingError* self, void* edx, String* result);
String* __fastcall Win32_CTimeout_Describe(s3re::game::framework::CTimeout* self, void* edx, String* result);
String* __fastcall DirectX_CAppNotActiveException_GetDescription(s3re::game::framework::CAppNotActiveException* self, void* edx, String* result);
String* __fastcall Lobby_CDataError_Describe(s3re::game::lobby::CDataError* self, void* edx, String* result);
String* __fastcall Lobby_CSyncError_Describe(s3re::game::lobby::CSyncError* self, void* edx, String* result);
String* __fastcall Lobby_CReparseError_Describe(s3re::game::lobby::CReparseError* self, void* edx, String* result);
String* __fastcall Win32_COutOfMemory_Describe(s3re::game::framework::COutOfMemory* self, void* edx, String* result);
String* __fastcall Win32_CFileNotFound_Describe(s3re::game::framework::CFileNotFound* self, void* edx, String* result);
s3re::game::framework::CFileNotFound* __fastcall Win32_CFileNotFound_Construct(s3re::game::framework::CFileNotFound* self, void* edx, const char* name, std::uint32_t mostDerived);
void __fastcall Win32_CFileNotFound_Destroy(s3re::game::framework::CFileNotFound* self, void* edx);

// The constructors under their second names, with the most-derived flag
// (S3RE_PART_FUNCTION).
extern "C" {
framework::CFileNotFound* __fastcall Win32_CFileNotFound_ConstructPart(framework::CFileNotFound* self, void* edx, const char* name, std::uint32_t mostDerived) noexcept(false);
}

S3RE_HOOK(0x00611b90, Win32_CException_Describe, decltype(&Win32_CException_Describe), Original_Win32_CException_Describe,
          Win32_CException_Describe);
S3RE_HOOK(0x00614c90, Win32_CRunTimeError_Describe, decltype(&Win32_CRunTimeError_Describe), Original_Win32_CRunTimeError_Describe,
          Win32_CRunTimeError_Describe);
S3RE_HOOK(0x00614f00, Win32_CProgrammingError_Describe, decltype(&Win32_CProgrammingError_Describe),
          Original_Win32_CProgrammingError_Describe, Win32_CProgrammingError_Describe);
S3RE_HOOK(0x00615270, Win32_CTimeout_Describe, decltype(&Win32_CTimeout_Describe), Original_Win32_CTimeout_Describe,
          Win32_CTimeout_Describe);
S3RE_HOOK(0x005b89e0, DirectX_CAppNotActiveException_GetDescription, decltype(&DirectX_CAppNotActiveException_GetDescription),
          Original_DirectX_CAppNotActiveException_GetDescription, DirectX_CAppNotActiveException_GetDescription);
S3RE_HOOK(0x00600500, Lobby_CDataError_Describe, decltype(&Lobby_CDataError_Describe), Original_Lobby_CDataError_Describe,
          Lobby_CDataError_Describe);
S3RE_HOOK(0x00600870, Lobby_CSyncError_Describe, decltype(&Lobby_CSyncError_Describe), Original_Lobby_CSyncError_Describe,
          Lobby_CSyncError_Describe);
S3RE_HOOK(0x00600be0, Lobby_CReparseError_Describe, decltype(&Lobby_CReparseError_Describe), Original_Lobby_CReparseError_Describe,
          Lobby_CReparseError_Describe);
S3RE_HOOK(0x00612890, Win32_COutOfMemory_Describe, decltype(&Win32_COutOfMemory_Describe), Original_Win32_COutOfMemory_Describe,
          Win32_COutOfMemory_Describe);
S3RE_HOOK(0x006121f0, Win32_CFileNotFound_Describe, decltype(&Win32_CFileNotFound_Describe), Original_Win32_CFileNotFound_Describe,
          Win32_CFileNotFound_Describe);
using FileNotFoundCtorFn = decltype(&Win32_CFileNotFound_Construct);
S3RE_HOOK(0x00611db0, Win32_CFileNotFound_Construct, FileNotFoundCtorFn, Original_Win32_CFileNotFound_Construct,
          Win32_CFileNotFound_Construct);
S3RE_HOOK(0x00612060, Win32_CFileNotFound_Destroy, decltype(&Win32_CFileNotFound_Destroy), Original_Win32_CFileNotFound_Destroy,
          Win32_CFileNotFound_Destroy);

// Purpose: the error report's text for an exception of the framework's base
// class: "Unspecified exception occured at " and the message.
String* __fastcall Win32_CException_Describe(framework::CException* self, void* /*edx*/, String* result) {
    return self->CException::Describe(result);
}

String* framework::CException::Describe(String* result) {
    return DescribeAs(this, result, texts::kUnspecifiedExceptionAt.c_str(), true);
}

// Purpose: the error report's text for a run-time error.
String* __fastcall Win32_CRunTimeError_Describe(framework::CRunTimeError* self, void* /*edx*/, String* result) {
    return self->CRunTimeError::Describe(result);
}

String* framework::CRunTimeError::Describe(String* result) {
    return DescribeAs(this, result, texts::kRunTimeErrorAt.c_str(), true);
}

// Purpose: the error report's text for a programming error.
String* __fastcall Win32_CProgrammingError_Describe(framework::CProgrammingError* self, void* /*edx*/, String* result) {
    return self->CProgrammingError::Describe(result);
}

String* framework::CProgrammingError::Describe(String* result) {
    return DescribeAs(this, result, texts::kProgrammingErrorAt.c_str(), true);
}

// Purpose: the error report's text for an elapsed wait (CTimeout).
String* __fastcall Win32_CTimeout_Describe(framework::CTimeout* self, void* /*edx*/, String* result) {
    return self->CTimeout::Describe(result);
}

String* framework::CTimeout::Describe(String* result) {
    return DescribeAs(this, result, texts::kTimeoutAt.c_str(), true);
}

// Purpose: the error report's text for "the application is not active"
// (thrown by the drawing code while the game is in the background).
String* __fastcall DirectX_CAppNotActiveException_GetDescription(framework::CAppNotActiveException* self, void* /*edx*/, String* result) {
    return self->CAppNotActiveException::Describe(result);
}

String* framework::CAppNotActiveException::Describe(String* result) {
    return DescribeAs(this, result, texts::kAppNotActiveAt.c_str(), true);
}

// Purpose: the error report's text for the lobby's data error (malformed
// data files or messages).
String* __fastcall Lobby_CDataError_Describe(lobby::CDataError* self, void* /*edx*/, String* result) {
    return self->CDataError::Describe(result);
}

String* lobby::CDataError::Describe(String* result) {
    return DescribeAs(this, result, texts::kDataErrorAt.c_str(), true);
}

// Purpose: the error report's text for the lobby's sync error.
String* __fastcall Lobby_CSyncError_Describe(lobby::CSyncError* self, void* /*edx*/, String* result) {
    return self->CSyncError::Describe(result);
}

String* lobby::CSyncError::Describe(String* result) {
    return DescribeAs(this, result, texts::kSyncErrorAt.c_str(), true);
}

// Purpose: the error report's text for the lobby's "message should be
// reparsed" exception.
String* __fastcall Lobby_CReparseError_Describe(lobby::CReparseError* self, void* /*edx*/, String* result) {
    return self->CReparseError::Describe(result);
}

String* lobby::CReparseError::Describe(String* result) {
    return DescribeAs(this, result, texts::kReparseErrorAt.c_str(), true);
}

// Purpose: the error report's text for an out-of-memory error (a fixed
// hint about virtual memory and disk space).
String* __fastcall Win32_COutOfMemory_Describe(framework::COutOfMemory* self, void* /*edx*/, String* result) {
    return self->COutOfMemory::Describe(result);
}

String* framework::COutOfMemory::Describe(String* result) {
    return DescribeAs(this, result, texts::kNotEnoughMemory.c_str(), false);
}

// Purpose: the error report's text for a missing file: "File <name> not
// found!".
String* __fastcall Win32_CFileNotFound_Describe(framework::CFileNotFound* self, void* /*edx*/, String* result) {
    return self->CFileNotFound::Describe(result);
}

String* framework::CFileNotFound::Describe(String* result) {
    const std::uint8_t allocator = 0;  // the original's are uninitialized stack bytes
    String tail;
    framework::MakeEmpty(&tail, allocator);
    framework::AssignThroughConstructors(&tail, texts::kNotFound.c_str(), &allocator);
    String head;
    framework::MakeEmpty(&head, allocator);
    framework::AssignThroughConstructors(&head, texts::kFileTextHead.c_str(), &allocator);
    String withName, whole;
    msvc6::String_ConcatString(&withName, &head, &name);
    msvc6::String_ConcatString(&whole, &withName, &tail);
    framework::MakeEmpty(result, allocator);
    msvc6::String_AssignSubstr(result, nullptr, &whole, 0, kWhole);
    framework::CallEraseAndFree(&whole);
    framework::CallEraseAndFree(&withName);
    framework::CallEraseAndFree(&head);
    framework::CallEraseAndFree(&tail);
    return result;
}

// Purpose: constructor of the exception thrown when a file can't be opened
// (keeps the file name for the report).
framework::CFileNotFound* __fastcall Win32_CFileNotFound_Construct(framework::CFileNotFound* self, void* edx, const char* name, std::uint32_t mostDerived) {
    Win32_CFileNotFound_ConstructPart(self, edx, name, mostDerived);
    self->name.allocator = static_cast<std::uint8_t>(mostDerived);
    return self;
}

framework::CFileNotFound::CFileNotFound(const char* fileName)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCFileNotFound)), CRunTimeError(framework::TextMessage(texts::kEmpty.c_str()).get()) {
    S3RE_PART_FUNCTION("@Win32_CFileNotFound_ConstructPart@16");
    const std::uint8_t allocator = 0;  // (the hooked constructor's is its flag's low byte)
    framework::MakeEmpty(&name, allocator);
    if (fileName != nullptr) {
        String fromName;
        framework::MakeEmpty(&fromName, allocator);
        msvc6::String_AssignChars(&fromName, nullptr, fileName, msvc6::detail::Length(fileName));
        String copy;
        msvc6::String_FromSubstr(&copy, nullptr, &fromName, 0, kWhole, &allocator);
        msvc6::String_AssignSubstr(&name, nullptr, &copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&copy, nullptr, 1);
        msvc6::String_Tidy(&fromName, nullptr, 1);
    }
    S3RE_ORIGINAL_VTABLE(this, kCFileNotFound);
    framework::DropDescription(this, S3RE_CALL(kFileNotFoundDescribe, Win32_CFileNotFound_Describe));
}

// Purpose: destructor of the missing-file exception (frees the file name and
// the message).
void __fastcall Win32_CFileNotFound_Destroy(framework::CFileNotFound* self, void* /*edx*/) {
    self->CFileNotFound::~CFileNotFound();
}

framework::CFileNotFound::~CFileNotFound() noexcept(false) {
    framework::DestroyMember(&name);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Identical object buffers with guard bytes, whose message (+8) and name
// (+0x18) are random strings with their own heap buffers and count bytes
// (0, shared, frozen; sometimes no buffer). Compared: EAX, the result
// strings by content (length, capacity, count byte, text; the allocator
// byte where it is defined), the objects' strings the same way and then
// the rest of the object bytes, and the count bytes of the argument
// buffers that survive.

namespace {

struct StringSpec {
    bool none;
    std::uint32_t length;
    std::uint8_t count;
    std::uint8_t allocator;
    char text[64];
};

StringSpec RandomString(test::Rng& rng) {
    StringSpec spec{};
    spec.none = rng.Chance(1, 8);
    spec.length = rng.Chance(1, 8) ? 0 : rng.Below(60);
    static constexpr std::uint8_t kCounts[] = {0, 0, 0, 1, 2, 0xfd, 0xfe, 0xff};
    spec.count = kCounts[rng.Below(sizeof(kCounts))];
    spec.allocator = static_cast<std::uint8_t>(rng.Next32());
    for (std::uint32_t k = 0; k < spec.length; ++k) {
        spec.text[k] = static_cast<char>(1 + rng.Below(255));
    }
    spec.text[spec.length] = 0;
    return spec;
}

// A string with its own heap buffer (the game's operator new), so that the
// functions may free or share it.
String Build(const StringSpec& spec) {
    String s{};
    s.allocator = spec.allocator;
    if (spec.none) {
        return s;
    }
    auto* block = static_cast<char*>(msvc6::GameOperatorNew(spec.length + 2));
    block[0] = static_cast<char>(spec.count);
    std::memcpy(block + 1, spec.text, spec.length + 1);
    s.ptr = block + 1;
    s.len = spec.length;
    s.res = spec.length;
    return s;
}

bool SameString(test::Context& ctx, const String& a, const String& b, bool allocator) {
    bool same = S3RE_EXPECT_EQ(a.ptr == nullptr, b.ptr == nullptr);
    same &= S3RE_EXPECT_EQ(a.len, b.len);
    same &= S3RE_EXPECT_EQ(a.res, b.res);
    if (allocator) {
        same &= S3RE_EXPECT_EQ(a.allocator, b.allocator);
    }
    if (same && a.ptr != nullptr) {
        same &= S3RE_EXPECT_EQ(static_cast<std::uint8_t>(a.ptr[-1]), static_cast<std::uint8_t>(b.ptr[-1]));
        same &= S3RE_EXPECT_MEM_EQ(a.ptr, b.ptr, a.len + 1);
    }
    return same;
}

// The count byte of a buffer that survives the call (a shared one), else a
// marker.
std::uint32_t SurvivingCount(const String& before, const StringSpec& spec) {
    if (spec.none || spec.count == 0 || spec.count >= 0xfe) {  // noqa-style: string count byte markers
        return 0xffff;
    }
    return static_cast<std::uint8_t>(before.ptr[-1]);
}

using DescribeFn = String*(__fastcall*)(CException* self, void* edx, String* result);
using FileNotFoundDescribeFn = decltype(&Win32_CFileNotFound_Describe);
using FileNotFoundDtorFn = decltype(&Win32_CFileNotFound_Destroy);

struct Functions {
    DescribeFn describe[9];  // the eight with message, COutOfMemory
    FileNotFoundDescribeFn describeFileNotFound;
    FileNotFoundCtorFn construct;
    FileNotFoundDtorFn destroy;
};

Functions Originals() {
    return {{test::AnyFunction(Original_Win32_CException_Describe), test::AnyFunction(Original_Win32_CRunTimeError_Describe),
             test::AnyFunction(Original_Win32_CProgrammingError_Describe), test::AnyFunction(Original_Win32_CTimeout_Describe),
             test::AnyFunction(Original_DirectX_CAppNotActiveException_GetDescription), test::AnyFunction(Original_Lobby_CDataError_Describe),
             test::AnyFunction(Original_Lobby_CSyncError_Describe), test::AnyFunction(Original_Lobby_CReparseError_Describe),
             test::AnyFunction(Original_Win32_COutOfMemory_Describe)},
            test::AnyFunction(Original_Win32_CFileNotFound_Describe),
            test::AnyFunction(Original_Win32_CFileNotFound_Construct),
            test::AnyFunction(Original_Win32_CFileNotFound_Destroy)};
}

Functions Ours() {
    return {{test::AnyFunction(&Win32_CException_Describe), test::AnyFunction(&Win32_CRunTimeError_Describe), test::AnyFunction(&Win32_CProgrammingError_Describe),
             test::AnyFunction(&Win32_CTimeout_Describe), test::AnyFunction(&DirectX_CAppNotActiveException_GetDescription), test::AnyFunction(&Lobby_CDataError_Describe),
             test::AnyFunction(&Lobby_CSyncError_Describe), test::AnyFunction(&Lobby_CReparseError_Describe), test::AnyFunction(&Win32_COutOfMemory_Describe)},
            test::AnyFunction(&Win32_CFileNotFound_Describe),
            test::AnyFunction(&Win32_CFileNotFound_Construct),
            test::AnyFunction(&Win32_CFileNotFound_Destroy)};
}

constexpr std::size_t kGuard = 8;
constexpr std::uint32_t kDescribeOps = 10;  // describe[0..8], then CFileNotFound's
constexpr std::uint32_t kConstructOp = kDescribeOps;
constexpr std::uint32_t kDestroyOp = kDescribeOps + 1;

// The object between guard bytes.
#pragma pack(push, 1)
struct GuardedObject {
    std::uint8_t before[kGuard];
    msvc6::ObjectBytes<CFileNotFound> object;
    std::uint8_t after[kGuard];
};
#pragma pack(pop)

// The two strings of the object set to their own copies (Build).
void SetStrings(CFileNotFound& object, const String& message, const String& name) {
    std::memcpy(&object.message, &message, sizeof(String));
    std::memcpy(&object.name, &name, sizeof(String));
}

// The object's string pointers cleared after their buffers were checked, so
// the byte comparison doesn't see the heap addresses.
void ForgetStrings(CFileNotFound& object) {
    object.message.ptr = nullptr;
    object.name.ptr = nullptr;
}

bool CompareOnce(test::Context& ctx, const Functions& ours) {
    test::Rng& rng = ctx.rng();
    const Functions originals = Originals();
    const std::uint32_t op = rng.Below(kDestroyOp + 1);
    GuardedObject a, b;
    rng.Fill(&a, sizeof(a));
    std::memcpy(&b, &a, sizeof(a));
    CFileNotFound& objectA = *a.object.get();
    CFileNotFound& objectB = *b.object.get();
    const StringSpec message = RandomString(rng);
    const StringSpec name = RandomString(rng);
    const String msgA = Build(message), msgB = Build(message);
    const String nameA = Build(name), nameB = Build(name);
    bool same = true;
    if (op < kDescribeOps) {
        SetStrings(objectA, msgA, nameA);
        SetStrings(objectB, msgB, nameB);
        String resultA, resultB;
        std::memset(&resultA, 0xcc, sizeof(String));
        std::memset(&resultB, 0xcc, sizeof(String));
        const bool fileNotFound = op == kDescribeOps - 1;
        const String* ra = fileNotFound ? originals.describeFileNotFound(&objectA, nullptr, &resultA)
                                        : originals.describe[op](&objectA, nullptr, &resultA);
        const String* rb = fileNotFound ? ours.describeFileNotFound(&objectB, nullptr, &resultB)
                                        : ours.describe[op](&objectB, nullptr, &resultB);
        same &= S3RE_EXPECT(ra == &resultA && rb == &resultB);
        // The allocator byte: the result pointer's low byte, except
        // CFileNotFound's (uninitialized in the original).
        if (!fileNotFound) {
            same &= S3RE_EXPECT_EQ(resultA.allocator, LowByte(&resultA));
            same &= S3RE_EXPECT_EQ(resultB.allocator, LowByte(&resultB));
        }
        same &= SameString(ctx, resultA, resultB, false);
        // The object is only read: its strings keep their own buffers.
        same &= S3RE_EXPECT(objectA.message.ptr == msgA.ptr && objectB.message.ptr == msgB.ptr);
        same &= S3RE_EXPECT(objectA.name.ptr == nameA.ptr && objectB.name.ptr == nameB.ptr);
        ForgetStrings(objectA);
        ForgetStrings(objectB);
        same &= S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a));
        same &= S3RE_EXPECT_EQ(SurvivingCount(msgA, message), SurvivingCount(msgB, message));
        same &= S3RE_EXPECT_EQ(SurvivingCount(nameA, name), SurvivingCount(nameB, name));
    } else if (op == kConstructOp) {
        static constexpr std::uint32_t kMostDerived[] = {0, 1, 0x12345601, 0xffffff00};
        const std::uint32_t mostDerived =
            rng.Chance(1, 2) ? kMostDerived[rng.Below(4)] : rng.Next32();
        const char* const text = name.none ? nullptr : name.text;
        const CFileNotFound* ra = originals.construct(&objectA, nullptr, text, mostDerived);
        const CFileNotFound* rb = ours.construct(&objectB, nullptr, text, mostDerived);
        same &= S3RE_EXPECT(ra == &objectA && rb == &objectB);
        same &= SameString(ctx, objectA.message, objectB.message, true);
        same &= SameString(ctx, objectA.name, objectB.name, true);
        ForgetStrings(objectA);
        ForgetStrings(objectB);
        same &= S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a));
    } else {
        SetStrings(objectA, msgA, nameA);
        SetStrings(objectB, msgB, nameB);
        originals.destroy(&objectA, nullptr);
        ours.destroy(&objectB, nullptr);
        same &= S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a));
        same &= S3RE_EXPECT_EQ(SurvivingCount(msgA, message), SurvivingCount(msgB, message));
        same &= S3RE_EXPECT_EQ(SurvivingCount(nameA, name), SurvivingCount(nameB, name));
    }
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "  op %u, message %u/%u, name %u/%u", op, message.length, message.count,
                 name.length, name.count);
    }
    return same;
}

void Compare(test::Context& ctx, const Functions& ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        if (!CompareOnce(ctx, ours)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return;
        }
    }
}

String* __fastcall WrongTimeoutDescribe(s3re::game::framework::CException* self, void* edx, String* result) {
    return Win32_CRunTimeError_Describe(static_cast<framework::CRunTimeError*>(self), edx, result);  // wrong: another class's text
}

void __fastcall WrongDestroy(CFileNotFound* self, void* /*edx*/) {
    self->CRunTimeError::~CRunTimeError();  // wrong: the name is not freed
}

}  // namespace

S3RE_TEST(Win32Describe_MatchOriginal) {
    Compare(ctx, Ours(), 20000);
}

S3RE_TEST(Win32Describe_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Functions wrong = Ours();
        wrong.describe[3] = &WrongTimeoutDescribe;
        Compare(probe, wrong, 2000);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Functions wrong = Ours();
        wrong.destroy = &WrongDestroy;
        Compare(probe, wrong, 2000);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

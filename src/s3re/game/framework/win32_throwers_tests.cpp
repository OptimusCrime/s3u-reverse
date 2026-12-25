// Differential tests of win32_throwers.cpp (session 58, wip/framework-errors).
//
// Every case runs the original (Original_* trampoline) and ours on identical
// inputs: object buffers with guard bytes, message/location strings with
// their own buffers and count bytes (0, shared, frozen), random codes
// (often Win32 HRESULTs and small error numbers). FormatMessageA, LocalFree
// and mciGetErrorStringA are replaced (their import slots) by fakes that log
// every call (arguments by value, texts by index) and hand out texts drawn
// from an Rng seeded the same for both runs. Compared: EAX, the object bytes,
// the strings by content and sharing, the count bytes of buffers that
// survive, the fake calls, and for the throwers the thrown object and throw
// info. The Describe results' allocator byte is not compared (see the
// header of win32_throwers.cpp).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/globals.h"
#include "game/vtables.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/exceptions.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "msvc6/throw.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::game {

using msvc6::String;

using HResultCtorFn = void*(__fastcall*)(void* self, void* edx, const String* msg, std::uint32_t code,
                                         const String* location, std::uint32_t mostDerived);
using CodeCtorFn = void*(__fastcall*)(void* self, void* edx, const String* msg, std::uint32_t code,
                                      std::uint32_t mostDerived);
using MessageCtorFn = void*(__fastcall*)(void* self, void* edx, const String* msg, std::uint32_t mostDerived);
using ExceptionDescribeFn = String*(__fastcall*)(void* self, void* edx, String* result);
using ExceptionDestroyFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using ThrowLocationFn = void(__fastcall*)(const char* text, const char* file, std::int32_t line, std::uint32_t code,
                                          const String* location);
using ThrowCodeFn = void(__fastcall*)(const char* text, const char* file, std::int32_t line, std::uint32_t code);
using ThrowPlaceFn = void(__fastcall*)(const char* text, const char* file, std::int32_t line);

s3re::game::framework::CHResult* __fastcall Win32_CHResult_Construct(s3re::game::framework::CHResult* self, void* edx, const String* msg, std::uint32_t code,
                                          const String* location, std::uint32_t mostDerived);
String* __fastcall Win32_CHResult_Describe(s3re::game::framework::CHResult* self, void* edx, String* result);
void __fastcall Win32_CHResult_Destroy(s3re::game::framework::CHResult* self, void* edx);
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const String* location);
void __fastcall Win32_ThrowHResult(const char* text, const char* file, std::int32_t line, std::uint32_t hr,
                                   const String* location);
s3re::game::framework::CTimeout* __fastcall Win32_CTimeout_Construct(s3re::game::framework::CTimeout* self, void* edx, const String* msg, std::uint32_t mostDerived);
extern decltype(&Win32_CTimeout_Construct) Original_Win32_CTimeout_Construct;
void __fastcall Win32_ThrowTimeout(const char* text, const char* file, std::int32_t line);
s3re::game::framework::CMMException* __fastcall Win32_CMMException_Construct(s3re::game::framework::CMMException* self, void* edx, const String* msg, std::uint32_t code,
                                              std::uint32_t mostDerived);
String* __fastcall Win32_CMMException_Describe(s3re::game::framework::CMMException* self, void* edx, String* result);
void __fastcall Win32_ThrowMMError(const char* text, const char* file, std::int32_t line, std::uint32_t code);
s3re::game::framework::CMCIException* __fastcall Win32_CMCIException_Construct(s3re::game::framework::CMCIException* self, void* edx, const String* msg, std::uint32_t code,
                                               std::uint32_t mostDerived);
String* __fastcall Win32_CMCIException_Describe(s3re::game::framework::CMCIException* self, void* edx, String* result);
void __fastcall Win32_ThrowMCIError(const char* text, const char* file, std::int32_t line, std::uint32_t code);
void __fastcall Win32_CException_Destroy(s3re::game::framework::CException* self, void* edx);
void __fastcall Win32_CRunTimeError_Destroy(s3re::game::framework::CRunTimeError* self, void* edx);
void __fastcall Win32_COutOfMemory_Destroy(s3re::game::framework::COutOfMemory* self, void* edx);
void __fastcall Win32_CProgrammingError_Destroy(s3re::game::framework::CProgrammingError* self, void* edx);
void __fastcall Win32_CAssertmentFailed_Destroy(s3re::game::framework::CAssertmentFailed* self, void* edx);
void __fastcall Win32_CTimeout_Destroy(s3re::game::framework::CTimeout* self, void* edx);
void __fastcall Win32_CMMException_Destroy(s3re::game::framework::CMMException* self, void* edx);
void __fastcall Win32_CStructuredException_Destroy(s3re::game::framework::CStructuredException* self, void* edx);
void __fastcall DirectX_CDirectInputException_Destroy(s3re::game::framework::CDirectInputException* self, void* edx);
void __fastcall DirectX_CDirectDrawException_Destroy(s3re::game::framework::CDirectDrawException* self, void* edx);
void __fastcall DirectX_CDirectPlayException_Destroy(s3re::game::framework::CDirectPlayException* self, void* edx);
void __fastcall Lobby_CDataError_Destroy(s3re::game::lobby::CDataError* self, void* edx);
void __fastcall Lobby_CSyncError_Destroy(s3re::game::lobby::CSyncError* self, void* edx);
void __fastcall Lobby_CReparseError_Destroy(s3re::game::lobby::CReparseError* self, void* edx);

extern decltype(&Win32_CHResult_Construct) Original_Win32_CHResult_Construct;
extern decltype(&Win32_CHResult_Describe) Original_Win32_CHResult_Describe;
extern decltype(&Win32_CHResult_Destroy) Original_Win32_CHResult_Destroy;
extern ThrowLocationFn Original_Win32_ThrowWin32Error;
extern ThrowLocationFn Original_Win32_ThrowHResult;
extern ThrowPlaceFn Original_Win32_ThrowTimeout;
extern decltype(&Win32_CMMException_Construct) Original_Win32_CMMException_Construct;
extern decltype(&Win32_CMMException_Describe) Original_Win32_CMMException_Describe;
extern ThrowCodeFn Original_Win32_ThrowMMError;
extern decltype(&Win32_CMCIException_Construct) Original_Win32_CMCIException_Construct;
extern decltype(&Win32_CMCIException_Describe) Original_Win32_CMCIException_Describe;
extern ThrowCodeFn Original_Win32_ThrowMCIError;
extern ThrowPlaceFn Original_Win32_ThrowOutOfMemory;        // win32_errors.cpp
extern ThrowPlaceFn Original_Win32_ThrowAssertmentFailed;
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
void Win32_BuildPlaceMessage(String* message, const char* text, const char* file, std::int32_t line);
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
extern decltype(&Win32_CException_Destroy) Original_Win32_CException_Destroy;
extern decltype(&Win32_CRunTimeError_Destroy) Original_Win32_CRunTimeError_Destroy;
extern decltype(&Win32_COutOfMemory_Destroy) Original_Win32_COutOfMemory_Destroy;
extern decltype(&Win32_CProgrammingError_Destroy) Original_Win32_CProgrammingError_Destroy;
extern decltype(&Win32_CAssertmentFailed_Destroy) Original_Win32_CAssertmentFailed_Destroy;
extern decltype(&Win32_CTimeout_Destroy) Original_Win32_CTimeout_Destroy;
extern decltype(&Win32_CMMException_Destroy) Original_Win32_CMMException_Destroy;
extern decltype(&Win32_CStructuredException_Destroy) Original_Win32_CStructuredException_Destroy;
extern decltype(&DirectX_CDirectInputException_Destroy) Original_DirectX_CDirectInputException_Destroy;
extern decltype(&DirectX_CDirectDrawException_Destroy) Original_DirectX_CDirectDrawException_Destroy;
extern decltype(&DirectX_CDirectPlayException_Destroy) Original_DirectX_CDirectPlayException_Destroy;
extern decltype(&Lobby_CDataError_Destroy) Original_Lobby_CDataError_Destroy;
extern decltype(&Lobby_CSyncError_Destroy) Original_Lobby_CSyncError_Destroy;
extern decltype(&Lobby_CReparseError_Destroy) Original_Lobby_CReparseError_Destroy;

namespace {

constexpr std::size_t kGuard = 8;
constexpr std::size_t kObject = 0x2c;  // the largest: CHResult
constexpr std::uint32_t kMessageDestroyers = 14;

struct Functions {
    HResultCtorFn hresultConstruct;
    ExceptionDescribeFn hresultDescribe;
    ExceptionDestroyFn hresultDestroy;
    ThrowLocationFn throwWin32Error;
    ThrowLocationFn throwHResult;
    MessageCtorFn timeoutConstruct;
    ThrowPlaceFn throwTimeout;
    CodeCtorFn mmConstruct;
    ExceptionDescribeFn mmDescribe;
    ThrowCodeFn throwMMError;
    CodeCtorFn mciConstruct;
    ExceptionDescribeFn mciDescribe;
    ThrowCodeFn throwMCIError;
    ExceptionDestroyFn messageDestroy[kMessageDestroyers];
};

Functions Originals() {
    return {test::AnyFunction(Original_Win32_CHResult_Construct),
            test::AnyFunction(Original_Win32_CHResult_Describe),
            test::AnyFunction(Original_Win32_CHResult_Destroy),
            Original_Win32_ThrowWin32Error,
            Original_Win32_ThrowHResult,
            test::AnyFunction(Original_Win32_CTimeout_Construct),
            Original_Win32_ThrowTimeout,
            test::AnyFunction(Original_Win32_CMMException_Construct),
            test::AnyFunction(Original_Win32_CMMException_Describe),
            Original_Win32_ThrowMMError,
            test::AnyFunction(Original_Win32_CMCIException_Construct),
            test::AnyFunction(Original_Win32_CMCIException_Describe),
            Original_Win32_ThrowMCIError,
            {test::AnyFunction(Original_Win32_CException_Destroy), test::AnyFunction(Original_Win32_CRunTimeError_Destroy),
             test::AnyFunction(Original_Win32_COutOfMemory_Destroy), test::AnyFunction(Original_Win32_CProgrammingError_Destroy),
             test::AnyFunction(Original_Win32_CAssertmentFailed_Destroy), test::AnyFunction(Original_Win32_CTimeout_Destroy),
             test::AnyFunction(Original_Win32_CMMException_Destroy), test::AnyFunction(Original_Win32_CStructuredException_Destroy),
             test::AnyFunction(Original_DirectX_CDirectInputException_Destroy), test::AnyFunction(Original_DirectX_CDirectDrawException_Destroy),
             test::AnyFunction(Original_DirectX_CDirectPlayException_Destroy), test::AnyFunction(Original_Lobby_CDataError_Destroy),
             test::AnyFunction(Original_Lobby_CSyncError_Destroy), test::AnyFunction(Original_Lobby_CReparseError_Destroy)}};
}

Functions Ours() {
    return {test::AnyFunction(&Win32_CHResult_Construct),
            test::AnyFunction(&Win32_CHResult_Describe),
            test::AnyFunction(&Win32_CHResult_Destroy),
            &Win32_ThrowWin32Error,
            &Win32_ThrowHResult,
            test::AnyFunction(&Win32_CTimeout_Construct),
            &Win32_ThrowTimeout,
            test::AnyFunction(&Win32_CMMException_Construct),
            test::AnyFunction(&Win32_CMMException_Describe),
            &Win32_ThrowMMError,
            test::AnyFunction(&Win32_CMCIException_Construct),
            test::AnyFunction(&Win32_CMCIException_Describe),
            &Win32_ThrowMCIError,
            {test::AnyFunction(&Win32_CException_Destroy), test::AnyFunction(&Win32_CRunTimeError_Destroy), test::AnyFunction(&Win32_COutOfMemory_Destroy),
             test::AnyFunction(&Win32_CProgrammingError_Destroy), test::AnyFunction(&Win32_CAssertmentFailed_Destroy), test::AnyFunction(&Win32_CTimeout_Destroy),
             test::AnyFunction(&Win32_CMMException_Destroy), test::AnyFunction(&Win32_CStructuredException_Destroy), test::AnyFunction(&DirectX_CDirectInputException_Destroy),
             test::AnyFunction(&DirectX_CDirectDrawException_Destroy), test::AnyFunction(&DirectX_CDirectPlayException_Destroy),
             test::AnyFunction(&Lobby_CDataError_Destroy), test::AnyFunction(&Lobby_CSyncError_Destroy), test::AnyFunction(&Lobby_CReparseError_Destroy)}};
}

// ---------------------------------------------------------------- the fakes

struct FakeSystem {
    test::Rng rng{0};
    std::vector<std::uint32_t> log;
    std::vector<std::vector<char>> texts;  // handed out by FormatMessageA
};
FakeSystem* g_fake = nullptr;

void RandomChars(test::Rng& rng, char* out, std::uint32_t length) {
    for (std::uint32_t k = 0; k < length; ++k) {
        out[k] = static_cast<char>(1 + rng.Below(255));
    }
    out[length] = 0;
}

std::uint32_t __stdcall FakeFormatMessage(std::uint32_t flags, const void* source, std::uint32_t id,
                                          std::uint32_t language, char* buffer, std::uint32_t size, void* arguments) {
    FakeSystem& fake = *g_fake;
    fake.log.insert(fake.log.end(), {0xF0u, flags, reinterpret_cast<std::uint32_t>(source), id, language, size,
                                     reinterpret_cast<std::uint32_t>(arguments)});
    // A system text, mostly ending in CR LF; sometimes 0 or 1 characters.
    const std::uint32_t length = fake.rng.Chance(1, 6) ? fake.rng.Below(2) : fake.rng.Below(40);
    std::vector<char> text(length + 3);
    RandomChars(fake.rng, text.data(), length);
    if (length >= 2 && fake.rng.Chance(3, 4)) {
        text[length - 2] = '\r';
        text[length - 1] = '\n';
    }
    fake.texts.push_back(text);
    // The pointer is always written (also on failure, see the header of
    // win32_throwers.cpp).
    *reinterpret_cast<char**>(buffer) = fake.texts.back().data();
    return fake.rng.Chance(1, 4) ? 0 : length;
}

void* __stdcall FakeLocalFree(char* memory) {
    FakeSystem& fake = *g_fake;
    std::uint32_t index = 0xFFFF;
    for (std::size_t k = 0; k < fake.texts.size(); ++k) {
        if (fake.texts[k].data() == memory) {
            index = static_cast<std::uint32_t>(k);
        }
    }
    fake.log.insert(fake.log.end(), {0xF1u, index});
    return nullptr;
}

int __stdcall FakeMciGetErrorString(std::uint32_t error, char* text, std::uint32_t size) {
    FakeSystem& fake = *g_fake;
    // The buffer as the function prepared it (its start and its end).
    std::uint32_t start = 0, end = 0;
    std::memcpy(&start, text, 4);
    std::memcpy(&end, text + size - 4, 4);
    fake.log.insert(fake.log.end(), {0xF2u, error, size, start, end});
    if (fake.rng.Chance(3, 4)) {
        RandomChars(fake.rng, text, fake.rng.Below(50));
    }
    return static_cast<int>(fake.rng.Below(2));
}

class InstalledFakes {
public:
    explicit InstalledFakes(FakeSystem* fake) {
        g_fake = fake;
        const auto format = reinterpret_cast<std::uintptr_t>(&FakeFormatMessage);
        const auto localFree = reinterpret_cast<std::uintptr_t>(&FakeLocalFree);
        const auto mci = reinterpret_cast<std::uintptr_t>(&FakeMciGetErrorString);
        test::PatchBytes(g_importFormatMessageA.address(), &format, 4);
        test::PatchBytes(g_importLocalFree.address(), &localFree, 4);
        test::PatchBytes(g_importMciGetErrorStringA.address(), &mci, 4);
    }
    ~InstalledFakes() {
        test::UnpatchBytes(g_importMciGetErrorStringA.address());
        test::UnpatchBytes(g_importLocalFree.address());
        test::UnpatchBytes(g_importFormatMessageA.address());
        g_fake = nullptr;
    }
    InstalledFakes(const InstalledFakes&) = delete;
    InstalledFakes& operator=(const InstalledFakes&) = delete;
};

// ---------------------------------------------------------------- inputs

struct StringSpec {
    std::uint32_t length;
    std::uint8_t count;
    bool none;
    std::uint8_t allocator;
    char text[64];
};

StringSpec RandomString(test::Rng& rng) {
    StringSpec spec{};
    spec.length = rng.Chance(1, 8) ? 0 : rng.Below(60);
    RandomChars(rng, spec.text, spec.length);
    static constexpr std::uint8_t kCounts[] = {0, 0, 1, 2, 0xfd, 0xfe, 0xff};
    spec.count = kCounts[rng.Below(sizeof(kCounts))];
    spec.none = rng.Chance(1, 10);
    spec.allocator = static_cast<std::uint8_t>(rng.Next32());
    return spec;
}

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

std::uint32_t RandomCode(test::Rng& rng) {
    static const std::uint32_t kCodes[] = {0, 1, 2, 5, 0x57, 0x80070002, 0x80070005, 0x8007000e, 0x80004005,
                                           0x88780078, 0x00070005, 0x1fff0000, 0x80060005, 0x106, 0x113, 0x101};
    if (rng.Chance(1, 4)) {
        return rng.Next32();
    }
    if (rng.Chance(1, 4)) {
        return (rng.Next32() & 0xE000FFFF) | 0x70000;  // other Win32 HRESULTs
    }
    return kCodes[rng.Below(sizeof(kCodes) / 4)];
}

// Compares two strings by content; `shareA`/`shareB`: argument buffers the
// result may share.
bool SameString(test::Context& ctx, const String& a, const String& b, bool allocator, const char* shareA = nullptr,
                const char* shareB = nullptr) {
    bool same = S3RE_EXPECT_EQ(a.ptr == nullptr, b.ptr == nullptr);
    same &= S3RE_EXPECT_EQ(shareA != nullptr && a.ptr == shareA, shareB != nullptr && b.ptr == shareB);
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

// The count byte of an argument buffer that survives (shared: 1..0xfd).
std::uint32_t SurvivingCount(const char* buffer, std::uint8_t count) {
    if (buffer == nullptr || count == 0 || count >= 0xfe) {  // noqa-style: string count byte markers
        return 0xffff;
    }
    return static_cast<std::uint8_t>(buffer[-1]);
}

// ---------------------------------------------------------------- throwing

struct Thrown {
    bool threw = false;
    std::uint32_t info = 0;
    void* object = nullptr;
};

int ThrowFilter(EXCEPTION_POINTERS* info, Thrown* out) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    out->threw = true;
    out->object = *reinterpret_cast<void* const*>(record->ExceptionInformation[1]);
    out->info = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
    return EXCEPTION_EXECUTE_HANDLER;
}

struct ThrowCall {
    int kind;  // 0 ThrowWin32Error, 1 ThrowHResult, 2 ThrowTimeout, 3 ThrowMMError, 4 ThrowMCIError
    const char* text;
    const char* file;
    std::int32_t line;
    std::uint32_t code;
    const String* location;
};

Thrown Guarded(const Functions& f, const ThrowCall& call) {
    Thrown out;
    __try {
        switch (call.kind) {
            case 0: f.throwWin32Error(call.text, call.file, call.line, call.code, call.location); break;
            case 1: f.throwHResult(call.text, call.file, call.line, call.code, call.location); break;
            case 2: f.throwTimeout(call.text, call.file, call.line); break;
            case 3: f.throwMMError(call.text, call.file, call.line, call.code); break;
            default: f.throwMCIError(call.text, call.file, call.line, call.code); break;
        }
    } __except (ThrowFilter(GetExceptionInformation(), &out)) {
    }
    return out;
}

// ---------------------------------------------------------------- one case

enum Op : std::uint32_t {
    kHResultConstruct,
    kHResultDescribe,
    kHResultDestroy,
    kTimeoutConstruct,
    kMMConstruct,
    kMMDescribe,
    kMCIConstruct,
    kMCIDescribe,
    kMessageDestroy,
    kThrow,
    kOpCount,
};

using framework::CException;
using framework::CHResult;

String& MessageOf(std::uint8_t* object) {
    return reinterpret_cast<CException*>(object)->message;
}
String& LocationOf(std::uint8_t* object) {
    return reinterpret_cast<CHResult*>(object)->location;
}

bool CompareOnce(test::Context& ctx, const Functions& ours, int index) {
    test::Rng& rng = ctx.rng();
    const Op op = static_cast<Op>(rng.Below(kOpCount));
    const Functions originals = Originals();
    std::uint8_t initial[kObject + 2 * kGuard];
    rng.Fill(initial, sizeof(initial));
    std::uint8_t a[sizeof(initial)], b[sizeof(initial)];
    std::memcpy(a, initial, sizeof(a));
    std::memcpy(b, initial, sizeof(b));
    std::uint8_t* const objectA = a + kGuard;
    std::uint8_t* const objectB = b + kGuard;
    const std::uint64_t fakeSeed = rng.Next64();
    FakeSystem fakeA, fakeB;
    fakeA.rng = test::Rng(fakeSeed);
    fakeB.rng = test::Rng(fakeSeed);
    const StringSpec message = RandomString(rng);
    const StringSpec location = RandomString(rng);
    const std::uint32_t code = RandomCode(rng);
    const std::uint32_t mostDerived = rng.Chance(1, 3) ? 0 : (rng.Chance(1, 2) ? 1 : rng.Next32());
    String msgA = Build(message), msgB = Build(message);
    String locA = Build(location), locB = Build(location);
    bool same = true;
    // The object's strings compared by content, then the rest bytewise.
    auto compareObject = [&](bool hasLocation, const char* shareA, const char* shareB, const char* shareLocA,
                             const char* shareLocB) {
        same &= SameString(ctx, MessageOf(objectA), MessageOf(objectB), true, shareA, shareB);
        MessageOf(objectA).ptr = MessageOf(objectB).ptr = nullptr;
        if (hasLocation) {
            same &= SameString(ctx, LocationOf(objectA), LocationOf(objectB), true, shareLocA, shareLocB);
            LocationOf(objectA).ptr = LocationOf(objectB).ptr = nullptr;
        }
        same &= S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
    };
    auto compareResults = [&](String& ra, String& rb) {
        same &= SameString(ctx, ra, rb, /*allocator=*/false);
    };
    auto prepareObject = [&](bool hasLocation) {
        std::memcpy(objectA + 8, &msgA, sizeof(String));
        std::memcpy(objectB + 8, &msgB, sizeof(String));
        if (hasLocation) {
            std::memcpy(objectA + 0x1c, &locA, sizeof(String));
            std::memcpy(objectB + 0x1c, &locB, sizeof(String));
        }
        std::memcpy(objectA + 0x18, &code, 4);
        std::memcpy(objectB + 0x18, &code, 4);
    };
    switch (op) {
        case kHResultConstruct:
        case kTimeoutConstruct:
        case kMMConstruct:
        case kMCIConstruct: {
            void* ra = nullptr;
            void* rb = nullptr;
            {
                InstalledFakes installed(&fakeA);
                if (op == kHResultConstruct) {
                    ra = originals.hresultConstruct(objectA, nullptr, &msgA, code, &locA, mostDerived);
                } else if (op == kTimeoutConstruct) {
                    ra = originals.timeoutConstruct(objectA, nullptr, &msgA, mostDerived);
                } else if (op == kMMConstruct) {
                    ra = originals.mmConstruct(objectA, nullptr, &msgA, code, mostDerived);
                } else {
                    ra = originals.mciConstruct(objectA, nullptr, &msgA, code, mostDerived);
                }
            }
            {
                InstalledFakes installed(&fakeB);
                if (op == kHResultConstruct) {
                    rb = ours.hresultConstruct(objectB, nullptr, &msgB, code, &locB, mostDerived);
                } else if (op == kTimeoutConstruct) {
                    rb = ours.timeoutConstruct(objectB, nullptr, &msgB, mostDerived);
                } else if (op == kMMConstruct) {
                    rb = ours.mmConstruct(objectB, nullptr, &msgB, code, mostDerived);
                } else {
                    rb = ours.mciConstruct(objectB, nullptr, &msgB, code, mostDerived);
                }
            }
            same &= S3RE_EXPECT(ra == objectA && rb == objectB);
            same &= SameString(ctx, msgA, msgB, true);
            same &= SameString(ctx, locA, locB, true);
            compareObject(op == kHResultConstruct, msgA.ptr, msgB.ptr, locA.ptr, locB.ptr);
            break;
        }
        case kHResultDescribe:
        case kMMDescribe:
        case kMCIDescribe: {
            prepareObject(op == kHResultDescribe);
            String resultA, resultB;
            std::memset(&resultA, 0xcc, sizeof(resultA));
            std::memset(&resultB, 0xcc, sizeof(resultB));
            const ExceptionDescribeFn fa = op == kHResultDescribe ? originals.hresultDescribe
                                           : op == kMMDescribe    ? originals.mmDescribe
                                                                  : originals.mciDescribe;
            const ExceptionDescribeFn fb = op == kHResultDescribe ? ours.hresultDescribe
                                           : op == kMMDescribe    ? ours.mmDescribe
                                                                  : ours.mciDescribe;
            String* pa = nullptr;
            String* pb = nullptr;
            {
                InstalledFakes installed(&fakeA);
                pa = fa(objectA, nullptr, &resultA);
            }
            {
                InstalledFakes installed(&fakeB);
                pb = fb(objectB, nullptr, &resultB);
            }
            same &= S3RE_EXPECT(pa == &resultA && pb == &resultB);
            compareResults(resultA, resultB);
            compareObject(op == kHResultDescribe, msgA.ptr, msgB.ptr, locA.ptr, locB.ptr);
            break;
        }
        case kHResultDestroy:
        case kMessageDestroy: {
            const bool hresult = op == kHResultDestroy;
            prepareObject(hresult);
            const std::uint32_t which = rng.Below(kMessageDestroyers);
            const ExceptionDestroyFn fa = hresult ? originals.hresultDestroy : originals.messageDestroy[which];
            const ExceptionDestroyFn fb = hresult ? ours.hresultDestroy : ours.messageDestroy[which];
            fa(objectA, nullptr);
            fb(objectB, nullptr);
            same &= S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
            same &= S3RE_EXPECT_EQ(SurvivingCount(msgA.ptr, message.count), SurvivingCount(msgB.ptr, message.count));
            if (hresult) {
                same &= S3RE_EXPECT_EQ(SurvivingCount(locA.ptr, location.count),
                                       SurvivingCount(locB.ptr, location.count));
            }
            break;
        }
        default: {
            char text[48], file[48];
            RandomChars(rng, text, rng.Below(40));
            RandomChars(rng, file, rng.Below(40));
            ThrowCall call{};
            call.kind = static_cast<int>(rng.Below(5));
            call.text = rng.Chance(1, 6) ? nullptr : text;
            call.file = rng.Chance(1, 8) ? nullptr : file;
            call.line = static_cast<std::int32_t>(rng.Chance(1, 2) ? rng.Below(5000) : rng.Next32());
            call.code = code;
            ThrowCall callA = call, callB = call;
            callA.location = &locA;
            callB.location = &locB;
            Thrown ta, tb;
            {
                InstalledFakes installed(&fakeA);
                ta = Guarded(originals, callA);
            }
            {
                InstalledFakes installed(&fakeB);
                tb = Guarded(ours, callB);
            }
            same &= S3RE_EXPECT(ta.threw && tb.threw);
            same &= S3RE_EXPECT_EQ(ta.info, tb.info);
            same &= S3RE_EXPECT(ta.object != nullptr && tb.object != nullptr);
            if (same) {
                auto* oa = static_cast<std::uint8_t*>(ta.object);
                auto* ob = static_cast<std::uint8_t*>(tb.object);
                same &= S3RE_EXPECT_MEM_EQ(oa, ob, 9);  // vtable, virtual-base pointer, allocator
                // The message's count byte too: both unwindings release the
                // local message's reference of the shared buffer.
                const String& ma = MessageOf(oa);
                const String& mb = MessageOf(ob);
                same &= S3RE_EXPECT_EQ(ma.len, mb.len);
                same &= S3RE_EXPECT_EQ(ma.res, mb.res);
                same &= S3RE_EXPECT_EQ(ma.ptr == nullptr, mb.ptr == nullptr);
                if (same && ma.ptr != nullptr) {
                    same &= S3RE_EXPECT_MEM_EQ(ma.ptr - 1, mb.ptr - 1, ma.len + 2);
                }
                if (call.kind != 2) {
                    same &= S3RE_EXPECT_MEM_EQ(oa + 0x18, ob + 0x18, 4);  // the code
                }
                if (call.kind <= 1) {
                    same &= SameString(ctx, LocationOf(oa), LocationOf(ob), true, locA.ptr, locB.ptr);
                    same &= SameString(ctx, locA, locB, true);
                }
            }
            break;
        }
    }
    same &= S3RE_EXPECT(fakeA.log == fakeB.log);
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "  case %d, op %u, code %08x, message %u/%u, mostDerived %08x", index, op, code,
                 message.length, message.count, mostDerived);
    }
    return same;
}

void Compare(test::Context& ctx, const Functions& ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        if (!CompareOnce(ctx, ours, i)) {
            return;
        }
    }
}

// ---------------------------------------------------------------- wrong ones

// Wrong: the system text keeps its CR LF (the length is not trimmed).
String* __fastcall WrongHResultDescribe(void* self, void* edx, String* result) {
    Win32_CHResult_Describe(reinterpret_cast<s3re::game::framework::CHResult*>(self), edx, result);
    if (result->len > 20) {
        msvc6::String_Erase(result, nullptr, 3, 1);
    }
    return result;
}

// Wrong: the Windows error number is passed on without making it an HRESULT.
void __fastcall WrongThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                     const String* location) {
    Win32_ThrowHResult(text, file, line, error, location);
}

// Wrong: mostDerived is ignored.
void* __fastcall WrongMCIConstruct(void* self, void* edx, const String* msg, std::uint32_t code,
                                   std::uint32_t /*mostDerived*/) {
    return Win32_CMCIException_Construct(static_cast<framework::CMCIException*>(self), edx, msg, code, 1);
}

}  // namespace

S3RE_TEST(Win32Throwers_MatchOriginal) {
    Compare(ctx, Ours(), 20000);
}

S3RE_TEST(Win32Throwers_ComparisonDetectsWrongImplementation) {
    Functions wrong = Ours();
    wrong.hresultDescribe = &WrongHResultDescribe;
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Compare(probe, wrong, 2000);
        S3RE_EXPECT(probe.failures() > 0);
    }
    wrong = Ours();
    wrong.throwWin32Error = &WrongThrowWin32Error;
    {
        test::Context probe(ctx.name(), 2, /*quiet=*/true);
        Compare(probe, wrong, 2000);
        S3RE_EXPECT(probe.failures() > 0);
    }
    wrong = Ours();
    wrong.mciConstruct = &WrongMCIConstruct;
    {
        test::Context probe(ctx.name(), 3, /*quiet=*/true);
        Compare(probe, wrong, 2000);
        S3RE_EXPECT(probe.failures() > 0);
    }
}

// ---------------------------------------------------------------- unwinding
//
// The throwers' unwinding on the scene heap (test/scene.h), which logs every
// operator new / delete: the local message is destroyed while the exception
// unwinds, and the object's block is freed first when its constructor
// throws. The constructors are stubbed: they return the block, or raise an
// exception (after logging a marker from a __finally, so that "the
// constructor's frames unwound before the block is freed" is compared too).

namespace {

constexpr std::uint32_t kCtorRaise = 0xE0005153;
constexpr std::uint32_t kCtorUnwound = 0xc7050000u;
bool g_throwerCtorRaises = false;

std::uint32_t StubCtorBody(std::uint32_t self) {
    __try {
        if (g_throwerCtorRaises) {
            RaiseException(kCtorRaise, 0, 0, nullptr);
        }
    } __finally {
        if (g_throwerCtorRaises) {
            test::scene::Log({kCtorUnwound});
        }
    }
    return self;
}

struct UnwindFunctions {
    ThrowLocationFn win32Error, hresult;
    ThrowPlaceFn timeout;
    ThrowCodeFn mmError, mciError;
    ThrowPlaceFn outOfMemory, assertion;
};

std::uint32_t RunThrower(const UnwindFunctions& f, int kind, const char* text, const char* file, std::int32_t line,
                         std::uint32_t code, const String* location) {
    switch (kind) {
        case 0: f.win32Error(text, file, line, code, location); break;
        case 1: f.hresult(text, file, line, code, location); break;
        case 2: f.timeout(text, file, line); break;
        case 3: f.mmError(text, file, line, code); break;
        case 4: f.mciError(text, file, line, code); break;
        case 5: f.outOfMemory(text, file, line); break;
        default: f.assertion(text, file, line); break;
    }
    return 0;
}

int CompareUnwinding(test::Context& ctx, const UnwindFunctions& ours, int cases) {
    namespace scene = test::scene;
    const UnwindFunctions originals{Original_Win32_ThrowWin32Error, Original_Win32_ThrowHResult,
                                    Original_Win32_ThrowTimeout,    Original_Win32_ThrowMMError,
                                    Original_Win32_ThrowMCIError,   Original_Win32_ThrowOutOfMemory,
                                    Original_Win32_ThrowAssertmentFailed};
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures == 0; ++i) {
        test::Rng& rng = ctx.rng();
        std::memset(initial, 0, sizeof(initial));
        const int kind = static_cast<int>(rng.Below(7));
        g_throwerCtorRaises = rng.Chance(1, 3);
        char text[48] = {}, file[48] = {};
        for (std::uint32_t k = 0, n = rng.Below(40); k < n; ++k) {
            text[k] = static_cast<char>('a' + rng.Below(26));
        }
        for (std::uint32_t k = 0, n = 1 + rng.Below(30); k < n; ++k) {
            file[k] = static_cast<char>('A' + rng.Below(26));
        }
        const std::int32_t line = static_cast<std::int32_t>(rng.Below(5000));
        const std::uint32_t code = rng.Chance(1, 2) ? rng.Below(100) : rng.Next32();
        scene::RunOptions options;
        options.seed = rng.Next64();
        // Sometimes the object's block fails (none of the strings has one
        // of these sizes): a null pointer is thrown.
        const std::uint32_t objectSizes[] = {0x2c, 0x18, 0x1c, 0x24};
        options.failSize = rng.Chance(1, 8) ? objectSizes[rng.Below(4)] : 0;
        const auto run = [&](const UnwindFunctions& f) {
            test::CalleeStubs stubs;
            const auto ctor = [](CGameData* world, std::uint32_t self, const std::uint32_t*) -> std::uint32_t {
                return StubCtorBody(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world)) + self);
            };
            stubs.Install<4, 0x00613220>(ctor);  // CHResult::CHResult
            stubs.Install<2, 0x00615120>(ctor);  // CTimeout::CTimeout
            stubs.Install<3, 0x00613a40>(ctor);  // CMMException::CMMException
            stubs.Install<3, 0x00613fc0>(ctor);  // CMCIException::CMCIException
            stubs.Install<2, 0x006124a0>(ctor);  // COutOfMemory::COutOfMemory
            stubs.Install<4, 0x00612a20>(ctor);  // CAssertmentFailed::CAssertmentFailed
            return scene::Run(
                initial, options,
                [&] {
                    return RunThrower(f, kind, text, file, line, code,
                                      reinterpret_cast<const String*>(scene::ScenePtr(0x100)));
                },
                &stubs);
        };
        const scene::Result a = run(originals);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0, "thrower", i)) {
            ctx.Fail(__FILE__, __LINE__, "  kind %d, constructor raises %d", kind, g_throwerCtorRaises ? 1 : 0);
            ++failures;
        }
    }
    g_throwerCtorRaises = false;
    return failures;
}

// Wrong: the message is left alive (the code before 2026-12-06).
void __fastcall LeakingThrowTimeout(const char* text, const char* file, std::int32_t line) {
    String message;
    Win32_BuildPlaceMessage(&message, text, file, line);
    void* const block = msvc6::GameOperatorNew(0x18);
    void* thrown = block != nullptr ? Win32_CTimeout_Construct(static_cast<framework::CTimeout*>(block), nullptr, &message, 1) : nullptr;
    msvc6::ThrowObject(&thrown, throw_info::kCTimeoutPointer);
}

UnwindFunctions OurThrowers() {
    return {&Win32_ThrowWin32Error, &Win32_ThrowHResult, &Win32_ThrowTimeout, &Win32_ThrowMMError,
            &Win32_ThrowMCIError,   &Win32_ThrowOutOfMemory, &Win32_ThrowAssertmentFailed};
}

}  // namespace

S3RE_TEST(Win32ThrowersUnwinding_MatchOriginal) {
    CompareUnwinding(ctx, OurThrowers(), 600);
}

S3RE_TEST(Win32ThrowersUnwinding_ComparisonDetectsWrongImplementation) {
    UnwindFunctions wrong = OurThrowers();
    wrong.timeout = &LeakingThrowTimeout;
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareUnwinding(probe, wrong, 600) > 0);
}

}  // namespace s3re::game

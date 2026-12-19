// Differential tests of the DirectInput wrappers (directx_input.cpp).
//
// Errors: ErrorCodeToString, GetDescription, the exception's constructor and
// CheckResult run for real (the game's string code and heap) on codes from
// the table and random ones; compared: the strings' texts, lengths,
// capacities and count bytes (not their allocator bytes, which the original
// takes from uninitialized locals), EAX, and for a thrown exception its
// fields and message.
//
// Devices: the IDirectInput / IDirectInputDevice are fakes whose methods log
// their arguments (pointers relative to the test's object) and return
// scripted results (and write their out parameters); the callees (CheckResult,
// the base constructors and destructors, Create, the mouse's device calls,
// GetApplication, the imports LoadLibraryA / GetProcAddress) are stubs that
// log. Compared: the logs, the object's bytes and EAX.

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using msvc6::String;

String* __fastcall DirectX_CDirectInputException_ErrorCodeToString(String* result, std::int32_t code);
String* __fastcall DirectX_CDirectPlayException_ErrorCodeToString(String* result, std::int32_t code);
String* __fastcall DirectX_CDirectDrawException_ErrorCodeToString(String* result, std::int32_t code);
String* __fastcall DirectX_CDirectInputException_GetDescription(s3re::game::framework::CDirectInputException* self, void* edx, String* result);
String* __fastcall DirectX_CDirectPlayException_GetDescription(s3re::game::framework::CDirectPlayException* self, void* edx, String* result);
String* __fastcall DirectX_CDirectDrawException_GetDescription(s3re::game::framework::CDirectDrawException* self, void* edx, String* result);
s3re::game::framework::CDirectInputException* __fastcall DirectX_CDirectInputException_Construct(s3re::game::framework::CDirectInputException* self, void* edx, std::int32_t hr,
                                                         const char* where, std::uint32_t mostDerived);
s3re::game::framework::CDirectPlayException* __fastcall DirectX_CDirectPlayException_Construct(s3re::game::framework::CDirectPlayException* self, void* edx, std::int32_t hr,
                                                        const char* where, std::uint32_t mostDerived);
s3re::game::framework::CDirectDrawException* __fastcall DirectX_CDirectDrawException_Construct(s3re::game::framework::CDirectDrawException* self, void* edx, std::int32_t hr,
                                                        const char* where, std::uint32_t mostDerived);
std::int32_t __fastcall DirectX_CDirectInputErrorHandler_CheckResult(void* self, void* edx, std::int32_t hr,
                                                                     const char* where);

using ErrorCodeFn = String*(__fastcall*)(String* result, std::int32_t code);
using DescribeFn = String*(__fastcall*)(void* self, void* edx, String* result);
using ExceptionCtorFn = void*(__fastcall*)(void* self, void* edx, std::int32_t hr, const char* where,
                                           std::uint32_t mostDerived);
using CheckFn = std::int32_t(__fastcall*)(void* self, void* edx, std::int32_t hr, const char* where);
using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Arg1Fn = std::int32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Arg2Fn = std::int32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using GetDataFn = std::int32_t(__fastcall*)(void* self, void* edx, std::uint32_t size, void* data,
                                            std::uint32_t* count, std::uint32_t flags);
using CreateFn = std::uint32_t(__fastcall*)(void* self, void* edx, const void* guid);
using ReadFn = std::uint32_t(__fastcall*)(void* self, void* edx, void* data, std::uint32_t count,
                                          std::uint32_t flags);

#define S3RE_DI_DECLARE(name, type) \
    extern type Original_##name;    \
    std::uint32_t name##_address();
// The trampolines (hooks.h) and our functions of the device tests.
extern ErrorCodeFn Original_DirectX_CDirectInputException_ErrorCodeToString;
extern ErrorCodeFn Original_DirectX_CDirectPlayException_ErrorCodeToString;
extern ErrorCodeFn Original_DirectX_CDirectDrawException_ErrorCodeToString;
extern decltype(&DirectX_CDirectInputException_GetDescription) Original_DirectX_CDirectInputException_GetDescription;
extern decltype(&DirectX_CDirectPlayException_GetDescription) Original_DirectX_CDirectPlayException_GetDescription;
extern decltype(&DirectX_CDirectDrawException_GetDescription) Original_DirectX_CDirectDrawException_GetDescription;
extern decltype(&DirectX_CDirectInputException_Construct) Original_DirectX_CDirectInputException_Construct;
extern decltype(&DirectX_CDirectPlayException_Construct) Original_DirectX_CDirectPlayException_Construct;
extern decltype(&DirectX_CDirectDrawException_Construct) Original_DirectX_CDirectDrawException_Construct;
extern CheckFn Original_DirectX_CDirectInputErrorHandler_CheckResult;

namespace {

constexpr std::int32_t kSamples[] = {0, 1, 2, 3, 4, 8, 0xc, static_cast<std::int32_t>(0x8007047e),
                                     static_cast<std::int32_t>(0x80070002), static_cast<std::int32_t>(0x80070005),
                                     static_cast<std::int32_t>(0x8007001e), static_cast<std::int32_t>(0x80004003),
                                     static_cast<std::int32_t>(0x80040208), static_cast<std::int32_t>(0x80004005),
                                     static_cast<std::int32_t>(0x8000000a), 5, -1};

std::int32_t RandomCode(test::Rng& rng) {
    if (rng.Chance(3, 4)) {
        return kSamples[rng.Below(sizeof(kSamples) / sizeof(kSamples[0]))];
    }
    return static_cast<std::int32_t>(rng.Next32());
}

// A string as compared: text, length, capacity, count byte (not the
// allocator byte, not the buffer address).
std::vector<std::uint32_t> Describe(const String& s) {
    std::vector<std::uint32_t> words{s.ptr != nullptr ? 1u : 0u, s.len, s.res};
    if (s.ptr != nullptr) {
        words.push_back(static_cast<std::uint8_t>(s.ptr[-1]));
        for (std::uint32_t i = 0; i <= s.len; ++i) {
            words.push_back(static_cast<std::uint8_t>(s.ptr[i]));
        }
    }
    return words;
}

void Free(String* s) {
    msvc6::String_Tidy(s, nullptr, 1);
}

// The exception object as compared: its fields, with the message by text.
std::vector<std::uint32_t> DescribeException(const std::uint8_t* object) {
    const auto* const words = reinterpret_cast<const std::uint32_t*>(object);
    std::vector<std::uint32_t> out{words[0], words[1], words[6], words[7], object[8]};
    const std::vector<std::uint32_t> message = Describe(*reinterpret_cast<const String*>(object + 8));
    out.insert(out.end(), message.begin(), message.end());
    return out;
}

struct Thrown {
    bool threw = false;
    std::uint32_t throwInfo = 0;
    const std::uint8_t* object = nullptr;
    std::int32_t eax = 0;
};

int ThrowFilter(EXCEPTION_POINTERS* info, Thrown* out) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    out->threw = true;
    const auto* const slot = reinterpret_cast<void* const*>(record->ExceptionInformation[1]);
    out->object = slot != nullptr ? static_cast<const std::uint8_t*>(*slot) : nullptr;
    out->throwInfo = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
    return EXCEPTION_EXECUTE_HANDLER;
}

Thrown GuardedCheck(CheckFn fn, std::int32_t hr, const char* where) {
    Thrown out;
    __try {
        out.eax = fn(nullptr, nullptr, hr, where);
    } __except (ThrowFilter(GetExceptionInformation(), &out)) {
    }
    return out;
}

struct ErrorFunctions {
    // [0] DirectInput, [1] DirectPlay, [2] DirectDraw
    ErrorCodeFn errorCode[3];
    DescribeFn describe[3];
    ExceptionCtorFn construct[3];
    CheckFn check;
};

ErrorFunctions OriginalErrors() {
    return {{Original_DirectX_CDirectInputException_ErrorCodeToString,
             Original_DirectX_CDirectPlayException_ErrorCodeToString,
             Original_DirectX_CDirectDrawException_ErrorCodeToString},
            {test::AnyFunction(Original_DirectX_CDirectInputException_GetDescription),
             test::AnyFunction(Original_DirectX_CDirectPlayException_GetDescription),
             test::AnyFunction(Original_DirectX_CDirectDrawException_GetDescription)},
            {test::AnyFunction(Original_DirectX_CDirectInputException_Construct), test::AnyFunction(Original_DirectX_CDirectPlayException_Construct),
             test::AnyFunction(Original_DirectX_CDirectDrawException_Construct)},
            Original_DirectX_CDirectInputErrorHandler_CheckResult};
}

ErrorFunctions OurErrors() {
    return {{&DirectX_CDirectInputException_ErrorCodeToString, &DirectX_CDirectPlayException_ErrorCodeToString,
             &DirectX_CDirectDrawException_ErrorCodeToString},
            {test::AnyFunction(&DirectX_CDirectInputException_GetDescription), test::AnyFunction(&DirectX_CDirectPlayException_GetDescription),
             test::AnyFunction(&DirectX_CDirectDrawException_GetDescription)},
            {test::AnyFunction(&DirectX_CDirectInputException_Construct), test::AnyFunction(&DirectX_CDirectPlayException_Construct),
             test::AnyFunction(&DirectX_CDirectDrawException_Construct)},
            &DirectX_CDirectInputErrorHandler_CheckResult};
}

void CompareErrors(test::Context& ctx, const ErrorFunctions& candidate, int cases) {
    const ErrorFunctions original = OriginalErrors();
    char where[48];
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        // Which exception class: 0 DirectInput, 1 DirectPlay, 2 DirectDraw;
        // codes from that API's range half of the time.
        const std::uint32_t kind = rng.Below(3);
        static constexpr std::uint32_t kFacility[3] = {0x80070000u, 0x88770000u, 0x88760000u};
        const std::int32_t code = rng.Chance(1, 2) ? RandomCode(rng)
                                                   : static_cast<std::int32_t>(kFacility[kind] | rng.Below(0x260));
        const std::uint32_t whereLength = rng.Below(sizeof(where));
        for (std::uint32_t i = 0; i < whereLength; ++i) {
            where[i] = static_cast<char>(rng.Range(1, 255));
        }
        where[whereLength] = 0;
        const char* const whereArg = rng.Chance(1, 8) ? nullptr : where;
        bool same = true;
        switch (rng.Below(4)) {
            case 0: {
                String a{}, b{};
                const String* ra = original.errorCode[kind](&a, code);
                const String* rb = candidate.errorCode[kind](&b, code);
                same = S3RE_EXPECT(Describe(a) == Describe(b)) && S3RE_EXPECT((ra == &a) == (rb == &b));
                Free(&a);
                Free(&b);
                break;
            }
            case 1: {
                std::uint32_t exception[8] = {};
                exception[6] = static_cast<std::uint32_t>(code);
                exception[7] = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(whereArg));
                String a{}, b{};
                const String* ra = original.describe[kind](exception, nullptr, &a);
                const String* rb = candidate.describe[kind](exception, nullptr, &b);
                same = S3RE_EXPECT(Describe(a) == Describe(b)) && S3RE_EXPECT((ra == &a) == (rb == &b));
                Free(&a);
                Free(&b);
                break;
            }
            case 2: {
                std::uint8_t a[0x20], b[0x20];
                rng.Fill(a, sizeof(a));
                std::memcpy(b, a, sizeof(a));
                const std::uint32_t mostDerived = rng.Chance(1, 2) ? rng.Below(2) : rng.Next32();
                void* const ra = original.construct[kind](a, nullptr, code, whereArg, mostDerived);
                void* const rb = candidate.construct[kind](b, nullptr, code, whereArg, mostDerived);
                same = S3RE_EXPECT(ra == a && rb == b) && S3RE_EXPECT(DescribeException(a) == DescribeException(b));
                Free(reinterpret_cast<String*>(a + 8));
                Free(reinterpret_cast<String*>(b + 8));
                break;
            }
            default: {
                const Thrown ta = GuardedCheck(original.check, code, whereArg);
                const Thrown tb = GuardedCheck(candidate.check, code, whereArg);
                same = S3RE_EXPECT(ta.threw == tb.threw) && S3RE_EXPECT(ta.eax == tb.eax) &&
                       S3RE_EXPECT(ta.throwInfo == tb.throwInfo) &&
                       S3RE_EXPECT((ta.object == nullptr) == (tb.object == nullptr));
                if (same && ta.object != nullptr) {
                    same = S3RE_EXPECT(DescribeException(ta.object) == DescribeException(tb.object));
                }
                break;
            }
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: kind %u, code %08x", n, kind, static_cast<std::uint32_t>(code));
            break;
        }
    }
}

// Wrong: the hex digits in lower case are upper case.
String* __fastcall WrongErrorCodeToString(String* result, std::int32_t code) {
    DirectX_CDirectInputException_ErrorCodeToString(result, code);
    if (result->ptr != nullptr && result->len > 0 && result->ptr[result->len - 1] >= 'a' &&
        result->ptr[result->len - 1] <= 'f') {
        result->ptr[result->len - 1] = static_cast<char>(result->ptr[result->len - 1] - 'a' + 'A');
    }
    return result;
}

// ---------------------------------------------------------------------------
// Devices
// ---------------------------------------------------------------------------

std::vector<std::uint32_t>* g_log = nullptr;
std::vector<std::int32_t> g_results;  // what the fake methods return, in order
std::size_t g_nextResult = 0;
const std::uint8_t* g_base = nullptr;  // the test object: pointers into it are logged relative to it
constexpr std::uint32_t kBaseBytes = 0x100;
constexpr std::uint32_t kOutside = 0xeeee0000;

std::uint32_t Rel(const void* p) {
    const auto* const bytes = static_cast<const std::uint8_t*>(p);
    if (bytes >= g_base && bytes < g_base + kBaseBytes) {
        return static_cast<std::uint32_t>(bytes - g_base);
    }
    return p == nullptr ? 0xffffffffu : kOutside;
}

std::int32_t NextResult() {
    return g_nextResult < g_results.size() ? g_results[g_nextResult++] : 0;
}

void Log(std::initializer_list<std::uint32_t> words) {
    g_log->insert(g_log->end(), words);
}

struct FakeCom {
    void* const* vtable;
    std::uint32_t id;
};
FakeCom g_input{nullptr, 0x1};
FakeCom g_device{nullptr, 0x2};

std::int32_t __stdcall FakeRelease(FakeCom* self) {
    Log({0xc002, self->id});
    return NextResult();
}
std::int32_t __stdcall FakeCreateDevice(FakeCom* self, const void* guid, void** out, void* outer) {
    Log({0xc003, self->id, Rel(guid), Rel(out), Rel(outer)});
    *out = &g_device;  // always (the original's local is uninitialized otherwise)
    return NextResult();
}
std::int32_t __stdcall FakeArg0(FakeCom* self) {
    Log({0xd000, self->id});
    return NextResult();
}
std::int32_t __stdcall FakeArg0b(FakeCom* self) {
    Log({0xd001, self->id});
    return NextResult();
}
std::int32_t __stdcall FakeArg1(FakeCom* self, std::uint32_t a) {
    Log({0xd100, self->id, a});
    return NextResult();
}
std::int32_t __stdcall FakeArg1b(FakeCom* self, std::uint32_t a) {
    Log({0xd101, self->id, a});
    return NextResult();
}
std::int32_t __stdcall FakeArg2(FakeCom* self, std::uint32_t a, std::uint32_t b) {
    Log({0xd200, self->id, a, b});
    return NextResult();
}
std::int32_t __stdcall FakeArg2b(FakeCom* self, std::uint32_t a, std::uint32_t b) {
    Log({0xd201, self->id, a, b});
    return NextResult();
}
std::int32_t __stdcall FakeGetDeviceData(FakeCom* self, std::uint32_t size, void* data, std::uint32_t* count,
                                         std::uint32_t flags) {
    Log({0xd400, self->id, size, Rel(data), Rel(count), count != nullptr ? *count : 0, flags});
    if (count != nullptr) {
        *count = static_cast<std::uint32_t>(NextResult()) & 7;
    }
    return NextResult();
}

void* g_comVtable[16] = {};

void InstallComVtable() {
    g_comVtable[2] = reinterpret_cast<void*>(&FakeRelease);
    g_comVtable[3] = reinterpret_cast<void*>(&FakeCreateDevice);
    g_comVtable[6] = reinterpret_cast<void*>(&FakeArg2);
    g_comVtable[7] = reinterpret_cast<void*>(&FakeArg0);
    g_comVtable[8] = reinterpret_cast<void*>(&FakeArg0b);
    g_comVtable[10] = reinterpret_cast<void*>(&FakeGetDeviceData);
    g_comVtable[11] = reinterpret_cast<void*>(&FakeArg1);
    g_comVtable[12] = reinterpret_cast<void*>(&FakeArg1b);
    g_comVtable[13] = reinterpret_cast<void*>(&FakeArg2b);
    g_input.vtable = g_comVtable;
    g_device.vtable = g_comVtable;
}

// The imports Create calls.
void* __stdcall FakeLoadLibrary(const char* name) {
    Log({0xe001, name != nullptr ? static_cast<std::uint32_t>(std::strlen(name)) : 0});
    return NextResult() & 1 ? nullptr : reinterpret_cast<void*>(0x7ffd0000);
}
std::int32_t __stdcall FakeDirectInputCreate(std::uint32_t instance, std::uint32_t version, void** out,
                                             void* outer) {
    Log({0xe003, instance, version, Rel(out), Rel(outer)});
    *out = &g_input;
    return NextResult();
}
void* __stdcall FakeGetProcAddress(void* module, const char* name) {
    Log({0xe002, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(module)),
         name != nullptr ? static_cast<std::uint32_t>(std::strlen(name)) : 0});
    // Never null: the stubbed CheckResult doesn't throw, and both versions
    // would call the null pointer.
    return reinterpret_cast<void*>(&FakeDirectInputCreate);
}

// Our event's handle part: a vtable whose slot 0 (the deleting destructor)
// logs.
void __fastcall FakeEventDelete(void* self, void*, std::uint32_t flags) {
    Log({0xe7e7, Rel(self), flags});
}
void* g_eventVtable[1] = {reinterpret_cast<void*>(&FakeEventDelete)};

enum class Op { kCtor, kDtor, kCreate, kRelease, kAcquire, kUnacquire, kGetData, kCoop, kFormat, kNotify, kProperty,
                kMouseCtor, kMouseDtor, kMouseInit, kMouseHas, kMouseRead, kCount };

struct DeviceFunctions {
    ThisFn ctor, dtor;
    CreateFn create;
    ThisFn release;
    ThisFn acquire, unacquire;
    GetDataFn getData;
    Arg2Fn coop;
    Arg1Fn format, notify;
    Arg2Fn property;
    ThisFn mouseCtor, mouseDtor, mouseInit, mouseHas;
    ReadFn mouseRead;
};

constexpr std::uintptr_t kCheckResult = 0x005b9bb0;
constexpr std::uintptr_t kObjectConstruct = 0x00610320;
constexpr std::uintptr_t kObjectDestroy = 0x00610330;
constexpr std::uintptr_t kWaitableConstruct = 0x0060bf50;
constexpr std::uintptr_t kWaitableDestroy = 0x0060bfe0;
constexpr std::uintptr_t kDeviceRelease = 0x005b9f70;
constexpr std::uintptr_t kGetApplication = 0x005b8c00;
constexpr std::uintptr_t kDeviceConstruct = 0x005b9d80;
constexpr std::uintptr_t kDeviceDestroy = 0x005b9e40;
constexpr std::uintptr_t kEventConstruct = 0x0060c510;
constexpr std::uintptr_t kEventCreate = 0x0060c530;
constexpr std::uintptr_t kDeviceCreate = 0x005b9ec0;
constexpr std::uintptr_t kSetDataFormat = 0x005ba040;
constexpr std::uintptr_t kSetEventNotification = 0x005ba070;
constexpr std::uintptr_t kGetDeviceData = 0x005b9fd0;
constexpr std::uintptr_t kImportLoadLibraryA = g_importLoadLibraryA.original();
constexpr std::uintptr_t kImportGetProcAddress = g_importGetProcAddress.original();

std::uint8_t g_application[0x10];

struct Run {
    std::vector<std::uint32_t> log;
    std::uint8_t object[kBaseBytes];
    std::uint32_t eax = 0;
};

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

// One call of `op` on a copy of `start`. Stubs of the callees log through
// g_log (relative pointers) and return scripted values.
Run RunOp(const DeviceFunctions& f, Op op, const std::uint8_t* start, const std::vector<std::int32_t>& results,
          const std::uint32_t args[4]) {
    Run run;
    std::memcpy(run.object, start, kBaseBytes);
    g_base = run.object;
    g_log = &run.log;
    g_results = results;
    g_nextResult = 0;
    void* const self = run.object;
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(nullptr);
        auto logStub = [](std::uint32_t tag) {
            return [tag](CGameData*, std::uint32_t self, const std::uint32_t* a) {
                Log({tag, Rel(reinterpret_cast<void*>(self)), a[0], a[1], a[2], a[3]});
                return static_cast<std::uint32_t>(NextResult());
            };
        };
        stubs.Install<2, kCheckResult>([](CGameData*, std::uint32_t self, const std::uint32_t* a) {
            Log({0x5b9bb0, Rel(reinterpret_cast<void*>(self)), a[0], a[1] != 0 ? static_cast<std::uint32_t>(
                std::strlen(reinterpret_cast<const char*>(a[1]))) : 0});
            return a[0] ^ 0x100;
        });
        stubs.Install<0, kObjectConstruct>(logStub(0x610320));
        stubs.Install<0, kObjectDestroy>(logStub(0x610330));
        stubs.Install<2, kWaitableConstruct>(logStub(0x60bf50));
        stubs.Install<0, kWaitableDestroy>(logStub(0x60bfe0));
        if (op != Op::kRelease) {
            stubs.Install<0, kDeviceRelease>(logStub(0x5b9f70));
        }
        stubs.Install<0, kGetApplication>([](CGameData*, std::uint32_t, const std::uint32_t*) {
            Log({0x5b8c00});
            return Word(g_application);
        });
        if (op != Op::kCtor) {
            stubs.Install<0, kDeviceConstruct>(logStub(0x5b9d80));
        }
        if (op != Op::kDtor) {
            stubs.Install<0, kDeviceDestroy>(logStub(0x5b9e40));
        }
        stubs.Install<0, kEventConstruct>([](CGameData*, std::uint32_t self, const std::uint32_t*) {
            Log({0x60c510});
            auto* const event = reinterpret_cast<std::uint32_t*>(self);
            event[1] = Word(g_eventVtable);
            event[2] = 0x4e4e0000 | static_cast<std::uint32_t>(NextResult() & 0xff);
            return self;
        });
        stubs.Install<4, kEventCreate>(logStub(0x60c530));
        if (op != Op::kCreate) {
            stubs.Install<1, kDeviceCreate>(logStub(0x5b9ec0));
        }
        if (op != Op::kFormat) {
            stubs.Install<1, kSetDataFormat>(logStub(0x5ba040));
        }
        if (op != Op::kNotify) {
            stubs.Install<1, kSetEventNotification>(logStub(0x5ba070));
        }
        if (op != Op::kGetData) {
            stubs.Install<4, kGetDeviceData>([](CGameData*, std::uint32_t self, const std::uint32_t* a) {
                auto* const count = reinterpret_cast<std::uint32_t*>(a[2]);
                Log({0x5b9fd0, Rel(reinterpret_cast<void*>(self)), a[0], Rel(reinterpret_cast<void*>(a[1])),
                     count != nullptr ? *count : 0, a[3]});
                if (count != nullptr) {
                    *count = static_cast<std::uint32_t>(NextResult()) & 3;
                }
                return static_cast<std::uint32_t>(NextResult());
            });
        }
        const void* loadLibrary = reinterpret_cast<const void*>(&FakeLoadLibrary);
        const void* getProcAddress = reinterpret_cast<const void*>(&FakeGetProcAddress);
        test::PatchBytes(kImportLoadLibraryA, &loadLibrary, 4);
        test::PatchBytes(kImportGetProcAddress, &getProcAddress, 4);
        std::uint32_t count = args[2];
        switch (op) {
            case Op::kCtor: run.eax = f.ctor(self, nullptr); break;
            case Op::kDtor: run.eax = f.dtor(self, nullptr); break;
            case Op::kCreate: run.eax = f.create(self, nullptr, run.object + 0xc0); break;
            case Op::kRelease: run.eax = f.release(self, nullptr); break;
            case Op::kAcquire: run.eax = f.acquire(self, nullptr); break;
            case Op::kUnacquire: run.eax = f.unacquire(self, nullptr); break;
            case Op::kGetData:
                run.eax = static_cast<std::uint32_t>(
                    f.getData(self, nullptr, args[0], run.object + 0xd0, args[1] & 1 ? nullptr : &count, args[3]));
                break;
            case Op::kCoop: run.eax = static_cast<std::uint32_t>(f.coop(self, nullptr, args[0], args[1])); break;
            case Op::kFormat: run.eax = static_cast<std::uint32_t>(f.format(self, nullptr, args[0])); break;
            case Op::kNotify: run.eax = static_cast<std::uint32_t>(f.notify(self, nullptr, args[0])); break;
            case Op::kProperty: run.eax = static_cast<std::uint32_t>(f.property(self, nullptr, args[0], args[1])); break;
            case Op::kMouseCtor: run.eax = f.mouseCtor(self, nullptr); break;
            case Op::kMouseDtor: run.eax = f.mouseDtor(self, nullptr); break;
            case Op::kMouseInit: run.eax = f.mouseInit(self, nullptr); break;
            case Op::kMouseHas: run.eax = f.mouseHas(self, nullptr); break;
            case Op::kMouseRead: run.eax = f.mouseRead(self, nullptr, run.object + 0xd0, args[0], args[1]); break;
            case Op::kCount: break;
        }
        test::UnpatchBytes(kImportGetProcAddress);
        test::UnpatchBytes(kImportLoadLibraryA);
        run.log.push_back(count);
    }
    // Pointers the functions stored: the fakes and the new event, by name.
    auto* const words = reinterpret_cast<std::uint32_t*>(run.object);
    for (std::uint32_t i = 0; i < kBaseBytes / 4; ++i) {
        if (words[i] == Word(&g_input)) {
            words[i] = 0xfa4e0001;
        } else if (words[i] == Word(&g_device)) {
            words[i] = 0xfa4e0002;
        }
    }
    if (run.eax == Word(run.object)) {
        run.eax = 0x5e1f5e1f;  // `this`
    }
    if (op == Op::kMouseCtor && words[8] != 0) {
        const auto* const event = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(words[8]));
        run.log.insert(run.log.end(), {event[1], event[2]});
        words[8] = 0xe0e0e0e0;
    }
    g_log = nullptr;
    return run;
}

DeviceFunctions OriginalDevices();
DeviceFunctions OurDevices();

void CompareDevices(test::Context& ctx, const DeviceFunctions& candidate, int cases) {
    InstallComVtable();
    const DeviceFunctions original = OriginalDevices();
    std::uint8_t start[kBaseBytes];
    static std::uint32_t mouseEvent[5];
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start, sizeof(start));
        rng.Fill(g_application, sizeof(g_application));
        const Op op = static_cast<Op>(rng.Below(static_cast<std::uint32_t>(Op::kCount)));
        auto* const words = reinterpret_cast<std::uint32_t*>(start);
        words[6] = Word(&g_input);
        // The device may be missing only where the code checks it (the
        // destructors); the event only where the destructor checks it.
        const bool mayLackDevice = op == Op::kDtor || op == Op::kMouseDtor || op == Op::kCtor ||
                                   op == Op::kMouseCtor || op == Op::kCreate;
        words[7] = mayLackDevice && rng.Chance(1, 4) ? 0 : Word(&g_device);
        mouseEvent[1] = Word(g_eventVtable);
        mouseEvent[2] = rng.Next32();
        words[8] = op != Op::kMouseInit && rng.Chance(1, 4) ? 0 : Word(mouseEvent);
        std::vector<std::int32_t> results(24);
        for (std::int32_t& r : results) {
            r = rng.Chance(1, 2) ? 0 : RandomCode(rng);
        }
        std::uint32_t args[4];
        for (std::uint32_t& a : args) {
            a = rng.Chance(1, 2) ? rng.Below(4) : rng.Next32();
        }
        const Run a = RunOp(original, op, start, results, args);
        const Run b = RunOp(candidate, op, start, results, args);
        bool same = S3RE_EXPECT(a.log == b.log);
        same = S3RE_EXPECT(std::memcmp(a.object, b.object, kBaseBytes) == 0) && same;
        same = S3RE_EXPECT(a.eax == b.eax) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d", n, static_cast<int>(op));
            break;
        }
    }
}

}  // namespace

// Declared here, defined in directx_input.cpp.
std::uint32_t __fastcall DirectX_CDirectInputDevice_Construct(s3re::game::framework::CDirectInputDevice* self, void* edx);
void __fastcall DirectX_CDirectInputDevice_Destroy(s3re::game::framework::CDirectInputDevice* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectInputDevice_Create(s3re::game::framework::CDirectInputDevice* self, void* edx, const void* guid);
std::uint32_t __fastcall DirectX_CDirectInputDevice_Release(s3re::game::framework::CDirectInputDevice* self, void* edx);
std::int32_t __fastcall DirectX_CDirectInputDevice_DIAcquire(s3re::game::framework::CDirectInputDevice* self, void* edx);
std::int32_t __fastcall DirectX_CDirectInputDevice_DIUnacquire(s3re::game::framework::CDirectInputDevice* self, void* edx);
std::int32_t __fastcall DirectX_CDirectInputDevice_DIGetDeviceData(s3re::game::framework::CDirectInputDevice* self, void* edx, std::uint32_t size,
                                                                   void* data, std::uint32_t* count,
                                                                   std::uint32_t flags);
std::int32_t __fastcall DirectX_CDirectInputDevice_DISetCooperativeLevel(s3re::game::framework::CDirectInputDevice* self, void* edx, std::uint32_t window,
                                                                         std::uint32_t flags);
std::int32_t __fastcall DirectX_CDirectInputFormat_DISetDataFormat(s3re::game::framework::CDirectInputDevice* self, void* edx, std::uint32_t format);
std::int32_t __fastcall DirectX_CDirectInputDevice_DISetEventNotification(s3re::game::framework::CDirectInputDevice* self, void* edx,
                                                                          std::uint32_t event);
std::int32_t __fastcall DirectX_CDirectInputDevice_DISetProperty(s3re::game::framework::CDirectInputDevice* self, void* edx, std::uint32_t property,
                                                                 std::uint32_t header);
s3re::game::framework::CDIMouse* __fastcall DirectX_CDIMouse_Construct(s3re::game::framework::CDIMouse* self, void* edx);
void __fastcall DirectX_CDIMouse_Destroy(s3re::game::framework::CDIMouse* self, void* edx);
std::uint32_t __fastcall DirectX_CDIMouse_Initialize(s3re::game::framework::CDIMouse* self, void* edx);
std::uint32_t __fastcall DirectX_CDIMouse_HasBufferedData(s3re::game::framework::CDIMouse* self, void* edx);
std::uint32_t __fastcall DirectX_CDIMouse_ReadBufferedData(s3re::game::framework::CDIMouse* self, void* edx, void* data, std::uint32_t count,
                                                           std::uint32_t flags);

using DIStatusFn = std::int32_t(__fastcall*)(void* self, void* edx);
extern decltype(&DirectX_CDirectInputDevice_Construct) Original_DirectX_CDirectInputDevice_Construct;
extern decltype(&DirectX_CDirectInputDevice_Destroy) Original_DirectX_CDirectInputDevice_Destroy;
extern decltype(&DirectX_CDirectInputDevice_Create) Original_DirectX_CDirectInputDevice_Create;
extern decltype(&DirectX_CDirectInputDevice_Release) Original_DirectX_CDirectInputDevice_Release;
extern decltype(&DirectX_CDirectInputDevice_DIAcquire) Original_DirectX_CDirectInputDevice_DIAcquire;
extern decltype(&DirectX_CDirectInputDevice_DIUnacquire) Original_DirectX_CDirectInputDevice_DIUnacquire;
extern decltype(&DirectX_CDirectInputDevice_DIGetDeviceData) Original_DirectX_CDirectInputDevice_DIGetDeviceData;
extern decltype(&DirectX_CDirectInputDevice_DISetCooperativeLevel) Original_DirectX_CDirectInputDevice_DISetCooperativeLevel;
extern decltype(&DirectX_CDirectInputFormat_DISetDataFormat) Original_DirectX_CDirectInputFormat_DISetDataFormat;
extern decltype(&DirectX_CDirectInputDevice_DISetEventNotification) Original_DirectX_CDirectInputDevice_DISetEventNotification;
extern decltype(&DirectX_CDirectInputDevice_DISetProperty) Original_DirectX_CDirectInputDevice_DISetProperty;
extern decltype(&DirectX_CDIMouse_Construct) Original_DirectX_CDIMouse_Construct;
extern decltype(&DirectX_CDIMouse_Destroy) Original_DirectX_CDIMouse_Destroy;
extern decltype(&DirectX_CDIMouse_Initialize) Original_DirectX_CDIMouse_Initialize;
extern decltype(&DirectX_CDIMouse_HasBufferedData) Original_DirectX_CDIMouse_HasBufferedData;
extern decltype(&DirectX_CDIMouse_ReadBufferedData) Original_DirectX_CDIMouse_ReadBufferedData;

namespace {

ThisFn AsThis(DIStatusFn fn) { return reinterpret_cast<ThisFn>(fn); }

DeviceFunctions OriginalDevices() {
    return {test::AnyFunction(Original_DirectX_CDirectInputDevice_Construct), test::AnyFunction(Original_DirectX_CDirectInputDevice_Destroy),
            test::AnyFunction(Original_DirectX_CDirectInputDevice_Create), test::AnyFunction(Original_DirectX_CDirectInputDevice_Release),
            AsThis(test::AnyFunction(Original_DirectX_CDirectInputDevice_DIAcquire)),
            AsThis(test::AnyFunction(Original_DirectX_CDirectInputDevice_DIUnacquire)),
            test::AnyFunction(Original_DirectX_CDirectInputDevice_DIGetDeviceData),
            test::AnyFunction(Original_DirectX_CDirectInputDevice_DISetCooperativeLevel),
            test::AnyFunction(Original_DirectX_CDirectInputFormat_DISetDataFormat),
            test::AnyFunction(Original_DirectX_CDirectInputDevice_DISetEventNotification),
            test::AnyFunction(Original_DirectX_CDirectInputDevice_DISetProperty), test::AnyFunction(Original_DirectX_CDIMouse_Construct),
            test::AnyFunction(Original_DirectX_CDIMouse_Destroy), test::AnyFunction(Original_DirectX_CDIMouse_Initialize),
            test::AnyFunction(Original_DirectX_CDIMouse_HasBufferedData), test::AnyFunction(Original_DirectX_CDIMouse_ReadBufferedData)};
}

DeviceFunctions OurDevices() {
    return {test::AnyFunction(&DirectX_CDirectInputDevice_Construct), test::AnyFunction(&DirectX_CDirectInputDevice_Destroy),
            test::AnyFunction(&DirectX_CDirectInputDevice_Create), test::AnyFunction(&DirectX_CDirectInputDevice_Release),
            AsThis(test::AnyFunction(&DirectX_CDirectInputDevice_DIAcquire)), AsThis(test::AnyFunction(&DirectX_CDirectInputDevice_DIUnacquire)),
            test::AnyFunction(&DirectX_CDirectInputDevice_DIGetDeviceData), test::AnyFunction(&DirectX_CDirectInputDevice_DISetCooperativeLevel),
            test::AnyFunction(&DirectX_CDirectInputFormat_DISetDataFormat), test::AnyFunction(&DirectX_CDirectInputDevice_DISetEventNotification),
            test::AnyFunction(&DirectX_CDirectInputDevice_DISetProperty), test::AnyFunction(&DirectX_CDIMouse_Construct), test::AnyFunction(&DirectX_CDIMouse_Destroy),
            test::AnyFunction(&DirectX_CDIMouse_Initialize), test::AnyFunction(&DirectX_CDIMouse_HasBufferedData), test::AnyFunction(&DirectX_CDIMouse_ReadBufferedData)};
}

// Wrong: Release keeps the IDirectInput pointer.
std::uint32_t __fastcall WrongRelease(s3re::game::framework::CDirectInputDevice* self, void* edx) {
    const std::uint32_t saved = reinterpret_cast<std::uint32_t*>(self)[6];
    const std::uint32_t eax = DirectX_CDirectInputDevice_Release(self, edx);
    reinterpret_cast<std::uint32_t*>(self)[6] = saved;
    return eax;
}

// For the emulator's self-test (specs/self_test.py): wrong next to the
// ignored allocator byte of the result (the byte after it).
String* __fastcall WrongDIErrorCodeToStringByte(String* result, std::int32_t code) {
    DirectX_CDirectInputException_ErrorCodeToString(result, code);
    reinterpret_cast<std::uint8_t*>(result)[1] ^= 1;
    return result;
}
String* __fastcall WrongDIGetDescriptionByte(s3re::game::framework::CDirectInputException* self, void* edx, String* result) {
    DirectX_CDirectInputException_GetDescription(self, edx, result);
    reinterpret_cast<std::uint8_t*>(result)[1] ^= 1;
    return result;
}

}  // namespace

S3RE_TEST(DirectInputErrors_MatchOriginal) {
    CompareErrors(ctx, OurErrors(), 8000);
}

S3RE_TEST(DirectInputErrors_ComparisonDetectsWrongImplementation) {
    ErrorFunctions wrong = OurErrors();
    wrong.errorCode[0] = &WrongErrorCodeToString;
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareErrors(probe, wrong, 2000);
    S3RE_EXPECT(probe.failures() > 0);
    S3RE_EXPECT(&WrongDIErrorCodeToStringByte != nullptr && &WrongDIGetDescriptionByte != nullptr);
}

S3RE_TEST(DirectInputDevice_MatchOriginal) {
    CompareDevices(ctx, OurDevices(), 6000);
}

S3RE_TEST(DirectInputDevice_ComparisonDetectsWrongImplementation) {
    DeviceFunctions wrong = OurDevices();
    wrong.release = test::AnyFunction(&WrongRelease);
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareDevices(probe, wrong, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game

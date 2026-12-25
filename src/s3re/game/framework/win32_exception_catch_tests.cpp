// The exceptions of the framework thrown and caught (the classes with a
// virtual base, game/framework/exceptions.h): real thrown objects, not stubs.
//
// A fake thread's Main calls one of the framework's throwers; the exception
// goes through a filter that looks at it as the catch clauses do and is
// caught by Win32::CThread::Execute 0x60e2d0 (catch by base class, a copy of
// the CStructuredException thrown by value), whose HandleUnhandledException
// (slot 8) looks at the caught object and deletes it as the game's does.
// Every case runs four ways: the throwers with everything they call as
// original code or ours, and the original's Execute (its handlers match S3.EXE's
// catch tables) or ours. Recorded, and the same in all four:
//   - the thrown object's catchable types: name, size, and where the pointer
//     adjusted to each type points (for CTrace through the virtual-base table),
//   - dynamic_cast from CException to every class, by S3.EXE's descriptors,
//   - the text that the virtual Describe returns, the message,
//   - the vtable and virtual-base table of the object, its own members,
//   - that a deleted object's destructor ran through its vtable once.

#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/framework/structured_exception.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "msvc6/catch_match.h"
#include "msvc6/exception_record.h"
#include "msvc6/dynamic_cast.h"
#include "msvc6/exception_data.h"
#include "msvc6/string.h"
#include "system/exceptions.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/thrown_record.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace s3re::game {

using framework::CException;
using framework::CStructuredException;
using msvc6::String;

using PlaceThrower = void(__fastcall*)(const char* text, const char* file, std::int32_t line);
using CodeThrower = void(__fastcall*)(const char* text, const char* file, std::int32_t line, std::uint32_t code);
using LocationThrower = void(__fastcall*)(const char* text, const char* file, std::int32_t line, std::uint32_t code,
                                          const String* location);

// The functions under test and their trampolines.
framework::CException* __fastcall Win32_CException_Construct(framework::CException* self, void* edx, const String* msg, std::uint32_t mostDerived);
extern decltype(&Win32_CException_Construct) Original_Win32_CException_Construct;
framework::CException* __fastcall Win32_CException_CopyConstruct(framework::CException* self, void* edx, const framework::CException* other, std::uint32_t mostDerived);
extern decltype(&Win32_CException_CopyConstruct) Original_Win32_CException_CopyConstruct;
void __fastcall Win32_CException_Destroy(framework::CException* self, void* edx);
extern decltype(&Win32_CException_Destroy) Original_Win32_CException_Destroy;
String* __fastcall Win32_CException_Describe(framework::CException* self, void* edx, String* result);
extern decltype(&Win32_CException_Describe) Original_Win32_CException_Describe;
framework::CRunTimeError* __fastcall Win32_CRunTimeError_Construct(framework::CRunTimeError* self, void* edx, const String* msg, std::uint32_t mostDerived);
extern decltype(&Win32_CRunTimeError_Construct) Original_Win32_CRunTimeError_Construct;
framework::CRunTimeError* __fastcall Win32_CRunTimeError_CopyConstruct(framework::CRunTimeError* self, void* edx, const framework::CRunTimeError* other, std::uint32_t mostDerived);
extern decltype(&Win32_CRunTimeError_CopyConstruct) Original_Win32_CRunTimeError_CopyConstruct;
void __fastcall Win32_CRunTimeError_Destroy(framework::CRunTimeError* self, void* edx);
extern decltype(&Win32_CRunTimeError_Destroy) Original_Win32_CRunTimeError_Destroy;
String* __fastcall Win32_CRunTimeError_Describe(framework::CRunTimeError* self, void* edx, String* result);
extern decltype(&Win32_CRunTimeError_Describe) Original_Win32_CRunTimeError_Describe;
framework::CTimeout* __fastcall Win32_CTimeout_Construct(framework::CTimeout* self, void* edx, const String* msg, std::uint32_t mostDerived);
extern decltype(&Win32_CTimeout_Construct) Original_Win32_CTimeout_Construct;
void __fastcall Win32_CTimeout_Destroy(framework::CTimeout* self, void* edx);
extern decltype(&Win32_CTimeout_Destroy) Original_Win32_CTimeout_Destroy;
String* __fastcall Win32_CTimeout_Describe(framework::CTimeout* self, void* edx, String* result);
extern decltype(&Win32_CTimeout_Describe) Original_Win32_CTimeout_Describe;
framework::CMMException* __fastcall Win32_CMMException_Construct(framework::CMMException* self, void* edx, const String* msg, std::uint32_t code, std::uint32_t mostDerived);
extern decltype(&Win32_CMMException_Construct) Original_Win32_CMMException_Construct;
void __fastcall Win32_CMMException_Destroy(framework::CMMException* self, void* edx);
extern decltype(&Win32_CMMException_Destroy) Original_Win32_CMMException_Destroy;
String* __fastcall Win32_CMMException_Describe(framework::CMMException* self, void* edx, String* result);
extern decltype(&Win32_CMMException_Describe) Original_Win32_CMMException_Describe;
framework::CMCIException* __fastcall Win32_CMCIException_Construct(framework::CMCIException* self, void* edx, const String* msg, std::uint32_t code, std::uint32_t mostDerived);
extern decltype(&Win32_CMCIException_Construct) Original_Win32_CMCIException_Construct;
void __fastcall Win32_CMCIException_Destroy(framework::CMCIException* self, void* edx);
extern decltype(&Win32_CMCIException_Destroy) Original_Win32_CMCIException_Destroy;
String* __fastcall Win32_CMCIException_Describe(framework::CMCIException* self, void* edx, String* result);
extern decltype(&Win32_CMCIException_Describe) Original_Win32_CMCIException_Describe;
framework::COutOfMemory* __fastcall Win32_COutOfMemory_Construct(framework::COutOfMemory* self, void* edx, const String* msg, std::uint32_t mostDerived);
extern decltype(&Win32_COutOfMemory_Construct) Original_Win32_COutOfMemory_Construct;
void __fastcall Win32_COutOfMemory_Destroy(framework::COutOfMemory* self, void* edx);
extern decltype(&Win32_COutOfMemory_Destroy) Original_Win32_COutOfMemory_Destroy;
String* __fastcall Win32_COutOfMemory_Describe(framework::COutOfMemory* self, void* edx, String* result);
extern decltype(&Win32_COutOfMemory_Describe) Original_Win32_COutOfMemory_Describe;
framework::CProgrammingError* __fastcall Win32_CProgrammingError_Construct(framework::CProgrammingError* self, void* edx, const String* msg, std::uint32_t mostDerived);
extern decltype(&Win32_CProgrammingError_Construct) Original_Win32_CProgrammingError_Construct;
void __fastcall Win32_CProgrammingError_Destroy(framework::CProgrammingError* self, void* edx);
extern decltype(&Win32_CProgrammingError_Destroy) Original_Win32_CProgrammingError_Destroy;
String* __fastcall Win32_CProgrammingError_Describe(framework::CProgrammingError* self, void* edx, String* result);
extern decltype(&Win32_CProgrammingError_Describe) Original_Win32_CProgrammingError_Describe;
framework::CAssertmentFailed* __fastcall Win32_CAssertmentFailed_Construct(framework::CAssertmentFailed* self, void* edx, const char* expression, const char* file, std::uint32_t line, std::uint32_t mostDerived);
extern decltype(&Win32_CAssertmentFailed_Construct) Original_Win32_CAssertmentFailed_Construct;
void __fastcall Win32_CAssertmentFailed_Destroy(framework::CAssertmentFailed* self, void* edx);
extern decltype(&Win32_CAssertmentFailed_Destroy) Original_Win32_CAssertmentFailed_Destroy;
String* __fastcall Win32_CAssertmentFailed_Describe(framework::CAssertmentFailed* self, void* edx, String* result);
extern decltype(&Win32_CAssertmentFailed_Describe) Original_Win32_CAssertmentFailed_Describe;
framework::CHResult* __fastcall Win32_CHResult_Construct(framework::CHResult* self, void* edx, const String* msg, std::uint32_t code, const String* location, std::uint32_t mostDerived);
extern decltype(&Win32_CHResult_Construct) Original_Win32_CHResult_Construct;
void __fastcall Win32_CHResult_Destroy(framework::CHResult* self, void* edx);
extern decltype(&Win32_CHResult_Destroy) Original_Win32_CHResult_Destroy;
String* __fastcall Win32_CHResult_Describe(framework::CHResult* self, void* edx, String* result);
extern decltype(&Win32_CHResult_Describe) Original_Win32_CHResult_Describe;
framework::CStructuredException* __fastcall Win32_CStructuredException_Construct(framework::CStructuredException* self, void* edx, std::uint32_t code, const ExceptionPointers* pointers, std::uint32_t mostDerived);
extern decltype(&Win32_CStructuredException_Construct) Original_Win32_CStructuredException_Construct;
framework::CStructuredException* __fastcall Win32_CStructuredException_CopyConstruct(framework::CStructuredException* self, void* edx, const framework::CStructuredException* other, std::uint32_t mostDerived);
extern decltype(&Win32_CStructuredException_CopyConstruct) Original_Win32_CStructuredException_CopyConstruct;
void __fastcall Win32_CStructuredException_Destroy(framework::CStructuredException* self, void* edx);
extern decltype(&Win32_CStructuredException_Destroy) Original_Win32_CStructuredException_Destroy;
String* __fastcall Win32_CStructuredException_Describe(framework::CStructuredException* self, void* edx, String* result);
extern decltype(&Win32_CStructuredException_Describe) Original_Win32_CStructuredException_Describe;
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t code, const String* location);
extern LocationThrower Original_Win32_ThrowWin32Error;
void __fastcall Win32_ThrowHResult(const char* text, const char* file, std::int32_t line, std::uint32_t code, const String* location);
extern LocationThrower Original_Win32_ThrowHResult;
void __fastcall Win32_ThrowTimeout(const char* text, const char* file, std::int32_t line);
extern PlaceThrower Original_Win32_ThrowTimeout;
void __fastcall Win32_ThrowMMError(const char* text, const char* file, std::int32_t line, std::uint32_t code);
extern CodeThrower Original_Win32_ThrowMMError;
void __fastcall Win32_ThrowMCIError(const char* text, const char* file, std::int32_t line, std::uint32_t code);
extern CodeThrower Original_Win32_ThrowMCIError;
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
extern PlaceThrower Original_Win32_ThrowOutOfMemory;
void __fastcall Win32_ThrowAssertmentFailed(const char* text, const char* file, std::int32_t line);
extern PlaceThrower Original_Win32_ThrowAssertmentFailed;
void __cdecl Win32_TranslateStructuredException(std::uint32_t code, ExceptionPointers* pointers);
extern decltype(&Win32_TranslateStructuredException) Original_Win32_TranslateStructuredException;
std::uint32_t __fastcall Win32_CThread_Execute(framework::CThread* self, void* edx);
extern decltype(&Win32_CThread_Execute) Original_Win32_CThread_Execute;

namespace {

constexpr std::uint32_t kCxxExceptionCode = 0xE06D7363;
constexpr std::uint32_t kThrowers = 8;

// The functions a thrown object passes through; run as original code or as
// ours by pointing the address at the trampoline or at our function.
struct Replaced {
    std::uintptr_t address;
    const void* original;
    const void* ours;
};
#define S3RE_CATCH_ROW(address, name) \
    {address, reinterpret_cast<const void*>(Original_##name), reinterpret_cast<const void*>(&name)}
std::vector<Replaced> ExceptionFunctions() {
    return {
        S3RE_CATCH_ROW(0x611a20, Win32_CException_Construct),
        S3RE_CATCH_ROW(0x610690, Win32_CException_CopyConstruct),
        S3RE_CATCH_ROW(0x610830, Win32_CException_Destroy),
        S3RE_CATCH_ROW(0x611b90, Win32_CException_Describe),
        S3RE_CATCH_ROW(0x614c60, Win32_CRunTimeError_Construct),
        S3RE_CATCH_ROW(0x610510, Win32_CRunTimeError_CopyConstruct),
        S3RE_CATCH_ROW(0x5b93c0, Win32_CRunTimeError_Destroy),
        S3RE_CATCH_ROW(0x614c90, Win32_CRunTimeError_Describe),
        S3RE_CATCH_ROW(0x615120, Win32_CTimeout_Construct),
        S3RE_CATCH_ROW(0x615170, Win32_CTimeout_Destroy),
        S3RE_CATCH_ROW(0x615270, Win32_CTimeout_Describe),
        S3RE_CATCH_ROW(0x613a40, Win32_CMMException_Construct),
        S3RE_CATCH_ROW(0x613bd0, Win32_CMMException_Destroy),
        S3RE_CATCH_ROW(0x613cd0, Win32_CMMException_Describe),
        S3RE_CATCH_ROW(0x613fc0, Win32_CMCIException_Construct),
        S3RE_CATCH_ROW(0x614150, Win32_CMCIException_Destroy),
        S3RE_CATCH_ROW(0x614250, Win32_CMCIException_Describe),
        S3RE_CATCH_ROW(0x6124a0, Win32_COutOfMemory_Construct),
        S3RE_CATCH_ROW(0x612790, Win32_COutOfMemory_Destroy),
        S3RE_CATCH_ROW(0x612890, Win32_COutOfMemory_Describe),
        S3RE_CATCH_ROW(0x614eb0, Win32_CProgrammingError_Construct),
        S3RE_CATCH_ROW(0x612c80, Win32_CProgrammingError_Destroy),
        S3RE_CATCH_ROW(0x614f00, Win32_CProgrammingError_Describe),
        S3RE_CATCH_ROW(0x612a20, Win32_CAssertmentFailed_Construct),
        S3RE_CATCH_ROW(0x612d80, Win32_CAssertmentFailed_Destroy),
        S3RE_CATCH_ROW(0x612e80, Win32_CAssertmentFailed_Describe),
        S3RE_CATCH_ROW(0x613220, Win32_CHResult_Construct),
        S3RE_CATCH_ROW(0x613340, Win32_CHResult_Destroy),
        S3RE_CATCH_ROW(0x6134d0, Win32_CHResult_Describe),
        S3RE_CATCH_ROW(0x614610, Win32_CStructuredException_Construct),
        S3RE_CATCH_ROW(0x6103c0, Win32_CStructuredException_CopyConstruct),
        S3RE_CATCH_ROW(0x60e490, Win32_CStructuredException_Destroy),
        S3RE_CATCH_ROW(0x614870, Win32_CStructuredException_Describe),
    };
}
#undef S3RE_CATCH_ROW

struct Record {
    std::vector<std::uint32_t> values;
    std::vector<std::string> texts;
    bool operator==(const Record&) const = default;
};

struct Case {
    std::uint32_t thrower;
    const char* text;
    const char* file;
    std::int32_t line;
    std::uint32_t code;
    String* location;
    ExceptionRecord record;
    ProcessorState context;
};

const Case* g_case = nullptr;
Record* g_record = nullptr;
bool g_originalThrowers = false;
int g_destroyed = 0;  // objects destroyed through ~CException while a case runs

void Put(std::uint32_t value) { g_record->values.push_back(value); }

// S3.EXE's type descriptors of the classes themselves (".?AV...").
constexpr std::uintptr_t kClassDescriptorAddresses[] = {
    0x699200, 0x699220, 0x7a4670, 0x7a4708, 0x7a4730, 0x7a4770, 0x7a47e0, 0x7a4818, 0x7a49e8, 0x7a4330,  // raw-ok: test
};

const msvc6::rtti::TypeDescriptor* ClassDescriptor(int i) {
    return reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(kClassDescriptorAddresses[i]);
}

// What a catch block sees of an exception object.
void Look(CException* e, std::size_t bytes) {
    Put(msvc6::VtableWord(e));
    Put(framework::VbtableWord(e));
    for (int i = 0; i < static_cast<int>(std::size(kClassDescriptorAddresses)); ++i) {
        const void* const cast = msvc6::DynamicCast<void>(e, ClassDescriptor(0), ClassDescriptor(i));
        Put(cast == nullptr ? 0 : cast == e ? 1 : 2);
    }
    g_record->texts.push_back(msvc6::detail::CStr(&e->message));
    alignas(4) std::uint8_t result[sizeof(String)] = {};
    e->Describe(reinterpret_cast<String*>(result));
    g_record->texts.push_back(msvc6::detail::CStr(reinterpret_cast<String*>(result)));
    msvc6::String_TidyFree(reinterpret_cast<String*>(result), nullptr);
    // The members behind the message, without CHResult's second string.
    const auto* const own = reinterpret_cast<const std::uint8_t*>(e) + sizeof(CException);
    std::uint32_t sum = 0;
    for (std::size_t i = 0; i < bytes; ++i) {
        sum = sum * 31 + own[i];
    }
    Put(sum);
}

std::size_t OwnBytes(const char* typeName) {
    if (std::strstr(typeName, "CStructuredException") != nullptr) {
        return sizeof(CStructuredException) - sizeof(CException);
    }
    if (std::strstr(typeName, "CAssertmentFailed") != nullptr) {
        return 12;
    }
    return std::strstr(typeName, "CHResult") != nullptr || std::strstr(typeName, "CMMException") != nullptr ||
                   std::strstr(typeName, "CMCIException") != nullptr
               ? 4
               : 0;
}

std::size_t g_ownBytes = 0;

// Looks at the thrown object before the handlers do.
int WatchFilter(const EXCEPTION_POINTERS* info) {
    const EXCEPTION_RECORD* const record = info->ExceptionRecord;
    if (record->ExceptionCode != kCxxExceptionCode || record->NumberParameters < 3) {
        Put(record->ExceptionCode);
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const std::uintptr_t imageBase = msvc6::ThrowImageBase(record->ExceptionInformation);
    const msvc6::CatchableTypeArray* const types =
        reinterpret_cast<const msvc6::ThrowInfo*>(record->ExceptionInformation[2])->catchable.At(imageBase);
    auto* const thrown = reinterpret_cast<std::uint8_t*>(record->ExceptionInformation[1]);
    g_ownBytes = OwnBytes(types->types[0].At(imageBase)->type.At(imageBase)->name);
    for (std::int32_t i = 0; i < types->count; ++i) {
        const msvc6::CatchableType& type = *types->types[i].At(imageBase);
        const msvc6::rtti::TypeDescriptor* const descriptor = type.type.At(imageBase);
        g_record->texts.push_back(descriptor->name);
        Put(type.size);
        if (descriptor->name[1] == 'P') {
            const msvc6::CatchMatch match =
                msvc6::MatchPointerCatch(test::ThrownOf(record), descriptor, descriptor->name);
            Put(match.matched ? 1 : 0);
            Put(static_cast<std::uint32_t>(reinterpret_cast<std::uint8_t*>(match.object) -
                                           *reinterpret_cast<std::uint8_t**>(thrown)));
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

template <class F>
F Pick(F original, F ours) {
    return g_originalThrowers ? original : ours;
}

void Throw() {
    const Case& c = *g_case;
    switch (c.thrower) {
        case 0: Pick<LocationThrower>(Original_Win32_ThrowWin32Error, &Win32_ThrowWin32Error)(c.text, c.file, c.line, c.code, c.location); break;
        case 1: Pick<LocationThrower>(Original_Win32_ThrowHResult, &Win32_ThrowHResult)(c.text, c.file, c.line, c.code, c.location); break;
        case 2: Pick<PlaceThrower>(Original_Win32_ThrowTimeout, &Win32_ThrowTimeout)(c.text, c.file, c.line); break;
        case 3: Pick<CodeThrower>(Original_Win32_ThrowMMError, &Win32_ThrowMMError)(c.text, c.file, c.line, c.code); break;
        case 4: Pick<CodeThrower>(Original_Win32_ThrowMCIError, &Win32_ThrowMCIError)(c.text, c.file, c.line, c.code); break;
        case 5: Pick<PlaceThrower>(Original_Win32_ThrowOutOfMemory, &Win32_ThrowOutOfMemory)(c.text, c.file, c.line); break;
        case 6: Pick<PlaceThrower>(Original_Win32_ThrowAssertmentFailed, &Win32_ThrowAssertmentFailed)(c.text, c.file, c.line); break;
        default: {
            ExceptionPointers pointers{&c.record, &c.context};
            Pick(Original_Win32_TranslateStructuredException, &Win32_TranslateStructuredException)(c.code, &pointers);
        }
    }
}

void WatchedThrow() {
    __try {
        Throw();
    } __except (WatchFilter(GetExceptionInformation())) {
    }
}

struct FakeThread {
    const void* vtable;
    std::uint8_t rest[sizeof(framework::CThread)];
};
FakeThread g_thread;

std::uint32_t __fastcall SlotNothing(void*, void*) { return 0; }
std::uint32_t __fastcall SlotMain(void*, void*) {
    WatchedThrow();
    return 0;
}
void __fastcall SlotHandleUnhandled(void*, void*, std::uint32_t kind, void* exception) {
    Put(kind);
    if (exception == nullptr) {
        return;
    }
    auto* const e = static_cast<CException*>(exception);
    Look(e, g_ownBytes);
    if (g_case->thrower != kThrowers - 1) {
        const int before = g_destroyed;
        delete e;  // through vtable slot 0, as the game's handler
        Put(static_cast<std::uint32_t>(g_destroyed - before));
    }
}
const void* const g_vtable[9] = {
    reinterpret_cast<const void*>(&SlotNothing), reinterpret_cast<const void*>(&SlotNothing),
    reinterpret_cast<const void*>(&SlotNothing), reinterpret_cast<const void*>(&SlotNothing),
    reinterpret_cast<const void*>(&SlotNothing), reinterpret_cast<const void*>(&SlotMain),
    reinterpret_cast<const void*>(&SlotNothing), reinterpret_cast<const void*>(&SlotNothing),
    reinterpret_cast<const void*>(&SlotHandleUnhandled),
};

int __cdecl NoReport(const ExceptionPointers*, const char*) { return 0; }
int __cdecl NoAtExit(std::uint32_t) { return 0; }

// ~CObject, the last destructor of every exception.
void __fastcall CountObjectDestroy(framework::CObject* self, void*) {
    ++g_destroyed;
    msvc6::StoreVtableWord(self, vtables::kCObject);
}

std::uint32_t Execute(decltype(&Win32_CThread_Execute) execute) {
    __try {
        return execute(reinterpret_cast<framework::CThread*>(&g_thread), nullptr);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0xE5CA9EDu;
    }
}

Record Run(const Case& c, bool originalThrowers, bool originalExecute, const void* timeoutConstructor = nullptr) {
    Record record;
    g_case = &c;
    g_record = &record;
    g_originalThrowers = originalThrowers;
    g_destroyed = 0;
    std::memset(&g_thread, 0, sizeof(g_thread));
    g_thread.vtable = g_vtable;
    const std::uint8_t guard = g_caughtStructuredGuard;
    g_caughtStructuredGuard = static_cast<std::uint8_t>(guard & ~1u);
    {
        std::vector<std::unique_ptr<test::ScopedJump>> jumps;
        const auto jump = [&](std::uintptr_t address, const void* target) {
            jumps.push_back(std::make_unique<test::ScopedJump>(address, target));
        };
        jump(0x0061b990, reinterpret_cast<const void*>(&NoReport));  // RecordExceptionInfo
        jump(0x0061e812, reinterpret_cast<const void*>(&NoAtExit));
        for (const Replaced& f : ExceptionFunctions()) {
            jump(f.address, originalThrowers ? f.original : f.ours);
        }
        if (timeoutConstructor != nullptr) {
            jump(0x00615120, timeoutConstructor);
        }
        if (originalThrowers) {
            jump(0x00610330, reinterpret_cast<const void*>(&CountObjectDestroy));
        }
        Put(Execute(originalExecute ? Original_Win32_CThread_Execute : &Win32_CThread_Execute));
    }
    if ((g_caughtStructuredGuard & 1) != 0) {
        CStructuredException* const copy = g_caughtStructuredException.get().get();
        Look(copy, sizeof(CStructuredException) - sizeof(CException));
        copy->CStructuredException::~CStructuredException();
    }
    g_caughtStructuredGuard = guard;
    g_record = nullptr;
    g_case = nullptr;
    return record;
}

Case RandomCase(test::Rng& rng, String* location) {
    static const char* const kTexts[] = {nullptr, "", "waiting for the thread", "a text that is longer than thirty-one characters"};
    static const char* const kPlaces[] = {"", "Win32\\Thread.cpp", "somewhere"};
    Case c{};
    c.thrower = rng.Below(kThrowers);
    c.text = kTexts[rng.Below(std::size(kTexts))];
    c.file = rng.Chance(1, 5) ? nullptr : kPlaces[rng.Below(std::size(kPlaces))];
    c.line = static_cast<std::int32_t>(rng.Below(5000));
    // Codes with a system text: without one the original's CHResult::Describe
    // reads an uninitialized pointer (win32_throwers.cpp).
    static const std::uint32_t kCodes[] = {2, 3, 5, 6, 32, 87, 112, 0x80070005, 0x80004005, 0x80070057};
    c.code = kCodes[rng.Below(std::size(kCodes))];
    c.location = location;
    if (c.thrower == 6 && c.text == nullptr) {
        c.text = "x != 0";
    }
    rng.Fill(&c.record, sizeof(c.record));
    rng.Fill(&c.context, sizeof(c.context));
    return c;
}

}  // namespace

S3RE_TEST(ExceptionsThrownAndCaught_MatchOriginal) {
    static const char* const kPlaces[] = {"", "OpenFile", "a location of more than thirty-one characters"};
    bool thrown[kThrowers] = {};
    for (int i = 0; i < 400; ++i) {
        String location{};
        const char* const place = kPlaces[ctx.rng().Below(std::size(kPlaces))];
        msvc6::String_AssignChars(&location, nullptr, place, msvc6::detail::Length(place));
        const Case c = RandomCase(ctx.rng(), &location);
        const Record expected = Run(c, true, true);
        const Record oursOriginalHandlers = Run(c, false, true);
        const Record originalOurHandlers = Run(c, true, false);
        const Record ours = Run(c, false, false);
        msvc6::String_TidyFree(&location, nullptr);
        thrown[c.thrower] |= expected.texts.size() > 3;
        // The count of destructions is only taken of the original's functions
        // (ours call each other directly); it must be 1, and is dropped.
        const auto comparable = [&](Record r, bool counted) {
            if (c.thrower != kThrowers - 1 && r.values.size() >= 2) {
                const std::uint32_t count = r.values[r.values.size() - 2];
                S3RE_EXPECT_EQ(count, counted ? 1u : 0u);
                r.values.erase(r.values.end() - 2);
            }
            return r;
        };
        const Record a = comparable(expected, true);
        bool same = S3RE_EXPECT(a == comparable(oursOriginalHandlers, false));
        same &= S3RE_EXPECT(a == comparable(originalOurHandlers, true));
        same &= S3RE_EXPECT(a == comparable(ours, false));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, thrower %u, code %08x", i, c.thrower, c.code);
            for (const Record* r : {&expected, &oursOriginalHandlers, &originalOurHandlers, &ours}) {
                std::string line;
                for (const std::uint32_t v : r->values) {
                    line += std::to_string(v) + " ";
                }
                for (const std::string& t : r->texts) {
                    line += "|" + t;
                }
                ctx.Fail(__FILE__, __LINE__, "    %.900s", line.c_str());
            }
            return;
        }
    }
    for (const bool t : thrown) {
        S3RE_EXPECT(t);
    }
}

// A CTimeout built by its base class's constructor (another vtable,
// virtual-base table, RTTI and description) is noticed.
S3RE_TEST(ExceptionsThrownAndCaught_ComparisonDetectsWrongImplementation) {
    String location{};
    Case c = RandomCase(ctx.rng(), &location);
    c.thrower = 2;
    c.text = "waiting";
    S3RE_EXPECT(Run(c, false, true) == Run(c, false, true));
    S3RE_EXPECT(!(Run(c, false, true) ==
                  Run(c, false, true, reinterpret_cast<const void*>(&Win32_CRunTimeError_Construct))));
}

// C++ catch clauses and dynamic_cast on our own classes: thrown with the
// compiler's throw, caught by base class, copied by the copy constructor.
S3RE_TEST(ExceptionsThrownAndCaught_OwnClauses) {
    String text{};
    msvc6::String_AssignChars(&text, nullptr, "our own message", 15);
    int caught = 0;
    // (dynamic_cast on these objects is null in the injected build: they carry
    // S3.EXE's vtables, whose RTTI names other classes. The code uses
    // msvc6::DynamicCast with S3.EXE's descriptors.)
    const auto isA = [](const void* object, const msvc6::rtti::TypeDescriptor* target) {
        return msvc6::DynamicCast<void>(object, ClassDescriptor(0), target) != nullptr;
    };
    try {
        throw framework::CRunTimeError(&text);
    } catch (const framework::CProgrammingError&) {
        S3RE_EXPECT(false);
    } catch (CException& e) {
        ++caught;
        S3RE_EXPECT(isA(&e, ClassDescriptor(1)));
        S3RE_EXPECT(!isA(&e, ClassDescriptor(3)));
        S3RE_EXPECT(std::strcmp(msvc6::detail::CStr(&e.message), "our own message") == 0);
    }
    try {
        ExceptionRecord record{};
        ProcessorState context{};
        record.code = EXCEPTION_INT_DIVIDE_BY_ZERO;
        const ExceptionPointers pointers{&record, &context};
        test::ScopedJump report(0x0061b990, reinterpret_cast<const void*>(&NoReport));
        const CStructuredException first(EXCEPTION_INT_DIVIDE_BY_ZERO, &pointers);
        throw first;
    } catch (const framework::CRunTimeError& e) {
        ++caught;
        if (S3RE_EXPECT(isA(&e, ClassDescriptor(9)))) {
            const auto* const structured = static_cast<const CStructuredException*>(&e);
            S3RE_EXPECT_EQ(structured->code, static_cast<std::uint32_t>(EXCEPTION_INT_DIVIDE_BY_ZERO));
            S3RE_EXPECT_EQ(structured->record.code, static_cast<std::uint32_t>(EXCEPTION_INT_DIVIDE_BY_ZERO));
            S3RE_EXPECT(std::strcmp(msvc6::detail::CStr(&structured->message), texts::kCouldNotBeSpecified.c_str()) == 0);
        }
    }
    S3RE_EXPECT_EQ(caught, 2);
    msvc6::String_TidyFree(&text, nullptr);
}

}  // namespace s3re::game

// Runs parts of the direct build that depend on the platform's runtime and
// prints what they do: exceptions (thrown, matched, rethrown, unwound,
// translated from Windows exceptions, reported by a thread), RTTI, number
// formatting and conversion, setjmp and PNG decoding. tools/runtime_check.py
// builds it from the 32-bit and from the 64-bit objects of s3re.exe and
// compares the two outputs: the 32-bit ones are checked against the original.
//
// So nothing printed here may depend on the size of a pointer or on an
// address.

#include "game/call.h"
#include "game/class_types.h"
#include "game/framework/exceptions.h"
#include "game/framework/structured_exception.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/net/lobby_frames.h"
#include "game/tables.h"
#include "game/ui/controls_layout.h"
#include "game/vtables.h"
#include "host/our_data.h"
#include "msvc6/catch_match.h"
#include "msvc6/crt_eh_vector.h"
#include "msvc6/crt_thread_data.h"
#include "msvc6/dynamic_cast.h"
#include "msvc6/exception.h"
#include "msvc6/leftover_register.h"
#include "msvc6/string.h"
#include "msvc6/throw.h"
#include "thirdparty/paintlib_layout.h"

#include <windows.h>

#include <cfloat>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

namespace s3re::msvc6 {
std::int32_t __cdecl Crt_vsprintf(char* buffer, const char* format, va_list args);
std::int32_t __cdecl Crt_sprintf(char* buffer, const char* format, ...);
std::int32_t __cdecl Crt_sscanf(const char* text, const char* format, ...);
std::uint64_t __stdcall Crt_alldiv(std::uint64_t a, std::uint64_t b);
std::uint64_t __stdcall Crt_allmul(std::uint64_t a, std::uint64_t b);
std::uint64_t __stdcall Crt_aulldiv(std::uint64_t a, std::uint64_t b);
std::uint64_t __stdcall Crt_aullrem(std::uint64_t a, std::uint64_t b);
double __cdecl Crt_frnd(double value);
void __cdecl HostFpInit();
}  // namespace s3re::msvc6

namespace {

using namespace s3re;
using namespace s3re::game;
using framework::CException;
using framework::CStructuredException;
using framework::CThread;
using msvc6::String;

int g_indent = 0;

void Say(const char* format, ...) {
    va_list args;
    va_start(args, format);
    std::printf("%*s", g_indent * 2, "");
    std::vprintf(format, args);
    std::printf("\n");
    std::fflush(stdout);
    va_end(args);
}

struct Section {
    explicit Section(const char* name) {
        Say("== %s", name);
        ++g_indent;
    }
    ~Section() { --g_indent; }
};

// Says when it goes: a C++ object in a frame an exception passes.
struct Object {
    const char* name;
    explicit Object(const char* n) : name(n) { Say("%s made", name); }
    ~Object() { Say("%s destroyed", name); }
};

std::string TextOf(const String& s) { return s.ptr != nullptr ? std::string(s.ptr, s.len) : std::string(); }

String* Text(const char* text) {
    auto* s = new String;
    std::memset(static_cast<void*>(s), 0, sizeof(*s));
    s->AssignChars(text, static_cast<std::uint32_t>(std::strlen(text)));
    return s;
}

std::string Describe(CException* e) {
    String result{};
    e->Describe(&result);
    return TextOf(result);
}

// --- pointer exceptions and the clauses that take them -----------------------

struct Clause {
    const char* name;
    const msvc6::rtti::TypeDescriptor* type;
    const char* decorated;
};

std::vector<Clause> Clauses() {
    using namespace type_descriptor;
    return {
        {"CTimeout*", kCTimeoutPointer, ".PAVCTimeout@Win32@@"},
        {"CAppNotActiveException*", kCAppNotActiveExceptionPointer, ".PAVCAppNotActiveException@DirectX@@"},
        {"CHResult*", kCHResultPointer, ".PAVCHResult@Win32@@"},
        {"CFileNotFound*", kCFileNotFoundPointer, ".PAVCFileNotFound@Win32@@"},
        {"CDirectSoundException*", kCDirectSoundExceptionPointer, ".PAVCDirectSoundException@DirectX@@"},
        {"CDirectDrawException*", kCDirectDrawExceptionPointer, ".PAVCDirectDrawException@DirectX@@"},
        {"CException*", kCWin32ExceptionPointer, ".PAVCException@Win32@@"},
        {"CDirectInputException*", kCDirectInputExceptionPointer, ".PAVCDirectInputException@DirectX@@"},
        {"CDirectPlayException*", kCDirectPlayExceptionPointer, ".PAVCDirectPlayException@DirectX@@"},
        {"CMCIException*", kCMCIExceptionPointer, ".PAVCMCIException@Win32@@"},
        {"CSocketError*", kCSocketErrorPointer, ".PAVCSocketError@Lobby@@"},
    };
}

int Filter(const EXCEPTION_POINTERS* info, const Clause& clause, msvc6::CatchMatch* match) {
    if (info->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION) {
        return EXCEPTION_CONTINUE_SEARCH;  // (a mistake in the thrower)
    }
    *match = msvc6::MatchPointerCatch(info->ExceptionRecord, clause.type, clause.decorated);
    return EXCEPTION_EXECUTE_HANDLER;
}

using Thrower = void (*)(CException** made);

bool Catches(Thrower thrower, const Clause& clause, CException** made, msvc6::CatchMatch* match) {
    __try {
        thrower(made);
    } __except (Filter(GetExceptionInformation(), clause, match)) {
        return match->matched;
    }
    return false;
}

template <class T>
void Throw(T* exception, CException** made, const msvc6::ThrowInfo* info) {
    *made = exception;
    msvc6::ThrowObject(&exception, info);
}

struct ThrowCase {
    const char* name;
    Thrower thrower;
};

void ThrowTimeout(CException** made) { Throw(new framework::CTimeout(Text("late")), made, throw_info::kCTimeoutPointer); }
void ThrowNotActive(CException** made) {
    Throw(new framework::CAppNotActiveException(Text("inactive")), made, throw_info::kAppNotActiveException);
}
void ThrowHResult(CException** made) {
    Throw(new framework::CHResult(Text("failed"), 0x80070005u, Text("here")), made, throw_info::kCHResultPointer);
}
void ThrowFileNotFound(CException** made) {
    Throw(new framework::CFileNotFound("missing.map"), made, throw_info::kCFileNotFoundPointer);
}
void ThrowMci(CException** made) {
    Throw(new framework::CMCIException(Text("no disc"), 263), made, throw_info::kCMCIExceptionPointer);
}
void ThrowMm(CException** made) {
    Throw(new framework::CMMException(Text("timer"), 97), made, throw_info::kCMMExceptionPointer);
}
void ThrowMemory(CException** made) { Throw(new framework::COutOfMemory(Text("lpThing")), made, throw_info::kCOutOfMemory); }
void ThrowAssert(CException** made) {
    Throw(new framework::CAssertmentFailed("a == b", "File.cpp", 12), made, throw_info::kCAssertmentFailed);
}
void ThrowBase(CException** made) {
    Throw<CException>(new framework::CTimeout(Text("as base")), made, throw_info::kCExceptionPointer);
}

const ThrowCase kPointerThrows[] = {
    {"CTimeout", &ThrowTimeout},       {"CAppNotActiveException", &ThrowNotActive}, {"CHResult", &ThrowHResult},
    {"CFileNotFound", &ThrowFileNotFound}, {"CMCIException", &ThrowMci},             {"CMMException", &ThrowMm},
    {"COutOfMemory", &ThrowMemory},    {"CAssertmentFailed", &ThrowAssert},         {"a CTimeout as CException", &ThrowBase},
};

void CheckPointerCatches() {
    Section section("pointer exceptions and the catch clauses that take them");
    for (const ThrowCase& thrown : kPointerThrows) {
        std::string taken;
        for (const Clause& clause : Clauses()) {
            CException* made = nullptr;
            msvc6::CatchMatch match;
            if (Catches(thrown.thrower, clause, &made, &match)) {
                taken += std::string(" ") + clause.name;
                taken += match.object == made ? "" : "(other object!)";
            }
            if (std::strcmp(clause.name, "CException*") == 0) {
                Say("%s: \"%s\"", thrown.name, Describe(made).c_str());
            }
            msvc6::DeleteCaughtException(made);
        }
        Say("%s: caught by%s", thrown.name, taken.c_str());
    }
}

// --- the same exceptions with real C++ catch clauses ---------------------------

void CheckCppCatches() {
    Section section("the same exceptions in C++ catch clauses");
    for (const ThrowCase& thrown : kPointerThrows) {
        CException* made = nullptr;
        try {
            Object frame("frame object");
            thrown.thrower(&made);
        } catch (framework::CHResult* e) {
            Say("%s: catch (CHResult*) code %08x same %d", thrown.name, e->code, e == made);
        } catch (framework::CRunTimeError* e) {
            Say("%s: catch (CRunTimeError*) same %d", thrown.name, e == made);
        } catch (framework::CObject* e) {
            Say("%s: catch (CObject*) same %d", thrown.name, e == static_cast<framework::CObject*>(made));
        } catch (...) {
            Say("%s: catch (...)", thrown.name);
        }
        msvc6::DeleteCaughtException(made);
    }
    CException* made = nullptr;
    try {
        ThrowTimeout(&made);
    } catch (void* object) {
        Say("catch (void*): same %d", object == made);
    }
}

// --- order of unwinding, cleanup and rethrow -----------------------------------------

void InnermostWithFinally() {
    __try {
        CException* made = nullptr;
        ThrowHResult(&made);
    } __finally {
        Say("inner __finally, abnormal %d", AbnormalTermination() != 0);
    }
}
void MiddleWithObject() {
    Object object("middle object");
    InnermostWithFinally();
}

void FaultWithCleanup() {
    msvc6::CatchAllCleanUpRethrow([] { *static_cast<volatile int*>(nullptr) = 1; },
                                  [] { Say("cleanup after an access violation"); });
}
void RethrowAccessViolation() {
    __try {
        FaultWithCleanup();
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        Say("the access violation again");
    }
}

void CheckRethrow() {
    Section section("catch (...) { cleanup; throw; }");
    try {
        Object outer("outer object");
        msvc6::CatchAllCleanUpRethrow(
            [] {
                msvc6::CatchAllCleanUpRethrow([] { MiddleWithObject(); }, [] { Say("first cleanup"); });
            },
            [] { Say("second cleanup"); });
    } catch (framework::CHResult* e) {
        Say("caught again: code %08x \"%s\"", e->code, Describe(e).c_str());
        msvc6::DeleteCaughtException(e);
    }
    try {
        msvc6::CatchAllCleanUpRethrow([] { throw 7u; }, [] { Say("cleanup after an unsigned int"); });
    } catch (unsigned int value) {
        Say("the unsigned int again: %u", value);
    }
    RethrowAccessViolation();
}

void __fastcall SayDestroyed(char* name, void*) { Say("cleanup of %s", name); }

void CheckCleanups() {
    Section section("the lobby's cleanup stack");
    try {
        lobby_frames::Cleanups cleanups;
        std::uint32_t flag = 0;
        static char a[] = "a", b[] = "b (its flag is clear)", c[] = "c";
        lobby_frames::Guarded(cleanups, [&] {
            cleanups.Push(&SayDestroyed, a);
            cleanups.PushIf(&SayDestroyed, b, &flag);
            cleanups.Push(&SayDestroyed, c);
            Object object("body object");
            lobby_frames::AssertFailed({"Lobby.cpp", {lobby_frames::Make::TidyThenTemps}, "i < length",
                                        {lobby_frames::Make::DefaultThenTemps},
                                        S3RE_CALL(lobby_frames::kThrowDataError, Lobby_ThrowDataError), 99});
        });
    } catch (CException* e) {
        Say("the failed assertion: \"%s\"", Describe(e).c_str());
        msvc6::DeleteCaughtException(e);
    }
}

// --- arrays of objects --------------------------------------------------------------

int g_elementsLeft = 0;
void __fastcall MakeElement(std::uint32_t* element) {
    if (g_elementsLeft-- == 0) {
        throw 3u;
    }
    *element = 1;
    Say("element made");
}
void __fastcall DestroyElement(std::uint32_t* element) { Say("element destroyed (%u)", *element); }

void CheckArrays() {
    Section section("eh vector iterators");
    std::uint32_t elements[4] = {};
    const auto make = reinterpret_cast<msvc6::EhElementFn>(&MakeElement);
    const auto destroy = reinterpret_cast<msvc6::EhElementFn>(&DestroyElement);
    g_elementsLeft = 4;
    msvc6::EhVector_Construct(reinterpret_cast<char*>(elements), sizeof(elements[0]), 4, make, destroy);
    msvc6::EhVector_Destroy(reinterpret_cast<char*>(elements), sizeof(elements[0]), 4, destroy);
    g_elementsLeft = 2;
    try {
        msvc6::EhVector_Construct(reinterpret_cast<char*>(elements), sizeof(elements[0]), 4, make, destroy);
    } catch (unsigned int value) {
        Say("the third constructor threw %u", value);
    }
}

// --- a thread's Execute -----------------------------------------------------------------

enum class Fault { None, Pointer, PointerInStart, PointerInExit, AccessViolation, Divide, Logic, Unsigned, Int, Structured };

int g_zero = 0;

void Fail(Fault fault) {
    CException* made = nullptr;
    switch (fault) {
    case Fault::Pointer:
    case Fault::PointerInStart:
    case Fault::PointerInExit: ThrowFileNotFound(&made); break;
    case Fault::AccessViolation: *static_cast<volatile int*>(nullptr) = 1; break;
    case Fault::Divide: g_zero = 5 / g_zero; break;
    case Fault::Logic: {
        const String* const text = Text("invalid position");
        msvc6::OutOfRange error(*text);
        error.Doraise();
    }
    case Fault::Unsigned: throw 4u;
    case Fault::Int: throw 4;
    default: break;
    }
}

void FailWithFinally(Fault fault) {
    __try {
        Fail(fault);
    } __finally {
        Say("__finally in Main, abnormal %d", AbnormalTermination() != 0);
    }
}

struct TestThread : CThread {
    explicit TestThread(Fault f) : CThread(0, 0), fault(f) {}
    void OnStart() override {
        CThread::OnStart();  // (sets the translator)
        Say("OnStart, state %x", state);
        if (fault == Fault::PointerInStart) {
            Fail(fault);
        }
    }
    std::uint32_t Main() override {
        Object object("object in Main");
        Say("Main, state %x", state);
        if (fault != Fault::PointerInStart && fault != Fault::PointerInExit) {
            FailWithFinally(fault);
        }
        return 17;
    }
    void OnExit() override {
        Say("OnExit, state %x", state);
        if (fault == Fault::PointerInExit) {
            Fail(fault);
        }
    }
    void HandleUnhandledException(std::uint32_t kind, void* exception) override {
        Say("HandleUnhandledException kind %u, exception %d, state %x", kind, exception != nullptr, state);
        if (kind == 0) {
            auto* const e = static_cast<CException*>(exception);
            Say("  \"%s\"", Describe(e).c_str());
            msvc6::DeleteCaughtException(e);
        } else if (kind == 1) {
            auto* const e = static_cast<CStructuredException*>(exception);
            Say("  code %08x, record %08x, the kept copy %d, context %d", e->code,
                static_cast<unsigned>(e->record.ExceptionCode), exception == &g_caughtStructuredException,
                e->context.ContextFlags != 0);
            Say("  message \"%s\"", TextOf(e->message).c_str());
        }
    }
    Fault fault;
};

DWORD WINAPI RunThreads(void*) {
    static const struct {
        const char* name;
        Fault fault;
    } kFaults[] = {
        {"nothing", Fault::None},
        {"a CFileNotFound* in Main", Fault::Pointer},
        {"a CFileNotFound* in OnStart", Fault::PointerInStart},
        {"a CFileNotFound* in OnExit", Fault::PointerInExit},
        {"an access violation", Fault::AccessViolation},
        {"a division by zero (the first copy is kept)", Fault::Divide},
        {"a std::out_of_range", Fault::Logic},
        {"an unsigned int", Fault::Unsigned},
        {"an int", Fault::Int},
    };
    for (const auto& f : kFaults) {
        Section section(f.name);
        TestThread thread(f.fault);
        const std::uint32_t code = thread.Execute();
        Say("exit code %d, state %x", static_cast<int>(code), thread.state);
    }
    return 0;
}

void CheckThreads() {
    Section section("Win32::CThread::Execute");
    const HANDLE thread = CreateThread(nullptr, 0, &RunThreads, nullptr, 0, nullptr);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
}

// --- RTTI ------------------------------------------------------------------------------------

struct TestMessagedThread : framework::CMessagedThread {
    TestMessagedThread() : CThread(0, 0), CMessageQueue(nullptr), CMessagedThread(0, 0) {}
};

void CheckRtti() {
    Section section("dynamic_cast");
    TestThread plain(Fault::None);
    auto* const messaged = new TestMessagedThread;
    CThread* const threads[] = {&plain, messaged, nullptr};
    for (CThread* thread : threads) {
        auto* const cast = msvc6::DynamicCast<framework::CMessagedThread>(thread, type_descriptor::kCThread,
                                                                          type_descriptor::kCMessagedThread);
        Say("a CThread* to CMessagedThread*: %s", cast == nullptr      ? "null"
                                                  : cast == messaged ? "the object"
                                                                     : "wrong");
    }
}

// --- numbers -----------------------------------------------------------------------------------

template <class T>
std::string Format(const char* format, T value) {
    char buffer[1024];
    const int count = msvc6::Crt_sprintf(buffer, format, value);
    return std::string(buffer) + " (" + std::to_string(count) + ")";
}

void CheckNumbers() {
    Section section("numbers");
    const double inf = std::numeric_limits<double>::infinity();
    const double values[] = {0.0,     -0.0,   1.0,       -1.5,    0.1,      2.5,       3.5,   1e10,  123456.789, 1e-5,
                             9.9995,  0.05,   999999.5,  1e15,    1e16,     1.7976931348623157e308,  2.2250738585072014e-308,
                             5e-324,  1e-310, 0.5,       1e22,    1.0 / 3,  -2147483648.0, 2147483647.5, 4294967296.0,
                             9.2233720368547758e18, 1e19, inf,     -inf,     std::nan("")};
    for (const double v : values) {
        std::string line;
        for (const char* format : {"%f", "%.0f", "%.3f", "%12.4e", "%g", "%G", "%-12.2f|", "%+08.1f", "%#.0f", "%.17g"}) {
            line += Format(format, v) + " ";
        }
        Say("%s", line.c_str());
        Say("  to int %d, to int64 %lld, frnd %a", static_cast<int>(v), static_cast<long long>(v),
            std::isfinite(v) ? msvc6::Crt_frnd(v) : 0.0);
    }
    for (const int v : {0, 1, -1, 2147483647, -2147483647 - 1, 305419896}) {
        std::string line;
        for (const char* format : {"%d", "%5d", "%-7d|", "%07d", "%+d", "%u", "%x", "%#X", "%o", "%c", "%.3d", "%hd"}) {
            line += Format(format, v) + " ";
        }
        Say("%s", line.c_str());
    }
    Say("%s %s", Format("%I64d", -5000000000ll).c_str(), Format("%I64x", 0x123456789abcdefll).c_str());
    Say("%s %s %s", Format("%s", "text").c_str(), Format("%.2s", "text").c_str(), Format("%8s", "text").c_str());
    char mixed[256];
    msvc6::Crt_sprintf(mixed, "%s %d %f %c %I64d %*d %.*f %s %x", "a", 1, 2.5, 'c', 1ll << 40, 6, 42, 2, 3.14159, "z", 255);
    Say("%s", mixed);
    for (const char* text : {"1.5", "-0.1", "1e400", "1e-400", "123456789012345678901234567890", ".5e-3", "abc", "0.30000000000000004",
                             "4.9e-324", "1.7976931348623159e308"}) {
        double d = -1;
        float f = -1;
        const int a = msvc6::Crt_sscanf(text, "%lf", &d);
        const int b = msvc6::Crt_sscanf(text, "%f", &f);
        Say("\"%s\": %d %a, %d %a", text, a, d, b, static_cast<double>(f));
    }
    int number = 0;
    unsigned hex = 0;
    char word[32] = "";
    short small = 0;
    const int read = msvc6::Crt_sscanf("12 ff hello -7", "%d %x %s %hd", &number, &hex, word, &small);
    Say("sscanf: %d: %d %x %s %d", read, number, hex, word, small);
    const std::uint64_t longs[] = {0, 1, ~0ull, 0x8000000000000000ull, 0x7fffffffffffffffull, 1000000007ull, 0x100000000ull};
    for (const std::uint64_t a : longs) {
        std::string line;
        for (const std::uint64_t b : longs) {
            char part[160];
            if (b == 0 || (a == 0x8000000000000000ull && b == ~0ull)) {
                std::snprintf(part, sizeof(part), "%llx ", msvc6::Crt_allmul(a, b));
            } else {
                std::snprintf(part, sizeof(part), "%llx/%llx/%llx/%llx ", msvc6::Crt_allmul(a, b), msvc6::Crt_alldiv(a, b),
                              msvc6::Crt_aulldiv(a, b), msvc6::Crt_aullrem(a, b));
            }
            line += part;
        }
        Say("%s", line.c_str());
    }
}

// --- pictures ----------------------------------------------------------------------------------

struct QuietPngDecoder : thirdparty::CPNGDecoder {};

void DecodePicture(const char* file, int bpp) {
    thirdparty::CAnyBmp bitmap;
    QuietPngDecoder decoder;
    const char* const name = std::strrchr(file, '/') != nullptr ? std::strrchr(file, '/') + 1 : file;
    try {
        decoder.MakeBmpFromFile(file, &bitmap, bpp);
    } catch (thirdparty::CTextException& e) {
        Say("%s as %d: CTextException %d", name, bpp, e.GetCode());
        return;
    }
    std::uint32_t sum = 2166136261u;
    const std::uint32_t rowBytes = static_cast<std::uint32_t>(bitmap.width) * bitmap.bpp / 8;
    for (int y = 0; y < bitmap.height; ++y) {
        for (std::uint32_t x = 0; x < rowBytes; ++x) {
            sum = (sum ^ bitmap.lines[y][x]) * 16777619u;
        }
    }
    if (bitmap.bpp == 8) {
        for (int k = 0; k < 256 * 4; ++k) {
            sum = (sum ^ bitmap.palette[k]) * 16777619u;
        }
    }
    Say("%s as %d: %dx%d, %d bits, alpha %u, %08x", name, bpp, bitmap.width, bitmap.height, bitmap.bpp, bitmap.alpha, sum);
}

void CheckPictures(int count, char** files) {
    Section section("PNG files");
    for (int k = 0; k < count; ++k) {
        for (const int bpp : {0, 32}) {
            DecodePicture(files[k], bpp);
        }
    }
}

// --- the game's constants --------------------------------------------------------------------------

// The C runtime's tables out of the user's S3.EXE (the host does this from
// its data file): plain numbers, the same bytes in both builds.
bool FillConstant(const std::vector<std::uint8_t>& image, std::uintptr_t address, void* to, std::size_t bytes) {
    const auto* const dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image.data());
    const auto* const nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(image.data() + dos->e_lfanew);
    const IMAGE_SECTION_HEADER* section = IMAGE_FIRST_SECTION(nt);
    const std::uintptr_t rva = address - nt->OptionalHeader.ImageBase;
    for (int k = 0; k < nt->FileHeader.NumberOfSections; ++k, ++section) {
        if (rva >= section->VirtualAddress && rva + bytes <= section->VirtualAddress + section->SizeOfRawData) {
            std::memcpy(to, image.data() + section->PointerToRawData + (rva - section->VirtualAddress), bytes);
            return true;
        }
        if (rva >= section->VirtualAddress && rva + bytes <= section->VirtualAddress + section->Misc.VirtualSize) {
            return true;  // (zero at the start)
        }
    }
    return false;
}

template <class T>
void Fill(const std::vector<std::uint8_t>& image, const T& constant) {
    void* const to = reinterpret_cast<void*>(constant.address());
    if (!FillConstant(image, constant.original(), to, sizeof(constant.get()))) {
        Say("no data at %08x", static_cast<unsigned>(constant.original()));
    }
}

void FillConstants(const char* gameProgram) {
    std::vector<std::uint8_t> image;
    if (FILE* file = std::fopen(gameProgram, "rb")) {
        std::uint8_t block[65536];
        while (const std::size_t got = std::fread(block, 1, sizeof(block), file)) {
            image.insert(image.end(), block, block + got);
        }
        std::fclose(file);
    }
    if (image.empty()) {
        std::printf("cannot read %s\n", gameProgram);
        std::exit(2);
    }
#define S3RE_FILL(name) Fill(image, name);
    S3RE_FILL_CONSTANTS  // (tools/runtime_check.py)
#undef S3RE_FILL
    g_crtDecimalPoint.get() = '.';
    g_crtNullString.get() = "(null)";
    g_pctype.get() = &g_crtCtypeC[1];
}

// A crash: where, as an offset in the program (tools/runtime_check.py looks
// it up in the map).
LONG WINAPI SayCrash(EXCEPTION_POINTERS* info) {
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleA(nullptr));
    std::printf("crash %08lx", info->ExceptionRecord->ExceptionCode);
    void* frames[24];
    const int count = CaptureStackBackTrace(0, 24, frames, nullptr);
    std::printf(" at %llx, called from",
                static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(info->ExceptionRecord->ExceptionAddress) - base));
    for (int k = 0; k < count; ++k) {
        std::printf(" %llx", static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(frames[k]) - base));
    }
    std::printf("\n");
    std::fflush(stdout);
    return EXCEPTION_EXECUTE_HANDLER;
}

// (Before the other files' static objects.)
#pragma warning(suppress : 4073)
#pragma init_seg(lib)
const auto g_previousFilter = SetUnhandledExceptionFilter(&SayCrash);

}  // namespace

int main(int argc, char** argv) {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (argc < 2) {
        std::printf("runtime_check <S3.EXE> [PNG files]\n");
        return 2;
    }
    FillConstants(argv[1]);
    s3re::host::FillGameImports();
    s3re::msvc6::HostFpInit();
    CheckPointerCatches();
    CheckCppCatches();
    CheckRethrow();
    CheckCleanups();
    CheckArrays();
    CheckThreads();
    CheckRtti();
    CheckNumbers();
    CheckPictures(argc - 2, argv + 2);
    std::printf("done\n");
    return 0;
}

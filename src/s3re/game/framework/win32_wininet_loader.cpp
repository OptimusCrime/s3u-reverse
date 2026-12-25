// Win32::priv::CWininetLoader::CWininetLoader (0x006182c0; RTTI base of
// Win32::CInternetHandle at +4; Win32\Registry.cpp's unit, wip/console-r13):
// thiscall () -> this. Loads wininet.dll once per process: unless
// g_wininetLoadTried (0x7e9218) is set, it sets it, LoadLibraryA
// ("wininet.dll") (a null module: DebugLog "WININET: DLL not found" and
// g_wininetLoadFailed (0x7e9219) = 1); then, each only while the failed
// flag is clear, GetProcAddress of InternetCloseHandle, InternetSetStatus-
// Callback, InternetOpenA, InternetConnectA, InternetGetLastResponseInfoA
// and FtpGetFileA into their globals (0x7e921c, 0x7e9208, 0x7e920c,
// 0x7e9214, 0x7e9204, 0x7e9210). A null address logs "WININET: <name> not
// found" and sets the failed flag, which ends the loading. Quirk kept:
// InternetCloseHandle's address is not checked (the original tests the
// address of its own wrapper 0x6183f0, which is never null, so its "not
// found" message 0x7a4da8 is dead). Called by CInternetHandle's
// constructor (0x618510).

#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "system/program.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/framework/win32_internet_layout.h"

#include <cstdint>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

// One entry point: its name, the global it goes into, the "not found" message.
struct WininetEntry {
    GameText name;
    void*& (*target)();  // the global it goes into
    GameText missing;    // unused for InternetCloseHandle (not checked)
    bool checked;
};

void*& CloseHandleSlot() { return g_wininetInternetCloseHandle.get(); }
void*& SetStatusCallbackSlot() { return g_wininetInternetSetStatusCallback.get(); }
void*& OpenSlot() { return g_wininetInternetOpenA.get(); }
void*& ConnectSlot() { return g_wininetInternetConnectA.get(); }
void*& LastResponseInfoSlot() { return g_wininetInternetGetLastResponseInfoA.get(); }
void*& FtpGetFileSlot() { return g_wininetFtpGetFileA.get(); }

const WininetEntry kEntries[] = {
    {texts::kInternetCloseHandle, &CloseHandleSlot, texts::kInternetCloseHandle, false},
    {texts::kInternetSetStatusCallback, &SetStatusCallbackSlot, texts::kInternetSetStatusCallbackNotFound, true},
    {texts::kInternetOpenA, &OpenSlot, texts::kInternetOpenANotFound, true},
    {texts::kInternetConnectA, &ConnectSlot, texts::kInternetConnectANotFound, true},
    {texts::kInternetGetLastResponseInfoA, &LastResponseInfoSlot, texts::kInternetGetLastResponseInfoANotFound,
     true},
    {texts::kFtpGetFileA, &FtpGetFileSlot, texts::kFtpGetFileANotFound, true},
};

void MarkFailed(const GameText& message) {
    GameDebugLog(message);
    g_wininetLoadFailed.get() = 1;
}

}  // namespace

// Purpose: Loads wininet.dll and its functions the first time an Internet
// handle is made (for the lobby's Internet code); logs what is missing.
framework::CWininetLoader* __fastcall Win32_CWininetLoader_Construct(framework::CWininetLoader* self, void*) {
    if (g_wininetLoadTried.get() != 0) {
        return self;
    }
    g_wininetLoadTried.get() = 1;
    void* module = OpenLibrary(texts::kWininetDll.c_str());
    if (module == nullptr) {
        MarkFailed(texts::kWininetDllNotFound);
        return self;
    }
    for (const WininetEntry& entry : kEntries) {
        if (g_wininetLoadFailed.get() != 0) {
            return self;
        }
        void* address = FunctionInLibrary(module, entry.name.c_str());
        entry.target() = address;
        if (address == nullptr && entry.checked) {
            MarkFailed(entry.missing);
            return self;
        }
    }
    return self;
}

using ConstructFn = decltype(&Win32_CWininetLoader_Construct);
S3RE_HOOK(0x006182c0, Win32_CWininetLoader_Construct, ConstructFn, Original_Win32_CWininetLoader_Construct,
          Win32_CWininetLoader_Construct);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: LoadLibraryA and GetProcAddress replaced in S3.EXE's import table by
// recording fakes (the module and each address null in some cases, by the
// case and the call's index); the two flags and the six globals start random
// (the flags mostly clear) and are restored afterwards. Compared: EAX, the
// calls (names by contents), the DebugLog calls and the eight globals.
// ---------------------------------------------------------------------------

namespace {

std::vector<std::string>* g_wininetLog = nullptr;
std::uint32_t g_wininetCase = 0;
std::uint32_t g_wininetCalls = 0;

std::uint32_t CallHash() {
    std::uint32_t h = g_wininetCase ^ (++g_wininetCalls * 0x9E3779B9u);
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    return h ^ (h >> 15);
}

void* __stdcall FakeLoadLibraryA(const char* name) {
    g_wininetLog->push_back(std::string("LoadLibraryA ") + name);
    return CallHash() % 6 == 0 ? nullptr : reinterpret_cast<void*>(0x10000000u + (g_wininetCase & 0xff0000u));
}

void* __stdcall FakeGetProcAddress(void* module, const char* name) {
    g_wininetLog->push_back("GetProcAddress " + std::to_string(reinterpret_cast<std::uintptr_t>(module)) + " " + name);
    const std::uint32_t h = CallHash();
    return h % 9 == 0 ? nullptr : reinterpret_cast<void*>(static_cast<std::uintptr_t>(h | 1));
}

struct LoaderState {
    std::uint8_t tried;
    std::uint8_t failed;
    void* entries[6];
    bool operator==(const LoaderState& o) const {
        if (tried != o.tried || failed != o.failed) {
            return false;
        }
        for (int i = 0; i < 6; ++i) {
            if (entries[i] != o.entries[i]) {
                return false;
            }
        }
        return true;
    }
};

LoaderState ReadState() {
    LoaderState state{g_wininetLoadTried.get(), g_wininetLoadFailed.get(), {}};
    for (int i = 0; i < 6; ++i) {
        state.entries[i] = kEntries[i].target();
    }
    return state;
}

void WriteState(const LoaderState& state) {
    g_wininetLoadTried.get() = state.tried;
    g_wininetLoadFailed.get() = state.failed;
    for (int i = 0; i < 6; ++i) {
        kEntries[i].target() = state.entries[i];
    }
}

struct LoaderRun {
    std::uint32_t eax;
    std::vector<std::string> log;
    std::vector<DebugLogCall> debugLog;
    LoaderState after;
};

LoaderRun RunLoader(ConstructFn fn, const LoaderState& start, std::uint32_t object) {
    LoaderRun run{};
    WriteState(start);
    g_wininetLog = &run.log;
    g_wininetCalls = 0;
    {
        DebugLogRecorder recorder;
        run.eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(fn(test::AnyPointer(object), nullptr)));
        run.debugLog = recorder.Take();
    }
    g_wininetLog = nullptr;
    run.after = ReadState();
    return run;
}

int CompareLoader(test::Context& ctx, ConstructFn candidate, int cases) {
    const LoaderState saved = ReadState();
    LoadLibraryAImport fakeLoad = &FakeLoadLibraryA;
    GetProcAddressImport fakeGet = &FakeGetProcAddress;
    test::PatchBytes(g_importLoadLibraryA.address(), &fakeLoad, 4);
    test::PatchBytes(g_importGetProcAddress.address(), &fakeGet, 4);
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        LoaderState start{};
        start.tried = static_cast<std::uint8_t>(ctx.rng().Chance(1, 6) ? 1 + ctx.rng().Below(255) : 0);
        start.failed = static_cast<std::uint8_t>(ctx.rng().Chance(1, 6) ? 1 + ctx.rng().Below(255) : 0);
        for (void*& entry : start.entries) {
            entry = reinterpret_cast<void*>(static_cast<std::uintptr_t>(ctx.rng().Next32()));
        }
        g_wininetCase = ctx.rng().Next32();
        const std::uint32_t object = ctx.rng().Next32();
        const LoaderRun expected = RunLoader(Original_Win32_CWininetLoader_Construct, start, object);
        const LoaderRun actual = RunLoader(candidate, start, object);
        if (!S3RE_EXPECT_EQ(expected.eax, actual.eax) || !S3RE_EXPECT(expected.log == actual.log) ||
            !S3RE_EXPECT(expected.debugLog == actual.debugLog) || !S3RE_EXPECT(expected.after == actual.after)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            ++failures;
        }
    }
    test::UnpatchBytes(g_importGetProcAddress.address());
    test::UnpatchBytes(g_importLoadLibraryA.address());
    WriteState(saved);
    return failures;
}

// Wrong: checks InternetCloseHandle's address too.
framework::CWininetLoader* __fastcall WrongLoader(framework::CWininetLoader* self, void* edx) {
    Win32_CWininetLoader_Construct(self, edx);
    if (g_wininetInternetCloseHandle.get() == nullptr && g_wininetLoadFailed.get() == 0) {
        g_wininetLoadFailed.get() = 1;
    }
    return self;
}

}  // namespace

S3RE_TEST(WininetLoader_MatchOriginal) {
    CompareLoader(ctx, &Win32_CWininetLoader_Construct, 3000);
}

S3RE_TEST(WininetLoader_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareLoader(probe, &WrongLoader, 3000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

#include "test/difftest.h"

#include "crash_log.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "log.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/scene.h"

#include <windows.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace s3re::test {

std::uintptr_t ReturningZero(std::uintptr_t function, std::size_t stackBytes, bool callerCleans) {
    static std::map<std::uintptr_t, std::uintptr_t> made;
    static std::uint8_t* code = nullptr;
    static std::size_t left = 0;
    if (function == 0) {
        return 0;
    }
    std::uintptr_t& thunk = made[function];
    if (thunk != 0) {
        return thunk;
    }
    std::vector<std::uint8_t> bytes;
    const auto put32 = [&bytes](std::uint32_t value) {
        for (int i = 0; i < 4; ++i) {
            bytes.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
        }
    };
    // The stack arguments again, last one first: each push moves ESP, so the
    // next one is at the same offset.
    for (std::size_t i = 0; i < stackBytes; i += 4) {
        bytes.insert(bytes.end(), {0xff, 0xb4, 0x24});  // push dword ptr [esp + stackBytes]
        put32(static_cast<std::uint32_t>(stackBytes));
    }
    bytes.push_back(0xb8);  // mov eax, function
    put32(static_cast<std::uint32_t>(function));
    bytes.insert(bytes.end(), {0xff, 0xd0});  // call eax
    if (callerCleans) {
        bytes.insert(bytes.end(), {0x81, 0xc4});  // add esp, stackBytes
        put32(static_cast<std::uint32_t>(stackBytes));
    }
    bytes.insert(bytes.end(), {0x33, 0xc0});  // xor eax, eax
    if (callerCleans || stackBytes == 0) {
        bytes.push_back(0xc3);  // ret
    } else {
        bytes.push_back(0xc2);  // ret stackBytes
        bytes.push_back(static_cast<std::uint8_t>(stackBytes));
        bytes.push_back(static_cast<std::uint8_t>(stackBytes >> 8));
    }
    if (left < bytes.size()) {
        constexpr std::size_t kCodeBytes = 0x10000;
        code = static_cast<std::uint8_t*>(
            VirtualAlloc(nullptr, kCodeBytes, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        left = kCodeBytes;
    }
    std::memcpy(code, bytes.data(), bytes.size());
    thunk = reinterpret_cast<std::uintptr_t>(code);
    code += bytes.size();
    left -= bytes.size();
    return thunk;
}

namespace {

struct RegisteredTest {
    const char* name;
    TestFn fn;
    const char* file;
};

std::vector<RegisteredTest>& Registry() {
    static std::vector<RegisteredTest> tests;
    return tests;
}

constexpr int kMaxLoggedFailuresPerTest = 10;

std::uint64_t Fnv1a64(const char* text) {
    std::uint64_t hash = 0xcbf29ce484222325ull;
    for (; *text != '\0'; ++text) {
        hash ^= static_cast<unsigned char>(*text);
        hash *= 0x100000001b3ull;
    }
    return hash;
}

// The name a test's inputs are derived from. Test names were renamed with
// the class (GameWorld_X -> CGameData_X, GameWorld_Create ->
// CGameData_GenerateRandomMap, 2026-11-22) and with the functions named
// after old guesses (kRenamedFunctions, 2026-11-23); hashing the old name
// keeps every test on exactly the inputs it was verified with. (No test name
// had "CGameData" before the class rename.) tools/emutest/run.py seed_name
// does the same for the emulator specs.
std::string SeedName(const char* name) {
    // New name -> name before the 2026-11-23 and 2026-11-24 renames (same table in
    // tools/emutest/run.py).
    static constexpr const char* kRenamedFunctions[][2] = {
        {"Lobby_CLobbyProtocol_SendProtocolMessage", "Lobby_CLobbyProtocol_SendMessage"},
        {"Lobby_CSocketAddress_SetPortNumber", "Lobby_CSocketAddress_SetPort"},
        {"CScreenElement_RouteMessage", "CScreenElement_DispatchMessage"},
        {"CScreenElement_QueueMessage", "CScreenElement_PostMessage"},
        {"CGroupControl_RouteMessage", "CGroupControl_DispatchMessage"},
        {"Win32_CWindowBase_QueueMessage", "Win32_CWindowBase_PostMessage"},
        {"CScreenGroup_RouteMessage", "CScreenGroup_DispatchMessage"},
        {"CScreen_RouteMessage", "CScreen_DispatchMessage"},
        {"CScreen_QueueMessage", "CScreen_PostMessage"},
        {"CGameData_FindNearbyOwnCatapult", "CGameData_FindNearbySettlerType29"},
        {"CGameData_IsFreeOfCatapultsNearby", "CGameData_IsFreeOfSettlerType29Nearby"},
        {"CGameData_UnblockCastleTiles", "CGameData_UnblockType12BuildingTiles"},
        {"CGameData_MakeFieldTile", "CGameData_SetTerrain16Patch"},
        {"CGameData_IsFreeSmallTowerSite", "CGameData_IsFreeCastleSite"},
        {"CGraphicsData_TextAddress", "GfxData_FrameOffset"},
        {"CGraphicsData_SequenceFrameCount", "GfxData_SpriteWord"},
        {"CGraphicsData_GuiImagePointer", "GfxData_FramePointer_5fac70"},
        {"CGraphicsData_AnimationPointer", "GfxData_AnimationPointer_5faaf0"},
        {"GfxDword_Construct", "GfxData_SetDword"},
        // Session 50 renames.
        {"png_free", "Picture_FreeIfBoth"},
        {"BLACK_BOARD_NOTE_ExecuteAtHandler", "BLACK_BOARD_NOTE_CancelAtHandler"},
        {"AI_SiteTree_begin", "AI_ListFirst"},
        {"std_multimap_end_580220", "AI_List_Begin"},
        {"std_multimap_empty_580230", "AI_List_Empty"},
        // 2026-11-24 renames (naming-pass corrections; longer names first).
        {"CScreenElement_OnParentChanged", "CScreenElement_Enable"},
        {"CGroupControl_OnParentChanged", "UiGroup_Enable_429fd0"},
        {"AI_CEvaLand_GridCellWrapped", "AI_GridCellWrapped"},
        {"CDirectDrawDevice_Construct", "GuidNames_Construct_5b6790"},
        {"CGroupControl_OnLButtonDown", "CGroupControl_OnMessage10"},
        {"AI_CEvaLand_GridCellOfTile", "AI_EvaLand_GridCellOfTile_554770"},
        {"CComputerPlayer_DoomNoteId", "AI_List32AddValue_551780"},
        {"CComputerPlayer_DoomNoteOf", "AI_List32AddWord8_551760"},
        {"CScreenElement_IsOffScreen", "CScreenElement_IsQuery78Zero"},
        {"AI_CEvaLand_GridSumAround", "AI_GridSumAround"},
        {"AI_CEvaLand_ResetGlobals", "AI_ClearGlobals7e0568"},
        {"CComputerPlayer_DoomNote", "AI_List32Add"},
        {"CScreenElement_GetScreen", "CScreenElement_ParentQuery78"},
        {"AI_CEvaLand_SumAllCells", "AI_EvaLand_SumAllCells"},
        {"CControl_OnLButtonDown", "CControl_OnMessage10"},
        {"AI_CEvaLand_ResetGrid", "AI_EvaLand_ResetGrid_554070"},
        {"AI_CEvaLand_FreeGrid", "AI_GridFree"},
        {"AI_CEvaLand_GridCell", "AI_GridCell"},
        {"CGroupControl_OnShow", "CGroupControl_OnEnable"},
        {"AI_CEvaLand_Destroy", "AI_EvaLand_Destroy"},
        {"AI_CEvaLand_Release", "AI_EvaLand_Release"},
        {"CScreenGroup_OnShow", "CScreenGroup_OnEnable"},
        {"Dialog_GraphicsData", "Dialog_Global7a8238"},
        {"AI_CellCentreOwner", "AI_BlockCentreByte8_554850"},
        {"Dialog_PixelFormat", "Dialog_CopyGlobals7a8020"},
        {"CControl_OnShow", "CControl_OnEnable"},
        {"std_wstring_Eos", "UI_WideEos_428880"},
        {"Dialog_Surface", "Dialog_Global7a823c"},
        {"AI_TileOwner", "AI_TileByte8_599570"},
        {"Dialog_Color", "Dialog_Table7a8064"},
        {"Dialog_Font", "Dialog_Table7a809c"},
        {"Dialog_Pen", "Dialog_Global7a8240"},
    };
    std::string result = name;
    for (const auto& renamed : kRenamedFunctions) {
        const std::string now = renamed[0];
        const std::size_t at = result.find(now);
        if (at != std::string::npos) {
            result.replace(at, now.size(), renamed[1]);
        }
    }
    const std::string generate = "CGameData_GenerateRandomMap";
    for (std::size_t at; (at = result.find(generate)) != std::string::npos;) {
        result.replace(at, generate.size(), "GameWorld_Create");
    }
    const std::string cls = "CGameData";
    for (std::size_t at; (at = result.find(cls)) != std::string::npos;) {
        result.replace(at, cls.size(), "GameWorld");
    }
    return result;
}

std::uint64_t BaseSeed() {
    char buffer[32];
    const DWORD length = GetEnvironmentVariableA("S3RE_TEST_SEED", buffer, sizeof(buffer));
    if (length > 0 && length < sizeof(buffer)) {
        return std::strtoull(buffer, nullptr, 0);
    }
    return 0;
}

// Runs one test, turning a crash (access violation etc.) in either the
// original or our code into a reported failure instead of killing the run.
// Must not contain objects with destructors because of __try.
// Where the last crash happened (instruction, and for access violations the
// address accessed), logged with the CRASH line.
ULONG_PTR g_crashAt = 0;
ULONG_PTR g_crashAccess = 0;

int RecordCrash(EXCEPTION_POINTERS* pointers) {
    const EXCEPTION_RECORD* record = pointers->ExceptionRecord;
    g_crashAt = reinterpret_cast<ULONG_PTR>(record->ExceptionAddress);
    g_crashAccess = record->NumberParameters >= 2 ? record->ExceptionInformation[1] : 0;
    return EXCEPTION_EXECUTE_HANDLER;
}

DWORD RunGuarded(TestFn fn, Context* ctx) {
    __try {
        fn(*ctx);
        return 0;
    } __except (RecordCrash(GetExceptionInformation())) {
        return GetExceptionCode();
    }
}

const char* BaseName(const char* path) {
    const char* slash = std::strrchr(path, '\\');
    const char* forward = std::strrchr(path, '/');
    if (forward != nullptr && (slash == nullptr || forward > slash)) {
        slash = forward;
    }
    return slash != nullptr ? slash + 1 : path;
}

}  // namespace

std::uint64_t Rng::Next64() {
    std::uint64_t z = (state_ += 0x9e3779b97f4a7c15ull);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
}

std::uint32_t Rng::Below(std::uint32_t bound) {
    return static_cast<std::uint32_t>((static_cast<std::uint64_t>(Next32()) * bound) >> 32);
}

std::int32_t Rng::Range(std::int32_t low, std::int32_t high) {
    const auto span = static_cast<std::uint64_t>(static_cast<std::int64_t>(high) - low) + 1;
    if (span > 0xffffffffull) {
        return static_cast<std::int32_t>(Next32());
    }
    return low + static_cast<std::int32_t>(Below(static_cast<std::uint32_t>(span)));
}

void Rng::Fill(void* buffer, std::size_t size) {
    auto* bytes = static_cast<unsigned char*>(buffer);
    for (std::size_t i = 0; i < size; ++i) {
        bytes[i] = static_cast<unsigned char>(Next64() >> 56);
    }
}

Context::Context(const char* testName, std::uint64_t seed, bool quiet)
    : name_(testName), rng_(seed), quiet_(quiet) {}

void Context::Fail(const char* file, int line, const char* format, ...) {
    ++failures_;
    if (quiet_ || failures_ > kMaxLoggedFailuresPerTest) {
        return;
    }
    char message[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    S3RE_LOG("[test]   FAIL %s:%d: %s", BaseName(file), line, message);
}

bool Context::Expect(bool condition, const char* expression, const char* file, int line) {
    if (!condition) {
        Fail(file, line, "expected %s", expression);
    }
    return condition;
}

bool Context::ExpectMemEq(const void* a, const void* b, std::size_t size, const char* exprA,
                          const char* exprB, const char* file, int line) {
    const auto* bytesA = static_cast<const unsigned char*>(a);
    const auto* bytesB = static_cast<const unsigned char*>(b);
    for (std::size_t i = 0; i < size; ++i) {
        if (bytesA[i] != bytesB[i]) {
            Fail(file, line, "%s and %s differ at byte %zu of %zu (0x%02x != 0x%02x)", exprA,
                 exprB, i, size, bytesA[i], bytesB[i]);
            return false;
        }
    }
    return true;
}

TestRegistrar::TestRegistrar(const char* name, TestFn fn, const char* file) {
    Registry().push_back({name, fn, file});
}

bool IsTestMode() {
    char mode[16];
    const DWORD length = GetEnvironmentVariableA("S3RE_MODE", mode, sizeof(mode));
    return length > 0 && length < sizeof(mode) && std::strcmp(mode, "test") == 0;
}

// A filter is one or more substrings separated by '|'; a test runs if its
// name contains any of them.
bool MatchesFilter(const char* name, const char* filter) {
    if (filter[0] == '\0') {
        return true;
    }
    char part[256];
    const char* p = filter;
    while (true) {
        const char* end = std::strchr(p, '|');
        const std::size_t n = end ? static_cast<std::size_t>(end - p) : std::strlen(p);
        if (n > 0 && n < sizeof(part)) {
            std::memcpy(part, p, n);
            part[n] = '\0';
            if (std::strstr(name, part) != nullptr) {
                return true;
            }
        }
        if (end == nullptr) {
            return false;
        }
        p = end + 1;
    }
}

// S3RE_TEST_HEAPCHECK=1: after each test, check the game's C runtime heap
// (MSVC 6 small-block heap, sbheap.c, plus the Win32 heap under it) and log
// the first test after which it is inconsistent. A test that writes past a
// game heap block or frees one twice usually crashes a later, innocent test
// (CStaticText_MatchOriginal, libs-r13), depending on the heap layout.
namespace heapcheck {

// The CRT's globals in S3.EXE, inside g_crtSmallBlockHeap 0x7e9728
// (__sbh_alloc_block 0x628866, _heap_alloc 0x6217c2).
const std::uintptr_t kHeaderCount = game::g_crtSmallBlockHeap.address() + 0x10;  // __sbh_cntHeaderList
const std::uintptr_t kHeaderList = game::g_crtSmallBlockHeap.address() + 0x14;   // __sbh_pHeaderList
const std::uintptr_t kCrtHeap = game::g_crtSmallBlockHeap.address() + 0x18;      // _crtheap
constexpr int kGroups = 32;
constexpr int kLists = 64;
constexpr std::uint32_t kRegionBytes = 0x100000;  // the address space of one region's data (raw-ok: not a world offset)
constexpr std::uint32_t kGroupBytes = 0x8000;      // 8 pages per group
constexpr std::uint32_t kPageBytes = 0x1000;
constexpr int kPagesPerGroup = 8;

struct Header {  // tagHeader
    std::uint32_t entryHi, entryLo, commit;
    std::uint32_t data;    // pHeapData
    std::uint32_t region;  // pRegion
};
struct ListHead {
    std::uint32_t next, prev;
};
struct Group {
    std::int32_t entries;
    ListHead lists[kLists];
};
struct Region {  // tagRegion
    std::int32_t groupInUse;
    std::int8_t regionSize[64];
    std::uint32_t groupHi[kGroups];
    std::uint32_t groupLo[kGroups];
    Group groups[kGroups];
};

std::uint32_t Dword(std::uint32_t address) {
    return *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(address));
}

// Empty string when the heap is consistent, otherwise what is wrong.
std::string Check() {
    char text[200];
    const HANDLE crtHeap = *reinterpret_cast<const HANDLE*>(kCrtHeap);
    if (crtHeap != nullptr && !HeapValidate(crtHeap, 0, nullptr)) {
        return "HeapValidate(_crtheap) failed";
    }
    const std::uint32_t count = Dword(kHeaderCount);
    const auto* headers = reinterpret_cast<const Header*>(static_cast<std::uintptr_t>(Dword(kHeaderList)));
    for (std::uint32_t h = 0; h < count; ++h) {
        const Header& header = headers[h];
        const auto* region = reinterpret_cast<const Region*>(static_cast<std::uintptr_t>(header.region));
        if (region == nullptr) {
            std::snprintf(text, sizeof text, "header %u: no region", h);
            return text;
        }
        std::uint32_t entryHi = 0, entryLo = 0;
        int groupsWithList[kLists] = {};
        for (int g = 0; g < kGroups; ++g) {
            const bool committed = (header.commit & (0x80000000u >> g)) == 0;  // (a 1 bit: not committed)
            std::uint32_t hi = 0, lo = 0;
            if (committed) {
                // Every block of the group's 8 pages: its size word at the
                // front and the same word in its last 4 bytes (low bit: in
                // use). A program writing past its block breaks the latter,
                // and a later free of the next block then merges wrongly.
                std::vector<std::uint32_t> freeBlocks;  // walked free blocks (sorted)
                for (int page = 0; page < kPagesPerGroup; ++page) {
                    const std::uint32_t start = header.data + static_cast<std::uint32_t>(g) * kGroupBytes +
                                                static_cast<std::uint32_t>(page) * kPageBytes;
                    // (+8: the -1 that ends the page's list of blocks at the
                    // front; the blocks from +12 up to the -1 at +0xffc.)
                    std::uint32_t at = start + 12;
                    while (at < start + kPageBytes - 4) {
                        const std::uint32_t size = Dword(at) & ~1u;
                        if (size == 0 || (size & 15) != 0 || at + size > start + kPageBytes - 4 ||
                            Dword(at + size - 4) != Dword(at)) {
                            std::snprintf(text, sizeof text,
                                          "header %u group %d page %d: block 0x%08x size word %08x, end word %08x",
                                          h, g, page, at + 4, Dword(at),
                                          size != 0 && at + size <= start + kPageBytes ? Dword(at + size - 4) : 0);
                            return text;
                        }
                        if ((Dword(at) & 1) == 0) {
                            freeBlocks.push_back(at);
                        }
                        at += size;
                    }
                }
                std::size_t listed = 0;
                const Group& group = region->groups[g];
                for (int l = 0; l < kLists; ++l) {
                    // The list's sentinel entry sits 4 bytes before its head.
                    const std::uint32_t sentinel = static_cast<std::uint32_t>(
                        reinterpret_cast<std::uintptr_t>(&group.lists[l])) - 4;
                    std::uint32_t previous = sentinel;
                    std::uint32_t entry = group.lists[l].next;
                    int steps = 0;
                    while (entry != sentinel) {
                        if (entry < header.data || entry >= header.data + kRegionBytes || ++steps > 100000 ||
                            Dword(entry + 8) != previous) {
                            std::snprintf(text, sizeof text,
                                          "header %u group %d list %d: bad entry 0x%08x after 0x%08x", h, g, l,
                                          entry, previous);
                            return text;
                        }
                        if (!std::binary_search(freeBlocks.begin(), freeBlocks.end(), entry)) {
                            std::snprintf(text, sizeof text,
                                          "header %u group %d list %d: entry 0x%08x is not a free block of the pages",
                                          h, g, l, entry);
                            return text;
                        }
                        ++listed;
                        const std::uint32_t size = Dword(entry);
                        const int list = (size & 1) != 0 ? -1 : (size / 16 - 1 > 63 ? 63 : static_cast<int>(size / 16) - 1);
                        if (list != l) {
                            std::snprintf(text, sizeof text,
                                          "header %u group %d list %d: entry 0x%08x size word %08x (list %d)", h, g, l,
                                          entry, size, list);
                            return text;
                        }
                        previous = entry;
                        entry = Dword(entry + 4);
                    }
                    if (steps > 0) {
                        (l < 32 ? hi : lo) |= 0x80000000u >> (l & 31);
                        ++groupsWithList[l];
                    }
                }
                if (listed != freeBlocks.size()) {
                    std::snprintf(text, sizeof text, "header %u group %d: %zu free blocks, %zu in the lists", h, g,
                                  freeBlocks.size(), listed);
                    return text;
                }
            }
            if (committed && (region->groupHi[g] != hi || region->groupLo[g] != lo)) {
                std::snprintf(text, sizeof text,
                              "header %u group %d: list bits %08x %08x, lists %08x %08x", h, g,
                              region->groupHi[g], region->groupLo[g], hi, lo);
                return text;
            }
            if (!committed && (region->groupHi[g] != 0 || region->groupLo[g] != 0)) {
                std::snprintf(text, sizeof text, "header %u group %d: not committed, list bits %08x %08x", h, g,
                              region->groupHi[g], region->groupLo[g]);
                return text;
            }
            entryHi |= hi;  // the header's bits: the lists non-empty in any group
            entryLo |= lo;
        }
        for (int l = 0; l < kLists; ++l) {
            if (region->regionSize[l] != groupsWithList[l]) {
                std::snprintf(text, sizeof text, "header %u list %d: count %d, groups with entries %d", h, l,
                              region->regionSize[l], groupsWithList[l]);
                return text;
            }
        }
        if (header.entryHi != entryHi || header.entryLo != entryLo) {
            std::snprintf(text, sizeof text, "header %u: list bits %08x %08x, lists of the groups %08x %08x", h,
                          header.entryHi, header.entryLo, entryHi, entryLo);
            return text;
        }
    }
    return {};
}

bool Enabled() {
    static const bool value = GetEnvironmentVariableW(L"S3RE_TEST_HEAPCHECK", nullptr, 0) > 0;
    return value;
}

}  // namespace heapcheck

std::string CheckGameHeap() {
    return heapcheck::Check();
}

int RunAll() {
    // The filter can be long (many '|' parts). In S3.EXE's process
    // GetEnvironmentVariableA returns nothing for values of more than about
    // 256 characters even with a large enough buffer (probably the
    // compatibility layer the game runs under), which ran every test
    // (round 20); the wide version reads them whole.
    std::string filterText;
    const DWORD needed = GetEnvironmentVariableW(L"S3RE_TEST_FILTER", nullptr, 0);
    if (needed > 0) {
        std::wstring wide(needed, 0);
        const DWORD length = GetEnvironmentVariableW(L"S3RE_TEST_FILTER", wide.data(), needed);
        wide.resize(length < needed ? length : 0);
        for (const wchar_t c : wide) {  // test names are ASCII
            filterText += static_cast<char>(c);
        }
    }
    const char* filter = filterText.c_str();
    const std::uint64_t baseSeed = BaseSeed();

    S3RE_LOG("[test] running tests (filter \"%s\", seed %llu)", filter, baseSeed);

    int run = 0;
    int failed = 0;
    for (const RegisteredTest& test : Registry()) {
        if (!MatchesFilter(test.name, filter)) {
            continue;
        }
        ++run;
        Context ctx(test.name, Fnv1a64(SeedName(test.name).c_str()) ^ baseSeed);
        scene::Reset();
        const DWORD start = GetTickCount();
        const int checksBefore = crash::RuntimeCheckFailures();
        const DWORD exception = RunGuarded(test.fn, &ctx);
        const int checkFailures = crash::RuntimeCheckFailures() - checksBefore;
        const DWORD elapsed = GetTickCount() - start;

        if (exception != 0) {
            HMODULE module = nullptr;
            char moduleName[MAX_PATH] = "?";
            if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   reinterpret_cast<LPCSTR>(g_crashAt), &module)) {
                GetModuleFileNameA(module, moduleName, sizeof(moduleName));
            }
            S3RE_LOG("[test] CRASH %s (exception 0x%08lx at %p = %s+0x%lx, address %p) [%s]", test.name, exception,
                     reinterpret_cast<void*>(g_crashAt), BaseName(moduleName),
                     static_cast<unsigned long>(g_crashAt - reinterpret_cast<ULONG_PTR>(module)),
                     reinterpret_cast<void*>(g_crashAccess), BaseName(test.file));
            ++failed;
            // The crash skipped the test's destructors: undo what they would
            // have undone, so later tests start clean.
            const int restored = RestoreLeftoverPatches();
            game::SetDebugLogCapture(nullptr);
            if (restored > 0) {
                S3RE_LOG("[test]   restored %d code patch(es) the crashed test left behind", restored);
            }
        } else if (checkFailures > 0) {
            // e.g. a call through a function pointer with the wrong argument
            // count or convention (the "rtc:" lines above name the caller)
            S3RE_LOG("[test] FAIL  %s (%d Debug CRT run-time check failure(s)) [%s]", test.name, checkFailures,
                     BaseName(test.file));
            ++failed;
        } else if (ctx.failures() > 0) {
            S3RE_LOG("[test] FAIL  %s (%d failure(s)) [%s]", test.name, ctx.failures(),
                     BaseName(test.file));
            ++failed;
        } else {
            S3RE_LOG("[test] ok    %s (%lu ms)", test.name, elapsed);
        }
        if (heapcheck::Enabled()) {
            const std::string problem = CheckGameHeap();
            if (!problem.empty()) {
                S3RE_LOG("[test] HEAP  game heap inconsistent after %s: %s", test.name, problem.c_str());
                ++failed;
                break;  // every later test would only inherit it
            }
        }
        if (exception == 0 && !LivePatches().empty()) {
            S3RE_LOG("[test] FAIL  %s left %zu code patch(es) behind (restored)", test.name,
                     LivePatches().size());
            RestoreLeftoverPatches();
            ++failed;
        }
    }

    S3RE_LOG("[test] %d test(s) run, %d passed, %d failed", run, run - failed, failed);
    if (run == 0) {
        S3RE_LOG("[test] no tests matched the filter");
        return 1;
    }
    return failed;
}

}  // namespace s3re::test

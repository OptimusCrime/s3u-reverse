// CConsoleThread::DeleteDonePatchKeys (0x00408f10, Dirk\Console.cpp; was
// App_sub_408f10, with its false start 0x409199, the loop's continuation):
// thiscall (const CRegistryKey* key) ret 4, `this` unused, void. Only
// caller 0x407c30 (the patch runner, "PATCH: Run %i"), with a key it has
// just opened. Probably removes the registry entries of patches that have
// been applied, and their files:
//
//   CRegistryKey sub (0x616430); strings file (-0x3c) and name (-0x28),
//   empty (allocator: the high byte of the key argument, as the original
//   reads [ebp+0xb]);
//   for (i = 0; i < key->GetSubKeyCount() (0x6171f0); ++i) {
//     size = 0x400; if !key->EnumKey(i, text, &size, 0, 0, 0) (0x616f90)
//       continue;
//     number = atoi(text) (0x61f39d);
//     sub = key->GetSubKey(i) (0x617220, 0x618260, 0x616490 on the temporary);
//     try {                                              (EH states 4..9)
//       if number == 0 or sub.QueryDword(g_patchDoneValue) (0x617c40) != 0
//         continue;
//       sub.QueryString(g_patchFileValue) (0x617a40) read and dropped;
//       sub.QueryDword(g_patchValue7a7758) read and dropped;
//       file = sub.QueryString(g_patchFileValue);
//       name = string(text) (through a temporary);
//       sub.SetDword(g_patchDoneValue, 1) (0x618000); sub.Close() (0x616b20);
//       key->DeleteSubKey(name) (0x6166e0);
//       DeleteFileA((g_gameFolder + file).c_str()) (0x4077f0);
//       --i;  (the next key moved down)
//     } catch (Win32::CHResult* e) { e->vf00(1); i = the value at the try's start; }
//   }
//   (the name temporary freed with _Tidy only); name destroyed (inline), file (erase 0x407b10 and an inline _Tidy), ~sub.
//
// The value names are std::string globals made at startup (0x7a7788,
// 0x7a7798, 0x7a7758; passed by address). Temporaries: erased and freed
// (0x407b10, _Tidy); the unwind actions of the try block destroy them the
// same way, but the original registers the name temporary only after its
// assign_cstr_n and the path temporary only after DeleteFileA (an exception
// there would leave them allocated; ours mirrors that).

#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/callee_stub.h"
#include "test/scene.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::int32_t __cdecl Crt_atoi(const char* text);  // ../msvc6/crt_misc.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
s3re::msvc6::String* __fastcall Win32_CRegistryKey_QueryString(framework::CRegistryKey* self, void* /*edx*/, s3re::msvc6::String* result,
                                                        const s3re::msvc6::String* name);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_QueryDword(framework::CRegistryKey* self, void* /*edx*/,
                                                       const s3re::msvc6::String* name);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_SetDword(framework::CRegistryKey* self, void* /*edx*/, const s3re::msvc6::String* name,
                                                     std::uint32_t value);     // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Close(framework::CRegistryKey* self, void* /*edx*/);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_DeleteSubKey(framework::CRegistryKey* self, void* /*edx*/,
                                                         std::uint32_t subKey);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_GetSubKey(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t result,
                                                      std::uint32_t index);  // framework/win32_registry.cpp
s3re::game::framework::CRegistryKey* __fastcall Win32_CRegistryKey_Assign(framework::CRegistryKey* self, void* /*edx*/,
                                                   std::uint32_t other);                // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Destroy(s3re::game::framework::CRegistryKey* self, void* /*edx*/);         // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_GetSubKeyCount(framework::CRegistryKey* self, void* /*edx*/);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_EnumKey(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t index, char* name,
                                                    std::uint32_t nameLength, std::uint32_t keyClass,
                                                    std::uint32_t classLength,
                                                    std::uint32_t lastWrite);      // framework/win32_registry.cpp
s3re::game::framework::CRegistryKey* __fastcall Win32_CRegistryKey_Construct(s3re::game::framework::CRegistryKey* self, void* /*edx*/);  // framework/framework_small.cpp

namespace {

using msvc6::String;

// Win32::CRegistryKey: its vtable and the HKEY (0: none open).
struct PatchRegistryKey {
    std::uint32_t vtable;
    std::uint32_t hkey;
};
static_assert(sizeof(PatchRegistryKey) == 8);

constexpr std::uintptr_t kKeyConstruct = 0x00616430;   // CRegistryKey::CRegistryKey
constexpr std::uintptr_t kKeyDestruct = 0x00616490;    // CRegistryKey::~CRegistryKey
constexpr std::uintptr_t kKeyAssign = 0x00618260;      // CRegistryKey::operator=
constexpr std::uintptr_t kKeyClose = 0x00616b20;       // CRegistryKey::Close
constexpr std::uintptr_t kSubKeyCount = 0x006171f0;    // CRegistryKey::GetSubKeyCount
constexpr std::uintptr_t kEnumKey = 0x00616f90;        // CRegistryKey::EnumKey
constexpr std::uintptr_t kGetSubKey = 0x00617220;      // CRegistryKey::GetSubKey (by value)
constexpr std::uintptr_t kQueryDword = 0x00617c40;     // CRegistryKey::QueryDword
constexpr std::uintptr_t kQueryString = 0x00617a40;    // CRegistryKey::QueryString (by value)
constexpr std::uintptr_t kSetDword = 0x00618000;       // CRegistryKey::SetDword
constexpr std::uintptr_t kDeleteSubKey = 0x006166e0;   // CRegistryKey::DeleteSubKey
constexpr std::uintptr_t kAtoi = 0x0061f39d;           // atoi

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

// The value names (std::string globals built at startup; by address).
const std::uint32_t kPatchDoneValue = Word(&g_patchDoneValueName);
const std::uint32_t kPatchFileValue = Word(&g_patchFileValueName);
const std::uint32_t kPatchValue7a7758 = Word(&g_patchValue7a7758Name);

constexpr std::uint32_t kKeyNameBytes = 0x400;
constexpr char kCHResultPointerName[] = ".PAVCHResult@Win32@@";

template <typename Target, typename... Args>
std::uint32_t CallKey(Target address, const void* key, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(key, nullptr, static_cast<std::uint32_t>(args)...);
}

const char* CStr(const String& s) { return s.ptr != nullptr ? s.ptr : g_stringNullBuffer.get(); }

int CatchCHResult(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCHResultPointer, kCHResultPointerName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// A temporary string: built by `fill` (it may throw), then erased and freed
// (normally and by the original's unwind actions).
struct Temp {
    String s;
};

// 0x408ffb..0x40902a: the file name read once and dropped.
void ReadAndDrop(const PatchRegistryKey* sub, std::uint8_t allocator) {
    Temp t{};
    t.s.allocator = allocator;
    bool live = false;
    __try {
        CallKey(S3RE_CALL(kQueryString, Win32_CRegistryKey_QueryString), sub, Word(&t.s), kPatchFileValue);
        live = true;
    } __finally {
        if (live) {
            framework::CallEraseAndFree(&t.s);
        }
    }
}

// 0x40903c..0x40908a: file = sub.QueryString(file value).
void ReadFile(const PatchRegistryKey* sub, String* file, std::uint8_t allocator) {
    Temp t{};
    t.s.allocator = allocator;
    bool live = false;
    __try {
        CallKey(S3RE_CALL(kQueryString, Win32_CRegistryKey_QueryString), sub, Word(&t.s), kPatchFileValue);
        live = true;
        msvc6::String_AssignSubstr(file, nullptr, &t.s, 0, g_stringNpos.get());
    } __finally {
        if (live) {
            framework::CallEraseAndFree(&t.s);
        }
    }
}

// 0x409099..0x4090ea: name = string(text) through a temporary (freed with
// _Tidy(true) only: no erase, unlike the other temporaries).
void SetName(String* name, const char* text, std::uint8_t allocator) {
    Temp t{};
    framework::MakeEmpty(&t.s, allocator);
    bool live = false;
    __try {
        msvc6::String_AssignChars(&t.s, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
        live = true;  // state 8 from here (the original)
        msvc6::String_AssignSubstr(name, nullptr, &t.s, 0, g_stringNpos.get());
    } __finally {
        if (live) {
            msvc6::String_Tidy(&t.s, nullptr, 1);
        }
    }
}

// 0x40913a..0x40917b: DeleteFileA(g_gameFolder + file).
void DeleteFile(const String* file) {
    Temp t{};
    bool live = false;
    __try {
        msvc6::String_ConcatString(&t.s, &g_gameFolder.get(), file);
        g_importDeleteFileA.get()(CStr(t.s));
        live = true;  // the original registers the temporary (state 9) only after the call
    } __finally {
        if (live) {
            framework::CallEraseAndFree(&t.s);
        }
    }
}

// 0x408fdc..0x409180: the try block's body. Returns true when the key was
// deleted (the index stays).
bool HandleSubKey(const PatchRegistryKey* key, const PatchRegistryKey* sub, int number, const char* text,
                  String* file, String* name, std::uint8_t allocator) {
    if (number == 0 || CallKey(S3RE_CALL(kQueryDword, Win32_CRegistryKey_QueryDword), sub, kPatchDoneValue) != 0) {
        return false;
    }
    ReadAndDrop(sub, allocator);
    CallKey(S3RE_CALL(kQueryDword, Win32_CRegistryKey_QueryDword), sub, kPatchValue7a7758);
    ReadFile(sub, file, allocator);
    SetName(name, text, allocator);
    CallKey(S3RE_CALL(kSetDword, Win32_CRegistryKey_SetDword), sub, kPatchDoneValue, 1);
    CallKey(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), sub);
    CallKey(S3RE_CALL(kDeleteSubKey, Win32_CRegistryKey_DeleteSubKey), key, Word(CStr(*name)));
    DeleteFile(file);
    return true;
}

// The try block with its catch: the next index.
int TryHandleSubKey(const PatchRegistryKey* key, const PatchRegistryKey* sub, int index, int number,
                    const char* text, String* file, String* name, std::uint8_t allocator) {
    void* caught = nullptr;
    __try {
        if (HandleSubKey(key, sub, number, text, file, name, allocator)) {
            return index;
        }
    } __except (CatchCHResult(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
    return index + 1;
}

// 0x408fb3..0x408fd5: sub = key->GetSubKey(index), through a temporary.
void OpenSubKey(const PatchRegistryKey* key, PatchRegistryKey* sub, int index) {
    PatchRegistryKey temp{};
    CallKey(S3RE_CALL(kGetSubKey, Win32_CRegistryKey_GetSubKey), key, Word(&temp), index);
    __try {
        CallKey(S3RE_CALL(kKeyAssign, Win32_CRegistryKey_Assign), sub, Word(&temp));
    } __finally {
        CallKey(S3RE_CALL(kKeyDestruct, Win32_CRegistryKey_Destroy), &temp);
    }
}

void WalkSubKeys(const PatchRegistryKey* key, PatchRegistryKey* sub, String* file, String* name,
                 std::uint8_t allocator) {
    char text[kKeyNameBytes];
    int index = 0;
    while (index < static_cast<int>(CallKey(S3RE_CALL(kSubKeyCount, Win32_CRegistryKey_GetSubKeyCount), key))) {
        std::uint32_t size = kKeyNameBytes;
        if ((CallKey(S3RE_CALL(kEnumKey, Win32_CRegistryKey_EnumKey), key, index, Word(text), Word(&size), 0, 0, 0) &
             0xFF) == 0) {
            ++index;
            continue;
        }
        using AtoiFn = int(__cdecl*)(const char*);
        const int number = S3RE_CALL_AS(kAtoi, msvc6::Crt_atoi, AtoiFn)(text);
        OpenSubKey(key, sub, index);
        index = TryHandleSubKey(key, sub, index, number, text, file, name, allocator);
    }
}

}  // namespace

// Purpose: Probably deletes the registry entries of patches that have been
// run (numbered sub keys whose "done" value is still 0) and the patches'
// files, at startup.
void __fastcall CConsoleThread_DeleteDonePatchKeys(void* /*self*/, void*, const void* key) {
    const std::uint8_t allocator = static_cast<std::uint8_t>(Word(key) >> 24);
    PatchRegistryKey sub{};
    CallKey(S3RE_CALL(kKeyConstruct, Win32_CRegistryKey_Construct), &sub);
    String file{};
    String name{};
    framework::MakeEmpty(&file, allocator);
    framework::MakeEmpty(&name, allocator);
    __try {
        WalkSubKeys(static_cast<const PatchRegistryKey*>(key), &sub, &file, &name, allocator);
        msvc6::String_Destroy(&name, nullptr);
        framework::CallEraseAndFree(&file);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::String_Destroy(&name, nullptr);
            msvc6::String_Destroy(&file, nullptr);
        }
        CallKey(S3RE_CALL(kKeyDestruct, Win32_CRegistryKey_Destroy), &sub);
    }
}

using DeletePatchKeysFn = void(__fastcall*)(void* self, void* edx, const void* key);
S3RE_HOOK(0x00408f10, CConsoleThread_DeleteDonePatchKeys, DeletePatchKeysFn, Original_CConsoleThread_DeleteDonePatchKeys,
          CConsoleThread_DeleteDonePatchKeys);


#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the registry members, atoi stays real, DeleteFileA are recording
// fakes whose answers come from the case and the call's index (so both
// versions see the same registry as long as they make the same calls); one
// call per case may throw a Win32::CHResult* (caught by the try block when
// inside it) or a Win32::CTimeout* (passes through; caught by the scene
// kit). Strings on the scene kit heap. Compared: the call log, the heap,
// the scene (the key) and whether it threw.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kKeyOffset = 0x100;
constexpr std::uint32_t kFakeKeyVtable = 0xfa4e0000u;  // raw-ok: a marker, not an address

struct PatchCase {
    std::uint32_t seed = 0;
    std::uint32_t throwAt = 0;     // the call index that throws (0: none)
    std::uintptr_t throwInfo = 0;  // what it throws
};
PatchCase g_patchCase;
std::uint32_t g_patchCalls = 0;
constexpr std::uint32_t kCallLimit = 200;  // GetSubKeyCount answers 0 from here on

std::uint32_t PatchHash(std::uint32_t k) {
    std::uint32_t h = g_patchCase.seed ^ (k * 0x9E3779B9u);
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}

std::uint32_t TextHash(const char* text) {
    std::uint32_t h = 2166136261u;
    for (; *text != 0; ++text) {
        h = (h ^ static_cast<std::uint8_t>(*text)) * 16777619u;
    }
    return h;
}

void* __fastcall PatchDummyDelete(void* self, void*, std::uint32_t) { return self; }

void ThrowPatchException(std::uintptr_t info) {
    using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&PatchDummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&thrown, reinterpret_cast<const void*>(info));
}

// Logs the call, maybe throws; returns the call's hash.
std::uint32_t Step(std::initializer_list<std::uint32_t> words) {
    const std::uint32_t index = ++g_patchCalls;
    scene::Log({0xca110000u | index});
    scene::Log(words);
    if (index == g_patchCase.throwAt) {
        ThrowPatchException(g_patchCase.throwInfo);
    }
    return PatchHash(index);
}

PatchRegistryKey* KeyOf(void* p) { return static_cast<PatchRegistryKey*>(p); }

void* __fastcall FakeConstruct(void* self, void*) {
    Step({12});
    KeyOf(self)->vtable = kFakeKeyVtable;
    KeyOf(self)->hkey = 0;
    return self;
}
std::uint32_t __fastcall FakeDestruct(void* self, void*) {
    Step({5, KeyOf(self)->hkey});
    return 0;
}
void* __fastcall FakeAssign(void* self, void*, const void* other) {
    Step({4, KeyOf(const_cast<void*>(other))->hkey});
    KeyOf(self)->hkey = KeyOf(const_cast<void*>(other))->hkey;
    return self;
}
std::uint32_t __fastcall FakeClose(void* self, void*) {
    Step({9, KeyOf(self)->hkey});
    KeyOf(self)->hkey = 0;
    return 0;
}
std::uint32_t __fastcall FakeSubKeyCount(void* self, void*) {
    const std::uint32_t h = Step({1, KeyOf(self)->hkey});
    return g_patchCalls >= kCallLimit ? 0 : h % 5;
}
std::uint32_t __fastcall FakeEnumKey(void* self, void*, std::uint32_t index, char* buffer, std::uint32_t* size,
                                     std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    const std::uint32_t h = Step({2, KeyOf(self)->hkey, index, *size, a, b, c});
    static const char* const kNames[] = {"0", "3", "17", "x", "05", "2a"};
    std::memcpy(buffer, kNames[(h >> 8) % 6], std::strlen(kNames[(h >> 8) % 6]) + 1);
    *size = static_cast<std::uint32_t>(std::strlen(buffer));
    return (h & 0xFFFFFF00u) | (h % 6 != 0 ? 1u : 0u);
}
void* __fastcall FakeGetSubKey(void* self, void*, void* result, std::uint32_t index) {
    const std::uint32_t h = Step({3, KeyOf(self)->hkey, index});
    KeyOf(result)->vtable = kFakeKeyVtable;
    KeyOf(result)->hkey = h | 1;
    return result;
}
std::uint32_t __fastcall FakeQueryDword(void* self, void*, std::uint32_t name) {
    const std::uint32_t h = Step({6, KeyOf(self)->hkey, name});
    return h % 3 == 0 ? 1 : 0;
}
void* __fastcall FakeQueryString(void* self, void*, String* result, std::uint32_t name) {
    const std::uint32_t h = Step({7, KeyOf(self)->hkey, name});
    std::string text = "patch" + std::to_string(h % 1000) + ".exe";
    if (h % 7 == 0) {
        text.clear();
    }
    result->allocator = 0;
    msvc6::String_FromChars(result, nullptr, text.c_str(), static_cast<std::uint32_t>(text.size()));
    return result;
}
std::uint32_t __fastcall FakeSetDword(void* self, void*, std::uint32_t name, std::uint32_t value) {
    Step({8, KeyOf(self)->hkey, name, value});
    return 0;
}
std::uint32_t __fastcall FakeDeleteSubKey(void* self, void*, const char* name) {
    Step({10, KeyOf(self)->hkey, TextHash(name)});
    return 0;
}
int __stdcall FakeDeleteFileA(const char* path) {
    return static_cast<int>(Step({11, TextHash(path)}) & 1);
}

// The import table is read-only.
void SetImport(DeleteFileAImport value) {
    DWORD old = 0;
    VirtualProtect(&g_importDeleteFileA, sizeof(value), PAGE_READWRITE, &old);
    g_importDeleteFileA.get() = value;
    VirtualProtect(&g_importDeleteFileA, sizeof(value), old, &old);
}

void PatchCompare(test::Context& ctx, DeletePatchKeysFn ours, int cases) {
    test::ScopedJump j1(kKeyConstruct, reinterpret_cast<const void*>(&FakeConstruct));
    test::ScopedJump j2(kKeyDestruct, reinterpret_cast<const void*>(&FakeDestruct));
    test::ScopedJump j3(kKeyAssign, reinterpret_cast<const void*>(&FakeAssign));
    test::ScopedJump j4(kKeyClose, reinterpret_cast<const void*>(&FakeClose));
    test::ScopedJump j5(kSubKeyCount, reinterpret_cast<const void*>(&FakeSubKeyCount));
    test::ScopedJump j6(kEnumKey, reinterpret_cast<const void*>(&FakeEnumKey));
    test::ScopedJump j7(kGetSubKey, reinterpret_cast<const void*>(&FakeGetSubKey));
    test::ScopedJump j8(kQueryDword, reinterpret_cast<const void*>(&FakeQueryDword));
    test::ScopedJump j9(kQueryString, reinterpret_cast<const void*>(&FakeQueryString));
    test::ScopedJump j10(kSetDword, reinterpret_cast<const void*>(&FakeSetDword));
    test::ScopedJump j11(kDeleteSubKey, reinterpret_cast<const void*>(&FakeDeleteSubKey));
    const DeleteFileAImport savedDeleteFile = g_importDeleteFileA.get();
    SetImport(&FakeDeleteFileA);
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kKeyOffset, kFakeKeyVtable);
        std::memcpy(initial, s, sizeof(initial));
        g_patchCase.seed = fill.Next32();
        g_patchCase.throwAt = fill.Chance(1, 2) ? 1 + fill.Below(40) : 0;
        g_patchCase.throwInfo = fill.Chance(7, 8) ? throw_info::kCHResultPointer : throw_info::kCTimeoutPointer;
        void* const key = scene::ScenePtr(kKeyOffset);
        void* const self = reinterpret_cast<void*>(static_cast<std::uintptr_t>(fill.Next32()));
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(initial, options, [&] {
            g_patchCalls = 0;
            Original_CConsoleThread_DeleteDonePatchKeys(self, nullptr, key);
            return 0u;
        });
        const scene::Result b = scene::Run(initial, options, [&] {
            g_patchCalls = 0;
            ours(self, nullptr, key);
            return 0u;
        });
        if (!scene::Same(ctx, a, b, 0, "CConsoleThread_DeleteDonePatchKeys", i)) {
            break;
        }
    }
    SetImport(savedDeleteFile);
}

// Wrong: the key passed in is closed as well at the end.
void __fastcall WrongDeletePatchKeys(void* self, void* edx, const void* key) {
    CConsoleThread_DeleteDonePatchKeys(self, edx, key);
    CallKey(kKeyClose, key);
}

}  // namespace

S3RE_TEST(ConsolePatchKeys_MatchOriginal) {
    PatchCompare(ctx, &CConsoleThread_DeleteDonePatchKeys, 1500);
}

S3RE_TEST(ConsolePatchKeys_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    PatchCompare(probe, &WrongDeletePatchKeys, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

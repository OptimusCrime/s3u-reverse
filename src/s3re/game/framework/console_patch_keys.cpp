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
#include "msvc6/allocator_byte.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "system/files.h"
#include "system/handles.h"
#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"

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
std::uint32_t __fastcall Win32_CRegistryKey_DeleteSubKey(framework::CRegistryKey* self, void* /*edx*/, const char* subKey);  // framework/win32_registry.cpp
framework::CRegistryKey* __fastcall Win32_CRegistryKey_GetSubKey(framework::CRegistryKey* self, void* /*edx*/, framework::CRegistryKey* result, std::uint32_t index);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_GetSubKeyCount(framework::CRegistryKey* self, void* /*edx*/);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_EnumKey(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t index, char* name, std::uint32_t* nameLength, char* keyClass, std::uint32_t* classLength, void* lastWrite);      // framework/win32_registry.cpp

namespace {

using msvc6::String;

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

// The value names (std::string globals built at startup; by address).
const String* const kPatchDoneValue = &g_patchDoneValueName.get();
const String* const kPatchFileValue = &g_patchFileValueName.get();
const String* const kPatchValue7a7758 = &g_patchValue7a7758Name.get();

constexpr std::uint32_t kKeyNameBytes = 0x400;
constexpr char kCHResultPointerName[] = ".PAVCHResult@Win32@@";

const char* CStr(const String& s) { return s.ptr != nullptr ? s.ptr : g_stringNullBuffer.get(); }

int CatchCHResult(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCHResultPointer, kCHResultPointerName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// A temporary string: built by `fill` (it may throw), then erased and freed
// (normally and by the original's unwind actions).
struct Temp {
    String s;
};

// 0x408ffb..0x40902a: the file name read once and dropped.
void ReadAndDrop(framework::CRegistryKey* sub, std::uint8_t allocator) {
    Temp t{};
    t.s.allocator = allocator;
    bool live = false;
    S3RE_TRY {
        sub->QueryString(&t.s, kPatchFileValue);
        live = true;
    } S3RE_FINALLY {
        if (live) {
            framework::CallEraseAndFree(&t.s);
        }
    } S3RE_END;
}

// 0x40903c..0x40908a: file = sub.QueryString(file value).
void ReadFile(framework::CRegistryKey* sub, String* file, std::uint8_t allocator) {
    Temp t{};
    t.s.allocator = allocator;
    bool live = false;
    S3RE_TRY {
        sub->QueryString(&t.s, kPatchFileValue);
        live = true;
        msvc6::String_AssignSubstr(file, nullptr, &t.s, 0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (live) {
            framework::CallEraseAndFree(&t.s);
        }
    } S3RE_END;
}

// 0x409099..0x4090ea: name = string(text) through a temporary (freed with
// _Tidy(true) only: no erase, unlike the other temporaries).
void SetName(String* name, const char* text, std::uint8_t allocator) {
    Temp t{};
    framework::MakeEmpty(&t.s, allocator);
    bool live = false;
    S3RE_TRY {
        msvc6::String_AssignChars(&t.s, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
        live = true;  // state 8 from here (the original)
        msvc6::String_AssignSubstr(name, nullptr, &t.s, 0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (live) {
            msvc6::String_Tidy(&t.s, nullptr, 1);
        }
    } S3RE_END;
}

// 0x40913a..0x40917b: DeleteFileA(g_gameFolder + file).
void DeleteFile(const String* file) {
    Temp t{};
    bool live = false;
    S3RE_TRY {
        msvc6::String_ConcatString(&t.s, &g_gameFolder.get(), file);
        RemoveFile(CStr(t.s));
        live = true;  // the original registers the temporary (state 9) only after the call
    } S3RE_FINALLY {
        if (live) {
            framework::CallEraseAndFree(&t.s);
        }
    } S3RE_END;
}

// 0x408fdc..0x409180: the try block's body. Returns true when the key was
// deleted (the index stays).
bool HandleSubKey(framework::CRegistryKey* key, framework::CRegistryKey* sub, int number, const char* text,
                  String* file, String* name, std::uint8_t allocator) {
    if (number == 0 || sub->QueryDword(kPatchDoneValue) != 0) {
        return false;
    }
    ReadAndDrop(sub, allocator);
    sub->QueryDword(kPatchValue7a7758);
    ReadFile(sub, file, allocator);
    SetName(name, text, allocator);
    sub->SetDword(kPatchDoneValue, 1);
    sub->Close();
    key->DeleteSubKey(CStr(*name));
    DeleteFile(file);
    return true;
}

// The try block with its catch: the next index.
int TryHandleSubKey(framework::CRegistryKey* key, framework::CRegistryKey* sub, int index, int number,
                    const char* text, String* file, String* name, std::uint8_t allocator) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        if (HandleSubKey(key, sub, number, text, file, name, allocator)) {
            return index;
        }
    } S3RE_CATCH(CatchCHResult(S3RE_THROWN, &caught)) {
        msvc6::DeleteCaughtException(caught);
    } S3RE_CATCH_END
    return index + 1;
}

// 0x408fb3..0x408fd5: sub = key->GetSubKey(index), through a temporary.
void OpenSubKey(framework::CRegistryKey* key, framework::CRegistryKey* sub, int index) {
    msvc6::ObjectBytes<framework::CRegistryKey> temp{};
    key->GetSubKey(temp.get(), index);
    S3RE_TRY {
        sub->Assign(temp.get());
    } S3RE_FINALLY {
        temp->Destroy();
    } S3RE_END;
}

void WalkSubKeys(framework::CRegistryKey* key, framework::CRegistryKey* sub, String* file, String* name,
                 std::uint8_t allocator) {
    char text[kKeyNameBytes];
    int index = 0;
    while (index < static_cast<int>(key->GetSubKeyCount())) {
        std::uint32_t size = kKeyNameBytes;
        if ((key->EnumKey(index, text, &size, nullptr, nullptr, nullptr) & 0xFF) == 0) {
            ++index;
            continue;
        }
        const int number = S3RE_CALL(kAtoi, msvc6::Crt_atoi)(text);
        OpenSubKey(key, sub, index);
        index = TryHandleSubKey(key, sub, index, number, text, file, name, allocator);
    }
}

}  // namespace

// Purpose: Probably deletes the registry entries of patches that have been
// run (numbered sub keys whose "done" value is still 0) and the patches'
// files, at startup.
void __fastcall CConsoleThread_DeleteDonePatchKeys(void* /*self*/, void*, framework::CRegistryKey* key) {
    const std::uint8_t allocator = msvc6::AllocatorByteFrom(key, msvc6::LeftoverByte::High);
    msvc6::ObjectBytes<framework::CRegistryKey> sub{};
    sub->Construct();
    String file{};
    String name{};
    framework::MakeEmpty(&file, allocator);
    framework::MakeEmpty(&name, allocator);
    S3RE_TRY {
        WalkSubKeys(key, sub.get(), &file, &name, allocator);
        msvc6::String_Destroy(&name, nullptr);
        framework::CallEraseAndFree(&file);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::String_Destroy(&name, nullptr);
            msvc6::String_Destroy(&file, nullptr);
        }
        sub->Destroy();
    } S3RE_END;
}

using DeletePatchKeysFn = decltype(&CConsoleThread_DeleteDonePatchKeys);
S3RE_HOOK(0x00408f10, CConsoleThread_DeleteDonePatchKeys, DeletePatchKeysFn, Original_CConsoleThread_DeleteDonePatchKeys,
          CConsoleThread_DeleteDonePatchKeys);

}  // namespace s3re::game

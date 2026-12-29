// CConsoleThread::DeleteDonePatchKeys (0x00408f10, Dirk\Console.cpp; was
// App_sub_408f10, with its false start 0x409199, the loop's continuation):
// thiscall (const CRegistryKey* key) ret 4, `this` unused, void. Only
// caller 0x407c30 (the patch runner, "PATCH: Run %i"), with a key it has
// just opened. Probably removes the registry entries of patches that have
// been applied, and their files:
//
//   CRegistryKey sub (0x616430); strings file (-0x3c) and name (-0x28),
//   empty;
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

#include "game/framework/console_thread_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "registration.h"
#include "msvc6/string.h"
#include "system/files.h"
#include "system/handles.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"

#include <cstdint>

// Our replacements called here.
namespace s3re::msvc6 {
std::int32_t Crt_atoi(const char* text);  // ../msvc6/crt_misc.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here.

namespace {

using msvc6::String;

// The value names (std::string globals built at startup; by address).
const String* const kPatchDoneValue = &g_patchDoneValueName.get();
const String* const kPatchFileValue = &g_patchFileValueName.get();
const String* const kPatchValue7a7758 = &g_patchValue7a7758Name.get();

constexpr std::uint32_t kKeyNameBytes = 0x400;

const char* CStr(const String& s) { return s.ptr != nullptr ? s.ptr : g_stringNullBuffer.get(); }

// A temporary string: built by `fill` (it may throw), then erased and freed
// (normally and by the original's unwind actions).

// 0x40913a..0x40917b: DeleteFileA(g_gameFolder + file).
void DeleteFile(const String& file) {
    const String path = g_gameFolder.get() + file;
    RemoveFile(CStr(path));
}

// 0x408fdc..0x409180: the try block's body. Returns true when the key was
// deleted (the index stays).
bool HandleSubKey(framework::CRegistryKey* key, framework::CRegistryKey* sub, int number, const char* name) {
    if (number == 0 || sub->QueryDword(kPatchDoneValue) != 0) {
        return false;
    }
    sub->QueryDword(kPatchValue7a7758);  // (not used; without the value the patch is left alone)
    const String file = sub->QueryString(kPatchFileValue);
    sub->SetDword(kPatchDoneValue, 1);
    sub->Close();
    key->DeleteSubKey(name);
    DeleteFile(file);
    return true;
}

// The try block with its catch: the next index.
int TryHandleSubKey(framework::CRegistryKey* key, framework::CRegistryKey* sub, int index, int number,
                    const char* name) {
    try {
        if (HandleSubKey(key, sub, number, name)) {
            return index;
        }
    } catch (framework::CHResult* caught) {
        delete caught;
    }
    return index + 1;
}

void WalkSubKeys(framework::CRegistryKey* key) {
    framework::CRegistryKey sub;
    char text[kKeyNameBytes];
    int index = 0;
    while (index < static_cast<int>(key->GetSubKeyCount())) {
        std::uint32_t size = kKeyNameBytes;
        if ((key->EnumKey(index, text, &size, nullptr, nullptr, nullptr) & 0xFF) == 0) {
            ++index;
            continue;
        }
        const int number = msvc6::Crt_atoi(text);
        sub = key->GetSubKey(static_cast<std::uint32_t>(index));
        index = TryHandleSubKey(key, &sub, index, number, text);
    }
}

}  // namespace

// Purpose: Probably deletes the registry entries of patches that have been
// run (numbered sub keys whose "done" value is still 0) and the patches'
// files, at startup.
void CConsoleThread::DeleteDonePatchKeys(framework::CRegistryKey* key) {
    WalkSubKeys(key);
}

S3RE_METHOD(0x00408f10, CConsoleThread::DeleteDonePatchKeys);

}  // namespace s3re::game

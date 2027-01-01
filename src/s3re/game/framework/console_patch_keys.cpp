// The registry entries of patches that have been applied (the original's Dirk\Console.cpp).

#include "game/framework/console_thread_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "msvc6/format.h"
#include "registration.h"
#include "system/files.h"
#include "system/handles.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"

#include <cstdint>
#include <string>
#include <memory>

namespace s3re::game {

namespace {

const std::string* const kPatchDoneValue = &g_patchDoneValueName;
const std::string* const kPatchFileValue = &g_patchFileValueName;
const std::string* const kPatchValue7a7758 = &g_patchValue7a7758Name;

constexpr std::uint32_t kKeyNameBytes = 0x400;

void DeleteFile(const std::string& file) {
    const std::string path = g_gameFolder.get() + file;
    RemoveFile(path.c_str());
}

// Returns true when the key was deleted: the next one has moved to its index.
bool HandleSubKey(framework::CRegistryKey* key, framework::CRegistryKey* sub, int number, const char* name) {
    if (number == 0 || sub->QueryDword(kPatchDoneValue) != 0) {
        return false;
    }
    sub->QueryDword(kPatchValue7a7758);  // (not used; without the value the patch is left alone)
    const std::string file = sub->QueryString(kPatchFileValue);
    sub->SetDword(kPatchDoneValue, 1);
    sub->Close();
    key->DeleteSubKey(name);
    DeleteFile(file);
    return true;
}

// One sub key, errors ignored; returns the next index.
int TryHandleSubKey(framework::CRegistryKey* key, framework::CRegistryKey* sub, int index, int number,
                    const char* name) {
    try {
        if (HandleSubKey(key, sub, number, name)) {
            return index;
        }
    } catch (framework::CHResult* caught) {
        const std::unique_ptr<framework::CHResult> owned(caught);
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
        const int number = msvc6::NumberOf(text);
        sub = key->GetSubKey(static_cast<std::uint32_t>(index));
        index = TryHandleSubKey(key, &sub, index, number, text);
    }
}

}  // namespace

// Probably deletes the registry entries of patches that have been run (numbered sub keys whose "done" value is still 0)
// and the patches' files, at startup.
void CConsoleThread::DeleteDonePatchKeys(framework::CRegistryKey* key) { WalkSubKeys(key); }

S3RE_METHOD(0x00408f10, CConsoleThread::DeleteDonePatchKeys);

}  // namespace s3re::game

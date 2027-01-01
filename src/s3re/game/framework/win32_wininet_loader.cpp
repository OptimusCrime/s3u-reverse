// Loads wininet.dll once per process. A missing function ends the loading and marks it failed. Original bug kept:
// InternetCloseHandle's address is not checked.

#include "game/framework/win32_wininet_loader.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/program.h"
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
    {texts::kInternetGetLastResponseInfoA, &LastResponseInfoSlot, texts::kInternetGetLastResponseInfoANotFound, true},
    {texts::kFtpGetFileA, &FtpGetFileSlot, texts::kFtpGetFileANotFound, true},
};

void MarkFailed(const GameText& message) {
    DebugLog(message);
    g_wininetLoadFailed.get() = 1;
}

}  // namespace

// Loads wininet.dll and its functions the first time an Internet handle is made (for the lobby's Internet code); logs
// what is missing.
framework::CWininetLoader* Win32_CWininetLoader_Construct(framework::CWininetLoader* self) {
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

S3RE_FUNCTION(0x006182c0, Win32_CWininetLoader_Construct);

}  // namespace s3re::game

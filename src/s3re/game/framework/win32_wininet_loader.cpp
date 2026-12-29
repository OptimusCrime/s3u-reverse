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

}  // namespace s3re::game

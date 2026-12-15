// Menus::priv::CFTPThread::Main (0x00465520; Dirk\MenuNetThread.cpp, the
// VERIFYs name Dirk\MenuPrivTools.cpp; r21-part1; was Menu_sub_465520, with
// its false start 0x465e2d, the code after the inner catch). The thread
// body of the FTP download thread (vtable slot 5 of its Win32::CThread
// part, reached through the thunk 0x466220): thiscall on the CThread part
// (the object - 0xa8 is the CFTPThread, layout in ftp_thread_construct.cpp);
// EAX = 0.
//
//   Locals: CRegistryKey patches (0x616430) and patch; strings folder and
//   file (EH states 0..3). SetPriority(1) 0x60e9d0 on the CThread base.
//   try {                                                (states 4..47)
//     DebugLog("FTP: Run entered");
//     GetCurrentDirectoryA(0x400, saved) VERIFY(dwRetval != 0) (line 0x6d);
//     folder = g_gameFolder + (owner == 0 ? "Patches" : "Banner")
//     (0x401c70, the temporary erased 0x407b10 and freed);
//     unless SetCurrentDirectoryA(folder): VERIFY(CreateDirectoryA(folder,
//     0)) (bRetval, line 0x79); VERIFY(SetCurrentDirectoryA(saved)) (line
//     0x7c);
//     connection (+8).Open("Siedler3", 1, 0, 0, 0) 0x618a90; DebugLogs;
//     host == the patch server (compare 0x40a0e0): DebugLog, FTPConnect
//     0x618cf0 (host, 21, the server's user and password, 0), else
//     FTPConnect(host, 21, 0, 0, 0), both into a temporary: session (+0x18)
//     = it (0x6187c0), session +0x10 = its +0x10, ~CInternetHandle 0x618560;
//     DebugLog("FTP: Session opened");
//     for i < files.length (+0x64, unsigned):
//       progress (+0x88) += session +0x10 (0x49f4d0);
//       file = owner == 0 ? files[i] (IndexCheck 0x428c80) : "Banner.png";
//       a log text "FTP: FTPing from " + path + files[i] + " to " +
//       g_gameFolder + folder + "\" + file, built (0x408e50, 0x4077f0,
//       0x401c70) and dropped (the release DebugLog is gone);
//       session.GetFile(path + files[i], folder + "\" + file, 0, 0x80,
//       0x4000002) 0x619140; the temporaries erased and freed;
//       DebugLog("FTP: File received");
//       owner == 0: patches.Create(HKLM, g_ftpPatchesKeyPath, 0, 0,
//       KEY_ALL_ACCESS, 0, 0) 0x6164a0; id = 1; try { id =
//       patches.QueryDword("PatchId") 0x617c40 } catch (CHResult* e) {
//       delete e } (state 46); count = GetSubKeyCount 0x6171f0 + 1, id =
//       max(id, count) (signed); patches "PatchId" = id + 1 (0x618000);
//       name = sprintf("%i", id); DebugLog("PATCH: File installed in
//       registry with key %i, %s"); patch.Create(patches' HKEY 0x618250,
//       name, 0, 0, KEY_ALL_ACCESS, 0, 0); patch "FileName" =
//       string(file.c_str(), -1) (SetString 0x617eb0, by value),
//       "Installed" = 0, "Version" = sizes[i] (IndexCheck 0x428ee0);
//       Close 0x616b20 both;
//     session.Close(), connection.Close() 0x618580.
//   } catch (Win32::CHResult* e) {                       (states 48..54)
//     error (+0x90) = e +0x18 (0x613900); status (+0x94) = e's message
//     (0x613910) unless it is "", then e->Describe (slot 1); delete e
//     (slot 0 with 1).
//   }
//   done (+0x8c) = 1; file erased (0x407b10) and freed; folder erased
//   (inlined) and freed; ~CRegistryKey 0x616490 both.
// The VERIFYs: location = string("") through two temporaries, then
// ThrowWin32Error 0x610de0 (expression, file, line, GetLastError(),
// &location); the unwind destroys the location when the matching bit of a
// frame flag word is set.
// Unwinding (funcinfo 0x675320, 57 states): the temporaries as the map
// gives them (~string 0x401b60, _Tidy_free 0x401d20, the temporary session
// 0x464de0), mirrored with a state variable; the locals with __finally.
//
// Known differences (uninitialized frame bytes): the allocator bytes of
// folder, file, the location strings and the temporaries built from texts
// ([ebp-0x11] / [ebp-0x12] in the original) are 0 in ours, and so is the
// allocator byte of SetString's by-value argument (the original builds it
// over stack garbage); all are destroyed without being read.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/lobby_frames.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <intrin.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <type_traits>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void* __fastcall Win32_CInternetConnection_FTPConnect(void* self, void*, void* result, const char* server,
                                                      std::uint32_t port, const char* user, const char* password,
                                                      std::uint32_t flags);  // game/framework/win32_internet.cpp
void* __fastcall Win32_CInternetHandle_Assign(void* self, void*,
                                              void* other);                 // game/framework/win32_internet.cpp
std::uint32_t __fastcall Win32_CInternetHandle_Destroy(void* self, void*);  // game/framework/win32_internet.cpp
std::uint32_t __fastcall WCValOrderedVector_String_IndexCheck(::s3re::watcom::VectorBase* self, void*,
                                                              std::int32_t index);  // game/ui/ui_list_vectors.cpp
std::uint32_t __fastcall Win32_CFTPSession_GetFile(void* self, void*, const char* remote, const char* local,
                                                   std::uint32_t failIfExists, std::uint32_t attributes,
                                                   std::uint32_t flags);  // game/framework/win32_internet.cpp
std::uint32_t __fastcall Win32_CRegistryKey_QueryDword(framework::CRegistryKey* self, void*,
                                                       std::uint32_t name);  // game/framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Create(
    framework::CRegistryKey* self, void*, std::uint32_t parent, std::uint32_t subKey, std::uint32_t keyClass, std::uint32_t options,
    std::uint32_t sam, std::uint32_t security, std::uint32_t disposition);  // game/framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_GetSubKeyCount(framework::CRegistryKey* self,
                                                           void*);  // game/framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_SetDword(framework::CRegistryKey* self, void*, std::uint32_t name,
                                                     std::uint32_t value);  // game/framework/win32_registry.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);              // game/framework/folded_getters.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Close(framework::CRegistryKey* self, void*);       // game/framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CInternetConnection_Open(void* self, void*, const char* agent,
                                                        std::uint32_t accessType, const char* proxy,
                                                        const char* proxyBypass,
                                                        std::uint32_t flags);  // game/framework/win32_internet.cpp
std::uint32_t __fastcall GetMemberDword10(void* self, void*);                  // game/framework/folded_getters.cpp
std::uint32_t __fastcall Win32_CInternetHandle_Close(void* self, void*);       // game/framework/win32_internet.cpp
std::uint32_t __fastcall GetMemberDword18(void* self, void*);  // game/framework/win32_exception_copies.cpp
::s3re::msvc6::String* __fastcall GetMemberString1c(
    void* self, void*, ::s3re::msvc6::String* result);  // game/framework/win32_exception_copies.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
const char* __fastcall String_CStr(const ::s3re::msvc6::String* self, void*);  // msvc6/string_search.cpp
std::int32_t __fastcall String_CompareText(const ::s3re::msvc6::String* self, void*,
                                           const char* s);  // msvc6/string.cpp
}  // namespace s3re::msvc6
namespace s3re::game {
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const ::s3re::msvc6::String* location);  // game/framework/win32_throwers.cpp
std::uint32_t __fastcall Win32_CRegistryKey_SetString(framework::CRegistryKey* self, void*, std::uint32_t name,
                                                      ::s3re::msvc6::String value,
                                                      std::uint32_t expand);  // game/framework/win32_registry.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
void __cdecl Crt_sprintf();  // msvc6/crt_format.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

S3RE_CODE_CONSTANT std::uintptr_t kKeyConstruct = S3RE_CODE(0x00616430, Win32_CRegistryKey_Construct);   // Win32::CRegistryKey::CRegistryKey
S3RE_CODE_CONSTANT std::uintptr_t kKeyDestruct = S3RE_CODE(0x00616490, Win32_CRegistryKey_Destroy);    // Win32::CRegistryKey::~CRegistryKey
constexpr std::uintptr_t kKeyCreate = 0x006164a0;      // Win32::CRegistryKey::Create
constexpr std::uintptr_t kKeyClose = 0x00616b20;       // Win32::CRegistryKey::Close
constexpr std::uintptr_t kKeyHandle = 0x00618250;      // Folded_GetMember4 (the HKEY)
constexpr std::uintptr_t kQueryDword = 0x00617c40;     // Win32::CRegistryKey::QueryDword
constexpr std::uintptr_t kSetDword = 0x00618000;       // Win32::CRegistryKey::SetDword
constexpr std::uintptr_t kSetString = 0x00617eb0;      // Win32::CRegistryKey::SetString (a string by value)
constexpr std::uintptr_t kSubKeyCount = 0x006171f0;    // Win32::CRegistryKey::GetSubKeyCount
S3RE_CODE_CONSTANT std::uintptr_t kSetPriority = S3RE_CODE(0x0060e9d0, Win32_CThread_SetPriority);    // Win32::CThread::SetPriority
constexpr std::uintptr_t kOpen = 0x00618a90;           // Win32::CInternetConnection::Open
constexpr std::uintptr_t kFtpConnect = 0x00618cf0;     // Win32::CInternetConnection::FTPConnect (by value)
constexpr std::uintptr_t kHandleAssign = 0x006187c0;   // Win32::CInternetHandle::operator=
constexpr std::uintptr_t kHandleDestroy = 0x00618560;  // Win32::CInternetHandle::~CInternetHandle
S3RE_CODE_CONSTANT std::uintptr_t kHandleDestroyThunk = S3RE_CODE(0x00464de0, JmpThunk_464de0);  // JmpThunk_464de0 (the unwind action)
constexpr std::uintptr_t kHandleClose = 0x00618580;    // Win32::CInternetHandle::Close
constexpr std::uintptr_t kGetFile = 0x00619140;        // Win32::CFTPSession::GetFile
constexpr std::uintptr_t kSessionDword10 = 0x0049f4d0;  // GetMemberDword10 (the session's +0x10)
constexpr std::uintptr_t kExceptionCode = 0x00613900;   // GetMemberDword18 (CHResult's +0x18)
constexpr std::uintptr_t kExceptionMessage = 0x00613910;  // GetMemberString1c (CHResult's +0x1c, by value)
constexpr std::uintptr_t kStringIndex = 0x00428c80;    // WCValOrderedVector<String>::IndexCheck
constexpr std::uintptr_t kDwordIndex = 0x00428ee0;     // watcom::PtrVector::IndexCheck
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;  // Win32::ThrowWin32Error (fastcall)
constexpr std::uintptr_t kFromCharsN = 0x00401a10;     // std::string(const char*, n)
constexpr std::uintptr_t kConcatChars = 0x00401c70;    // std::string::string_concat_cstr (fastcall)
constexpr std::uintptr_t kConcatString = 0x004077f0;   // std::string::string_concat_string (fastcall)
constexpr std::uintptr_t kConcatCharsLeft = 0x00408e50;  // std::string::string_concat_cstr_left (fastcall)
constexpr std::uintptr_t kCompareText = 0x0040a0e0;    // std::string::compare_cstr
constexpr std::uintptr_t kCStr = 0x00411fc0;           // std::string::c_str
S3RE_CODE_CONSTANT std::uintptr_t kTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);       // std::string::_Tidy_free (unwind actions)
S3RE_CODE_CONSTANT std::uintptr_t kDestroy = S3RE_CODE(0x00401b60, String_Destroy);        // std::string::~string
constexpr std::uintptr_t kSprintf = 0x0061f27e;        // sprintf (CRT)

constexpr std::uint32_t kHkeyLocalMachine = 0x80000002u;
constexpr std::uint32_t kKeyAllAccess = KEY_ALL_ACCESS;
constexpr std::uint32_t kThreadPriorityAboveNormal = 1;
constexpr std::uint32_t kFtpPort = 21;
constexpr std::uint32_t kOpenPreconfig = 1;            // the access type passed to Open
constexpr std::uint32_t kFileAttributesNormal = 0x80;  // GetFile's attributes (FILE_ATTRIBUTE_NORMAL)
constexpr std::uint32_t kGetFileFlags = 0x4000002;     // raw-ok: INTERNET_FLAG_RELOAD | FTP_TRANSFER_TYPE_BINARY
constexpr std::uint32_t kLineGetDirectory = 0x6d;      // the VERIFYs' lines in MenuPrivTools.cpp
constexpr std::uint32_t kLineCreateDirectory = 0x79;
constexpr std::uint32_t kLineRestoreDirectory = 0x7c;
constexpr std::size_t kPathBytes = 0x400;
constexpr std::uint32_t kAll = 0xffffffffu;            // the literal -1 of the copies
constexpr std::int32_t kThreadPart = 0xa8;             // the CThread part's offset in CFTPThread

constexpr char kCHResultPointerName[] = ".PAVCHResult@Win32@@";

// Win32::CRegistryKey: its vtable and the HKEY.
struct RegistryKey {
    std::uint32_t vtable;
    std::uint32_t hkey;
};
static_assert(sizeof(RegistryKey) == 8);

// Win32::CInternetHandle (CFTPSession by value): 0x14 bytes, +0x10 copied
// by hand after operator=.
struct InternetHandle {
    std::uint32_t words[4];
    std::uint32_t unk10;
};
static_assert(sizeof(InternetHandle) == 0x14);

#pragma pack(push, 1)
struct FtpThreadView {
    std::uint32_t vbptr;              // +0x00
    std::uint8_t unk004[4];
    std::uint8_t connection[0x10];    // +0x08 Win32::CInternetConnection
    InternetHandle session;           // +0x18 Win32::CFTPSession
    std::uint32_t owner;              // +0x2c (0: patches; otherwise the lobby banner)
    String host;                      // +0x30
    String path;                      // +0x40
    VectorBase files;                 // +0x50 WCValOrderedVector<String>
    VectorBase versions;              // +0x6c the files' versions (registered with patches)
    std::uint32_t progress;           // +0x88
    std::uint8_t done;                // +0x8c
    std::uint8_t unk08d[3];
    std::uint32_t error;              // +0x90 the caught error's code
    String status;                    // +0x94
};
#pragma pack(pop)
static_assert(offsetof(FtpThreadView, session) == 0x18);
static_assert(offsetof(FtpThreadView, owner) == 0x2c);
static_assert(offsetof(FtpThreadView, files) == 0x50);
static_assert(offsetof(FtpThreadView, versions) == 0x6c);
static_assert(offsetof(FtpThreadView, done) == 0x8c);
static_assert(offsetof(FtpThreadView, status) == 0x94);

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

template <typename... Args>
std::uint32_t CallThis(std::uintptr_t address, const void* self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

template <typename Left, typename Right>
void CallConcat(std::uintptr_t address, String* result, Left left, Right right) {
    using Fn = void*(__fastcall*)(String*, std::uint32_t, std::uint32_t);
    reinterpret_cast<Fn>(address)(result, Word(left), Word(right));
}

// The same through our replacements, named at the call site with S3RE_CALL
// (game/call.h): the dword arguments become the replacement's parameter
// types (lobby_frames.h); EAX as a dword (nothing for a void replacement).
template <typename R, typename Self, typename... Params, typename... Args>
auto CallThis(R(__fastcall* fn)(Self, void*, Params...), const void* self, Args... args) {
    static_assert(sizeof...(Params) == sizeof...(Args), "the replacement's argument count");
    using lobby_frames::FromDword;
    if constexpr (std::is_void_v<R>) {
        fn(FromDword<Self>(Word(self)), nullptr, FromDword<Params>(static_cast<std::uint32_t>(args))...);
    } else {
        static_assert(sizeof(R) == sizeof(std::uint32_t), "EAX: the replacement returns a dword");
        return lobby_frames::ToDword(
            fn(FromDword<Self>(Word(self)), nullptr, FromDword<Params>(static_cast<std::uint32_t>(args))...));
    }
}

template <typename R, typename A, typename B, typename Left, typename Right>
void CallConcat(R(__fastcall* fn)(String*, A, B), String* result, Left left, Right right) {
    fn(result, lobby_frames::FromDword<A>(Word(left)), lobby_frames::FromDword<B>(Word(right)));
}

const char* CStr(const String* s) { return msvc6::detail::CStr(s); }
std::uint32_t Npos() { return msvc6::detail::Npos(); }
void Assign(String* target, const String* source) { msvc6::String_AssignSubstr(target, nullptr, source, 0, Npos()); }
void Tidy(String* s) { msvc6::String_Tidy(s, nullptr, 1); }
void Erase(String* s) { msvc6::String_Erase(s, nullptr, 0, Npos()); }

// The locals of the frame (the original's EBP offsets in the comments).
struct Frame {
    FtpThreadView* thread;
    RegistryKey patches;          // -0x48
    RegistryKey patch;            // -0x60
    String folder;                // -0x58
    String file;                  // -0x78
    String location;              // -0x2c (also the last log temporary)
    String fromText;              // -0x88 (also the local path)
    String copy;                  // -0x40 (also folder + "\", the caught message)
    String bannerName;            // -0x98
    String log1;                  // -0xb4 "FTP: FTPing from " + path
    String log2;                  // -0x104 + files[i]
    String log3;                  // -0xf4 + " to "
    String log4;                  // -0xd4 + g_gameFolder
    String log5;                  // -0xc4 + folder
    String log6;                  // -0xe4 + "\"
    String remote;                // -0x114 path + files[i]
    InternetHandle connected;     // -0x9c
    std::uint32_t verifyFlags;    // -0x18 (the VERIFYs' bits)
    volatile int state;           // the EH state
};

enum Action : std::uint8_t { kNone, kTidyFreeSlot, kDestroySlot, kDestroyIfFlag, kDestroyHandle };
enum Slot : std::uint8_t {
    kLocation, kFromText, kCopy, kBannerName, kLog1, kLog2, kLog3, kLog4, kLog5, kLog6, kRemote, kNoSlot
};
struct BodyUnwind {
    int toState;
    Action action;
    Slot slot;
    std::uint32_t flag;
};

// funcinfo 0x675320, states 5..47 (4: the try block).
constexpr BodyUnwind kBodyUnwind[] = {
    {4, kTidyFreeSlot, kLocation, 0},   // 5
    {5, kTidyFreeSlot, kFromText, 0},   // 6
    {6, kTidyFreeSlot, kCopy, 0},       // 7
    {4, kDestroyIfFlag, kLocation, 1},  // 8
    {4, kTidyFreeSlot, kLocation, 0},   // 9
    {4, kDestroySlot, kLocation, 0},    // 10
    {4, kTidyFreeSlot, kLocation, 0},   // 11
    {4, kDestroySlot, kLocation, 0},    // 12
    {4, kTidyFreeSlot, kLocation, 0},   // 13
    {4, kTidyFreeSlot, kLocation, 0},   // 14
    {14, kTidyFreeSlot, kFromText, 0},  // 15
    {15, kTidyFreeSlot, kCopy, 0},      // 16
    {4, kDestroyIfFlag, kLocation, 2},  // 17
    {4, kTidyFreeSlot, kLocation, 0},   // 18
    {4, kTidyFreeSlot, kLocation, 0},   // 19
    {19, kTidyFreeSlot, kFromText, 0},  // 20
    {20, kTidyFreeSlot, kCopy, 0},      // 21
    {4, kDestroyIfFlag, kLocation, 4},  // 22
    {4, kTidyFreeSlot, kLocation, 0},   // 23
    {4, kDestroyHandle, kNoSlot, 0},    // 24
    {4, kDestroyHandle, kNoSlot, 0},    // 25
    {4, kTidyFreeSlot, kBannerName, 0}, // 26
    {4, kDestroySlot, kLog1, 0},        // 27
    {27, kDestroySlot, kLog2, 0},       // 28
    {28, kDestroySlot, kLog3, 0},       // 29
    {29, kDestroySlot, kLog4, 0},       // 30
    {30, kDestroySlot, kLog5, 0},       // 31
    {31, kDestroySlot, kLog6, 0},       // 32
    {32, kTidyFreeSlot, kLocation, 0},  // 33
    {31, kTidyFreeSlot, kLog6, 0},      // 34
    {30, kTidyFreeSlot, kLog5, 0},      // 35
    {29, kTidyFreeSlot, kLog4, 0},      // 36
    {28, kTidyFreeSlot, kLog3, 0},      // 37
    {27, kTidyFreeSlot, kLog2, 0},      // 38
    {4, kTidyFreeSlot, kLog1, 0},       // 39
    {4, kDestroySlot, kCopy, 0},        // 40
    {40, kDestroySlot, kFromText, 0},   // 41
    {41, kDestroySlot, kRemote, 0},     // 42
    {41, kTidyFreeSlot, kRemote, 0},    // 43
    {40, kTidyFreeSlot, kFromText, 0},  // 44
    {4, kTidyFreeSlot, kCopy, 0},       // 45
    {4, kNone, kNoSlot, 0},             // 46 (the inner try block)
    {4, kNone, kNoSlot, 0},             // 47 (its catch)
};
constexpr int kFirstBodyState = 5;
constexpr int kTryState = 4;

String* SlotString(Frame& f, Slot slot) {
    String* const slots[] = {&f.location, &f.fromText, &f.copy, &f.bannerName, &f.log1, &f.log2,
                             &f.log3,     &f.log4,     &f.log5, &f.log6,       &f.remote};
    return slots[slot];
}

// The unwinding of the try block's body, down to the try state.
void UnwindBody(Frame& f) {
    int state = f.state;
    while (state > kTryState) {
        const BodyUnwind& entry = kBodyUnwind[state - kFirstBodyState];
        switch (entry.action) {
            case kTidyFreeSlot:
                CallThis(S3RE_CALL(kTidyFree, msvc6::String_TidyFree), SlotString(f, entry.slot));
                break;
            case kDestroySlot:
                CallThis(S3RE_CALL(kDestroy, msvc6::String_Destroy), SlotString(f, entry.slot));
                break;
            case kDestroyIfFlag:
                if ((f.verifyFlags & entry.flag) != 0) {
                    CallThis(S3RE_CALL(kDestroy, msvc6::String_Destroy), SlotString(f, entry.slot));
                }
                break;
            case kDestroyHandle:
                CallThis(kHandleDestroyThunk, &f.connected);
                break;
            case kNone:
                break;
        }
        state = entry.toState;
    }
    f.state = kTryState;
}

// VERIFY(expression) failed (states first .. first + 3): location =
// string(string("")) through two temporaries, then ThrowWin32Error.
[[noreturn]] void VerifyFailed(Frame& f, const GameText& expression, std::uint32_t line, std::uint32_t flag,
                               int first) {
    const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
    framework::MakeEmpty(&f.location, allocator);
    f.state = first;
    msvc6::String_FromText(&f.fromText, nullptr, texts::kEmpty.c_str(), &allocator);
    f.state = first + 1;
    msvc6::String_FromSubstr(&f.copy, nullptr, &f.fromText, 0, kAll, &allocator);
    f.state = first + 2;
    Assign(&f.location, &f.copy);
    f.state = first + 1;
    Tidy(&f.copy);
    f.state = first;
    Tidy(&f.fromText);
    f.verifyFlags |= flag;
    f.state = first + 3;
    const std::uint32_t error = g_importGetLastError.get()();
    using ThrowFn = void(__fastcall*)(const char*, const char*, std::uint32_t, std::uint32_t, const String*);
    S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(expression.c_str(), texts::kMenuPrivToolsFile.c_str(), line,
                                                       error, &f.location);
    __assume(0);
}

// 0x4656a6..0x465746: folder = g_gameFolder + name, through a temporary
// (states `built` and `built + 1`).
void BuildFolder(Frame& f, const GameText& name, int built) {
    CallConcat(S3RE_CALL(kConcatChars, msvc6::String_ConcatChars), &f.location, &g_gameFolder.get(), name.c_str());
    f.state = built;
    Assign(&f.folder, &f.location);
    f.state = built + 1;
    Erase(&f.location);
    f.state = kTryState;
    Tidy(&f.location);
}

// 0x4659a6..0x465a43: session = FTPConnect(...) through a temporary.
void Connect(Frame& f, const char* user, const char* password, int assigning) {
    FtpThreadView* const t = f.thread;
    CallThis(S3RE_CALL(kFtpConnect, Win32_CInternetConnection_FTPConnect), t->connection, Word(&f.connected),
             Word(CStr(&t->host)), kFtpPort, Word(user), Word(password), 0);
    f.state = assigning;
    CallThis(S3RE_CALL(kHandleAssign, Win32_CInternetHandle_Assign), &t->session, Word(&f.connected));
    f.state = kTryState;
    t->session.unk10 = f.connected.unk10;
    CallThis(S3RE_CALL(kHandleDestroy, Win32_CInternetHandle_Destroy), &f.connected);
}

const String* FileName(FtpThreadView* t, std::uint32_t index) {
    const std::uint32_t at =
        CallThis(S3RE_CALL(kStringIndex, WCValOrderedVector_String_IndexCheck), &t->files, index);
    return reinterpret_cast<const String*>(static_cast<std::uintptr_t>(t->files.data)) + at;
}

// 0x465b06..0x465cbf: the log text, built and dropped (states 27..39).
void BuildLogText(Frame& f, std::uint32_t index) {
    FtpThreadView* const t = f.thread;
    const String* const name = FileName(t, index);
    CallConcat(S3RE_CALL(kConcatCharsLeft, msvc6::String_ConcatCharsLeft), &f.log1, texts::kFtpFtpingFrom.c_str(),
               &t->path);
    f.state = 27;
    CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &f.log2, &f.log1, name);
    f.state = 28;
    CallConcat(S3RE_CALL(kConcatChars, msvc6::String_ConcatChars), &f.log3, &f.log2, texts::kFtpTo.c_str());
    f.state = 29;
    CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &f.log4, &f.log3, &g_gameFolder.get());
    f.state = 30;
    CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &f.log5, &f.log4, &f.folder);
    f.state = 31;
    CallConcat(S3RE_CALL(kConcatChars, msvc6::String_ConcatChars), &f.log6, &f.log5, texts::kBackslash.c_str());
    f.state = 32;
    CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &f.location, &f.log6, &f.file);
    f.state = 33;
    String* const built[] = {&f.location, &f.log6, &f.log5, &f.log4, &f.log3, &f.log2, &f.log1};
    const int erasing[] = {33, 34, 35, 36, 37, 38, 39};
    const int freeing[] = {32, 31, 30, 29, 28, 27, kTryState};
    for (int k = 0; k < 7; ++k) {
        f.state = erasing[k];
        Erase(built[k]);
        f.state = freeing[k];
        Tidy(built[k]);
    }
}

// 0x465cc4..0x465db1: the download (states 40..45).
void Download(Frame& f, std::uint32_t index) {
    FtpThreadView* const t = f.thread;
    CallConcat(S3RE_CALL(kConcatChars, msvc6::String_ConcatChars), &f.copy, &f.folder, texts::kBackslash.c_str());
    f.state = 40;
    CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &f.fromText, &f.copy, &f.file);
    f.state = 41;
    const char* const local = CStr(&f.fromText);
    CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &f.remote, &t->path, FileName(t, index));
    f.state = 42;
    CallThis(S3RE_CALL(kGetFile, Win32_CFTPSession_GetFile), &t->session, Word(CStr(&f.remote)), Word(local), 0,
             kFileAttributesNormal, kGetFileFlags);
    f.state = 43;
    Erase(&f.remote);
    f.state = 41;
    Tidy(&f.remote);
    f.state = 44;
    Erase(&f.fromText);
    f.state = 40;
    Tidy(&f.fromText);
    f.state = 45;
    Erase(&f.copy);
    f.state = kTryState;
    Tidy(&f.copy);
}

int CatchCHResult(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCHResultPointer, kCHResultPointerName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// 0x465df8..0x465e2a: the patches' last id, 1 when it can't be read.
std::int32_t ReadPatchId(Frame& f) {
    std::int32_t id = 1;
    void* caught = nullptr;
    f.state = 46;
    __try {
        id = static_cast<std::int32_t>(CallThis(S3RE_CALL(kQueryDword, Win32_CRegistryKey_QueryDword), &f.patches,
                                                Word(&g_ftpPatchIdValueName.get())));
    } __except (CatchCHResult(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
    f.state = kTryState;
    return id;
}

// 0x465dcf..0x465f09: a downloaded patch recorded in the registry.
void RegisterPatch(Frame& f, std::uint32_t index) {
    CallThis(S3RE_CALL(kKeyCreate, Win32_CRegistryKey_Create), &f.patches, kHkeyLocalMachine,
             Word(CStr(&g_ftpPatchesKeyPath.get())), 0, 0, kKeyAllAccess, 0, 0);
    std::int32_t id = ReadPatchId(f);
    const std::int32_t count = static_cast<std::int32_t>(CallThis(
                                   S3RE_CALL(kSubKeyCount, Win32_CRegistryKey_GetSubKeyCount), &f.patches)) +
                               1;
    if (count > id) {
        id = count;
    }
    CallThis(S3RE_CALL(kSetDword, Win32_CRegistryKey_SetDword), &f.patches, Word(&g_ftpPatchIdValueName.get()),
             static_cast<std::uint32_t>(id + 1));
    char name[kPathBytes];
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, int(__cdecl*)(char*, const char*, std::int32_t))(
        name, texts::kIntFormat.c_str(), id);
    GameDebugLog(texts::kPatchInstalledLog, id, name);
    CallThis(S3RE_CALL(kKeyCreate, Win32_CRegistryKey_Create), &f.patch,
             CallThis(S3RE_CALL(kKeyHandle, Folded_GetMember4), &f.patches), Word(name), 0, 0, kKeyAllAccess, 0,
             0);
    // SetString(name, string(file.c_str(), -1), 0): the argument built in
    // place (the callee destroys it).
    const auto text = reinterpret_cast<const char*>(
        static_cast<std::uintptr_t>(CallThis(S3RE_CALL(kCStr, msvc6::String_CStr), &f.file)));
    String value;
    value.allocator = 0;  // the original's: stack garbage
    CallThis(S3RE_CALL(kFromCharsN, msvc6::String_FromChars), &value, Word(text), kAll);
    S3RE_CALL(kSetString, Win32_CRegistryKey_SetString)(reinterpret_cast<framework::CRegistryKey*>(&f.patch), nullptr,
                                                        Word(&g_ftpFileNameValueName.get()), value, 0);
    CallThis(S3RE_CALL(kSetDword, Win32_CRegistryKey_SetDword), &f.patch, Word(&g_ftpInstalledValueName.get()), 0);
    FtpThreadView* const t = f.thread;
    const std::uint32_t at = CallThis(S3RE_CALL(kDwordIndex, watcom::PtrVector_Index), &t->versions, index);
    const std::uint32_t version = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(t->versions.data))[at];
    CallThis(S3RE_CALL(kSetDword, Win32_CRegistryKey_SetDword), &f.patch, Word(&g_ftpVersionValueName.get()),
             version);
    CallThis(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), &f.patch);
    CallThis(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), &f.patches);
}

// 0x4655a2..0x465f2d: the try block's body.
void Body(Frame& f) {
    FtpThreadView* const t = f.thread;
    f.state = kTryState;
    GameDebugLog(texts::kFtpRunEntered);
    char saved[kPathBytes];
    if (g_importGetCurrentDirectoryA.get()(kPathBytes, saved) == 0) {
        VerifyFailed(f, texts::kVerifyDwRetval, kLineGetDirectory, 1, 5);
    }
    if (t->owner == 0) {
        BuildFolder(f, texts::kPatchesFolderName, 10);
    } else {
        BuildFolder(f, texts::kBannerFolderName, 12);
    }
    if (g_importSetCurrentDirectoryA.get()(CStr(&f.folder)) == 0 &&
        g_importCreateDirectoryA.get()(CStr(&f.folder), nullptr) == 0) {
        VerifyFailed(f, texts::kVerifyBRetval, kLineCreateDirectory, 2, 14);
    }
    if (g_importSetCurrentDirectoryA.get()(saved) == 0) {
        VerifyFailed(f, texts::kVerifyBRetval, kLineRestoreDirectory, 4, 19);
    }

    CallThis(S3RE_CALL(kOpen, Win32_CInternetConnection_Open), t->connection, Word(texts::kSiedler3Agent.c_str()),
             kOpenPreconfig, 0, 0, 0);
    GameDebugLog(texts::kFtpConnectionEstablished);
    GameDebugLog(texts::kFtpConnecting, CStr(&t->host));
    if (CallThis(S3RE_CALL(kCompareText, msvc6::String_CompareText), &t->host,
                 Word(texts::kFtpPatchServer.c_str())) == 0) {
        GameDebugLog(texts::kFtpUsingPassword);
        Connect(f, texts::kFtpPatchUser.c_str(), texts::kFtpPatchPassword.c_str(), 24);
    } else {
        Connect(f, nullptr, nullptr, 25);
    }
    GameDebugLog(texts::kFtpSessionOpened);

    for (std::uint32_t i = 0; i < t->files.length; ++i) {
        t->progress += CallThis(S3RE_CALL(kSessionDword10, GetMemberDword10), &t->session);
        if (t->owner == 0) {
            Assign(&f.file, FileName(t, i));
        } else {
            const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
            msvc6::String_FromText(&f.bannerName, nullptr, texts::kBannerFileName.c_str(), &allocator);
            f.state = 26;
            Assign(&f.file, &f.bannerName);
            f.state = kTryState;
            Tidy(&f.bannerName);
        }
        BuildLogText(f, i);
        Download(f, i);
        GameDebugLog(texts::kFtpFileReceived);
        if (t->owner == 0) {
            RegisterPatch(f, i);
        }
    }
    CallThis(S3RE_CALL(kHandleClose, Win32_CInternetHandle_Close), &t->session);
    CallThis(S3RE_CALL(kHandleClose, Win32_CInternetHandle_Close), t->connection);
}

// 0x465fee..0x46610c: the catch block (states 48..54); the message
// temporary is `copy`.
void OnError(Frame& f, void* caught) {
    FtpThreadView* const t = f.thread;
    const auto error = reinterpret_cast<std::uintptr_t>(caught);
    String* const message = &f.copy;
    int state = 48;
    __try {
        t->error = CallThis(S3RE_CALL(kExceptionCode, GetMemberDword18), caught);
        CallThis(S3RE_CALL(kExceptionMessage, GetMemberString1c), caught, Word(message));
        state = 49;
        const bool empty = CallThis(S3RE_CALL(kCompareText, msvc6::String_CompareText), message,
                                    Word(texts::kEmpty.c_str())) == 0;
        state = 50;
        Erase(message);
        state = 48;
        Tidy(message);
        String* text;
        if (empty) {
            using DescribeFn = String*(__fastcall*)(std::uintptr_t, void*, String*);
            const auto* vtable = *reinterpret_cast<const std::uintptr_t* const*>(error);
            text = reinterpret_cast<DescribeFn>(vtable[1])(error, nullptr, message);
            state = 51;
        } else {
            text = reinterpret_cast<String*>(static_cast<std::uintptr_t>(
                CallThis(S3RE_CALL(kExceptionMessage, GetMemberString1c), caught, Word(message))));
            state = 53;
        }
        Assign(&t->status, text);
        state = empty ? 52 : 54;
        Erase(message);
        state = 48;
        Tidy(message);
    } __finally {
        if (AbnormalTermination() && state > 48) {
            CallThis(state % 2 == 1 ? kDestroy : kTidyFree, message);  // 49, 51, 53: ~string; 50, 52, 54: _Tidy_free
        }
    }
    msvc6::DeleteCaughtException(caught);
}

// The try block with its catch (states 4..54).
void TryBody(Frame& f) {
    void* caught = nullptr;
    __try {
        __try {
            Body(f);
        } __finally {
            if (AbnormalTermination()) {
                UnwindBody(f);
            }
        }
    } __except (CatchCHResult(GetExceptionInformation()->ExceptionRecord, &caught)) {
        OnError(f, caught);
    }
}

// With the locals made (state 3).
void RunWithLocals(Frame& f) {
    FtpThreadView* const t = f.thread;
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(t);
    const auto displacement = reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(t->vbptr))[1];
    CallThis(kSetPriority, reinterpret_cast<const void*>(base + static_cast<std::uintptr_t>(displacement)),
             kThreadPriorityAboveNormal);
    TryBody(f);
    t->done = 1;
    // file: erase (out of line), then free (state 55: _Tidy_free).
    __try {
        Erase(&f.file);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(kTidyFree, &f.file);
        }
    }
    Tidy(&f.file);
}

}  // namespace

// Purpose: The FTP download thread's body: downloads the listed files from
// the FTP server (patches into "Patches", the lobby banner into "Banner"),
// records each downloaded patch in the registry for the patch runner, and
// leaves the error and status text for the dialog showing the download.
std::uint32_t __fastcall CFTPThread_Main(void* threadPart, void*) {
    Frame f{};
    f.thread = reinterpret_cast<FtpThreadView*>(reinterpret_cast<std::uintptr_t>(threadPart) - kThreadPart);
    f.state = -1;
    CallThis(kKeyConstruct, &f.patches);
    __try {
        CallThis(kKeyConstruct, &f.patch);
        __try {
            const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
            framework::MakeEmpty(&f.folder, allocator);
            __try {
                framework::MakeEmpty(&f.file, allocator);
                __try {
                    RunWithLocals(f);
                } __finally {
                    if (AbnormalTermination()) {
                        CallThis(kDestroy, &f.file);
                    }
                }
                // folder: split, erase (inlined), then free (state 56: _Tidy_free).
                __try {
                    msvc6::detail::Erase(&f.folder, 0, Npos());
                } __finally {
                    if (AbnormalTermination()) {
                        CallThis(kTidyFree, &f.folder);
                    }
                }
                Tidy(&f.folder);
            } __finally {
                if (AbnormalTermination()) {
                    CallThis(kDestroy, &f.folder);
                }
            }
        } __finally {
            CallThis(kKeyDestruct, &f.patch);
        }
    } __finally {
        CallThis(kKeyDestruct, &f.patches);
    }
    return 0;
}

using FtpMainFn = std::uint32_t(__fastcall*)(void* threadPart, void* edx);
S3RE_HOOK(0x00465520, CFTPThread_Main, FtpMainFn, Original_CFTPThread_Main, CFTPThread_Main);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the registry, internet and thread members, ThrowWin32Error and the
// directory imports are recording fakes answering from the case's seed and
// the call's index; most of them sometimes throw a Win32::CHResult* (a
// scene object with its own deleting destructor and Describe, an error
// code and a message, sometimes empty) or another exception. The string
// members, IndexCheck, the exception's accessors and sprintf stay real
// (scene heap); g_gameFolder is a scene string during a run. The thread is
// in the scene: the host (sometimes the patch server), path, files and
// versions random. Compared: the call log (texts by contents), DebugLog,
// the heap, the scene and how the run ended.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kVbTable = 0x10;
constexpr std::size_t kExceptionVtable = 0x20;
constexpr std::size_t kException = 0x40;
constexpr std::size_t kThread = 0x100;
constexpr std::size_t kFolderOffset = 0x280;
constexpr std::size_t kFolderText = 0x2a0;
constexpr std::size_t kHostText = 0x300;
constexpr std::size_t kPathText = 0x340;
constexpr std::size_t kStatusText = 0x380;
constexpr std::size_t kMessageText = 0x3c0;
constexpr std::size_t kFiles = 0x400;
constexpr std::size_t kFileTexts = 0x500;
constexpr std::size_t kVersions = 0x700;
constexpr std::uint32_t kMaxFiles = 4;

struct FtpCase {
    std::uint32_t seed = 0;
    std::uint32_t throwAt = 0;
    bool foreign = false;
    std::uint32_t failEvery = 0;  // 0: no failing directory calls
};
FtpCase g_case;
std::uint32_t g_calls = 0;
constexpr std::uintptr_t kCrtCodeStart = 0x0061e000;  // the statically linked CRT, to the end of .text
constexpr std::uintptr_t kCrtCodeEnd = 0x00655000;  // raw-ok: the end of .text (a code range)
GetLastErrorImport g_realGetLastError = nullptr;

std::uint32_t Hash(std::uint32_t k) {
    std::uint32_t h = g_case.seed ^ (k * 0x9E3779B9u);
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}

std::uint32_t TextHash(const char* text) {
    if (text == nullptr) {
        return 0;
    }
    std::uint32_t h = 2166136261u;
    for (; *text != 0; ++text) {
        h = (h ^ static_cast<std::uint8_t>(*text)) * 16777619u;
    }
    return h;
}

std::uint32_t N(std::uint32_t value) { return scene::Norm(value); }
std::uint32_t N(const void* p) { return scene::Norm(Word(p)); }

[[noreturn]] void ThrowSceneObject(std::uintptr_t info, std::uint32_t code) {
    scene::Put32(kException, scene::SceneAt(kExceptionVtable));
    scene::Put32(kException + 0x18, code);
    void* thrown = scene::ScenePtr(kException);
    S3RE_CALL(0x0061f027, msvc6::Crt_CxxThrowException)(&thrown, reinterpret_cast<const void*>(info));
    __assume(0);
}

std::uint32_t Step(std::initializer_list<std::uint32_t> words, bool mayThrow = false) {
    const std::uint32_t index = ++g_calls;
    scene::Log({0xca110000u | index});
    scene::Log(words);
    const std::uint32_t h = Hash(index);
    if (mayThrow && (index == g_case.throwAt || h % 97 == 0)) {
        ThrowSceneObject(g_case.foreign && index == g_case.throwAt ? throw_info::kCOutOfMemory
                                                                    : throw_info::kCHResultPointer,
                         h);
    }
    return h;
}

std::uint32_t __fastcall FakeKeyConstruct(RegistryKey* self, void*) {
    Step({1, N(self)});
    self->vtable = 0x4b455931u;
    self->hkey = 0;
    return Word(self);
}
std::uint32_t __fastcall FakeKeyDestruct(RegistryKey* self, void*) { return Step({2, N(self), self->vtable, self->hkey}); }
std::uint32_t __fastcall FakeKeyCreate(RegistryKey* self, void*, std::uint32_t parent, const char* path,
                                       std::uint32_t a, std::uint32_t b, std::uint32_t access, std::uint32_t c,
                                       std::uint32_t d) {
    const std::uint32_t h = Step({3, N(self), parent, TextHash(path), a, b, access, c, d}, true);
    self->hkey = h | 1;
    return h;
}
std::uint32_t __fastcall FakeKeyClose(RegistryKey* self, void*) { return Step({4, N(self), self->hkey}, true); }
std::uint32_t __fastcall FakeKeyHandle(RegistryKey* self, void*) {
    Step({5, N(self)});
    return self->hkey;
}
std::uint32_t __fastcall FakeQueryDword(RegistryKey* self, void*, const String* name) {
    const std::uint32_t h = Step({6, N(self), self->hkey, N(name)}, true);
    return h % 3 == 0 ? h : h % 9;
}
std::uint32_t __fastcall FakeSetDword(RegistryKey* self, void*, const String* name, std::uint32_t value) {
    return Step({7, N(self), self->hkey, N(name), value}, true);
}
std::uint32_t __fastcall FakeSetString(RegistryKey* self, void*, const String* name, String value,
                                       std::uint32_t expand) {
    std::uint32_t h = 0;
    __try {
        h = Step({8, N(self), self->hkey, N(name), TextHash(CStr(&value)), value.len, expand}, true);
    } __finally {
        framework::EraseAndFree(&value);  // the by-value argument dies in the callee
    }
    return h;
}
std::uint32_t __fastcall FakeSubKeyCount(RegistryKey* self, void*) {
    const std::uint32_t h = Step({9, N(self), self->hkey}, true);
    return h % 4 == 0 ? h : h % 12;
}
std::uint32_t __fastcall FakeSetPriority(void* self, void*, std::uint32_t priority) {
    return Step({10, N(self), priority}, true);
}
std::uint32_t __fastcall FakeOpen(void* self, void*, const char* agent, std::uint32_t a, std::uint32_t b,
                                  std::uint32_t c, std::uint32_t d) {
    return Step({11, N(self), TextHash(agent), a, b, c, d}, true);
}
InternetHandle* __fastcall FakeFtpConnect(void* self, void*, InternetHandle* out, const char* host, std::uint32_t port,
                                          const char* user, const char* password, std::uint32_t flags) {
    const std::uint32_t h =
        Step({12, N(self), N(out), TextHash(host), port, TextHash(user), TextHash(password), flags}, true);
    for (std::uint32_t k = 0; k < 4; ++k) {
        out->words[k] = Hash(h + k);
    }
    out->unk10 = h % 5 == 0 ? h : h % 100000;
    return out;
}
InternetHandle* __fastcall FakeHandleAssign(InternetHandle* self, void*, const InternetHandle* other) {
    Step({13, N(self), N(other), other->words[0], other->words[1], other->unk10}, true);
    for (std::uint32_t k = 0; k < 4; ++k) {
        self->words[k] = other->words[k] ^ 0x5a5a5a5au;
    }
    return self;
}
std::uint32_t __fastcall FakeHandleDestroy(InternetHandle* self, void*) {
    return Step({14, N(self), self->words[0], self->words[1], self->words[2], self->words[3], self->unk10});
}
std::uint32_t __fastcall FakeHandleClose(void* self, void*) { return Step({15, N(self)}, true); }
std::uint32_t __fastcall FakeGetFile(void* self, void*, const char* remote, const char* local, std::uint32_t a,
                                     std::uint32_t b, std::uint32_t c) {
    return Step({16, N(self), TextHash(remote), TextHash(local), a, b, c}, true);
}
void __fastcall FakeThrowWin32Error(const char* expression, const char* file, std::uint32_t line, std::uint32_t code,
                                    const String* location) {
    Step({17, Word(expression), Word(file), line, code, TextHash(CStr(location)), location->len});
    ThrowSceneObject(throw_info::kCHResultPointer, code);
}
// The scene exception's deleting destructor and Describe (slots 0 and 1).
void* __fastcall FakeExceptionDelete(void* self, void*, std::uint32_t flags) {
    Step({18, N(self), flags});
    return self;
}
String* __fastcall FakeDescribe(void* self, void*, String* out) {
    const std::uint32_t h = Step({19, N(self), N(out)}, true);
    char text[16];
    std::snprintf(text, sizeof(text), "e%08x", h);
    out->allocator = 0;
    msvc6::String_FromChars(out, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
    return out;
}
std::uint32_t __stdcall FakeGetLastError() {
    // The game's CRT (its C++ frame handler) also calls GetLastError
    // through the import slot: those calls pass through.
    const auto caller = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
    if (caller >= kCrtCodeStart && caller < kCrtCodeEnd) {
        return g_realGetLastError();
    }
    return Step({20}) % 7;
}
bool Fails(std::uint32_t h) { return g_case.failEvery != 0 && h % g_case.failEvery == 0; }
std::uint32_t __stdcall FakeGetCurrentDirectory(std::uint32_t size, char* buffer) {
    const std::uint32_t h = Step({21, size});
    if (Fails(h)) {
        return 0;
    }
    const int n = std::snprintf(buffer, size, "C:\\dir%u", h % 1000);
    return static_cast<std::uint32_t>(n);
}
int __stdcall FakeSetCurrentDirectory(const char* path) {
    return Fails(Step({22, TextHash(path)})) ? 0 : 1;
}
int __stdcall FakeCreateDirectory(const char* path, void* security) {
    return Fails(Step({23, TextHash(path), N(security)})) ? 0 : 1;
}

template <typename T>
void SetImport(const GameGlobal<T>& slot, T value) {
    DWORD old = 0;
    VirtualProtect(&slot.get(), sizeof(value), PAGE_READWRITE, &old);
    slot.get() = value;
    VirtualProtect(&slot.get(), sizeof(value), old, &old);
}

struct SavedImports {
    GetLastErrorImport lastError = g_importGetLastError.get();
    GetCurrentDirectoryAImport getDirectory = g_importGetCurrentDirectoryA.get();
    SetCurrentDirectoryAImport setDirectory = g_importSetCurrentDirectoryA.get();
    CreateDirectoryAImport createDirectory = g_importCreateDirectoryA.get();
};

void InstallImports() {
    g_realGetLastError = g_importGetLastError.get();
    SetImport<GetLastErrorImport>(g_importGetLastError, &FakeGetLastError);
    SetImport<GetCurrentDirectoryAImport>(g_importGetCurrentDirectoryA, &FakeGetCurrentDirectory);
    SetImport<SetCurrentDirectoryAImport>(g_importSetCurrentDirectoryA, &FakeSetCurrentDirectory);
    SetImport<CreateDirectoryAImport>(g_importCreateDirectoryA, &FakeCreateDirectory);
}

void RestoreImports(const SavedImports& saved) {
    SetImport(g_importGetLastError, saved.lastError);
    SetImport(g_importGetCurrentDirectoryA, saved.getDirectory);
    SetImport(g_importSetCurrentDirectoryA, saved.setDirectory);
    SetImport(g_importCreateDirectoryA, saved.createDirectory);
}

void PutVector(test::Rng& fill, std::size_t offset, std::size_t data, std::uint32_t length) {
    VectorBase v{};
    v.vtable = fill.Next32();
    v.unk04 = 0;
    v.data = scene::SceneAt(data);
    v.capacity = length + fill.Below(3);
    v.filled = static_cast<std::int32_t>(length);
    v.length = length;
    v.grow = 5;
    std::memcpy(scene::ScenePtr(offset), &v, sizeof(v));
}

void Prepare(test::Rng& fill) {
    std::uint8_t* s = scene::Current().scene;
    fill.Fill(s, scene::kSceneBytes);
    scene::Put32(kVbTable + 4, static_cast<std::uint32_t>(kThreadPart));
    scene::Put32(kExceptionVtable, Word(reinterpret_cast<const void*>(&FakeExceptionDelete)));
    scene::Put32(kExceptionVtable + 4, Word(reinterpret_cast<const void*>(&FakeDescribe)));
    scene::PutString(fill, kException + 0x1c, kMessageText, fill.Chance(1, 2) ? 0 : 1 + fill.Below(20), 0);
    scene::PutString(fill, kFolderOffset, kFolderText, fill.Chance(1, 4) ? 0xFFFFFFFFu : 1 + fill.Below(30), 0);
    auto* t = reinterpret_cast<FtpThreadView*>(scene::ScenePtr(kThread));
    t->vbptr = scene::SceneAt(kVbTable);
    t->owner = fill.Chance(1, 2) ? 0 : fill.Next32() | 1;
    if (fill.Chance(1, 2)) {  // the patch server
        const char* const server = texts::kFtpPatchServer.c_str();
        const auto length = static_cast<std::uint32_t>(std::strlen(server));
        scene::ScenePtr(kHostText)[0] = 0;
        std::memcpy(scene::ScenePtr(kHostText + 1), server, length + 1);
        t->host.allocator = 0;
        t->host.ptr = reinterpret_cast<char*>(scene::ScenePtr(kHostText + 1));
        t->host.len = length;
        t->host.res = length;
    } else {
        scene::PutString(fill, kThread + offsetof(FtpThreadView, host), kHostText,
                         fill.Chance(1, 8) ? 0xFFFFFFFFu : fill.Below(20), 0);
    }
    scene::PutString(fill, kThread + offsetof(FtpThreadView, path), kPathText,
                     fill.Chance(1, 8) ? 0xFFFFFFFFu : fill.Below(30), 0);
    scene::PutString(fill, kThread + offsetof(FtpThreadView, status), kStatusText,
                     fill.Chance(1, 4) ? 0xFFFFFFFFu : fill.Below(30), 0);
    const std::uint32_t files = fill.Below(kMaxFiles + 1);
    PutVector(fill, kThread + offsetof(FtpThreadView, files), kFiles, files);
    for (std::uint32_t k = 0; k < kMaxFiles; ++k) {
        scene::PutString(fill, kFiles + 16 * k, kFileTexts + 0x40 * k, fill.Chance(1, 8) ? 0xFFFFFFFFu : fill.Below(30),
                         fill.Chance(1, 4) ? static_cast<std::uint8_t>(1 + fill.Below(3)) : 0);
    }
    PutVector(fill, kThread + offsetof(FtpThreadView, versions), kVersions,
              fill.Chance(1, 8) && files > 1 ? files - 1 : files);
}

void FtpMainCompare(test::Context& ctx, FtpMainFn ours, int cases) {
    test::ScopedJump j1(kKeyConstruct, reinterpret_cast<const void*>(&FakeKeyConstruct));
    test::ScopedJump j2(kKeyDestruct, reinterpret_cast<const void*>(&FakeKeyDestruct));
    test::ScopedJump j3(kKeyCreate, reinterpret_cast<const void*>(&FakeKeyCreate));
    test::ScopedJump j4(kKeyClose, reinterpret_cast<const void*>(&FakeKeyClose));
    test::ScopedJump j5(kKeyHandle, reinterpret_cast<const void*>(&FakeKeyHandle));
    test::ScopedJump j6(kQueryDword, reinterpret_cast<const void*>(&FakeQueryDword));
    test::ScopedJump j7(kSetDword, reinterpret_cast<const void*>(&FakeSetDword));
    test::ScopedJump j8(kSetString, reinterpret_cast<const void*>(&FakeSetString));
    test::ScopedJump j9(kSubKeyCount, reinterpret_cast<const void*>(&FakeSubKeyCount));
    test::ScopedJump j10(kSetPriority, reinterpret_cast<const void*>(&FakeSetPriority));
    test::ScopedJump j11(kOpen, reinterpret_cast<const void*>(&FakeOpen));
    test::ScopedJump j12(kFtpConnect, reinterpret_cast<const void*>(&FakeFtpConnect));
    test::ScopedJump j13(kHandleAssign, reinterpret_cast<const void*>(&FakeHandleAssign));
    test::ScopedJump j14(kHandleDestroy, reinterpret_cast<const void*>(&FakeHandleDestroy));
    test::ScopedJump j15(kHandleClose, reinterpret_cast<const void*>(&FakeHandleClose));
    test::ScopedJump j16(kGetFile, reinterpret_cast<const void*>(&FakeGetFile));
    test::ScopedJump j17(kThrowWin32Error, reinterpret_cast<const void*>(&FakeThrowWin32Error));
    const SavedImports saved;
    InstallImports();
    String& folder = g_gameFolder.get();
    const String savedFolder = folder;
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        Prepare(fill);
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        g_case.seed = fill.Next32();
        g_case.throwAt = fill.Chance(1, 3) ? 1 + fill.Below(60) : 0;
        g_case.foreign = fill.Chance(1, 4);
        g_case.failEvery = fill.Chance(1, 3) ? 2 + fill.Below(3) : 0;
        scene::RunOptions options;
        options.seed = fill.Next64();
        void* const threadPart = scene::ScenePtr(kThread + kThreadPart);
        const auto run = [&](FtpMainFn fn) {
            return scene::Run(initial, options, [&] {
                g_calls = 0;
                std::memcpy(&folder, scene::ScenePtr(kFolderOffset), sizeof(String));
                return fn(threadPart, nullptr);
            });
        };
        const scene::Result a = run(Original_CFTPThread_Main);
        folder = savedFolder;
        const scene::Result b = run(ours);
        folder = savedFolder;
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CFTPThread_Main", i)) {
            break;
        }
    }
    folder = savedFolder;
    RestoreImports(saved);
}

// Wrong: the error code not stored (+0x90 keeps its old value) after the
// run; detected through cases with a caught error.
std::uint32_t __fastcall WrongMain(void* threadPart, void* edx) {
    auto* t = reinterpret_cast<FtpThreadView*>(reinterpret_cast<std::uintptr_t>(threadPart) - kThreadPart);
    const std::uint32_t before = t->error;
    const std::uint32_t result = CFTPThread_Main(threadPart, edx);
    t->error = before;
    return result;
}

}  // namespace

S3RE_TEST(FtpThreadMain_MatchOriginal) {
    FtpMainCompare(ctx, &CFTPThread_Main, 3000);
}

S3RE_TEST(FtpThreadMain_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    FtpMainCompare(probe, &WrongMain, 600);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

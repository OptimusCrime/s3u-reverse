// The window procedure of Win32::CCDAudio's hidden callback window
// (Win32\cdaudio.cpp; registered by CreateCallbackWindow 0x6157c0).
//
// Win32::CCDAudio::CallbackWindowProc (0x00615bd0): stdcall (hwnd, message,
//   wParam, lParam) ret 10h. The CCDAudio of a window is kept in the
//   skip-list dictionary 0x7e9180 (WCValSkipListDict<HWND, CCDAudio*>); its
//   operator[] is inlined: the key goes to the global 0x7e91f8, then
//   base_find 0x60bab0, else base_insert 0x60bbe0 (a default entry); the
//   entry's value lies 4 bytes before the pointer they return (a null result
//   of both is dereferenced as it is: an access violation, as in ours).
//   - WM_CREATE: insert(hwnd, CREATESTRUCT::lpCreateParams) (0x6160b0,
//     key and value from the procedure's own argument slots); 0.
//   - WM_DESTROY: the key = hwnd, base_remove 0x60be20; 0.
//   - MM_MCINOTIFY (0x3b9): audio = [hwnd]; audio->+0x14 = wParam; then
//     [hwnd] again and, when its +0x10 (the notify window) is set, a third
//     time and PostMessageA(notify window, MM_MCINOTIFY, lParam, wParam)
//     (wParam and lParam swapped, as in the original); 0.
//   - 0x600 (CCDAudio::Play): DoPlay(lParam & 0xffff, lParam >> 16)
//     (0x615ee0); 0. 0x601 (Stop): DoStop 0x615f90; 0. 0x602:
//     GetTrackCount 0x615fc0, its EAX.
//   - Other messages: DefWindowProcA.
//   No function start in Ghidra's list (re/extra_functions.tsv, manual,
//   console-r12).

#include "game/globals.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall WCSkipNonTempBase_BaseFind(void* self, void* /*edx*/,
                                                    std::uint32_t key);  // ../watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void* /*edx*/,
                                                      std::uint32_t key);  // ../watcom/skiplist_ops.cpp
std::uint32_t __fastcall SkipDictInsert_6160b0(std::uint32_t self, void*, const std::uint32_t* key,
                                               const std::uint32_t* value);  // ../watcom/skiplist_base.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseRemove(void* self, void* /*edx*/,
                                                      std::uint32_t key);  // ../watcom/skiplist_ops.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CCDAudio_DoPlay(void* self, void* /*edx*/, std::uint32_t from,
                                               std::uint32_t to);                  // framework/win32_cdaudio.cpp
std::uint32_t __fastcall Win32_CCDAudio_DoStop(void* self, void* /*edx*/);         // framework/win32_cdaudio.cpp
std::uint32_t __fastcall Win32_CCDAudio_GetTrackCount(void* self, void* /*edx*/);  // framework/win32_cdaudio.cpp

namespace {

#pragma pack(push, 1)
struct CDAudioNotifyFields {
    std::uint8_t unk00[0x10];
    std::uint32_t notify_window;  // +0x10 MM_MCINOTIFY is forwarded there
    std::uint32_t notified;       // +0x14 the last MM_MCINOTIFY wParam
};
#pragma pack(pop)
static_assert(offsetof(CDAudioNotifyFields, notified) == 0x14);

const std::uintptr_t kWindowDict = S3RE_DATA(0x007e9180);  // WCValSkipListDict<HWND, CCDAudio*> (raw-ok: an object)
constexpr std::uintptr_t kDictFind = 0x0060bab0;        // WCSkipNonTempBase::base_find
constexpr std::uintptr_t kDictInsertDefault = 0x0060bbe0;  // WCSkipNonTempBase::base_insert
constexpr std::uintptr_t kDictRemove = 0x0060be20;      // WCSkipNonTempBase::base_remove
constexpr std::uintptr_t kDictInsert = 0x006160b0;      // WCValSkipListDict<HWND, CCDAudio*>::insert (verified)
constexpr std::uintptr_t kDoPlay = 0x00615ee0;          // Win32::CCDAudio::DoPlay (verified)
constexpr std::uintptr_t kDoStop = 0x00615f90;          // Win32::CCDAudio::DoStop (verified)
constexpr std::uintptr_t kGetTrackCount = 0x00615fc0;   // Win32::CCDAudio::GetTrackCount (verified)

constexpr std::uint32_t kMciNotify = 0x3b9;  // MM_MCINOTIFY
constexpr std::uint32_t kPlayMessage = 0x600;
constexpr std::uint32_t kStopMessage = 0x601;
constexpr std::uint32_t kTrackCountMessage = 0x602;

using DictFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, const std::uint32_t* key);

// The inlined operator[]: the address of the window's entry (0 when neither
// find nor insert gives one).
std::uintptr_t* EntryOf(std::uint32_t hwnd) {
    g_cdAudioWindowKey = hwnd;
    std::uintptr_t node =
        S3RE_CALL_AS(kDictFind, watcom::WCSkipNonTempBase_BaseFind, DictFn)(kWindowDict, nullptr, &g_cdAudioWindowKey);
    if (node == 0) {
        node = S3RE_CALL_AS(kDictInsertDefault, watcom::WCSkipNonTempBase_BaseInsert, DictFn)(kWindowDict, nullptr,
                                                                                              &g_cdAudioWindowKey);
        if (node == 0) {
            return nullptr;
        }
    }
    return reinterpret_cast<std::uintptr_t*>(node - 4);
}

CDAudioNotifyFields* AudioOf(std::uint32_t hwnd) {
    return reinterpret_cast<CDAudioNotifyFields*>(*EntryOf(hwnd));
}

}  // namespace

// Purpose: Handles the messages of the hidden CD-audio window: the play /
// stop requests that CCDAudio::Play and Stop post from other threads, and
// the MCI's "finished" notification, which it passes on to the game window.
std::uint32_t __stdcall Win32_CCDAudio_CallbackWindowProc(std::uint32_t hwnd, std::uint32_t message,
                                                          std::uint32_t wParam, std::uint32_t lParam) {
    switch (message) {
    case WM_CREATE: {
        const std::uint32_t key = hwnd;
        const std::uint32_t audio = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(lParam));
        using InsertFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, const std::uint32_t* key,
                                                    const std::uint32_t* value);
        S3RE_CALL_AS(kDictInsert, watcom::SkipDictInsert_6160b0, InsertFn)(kWindowDict, nullptr, &key, &audio);
        return 0;
    }
    case WM_DESTROY:
        g_cdAudioWindowKey = hwnd;
        S3RE_CALL_AS(kDictRemove, watcom::WCSkipNonTempBase_BaseRemove, DictFn)(kWindowDict, nullptr,
                                                                                &g_cdAudioWindowKey);
        return 0;
    case kMciNotify:
        AudioOf(hwnd)->notified = wParam;
        if (AudioOf(hwnd)->notify_window != 0) {
            g_importPostMessageA.get()(reinterpret_cast<HWND>(static_cast<std::uintptr_t>(AudioOf(hwnd)->notify_window)),
                                       kMciNotify, lParam, wParam);
        }
        return 0;
    case kPlayMessage: {
        using PlayFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t from, std::uint32_t to);
        S3RE_CALL_AS(kDoPlay, Win32_CCDAudio_DoPlay, PlayFn)(AudioOf(hwnd), nullptr, lParam & 0xFFFF, lParam >> 16);
        return 0;
    }
    case kStopMessage:
        S3RE_CALL(kDoStop, Win32_CCDAudio_DoStop)(AudioOf(hwnd), nullptr);
        return 0;
    case kTrackCountMessage:
        return S3RE_CALL(kGetTrackCount, Win32_CCDAudio_GetTrackCount)(AudioOf(hwnd), nullptr);
    default:
        return static_cast<std::uint32_t>(g_importDefWindowProcA.get()(
            reinterpret_cast<HWND>(static_cast<std::uintptr_t>(hwnd)), message, wParam, lParam));
    }
}

using WindowProcFn = std::uint32_t(__stdcall*)(std::uint32_t hwnd, std::uint32_t message, std::uint32_t wParam,
                                               std::uint32_t lParam);
S3RE_HOOK(0x00615bd0, Win32_CCDAudio_CallbackWindowProc, WindowProcFn, Original_Win32_CCDAudio_CallbackWindowProc,
          Win32_CCDAudio_CallbackWindowProc);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the dictionary members, DoPlay / DoStop / GetTrackCount and the
// two imports are recording stubs; find / base_insert return a fake node
// (or 0, but never both 0) whose value is one of two fake CCDAudio objects
// with random notify windows. Messages: the handled ones mostly, sometimes
// any value. Compared: the call logs (keys by value, the insert's arguments
// by contents), EAX, the fake objects and the key global.
// ---------------------------------------------------------------------------

namespace {

std::vector<std::string>* g_cdLog = nullptr;
std::uint32_t g_cdSeed = 0;
std::uint32_t g_cdCalls = 0;
std::uintptr_t g_cdNodes[2][2] = {};
CDAudioNotifyFields g_cdAudio[2] = {};

std::uint32_t CdHash() {
    std::uint32_t h = g_cdSeed ^ (++g_cdCalls * 0x9E3779B9u);
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 13;
    return h;
}

std::string CdHex(std::uint32_t v) {
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%x", static_cast<unsigned>(v));
    return buffer;
}

std::uint32_t CdLog(const std::string& entry) {
    g_cdLog->push_back(entry);
    return CdHash();
}

std::uintptr_t FakeNode(std::uint32_t h) {
    return reinterpret_cast<std::uintptr_t>(&g_cdNodes[h & 1][1]);
}

BOOL WINAPI FakePostMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    return static_cast<BOOL>(CdLog("PostMessage " + CdHex(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(window))) +
                                   " " + CdHex(message) + " " + CdHex(static_cast<std::uint32_t>(wParam)) + " " +
                                   CdHex(static_cast<std::uint32_t>(lParam))));
}

LRESULT WINAPI FakeDefWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    return static_cast<LRESULT>(CdLog("DefWindowProc " +
                                      CdHex(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(window))) + " " +
                                      CdHex(message) + " " + CdHex(static_cast<std::uint32_t>(wParam)) + " " +
                                      CdHex(static_cast<std::uint32_t>(lParam))));
}

struct CdRun {
    std::vector<std::string> log;
    std::uint32_t eax = 0;
    CDAudioNotifyFields audio[2] = {};
    std::uint32_t key = 0;
};

std::string AudioName(std::uint32_t self) {
    for (int i = 0; i < 2; ++i) {
        if (self == reinterpret_cast<std::uintptr_t>(&g_cdAudio[i])) {
            return "audio" + std::to_string(i);
        }
    }
    return CdHex(self);
}

CdRun RunWindowProc(WindowProcFn fn, std::uint32_t seed, const CDAudioNotifyFields* audio, std::uint32_t hwnd,
                    std::uint32_t message, std::uint32_t wParam, std::uint32_t lParam) {
    CdRun run;
    g_cdLog = &run.log;
    g_cdSeed = seed;
    g_cdCalls = 0;
    g_cdAudio[0] = audio[0];
    g_cdAudio[1] = audio[1];
    for (int i = 0; i < 2; ++i) {
        g_cdNodes[i][0] = reinterpret_cast<std::uintptr_t>(&g_cdAudio[i]);
    }
    g_cdAudioWindowKey = 0;
    const void* fakePost = reinterpret_cast<const void*>(&FakePostMessage);
    const void* fakeDef = reinterpret_cast<const void*>(&FakeDefWindowProc);
    test::PatchBytes(g_importPostMessageA.address(), &fakePost, sizeof(fakePost));
    test::PatchBytes(g_importDefWindowProcA.address(), &fakeDef, sizeof(fakeDef));
    {
        using A = const std::uint32_t*;
        test::CalleeStubs stubs;
        // find: a node, or 0 about one call in three (then base_insert gives one).
        stubs.Install<1, kDictFind>([](CGameData*, std::uint32_t self, A a) -> std::uint32_t {
            const std::uint32_t h = CdLog("find " + CdHex(self) + " " + CdHex(a[0]) + " " +
                                          CdHex(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(a[0]))));
            return h % 3 == 0 ? 0u : static_cast<std::uint32_t>(FakeNode(h >> 4));
        });
        stubs.Install<1, kDictInsertDefault>([](CGameData*, std::uint32_t self, A a) -> std::uint32_t {
            const std::uint32_t h = CdLog("insertDefault " + CdHex(self) + " " + CdHex(a[0]) + " " +
                                          CdHex(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(a[0]))));
            return static_cast<std::uint32_t>(FakeNode(h >> 4));
        });
        stubs.Install<1, kDictRemove>([](CGameData*, std::uint32_t self, A a) -> std::uint32_t {
            return CdLog("remove " + CdHex(self) + " " + CdHex(a[0]) + " " +
                         CdHex(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(a[0]))));
        });
        stubs.Install<2, kDictInsert>([](CGameData*, std::uint32_t self, A a) -> std::uint32_t {
            return CdLog("insert " + CdHex(self) + " " +
                         CdHex(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(a[0]))) + " " +
                         CdHex(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(a[1]))));
        });
        stubs.Install<2, kDoPlay>([](CGameData*, std::uint32_t self, A a) -> std::uint32_t {
            return CdLog("DoPlay " + AudioName(self) + " " + CdHex(a[0]) + " " + CdHex(a[1]));
        });
        stubs.Install<0, kDoStop>(
            [](CGameData*, std::uint32_t self, A) -> std::uint32_t { return CdLog("DoStop " + AudioName(self)); });
        stubs.Install<0, kGetTrackCount>([](CGameData*, std::uint32_t self, A) -> std::uint32_t {
            return CdLog("GetTrackCount " + AudioName(self));
        });
        run.eax = fn(hwnd, message, wParam, lParam);
    }
    test::UnpatchBytes(g_importDefWindowProcA.address());
    test::UnpatchBytes(g_importPostMessageA.address());
    g_cdLog = nullptr;
    run.audio[0] = g_cdAudio[0];
    run.audio[1] = g_cdAudio[1];
    run.key = g_cdAudioWindowKey;
    return run;
}

int CompareWindowProc(test::Context& ctx, WindowProcFn candidate, int cases) {
    static constexpr std::uint32_t kMessages[] = {WM_CREATE, WM_DESTROY, kMciNotify, kPlayMessage, kStopMessage,
                                                  kTrackCountMessage, 0, 3, 0x5ff, 0x603, 0x3b8, 0x3ba};
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        CDAudioNotifyFields audio[2] = {};
        for (auto& a : audio) {
            ctx.rng().Fill(&a, sizeof(a));
            if (ctx.rng().Chance(1, 3)) {
                a.notify_window = 0;
            }
        }
        const std::uint32_t seed = ctx.rng().Next32();
        const std::uint32_t hwnd = ctx.rng().Next32();
        const std::uint32_t message = ctx.rng().Chance(9, 10) ? kMessages[ctx.rng().Below(12)] : ctx.rng().Next32();
        const std::uint32_t wParam = ctx.rng().Next32();
        std::uint32_t lParam = ctx.rng().Next32();
        std::uint32_t createParams[12] = {};  // a CREATESTRUCT: lpCreateParams first
        if (message == WM_CREATE) {
            createParams[0] = ctx.rng().Next32();
            lParam = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(createParams));
        }
        const CdRun expected = RunWindowProc(Original_Win32_CCDAudio_CallbackWindowProc, seed, audio, hwnd, message,
                                             wParam, lParam);
        const CdRun actual = RunWindowProc(candidate, seed, audio, hwnd, message, wParam, lParam);
        bool same = S3RE_EXPECT(expected.log == actual.log);
        same = S3RE_EXPECT_EQ(expected.eax, actual.eax) && same;
        same = S3RE_EXPECT(std::memcmp(expected.audio, actual.audio, sizeof(expected.audio)) == 0) && same;
        same = S3RE_EXPECT_EQ(expected.key, actual.key) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: message %x", i, static_cast<unsigned>(message));
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: posts the notification with wParam and lParam in their usual order.
std::uint32_t __stdcall WrongCallbackWindowProc(std::uint32_t hwnd, std::uint32_t message, std::uint32_t wParam,
                                                std::uint32_t lParam) {
    if (message == kMciNotify) {
        return Win32_CCDAudio_CallbackWindowProc(hwnd, message, lParam, wParam);
    }
    return Win32_CCDAudio_CallbackWindowProc(hwnd, message, wParam, lParam);
}

}  // namespace

S3RE_TEST(CDAudioWindowProc_MatchesOriginal) {
    CompareWindowProc(ctx, &Win32_CCDAudio_CallbackWindowProc, 2000);
}

S3RE_TEST(CDAudioWindowProc_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareWindowProc(probe, &WrongCallbackWindowProc, 400) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

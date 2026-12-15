// Menus::priv::CConnectionDialog::OnGameSelected (0x0047ecc0;
// Dirk\netdialogs.cpp, r20-part4): the functor of the connection dialog's
// game list. thiscall (unused, index) ret 8; EAX unused (ours 0).
//
// The shared data is +0xc0 here (the draw thread +0xc4, the graphics data
// +0xc8).
//   While the shared data is busy (byte +0x14): message 0x900b3 (the text
//     (TextAddress 0x5faaa0, variant -1) through two temporaries into a
//     string; ShowMessageBox 0x496d50 (.., 1); erase 0x407b10 and the
//     inlined release; EH states 0..4). The three strings' allocator bytes
//     are the low byte of `index` (the compiler reused its slot).
//   Otherwise, under the shared data's lock (GetLock 0x4672d0, CLock
//     0x60da00 / ~ 0x60da20; state 5):
//     index -1: a net state 3 (+0xc) falls back to 2;
//     else the game list's (+0x200) entry (base_index_check 0x499700;
//       0x60-byte records at its +8): its first 0x50 bytes copied to the
//       shared data +0xcc and its string +0x50 assigned to +0x11c
//       (0x401d60); net state 3;
//     PulseEvent on the handle +8 of the shared data's first member; when
//       that fails: the message string "" (through two temporaries; states
//       6..8) and Win32::ThrowWin32Error 0x610de0 ("PulseEvent (hHandle)",
//       "Win32\synchronize.ipp", 289, GetLastError(), &message; state 9),
//       which doesn't return (the string's erase and release after it,
//       state 10, as the original).
// Unwinding (funcinfo 0x677f10): 0 the message, 1 its first temporary,
// 2 the second, 3/4 the message (~string / _Tidy), 5 the lock, 6..8 the
// strings of the error, 9 the error message (when its flag is set), 10 it
// again (_Tidy).

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/string.cpp
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall NetDialogsVector_FixIndex(VectorBase* self, void*, std::uint32_t index);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, std::uint32_t a, std::uint32_t c);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kTextAddress = 0x005faaa0;     // CGraphicsData::TextAddress
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;  // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kStringErase = 0x00407b10;     // std::string::erase
constexpr std::uintptr_t kGetLock = 0x004672d0;         // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;   // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;     // Win32::CLock::~CLock
constexpr std::uintptr_t kIndexCheck = 0x00499700;      // WCOrderedVectorBase::base_index_check
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;  // Win32::ThrowWin32Error
constexpr std::uintptr_t kStringDestroy = 0x00401b60;   // std::string::~string
constexpr std::uintptr_t kStringTidyFree = 0x00401d20;  // std::string::_Tidy(true)

constexpr std::size_t kSharedData = 0xc0;
constexpr std::size_t kDrawThread = 0xc4;
constexpr std::size_t kGraphicsData = 0xc8;
constexpr std::size_t kGameList = 0x200;       // a Watcom vector of 0x60-byte records, buffer at +8
constexpr std::size_t kSharedEvent = 0x00;     // an object whose +8 is an event handle
constexpr std::size_t kSharedNetState = 0x0c;
constexpr std::size_t kSharedBusy = 0x14;
constexpr std::size_t kSharedGame = 0xcc;      // a copy of the chosen record
constexpr std::size_t kGameRecordBytes = 0x60;
constexpr std::size_t kGameRecordPlain = 0x50;  // the bytes before its string
constexpr std::size_t kEventHandle = 0x08;

constexpr std::uint32_t kNoGame = 0xffffffffu;
constexpr std::uint32_t kNetStateGameChosen = 3;
constexpr std::uint32_t kNetStateConnected = 2;
constexpr std::uint32_t kTextBusy = 0x900b3;  // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kButtonsOk = 1;
constexpr std::uint32_t kPulseEventLine = 289;
constexpr std::uint32_t kAll = 0xffffffffu;

struct Frame {
    std::uint32_t flag;                // +0x10
    alignas(4) std::uint8_t lock[8];   // +0x14
    String message;                    // +0x18
    String second;                     // +0x28
    String first;                      // +0x38
    String temp;                       // +0x48
};

void UnwindFrame(Frame& frame, int state) {
    while (state >= 0) {
        switch (state) {
            case 0: msvc6::String_Tidy(&frame.message, nullptr, 1); state = -1; break;
            case 1: msvc6::String_Tidy(&frame.first, nullptr, 1); state = 0; break;
            case 2: msvc6::String_Tidy(&frame.second, nullptr, 1); state = 1; break;
            case 3:
                CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &frame.message);
                state = -1;
                break;
            case 4:
                CallThis(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &frame.message);
                state = -1;
                break;
            case 5:
                CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), frame.lock);
                state = -1;
                break;
            case 6:
                CallThis(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &frame.second);
                state = 5;
                break;
            case 7:
                CallThis(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &frame.first);
                state = 6;
                break;
            case 8:
                CallThis(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &frame.temp);
                state = 7;
                break;
            case 9:
                if ((frame.flag & 1) != 0) {
                    CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &frame.second);
                }
                state = 5;
                break;
            default:
                CallThis(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &frame.second);
                state = 5;
                break;
        }
    }
}

// The inlined release of a string's buffer (its fields left as they are).
void ReleaseInline(const String& s) {
    if (s.ptr == nullptr) {
        return;
    }
    std::uint8_t& count = reinterpret_cast<std::uint8_t*>(s.ptr)[-1];
    if (count != 0 && count != 0xff) {
        --count;
    } else {
        CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), reinterpret_cast<std::uint8_t*>(s.ptr) - 1);
    }
}

void ShowBusyMessage(std::uintptr_t self, Frame& frame, volatile int& state, std::uint8_t allocator) {
    const std::uint32_t text = CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), Field(self, kGraphicsData),
                                        kTextBusy, kAnyVariant);
    frame.message.allocator = allocator;
    msvc6::String_Tidy(&frame.message, nullptr, 0);
    state = 0;
    if (text != 0) {
        const char* chars = reinterpret_cast<const char*>(text);
        frame.first.allocator = allocator;
        msvc6::String_Tidy(&frame.first, nullptr, 0);
        msvc6::String_AssignChars(&frame.first, nullptr, chars, msvc6::detail::Length(chars));
        state = 1;
        frame.second.allocator = allocator;
        msvc6::String_Tidy(&frame.second, nullptr, 0);
        msvc6::String_AssignSubstr(&frame.second, nullptr, &frame.first, 0, kAll);
        state = 2;
        msvc6::String_AssignSubstr(&frame.message, nullptr, &frame.second, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&frame.second, nullptr, 1);
        msvc6::String_Tidy(&frame.first, nullptr, 1);
    }
    state = 3;
    CallThis(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox), Field(self, kDrawThread), &frame.message,
             kButtonsOk);
    state = 4;
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &frame.message, 0, msvc6::detail::Npos());
    ReleaseInline(frame.message);
}

// The shared data's event pulsed; when that fails the Win32 error thrown.
void PulseOrThrow(std::uint32_t shared, Frame& frame, volatile int& state, std::uint32_t index) {
    const std::uint32_t object = Field(shared, kSharedEvent);
    if (g_importPulseEvent.get()(reinterpret_cast<void*>(static_cast<std::uintptr_t>(Field(object, kEventHandle)))) !=
        0) {
        return;
    }
    const auto allocator = static_cast<std::uint8_t>(index);
    frame.second.allocator = allocator;
    msvc6::String_Tidy(&frame.second, nullptr, 0);
    state = 6;
    const char* empty = texts::kEmpty.c_str();
    frame.first.allocator = allocator;
    msvc6::String_Tidy(&frame.first, nullptr, 0);
    msvc6::String_AssignChars(&frame.first, nullptr, empty, msvc6::detail::Length(empty));
    state = 7;
    msvc6::String_FromSubstr(&frame.temp, nullptr, &frame.first, 0, kAll, &allocator);
    state = 8;
    msvc6::String_AssignSubstr(&frame.second, nullptr, &frame.temp, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&frame.temp, nullptr, 1);
    msvc6::String_Tidy(&frame.first, nullptr, 1);
    frame.flag = 1;
    state = 9;
    const std::uint32_t code = g_importGetLastError.get()();
    S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kVerifyPulseEvent.c_str(), texts::kSynchronizeIpp.c_str(),
                                                       kPulseEventLine, code, &frame.second);
    // 0x47ef79: only reached if the thrower returned.
    state = 5;
    state = 10;
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &frame.second, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&frame.second, nullptr, 1);
}

}  // namespace

std::uint32_t __fastcall CConnectionDialog_OnGameSelected(std::uintptr_t self, void* edx, std::uint32_t unused,
                                                          std::uint32_t index);
using GameSelectedFn = decltype(&CConnectionDialog_OnGameSelected);

S3RE_HOOK(0x0047ecc0, CConnectionDialog_OnGameSelected, GameSelectedFn, Original_CConnectionDialog_OnGameSelected,
          CConnectionDialog_OnGameSelected);

// Purpose: A game was clicked in the connection dialog's list of network
// games: remembers it as the game to join (or none) in the shared menu
// data and wakes the network thread; while the network side is busy only
// a message is shown.
std::uint32_t __fastcall CConnectionDialog_OnGameSelected(std::uintptr_t self, void*, std::uint32_t,
                                                          std::uint32_t index) {
    Frame frame;
    std::memset(static_cast<void*>(&frame), 0, sizeof(frame));
    volatile int state = -1;
    __try {
        const std::uint32_t shared = Field(self, kSharedData);
        if (Byte(shared, kSharedBusy) != 0) {
            ShowBusyMessage(self, frame, state, static_cast<std::uint8_t>(index));
        } else {
            CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), frame.lock,
                     CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), shared));
            state = 5;
            if (index != kNoGame) {
                const std::uintptr_t list = self + kGameList;
                const std::uint32_t at =
                    CallThis(S3RE_CALL(kIndexCheck, watcom::NetDialogsVector_FixIndex), list, index);
                const std::uint32_t record = Field(list, 8) + at * kGameRecordBytes;
                const std::uint32_t target = Field(self, kSharedData) + kSharedGame;
                std::memmove(reinterpret_cast<void*>(static_cast<std::uintptr_t>(target)),
                             reinterpret_cast<const void*>(static_cast<std::uintptr_t>(record)), kGameRecordPlain);
                msvc6::String_AssignSubstr(reinterpret_cast<String*>(target + kGameRecordPlain), nullptr,
                                           reinterpret_cast<const String*>(record + kGameRecordPlain), 0,
                                           msvc6::detail::Npos());
                Field(Field(self, kSharedData), kSharedNetState) = kNetStateGameChosen;
            } else if (Field(Field(self, kSharedData), kSharedNetState) == kNetStateGameChosen) {
                Field(Field(self, kSharedData), kSharedNetState) = kNetStateConnected;
            }
            PulseOrThrow(Field(self, kSharedData), frame, state, index);
            state = -1;
            CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), frame.lock);
        }
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(frame, state);
        }
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog, the shared
// data and the game list in the scene (its records with random strings);
// the callees recording stubs (ShowMessageBox's string by contents),
// PulseEvent and GetLastError through their import slots (patched and
// restored), ThrowWin32Error a stub that records and returns (so the code
// after it runs too). One case in four makes the n-th stub throw.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kShared = 0x400;
constexpr std::size_t kEventObject = 0x600;
constexpr std::size_t kRecords = 0x1000;  // 8 records
constexpr std::size_t kStrings = 0x2000;  // their buffers, 0x80 each
constexpr std::size_t kTextAt = 0x3c00;

int __stdcall PulseEventStub(void* handle) {
    const std::uint32_t values[1] = {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(handle))};
    const std::uint32_t eax = dt::LogCall(0x6550d4, 0, values, 1);  // raw-ok: the import slot as the id
    return scene::Current().rng.Chance(1, 3) ? 0 : static_cast<int>(eax | 1);
}

std::uint32_t __stdcall GetLastErrorStub() {
    return dt::LogCall(0x6550e8, 0, nullptr, 0);  // raw-ok: the import slot as the id
}

void __fastcall ThrowStub(const char* expression, const char* file, std::uint32_t line, std::uint32_t code,
                          const String* location) {
    const std::uint32_t values[5] = {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(expression)),
                                     static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(file)), line, code,
                                     dt::StringContents(static_cast<std::uint32_t>(
                                         reinterpret_cast<std::uintptr_t>(location)))};
    dt::LogCall(static_cast<std::uint32_t>(kThrowWin32Error), 0, values, 5);
}

void Compare(test::Context& ctx, GameSelectedFn ours, int cases) {
    {
        dt::Stubs stubs;
        stubs.This<kTextAddress, 2>()
            .This<kShowMessageBox, 2>()
            .This<kGetLock, 0>()
            .This<kLockConstruct, 1>()
            .This<kLockDestroy, 0>()
            .This<kIndexCheck, 1>()
            .Custom(kThrowWin32Error, reinterpret_cast<const void*>(&ThrowStub));
        dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kShowMessageBox), 1u}};
        dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t*, int, std::uint32_t* eax) {
            test::Rng& rng = scene::Current().rng;
            if (id == kTextAddress) {
                *eax = rng.Chance(1, 5) ? 0 : scene::SceneAt(kTextAt);
            } else if (id == kIndexCheck) {
                *eax = rng.Below(8);
            }
            return true;
        };
        const std::uint32_t pulse = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&PulseEventStub));
        const std::uint32_t lastError =
            static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&GetLastErrorStub));
        test::PatchBytes(g_importPulseEvent.address(), &pulse, 4);
        test::PatchBytes(g_importGetLastError.address(), &lastError, 4);

        static std::uint8_t initial[scene::kSceneBytes];
        for (int i = 0; i < cases; ++i) {
            test::Rng fill(ctx.rng().Next64());
            std::uint8_t* s = scene::Current().scene;
            fill.Fill(s, scene::kSceneBytes);
            scene::Put32(kThis + kSharedData, scene::SceneAt(kShared));
            s[kShared + kSharedBusy] = fill.Chance(1, 3) ? 1 : 0;
            scene::Put32(kShared + kSharedNetState, fill.Below(5));
            scene::Put32(kShared + kSharedEvent, scene::SceneAt(kEventObject));
            scene::PutRandomString(fill, kShared + kSharedGame + kGameRecordPlain, kStrings + 8 * 0x80);
            scene::Put32(kThis + kGameList + 8, scene::SceneAt(kRecords));
            for (std::size_t r = 0; r < 8; ++r) {
                scene::PutRandomString(fill, kRecords + r * kGameRecordBytes + kGameRecordPlain, kStrings + r * 0x80);
            }
            scene::PutText(fill, kTextAt);
            std::memcpy(initial, s, sizeof(initial));
            const std::uint32_t self = scene::SceneAt(kThis);
            const std::uint32_t unused = fill.Next32();
            const std::uint32_t index = fill.Chance(1, 3) ? kNoGame : fill.Next32();
            const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(8)) : -1;
            scene::RunOptions options;
            options.seed = fill.Next64();
            const scene::Result a = dt::RunCase(initial, options, throwAt, [&] {
                return Original_CConnectionDialog_OnGameSelected(self, nullptr, unused, index);
            });
            const scene::Result b =
                dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, unused, index); });
            if (!scene::Same(ctx, a, b, 0, "OnGameSelected", i)) {
                dt::ReportLogDifference(ctx, a, b);
                break;
            }
        }
        dt::Ctl().effect = nullptr;
        dt::Ctl().stringArgs.clear();
        test::UnpatchBytes(g_importGetLastError.address());
        test::UnpatchBytes(g_importPulseEvent.address());
    }
}

// Wrong: index -1 leaves the net state alone.
std::uint32_t __fastcall WrongGameSelected(std::uintptr_t self, void* edx, std::uint32_t unused, std::uint32_t index) {
    const std::uint32_t shared = Field(self, kSharedData);
    const std::uint32_t before = Field(shared, kSharedNetState);
    const bool busy = Byte(shared, kSharedBusy) != 0;
    const std::uint32_t result = CConnectionDialog_OnGameSelected(self, edx, unused, index);
    if (!busy && index == kNoGame) {
        Field(shared, kSharedNetState) = before;
    }
    return result;
}

}  // namespace

S3RE_TEST(ConnectionGameSelected_MatchOriginal) {
    Compare(ctx, &CConnectionDialog_OnGameSelected, 3000);
}

S3RE_TEST(ConnectionGameSelected_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongGameSelected, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

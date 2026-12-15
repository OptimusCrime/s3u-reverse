// CConnectionDialog::OnProviderSelected (0x0047db90; Dirk\netdialogs.cpp;
// b3-part8): thiscall (sender, index) ret 8, the CSelectFunctor (+0x170)
// of the "Type of Network" list (+0x144).
//
// The dialog: the shared data (CMenuSharedData) +0xc0, the draw thread
// +0xc4, the graphics data +0xc8, its group part +0x38 (CScreenGroup), the
// address edit +0x154 (CEditControl*) and the control +0x168 (a
// CScreenElement*, probably the address label).
// - busy (shared +0x14, a DirectPlay task runs): the text 0x900b3 in a
//   message box (inline_message_kit.h: the text's temporary by _Tidy(false)
//   + assign, its copy by string(x, 0, -1) 0x4078a0, erase and _Tidy(true);
//   EAX = _Tidy's).
// - otherwise under the shared data's lock (GetLock 0x4672d0, CLock
//   0x60da00): unless the chosen connection shortcut (list +0x18,
//   IndexCheck 0x4684c0 (index), 0x40 bytes each) is the current one
//   (SameConnection 0x5ba970 on +0x7c):
//   - the element [index] of the list (the inlined
//     WCValOrderedVector::operator[]: an index outside 0..length-1 clamped
//     with the error hook 0x59f200; an empty list: the hook twice, grown to
//     one element through resize(1) 0x4685b0 (capacity 0; on failure element
//     0 as it is) and its vtable slot 1 (0), length 1): when its service
//     provider (GetServiceProvider 0x5bac80) is DPSPGUID_TCPIP (0x65b4f8) the
//     address edit's element (vbptr +4; null for a null edit) and +0x168 are
//     shown (CScreenGroup::ShowChild 0x417090 (1, element) on +0x38), else
//     hidden (0, element);
//   - the current shortcut +0x7c = a default CConnectionShortcut (0x5ba300,
//     operator= 0x5ba9c0, ~ 0x5ba7b0); requested state +0xc = 1;
//   - VERIFY(PulseEvent(net_to_event->hHandle)) inlined (on failure the
//     location string "" (_Tidy(false) + assign(ptr, n) 0x4021c0, copy by
//     0x4078a0) and Win32::ThrowWin32Error 0x610de0 ("PulseEvent (hHandle)",
//     "Win32\synchronize.ipp", 289, GetLastError(), &location); after its
//     (impossible) return the location erased and freed).
//   ~CLock 0x60da20: EAX.
// Unwinding (funcinfo 0x677cc8, 12 states): the message (0..4, the kit),
// the lock (5), the local shortcut (6), the location string and its two
// temporaries (7..9 _Tidy_free; 10 ~string when built; 11 _Tidy_free while
// erased).
// Known differences: the strings' allocator bytes are uninitialized frame
// bytes in the original, ours 0.

#include "game/call.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
void __fastcall String_Destroy(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/directx_netsession.cpp
bool __fastcall DirectX_CConnectionShortcut_SameConnection(framework::CConnectionShortcut* self, void*,
                                                           const game::framework::CConnectionShortcut* other);
game::framework::Guid* __fastcall DirectX_CConnectionShortcut_GetServiceProvider(framework::CConnectionShortcut* self, void*);
std::uint32_t __fastcall DirectX_CConnectionShortcut_Destroy(void* self, void*);
void* __fastcall DirectX_CConnectionShortcut_Assign(framework::CConnectionShortcut* self, void*,
                                                    const game::framework::CConnectionShortcut* other);
void* __fastcall DirectX_CConnectionShortcut_ConstructEmpty(void* self, void*);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// net/menu_shared_data.cpp
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_IndexCheck(watcom::VectorBase* self, void*,
                                                                           std::int32_t index);
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_resize(watcom::VectorBase* self, void*,
                                                                       std::uint32_t n);
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// ui/ui_group_members.cpp
std::uint32_t __fastcall CScreenGroup_ShowChild(ui::CScreenGroup* self, void*, std::uint32_t show, std::uint32_t child);

namespace {

using namespace ui::dialog;
using msvc6::String;
using ui::message::CopyBy;
using ui::message::MessageForm;

constexpr std::uintptr_t kGetLock = 0x004672d0;              // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;        // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;          // Win32::CLock::~CLock
constexpr std::uintptr_t kIndexCheck = 0x004684c0;           // WCValOrderedVector<CConnectionShortcut>::IndexCheck
constexpr std::uintptr_t kSameConnection = 0x005ba970;       // CConnectionShortcut::SameConnection
constexpr std::uintptr_t kErrorHook = 0x0059f200;            // the containers' error hook (`ret`)
constexpr std::uintptr_t kShortcutResize = 0x004685b0;       // WCValOrderedVector<CConnectionShortcut>::resize
constexpr std::uintptr_t kGetServiceProvider = 0x005bac80;   // CConnectionShortcut::GetServiceProvider
constexpr std::uintptr_t kShowChild = 0x00417090;            // CScreenGroup::ShowChild
constexpr std::uintptr_t kShortcutConstruct = 0x005ba300;    // CConnectionShortcut::CConnectionShortcut
constexpr std::uintptr_t kShortcutAssign = 0x005ba9c0;       // CConnectionShortcut::operator=
constexpr std::uintptr_t kShortcutDestroy = 0x005ba7b0;      // CConnectionShortcut::~CConnectionShortcut
S3RE_CODE_CONSTANT std::uintptr_t kThrowWin32Error = S3RE_CODE(0x00610de0, Win32_ThrowWin32Error);      // Win32::ThrowWin32Error
constexpr std::uintptr_t kStringDestroy = 0x00401b60;        // ~string

constexpr std::size_t kShared = 0xc0;
constexpr std::size_t kDrawThread = 0xc4;
constexpr std::size_t kGraphics = 0xc8;
constexpr std::size_t kGroup = 0x38;          // the dialog's CScreenGroup part
constexpr std::size_t kAddressEdit = 0x154;   // CEditControl*
constexpr std::size_t kAddressLabel = 0x168;  // CScreenElement* (probably the address's label)
constexpr std::size_t kEventHandle = 8;       // CEvent::hHandle
constexpr std::uint32_t kTextBusy = 0x900b3;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::uint32_t kAllChars = 0xffffffffu;
constexpr std::uint32_t kLinePulseEvent = 289;  // Win32\synchronize.ipp, CEvent::Pulse
constexpr std::int32_t kRequestedState = 1;     // probably "close / pick a connection"
constexpr int kVectorSlotGrow = 1;              // the list's vtable slot 1 (0)
constexpr std::uint32_t kShortcutShift = 6;     // 0x40 bytes per CConnectionShortcut
constexpr std::size_t kShortcutBytes = 0x40;

std::uintptr_t Addr(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }

MenuSharedData& Shared(std::uintptr_t self) {
    return *reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(Field(self, kShared)));
}

// The inlined WCValOrderedVector<CConnectionShortcut>::operator[](index)
// (0x47dd1a..0x47dd72): the element's index.
std::uint32_t ShortcutIndex(watcom::VectorBase& list, std::int32_t index) {
    const auto lastIndex = static_cast<std::int32_t>(list.length - 1);
    if (index >= 0 && index <= lastIndex) {
        return static_cast<std::uint32_t>(index);
    }
    const std::uintptr_t self = Addr(&list);
    if (list.length != 0) {
        const std::int32_t clamped = index < 0 ? 0 : lastIndex;
        CallThis(S3RE_CALL(kErrorHook, NoOp), self);
        return static_cast<std::uint32_t>(clamped);
    }
    CallThis(S3RE_CALL(kErrorHook, NoOp), self);
    CallThis(S3RE_CALL(kErrorHook, NoOp), self);
    if (list.capacity == 0 &&
        CallThis(S3RE_CALL(kShortcutResize, WCValOrderedVector_CConnectionShortcut_resize), self, 1u) == 0) {
        return 0;
    }
    CallVirtual(self, kVectorSlotGrow, 0u);
    list.length = 1;
    return 0;
}

bool IsTcpIp(std::uintptr_t shortcut) {
    const auto* provider = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(
        CallThis(S3RE_CALL(kGetServiceProvider, DirectX_CConnectionShortcut_GetServiceProvider), shortcut)));
    return std::memcmp(provider, g_dpspGuidTcpip.get(), 16) == 0;
}

// The address controls shown for TCP/IP, hidden otherwise (0x47dd8f).
void ShowAddressControls(std::uintptr_t self, bool show) {
    const std::uintptr_t edit = Field(self, kAddressEdit);
    const std::uintptr_t element = edit == 0 ? 0 : ElementAt(edit + 4);
    const std::uint32_t flag = show ? 1u : 0u;
    CallThis(S3RE_CALL(kShowChild, CScreenGroup_ShowChild), self + kGroup, flag, element);
    CallThis(S3RE_CALL(kShowChild, CScreenGroup_ShowChild), self + kGroup, flag, Field(self, kAddressLabel));
}

// The current shortcut = a default one (states 6 / 5).
void ResetCurrentShortcut(MenuSharedData& shared) {
    alignas(4) std::uint8_t local[kShortcutBytes];
    const std::uint32_t made =
        CallThis(S3RE_CALL(kShortcutConstruct, DirectX_CConnectionShortcut_ConstructEmpty), Addr(local));
    __try {
        CallThis(S3RE_CALL(kShortcutAssign, DirectX_CConnectionShortcut_Assign), Addr(shared.shortcut), made);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kShortcutDestroy, DirectX_CConnectionShortcut_Destroy), Addr(local));
        }
    }
    CallThis(S3RE_CALL(kShortcutDestroy, DirectX_CConnectionShortcut_Destroy), Addr(local));
}

// location = string(string("")), the text by _Tidy(false) + assign(ptr, n)
// and the copy by string(x, 0, -1) (states 8, 9).
void BuildLocation(String* location) {
    const std::uint8_t allocator = 0;  // uninitialized frame bytes in the original
    const char* const empty = texts::kEmpty.c_str();
    if (empty == nullptr) {  // never (a static text)
        return;
    }
    String text;
    ui::message::StartEmpty(&text, allocator);
    msvc6::String_AssignChars(&text, nullptr, empty, msvc6::detail::Length(empty));
    __try {
        String copy;
        msvc6::String_FromSubstr(&copy, nullptr, &text, 0, kAllChars, &allocator);
        __try {
            msvc6::String_AssignSubstr(location, nullptr, &copy, 0, msvc6::detail::Npos());
        } __finally {
            if (AbnormalTermination()) {
                ui::message::TidyFree(&copy);
            }
        }
        msvc6::String_Tidy(&copy, nullptr, 1);
    } __finally {
        if (AbnormalTermination()) {
            ui::message::TidyFree(&text);
        }
    }
    msvc6::String_Tidy(&text, nullptr, 1);
}

// VERIFY(PulseEvent(lpNetToEvent->hHandle)) (0x47de22..0x47df3b).
void PulseNetThread(MenuSharedData& shared) {
    std::uint32_t flags = 0;  // bit 0: the location is built
    String location;
    const auto handle =
        *reinterpret_cast<void* const*>(static_cast<std::uintptr_t>(shared.net_to_event) + kEventHandle);
    if (g_importPulseEvent.get()(handle) == 0) {
        ui::message::StartEmpty(&location, 0);
        __try {
            BuildLocation(&location);
        } __finally {
            if (AbnormalTermination()) {
                ui::message::TidyFree(&location);
            }
        }
        flags = 1;
        __try {
            const std::uint32_t error = g_importGetLastError.get()();
            S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
                texts::kVerifyPulseEvent.c_str(), texts::kSynchronizeIpp.c_str(), kLinePulseEvent, error, &location);
        } __finally {
            if (AbnormalTermination() && (flags & 1) != 0) {
                CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &location);
            }
        }
    }
    if ((flags & 1) != 0) {  // only after ThrowWin32Error returned
        __try {
            msvc6::String_Erase(&location, nullptr, 0, msvc6::detail::Npos());
        } __finally {
            if (AbnormalTermination()) {
                ui::message::TidyFree(&location);
            }
        }
        msvc6::String_Tidy(&location, nullptr, 1);
    }
}

// The part under the lock (0x47dcca..0x47df40).
void SelectProvider(std::uintptr_t self, std::int32_t index) {
    MenuSharedData& shared = Shared(self);
    const std::uint32_t checked = CallThis(S3RE_CALL(kIndexCheck, WCValOrderedVector_CConnectionShortcut_IndexCheck),
                                           Addr(&shared.shortcuts), static_cast<std::uint32_t>(index));
    const std::uintptr_t chosen = shared.shortcuts.data + (checked << kShortcutShift);
    if ((CallThis(S3RE_CALL(kSameConnection, DirectX_CConnectionShortcut_SameConnection), Addr(shared.shortcut),
                  chosen) &
         0xff) != 0) {
        return;
    }
    const std::uint32_t element = ShortcutIndex(shared.shortcuts, index);
    ShowAddressControls(self, IsTcpIp(shared.shortcuts.data + (element << kShortcutShift)));
    ResetCurrentShortcut(shared);
    shared.requested_state = kRequestedState;
    PulseNetThread(shared);
}

}  // namespace

// Purpose: The connection dialog's network type list: when another
// connection type is picked, shows the IP address field only for TCP/IP and
// tells the menu's net thread to drop the current connection (refused while
// a network task runs).
std::uint32_t __fastcall CConnectionDialog_OnProviderSelected(std::uintptr_t self, void* /*edx*/,
                                                              std::uint32_t /*sender*/, std::int32_t index) {
    if (Shared(self).busy != 0) {
        MessageForm form;
        form.copy = CopyBy::kConstruct;
        return ui::message::ShowTextMessage(Field(self, kGraphics), Field(self, kDrawThread), kTextBusy, kAnyRace, 0,
                                            form);
    }
    std::uint32_t lock = 0;  // a Win32::CLock
    CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), &lock,
             CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Field(self, kShared)));
    __try {
        SelectProvider(self, index);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
        }
    }
    return CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
}

using ProviderSelectedFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t sender,
                                                      std::int32_t index);
S3RE_HOOK(0x0047db90, CConnectionDialog_OnProviderSelected, ProviderSelectedFn,
          Original_CConnectionDialog_OnProviderSelected, CConnectionDialog_OnProviderSelected);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h; as
// connection_search_new_game.cpp): the dialog and its shared data in the
// scene (busy now and then; the shortcut list with 1..4 elements, the index
// -2..5 so that it gets clamped; lpNetToEvent a scene event with a null
// handle, so PulseEvent fails and ThrowWin32Error (stubbed) is reached).
// Recording stubs: IndexCheck, SameConnection, the error hook,
// GetServiceProvider (DPSPGUID_TCPIP or a scene GUID), ShowChild, the
// shortcut's constructor / operator= / destructor, ThrowWin32Error,
// TextAddress, ShowMessageBox, the locks; any stub may throw. Compared:
// EAX, the scene, the heap and the calls. Written in b3-part8, run in t5.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::uint32_t kAccessViolation = 0xc0000005;
constexpr std::size_t kThis = 0x100;
constexpr std::size_t kSharedAt = 0x800;
constexpr std::size_t kEventAt = 0x3600;
constexpr std::size_t kGuidAt = 0x3700;
constexpr std::size_t kText = 0x3c00;
constexpr std::size_t kEditAt = 0x3900;
constexpr std::size_t kEditVbTable = 0x3980;
constexpr std::size_t kEditElement = 0x3a00;

void Compare(test::Context& ctx, ProviderSelectedFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kIndexCheck, 1>().This<kSameConnection, 1>().This<kErrorHook, 0>().This<kGetServiceProvider, 0>();
    stubs.This<kShowChild, 2>().This<kShortcutConstruct, 0>().This<kShortcutAssign, 1>().This<kShortcutDestroy, 0>();
    stubs.This<kThrowWin32Error, 3>();
    stubs.This<ui::message::kTextAddress, 2>().This<ui::message::kShowMessageBox, 2>();
    stubs.This<kGetLock, 0>().This<kLockConstruct, 1>().This<kLockDestroy, 0>();
    dt::Ctl().stringArgs[ui::message::kShowMessageBox] = 1;
    // ThrowWin32Error's location string (argument 2): its contents, not its
    // allocator byte, which the original takes from the uninitialized frame
    // byte [esp+0x13] (0x47de3c; docs/reimplementation_notes.md, ours 0).
    dt::Ctl().stringArgs[kThrowWin32Error] = 1u << 2;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kIndexCheck) {
            *eax = args[0] & 3;
        } else if (id == kSameConnection) {
            *eax = rng.Chance(1, 4) ? 1u : 0u;
        } else if (id == kGetServiceProvider) {
            *eax = rng.Chance(1, 2) ? g_dpspGuidTcpip.address() : scene::SceneAt(kGuidAt);
        } else if (id == ui::message::kTextAddress) {
            const std::uint32_t pick = rng.Below(4);
            *eax = pick == 0 ? 0 : pick == 1 ? texts::kEmpty.address() : scene::SceneAt(kText);
        }
        return true;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + kShared, scene::SceneAt(kSharedAt));
        auto* shared = reinterpret_cast<MenuSharedData*>(s + kSharedAt);
        shared->busy = fill.Chance(1, 5) ? 1 : 0;
        shared->net_to_event = scene::SceneAt(kEventAt);
        scene::Put32(kEventAt + kEventHandle, 0);
        shared->shortcuts.length = 1 + fill.Below(4);
        shared->shortcuts.data = scene::SceneAt(0x1000);
        // The address edit: null or a scene object whose vbptr leads to its
        // element (a random pointer only made both runs fault on it).
        if (fill.Chance(1, 4)) {
            scene::Put32(kThis + kAddressEdit, 0);
        } else {
            scene::Put32(kThis + kAddressEdit, scene::SceneAt(kEditAt));
            dt::SceneVbPtr(kEditAt + 4, kEditVbTable, static_cast<std::int32_t>(kEditElement - (kEditAt + 4)));
        }
        const std::uint32_t length = fill.Below(30);
        for (std::uint32_t k = 0; k < length; ++k) {
            s[kText + k] = static_cast<std::uint8_t>('a' + fill.Below(26));
        }
        s[kText + length] = 0;
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Next32();
        const auto index = static_cast<std::int32_t>(fill.Below(8)) - 2;
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 8) ? static_cast<int>(fill.Below(4)) : -1;
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(10)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt, [&] {
            return Original_CConnectionDialog_OnProviderSelected(self, nullptr, sender, index);
        });
        const scene::Result r2 =
            dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, sender, index); });
        if (options.failAllocation >= 0 &&
            (r1.caught.code == kAccessViolation || r2.caught.code == kAccessViolation)) {
            continue;  // a failed fake allocation (see connection_search_new_game.cpp)
        }
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "CConnectionDialog_OnProviderSelected", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            ++failures;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
}

// Wrong: the address controls are always shown.
std::uint32_t __fastcall WrongOnProviderSelected(std::uintptr_t self, void* edx, std::uint32_t sender,
                                                 std::int32_t index) {
    const std::uint32_t result = CConnectionDialog_OnProviderSelected(self, edx, sender, index);
    ShowAddressControls(self, true);
    return result;
}

}  // namespace

S3RE_TEST(ConnectionProviderSelected_MatchOriginal) {
    Compare(ctx, &CConnectionDialog_OnProviderSelected, 3000);
}

S3RE_TEST(ConnectionProviderSelected_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnProviderSelected, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

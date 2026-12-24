// Menus::priv::CDownloadDialog::CDownloadDialog (0x0043cad0;
// Dirk\LobbyDialogs.cpp, r20-part1). thiscall (graphics, drawThread,
// sharedData, mostDerived) ret 0x10. EAX = this. Only caller
// CLogonStatusDialog::RunDownloadDialog 0x43bed0 (operator new 0x12c). The
// dialog shown while a game update is downloaded: it starts the FTP thread
// that fetches the patch files.
//
//   most derived: vbptrs +4 = 0x656eac, +0x3c = 0x656ea4, the virtual base
//     CScreenElement() 0x415610 at +0x10c;
//   CDialog(ScaleBy4(50, 40, 150, 90), background GuiImagePointer(0x20010),
//     not most derived) as CLogonStatusDialog's;
//   +0xc8 graphics, +0xc0 drawThread, +0xc4 sharedData (CMenuSharedData*),
//     +0xcc thread, +0xd0 text, +0xd4 button = 0;
//   two member functors (vtable 0x656ea0): +0xd8 {this, 0x43d1e0}, +0xf0
//     {this, 0x43d1a0}; the vtables (+0 0x656e98, +0x38 0x656e8c, the
//     element 0x656e08), the vtordisp (displacement - 0x108);
//   under the shared data's lock (GetLock 0x4672d0, CLock 0x60da00 /
//     ~CLock 0x60da20):
//     DebugLog("PATCH: Using FTP server %s") for each string of the shared
//       data's vector +0x284 and DebugLog("PATCH: Downloading Patchfile %s")
//       for each of +0x2a0 (the length re-read per element; the elements
//       through the inlined WCValOrderedVector<String>::operator[], see
//       StringAt);
//     a CFTPThread (operator new 0xd8; 0x464a10 (&servers[0], &files,
//       sharedData+0x2bc, 0, 1); servers[0] through the inlined operator[]
//       with its resize inlined too) -> +0xcc; null: Win32::
//       ThrowOutOfMemory("lpFTP", LobbyDialogs.cpp, 0x2a0); the block is
//       freed when the constructor throws (the original's unwind state 3);
//     CMessagedThread::Start(the application's thread base) 0x60f390 on it
//       (g_app's virtual base; null without an application);
//   a CTextButton (operator new 0x94; 0x41b640 (ScaleBy4(120, 79, 145, 85),
//     0x90073, 0, 0x20001, 1)) -> +0xd4, a CStaticText (operator new 0x44;
//     0x41c680 (ScaleBy4(55, 45, 145, 75), 0x90074, 0x24)) -> +0xd0 (null
//     when operator new fails; the blocks freed when a constructor throws);
//     the text's SetFormat(0x10) 0x41ca50 (also on null, as the original);
//     the button's +8 = &functor 0xd8, +0x38 = &functor 0xf0;
//   AddChild 0x416f10: the button's element (null for none), the text.
//
// Difference from the original (docs/todo/known-differences.md): the
// label takes its allocator byte from the low byte of its rectangle's
// address (ui_static_text.cpp), a stack address here; never read.
//
// Unwinding (funcinfo 0x63482d): the operator new block being constructed
// is freed (states 3, 5, 6), the lock released (2), the CDialog part and,
// most derived, the element destroyed (1, 0), as the C++ compiler does for
// ours. Not mirrored: state 4's action (a DebugLog inside the inlined
// resize of servers[0], reached only when that resize runs out of memory).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/app_thread.h"
#include "game/globals.h"
#include "game/net/ftp_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/difftest.h"
#include "watcom/error_hook.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
s3re::msvc6::String* __fastcall ScalarDeletingDestructor_44e300(s3re::msvc6::String* self, void*,
                                                          std::uint32_t flags);  // msvc6/deleting_destructors.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
}  // namespace s3re::game

namespace s3re::watcom {
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void*, std::uint32_t n);  // watcom/string_vector.cpp
std::uint32_t __fastcall LobbyStringVector_Resize_44e340(VectorBase* self, void*,
                                                         std::uint32_t n);  // watcom/lobby_record_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using msvc6::String;

namespace dld {
constexpr std::uint32_t kFtpThreadBytes = sizeof(menus::CFTPThread);  // 0xd8  // the CFTPThread with its CThread virtual base
S3RE_CODE_CONSTANT std::uintptr_t kResize44e340 = S3RE_CODE(0x0044e340, LobbyStringVector_Resize_44e340);      // WCValVector<String>::resize (no length clamp)
S3RE_CODE_CONSTANT std::uintptr_t kResize40a580 = S3RE_CODE(0x0040a580, StringVector_Resize);      // WCValVector<String>::resize (clamps the length)
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x0044e300, ScalarDeletingDestructor_44e300);     // String's scalar deleting destructor (flags)
constexpr std::uint32_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (fastcall name, file; line)
constexpr std::uint32_t kBackground = 0x20010;
constexpr std::int32_t kOutOfMemoryLine = 0x2a0;
constexpr std::uint32_t kButtonTextId = 0x90073;  // raw-ok: text id
constexpr std::uint32_t kTextId = 0x90074;        // raw-ok: text id
constexpr std::uint32_t kButtonGfx = 0x20001;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kTextFormat = 0x10;
constexpr std::uint32_t kAllChars = 0xffffffffu;
}  // namespace dld

void ErrorHook(watcom::VectorBase* v) { watcom::ErrorHook(v); }

String* Strings(watcom::VectorBase* v) { return static_cast<String*>(v->data); }

// The inlined resize(1) of the third operator[] (0x43cdfc..0x43cec6): a
// block of one string; the first min(filled, 1) strings copied (0x408cc0),
// every filled one destroyed (0x44e300 (0)), the old block freed. False
// when operator new fails (after the error hook).
bool ResizeToOne(watcom::VectorBase* v) {
    const std::int32_t keep = v->filled < 1 ? v->filled : 1;
    auto* const block = static_cast<String*>(msvc6::GameOperatorNew(sizeof(String)));
    if (block == nullptr) {
        ErrorHook(v);
        return false;
    }
    for (std::int32_t k = 0; k < keep; ++k) {
        block[k].FromSubstrDefault(&Strings(v)[k], 0, dld::kAllChars);
    }
    for (std::int32_t k = 0; k < v->filled; ++k) {  // `filled` re-read, as the original
        S3RE_CALL(dld::kStringDestroy, msvc6::ScalarDeletingDestructor_44e300)(&Strings(v)[k], nullptr, 0);
    }
    msvc6::GameOperatorDelete(Strings(v));
    v->data = block;
    v->filled = keep;
    v->capacity = 1;
    return true;
}

enum class Resize { Call44e340, Call40a580, Inline };

// The inlined WCValOrderedVector<String>::operator[](index): an index in
// 0..length-1 (signed) is used as it is; otherwise a non-empty vector
// clamps it (below 0: 0, else length - 1) after the error hook; an empty
// one calls the hook twice, then, without capacity, resize(1) (on failure:
// index 0 at once), then vtable slot 1 (0) and length = 1, and uses index 0.
// The three copies differ only in their resize (the second clamps the
// length to 1 after it; the length is 0 there, so that is dead). Returns
// the element's address (the data pointer read last).
String* StringAt(watcom::VectorBase* v, std::int32_t index, Resize resize) {
    const std::uint32_t length = v->length;
    const std::int32_t last = static_cast<std::int32_t>(length - 1);
    std::int32_t at = index;
    if (index < 0 || index > last) {
        if (length != 0) {
            at = index < 0 ? 0 : last;
            ErrorHook(v);
        } else {
            ErrorHook(v);
            ErrorHook(v);
            at = 0;
            bool grown = true;
            if (v->capacity == 0) {
                switch (resize) {
                case Resize::Call44e340: grown = S3RE_CALL(dld::kResize44e340, watcom::LobbyStringVector_Resize_44e340)(v, nullptr, 1) != 0; break;
                case Resize::Call40a580:
                    grown = S3RE_CALL(dld::kResize40a580, watcom::StringVector_Resize)(v, nullptr, 1) != 0;
                    if (grown && v->length > 1) {
                        v->length = 1;
                    }
                    break;
                case Resize::Inline:
                    grown = ResizeToOne(v);
                    if (grown && v->length > 1) {  // dead: the length is 0 here
                        v->length = 1;
                    }
                    break;
                }
            }
            if (grown) {
                v->Virtual().LengthChanged(0);
                v->length = 1;
            }
        }
    }
    return &Strings(v)[at];
}

const char* CStr(const String* s) { return s->ptr != nullptr ? s->ptr : g_stringNullBuffer.get(); }

// The thread that downloads the patch files (operator new; the block is
// freed when the constructor throws). Null without memory.
menus::CFTPThread* NewDownloadThread(MenuSharedData* shared) {
    void* const block = msvc6::GameOperatorNew(dld::kFtpThreadBytes);
    if (block == nullptr) {
        return nullptr;
    }
    menus::CFTPThread* thread = nullptr;
    framework::UndoOnUnwind(
        [&] {
            const String* const server = StringAt(&shared->patch_servers, 0, Resize::Inline);
            thread = static_cast<menus::CFTPThread*>(block)->ConstructFiles(server, &shared->patch_files,
                                                                            &shared->patch_versions, 0, 1);
        },
        [&] { msvc6::GameOperatorDelete(block); });
    return thread;
}

// 0x43cc1f..0x43cf77: under the shared data's lock: the log lines and the
// FTP thread.
void StartDownloadLocked(CDownloadDialog* dialog) {
    MenuSharedData* const& shared = dialog->shared;
    for (std::uint32_t i = 0; i < shared->patch_servers.length; ++i) {
        GameDebugLog(texts::kPatchUsingFtpServer,
                     CStr(StringAt(&shared->patch_servers, static_cast<std::int32_t>(i), Resize::Call44e340)));
    }
    for (std::uint32_t i = 0; i < shared->patch_files.length; ++i) {
        GameDebugLog(texts::kPatchDownloadingPatchfile,
                     CStr(StringAt(&shared->patch_files, static_cast<std::int32_t>(i), Resize::Call40a580)));
    }
    dialog->thread = NewDownloadThread(shared);
    if (dialog->thread == nullptr) {
        S3RE_CALL(dld::kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpFtp, texts::kLobbyDialogsFile,
                                                                  dld::kOutOfMemoryLine);
    }
    dialog->thread->Start(framework::AppThread());
}

}  // namespace

CDownloadDialog::CDownloadDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                 MenuSharedData* sharedData)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCDownloadDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCDownloadDialog))),
      CDialog(Scaled(50, 40, 150, 90), ui::build::GuiImage(graphicsData, dld::kBackground)),
      draw_thread(drawThread),
      shared(sharedData),
      graphics(graphicsData),
      thread(nullptr),
      text(nullptr),
      button(nullptr),
      poll_functor(this, S3RE_CALL(0x0043d1e0, CDownloadDialog_OnPoll)),
      cancel_functor(this, S3RE_CALL(0x0043d1a0, ui::CDownloadDialog_Cancel)) {
    S3RE_PART_FUNCTION(CDownloadDialog_ConstructPart, 24);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCDownloadDialog_ScreenGroup);
    S3RE_ORIGINAL_VTABLE(this, kCDownloadDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCDownloadDialog_ScreenElement);
    WithSharedLock(shared, [this] { StartDownloadLocked(this); });

    button = new ui::CTextButton(Place{Scaled(120, 79, 145, 85)}, dld::kButtonTextId, 0, dld::kButtonGfx);
    text = new ui::CStaticText(Place{Scaled(55, 45, 145, 75)}, dld::kTextId, dld::kTextFlags);
    text->SetFormat(dld::kTextFormat);
    button->timer_functor = &poll_functor;
    button->click_functor = &cancel_functor;
    CScreenGroup::AddChild(button->Element());
    CScreenGroup::AddChild(text);
}

}  // namespace s3re::game

namespace s3re::game::ui {

extern "C" CDownloadDialog* __fastcall CDownloadDialog_ConstructPart(CDownloadDialog* self, S3RE_PART_EDX(void* edx)
                                                                     gfx::CGraphicsData* graphics,
                                                                     menus::CDrawThread* drawThread,
                                                                     MenuSharedData* sharedData,
                                                                     std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the dialog shown while a game update is downloaded from
// the lobby's FTP servers, and starts the thread that downloads it.
s3re::game::CDownloadDialog* __fastcall CDownloadDialog_Construct(CDownloadDialog* dialog, void*,
                                                                  gfx::CGraphicsData* graphics,
                                                                  menus::CDrawThread* drawThread,
                                                                  MenuSharedData* sharedData,
                                                                  std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CDownloadDialog_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphics, drawThread, sharedData, mostDerived);
    });
}

S3RE_HOOK(0x0043cad0, CDownloadDialog_Construct, decltype(&CDownloadDialog_Construct), Original_CDownloadDialog_Construct,
          CDownloadDialog_Construct);

#if S3RE_WITH_TESTS
namespace {

namespace kit = ui::kit;
using msvc6::String;

constexpr std::size_t kGraphics = 0x0100;  // the graphics data and the thread (only passed on)
constexpr std::size_t kApp = 0x0140;       // the application (its vbptr at +4)
constexpr std::size_t kShared = 0x0800;    // the shared data
constexpr std::size_t kStrings = 0x0c00;   // four strings for each vector, their texts in kit::MakeString's slots

// The lock is a local variable of the constructor: its address is not recorded.
std::uint32_t __fastcall LockStub(std::uint32_t self, void*, std::uint32_t section) {
    kit::Record(0x0060da00, 0, &section, 1, false);
    return self;
}
std::uint32_t __fastcall UnlockStub(std::uint32_t, void*) { return kit::Record(0x0060da20, 0, nullptr, 0); }

// (The server's string object by its bytes: in a block just made for an
// empty vector it is not initialized.)
menus::CFTPThread* __fastcall FtpStub(menus::CFTPThread* self, void*, std::uint32_t server, std::uint32_t files,
                                      std::uint32_t versions, std::uint32_t owner, std::uint32_t mostDerived) {
    const std::uint32_t values[] = {server, files, versions, owner, mostDerived};
    kit::Record(0x00464a10, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self)), values, 5);
    return self;
}

// A WCValOrderedVector<String> with up to three strings, sometimes with a
// length, a capacity or a block that doesn't go with them (the index check).
void MakeVector(test::Rng& r, std::uint8_t* buffer, watcom::VectorBase& vector, std::size_t strings, std::size_t slot) {
    const std::uint32_t n = r.Below(4);
    vector.vtable = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(buffer + kit::kVtable));
    vector.length = r.Chance(1, 4) ? 0 : n;
    vector.filled = static_cast<std::int32_t>(n);
    vector.capacity = r.Chance(1, 2) ? 0 : n + r.Below(2);
    vector.data = buffer + strings;
    for (std::size_t k = 0; k < 4; ++k) {
        kit::MakeString(r, buffer, *reinterpret_cast<String*>(buffer + strings + sizeof(String) * k), slot + k);
    }
}

void Compare(test::Context& ctx, decltype(&CDownloadDialog_Construct) ours, int cases) {
    kit::Stubs stubs;
    stubs.This<0x004672d0, 0>()    // CMenuSharedData::GetLock
        .This<0x0060f390, 1>()     // Win32::CMessagedThread::Start
        .This<0x0059f200, 0>()     // the containers' error hook
        .Cdecl<0x00428720, 2>();   // DebugLog
    const test::ScopedJump lock(0x0060da00, reinterpret_cast<const void*>(&LockStub));
    const test::ScopedJump unlock(0x0060da20, reinterpret_cast<const void*>(&UnlockStub));
    const test::ScopedJump ftp(0x00464a10, reinterpret_cast<const void*>(&FtpStub));
    const auto with = [](decltype(&CDownloadDialog_Construct) fn) {
        return [fn](CDownloadDialog* dialog, test::Rng& r, std::uint32_t mostDerived) {
            const std::uintptr_t base = kit::Current().base;
            auto* const buffer = reinterpret_cast<std::uint8_t*>(base);
            auto* const shared = reinterpret_cast<MenuSharedData*>(base + kShared);
            MakeVector(r, buffer, shared->patch_servers, kStrings, 0);
            MakeVector(r, buffer, shared->patch_files, kStrings + 4 * sizeof(String), 4);
            kit::VbPtr(buffer, kApp + 4, 0x10, 0);
            const std::uint32_t app = r.Chance(1, 4) ? 0 : static_cast<std::uint32_t>(base + kApp);
            test::WriteCode(g_app.address(), &app, sizeof(app));
            if (r.Chance(1, 8)) {
                kit::g_dialogRun.failingSize = dld::kFtpThreadBytes;
                kit::g_dialogRun.throwAt = -1;  // (one exception per run: a second one while unwinding ends the program)
            }
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(base + kGraphics),
                      reinterpret_cast<menus::CDrawThread*>(base + kGraphics + 0x10), shared, mostDerived);
        };
    };
    std::uint32_t savedApp;
    std::memcpy(&savedApp, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(g_app.address())), sizeof(savedApp));
    kit::CompareDialogConstructors<CDownloadDialog>(
        ctx, "CDownloadDialog", cases, 40, vbtables::kCDownloadDialog, vbtables::kCDownloadDialog_group,
        with(Original_CDownloadDialog_Construct), with(ours), [](CDownloadDialog*) {
            // The label's stack byte, see above. (Not through dialog->text: when the label's constructor
            // throws, its block is freed with the byte in it and dialog->text not set.)
            if (kit::g_dialogRun.lastLabel != 0) {
                reinterpret_cast<CStaticText*>(kit::g_dialogRun.lastLabel)->text.allocator = 0;
            }
        });
    test::WriteCode(g_app.address(), &savedApp, sizeof(savedApp));
}

// Wrong: the button's two actions exchanged.
CDownloadDialog* __fastcall WrongConstruct(CDownloadDialog* self, void* edx, gfx::CGraphicsData* graphics,
                                           menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                                           std::uint32_t mostDerived) {
    CDownloadDialog* const result = CDownloadDialog_Construct(self, edx, graphics, drawThread, sharedData, mostDerived);
    self->button->click_functor = &self->poll_functor;
    self->button->timer_functor = &self->cancel_functor;
    return result;
}

}  // namespace

S3RE_TEST(LobbyDownloadDialog_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CDownloadDialog_Construct, 1000);
    S3RE_EXPECT(kit::g_dialogsThrown > 100);
}

S3RE_TEST(LobbyDownloadDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

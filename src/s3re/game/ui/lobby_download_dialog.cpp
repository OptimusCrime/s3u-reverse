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
// The EH unwinding (funcinfo 0x63482d) is mirrored: a throwing callee
// frees the operator-new block being constructed (states 3, 5, 6),
// releases the lock (state 2), calls ~CDialog 0x42a0a0 on this + 0xc4 (as
// the original's state-1 action does) and ~CScreenElement 0x4156b0 on the
// virtual base when it was built here (state 0). Not mirrored: state 4's
// action (a DebugLog inside the inlined resize of servers[0], reached only
// when that resize runs out of memory).

#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/net/menu_shared_lock.h"
#include "game/net/ftp_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/framework/app_thread.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_scene_stubs.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uintptr_t __fastcall ScalarDeletingDestructor_44e300(std::uintptr_t self, void*,
                                                          std::uint32_t flags);  // msvc6/deleting_destructors.cpp
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
void NoOp();  // ai/ai_constant_slots.cpp
// framework/win32_thread_members.cpp
std::uint32_t __fastcall Win32_CMessagedThread_Start(void* self, void* edx, void* parent);
std::uint32_t __fastcall CDialog_Destroy(std::uintptr_t self, void*);  // ui/ui_control_destructors.cpp
}  // namespace s3re::game

namespace s3re::watcom {
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void*, std::uint32_t n);  // watcom/string_vector.cpp
std::uint32_t __fastcall LobbyStringVector_Resize_44e340(VectorBase* self, void*,
                                                         std::uint32_t n);  // watcom/lobby_record_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game::ui {

namespace {

using msvc6::String;

namespace dld {
constexpr std::uint32_t kFtpThreadBytes = 0xd8;  // the CFTPThread with its CThread virtual base
S3RE_CODE_CONSTANT std::uint32_t kDialogDestruct = S3RE_CODE(0x0042a0a0, CDialog_Destroy);    // CDialog::~CDialog (unwinding)
S3RE_CODE_CONSTANT std::uint32_t kErrorHook = S3RE_CODE(0x0059f200, NoOp);         // the Watcom containers' (empty) error hook
S3RE_CODE_CONSTANT std::uint32_t kResize44e340 = S3RE_CODE(0x0044e340, LobbyStringVector_Resize_44e340);      // WCValVector<String>::resize (no length clamp)
S3RE_CODE_CONSTANT std::uint32_t kResize40a580 = S3RE_CODE(0x0040a580, StringVector_Resize);      // WCValVector<String>::resize (clamps the length)
S3RE_CODE_CONSTANT std::uint32_t kStringDestroy = S3RE_CODE(0x0044e300, ScalarDeletingDestructor_44e300);     // String's scalar deleting destructor (flags)
S3RE_CODE_CONSTANT std::uint32_t kFtpThreadConstruct = S3RE_CODE(0x00464a10, CFTPThread_ConstructFiles);  // CFTPThread::CFTPThread
constexpr std::uint32_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (fastcall name, file; line)
S3RE_CODE_CONSTANT std::uint32_t kThreadStart = S3RE_CODE(0x0060f390, Win32_CMessagedThread_Start);       // Win32::CMessagedThread::Start(parent)
S3RE_CODE_CONSTANT std::uint32_t kMember43d1e0 = S3RE_CODE(0x0043d1e0, CDownloadDialog_OnPoll);      // functor member (+0xd8)
S3RE_CODE_CONSTANT std::uint32_t kMember43d1a0 = S3RE_CODE(0x0043d1a0, CDownloadDialog_Cancel);      // functor member (+0xf0)
constexpr std::uint32_t kBackground = 0x20010;
constexpr std::int32_t kOutOfMemoryLine = 0x2a0;
constexpr std::uint32_t kButtonTextId = 0x90073;  // raw-ok: text id
constexpr std::uint32_t kTextId = 0x90074;        // raw-ok: text id
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kTextFormat = 0x10;
constexpr std::uint32_t kAllChars = 0xffffffffu;
}  // namespace dld

void ErrorHook(watcom::VectorBase* v) { S3RE_CALL_AS(dld::kErrorHook, NoOp, void(__fastcall*)(watcom::VectorBase*))(v); }

String* Strings(watcom::VectorBase* v) { return build::As<String>(v->data); }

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
        S3RE_CALL(dld::kStringDestroy, msvc6::ScalarDeletingDestructor_44e300)(
            reinterpret_cast<std::uintptr_t>(&Strings(v)[k]), nullptr, 0);
    }
    msvc6::GameOperatorDelete(Strings(v));
    v->data = build::Address(block);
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
                    grown = S3RE_CALL(dld::kResize40a580, watcom::StringVector_Resize)(reinterpret_cast<watcom::PtrVector*>(v), nullptr, 1) != 0;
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

// The constructors return `this` as a pointer or as an address.
template <typename Object>
Object* AsObject(Object* object) {
    return object;
}
template <typename Object>
Object* AsObject(std::uint32_t address) {
    return build::As<Object>(address);
}

// operator new(bytes), then `construct(block)` unless it is null; the block
// is freed when the constructor throws (the original's unwind states).
template <typename Object, typename Construct>
Object* NewObject(std::uint32_t bytes, Construct construct) {
    void* const block = msvc6::GameOperatorNew(bytes);
    if (block == nullptr) {
        return nullptr;
    }
    Object* object = nullptr;
    bool built = false;
    __try {
        object = AsObject<Object>(construct(static_cast<Object*>(block)));
        built = true;
    } __finally {
        if (!built) {  // an exception: unwind states 3 / 5 / 6
            msvc6::GameOperatorDelete(block);
        }
    }
    return object;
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
    dialog->thread = NewObject<menus::CFTPThread>(dld::kFtpThreadBytes, [shared](menus::CFTPThread* block) {
        const String* const server = StringAt(&shared->patch_servers, 0, Resize::Inline);
        return S3RE_CALL(dld::kFtpThreadConstruct, CFTPThread_ConstructFiles)(
block, nullptr, server, &shared->patch_files, &shared->patch_versions, 0, 1);
    });
    if (dialog->thread == nullptr) {
        S3RE_CALL(dld::kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpFtp, texts::kLobbyDialogsFile,
                                                                  dld::kOutOfMemoryLine);
    }
    S3RE_CALL(dld::kThreadStart, Win32_CMessagedThread_Start)(dialog->thread, nullptr, framework::AppThread());
}

void ConstructParts(CDownloadDialog* dialog, gfx::CGraphicsData* graphics, menus::CDrawThread* drawThread,
                    MenuSharedData* shared, bool* dialogBuilt);

}  // namespace

// Purpose: Builds the dialog shown while a game update is downloaded from
// the lobby's FTP servers, and starts the thread that downloads it.
s3re::game::CDownloadDialog* __fastcall CDownloadDialog_Construct(CDownloadDialog* dialog, void*, gfx::CGraphicsData* graphics,
                                                    menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                                                    std::uint32_t mostDerived) {
    const bool elementBuilt = mostDerived != 0;
    if (elementBuilt) {
        build::StartMostDerived(dialog, vbtables::kCDownloadDialog, vbtables::kCDownloadDialog_group);
    }
    bool dialogBuilt = false;
    __try {
        ConstructParts(dialog, graphics, drawThread,
                       sharedData, &dialogBuilt);
    } __finally {
        if (AbnormalTermination()) {  // unwind states 1 and 0
            if (dialogBuilt) {
                // (a destructor gets the place of its class's own element)
                S3RE_CALL(dld::kDialogDestruct, CDialog_Destroy)(
                    reinterpret_cast<std::uintptr_t>(&static_cast<ui::WithElement<ui::CDialog>*>(
                                                          static_cast<ui::CDialog*>(dialog))
                                                          ->own_element),
                    nullptr);
            }
            if (elementBuilt) {
                static_cast<ui::WithElement<CDownloadDialog>*>(dialog)->own_element.Destroy();
            }
        }
    }
    return dialog;
}

namespace {

void ConstructParts(CDownloadDialog* dialog, gfx::CGraphicsData* graphics, menus::CDrawThread* drawThread,
                    MenuSharedData* shared, bool* dialogBuilt) {
    // 0x43cb25..0x43cb72: the dialog base with its background.
    RECT local{};
    const std::uint32_t background = build::GuiImage(graphics, dld::kBackground);
    dialog->ui::CDialog::Construct(*build::ScaledRect(&local, 50, 40, 150, 90), background, 0);
    *dialogBuilt = true;
    // 0x43cb77..0x43cc1c: the fields, the functors, the vtables.
    dialog->graphics = graphics;
    dialog->draw_thread = drawThread;
    dialog->shared = shared;
    dialog->thread = nullptr;
    dialog->text = nullptr;
    dialog->button = nullptr;
    dialog->poll_functor.Bind(vtables::kCDownloadDialog_functor, dialog, dld::kMember43d1e0);
    dialog->cancel_functor.Bind(vtables::kCDownloadDialog_functor, dialog, dld::kMember43d1a0);
    StoreOwnVtables(dialog, vtables::kCDownloadDialog, vtables::kCDownloadDialog_ScreenGroup,
                        vtables::kCDownloadDialog_ScreenElement);

    WithSharedLock(dialog->shared, [&] { StartDownloadLocked(dialog); });

    // 0x43cf7c..0x43d026: the button and the text (heap objects).
    dialog->button =
        NewObject<ui::CTextButton>(sizeof(ui::WithElement<ui::CTextButton>), [&local](ui::CTextButton* block) {
            return block->ConstructTextId(build::ScaledRect(&local, 120, 79, 145, 85), dld::kButtonTextId, 0,
                                          dld::kButtonStyle, 1);
        });
    dialog->text = NewObject<ui::CStaticText>(sizeof(ui::CStaticText), [&local](ui::CStaticText* block) {
        return block->ConstructTextId(build::ScaledRect(&local, 55, 45, 145, 75), dld::kTextId, dld::kTextFlags);
    });
    dialog->text->SetFormat(dld::kTextFormat);

    // 0x43d02b..0x43d071: the button's actions; the children.
    dialog->button->timer_functor = &dialog->poll_functor;
    dialog->button->click_functor = &dialog->cancel_functor;
    dialog->AddChild(build::ElementOf(dialog->button));
    dialog->AddChild(dialog->text);
}

}  // namespace

using DownloadConstructFn = s3re::game::CDownloadDialog*(__fastcall*)(s3re::game::CDownloadDialog* self, void* edx, gfx::CGraphicsData* graphics,
                                                        menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                                                        std::uint32_t mostDerived);

S3RE_HOOK(0x0043cad0, CDownloadDialog_Construct, DownloadConstructFn, Original_CDownloadDialog_Construct,
          CDownloadDialog_Construct);

#if S3RE_WITH_TESTS
// ---- tests: the scene kit (test/scene.h) with the dialog stubs
// (dialog_scene_stubs.h); the string members and the vector resizes are
// ours, on the scene heap; the FTP thread's constructor, the lock and the
// thread start are stubs (the constructor sometimes throws).

namespace {

namespace dld {
S3RE_CODE_CONSTANT std::uint32_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);           // CMenuSharedData::GetLock
S3RE_CODE_CONSTANT std::uint32_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);     // Win32::CLock::CLock(section)
S3RE_CODE_CONSTANT std::uint32_t kLockDestruct = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);      // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uint32_t kElementDestruct = S3RE_CODE(0x004156b0, CScreenElement_Destroy);   // CScreenElement::~CScreenElement (unwinding)
constexpr std::int32_t kElementVbPtr = 0x4;
constexpr std::int32_t kVtorDispBase = 0x108;
constexpr std::int32_t kSharedServers = 0x284;  // CMenuSharedData: WCValOrderedVector<String> FTP servers
constexpr std::int32_t kSharedFiles = 0x2a0;    // ... the patch files
constexpr std::uint32_t kButtonBytes = 0x94;
constexpr std::uint32_t kTextBytes = 0x44;
constexpr std::uint32_t kStringBytes = 16;
}  // namespace dld

using build::Address;

namespace scene = test::scene;
namespace ds = dialog_stubs;

constexpr std::size_t kThis = 0x400;      // the dialog (0x12c bytes)
constexpr std::size_t kVbTable = 0x100;
constexpr std::size_t kGraphicsAt = 0x200;
constexpr std::size_t kShared = 0x600;    // the CMenuSharedData (vectors at +0x284, +0x2a0)
constexpr std::size_t kServersData = 0xa00;  // 4 strings each
constexpr std::size_t kFilesData = 0xa40;
constexpr std::size_t kStringBuffers = 0x1000;  // 0x40 bytes each
constexpr std::size_t kAppAt = 0xc00;     // the application object (g_app)
constexpr std::size_t kAppVbTable = 0xc80;
constexpr std::size_t kButtonVbTable = 0x120;

enum StubId : std::uint32_t {
    kIdGetLock = 0x70, kIdLock, kIdUnlock, kIdFtp, kIdThrow, kIdStart, kIdDialogDestruct, kIdElementDestruct
};

std::uint32_t __fastcall GetLockStub(void* self, void*) {
    scene::Log({kIdGetLock, ds::NormP(self)});
    return scene::SceneAt(0x300);
}
std::uint32_t __fastcall LockStub(void* self, void*, std::uint32_t section) {
    scene::Log({kIdLock, ds::NormP(self), ds::Norm(section)});
    return scene::Address(self);
}
std::uint32_t __fastcall UnlockStub(void* self, void*) {
    scene::Log({kIdUnlock, ds::NormP(self)});
    return 0;
}
void* __fastcall ThrownDelete(void* self, void*, std::uint32_t) { return self; }

// Sometimes a constructor throws (a game exception, Win32::CHResult*).
void MaybeThrow() {
    if (!scene::Current().rng.Chance(1, 10)) {
        return;
    }
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&ThrownDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(&thrown, reinterpret_cast<const void*>(throw_info::kCHResultPointer));
}

std::uint32_t __fastcall FtpStub(void* self, void*, const String* server, std::uint32_t files, std::uint32_t unk,
                                 std::uint32_t a, std::uint32_t b) {
    scene::Log({kIdFtp, ds::NormP(self), ds::NormP(server), ds::Norm(files), ds::Norm(unk), a, b});
    ds::LogString(server);
    MaybeThrow();
    return scene::Address(self);
}
void __fastcall ThrowStub(const char* name, const char* file, std::uint32_t line) {
    scene::Log({kIdThrow, static_cast<std::uint32_t>(std::strlen(name)), static_cast<std::uint32_t>(std::strlen(file)),
                line});
}
std::uint32_t __fastcall StartStub(void* self, void*, std::uint32_t parent) {
    scene::Log({kIdStart, ds::NormP(self), ds::Norm(parent)});
    return 0;
}
std::uint32_t __fastcall ButtonStub(void* self, void*, const ds::Rect* rect, std::uint32_t id, std::uint32_t a,
                                    std::uint32_t b, std::uint32_t c) {
    ds::ButtonStub(self, nullptr, rect, id, a, b, c);
    // The button's vbptr (its element: in the scene).
    scene::Put32(kButtonVbTable + 4, 0x50);
    const std::uint32_t table = scene::SceneAt(kButtonVbTable);
    std::memcpy(static_cast<std::uint8_t*>(self) + 4, &table, 4);
    MaybeThrow();
    return scene::Address(self);
}
std::uint32_t __fastcall TextStub(void* self, void*, const ds::Rect* rect, std::uint32_t id, std::uint32_t flags) {
    ds::TextStub(self, nullptr, rect, id, flags);
    MaybeThrow();
    return scene::Address(self);
}
std::uint32_t __fastcall FormatStub(void* self, void*, std::uint32_t format) {
    // (The original calls it on null when the text's operator new failed.)
    scene::Log({ds::kIdFormat, ds::NormP(self), format});
    return 0;
}

// The destructors the unwinding calls.
std::uint32_t __fastcall DialogDestructStub(void* self, void*) {
    scene::Log({kIdDialogDestruct, ds::NormP(self)});
    return 0;
}
std::uint32_t __fastcall ElementDestructStub(void* self, void*) {
    scene::Log({kIdElementDestruct, ds::NormP(self)});
    return 0;
}

// A WCValOrderedVector<String> at `offset` with up to 3 strings.
void PutVector(test::Rng& rng, std::size_t offset, std::size_t data, std::size_t& buffer) {
    auto* v = reinterpret_cast<watcom::VectorBase*>(scene::ScenePtr(offset));
    v->vtable = scene::ThisVtableAddress();
    const std::uint32_t n = rng.Below(4);
    v->length = rng.Chance(1, 8) ? 0 : n;
    v->filled = static_cast<std::int32_t>(n);
    v->capacity = rng.Chance(1, 4) ? 0 : n + rng.Below(2);
    v->data = rng.Chance(1, 8) ? 0 : scene::SceneAt(data);
    for (std::uint32_t k = 0; k < 4; ++k) {
        scene::PutRandomString(rng, data + 16 * k, buffer);
        buffer += 0x40;
    }
}

void ConstructCompare(test::Context& ctx, DownloadConstructFn ours, int cases) {
    test::ScopedJump j1(ds::kElementConstruct, reinterpret_cast<const void*>(&ds::ElementStub));
    test::ScopedJump j2(ds::kGuiImage, reinterpret_cast<const void*>(&ds::ImageStub));
    test::ScopedJump j3(ds::kScaleRect, reinterpret_cast<const void*>(&ds::ScaleStub));
    test::ScopedJump j4(ds::kDialogConstruct, reinterpret_cast<const void*>(&ds::DialogStub));
    test::ScopedJump jd1(dld::kDialogDestruct, reinterpret_cast<const void*>(&DialogDestructStub));
    test::ScopedJump jd2(dld::kElementDestruct, reinterpret_cast<const void*>(&ElementDestructStub));
    test::ScopedJump j5(ds::kTextConstruct, reinterpret_cast<const void*>(&TextStub));
    test::ScopedJump j6(ds::kButtonConstruct, reinterpret_cast<const void*>(&ButtonStub));
    test::ScopedJump j7(ds::kSetFormat, reinterpret_cast<const void*>(&FormatStub));
    test::ScopedJump j8(ds::kAddChild, reinterpret_cast<const void*>(&ds::AddChildStub));
    test::ScopedJump j9(dld::kGetLock, reinterpret_cast<const void*>(&GetLockStub));
    test::ScopedJump j10(dld::kLockConstruct, reinterpret_cast<const void*>(&LockStub));
    test::ScopedJump j11(dld::kLockDestruct, reinterpret_cast<const void*>(&UnlockStub));
    test::ScopedJump j12(dld::kFtpThreadConstruct, reinterpret_cast<const void*>(&FtpStub));
    test::ScopedJump j13(dld::kThrowOutOfMemory, reinterpret_cast<const void*>(&ThrowStub));
    test::ScopedJump j14(dld::kThreadStart, reinterpret_cast<const void*>(&StartStub));
    scene::ThisSlot(4, 1);  // the vectors' slot 1 (0)
    std::uint8_t* const appGlobal = reinterpret_cast<std::uint8_t*>(g_app.address());
    std::uint8_t savedApp[4];
    std::memcpy(savedApp, appGlobal, 4);
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + dld::kElementVbPtr, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, dld::kVtorDispBase + 4 * fill.Below(16));
        std::size_t buffer = kStringBuffers;
        PutVector(fill, kShared + dld::kSharedServers, kServersData, buffer);
        PutVector(fill, kShared + dld::kSharedFiles, kFilesData, buffer);
        scene::Put32(kAppAt + 4, scene::SceneAt(kAppVbTable));
        scene::Put32(kAppVbTable + 4, 0x10 * fill.Below(8));
        const std::uint32_t app = fill.Chance(1, 4) ? 0 : scene::SceneAt(kAppAt);
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t drawThread = fill.Next32();
        const std::uint32_t mostDerived = fill.Chance(1, 4) ? 0 : 1 + fill.Below(0x300);
        scene::RunOptions options;
        options.seed = fill.Next64();
        if (fill.Chance(1, 6)) {
            // One of the allocations fails (the FTP thread, the button, the
            // text, a resize; strings' failures crash the original anyway).
            static constexpr std::uint32_t kSizes[] = {dld::kFtpThreadBytes, dld::kButtonBytes, dld::kTextBytes,
                                                       dld::kStringBytes};
            options.failSize = kSizes[fill.Below(4)];
        }
        auto run = [&](DownloadConstructFn fn) {
            test::WriteCode(g_app.address(), &app, 4);
            return scene::Run(initial, options, [&] {
                return ds::Norm(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                    fn(reinterpret_cast<s3re::game::CDownloadDialog*>(scene::SceneAt(kThis)), nullptr, reinterpret_cast<s3re::game::gfx::CGraphicsData*>(scene::SceneAt(kGraphicsAt)), reinterpret_cast<s3re::game::menus::CDrawThread*>(drawThread),
                       reinterpret_cast<s3re::game::MenuSharedData*>(scene::SceneAt(kShared)), mostDerived))));
            });
        };
        const scene::Result a = run(Original_CDownloadDialog_Construct);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CDownloadDialog_Construct", i)) {
            break;
        }
    }
    test::WriteCode(g_app.address(), savedApp, 4);
}

// Wrong: the patch files are logged with the server line.
std::uintptr_t __fastcall WrongConstruct(CDownloadDialog* self, void* edx, gfx::CGraphicsData* graphics,
                                         menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                                         std::uint32_t mostDerived) {
    CDownloadDialog_Construct(self, edx, graphics, drawThread, sharedData, mostDerived);
    GameDebugLog(texts::kPatchUsingFtpServer, "x");
    return reinterpret_cast<std::uintptr_t>(self);
}

}  // namespace

S3RE_TEST(LobbyDownloadDialog_MatchOriginal) {
    ConstructCompare(ctx, &CDownloadDialog_Construct, 1500);
}

S3RE_TEST(LobbyDownloadDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    ConstructCompare(probe, test::AnyFunction(&WrongConstruct), 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

// CSiedlerMainWindow::OnDisplayChange (Dirk\mainwindow.cpp; console-r11,
// was CSiedlerMainWindow::vf26) and SetGameCursor (round 13, was vf28;
// layout: main_window_layout.h).
//
// OnDisplayChange (0x0045b0d0; slot 26, WM_DISPLAYCHANGE): thiscall (hwnd,
//   bits per pixel, width, height) ret 0x10. DebugLog("BASE: OnDisplayChange
//   to %ux%ux%u", width, height, bits). Without a software cursor (+0x40):
//   +0x2c = LoadCursorA(0, IDC_ARROW), VERIFY("hCursor != NULL", line 138);
//   SetCursor(+0x2c); then, when +0x28 is not -1, +0x2c =
//   LoadCursorA(the application's instance (g_app +8), MAKEINTRESOURCE(the
//   low word of +0x28)), VERIFY(line 144). Finally SetCursor(+0x2c) (with a
//   software cursor only this). EAX: SetCursor's result (not used).
//
// SetGameCursor (0x0045c3a0; slot 28, the window's message 0x802 from the
//   console thread, dispatched by slot 30 0x45c860): thiscall (hwnd, id)
//   ret 8. With a software cursor (+0x40) it only keeps the id in +0x28
//   (EAX = the software cursor). Otherwise: +0x2c = LoadCursorA(0,
//   IDC_ARROW), VERIFY("hCursor != NULL", line 730), SetCursor(+0x2c); if
//   +0x28 was -1 (the cursor was hidden) ShowCursor(TRUE). Id -1:
//   ShowCursor(FALSE), +0x28 = -1 (EAX = ShowCursor's). Other ids go
//   through the window's cursor cache, a Watcom WCValSkipListDict<int,
//   HCURSOR> at +0x48 whose key buffer is +0xc0 (find 0x60bab0 and insert
//   0x60bbe0, Watcom library code, called by address; a found node's value
//   is the dword 4 bytes before the returned pointer): an id not in it is
//   loaded, LoadCursorA(the application's instance, MAKEINTRESOURCE(the
//   low word)), and inserted as the pair {id, cursor}; then cache[id]
//   (find, else insert the key buffer) must not be null, VERIFY
//   ("vLoadedCursor [wNewId] != NULL", line 743).
//   Finally +0x2c = cache[id] (looked up again the same way), SetCursor,
//   +0x28 = id (EAX = SetCursor's). An insert that returns null is
//   dereferenced (as the original).
//
// The VERIFY locations are "" built as the original builds them (line 138:
// through two constructed temporaries, line 144: _Tidy + assign + the copy
// constructor); their allocator byte is the low byte of the bits argument
// (the compiler used that stack slot), reproduced. The code after
// ThrowWin32Error (0x610de0, never returns), which destroys them, is not
// reached.

#include "game/framework/exception_strings.h"
#include "game/framework/main_window_layout.h"
#include "game/framework/skip_list_values.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "system/program.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "watcom/skip_list.h"

#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp

namespace {

using msvc6::String;
using Self = CSiedlerMainWindow;

constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;
constexpr std::uintptr_t kDebugLog = 0x00428720;

constexpr std::uint32_t kArrowCursor = 0x7f00;  // IDC_ARROW
constexpr std::uint32_t kNoCursorResource = 0xFFFFFFFFu;
constexpr std::uint32_t kLineArrow = 138;  // Dirk\mainwindow.cpp
constexpr std::uint32_t kLineGameCursor = 144;
constexpr std::uint32_t kLineSetArrow = 730;      // SetGameCursor's VERIFYs
constexpr std::uint32_t kLineCachedCursor = 743;
constexpr std::uintptr_t kCacheFind = 0x0060bab0;    // WCSkipNonTempBase::base_find (thiscall, key*)
constexpr std::uintptr_t kCacheInsert = 0x0060bbe0;  // WCSkipNonTempBase::base_insert (thiscall, pair*)

void ThrowCursorVerify(std::uint32_t line, const String* location,
                       const char* expression = texts::kVerifyCursorNotNull.c_str()) {
    const std::uint32_t error = LastSystemError();
    // The location is destroyed while the exception unwinds (its EH state in
    // the original, b2-part4).
    framework::DestroyedOnUnwind(const_cast<String*>(location), [&] {
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
            expression, texts::kMainWindowFile.c_str(), line, error, location);
    });
}

// Line 144's location: _Tidy + assign(text, n), the copy constructor
// (0x4078a0), assign, both temporaries freed.
void AssignThroughAssignAndCopy(String* target, const char* text, std::uint8_t allocator) {
    String fromText;
    framework::MakeEmpty(&fromText, allocator);
    msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
    String copy;
    msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu, &allocator);
    msvc6::String_AssignSubstr(target, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

}  // namespace

void* __fastcall CSiedlerMainWindow_OnDisplayChange(CSiedlerMainWindow* self, void* edx, SystemWindow* hwnd,
                                                            std::uint32_t bits, std::uint32_t width,
                                                            std::uint32_t height);
using OnDisplayChangeFn = decltype(&CSiedlerMainWindow_OnDisplayChange);

S3RE_HOOK(0x0045b0d0, CSiedlerMainWindow_OnDisplayChange, OnDisplayChangeFn,
          Original_CSiedlerMainWindow_OnDisplayChange, CSiedlerMainWindow_OnDisplayChange);

void __fastcall CSiedlerMainWindow_SetGameCursor(CSiedlerMainWindow* self, void* edx, SystemWindow* hwnd,
                                                          std::uint32_t id);
using SetGameCursorFn = decltype(&CSiedlerMainWindow_SetGameCursor);

S3RE_HOOK(0x0045c3a0, CSiedlerMainWindow_SetGameCursor, SetGameCursorFn, Original_CSiedlerMainWindow_SetGameCursor,
          CSiedlerMainWindow_SetGameCursor);

// Purpose: the screen mode changed (e.g. the game switched to full screen):
// loads the Windows cursor again and sets it, unless the game draws its own.
void* __fastcall CSiedlerMainWindow_OnDisplayChange(CSiedlerMainWindow* self, void*, SystemWindow*, std::uint32_t bits,
                                                            std::uint32_t width, std::uint32_t height) {
    GameDebugLog(texts::kDisplayChangeLog, width, height, bits);
    const auto allocator = static_cast<std::uint8_t>(bits);
    if (self->mouse_surface == nullptr) {
        self->cursor = LoadPointerPicture(nullptr, ResourceName(kArrowCursor));
        if (self->cursor == nullptr) {
            String location;
            framework::MakeEmpty(&location, allocator);
            framework::AssignThroughConstructors(&location, texts::kEmpty.c_str(), &allocator);
            ThrowCursorVerify(kLineArrow, &location);
            framework::CallEraseAndFree(&location);  // not reached
        }
        SetPointerPicture(self->cursor);
        if (self->unk28 != kNoCursorResource) {
            void* const instance = g_app.get()->instance;
            const char* const resource = ResourceName(self->unk28);
            self->cursor = LoadPointerPicture(instance, resource);
            if (self->cursor == nullptr) {
                String location;
                framework::MakeEmpty(&location, allocator);
                AssignThroughAssignAndCopy(&location, texts::kEmpty.c_str(), allocator);
                ThrowCursorVerify(kLineGameCursor, &location);
                framework::CallEraseAndFree(&location);  // not reached
            }
        }
    }
    return SetPointerPicture(self->cursor);
}

// Purpose: switches the mouse pointer to one of the game's cursor shapes
// (loaded once and cached), or hides it; with the game's own drawn cursor it
// only remembers the shape.
void __fastcall CSiedlerMainWindow_SetGameCursor(CSiedlerMainWindow* self, void*, SystemWindow*, std::uint32_t id) {
    if (self->mouse_surface != nullptr) {
        self->unk28 = id;
        return;
    }
    const auto allocator = static_cast<std::uint8_t>(id);
    self->cursor = LoadPointerPicture(nullptr, ResourceName(kArrowCursor));
    if (self->cursor == nullptr) {
        String location;
        framework::MakeEmpty(&location, allocator);
        framework::AssignThroughConstructors(&location, texts::kEmpty.c_str(), &allocator);
        ThrowCursorVerify(kLineSetArrow, &location);
        framework::CallEraseAndFree(&location);  // not reached
    }
    SetPointerPicture(self->cursor);
    if (self->unk28 == kNoCursorResource) {
        CountPointerShown(1);
    }
    if (id == kNoCursorResource) {
        CountPointerShown(0);
        self->unk28 = id;
        return;
    }
    self->cursor_cache.last.key = id;
    if (self->cursor_cache.BaseFind(&self->cursor_cache.last) == nullptr) {
        // 0x45c521..0x45c693: load the cursor and cache it.
        void* const instance = g_app.get()->instance;
        const char* const resource = ResourceName(id);
        const watcom::KeyValue<void*> pair{id, LoadPointerPicture(instance, resource)};
        self->cursor_cache.BaseInsert(&pair);
        if (*framework::ValueOf(&self->cursor_cache, id) == nullptr) {
            String location;
            framework::MakeEmpty(&location, allocator);
            AssignThroughAssignAndCopy(&location, texts::kEmpty.c_str(), allocator);
            ThrowCursorVerify(kLineCachedCursor, &location, texts::kVerifyLoadedCursor.c_str());
            framework::CallEraseAndFree(&location);  // not reached
        }
    }
    self->cursor = *framework::ValueOf(&self->cursor_cache, id);
    SetPointerPicture(self->cursor);
    self->unk28 = id;
}

}  // namespace s3re::game

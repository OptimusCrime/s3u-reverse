// Menus::priv::CLogonDialog::LogOn (0x0043a130, Dirk\LobbyDialogs.cpp; was
// Lobby_sub_43a130): thiscall (std::uint32_t arg) ret 4, void. Called by
// the logon dialog's members 0x439c20 / 0x439ec0 when the player logs on
// to the internet lobby.
//
//   serial = "" (allocator: arg's low byte);
//   name (+0xd0) = the name edit's text (+0x1bc, CEditControl::GetText
//     0x418a10; the temporary erased 0x407b10 and freed);
//   password (+0xe0) = the password edit's text (+0x24c; inline destroy);
//   serial = Lobby_AskSerial(this) (0x439540; inline destroy);
//   remember = the check box (+0x498) IsChecked (0x41a9a0);
//   if serial.compare(0, len, "", 0) (0x40a140) != 0:
//     if arg == the address of the virtual base at +0x2e0:
//       arg's low byte = 1; a CCreatePlayerDialog (operator new 0x4ac,
//       0x43bf90 (+0xc4, +0xc8, 1); null: ThrowOutOfMemory("lpDialog",
//       LobbyDialogs.cpp, 304)); its SetNameText(name) (0x43c440); unless
//       the menu thread's (+0xc8) RunModalDialog (0x496cd0) answers 2:
//       done (the dialog is not deleted); else its GetTexts(name,
//       password) (0x43c460);
//     else arg's low byte = 0;
//     g_config.SetString14(name) (0x412130), SetByte24(remember)
//     (0x412280); a CLogonStatusDialog (operator new 0x244, 0x43a5a0
//     (+0xc4, +0xc8, +0xc0, &name, &password, arg, remember, 1); null:
//     ThrowOutOfMemory("lpStatusDialog", LobbyDialogs.cpp, 323));
//     result = RunModalDialog of it; it is deleted (through its virtual
//     base: slot 0 with 1); result 2: g_config.SetLobbyLogin(1, name,
//     password, remember) (0x412380); result 1: done; otherwise (and
//     after 2) the dialog's own virtual base posts the result
//     (CScreenElement::PostCommand 0x416140 (result, 0)).
//   serial destroyed (inline).
//
// Known difference (uninitialized stack data): `remember` is IsChecked's AL
// stored into the low byte of an uninitialized frame dword (0x43a2e5) and
// passed on as that whole dword; ours has 0 in the upper bytes (the callees
// store / test the low byte only).
//
// Not mirrored: the original's unwind actions for the string temporaries
// (states 1..6; GetText / Lobby_AskSerial / the assignments do not throw
// game exceptions). Mirrored: the serial's destruction and the operator
// delete of a dialog whose constructor throws.

#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_dialog_members.cpp
std::uint32_t __fastcall CCreatePlayerDialog_GetTexts(std::uintptr_t self, void*, msvc6::String* name,
                                                      msvc6::String* password);
// ui/lobby_manager_members.cpp
std::uint32_t __fastcall CCreatePlayerDialog_SetNameText(std::uintptr_t self, void*, std::uint32_t text);
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
// msvc6/string.cpp
std::int32_t __fastcall String_CompareChars(const String* self, void*, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_SetByte24(GameConfig* self, void*, std::uint32_t value);
// framework/game_config_lobby.cpp
void __fastcall GameConfig_SetLobbyLogin(GameConfig* self, void*, std::uint32_t flag, const msvc6::String* a,
                                         const msvc6::String* b, std::uint32_t c);
// framework/string_members.cpp
void __fastcall SetStringMember14_412130(void* self, void*, const msvc6::String* x);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/lobby_serial_prompt.cpp
msvc6::String* __fastcall Lobby_AskSerial(std::uintptr_t self, void*, msvc6::String* result);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_RunModalDialog(menus::CDrawThread* self, void*, std::uint32_t dialog);
// ui/ui_dialog_setters.cpp
std::uint8_t __fastcall CButton_IsChecked(ButtonFields* self, void*);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(ui::CScreenElement* self, void*, std::uint32_t a, std::uint32_t b);
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(std::uintptr_t self, void*, msvc6::String* result);

namespace {

using msvc6::String;

#pragma pack(push, 1)
struct LogonDialogFields {
    std::uint32_t vtable;        // +0x000
    std::uint32_t vbptr;         // +0x004 virtual base table (+4: the CScreenElement base's offset from here)
    std::uint8_t unk008[0xc0 - 0x08];
    std::uint32_t value_c0;      // +0x0c0 passed to the status dialog
    std::uint32_t graphics_c4;   // +0x0c4 passed to the dialogs
    std::uint32_t thread_c8;     // +0x0c8 the menu thread (RunModalDialog)
    std::uint8_t unk0cc[4];
    String name;                 // +0x0d0
    String password;             // +0x0e0
    std::uint8_t unk0f0[0x1bc - 0xf0];
    std::uint8_t name_edit[0x24c - 0x1bc];      // +0x1bc a CEditControl
    std::uint8_t password_edit[0x2dc - 0x24c];  // +0x24c a CEditControl
    std::uint8_t unk2dc[4];
    std::uint32_t vbptr2e0;      // +0x2e0 a second virtual base table pointer
    std::uint8_t unk2e4[0x498 - 0x2e4];
    std::uint8_t remember_box[4];  // +0x498 a CButton (check box)
};
#pragma pack(pop)
static_assert(offsetof(LogonDialogFields, name) == 0xd0);
static_assert(offsetof(LogonDialogFields, password_edit) == 0x24c);
static_assert(offsetof(LogonDialogFields, vbptr2e0) == 0x2e0);
static_assert(offsetof(LogonDialogFields, remember_box) == 0x498);

constexpr std::uintptr_t kAskSerial = 0x00439540;            // Lobby_AskSerial (string by value)
constexpr std::uintptr_t kEditGetText = 0x00418a10;          // CEditControl::GetText (string by value)
constexpr std::uintptr_t kIsChecked = 0x0041a9a0;            // CButton::IsChecked
constexpr std::uintptr_t kCompare = 0x0040a140;              // std::string::compare(pos, n, s, n2)
S3RE_CODE_CONSTANT std::uintptr_t kCreatePlayerDialog = S3RE_CODE(0x0043bf90, CCreatePlayerDialog_Construct);   // CCreatePlayerDialog::CCreatePlayerDialog
constexpr std::uintptr_t kSetNameText = 0x0043c440;          // CCreatePlayerDialog::SetNameText
constexpr std::uintptr_t kGetTexts = 0x0043c460;             // CCreatePlayerDialog::GetTexts
constexpr std::uintptr_t kRunModalDialog = 0x00496cd0;       // Menus::CDrawThread::RunModalDialog
constexpr std::uintptr_t kSetString14 = 0x00412130;          // SetStringMember14_412130 (the config's login name)
constexpr std::uintptr_t kSetByte24 = 0x00412280;            // GameConfig::SetByte24
constexpr std::uintptr_t kSetLobbyLogin = 0x00412380;        // GameConfig::SetLobbyLogin
S3RE_CODE_CONSTANT std::uintptr_t kLogonStatusDialog = S3RE_CODE(0x0043a5a0, CLogonStatusDialog_Construct);    // CLogonStatusDialog::CLogonStatusDialog
constexpr std::uintptr_t kPostCommand = 0x00416140;          // CScreenElement::PostCommand
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory (fastcall name, file; line)

constexpr std::uint32_t kCreatePlayerDialogBytes = 0x4ac;
constexpr std::uint32_t kLogonStatusDialogBytes = 0x244;
constexpr std::uint32_t kCreatePlayerLine = 304;
constexpr std::uint32_t kStatusDialogLine = 323;
constexpr std::uint32_t kModalOk = 2;
constexpr std::uint32_t kModalCancel = 1;

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

template <typename F, typename... Args>
std::uint32_t CallThis(F address, const void* self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

void ThrowOutOfMemory(const char* name, std::uint32_t line) {
    using Fn = void(__fastcall*)(const char*, const char*, std::uint32_t);
    S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, Fn)(name, texts::kLobbyDialogsFile.c_str(), line);
}

template <typename... Args>
void* ConstructDialog(void* memory, std::uintptr_t constructor, Args... args) {
    void* dialog = nullptr;
    __try {
        dialog = reinterpret_cast<void*>(static_cast<std::uintptr_t>(CallThis(constructor, memory, args...)));
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(memory);
        }
    }
    return dialog;
}

// operator new(bytes) and a constructor; the memory is freed again when
// the constructor throws (the original's unwind states 7 / 8).
template <typename... Args>
void* NewDialog(std::uint32_t bytes, std::uintptr_t constructor, Args... args) {
    void* memory = msvc6::GameOperatorNew(bytes);
    if (memory == nullptr) {
        return nullptr;
    }
    return ConstructDialog(memory, constructor, static_cast<std::uint32_t>(args)...);
}

// The object at a virtual base: the table at `vbptr`'s +4 gives its offset
// from the table pointer's own address.
void* VirtualBase(const std::uint32_t* vbptr) {
    const auto* table = reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(*vbptr));
    return reinterpret_cast<std::uint8_t*>(const_cast<std::uint32_t*>(vbptr)) + table[1];
}

// target = edit's text (0x418a10), the temporary freed with `erase`
// (the name: erase 0x407b10 and _Tidy) or destroyed inline.
void CopyEditText(const void* edit, String* target, bool eraseOutOfLine) {
    String temp{};
    const auto* text = reinterpret_cast<const String*>(
        static_cast<std::uintptr_t>(CallThis(S3RE_CALL(kEditGetText, CEditControl_GetText), edit, Word(&temp))));
    msvc6::String_AssignSubstr(target, nullptr, text, 0, g_stringNpos.get());
    if (eraseOutOfLine) {
        framework::CallEraseAndFree(&temp);
    } else {
        msvc6::String_Destroy(&temp, nullptr);
    }
}

void LogOn(LogonDialogFields* d, String* serial, std::uint32_t arg) {
    CopyEditText(d->name_edit, &d->name, true);
    CopyEditText(d->password_edit, &d->password, false);
    {
        String temp{};
        const auto* text = reinterpret_cast<const String*>(
            static_cast<std::uintptr_t>(CallThis(S3RE_CALL(kAskSerial, Lobby_AskSerial), d, Word(&temp))));
        msvc6::String_AssignSubstr(serial, nullptr, text, 0, g_stringNpos.get());
        msvc6::String_Destroy(&temp, nullptr);
    }
    const std::uint32_t remember = CallThis(S3RE_CALL(kIsChecked, CButton_IsChecked), d->remember_box) & 0xFF;
    if (CallThis(S3RE_CALL(kCompare, msvc6::String_CompareChars), serial, 0, serial->len, Word(texts::kEmpty.c_str()),
                 0) == 0) {
        return;
    }
    const std::uint32_t base2e0 = Word(VirtualBase(&d->vbptr2e0));
    if (arg == base2e0) {
        arg = (arg & ~0xFFu) | 1;
        void* dialog = NewDialog(kCreatePlayerDialogBytes, kCreatePlayerDialog, d->graphics_c4, d->thread_c8, 1);
        if (dialog == nullptr) {
            ThrowOutOfMemory(texts::kLpDialog.c_str(), kCreatePlayerLine);
        }
        CallThis(S3RE_CALL(kSetNameText, game::ui::CCreatePlayerDialog_SetNameText), dialog, Word(&d->name));
        if (CallThis(S3RE_CALL(kRunModalDialog, MenuDrawThread_RunModalDialog),
                     reinterpret_cast<const void*>(static_cast<std::uintptr_t>(d->thread_c8)),
                     Word(dialog)) != kModalOk) {
            return;
        }
        CallThis(S3RE_CALL(kGetTexts, game::ui::CCreatePlayerDialog_GetTexts), dialog, Word(&d->name),
                 Word(&d->password));
    } else {
        arg &= ~0xFFu;
    }
    CallThis(S3RE_CALL(kSetString14, SetStringMember14_412130), &g_config.get(), Word(&d->name));
    CallThis(S3RE_CALL(kSetByte24, GameConfig_SetByte24), &g_config.get(), remember);
    void* dialog = NewDialog(kLogonStatusDialogBytes, kLogonStatusDialog, d->graphics_c4, d->thread_c8,
                             d->value_c0, Word(&d->name), Word(&d->password), arg, remember, 1);
    if (dialog == nullptr) {
        ThrowOutOfMemory(texts::kLpStatusDialog.c_str(), kStatusDialogLine);
    }
    const std::uint32_t result =
        CallThis(S3RE_CALL(kRunModalDialog, MenuDrawThread_RunModalDialog),
                 reinterpret_cast<const void*>(static_cast<std::uintptr_t>(d->thread_c8)), Word(dialog));
    if (dialog != nullptr) {
        void* base = VirtualBase(reinterpret_cast<const std::uint32_t*>(static_cast<std::uint8_t*>(dialog) + 4));
        using DeletingFn = void*(__fastcall*)(void*, void*, std::uint32_t);
        (*reinterpret_cast<DeletingFn*>(static_cast<std::uintptr_t>(*static_cast<std::uint32_t*>(base))))(
            base, nullptr, 1);
    }
    if (result == kModalOk) {
        CallThis(S3RE_CALL(kSetLobbyLogin, GameConfig_SetLobbyLogin), &g_config.get(), 1, Word(&d->name),
                 Word(&d->password), remember);
    } else if (result == kModalCancel) {
        return;
    }
    CallThis(S3RE_CALL(kPostCommand, CScreenElement_PostCommand), VirtualBase(&d->vbptr), result, 0);
}

}  // namespace

// Purpose: Logs on to the internet lobby with the name and password typed
// into the logon dialog: asks for the serial, maybe creates a new player
// first, then shows the logon status dialog and remembers the login.
void __fastcall CLogonDialog_LogOn(void* self, void*, std::uint32_t arg) {
    String serial{};
    framework::MakeEmpty(&serial, static_cast<std::uint8_t>(arg));
    __try {
        LogOn(static_cast<LogonDialogFields*>(self), &serial, arg);
    } __finally {
        msvc6::String_Destroy(&serial, nullptr);
    }
}

using LogOnFn = void(__fastcall*)(void* self, void* edx, std::uint32_t arg);
S3RE_HOOK(0x0043a130, CLogonDialog_LogOn, LogOnFn, Original_CLogonDialog_LogOn, CLogonDialog_LogOn);


#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: every callee is a recording stub (Lobby_AskSerial and
// RunModalDialog too) answering from the scene kit's Rng; the dialogs'
// constructors return their memory with a virtual base set up whose slot 0
// (the deleting destructor) is a recording stub. Operator new may fail
// (scene kit). ThrowOutOfMemory is a stub that returns.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

// kRememberMask: the original keeps IsChecked's AL in the low byte of an
// uninitialized frame dword and passes the whole dword on (SetByte24, the
// status dialog's constructor, SetLobbyLogin); ours passes 0 above it. The
// callees use the low byte only; the stubs log the low byte.

constexpr std::size_t kThis = 0x400;
constexpr std::size_t kVbTable = 0x100;       // this+4's table
constexpr std::size_t kVbTable2 = 0x110;      // this+0x2e0's table
constexpr std::size_t kDialogVtable = 0x120;  // the dialogs' virtual base's vtable

enum StubId : std::uint32_t {
    kIdGetText = 0x10, kIdAskSerial, kIdIsChecked, kIdCompare, kIdCreatePlayer, kIdSetName, kIdGetTexts, kIdModal,
    kIdSetString, kIdSetByte, kIdSetLogin, kIdStatusDialog, kIdPost, kIdThrow, kIdDelete
};

void LogText(const String* s) {
    std::uint32_t h = 2166136261u;
    for (std::uint32_t i = 0; s->ptr != nullptr && i < s->len; ++i) {
        h = (h ^ static_cast<std::uint8_t>(s->ptr[i])) * 16777619u;
    }
    scene::Log({s->len, h});
}

// A random text into `out` (fresh: a result being constructed).
void MakeText(String* out, bool fresh) {
    test::Rng& rng = scene::Current().rng;
    if (fresh) {
        out->allocator = 0;
        msvc6::String_Tidy(out, nullptr, 0);
    }
    char text[12];
    const std::uint32_t n = rng.Chance(1, 4) ? 0 : 1 + rng.Below(10);
    for (std::uint32_t i = 0; i < n; ++i) {
        text[i] = static_cast<char>('a' + rng.Below(26));
    }
    msvc6::String_AssignChars(out, nullptr, text, n);
}

String* __fastcall GetTextStub(const void* edit, void*, String* out) {
    scene::Log({kIdGetText, scene::Norm(scene::Address(edit))});
    MakeText(out, true);
    return out;
}
String* __fastcall AskSerialStub(const void* self, void*, String* out) {
    scene::Log({kIdAskSerial, scene::Norm(scene::Address(self))});
    MakeText(out, true);
    return out;
}
std::uint32_t __fastcall IsCheckedStub(const void* box, void*) {
    scene::Log({kIdIsChecked, scene::Norm(scene::Address(box))});
    return 0x77777700u | scene::Current().rng.Below(2);
}
std::uint32_t __fastcall CompareStub(const String* s, void*, std::uint32_t pos, std::uint32_t n, const char* text,
                                     std::uint32_t n2) {
    scene::Log({kIdCompare, pos, n, static_cast<std::uint32_t>(std::strlen(text)), n2});
    LogText(s);
    return s->len;
}
void* __fastcall ThrownDelete(void* self, void*, std::uint32_t) { return self; }

// Sometimes a constructor throws (a game exception, through the game's
// _CxxThrowException 0x61f027 with Win32::CHResult*'s ThrowInfo).
void MaybeThrow() {
    if (!scene::Current().rng.Chance(1, 12)) {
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

void* SetUpDialog(void* memory) {
    auto* p = static_cast<std::uint8_t*>(memory);
    const std::uint32_t table = scene::SceneAt(kVbTable2 + 0x20);  // [table+4] = 0x10
    std::memcpy(p + 4, &table, 4);
    const std::uint32_t vtable = scene::SceneAt(kDialogVtable);
    std::memcpy(p + 4 + 0x10, &vtable, 4);
    return memory;
}
void* __fastcall CreatePlayerStub(void* self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    scene::Log({kIdCreatePlayer, scene::Norm(scene::Address(self)), scene::Norm(a), scene::Norm(b), c});
    MaybeThrow();
    return scene::Current().rng.Chance(1, 10) ? nullptr : SetUpDialog(self);
}
std::uint32_t __fastcall SetNameStub(const void* self, void*, const String* name) {
    scene::Log({kIdSetName, scene::Norm(scene::Address(self)), scene::Norm(scene::Address(name))});
    return 0;
}
std::uint32_t __fastcall GetTextsStub(const void* self, void*, String* name, String* password) {
    scene::Log({kIdGetTexts, scene::Norm(scene::Address(self)), scene::Norm(scene::Address(name)),
                scene::Norm(scene::Address(password))});
    MakeText(name, false);
    return 0;
}
std::uint32_t __fastcall ModalStub(const void* thread, void*, const void* dialog) {
    scene::Log({kIdModal, scene::Norm(scene::Address(thread)), scene::Norm(scene::Address(dialog))});
    return scene::Current().rng.Below(4);
}
std::uint32_t __fastcall SetStringStub(const void* config, void*, const String* s) {
    scene::Log({kIdSetString, config == &g_config.get() ? 1u : 0u, scene::Norm(scene::Address(s))});
    LogText(s);
    return 0;
}
std::uint32_t __fastcall SetByteStub(const void* config, void*, std::uint32_t value) {
    scene::Log({kIdSetByte, config == &g_config.get() ? 1u : 0u, value & 0xFF});  // see kRememberMask
    return 0;
}
std::uint32_t __fastcall SetLoginStub(const void* config, void*, std::uint32_t a, const String* name,
                                      const String* password, std::uint32_t remember) {
    scene::Log({kIdSetLogin, config == &g_config.get() ? 1u : 0u, a, scene::Norm(scene::Address(name)),
                scene::Norm(scene::Address(password)), remember & 0xFF});  // see kRememberMask
    return 0;
}
void* __fastcall StatusDialogStub(void* self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                  std::uint32_t name, std::uint32_t password, std::uint32_t arg,
                                  std::uint32_t remember, std::uint32_t one) {
    scene::Log({kIdStatusDialog, scene::Norm(scene::Address(self)), scene::Norm(a), scene::Norm(b), scene::Norm(c),
                scene::Norm(name), scene::Norm(password), scene::Norm(arg), remember & 0xFF, one});  // see kRememberMask
    MaybeThrow();
    return scene::Current().rng.Chance(1, 10) ? nullptr : SetUpDialog(self);
}
std::uint32_t __fastcall PostStub(const void* element, void*, std::uint32_t command, std::uint32_t value) {
    scene::Log({kIdPost, scene::Norm(scene::Address(element)), command, value});
    return 0;
}
void __fastcall ThrowStub(const char* name, const char* file, std::uint32_t line) {
    scene::Log({kIdThrow, static_cast<std::uint32_t>(std::strlen(name)), static_cast<std::uint32_t>(std::strlen(file)),
                line});
}
void* __fastcall DeleteStub(void* self, void*, std::uint32_t flags) {
    scene::Log({kIdDelete, scene::Norm(scene::Address(self)), flags});
    return self;
}

void LogOnCompare(test::Context& ctx, LogOnFn ours, int cases) {
    test::ScopedJump j1(kEditGetText, reinterpret_cast<const void*>(&GetTextStub));
    test::ScopedJump j2(kAskSerial, reinterpret_cast<const void*>(&AskSerialStub));
    test::ScopedJump j3(kIsChecked, reinterpret_cast<const void*>(&IsCheckedStub));
    test::ScopedJump j4(kCompare, reinterpret_cast<const void*>(&CompareStub));
    test::ScopedJump j5(kCreatePlayerDialog, reinterpret_cast<const void*>(&CreatePlayerStub));
    test::ScopedJump j6(kSetNameText, reinterpret_cast<const void*>(&SetNameStub));
    test::ScopedJump j7(kGetTexts, reinterpret_cast<const void*>(&GetTextsStub));
    test::ScopedJump j8(kRunModalDialog, reinterpret_cast<const void*>(&ModalStub));
    test::ScopedJump j9(kSetString14, reinterpret_cast<const void*>(&SetStringStub));
    test::ScopedJump j10(kSetByte24, reinterpret_cast<const void*>(&SetByteStub));
    test::ScopedJump j11(kSetLobbyLogin, reinterpret_cast<const void*>(&SetLoginStub));
    test::ScopedJump j12(kLogonStatusDialog, reinterpret_cast<const void*>(&StatusDialogStub));
    test::ScopedJump j13(kPostCommand, reinterpret_cast<const void*>(&PostStub));
    test::ScopedJump j14(kThrowOutOfMemory, reinterpret_cast<const void*>(&ThrowStub));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + 0x04, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, 0x40 + 4 * fill.Below(16));
        scene::Put32(kThis + 0x2e0, scene::SceneAt(kVbTable2));
        scene::Put32(kVbTable2 + 4, 0x10 * fill.Below(8));
        scene::Put32(kVbTable2 + 0x24, 0x10);
        scene::Put32(kDialogVtable, scene::Address(reinterpret_cast<const void*>(&DeleteStub)));
        scene::Put32(kThis + 0xc0, fill.Next32());
        scene::Put32(kThis + 0xc4, scene::SceneAt(0x200));
        scene::Put32(kThis + 0xc8, scene::SceneAt(0x300));
        scene::PutRandomString(fill, kThis + 0xd0, 0x1000);
        scene::PutRandomString(fill, kThis + 0xe0, 0x1100);
        std::memcpy(initial, s, sizeof(initial));
        void* const self = scene::ScenePtr(kThis);
        // arg: the second virtual base's address (half of the cases) or another value.
        const std::uint32_t base = scene::SceneAt(kThis + 0x2e0) + scene::Get32(kVbTable2 + 4);
        const std::uint32_t arg = fill.Chance(1, 2) ? base : fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        if (fill.Chance(1, 8)) {
            // A dialog's allocation fails (string allocations failing crash
            // the original's inline string code anyway).
            options.failSize = fill.Chance(1, 2) ? kCreatePlayerDialogBytes : kLogonStatusDialogBytes;
        }
        const scene::Result a = scene::Run(initial, options, [&] {
            Original_CLogonDialog_LogOn(self, nullptr, arg);
            return 0u;
        });
        const scene::Result b = scene::Run(initial, options, [&] {
            ours(self, nullptr, arg);
            return 0u;
        });
        if (!scene::Same(ctx, a, b, 0, "CLogonDialog_LogOn", i)) {
            break;
        }
    }
}

// Wrong: the remember flag is not passed to the status dialog.
void __fastcall WrongLogOn(void* self, void* edx, std::uint32_t arg) {
    CLogonDialog_LogOn(self, edx, arg);
    CallThis(kSetByte24, &g_config.get(), 9);
}

}  // namespace

S3RE_TEST(LobbyLogOn_MatchOriginal) {
    LogOnCompare(ctx, &CLogonDialog_LogOn, 2000);
}

S3RE_TEST(LobbyLogOn_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    LogOnCompare(probe, &WrongLogOn, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

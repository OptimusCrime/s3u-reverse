// The confirm functors of the lobby's create-group and create-player dialogs
// (Dirk\LobbyDialogs.cpp; r18-part1).
//
// CCreateGroupDialog_OnConfirm (0x0043e510, was Lobby_sub_43e510): (sender)
//   ret 4, thiscall; registered as a functor by the constructor
//   (0x43e0be). The group name (the edit control at +0xc8,
//   CEditControl::GetText 0x418a10 into a local) is compared with ""
//   (compare(0, length, "", 0) 0x40a140 on the string GetText returned:
//   equal only when the name is empty); the local is destroyed inline
//   (_Split 0x4020a0, erase(0, npos) with memmove/_Grow/_Eos, _Tidy(true)
//   0x402170).
//   - Empty name: the text 0x90020 (CGraphicsData::TextAddress 0x5faaa0 on
//     +0xc4, all variants) is copied into a local String through two
//     temporaries (assign(s, n) 0x4021c0; assign(x, 0, -1) 0x401d60; the
//     local assign(x, 0, npos); the second and then the first temporary
//     freed with _Tidy(true)), no text: the local stays empty; the menu
//     thread (+0xc0) shows it (Menus::CDrawThread::ShowMessageBox 0x496d50
//     (&text, 1)), then erase(0, npos) 0x407b10 and _Tidy(true).
//   - Otherwise: PostCommand(2, 0) (0x416140) to the dialog's element (the
//     virtual base: this + 4 + vbtable[1]).
//   EAX: what the last call left (_Tidy's, or PostCommand's).
//   The allocator bytes of the locals are uninitialized stack bytes in the
//   original (0 in ours); they never leave the function
//   (docs/reimplementation_notes.md, "Uninitialized stack data in general").
//
// CCreatePlayerDialog_OnConfirm (0x0043c670, was Lobby_sub_43c670): (sender)
//   ret 4, thiscall; the same for the player account dialog. The name edit
//   (+0xc8) and then the password edit (+0x158) are read (GetText into a
//   local) and compared with "" (compare(const char*) 0x40a0e0); the local
//   destroyed with erase(0, npos) 0x407b10 and _Tidy(true). Empty name:
//   message 0x90070, empty password: message 0x90071 (built as above, but
//   the temporaries constructed: string(const char*, alloc) 0x407a50 and
//   string(x, 0, -1, alloc) 0x4078a0; shown, erase, _Tidy(true)).
//   Otherwise the repetition (+0x1e8) and the password are read again (in
//   that order) and compared (compare(const string&) 0x441690 on the
//   password); both locals destroyed (password first). Equal: PostCommand
//   (2, 0) to the virtual base; different: message 0x90072 into a local
//   made by string(alloc) 0x407880, shown, destroyed (~string 0x401b60).
//   The allocator arguments are uninitialized stack bytes in the original
//   (a 0 byte in ours), copied only into locals that never leave.

#include "game/call.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_AssignChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_Default(String* self, void*, const std::uint8_t* allocator);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
std::int32_t __fastcall String_CompareChars(const String* self, void*, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
std::int32_t __fastcall String_CompareText(const String* self, void*, const char* s);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
// msvc6/string_search.cpp
std::int32_t __fastcall String_CompareString(const String* self, void*, const String* other);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t c);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t b);
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(std::uintptr_t self, void*, msvc6::String* result);

namespace {

using msvc6::String;

constexpr std::uintptr_t kEditGetText = 0x00418a10;    // CEditControl::GetText(result) (ours)
constexpr std::uintptr_t kCompareChars = 0x0040a140;   // compare(pos, n, s, count) (ours)
constexpr std::uintptr_t kTextAddress = 0x005faaa0;    // CGraphicsData::TextAddress (ours)
constexpr std::uintptr_t kShowMessageBox = 0x00496d50; // Menus::CDrawThread::ShowMessageBox (ours)
constexpr std::uintptr_t kPostCommand = 0x00416140;    // CScreenElement::PostCommand (ours)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;   // assign(x, pos, n) (ours)
constexpr std::uintptr_t kAssignChars = 0x004021c0;    // assign(s, n) (ours)
constexpr std::uintptr_t kErase = 0x00407b10;          // erase(pos, n) (ours)
constexpr std::uintptr_t kTidy = 0x00402170;           // _Tidy(built) (ours)
constexpr std::uint32_t kEmptyNameText = 0x90020;  // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::int32_t kAllVariants = -1;
constexpr std::uint32_t kAll = 0xffffffffu;  // the literal -1 the original pushes as n
constexpr std::uint32_t kShowFlag = 1;       // ShowMessageBox's second argument
constexpr std::uint32_t kConfirmCommand = 2;  // PostCommand(2, 0): the dialog's OK result
constexpr std::uint8_t kAllocator = 0;        // uninitialized stack bytes in the original

#pragma pack(push, 1)
struct CreateGroupDialog {
    std::uint8_t unk000[4];
    std::uintptr_t vbptr;        // 0x04: the virtual base's vbtable
    std::uint8_t unk008[0xb8];
    std::uintptr_t drawThread;   // 0xc0: the menu thread (Menus::CDrawThread)
    std::uintptr_t graphics;     // 0xc4: CGraphicsData
    std::uint8_t nameEdit[4];    // 0xc8: CEditControl (the group name)
};
#pragma pack(pop)
static_assert(offsetof(CreateGroupDialog, vbptr) == 0x04);
static_assert(offsetof(CreateGroupDialog, drawThread) == 0xc0);
static_assert(offsetof(CreateGroupDialog, graphics) == 0xc4);
static_assert(offsetof(CreateGroupDialog, nameEdit) == 0xc8);

using PostCommandFn = std::uint32_t(__fastcall*)(std::uintptr_t element, void* edx, std::uint32_t command,
                                                 std::uint32_t value);
// _Tidy is void; its EAX is what this function returns on that path.
using TidyFn = std::uint32_t(__fastcall*)(String* self, void* edx, std::uint32_t built);

std::uint32_t Tidy(String* s, bool built) {
    return S3RE_CALL_AS(kTidy, msvc6::String_Tidy, TidyFn)(s, nullptr, built ? 1 : 0);
}

void Empty(String* s) {
    s->allocator = kAllocator;
    Tidy(s, false);
}

// The virtual base behind the vbptr at +4 (its vbtable's entry [1]).
std::uintptr_t Element(CreateGroupDialog* dialog) {
    const std::int32_t displacement = reinterpret_cast<const std::int32_t*>(dialog->vbptr)[1];
    return reinterpret_cast<std::uintptr_t>(&dialog->vbptr) + displacement;
}

// Whether the name typed into the edit control is empty (the local copy
// destroyed inline: erase(0, npos), _Tidy(true)).
bool NameIsEmpty(CreateGroupDialog* dialog) {
    String name;
    String* text = S3RE_CALL(kEditGetText, CEditControl_GetText)(reinterpret_cast<std::uintptr_t>(dialog->nameEdit),
                                                                 nullptr, &name);
    const char* empty = texts::kEmpty.c_str();
    const bool isEmpty = S3RE_CALL(kCompareChars, msvc6::String_CompareChars)(text, nullptr, 0, text->len, empty,
                                                                              msvc6::detail::Length(empty)) == 0;
    msvc6::detail::Erase(&name, 0, msvc6::detail::Npos());
    Tidy(&name, true);
    return isEmpty;
}

}  // namespace

// Purpose: The OK button of the dialog that creates a lobby group: with no
// group name typed it shows a message (probably "enter a name"), otherwise
// it closes the dialog with the OK result.
std::uint32_t __fastcall CCreateGroupDialog_OnConfirm(std::uintptr_t self, void*, std::uint32_t) {
    auto* dialog = reinterpret_cast<CreateGroupDialog*>(self);
    if (!NameIsEmpty(dialog)) {
        return S3RE_CALL(kPostCommand, CScreenElement_PostCommand)(Element(dialog), nullptr, kConfirmCommand, 0);
    }
    const char* text = reinterpret_cast<const char*>(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress)(
        reinterpret_cast<void*>(dialog->graphics), nullptr, kEmptyNameText, static_cast<std::uint32_t>(kAllVariants)));
    String message;
    Empty(&message);
    if (text != nullptr) {
        String first;
        Empty(&first);
        S3RE_CALL(kAssignChars, msvc6::String_AssignChars)(&first, nullptr, text, msvc6::detail::Length(text));
        String second;
        Empty(&second);
        S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(&second, nullptr, &first, 0, kAll);
        S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(&message, nullptr, &second, 0, msvc6::detail::Npos());
        Tidy(&second, true);
        Tidy(&first, true);
    }
    S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox)(dialog->drawThread, nullptr,
                                                              reinterpret_cast<std::uint32_t>(&message), kShowFlag);
    S3RE_CALL(kErase, msvc6::String_Erase)(&message, nullptr, 0, msvc6::detail::Npos());
    return Tidy(&message, true);
}

namespace {

#pragma pack(push, 1)
struct CreatePlayerDialog {
    std::uint8_t unk000[4];
    std::uintptr_t vbptr;          // 0x04: the virtual base's vbtable
    std::uint8_t unk008[0xb8];
    std::uintptr_t drawThread;     // 0xc0: the menu thread (Menus::CDrawThread)
    std::uintptr_t graphics;       // 0xc4: CGraphicsData
    std::uint8_t nameEdit[0x90];   // 0xc8: CEditControl (the player name)
    std::uint8_t passwordEdit[0x90];  // 0x158: CEditControl (the password)
    std::uint8_t repeatEdit[4];    // 0x1e8: CEditControl (the password again)
};
#pragma pack(pop)
static_assert(offsetof(CreatePlayerDialog, drawThread) == 0xc0);
static_assert(offsetof(CreatePlayerDialog, graphics) == 0xc4);
static_assert(offsetof(CreatePlayerDialog, nameEdit) == 0xc8);
static_assert(offsetof(CreatePlayerDialog, passwordEdit) == 0x158);
static_assert(offsetof(CreatePlayerDialog, repeatEdit) == 0x1e8);

constexpr std::uintptr_t kCompareText = 0x0040a0e0;     // compare(const char*) (ours)
constexpr std::uintptr_t kCompareString = 0x00441690;   // compare(const string&) (ours)
constexpr std::uintptr_t kConstructText = 0x00407a50;   // string(const char*, alloc) (ours)
constexpr std::uintptr_t kConstructSubstr = 0x004078a0; // string(x, pos, n, alloc) (ours)
constexpr std::uintptr_t kConstructEmpty = 0x00407880;  // string(alloc) (ours)
constexpr std::uintptr_t kDestroy = 0x00401b60;         // ~string (ours)
constexpr std::uint32_t kEmptyPlayerNameText = 0x90070;  // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::uint32_t kEmptyPasswordText = 0x90071;    // raw-ok: a text id
constexpr std::uint32_t kPasswordMismatchText = 0x90072; // raw-ok: a text id

using DestroyFn = std::uint32_t(__fastcall*)(String* self, void* edx);

const std::uint8_t kAllocatorByte = kAllocator;  // the allocator argument (an uninitialized stack byte)

// Whether the edit control's text is empty (compare(""); the local
// destroyed with erase(0, npos) and _Tidy(true)).
bool EditIsEmpty(std::uint8_t* edit) {
    String local;
    String* text =
        S3RE_CALL(kEditGetText, CEditControl_GetText)(reinterpret_cast<std::uintptr_t>(edit), nullptr, &local);
    const bool isEmpty = S3RE_CALL(kCompareText, msvc6::String_CompareText)(text, nullptr, texts::kEmpty.c_str()) == 0;
    S3RE_CALL(kErase, msvc6::String_Erase)(&local, nullptr, 0, msvc6::detail::Npos());
    Tidy(&local, true);
    return isEmpty;
}

// `text` copied into `message` through two constructed temporaries.
void CopyTextInto(String* message, const char* text) {
    String first;
    S3RE_CALL(kConstructText, msvc6::String_FromText)(&first, nullptr, text, &kAllocatorByte);
    String second;
    S3RE_CALL(kConstructSubstr, msvc6::String_FromSubstr)(&second, nullptr, &first, 0, kAll, &kAllocatorByte);
    S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(message, nullptr, &second, 0, msvc6::detail::Npos());
    Tidy(&second, true);
    Tidy(&first, true);
}

const char* PlayerText(CreatePlayerDialog* dialog, std::uint32_t id) {
    return reinterpret_cast<const char*>(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress)(
        reinterpret_cast<void*>(dialog->graphics), nullptr, id, static_cast<std::uint32_t>(kAllVariants)));
}

// The empty-name and empty-password messages: the local emptied by
// _Tidy(false), shown, erase(0, npos), _Tidy(true).
std::uint32_t ShowEmptyFieldMessage(CreatePlayerDialog* dialog, std::uint32_t id) {
    const char* text = PlayerText(dialog, id);
    String message;
    Empty(&message);
    if (text != nullptr) {
        CopyTextInto(&message, text);
    }
    S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox)(dialog->drawThread, nullptr,
                                                              reinterpret_cast<std::uint32_t>(&message), kShowFlag);
    S3RE_CALL(kErase, msvc6::String_Erase)(&message, nullptr, 0, msvc6::detail::Npos());
    return Tidy(&message, true);
}

// Whether the password and its repetition differ (repetition read first).
bool PasswordsDiffer(CreatePlayerDialog* dialog) {
    String repeat;
    String* repeatText = S3RE_CALL(kEditGetText, CEditControl_GetText)(
        reinterpret_cast<std::uintptr_t>(dialog->repeatEdit), nullptr, &repeat);
    String password;
    String* passwordText = S3RE_CALL(kEditGetText, CEditControl_GetText)(
        reinterpret_cast<std::uintptr_t>(dialog->passwordEdit), nullptr, &password);
    const bool differ = S3RE_CALL(kCompareString, msvc6::String_CompareString)(passwordText, nullptr, repeatText) != 0;
    S3RE_CALL(kErase, msvc6::String_Erase)(&password, nullptr, 0, msvc6::detail::Npos());
    Tidy(&password, true);
    S3RE_CALL(kErase, msvc6::String_Erase)(&repeat, nullptr, 0, msvc6::detail::Npos());
    Tidy(&repeat, true);
    return differ;
}

}  // namespace

// Purpose: The OK button of the dialog that creates a lobby player account:
// complains about an empty name, an empty password or a mistyped password
// repetition, otherwise closes the dialog with the OK result.
std::uint32_t __fastcall CCreatePlayerDialog_OnConfirm(std::uintptr_t self, void*, std::uint32_t) {
    auto* dialog = reinterpret_cast<CreatePlayerDialog*>(self);
    if (EditIsEmpty(dialog->nameEdit)) {
        return ShowEmptyFieldMessage(dialog, kEmptyPlayerNameText);
    }
    if (EditIsEmpty(dialog->passwordEdit)) {
        return ShowEmptyFieldMessage(dialog, kEmptyPasswordText);
    }
    if (!PasswordsDiffer(dialog)) {
        const std::int32_t displacement = reinterpret_cast<const std::int32_t*>(dialog->vbptr)[1];
        const std::uintptr_t element = reinterpret_cast<std::uintptr_t>(&dialog->vbptr) + displacement;
        return S3RE_CALL(kPostCommand, CScreenElement_PostCommand)(element, nullptr, kConfirmCommand, 0);
    }
    const char* text = PlayerText(dialog, kPasswordMismatchText);
    String message;
    S3RE_CALL(kConstructEmpty, msvc6::String_Default)(&message, nullptr, &kAllocatorByte);
    if (text != nullptr) {
        CopyTextInto(&message, text);
    }
    S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox)(dialog->drawThread, nullptr,
                                                              reinterpret_cast<std::uint32_t>(&message), kShowFlag);
    return S3RE_CALL_AS(kDestroy, msvc6::String_Destroy, DestroyFn)(&message, nullptr);
}

using FunctorFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t sender);
S3RE_HOOK(0x0043e510, CCreateGroupDialog_OnConfirm, FunctorFn, Original_CCreateGroupDialog_OnConfirm,
          CCreateGroupDialog_OnConfirm);
S3RE_HOOK(0x0043c670, CCreatePlayerDialog_OnConfirm, FunctorFn, Original_CCreatePlayerDialog_OnConfirm,
          CCreatePlayerDialog_OnConfirm);

// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in the scene (vbptr to a vbtable in the
// scene), GetText a stub handing out a name of the scene (empty or not,
// with a random count byte: shared, unshared or frozen), TextAddress a stub
// returning null or a text of the scene, ShowMessageBox and PostCommand
// recording stubs. Compared: EAX, the scene, the heap and the call log.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kVbTable = 0x100;
constexpr std::size_t kGraphics = 0x200;
constexpr std::size_t kThread = 0x300;
constexpr std::size_t kNameChars = 0x500;  // count byte at 0x4ff
constexpr std::size_t kText = 0x600;

// Each edit control has its own buffer (its offset picks one of three), so
// two texts alive at once can differ; short texts over "ab" so that the
// password and its repetition often match.
String* __fastcall GetTextStub(void* edit, void*, String* result) {
    scene::Log({static_cast<std::uint32_t>(kEditGetText), scene::Norm(scene::Address(edit)),
                scene::Norm(scene::Address(result))});
    test::Rng& rng = scene::Current().rng;
    if (rng.Chance(1, 4)) {
        result->ptr = nullptr;
        result->len = 0;
        result->res = 0;
        return result;
    }
    static constexpr std::uint8_t kCounts[] = {0, 1, 2, 0xff};
    const std::uint32_t slot = ((scene::Address(edit) - scene::SceneAt(0)) >> 4) % 3;
    std::uint8_t* chars = scene::ScenePtr(kNameChars + 0x40 * slot);
    chars[-1] = kCounts[rng.Below(4)];
    const std::uint32_t length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(3);
    for (std::uint32_t i = 0; i < length; ++i) {
        chars[i] = static_cast<std::uint8_t>('a' + rng.Below(2));
    }
    chars[length] = 0;
    result->ptr = reinterpret_cast<char*>(chars);
    result->len = length;
    result->res = length + rng.Below(4);
    return result;
}

const char* __fastcall TextStub(std::uintptr_t graphics, void*, std::uint32_t id, std::int32_t variant) {
    scene::Log({static_cast<std::uint32_t>(kTextAddress), scene::Norm(static_cast<std::uint32_t>(graphics)), id,
                static_cast<std::uint32_t>(variant)});
    if (scene::Current().rng.Chance(1, 5)) {
        return nullptr;
    }
    return reinterpret_cast<const char*>(scene::SceneAt(kText));
}

std::uint32_t __fastcall ShowStub(std::uintptr_t thread, void*, String* text, std::uint32_t flag) {
    scene::Log({static_cast<std::uint32_t>(kShowMessageBox), scene::Norm(static_cast<std::uint32_t>(thread)),
                scene::Norm(scene::Address(text)), flag, text->len, text->ptr == nullptr ? 0u : 1u});
    for (std::uint32_t i = 0; text->ptr != nullptr && i < text->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(text->ptr[i])});
    }
    test::Rng& rng = scene::Current().rng;
    if (text->ptr != nullptr && rng.Chance(1, 3)) {
        // As if the box kept a copy (shared) or froze the buffer.
        text->ptr[-1] = static_cast<char>(rng.Chance(1, 2) ? 0xff : 1 + rng.Below(3));
    }
    return 0x5b0c0000u ^ flag;
}

std::uint32_t __fastcall PostStub(std::uintptr_t element, void*, std::uint32_t command, std::uint32_t value) {
    scene::Log({static_cast<std::uint32_t>(kPostCommand), scene::Norm(static_cast<std::uint32_t>(element)), command,
                value});
    return 0x9057c000u ^ command ^ (value << 8);
}

void Compare(test::Context& ctx, FunctorFn original, FunctorFn ours, const char* name, int cases) {
    test::ScopedJump getText(kEditGetText, reinterpret_cast<const void*>(&GetTextStub));
    test::ScopedJump textAddress(kTextAddress, reinterpret_cast<const void*>(&TextStub));
    test::ScopedJump show(kShowMessageBox, reinterpret_cast<const void*>(&ShowStub));
    test::ScopedJump post(kPostCommand, reinterpret_cast<const void*>(&PostStub));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + 0x04, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, 0x40 + 4 * fill.Below(16));
        scene::Put32(kThis + 0xc0, scene::SceneAt(kThread));
        scene::Put32(kThis + 0xc4, scene::SceneAt(kGraphics));
        if (fill.Chance(1, 5)) {
            s[kText] = 0;
        } else {
            scene::PutText(fill, kText);
        }
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(initial, options, [&] {
            return scene::Norm(original(self, nullptr, sender));
        });
        const scene::Result b =
            scene::Run(initial, options, [&] { return scene::Norm(ours(self, nullptr, sender)); });
        if (!scene::Same(ctx, a, b, 0xffffffffu, name, i)) {
            return;
        }
    }
}

// Wrong: an empty name closes the dialog too (the message never shown).
std::uint32_t __fastcall WrongGroupConfirm(std::uintptr_t self, void*, std::uint32_t) {
    auto* dialog = reinterpret_cast<CreateGroupDialog*>(self);
    NameIsEmpty(dialog);
    return reinterpret_cast<PostCommandFn>(kPostCommand)(Element(dialog), nullptr, kConfirmCommand, 0);
}

// Wrong: the password repetition is not checked.
std::uint32_t __fastcall WrongPlayerConfirm(std::uintptr_t self, void*, std::uint32_t) {
    auto* dialog = reinterpret_cast<CreatePlayerDialog*>(self);
    if (EditIsEmpty(dialog->nameEdit)) {
        return ShowEmptyFieldMessage(dialog, kEmptyPlayerNameText);
    }
    if (EditIsEmpty(dialog->passwordEdit)) {
        return ShowEmptyFieldMessage(dialog, kEmptyPasswordText);
    }
    const std::int32_t displacement = reinterpret_cast<const std::int32_t*>(dialog->vbptr)[1];
    const std::uintptr_t element = reinterpret_cast<std::uintptr_t>(&dialog->vbptr) + displacement;
    return reinterpret_cast<PostCommandFn>(kPostCommand)(element, nullptr, kConfirmCommand, 0);
}

}  // namespace

S3RE_TEST(CreateDialogConfirm_MatchOriginal) {
    Compare(ctx, Original_CCreateGroupDialog_OnConfirm, &CCreateGroupDialog_OnConfirm, "CCreateGroupDialog_OnConfirm",
            2000);
    Compare(ctx, Original_CCreatePlayerDialog_OnConfirm, &CCreatePlayerDialog_OnConfirm,
            "CCreatePlayerDialog_OnConfirm", 3000);
}

S3RE_TEST(CreateDialogConfirm_ComparisonDetectsWrongImplementation) {
    test::Context group(ctx.name(), 1, /*quiet=*/true);
    Compare(group, Original_CCreateGroupDialog_OnConfirm, &WrongGroupConfirm, "group", 300);
    S3RE_EXPECT(group.failures() > 0);
    test::Context player(ctx.name(), 2, /*quiet=*/true);
    Compare(player, Original_CCreatePlayerDialog_OnConfirm, &WrongPlayerConfirm, "player", 300);
    S3RE_EXPECT(player.failures() > 0);
}

}  // namespace s3re::game

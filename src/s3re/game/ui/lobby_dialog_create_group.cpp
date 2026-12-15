// A lobby dialog's "create group" member (Dirk\LobbyDialogs.cpp;
// r18-part2). Thiscall, ret 4 (the argument is unused). No direct callers
// (a handler slot).
//
//   0x00442fb0 LobbyDialog_CreateGroup (unused):
//              - three empty local strings (name, password, text: the
//                arguments of CCreateGroupDialog::GetTexts) and a local
//                CGroup (0x5da750);
//              - under the menu shared data's CLock (+0xc8 -> GetLock
//                0x4672d0; 0x60da00 / 0x60da20): group = a copy of the
//                lobby manager's (+0x164) group 2 (GetStateGroup 0x452390
//                into a second local, CGroup::operator= 0x5db590, that
//                local destroyed);
//              - the group not valid (0x5da3a0): the text 0x9008a
//                (TextAddress 0x5faaa0 on +0xc4, -1) into a local string
//                (through two temporaries when non-null), ShowMessageBox
//                (0x496d50) on +0xc0 with (&text, 1), the text erased
//                (0x407b10) and freed (0x402170);
//              - valid: a CCreateGroupDialog (operator new 0x554,
//                constructor 0x43d9a0(+0xc4, +0xc0, 1); null:
//                ThrowOutOfMemory("lpDialog", LobbyDialogs.cpp, 0x51c)),
//                run modally (RunModalDialog 0x496cd0 on +0xc0); result 2:
//                its GetTexts (0x43e2c0)(&name, &password, &text), then
//                under the lock again the manager's 0x4542c0(&name,
//                &password, &text); the dialog deleted (virtual slot 0 of its
//                virtual base, 1);
//              - the group destroyed (0x5dac50); text, password (inline
//                release) and name erased (0x407b10) and freed.
//              EAX: the name's _Tidy's (no direct callers).
//
// Allocator bytes: every local string's (and the temporaries') comes from
// one uninitialized byte of the original's frame ([esp+3] at entry); the
// strings are freed before the function returns and the byte is never
// read, so ours uses 0 (docs/reimplementation_notes.md, allocator bytes
// (b)); the tests record the strings without it.

#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menus_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
void* __cdecl Crt_OperatorNew(std::uint32_t size);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace cg {
constexpr std::int32_t kDrawThread = 0xc0;      // Menus::CDrawThread*
constexpr std::int32_t kGraphics = 0xc4;        // CGraphicsData*
constexpr std::int32_t kSharedData = 0xc8;      // CMenuSharedData*
constexpr std::int32_t kSharedManager = 0x164;  // CMenuSharedData: CLobbyManager*
constexpr std::int32_t kDialogVbPtr = 0x4;
constexpr std::uint32_t kGroupBytes = 0x11c;    // sizeof(LobbyClient::CGroup)
constexpr std::uint32_t kDialogBytes = 0x554;   // sizeof(CCreateGroupDialog)
constexpr std::uint32_t kStateGroupIndex = 2;
constexpr std::uint32_t kTextNoGroup = 0x9008a;  // a text id (raw-ok: not a world offset)
constexpr std::uint32_t kAnyLanguage = 0xffffffffu;
constexpr std::uint32_t kModalCreate = 2;        // RunModalDialog's result: create
constexpr std::int32_t kOutOfMemoryLine = 0x51c;
constexpr std::size_t kLockBytes = 0x10;

S3RE_CODE_CONSTANT std::uint32_t kGroupConstruct = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);  // LobbyClient::CGroup::CGroup
S3RE_CODE_CONSTANT std::uint32_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);    // LobbyClient::CGroup::~CGroup
S3RE_CODE_CONSTANT std::uint32_t kGroupAssign = S3RE_CODE(0x005db590, LobbyClient_CGroup_Assign);     // LobbyClient::CGroup::operator=
S3RE_CODE_CONSTANT std::uint32_t kGroupIsValid = S3RE_CODE(0x005da3a0, Lobby_HasField4_5da3a0);    // Lobby_HasField4_5da3a0
S3RE_CODE_CONSTANT std::uint32_t kGetStateGroup = S3RE_CODE(0x00452390, CLobbyManager_GetStateGroup);   // CLobbyManager::GetStateGroup
S3RE_CODE_CONSTANT std::uint32_t kCreateGroup = S3RE_CODE(0x004542c0, CLobbyManager_CreateGame);     // the lobby manager's 0x4542c0 (three strings)
S3RE_CODE_CONSTANT std::uint32_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);         // CMenuSharedData::GetLock
S3RE_CODE_CONSTANT std::uint32_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);   // Win32::CLock::CLock
S3RE_CODE_CONSTANT std::uint32_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);     // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uint32_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);     // CGraphicsData::TextAddress
S3RE_CODE_CONSTANT std::uint32_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);  // Menus::CDrawThread::ShowMessageBox
S3RE_CODE_CONSTANT std::uint32_t kRunModal = S3RE_CODE(0x00496cd0, MenuDrawThread_RunModalDialog);        // Menus::CDrawThread::RunModalDialog
S3RE_CODE_CONSTANT std::uint32_t kDialogConstruct = S3RE_CODE(0x0043d9a0, CCreateGroupDialog_Construct);  // CCreateGroupDialog::CCreateGroupDialog
S3RE_CODE_CONSTANT std::uint32_t kDialogGetTexts = S3RE_CODE(0x0043e2c0, CCreateGroupDialog_GetTexts);   // CCreateGroupDialog::GetTexts
constexpr std::uint32_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory
constexpr std::uint32_t kOperatorNew = 0x0061efb9;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
}  // namespace cg

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: dialog and shared-data fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

std::uintptr_t Address(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }

std::uintptr_t Manager(std::uintptr_t self) {
    return Field<std::uintptr_t>(Field<std::uintptr_t>(self, cg::kSharedData), cg::kSharedManager);
}

void Lock(std::uintptr_t self, void* lock) {
    CallThis(cg::kLockConstruct, Address(lock), CallThis(cg::kGetLock, Field<std::uintptr_t>(self, cg::kSharedData)));
}

void EmptyString(msvc6::String* s) {
    s->allocator = 0;  // an uninitialized frame byte in the original (see the header)
    msvc6::String_Tidy(s, nullptr, 0);
}

}  // namespace

// Purpose: Creates a lobby group: asks for its name and password in the
// create-group dialog and hands them to the lobby manager; without a valid
// current group (probably: not in a lobby room) shows a message instead.
std::uint32_t __fastcall LobbyDialog_CreateGroup(std::uintptr_t self, void*, std::uint32_t /*unused*/) {
    msvc6::String name;
    msvc6::String password;
    msvc6::String text;
    EmptyString(&name);
    EmptyString(&password);
    EmptyString(&text);
    alignas(4) std::uint8_t group[cg::kGroupBytes];
    reinterpret_cast<lobby::Group*>(group)->Construct();
    alignas(4) std::uint8_t lock[cg::kLockBytes];
    {
        // 0x44301f..0x443091: group = the manager's group 2, under the lock.
        Lock(self, lock);
        __try {
            alignas(4) std::uint8_t copy[cg::kGroupBytes];
            const std::uint32_t source =
                reinterpret_cast<CLobbyManager*>(Manager(self))->GetStateGroup(Address(copy), cg::kStateGroupIndex);
            reinterpret_cast<lobby::Group*>(group)->Assign(source);
            reinterpret_cast<lobby::Group*>(copy)->Destroy();
        } __finally {
            if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 4
                reinterpret_cast<framework::CLock*>(lock)->Unlock();
            }
        }
        reinterpret_cast<framework::CLock*>(lock)->Unlock();
    }
    if (static_cast<std::uint8_t>(CallThis(cg::kGroupIsValid, Address(group))) == 0) {
        // 0x4430a7..0x443192: the message box.
        const auto* source = reinterpret_cast<const char*>(
            reinterpret_cast<gfx::CGraphicsData*>(Field<std::uintptr_t>(self, cg::kGraphics))
                ->TextAddress(cg::kTextNoGroup, cg::kAnyLanguage));
        msvc6::String message;
        EmptyString(&message);
        if (source != nullptr) {
            msvc6::String first;
            EmptyString(&first);
            msvc6::String_AssignChars(&first, nullptr, source, static_cast<std::uint32_t>(std::strlen(source)));
            msvc6::String second;
            EmptyString(&second);
            msvc6::String_AssignSubstr(&second, nullptr, &first, 0, 0xffffffffu);
            msvc6::String_AssignSubstr(&message, nullptr, &second, 0, g_stringNpos.get());
            msvc6::String_Tidy(&second, nullptr, 1);
            msvc6::String_Tidy(&first, nullptr, 1);
        }
        reinterpret_cast<menus::CDrawThread*>(Field<std::uintptr_t>(self, cg::kDrawThread))
            ->ShowMessageBox(Address(&message), 1u);
        msvc6::String_Erase(&message, nullptr, 0, g_stringNpos.get());
        msvc6::String_Tidy(&message, nullptr, 1);
    } else {
        // 0x443197..0x443276: the create-group dialog.
        const std::uint32_t block =
            reinterpret_cast<std::uint32_t>(S3RE_CALL(cg::kOperatorNew, msvc6::Crt_OperatorNew)(cg::kDialogBytes));
        std::uintptr_t dialog = 0;
        if (block != 0) {
            dialog = reinterpret_cast<CCreateGroupDialog*>(block)->Construct(
                Field<std::uint32_t>(self, cg::kGraphics), Field<std::uint32_t>(self, cg::kDrawThread), 1u);
        }
        if (dialog == 0) {
            S3RE_CALL(cg::kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpDialog, texts::kLobbyDialogsFile,
                                                                     cg::kOutOfMemoryLine);
        }
        if (reinterpret_cast<menus::CDrawThread*>(Field<std::uintptr_t>(self, cg::kDrawThread))
                ->RunModalDialog(dialog) == cg::kModalCreate) {
            reinterpret_cast<CCreateGroupDialog*>(dialog)->GetTexts(&name, &password, &text);
            Lock(self, lock);
            __try {
                CallThis(cg::kCreateGroup, Manager(self), Address(&name), Address(&password), Address(&text));
            } __finally {
                if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 12
                    reinterpret_cast<framework::CLock*>(lock)->Unlock();
                }
            }
            reinterpret_cast<framework::CLock*>(lock)->Unlock();
        }
        if (dialog != 0) {
            const std::uintptr_t vbtable = Field<std::uintptr_t>(dialog, cg::kDialogVbPtr);
            const std::uintptr_t base = dialog + cg::kDialogVbPtr + Field<std::int32_t>(vbtable, 4);
            using DeletingFn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, std::uint32_t);
            (*reinterpret_cast<DeletingFn*>(Field<std::uint32_t>(base, 0)))(base, nullptr, 1);
        }
    }
    // 0x443278..0x44331a: the locals destroyed.
    reinterpret_cast<lobby::Group*>(group)->Destroy();
    msvc6::String_Erase(&text, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(&text, nullptr, 1);
    msvc6::String_Erase(&password, nullptr, 0, g_stringNpos.get());
    if (password.ptr != nullptr) {  // the inlined release
        auto* count = reinterpret_cast<std::uint8_t*>(password.ptr - 1);
        if (*count == 0 || *count == 0xff) {
            S3RE_CALL_AS(cg::kOperatorDelete, msvc6::Crt_OperatorDelete, void(__cdecl*)(void*))(count);
        } else {
            --*count;
        }
    }
    password.ptr = nullptr;
    password.len = 0;
    password.res = 0;
    msvc6::String_Erase(&name, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(&name, nullptr, 1);
    return 0;
}

using CreateGroupFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t unused);

S3RE_HOOK(0x00442fb0, LobbyDialog_CreateGroup, CreateGroupFn, Original_LobbyDialog_CreateGroup,
          LobbyDialog_CreateGroup);

#if S3RE_WITH_TESTS
// ---- tests

namespace {

using kit::kThis;

constexpr std::size_t kShared = 0x2000;      // the menu shared data
constexpr std::size_t kSourceText = 0x2800;  // the text TextAddress returns
constexpr std::size_t kArena = 0x2a00;       // the fake heap (up to kit::kVtable)
constexpr std::int32_t kDisplacement = 0x40;

std::size_t g_arenaUsed = 0;

std::uint32_t __cdecl FakeNew(std::uint32_t size) {
    const std::uint32_t at = static_cast<std::uint32_t>(kit::Current().base + kArena + g_arenaUsed);
    kit::Record(cg::kOperatorNew, 0, &size, 1, false);
    g_arenaUsed += (size + 15) & ~15u;
    return at;
}

void __cdecl FakeDelete(std::uint32_t block) {
    kit::Record(cg::kOperatorDelete, 0, &block, 1, false);
}

// A string recorded without its allocator byte and padding.
void PutString(std::uint32_t* out, std::uint32_t address) {
    const auto* s = reinterpret_cast<const msvc6::String*>(address);
    std::uint32_t chars = 0;
    for (std::uint32_t k = 0; s->ptr != nullptr && k < s->len; ++k) {
        chars = chars * 31 + static_cast<std::uint8_t>(s->ptr[k]);
    }
    out[0] = reinterpret_cast<std::uint32_t>(s->ptr);
    out[1] = s->len ^ (s->res << 8) ^ (chars << 1);
}

std::uint32_t __fastcall FakeShowMessageBox(std::uintptr_t self, void*, std::uint32_t textAddress, std::uint32_t flag) {
    std::uint32_t args[3] = {flag};
    PutString(args + 1, textAddress);
    return kit::Record(cg::kShowMessageBox, static_cast<std::uint32_t>(self), args, 3, false);
}

// GetTexts and the manager's call: the three strings field by field.
template <std::uint32_t Id>
std::uint32_t __fastcall FakeThreeStrings(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t b,
                                          std::uint32_t c) {
    std::uint32_t args[6];
    PutString(args, a);
    PutString(args + 2, b);
    PutString(args + 4, c);
    return kit::Record(Id, static_cast<std::uint32_t>(self), args, 6, false);
}

// GetStateGroup: its result is an uninitialized local of both frames.
std::uint32_t __fastcall FakeGetStateGroup(std::uintptr_t self, void*, std::uint32_t result, std::uint32_t which) {
    const std::uint32_t args[2] = {result, which};
    return kit::Record(cg::kGetStateGroup, static_cast<std::uint32_t>(self), args, 2, false);
}

// The dialog's constructor: recorded; gives the block a vbptr whose
// virtual base has the fake vtable (or returns 0 now and then).
std::uint32_t __fastcall FakeDialogConstruct(std::uintptr_t self, void*, std::uint32_t graphics, std::uint32_t draw,
                                             std::uint32_t flag) {
    const std::uint32_t args[3] = {graphics, draw, flag};
    const std::uint32_t h = kit::Record(cg::kDialogConstruct, static_cast<std::uint32_t>(self), args, 3, false);
    if (h % 5 == 0) {
        return 0;
    }
    auto* buffer = reinterpret_cast<std::uint8_t*>(kit::Current().base);
    kit::VbPtr(buffer, self - kit::Current().base + cg::kDialogVbPtr, kDisplacement, 0);
    return static_cast<std::uint32_t>(self);
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = 0x9e3779b9u ^ call.callee;
    hash = hash * 31 + call.self;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = hash * 31 + call.args[i];
    }
    hash ^= hash >> 13;
    switch (call.callee) {
    case cg::kGroupIsValid: return hash % 2;
    case cg::kRunModal: return hash % 2 == 0 ? cg::kModalCreate : hash % 4;
    case cg::kTextAddress:
        return hash % 4 == 0 ? 0u : static_cast<std::uint32_t>(kit::Current().base + kSourceText);
    case cg::kDialogConstruct: return hash;
    default: return hash;
    }
}

void CreateSetup(test::Rng& rng, std::uint8_t* b) {
    kit::Link(b, kThis + cg::kSharedData, kShared);
    const std::uint32_t length = rng.Below(3) == 0 ? 0 : rng.Below(40);
    for (std::uint32_t k = 0; k < length; ++k) {
        b[kSourceText + k] = static_cast<std::uint8_t>('a' + rng.Below(26));
    }
    b[kSourceText + length] = 0;
}

int CompareCreateGroup(test::Context& ctx, CreateGroupFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<cg::kGroupConstruct, 0>()
        .This<cg::kGroupDestroy, 0>()
        .This<cg::kGroupAssign, 1>()
        .This<cg::kGroupIsValid, 0>()
        .This<cg::kGetLock, 0>()
        .This<cg::kLockConstruct, 1>()
        .This<cg::kLockDestroy, 0>()
        .This<cg::kTextAddress, 2>()
        .This<cg::kRunModal, 1>()
        .Fast<cg::kThrowOutOfMemory, 1>();
    struct Patch {
        std::uint32_t address;
        const void* fake;
    };
    const Patch patches[] = {
        {cg::kShowMessageBox, reinterpret_cast<const void*>(&FakeShowMessageBox)},
        {cg::kDialogGetTexts, reinterpret_cast<const void*>(&FakeThreeStrings<cg::kDialogGetTexts>)},
        {cg::kCreateGroup, reinterpret_cast<const void*>(&FakeThreeStrings<cg::kCreateGroup>)},
        {cg::kGetStateGroup, reinterpret_cast<const void*>(&FakeGetStateGroup)},
        {cg::kDialogConstruct, reinterpret_cast<const void*>(&FakeDialogConstruct)},
        {cg::kOperatorNew, reinterpret_cast<const void*>(&FakeNew)},
        {cg::kOperatorDelete, reinterpret_cast<const void*>(&FakeDelete)},
    };
    for (const Patch& p : patches) {
        test::PatchJump(p.address, p.fake);
    }
    auto run = [](CreateGroupFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            g_arenaUsed = 0;
            fn(base + kThis, nullptr, r.Next32());
            return 0u;  // EAX: a _Tidy's leftover (no direct callers)
        };
    };
    const bool ok = kit::Compare(ctx, "CreateGroup", cases, CreateSetup, run(Original_LobbyDialog_CreateGroup),
                                 run(ours), 0xffffffffu, &Effect);
    for (auto it = std::rbegin(patches); it != std::rend(patches); ++it) {
        test::UnpatchJump(it->address);
    }
    return ok ? 0 : 1;
}

// Wrong: also changes a byte of the dialog.
std::uint32_t __fastcall WrongCreateGroup(std::uintptr_t self, void* edx, std::uint32_t unused) {
    const std::uint32_t eax = LobbyDialog_CreateGroup(self, edx, unused);
    Field<std::uint8_t>(self, cg::kDialogVbPtr + 0x10) ^= 1;
    return eax;
}

}  // namespace

S3RE_TEST(LobbyCreateGroup_MatchOriginal) {
    CompareCreateGroup(ctx, &LobbyDialog_CreateGroup, 3000);
}

S3RE_TEST(LobbyCreateGroup_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareCreateGroup(probe, &WrongCreateGroup, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

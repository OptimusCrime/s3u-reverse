// A lobby dialog's group selection member (Dirk\LobbyDialogs.cpp;
// r18-part2). Thiscall, ret 8. No direct callers (a handler slot).
//
//   0x00442c90 LobbyDialog_JoinGroupAt (unused, index):
//              - a local string `password` (allocator byte: the low byte
//                of `index`), empty;
//              - index -1: nothing else;
//              - the group = the group vector +0x5da8's element `index`
//                (index check 0x44d600 each time, elements 0x11c bytes);
//              - CGroup::GetFlag80 (0x5db520) nonzero: the text 0x90089
//                (TextAddress 0x5faaa0 on +0xc4, -1) into a local string
//                `text` (through two temporaries when non-null),
//                CDrawThread::ShowMessageBox (0x496d50) on +0xc0 with
//                (&text, 1), text erased (0x407b10) and freed (inlined);
//              - otherwise, when the group's dword +0x2c (0x49d8f0) has
//                bit 0x1000: the text 0x90088 likewise, then
//                ShowMessageBox3 (0x496f20)(&text, &password, 7) on +0xc0,
//                text erased and freed (0x402170); a result other than 1
//                ends here;
//              - then under the menu shared data's CLock (+0xc8 ->
//                GetLock 0x4672d0; the original keeps it in index's
//                argument slot): lobby manager (+0x164)->ChangeState(3,
//                group, &password) (0x4520e0);
//              - password erased (0x407b10) and freed. EAX: its _Tidy's.
//
// Allocator bytes: `password` and `text` take the low byte of `index`, the
// temporaries too, except the second temporary of the 0x90088 path, whose
// allocator byte is an uninitialized byte of the original's frame
// ([esp+13h]); it is freed before the function returns and never read, so
// ours uses 0 (docs/reimplementation_notes.md, allocator bytes (b)).

#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menus_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace jg {
constexpr std::int32_t kDrawThread = 0xc0;      // Menus::CDrawThread*
constexpr std::int32_t kGraphics = 0xc4;        // CGraphicsData*
constexpr std::int32_t kSharedData = 0xc8;      // CMenuSharedData*
constexpr std::int32_t kSharedManager = 0x164;  // CMenuSharedData: CLobbyManager*
constexpr std::int32_t kGroups = 0x5da8;        // WCValOrderedVector<CGroup>
constexpr std::int32_t kVectorData = 0x8;       // the vector's element block
constexpr std::uint32_t kGroupBytes = 0x11c;    // sizeof(LobbyClient::CGroup)
constexpr std::uint32_t kNoIndex = 0xffffffffu;
constexpr std::uint32_t kPasswordFlag = 0x1000;  // the group's dword +0x2c (a mask, raw-ok)
constexpr std::uint32_t kTextGroupFull = 0x90089;       // a text id (raw-ok: not a world offset)
constexpr std::uint32_t kTextPassword = 0x90088;        // a text id (raw-ok: not a world offset)
constexpr std::uint32_t kAnyLanguage = 0xffffffffu;
constexpr std::uint32_t kPasswordBoxKind = 7;
constexpr std::uint32_t kStateGroup = 3;

S3RE_CODE_CONSTANT std::uint32_t kIndexCheck = S3RE_CODE(0x0044d600, LobbyGroupVector_FixIndex);     // WCValOrderedVector<CGroup>::base_index_check
S3RE_CODE_CONSTANT std::uint32_t kGetFlag80 = S3RE_CODE(0x005db520, LobbyClient_CGroup_GetFlag80);      // LobbyClient::CGroup::GetFlag80
S3RE_CODE_CONSTANT std::uint32_t kGetDword2c = S3RE_CODE(0x0049d8f0, GetMemberDword2C);     // GetMemberDword2C
S3RE_CODE_CONSTANT std::uint32_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);    // CGraphicsData::TextAddress
S3RE_CODE_CONSTANT std::uint32_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);   // Menus::CDrawThread::ShowMessageBox
S3RE_CODE_CONSTANT std::uint32_t kShowMessageBox3 = S3RE_CODE(0x00496f20, MenuDrawThread_ShowMessageBox3);  // Menus::CDrawThread::ShowMessageBox3
S3RE_CODE_CONSTANT std::uint32_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);        // CMenuSharedData::GetLock
S3RE_CODE_CONSTANT std::uint32_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);  // Win32::CLock::CLock
S3RE_CODE_CONSTANT std::uint32_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);    // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uint32_t kChangeState = S3RE_CODE(0x004520e0, CLobbyManager_ChangeState);    // CLobbyManager::ChangeState
constexpr std::uint32_t kOperatorNew = 0x0061efb9;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
constexpr std::size_t kLockBytes = 0x10;
}  // namespace jg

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

// The group vector's element `index` (index checked).
std::uintptr_t GroupAt(std::uintptr_t self, std::uint32_t index) {
    const std::uintptr_t groups = self + jg::kGroups;
    const std::uint32_t at = CallThis(jg::kIndexCheck, groups, index);
    return Field<std::uintptr_t>(groups, jg::kVectorData) + at * jg::kGroupBytes;
}

// text = string(string(source)) when source is non-null (the second
// temporary's allocator byte `secondAllocator`).
void TextFrom(msvc6::String* text, const char* source, std::uint8_t allocator, std::uint8_t secondAllocator) {
    text->allocator = allocator;
    msvc6::String_Tidy(text, nullptr, 0);
    if (source == nullptr) {
        return;
    }
    msvc6::String first;
    first.allocator = allocator;
    msvc6::String_Tidy(&first, nullptr, 0);
    msvc6::String_AssignChars(&first, nullptr, source, static_cast<std::uint32_t>(std::strlen(source)));
    msvc6::String second;
    second.allocator = secondAllocator;
    msvc6::String_Tidy(&second, nullptr, 0);
    msvc6::String_AssignSubstr(&second, nullptr, &first, 0, 0xffffffffu);
    msvc6::String_AssignSubstr(text, nullptr, &second, 0, g_stringNpos.get());
    msvc6::String_Tidy(&second, nullptr, 1);
    msvc6::String_Tidy(&first, nullptr, 1);
}

const char* Text(std::uintptr_t self, std::uint32_t id) {
    return reinterpret_cast<const char*>(
        reinterpret_cast<gfx::CGraphicsData*>(Field<std::uintptr_t>(self, jg::kGraphics))
            ->TextAddress(id, jg::kAnyLanguage));
}

}  // namespace

// Purpose: Joins the lobby group at `index` of the dialog's group list:
// a full group (probably) only shows a message; a password-protected group
// asks for the password first.
std::uint32_t __fastcall LobbyDialog_JoinGroupAt(std::uintptr_t self, void*, std::uint32_t /*unused*/,
                                                 std::uint32_t index) {
    const auto allocator = static_cast<std::uint8_t>(index);
    msvc6::String password;
    password.allocator = allocator;
    msvc6::String_Tidy(&password, nullptr, 0);
    if (index != jg::kNoIndex) {
        [&] {
            if (static_cast<std::uint8_t>(reinterpret_cast<lobby::Group*>(GroupAt(self, index))->GetFlag80()) != 0) {
                // 0x442e75..0x442f68: the message box.
                msvc6::String text;
                TextFrom(&text, Text(self, jg::kTextGroupFull), allocator, allocator);
                reinterpret_cast<menus::CDrawThread*>(Field<std::uintptr_t>(self, jg::kDrawThread))
                    ->ShowMessageBox(Address(&text), 1u);
                msvc6::String_Erase(&text, nullptr, 0, g_stringNpos.get());
                if (text.ptr != nullptr) {  // the inlined release
                    auto* count = reinterpret_cast<std::uint8_t*>(text.ptr - 1);
                    if (*count == 0 || *count == 0xff) {
                        S3RE_CALL_AS(jg::kOperatorDelete, msvc6::Crt_OperatorDelete, void(__cdecl*)(void*))(count);
                    } else {
                        --*count;
                    }
                }
                return;
            }
            if ((CallThis(jg::kGetDword2c, GroupAt(self, index)) & jg::kPasswordFlag) != 0) {
                // 0x442d23..0x442e13: ask for the password.
                msvc6::String text;
                TextFrom(&text, Text(self, jg::kTextPassword), allocator, 0);
                const std::uint32_t result =
                    reinterpret_cast<menus::CDrawThread*>(Field<std::uintptr_t>(self, jg::kDrawThread))
                        ->ShowMessageBox3(Address(&text), Address(&password), jg::kPasswordBoxKind);
                msvc6::String_Erase(&text, nullptr, 0, g_stringNpos.get());
                msvc6::String_Tidy(&text, nullptr, 1);
                if (result != 1) {
                    return;
                }
            }
            // 0x442e19..0x442e6b: enter the group's state under the lock.
            alignas(4) std::uint8_t lock[jg::kLockBytes];
            CallThis(jg::kLockConstruct, Address(lock), CallThis(jg::kGetLock, Field<std::uintptr_t>(self, jg::kSharedData)));
            __try {
                const std::uintptr_t group = GroupAt(self, index);
                reinterpret_cast<CLobbyManager*>(
                    Field<std::uintptr_t>(Field<std::uintptr_t>(self, jg::kSharedData), jg::kSharedManager))
                    ->ChangeState(jg::kStateGroup, reinterpret_cast<const game::lobby::Group*>(group), &password);
            } __finally {
                if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 6
                    reinterpret_cast<framework::CLock*>(lock)->Unlock();
                }
            }
            reinterpret_cast<framework::CLock*>(lock)->Unlock();
        }();
    }
    msvc6::String_Erase(&password, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(&password, nullptr, 1);
    return 0;
}

using JoinGroupAtFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t unused,
                                                 std::uint32_t index);

S3RE_HOOK(0x00442c90, LobbyDialog_JoinGroupAt, JoinGroupAtFn, Original_LobbyDialog_JoinGroupAt,
          LobbyDialog_JoinGroupAt);

#if S3RE_WITH_TESTS
// ---- tests

namespace {

constexpr std::size_t kShared = 0x2000;      // the menu shared data
constexpr std::size_t kGroupBlock = 0x2200;  // the group vector's block (4 groups)
constexpr std::size_t kSourceText = 0x2800;  // the text TextAddress returns
constexpr std::size_t kArena = 0x3000;       // the fake heap (up to kit::kVtable)

std::size_t g_arenaUsed = 0;

// The dialog itself lies outside the kit's buffer (its group vector is at
// +0x5da8); the code only reads it: the draw thread and graphics pointers
// (fixed values), the shared data and the vector's block (in the buffer).
alignas(16) std::uint8_t g_dialog[jg::kGroups + 0x20];

std::uintptr_t PrepareDialog(std::uintptr_t base) {
    const auto self = reinterpret_cast<std::uintptr_t>(g_dialog);
    std::memset(g_dialog, 0x5a, sizeof(g_dialog));
    Field<std::uint32_t>(self, jg::kDrawThread) = 0x0d0d0000u;
    Field<std::uint32_t>(self, jg::kGraphics) = 0x0c0c0000u;
    Field<std::uint32_t>(self, jg::kSharedData) = static_cast<std::uint32_t>(base + kShared);
    Field<std::uint32_t>(self, jg::kGroups + jg::kVectorData) = static_cast<std::uint32_t>(base + kGroupBlock);
    return self;
}

std::uint32_t __cdecl FakeNew(std::uint32_t size) {
    const std::uint32_t at = static_cast<std::uint32_t>(kit::Current().base + kArena + g_arenaUsed);
    kit::Record(jg::kOperatorNew, 0, &size, 1, false);
    g_arenaUsed += (size + 15) & ~15u;
    return at;
}

void __cdecl FakeDelete(std::uint32_t block) {
    kit::Record(jg::kOperatorDelete, 0, &block, 1, false);
}

// A string argument as recorded: allocator byte, pointer, length,
// capacity, a hash of the characters (not the padding after the allocator
// byte: uninitialized frame bytes in the original).
void PutString(std::uint32_t* out, std::uint32_t address) {
    const auto* text = reinterpret_cast<const msvc6::String*>(address);
    std::uint32_t chars = 0;
    for (std::uint32_t k = 0; text->ptr != nullptr && k < text->len; ++k) {
        chars = chars * 31 + static_cast<std::uint8_t>(text->ptr[k]);
    }
    out[0] = text->allocator;
    out[1] = reinterpret_cast<std::uint32_t>(text->ptr);
    out[2] = text->len ^ (text->res << 8);
    out[3] = chars;
}

// ShowMessageBox: recorded, then the text's buffer gets a count byte 0, 1,
// 5 or 0xff.
std::uint32_t __fastcall FakeShowMessageBox(std::uintptr_t self, void*, std::uint32_t textAddress, std::uint32_t flag) {
    std::uint32_t args[5] = {flag};
    PutString(args + 1, textAddress);
    const std::uint32_t h = kit::Record(jg::kShowMessageBox, static_cast<std::uint32_t>(self), args, 5, false);
    auto* text = reinterpret_cast<msvc6::String*>(textAddress);
    if (text->ptr != nullptr) {
        static constexpr std::uint8_t kCounts[] = {0, 1, 5, 0xff};
        text->ptr[-1] = static_cast<char>(kCounts[h % 4]);
    }
    return h;
}

// ShowMessageBox3: both strings recorded field by field.
std::uint32_t __fastcall FakeShowMessageBox3(std::uintptr_t self, void*, std::uint32_t textAddress,
                                             std::uint32_t passwordAddress, std::uint32_t kind) {
    std::uint32_t args[8];  // Record keeps 8: the password's characters hash folded into its length
    PutString(args, textAddress);
    PutString(args + 4, passwordAddress);
    args[6] ^= args[7] * 7 + kind * 0x10001;
    args[7] = kind;
    return kit::Record(jg::kShowMessageBox3, static_cast<std::uint32_t>(self), args, 8, false);
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = 0x9e3779b9u ^ call.callee;
    hash = hash * 31 + call.self;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = hash * 31 + call.args[i];
    }
    hash ^= hash >> 13;
    switch (call.callee) {
    case jg::kIndexCheck: return hash % 4;
    case jg::kShowMessageBox3: return hash % 2 == 0 ? 1u : hash % 3;
    case jg::kTextAddress:
        return hash % 4 == 0 ? 0u : static_cast<std::uint32_t>(kit::Current().base + kSourceText);
    default: return hash;
    }
}

void JoinSetup(test::Rng& rng, std::uint8_t* b) {
    const std::uint32_t length = rng.Below(3) == 0 ? 0 : rng.Below(40);
    for (std::uint32_t k = 0; k < length; ++k) {
        b[kSourceText + k] = static_cast<std::uint8_t>('a' + rng.Below(26));
    }
    b[kSourceText + length] = 0;
}

int CompareJoinGroupAt(test::Context& ctx, JoinGroupAtFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<jg::kIndexCheck, 1>()
        .This<jg::kGetFlag80, 0>()
        .This<jg::kGetDword2c, 0>()
        .This<jg::kTextAddress, 2>()
        .This<jg::kGetLock, 0>()
        .This<jg::kLockConstruct, 1>()
        .This<jg::kLockDestroy, 0>()
        .This<jg::kChangeState, 3>();
    test::PatchJump(jg::kShowMessageBox, reinterpret_cast<const void*>(&FakeShowMessageBox));
    test::PatchJump(jg::kShowMessageBox3, reinterpret_cast<const void*>(&FakeShowMessageBox3));
    test::PatchJump(jg::kOperatorNew, reinterpret_cast<const void*>(&FakeNew));
    test::PatchJump(jg::kOperatorDelete, reinterpret_cast<const void*>(&FakeDelete));
    auto run = [](JoinGroupAtFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            g_arenaUsed = 0;
            const std::uint32_t unused = r.Next32();
            const std::uint32_t index = r.Below(4) == 0 ? jg::kNoIndex : r.Next32();
            fn(PrepareDialog(base), nullptr, unused, index);
            return 0u;  // EAX: a _Tidy's leftover (no direct callers)
        };
    };
    const bool ok = kit::Compare(ctx, "JoinGroupAt", cases, JoinSetup, run(Original_LobbyDialog_JoinGroupAt),
                                 run(ours), 0xffffffffu, &Effect);
    test::UnpatchJump(jg::kOperatorDelete);
    test::UnpatchJump(jg::kOperatorNew);
    test::UnpatchJump(jg::kShowMessageBox3);
    test::UnpatchJump(jg::kShowMessageBox);
    return ok ? 0 : 1;
}

// Wrong: the index treated as -1 and the other way round.
std::uint32_t __fastcall WrongJoinGroupAt(std::uintptr_t self, void* edx, std::uint32_t unused, std::uint32_t index) {
    return LobbyDialog_JoinGroupAt(self, edx, unused, index == jg::kNoIndex ? 0u : jg::kNoIndex);
}

}  // namespace

S3RE_TEST(LobbyJoinGroupAt_MatchOriginal) {
    CompareJoinGroupAt(ctx, &LobbyDialog_JoinGroupAt, 3000);
}

S3RE_TEST(LobbyJoinGroupAt_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareJoinGroupAt(probe, &WrongJoinGroupAt, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

// A lobby dialog's message box member (Dirk\LobbyDialogs.cpp; r18-part2).
// Thiscall, ret 4 (the argument is unused). No direct callers (a handler
// slot).
//
//   0x00443340 LobbyDialog_ShowLobbyMessage (unused):
//              - a CLock (0x60da00) on the menu shared data's lock
//                (+0xc8 -> CMenuSharedData::GetLock 0x4672d0), released at
//                the end (0x60da20; EAX is its);
//              - lobby manager = shared data +0x164; if its state
//                (0x601270, the dword +0xc) is 3: a copy of its group 0
//                (GetStateGroup 0x452390 into a local CGroup), the byte
//                result of 0x4373c0 on the returned group, the local
//                destroyed (0x5dac50); a zero result ends here;
//              - shared data +0x14 byte zero: PostCommand (0x416140)(12, 0)
//                on the dialog's element (virtual base through the vbptr
//                +4), end;
//              - otherwise the text 0x900b3 (CGraphicsData::TextAddress
//                0x5faaa0 on +0xc4, -1) into a local string (through two
//                temporaries when non-null), CDrawThread::ShowMessageBox
//                (0x496d50) on +0xc0 with (&text, 1), then the text split
//                (inlined: a shared buffer is released and copied), erased
//                (inlined erase(0, npos)) and freed (inlined).
//
// The local strings' allocator bytes come from an uninitialized byte of the
// original's frame ([esp+0fh]); they are freed before the function returns
// and never read, so ours uses 0 (docs/reimplementation_notes.md, allocator
// bytes (b)); the tests record the text without it.

#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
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
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace mb {
constexpr std::int32_t kVbPtr = 0x4;
constexpr std::int32_t kDrawThread = 0xc0;    // Menus::CDrawThread*
constexpr std::int32_t kGraphics = 0xc4;      // CGraphicsData*
constexpr std::int32_t kSharedData = 0xc8;    // CMenuSharedData*
constexpr std::int32_t kSharedOnline = 0x14;  // CMenuSharedData: byte
constexpr std::int32_t kSharedManager = 0x164;  // CMenuSharedData: CLobbyManager*
constexpr std::uint32_t kStateCheckGroup = 3;
constexpr std::uint32_t kCommandClose = 12;
constexpr std::uint32_t kMessageText = 0x900b3;  // a text id (raw-ok: not a world offset)
constexpr std::uint32_t kAnyLanguage = 0xffffffffu;

S3RE_CODE_CONSTANT std::uint32_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);        // CMenuSharedData::GetLock
S3RE_CODE_CONSTANT std::uint32_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);  // Win32::CLock::CLock
S3RE_CODE_CONSTANT std::uint32_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);    // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uint32_t kGetState = S3RE_CODE(0x00601270, Lobby_MemoryBlock_Size);       // folded getter of +0xc (the manager's state)
S3RE_CODE_CONSTANT std::uint32_t kGetStateGroup = S3RE_CODE(0x00452390, CLobbyManager_GetStateGroup);  // CLobbyManager::GetStateGroup
S3RE_CODE_CONSTANT std::uint32_t kGroupCheck = S3RE_CODE(0x004373c0, GameSettings_IsSavegame);     // folded byte getter
S3RE_CODE_CONSTANT std::uint32_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);   // LobbyClient::CGroup::~CGroup
S3RE_CODE_CONSTANT std::uint32_t kPostCommand = S3RE_CODE(0x00416140, CScreenElement_PostCommand);    // CScreenElement::PostCommand
S3RE_CODE_CONSTANT std::uint32_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);    // CGraphicsData::TextAddress
S3RE_CODE_CONSTANT std::uint32_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);  // Menus::CDrawThread::ShowMessageBox
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
constexpr std::uint32_t kMemmove = 0x0061e860;
constexpr std::size_t kLockBytes = 0x18;
constexpr std::size_t kGroupBytes = 0x11c;
}  // namespace mb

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

// The inlined release of a string's buffer (count byte 0 or 0xff: freed,
// else decremented), then the string emptied.
void ReleaseInline(msvc6::String* s) {
    if (s->ptr != nullptr) {
        auto* count = reinterpret_cast<std::uint8_t*>(s->ptr - 1);
        if (*count == 0 || *count == 0xff) {
            S3RE_CALL_AS(mb::kOperatorDelete, msvc6::Crt_OperatorDelete, void(__cdecl*)(void*))(count);
        } else {
            --*count;
        }
    }
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

}  // namespace

// Purpose: Shows the lobby's message box (text 0x900b3) from a lobby
// dialog, unless the lobby manager's group check fails; offline the dialog
// is closed instead (probably).
std::uint32_t __fastcall LobbyDialog_ShowLobbyMessage(std::uintptr_t self, void*, std::uint32_t /*unused*/) {
    const std::uintptr_t shared = Field<std::uintptr_t>(self, mb::kSharedData);
    alignas(4) std::uint8_t lock[mb::kLockBytes];
    CallThis(mb::kLockConstruct, Address(lock), CallThis(mb::kGetLock, shared));
    __try {
        [&] {
            const std::uintptr_t manager = Field<std::uintptr_t>(shared, mb::kSharedManager);
            if (reinterpret_cast<framework::CMemoryBlock*>(manager)->Size() == mb::kStateCheckGroup) {
                alignas(4) std::uint8_t group[mb::kGroupBytes];
                const std::uint32_t copy = reinterpret_cast<CLobbyManager*>(manager)->GetStateGroup(Address(group), 0u);
                const auto ok = static_cast<std::uint8_t>(CallThis(mb::kGroupCheck, copy));
                reinterpret_cast<lobby::Group*>(group)->Destroy();
                if (ok == 0) {
                    return;
                }
            }
            if (Field<std::uint8_t>(Field<std::uintptr_t>(self, mb::kSharedData), mb::kSharedOnline) == 0) {
                const std::uintptr_t vbtable = Field<std::uintptr_t>(self, mb::kVbPtr);
                auto* element = reinterpret_cast<ui::CScreenElement*>(self + mb::kVbPtr + Field<std::int32_t>(vbtable, 4));
                element->PostCommand(mb::kCommandClose, 0u);
                return;
            }
            const auto* source = reinterpret_cast<const char*>(
                reinterpret_cast<gfx::CGraphicsData*>(Field<std::uintptr_t>(self, mb::kGraphics))
                    ->TextAddress(mb::kMessageText, mb::kAnyLanguage));
            msvc6::String text;
            text.allocator = 0;  // an uninitialized frame byte in the original (see the header)
            msvc6::String_Tidy(&text, nullptr, 0);
            if (source != nullptr) {
                // 0x443431..0x4434e1: text = string(string(source)).
                msvc6::String first;
                first.allocator = 0;
                msvc6::String_Tidy(&first, nullptr, 0);
                msvc6::String_AssignChars(&first, nullptr, source, static_cast<std::uint32_t>(std::strlen(source)));
                msvc6::String second;
                second.allocator = 0;
                msvc6::String_Tidy(&second, nullptr, 0);
                msvc6::String_AssignSubstr(&second, nullptr, &first, 0, 0xffffffffu);
                msvc6::String_AssignSubstr(&text, nullptr, &second, 0, g_stringNpos.get());
                msvc6::String_Tidy(&second, nullptr, 1);
                ReleaseInline(&first);
            }
            reinterpret_cast<menus::CDrawThread*>(Field<std::uintptr_t>(self, mb::kDrawThread))
                ->ShowMessageBox(Address(&text), 1u);
            // 0x4434fd..0x443547: the inlined split of a shared buffer.
            const std::uint32_t npos = g_stringNpos.get();
            if (text.ptr != nullptr) {
                const std::uint8_t count = static_cast<std::uint8_t>(text.ptr[-1]);
                if (count != 0 && count != 0xff) {
                    char* const shared = text.ptr;
                    msvc6::String_Tidy(&text, nullptr, 1);
                    msvc6::String_AssignChars(&text, nullptr, shared, static_cast<std::uint32_t>(std::strlen(shared)));
                }
            }
            // 0x443549..0x443588: the inlined erase(0, npos).
            const std::uint32_t n = text.len < npos ? text.len : npos;
            if (n != 0) {
                S3RE_CALL(mb::kMemmove, msvc6::Crt_memmove)(text.ptr, text.ptr + n, text.len - n);
                const std::uint32_t rest = text.len - n;
                if (msvc6::String_Grow(&text, nullptr, rest, 0)) {
                    text.len = rest;
                    text.ptr[rest] = 0;
                }
            }
            ReleaseInline(&text);
        }();
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 0
            reinterpret_cast<framework::CLock*>(lock)->Unlock();
        }
    }
    return reinterpret_cast<framework::CLock*>(lock)->Unlock();
}

using ShowLobbyMessageFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t unused);

S3RE_HOOK(0x00443340, LobbyDialog_ShowLobbyMessage, ShowLobbyMessageFn, Original_LobbyDialog_ShowLobbyMessage,
          LobbyDialog_ShowLobbyMessage);

#if S3RE_WITH_TESTS
// ---- tests

namespace {

using kit::kThis;

constexpr std::size_t kShared = 0x2000;      // the menu shared data
constexpr std::size_t kSourceText = 0x2800;  // the text TextAddress returns
constexpr std::size_t kArena = 0x3000;       // the fake heap (up to kit::kVtable)
constexpr std::int32_t kDisplacement = 0x40;

std::size_t g_arenaUsed = 0;

std::uint32_t __cdecl FakeNew(std::uint32_t size) {
    const std::uint32_t at = static_cast<std::uint32_t>(kit::Current().base + kArena + g_arenaUsed);
    kit::Record(0x0061efb9, 0, &size, 1, false);
    g_arenaUsed += (size + 15) & ~15u;
    return at;
}

void __cdecl FakeDelete(std::uint32_t block) {
    kit::Record(mb::kOperatorDelete, 0, &block, 1, false);
}

// ShowMessageBox: records the text (pointer, length, capacity, characters)
// without its allocator byte and makes its buffer shared now and then.
std::uint32_t __fastcall FakeShowMessageBox(std::uintptr_t self, void*, std::uint32_t textAddress, std::uint32_t flag) {
    auto* text = reinterpret_cast<msvc6::String*>(textAddress);
    std::uint32_t args[4] = {reinterpret_cast<std::uint32_t>(text->ptr), text->len, text->res, flag};
    std::uint32_t chars = 0;
    for (std::uint32_t k = 0; text->ptr != nullptr && k < text->len; ++k) {
        chars = chars * 31 + static_cast<std::uint8_t>(text->ptr[k]);
    }
    const std::uint32_t recorded[5] = {args[0], args[1], args[2], args[3], chars};
    const std::uint32_t h = kit::Record(mb::kShowMessageBox, static_cast<std::uint32_t>(self), recorded, 5, false);
    if (text->ptr != nullptr) {
        static constexpr std::uint8_t kCounts[] = {0, 1, 5, 0xff};
        text->ptr[-1] = static_cast<char>(kCounts[h % 4]);
    }
    return h;
}

// GetStateGroup: its result is an uninitialized local of both frames, so
// recorded without the bytes behind it.
std::uint32_t __fastcall FakeGetStateGroup(std::uintptr_t self, void*, std::uint32_t result, std::uint32_t which) {
    const std::uint32_t args[2] = {result, which};
    return kit::Record(mb::kGetStateGroup, static_cast<std::uint32_t>(self), args, 2, false);
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = 0x9e3779b9u ^ call.callee;
    hash = hash * 31 + call.self;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = hash * 31 + call.args[i];
    }
    hash ^= hash >> 13;
    switch (call.callee) {
    case mb::kGetState: return hash % 2 == 0 ? mb::kStateCheckGroup : hash;
    case mb::kTextAddress:
        return hash % 4 == 0 ? 0u : static_cast<std::uint32_t>(kit::Current().base + kSourceText);
    case 0x0061efb9: return 0;  // (FakeNew returns its own block)
    default: return hash;
    }
}

void MessageSetup(test::Rng& rng, std::uint8_t* b) {
    kit::VbPtr(b, kThis + mb::kVbPtr, kDisplacement, 0);
    kit::Link(b, kThis + mb::kSharedData, kShared);
    b[kShared + mb::kSharedOnline] = static_cast<std::uint8_t>(rng.Below(3) == 0 ? 0 : rng.Next32() | 1);
    const std::uint32_t length = rng.Below(3) == 0 ? 0 : rng.Below(40);
    for (std::uint32_t k = 0; k < length; ++k) {
        b[kSourceText + k] = static_cast<std::uint8_t>('a' + rng.Below(26));
    }
    b[kSourceText + length] = 0;
}

int CompareShowLobbyMessage(test::Context& ctx, ShowLobbyMessageFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<mb::kGetLock, 0>()
        .This<mb::kLockConstruct, 1>()
        .This<mb::kLockDestroy, 0>()
        .This<mb::kGetState, 0>()
        .This<mb::kGroupCheck, 0>()
        .This<mb::kGroupDestroy, 0>()
        .This<mb::kPostCommand, 2>()
        .This<mb::kTextAddress, 2>();
    test::PatchJump(mb::kShowMessageBox, reinterpret_cast<const void*>(&FakeShowMessageBox));
    test::PatchJump(mb::kGetStateGroup, reinterpret_cast<const void*>(&FakeGetStateGroup));
    test::PatchJump(0x0061efb9, reinterpret_cast<const void*>(&FakeNew));
    test::PatchJump(mb::kOperatorDelete, reinterpret_cast<const void*>(&FakeDelete));
    auto run = [](ShowLobbyMessageFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            g_arenaUsed = 0;
            return fn(base + kThis, nullptr, r.Next32());
        };
    };
    const bool ok = kit::Compare(ctx, "ShowLobbyMessage", cases, MessageSetup,
                                 run(Original_LobbyDialog_ShowLobbyMessage), run(ours), 0xffffffffu, &Effect);
    test::UnpatchJump(mb::kOperatorDelete);
    test::UnpatchJump(0x0061efb9);
    test::UnpatchJump(mb::kGetStateGroup);
    test::UnpatchJump(mb::kShowMessageBox);
    return ok ? 0 : 1;
}

// Wrong: also changes a byte of the dialog.
std::uint32_t __fastcall WrongShowLobbyMessage(std::uintptr_t self, void* edx, std::uint32_t unused) {
    const std::uint32_t eax = LobbyDialog_ShowLobbyMessage(self, edx, unused);
    Field<std::uint8_t>(self, mb::kVbPtr + 8) ^= 1;
    return eax;
}

}  // namespace

S3RE_TEST(LobbyShowLobbyMessage_MatchOriginal) {
    CompareShowLobbyMessage(ctx, &LobbyDialog_ShowLobbyMessage, 3000);
}

S3RE_TEST(LobbyShowLobbyMessage_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareShowLobbyMessage(probe, &WrongShowLobbyMessage, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

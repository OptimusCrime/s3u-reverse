// The lobby manager's constructor (Menus::priv::CLobbyManager,
// Dirk\LobbyManager.cpp; r19-part2). Thiscall; field map in
// lobby_manager_members.cpp and re/ui_classes.md.
//
//   0x004506c0 CLobbyManager::CLobbyManager  (client) ret 4. EAX = this.
//              - +0x4 = client, +0x8 (suspended) = 0, +0xc (state) = 0;
//              - +0x10 the player name: an empty string (_Tidy(false) 0x402170);
//              - two local strings, each _Tidy(false) and then assigned ""
//                (0x7a7868) through two temporaries (string(const char*)
//                0x407a50, the substring copy 0x4078a0, assign 0x401d60,
//                both temporaries _Tidy(true));
//              - a local Lobby::CGroupEntry (0x5e3aa0);
//              - +0x20 the lobby group: CGroup_full 0x5da8a0 (1, 0, &second,
//                &first, 0, &entry, 0, 0);
//              - the entry's host string (+0x14) and the two locals destroyed
//                inline (erase(0, npos) 0x407b10, _Tidy(true));
//              - default CGroups (0x5da750) +0x13c, +0x258, +0x374, +0x490,
//                +0x5ac; +0x6c8 a WCValSortedVector<CGroup> (base 0x458500
//                (10, 5), vtable 0x65707c), +0x6e4 = 0; CGroup +0x6e8;
//                +0x804 another WCValSortedVector<CGroup>; CGroups +0x824,
//                +0x940, +0xa5c, +0xb7c, +0xc98;
//              - +0xdb4 an empty string (_Tidy(false));
//              - +0xdc4 WCValOrderedVector<CChatMessage> (0x44ce90 (10, 5),
//                vtable 0x657144), +0xde0 = 0; +0xde4 WCValSortedVector<
//                unsigned> (0x44ce10 (10, 5), vtable 0x6571b8), +0xe00 = -1;
//                +0xe04 WCValSkipListDict<unsigned, String> (base 0x458030
//                (3, 8, 0), its key string +0xe80 0x523540, vtable 0x65719c);
//                +0xe90 WCValSkipListDict<unsigned, WCValOrderedVector<
//                String>> (0x457c10 (3, 8)); +0xf28 = -1;
//              - the vtable 0x657194.
//
// Differences from the original (docs/todo/known-differences.md):
// - The allocator bytes of the two member strings (+0x10, +0xdb4) and of
//   the locals are uninitialized bytes of the original's frame ([esp+3],
//   [esp+0xe], [esp+0xf]); ours stores 0. The member strings' allocator
//   byte is never read (MSVC 6's allocator is empty), so this cannot be
//   observed (docs/reimplementation_notes.md, uninitialized stack data).
// - Unwinding: the original's EH map (0x637814, states 0..0x22) destroys
//   the constructed members when a member constructor throws (only an
//   allocation failure could); ours does not mirror that path, as for
//   CLobbyManager::Start.

#include "game/net/lobby_client_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {

namespace {

namespace ctor {
// Fields (re/ui_classes.md).
constexpr std::int32_t kClient = 0x4;
constexpr std::int32_t kSuspended = 0x8;
constexpr std::int32_t kState = 0xc;
constexpr std::int32_t kPlayerName = 0x10;      // std::string
constexpr std::int32_t kLobbyGroup = 0x20;      // CGroup (state 1)
constexpr std::int32_t kGroups[] = {0x13c, 0x258, 0x374, 0x490, 0x5ac};  // default CGroups
constexpr std::int32_t kGroupVector = 0x6c8;    // WCValSortedVector<CGroup>
constexpr std::int32_t kOptionMask = 0x6e4;
constexpr std::int32_t kGameGroup = 0x6e8;      // CGroup (state 5)
constexpr std::int32_t kGameGroupVector = 0x804;  // WCValSortedVector<CGroup>
constexpr std::int32_t kLateGroups[] = {0x824, 0x940, 0xa5c, 0xb7c, 0xc98};
constexpr std::int32_t kText = 0xdb4;           // std::string
constexpr std::int32_t kChatMessages = 0xdc4;   // WCValOrderedVector<CChatMessage>
constexpr std::int32_t kChatCount = 0xde0;
constexpr std::int32_t kEntries = 0xde4;        // WCValSortedVector<unsigned>
constexpr std::int32_t kSelectedIndex = 0xe00;
constexpr std::int32_t kTexts = 0xe04;          // WCValSkipListDict<unsigned, String>
constexpr std::int32_t kTextsKey = 0x7c;        // its key string (relative to kTexts)
constexpr std::int32_t kTextLists = 0xe90;      // WCValSkipListDict<unsigned, WCValOrderedVector<String>>
constexpr std::int32_t kSelectedKey = 0xf28;

constexpr std::uint32_t kNone = 0xffffffffu;    // -1: nothing selected
constexpr std::uint32_t kVectorGrow = 10;       // the vectors' (10, 5)
constexpr std::uint32_t kVectorSecond = 5;
constexpr std::uint32_t kSkipListLevels = 3;    // the skip lists' (3, 8)
constexpr std::uint32_t kSkipListSecond = 8;
constexpr std::uint32_t kLobbyGroupId = 1;      // CGroup_full's first argument
constexpr std::uint32_t kAllChars = 0xffffffffu;  // the substring copy's length -1

// Callees.
S3RE_CODE_CONSTANT std::uint32_t kStringTidy = S3RE_CODE(0x00402170, String_Tidy);        // std::string::_Tidy(bool)
S3RE_CODE_CONSTANT std::uint32_t kStringFromCString = S3RE_CODE(0x00407a50, String_FromText);  // std::string(const char*, const allocator&)
S3RE_CODE_CONSTANT std::uint32_t kStringSubstr = S3RE_CODE(0x004078a0, String_FromSubstr);      // std::string(const string&, pos, n, const allocator&)
S3RE_CODE_CONSTANT std::uint32_t kStringAssign = S3RE_CODE(0x00401d60, String_AssignSubstr);      // std::string::assign(const string&, pos, n)
S3RE_CODE_CONSTANT std::uint32_t kStringErase = S3RE_CODE(0x00407b10, String_Erase);       // std::string::erase(pos, n)
S3RE_CODE_CONSTANT std::uint32_t kEntryConstruct = S3RE_CODE(0x005e3aa0, Lobby_CGroupEntry_Construct);    // Lobby::CGroupEntry::CGroupEntry
S3RE_CODE_CONSTANT std::uint32_t kGroupFull = S3RE_CODE(0x005da8a0, LobbyClient_CGroup_ConstructFull);         // LobbyClient::CGroup::CGroup_full (8 arguments)
S3RE_CODE_CONSTANT std::uint32_t kGroupConstruct = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);    // LobbyClient::CGroup::CGroup()
S3RE_CODE_CONSTANT std::uint32_t kGroupVectorBase = S3RE_CODE(0x00458500, VectorConstructor_458500);   // WCVectorBase<CGroup>(10, 5)
S3RE_CODE_CONSTANT std::uint32_t kChatVectorBase = S3RE_CODE(0x0044ce90, VectorConstructor_44ce90);    // WCVectorBase<CChatMessage>(10, 5)
S3RE_CODE_CONSTANT std::uint32_t kUIntVectorBase = S3RE_CODE(0x0044ce10, VectorConstructor_44ce10);    // WCVectorBase<unsigned>(10, 5)
S3RE_CODE_CONSTANT std::uint32_t kSkipListBase = S3RE_CODE(0x00458030, SkipListConstructor_458030);      // WCSkipListBase<KeyVal<unsigned, String>>(3, 8, 0)
S3RE_CODE_CONSTANT std::uint32_t kStringEmpty = S3RE_CODE(0x00523540, String_EmptyHighByteAllocator);       // std::string::string_empty
S3RE_CODE_CONSTANT std::uint32_t kTextListsConstruct = S3RE_CODE(0x00457c10, SkipDictConstructor_457c10);  // WCValSkipListDict<unsigned, WCValOrderedVector<String>>(3, 8)

constexpr std::size_t kEntryBytes = 0x48;     // Lobby::CGroupEntry (room)
constexpr std::int32_t kEntryHost = 0x14;     // its host string
}  // namespace ctor

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: lobby manager fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

std::uintptr_t Address(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }

// An empty string member or local (_Tidy(false)); the allocator byte is an
// uninitialized frame byte in the original (see the header).
void TidyEmpty(std::uintptr_t string) {
    *reinterpret_cast<std::uint8_t*>(string) = 0;  // raw-ok: std::string's allocator byte
    reinterpret_cast<msvc6::String*>(string)->Tidy(0u);
}

// 0x45071e..0x450793 / 0x4507b2..0x450827: `target` = "" through two
// temporaries (from the C string, then a substring copy).
void AssignEmptyThroughTemporaries(msvc6::String* target, std::uint8_t* firstAllocator,
                                   std::uint8_t* secondAllocator) {
    msvc6::String fromText;
    msvc6::String copy;
    const std::uint32_t built = CallThis(ctor::kStringFromCString, Address(&fromText),
                                         static_cast<std::uint32_t>(texts::kEmpty.address()), Address(firstAllocator));
    const std::uint32_t copied =
        CallThis(ctor::kStringSubstr, Address(&copy), built, 0u, ctor::kAllChars, Address(secondAllocator));
    CallThis(ctor::kStringAssign, Address(target), copied, 0u, g_stringNpos.get());
    copy.Tidy(1u);
    fromText.Tidy(1u);
}

// An inlined destructor of a local string: erase(0, npos), _Tidy(true).
void DestroyString(std::uintptr_t string) {
    reinterpret_cast<msvc6::String*>(string)->Erase(0u, g_stringNpos.get());
    reinterpret_cast<msvc6::String*>(string)->Tidy(1u);
}

// A Watcom vector: its base constructor (10, 5), then its vtable.
void ConstructVector(std::uintptr_t self, std::int32_t offset, std::uint32_t base, std::uint32_t vtable) {
    CallThis(base, self + offset, ctor::kVectorGrow, ctor::kVectorSecond);
    Field<std::uint32_t>(self, offset) = vtable;
}

}  // namespace

// Purpose: Builds the lobby manager (the state of the lobby screens: the
// client, the groups of each lobby state, the chat messages and the
// selection lists), empty.
std::uintptr_t __fastcall CLobbyManager_Construct(std::uintptr_t self, void*, std::uint32_t client) {
    Field<std::uint32_t>(self, ctor::kClient) = client;
    Field<std::uint32_t>(self, ctor::kSuspended) = 0;
    Field<std::uint32_t>(self, ctor::kState) = 0;
    TidyEmpty(self + ctor::kPlayerName);

    // 0x450705..0x450827: two local strings, both "".
    std::uint8_t allocatorE = 0;  // the original's [esp+0xe] and [esp+0xf]: uninitialized frame bytes
    std::uint8_t allocatorF = 0;
    msvc6::String first;
    TidyEmpty(Address(&first));
    AssignEmptyThroughTemporaries(&first, &allocatorF, &allocatorE);
    msvc6::String second;
    TidyEmpty(Address(&second));
    AssignEmptyThroughTemporaries(&second, &allocatorE, &allocatorF);

    // 0x45082c..0x450859: the lobby group from a default entry.
    alignas(4) std::uint8_t entry[ctor::kEntryBytes];
    const std::uint32_t builtEntry = CallThis(ctor::kEntryConstruct, Address(entry));
    reinterpret_cast<lobby::Group*>(self + ctor::kLobbyGroup)
        ->ConstructFull(ctor::kLobbyGroupId, 0u, Address(&second), Address(&first), 0u, builtEntry, 0u, 0u);
    // 0x45085e..0x4508e4: the entry's host string and the locals destroyed.
    DestroyString(Address(entry) + ctor::kEntryHost);
    DestroyString(Address(&second));
    DestroyString(Address(&first));

    // 0x4508e9..0x4509f1: the groups and the two group vectors.
    for (const std::int32_t offset : ctor::kGroups) {
        reinterpret_cast<lobby::Group*>(self + offset)->Construct();
    }
    ConstructVector(self, ctor::kGroupVector, ctor::kGroupVectorBase, vtables::kWCValSortedVector_CGroup);
    Field<std::uint32_t>(self, ctor::kOptionMask) = 0;
    reinterpret_cast<lobby::Group*>(self + ctor::kGameGroup)->Construct();
    ConstructVector(self, ctor::kGameGroupVector, ctor::kGroupVectorBase, vtables::kWCValSortedVector_CGroup);
    for (const std::int32_t offset : ctor::kLateGroups) {
        reinterpret_cast<lobby::Group*>(self + offset)->Construct();
    }

    // 0x4509f6..0x450aa9: the text, the chat messages, the entry lists.
    TidyEmpty(self + ctor::kText);
    ConstructVector(self, ctor::kChatMessages, ctor::kChatVectorBase, vtables::kWCValOrderedVector_CChatMessage);
    Field<std::uint32_t>(self, ctor::kChatCount) = 0;
    ConstructVector(self, ctor::kEntries, ctor::kUIntVectorBase, vtables::kWCValSortedVector_uint);
    Field<std::uint32_t>(self, ctor::kSelectedIndex) = ctor::kNone;
    CallThis(ctor::kSkipListBase, self + ctor::kTexts, ctor::kSkipListLevels, ctor::kSkipListSecond, 0u);
    CallThis(ctor::kStringEmpty, self + ctor::kTexts + ctor::kTextsKey);
    Field<std::uint32_t>(self, ctor::kTexts) = vtables::kWCValSkipListDict_UIntString;
    CallThis(ctor::kTextListsConstruct, self + ctor::kTextLists, ctor::kSkipListLevels, ctor::kSkipListSecond);
    Field<std::uint32_t>(self, ctor::kSelectedKey) = ctor::kNone;
    Field<std::uint32_t>(self, 0) = vtables::kCLobbyManager;
    return self;
}

using ConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t client);

S3RE_HOOK(0x004506c0, CLobbyManager_Construct, ConstructFn, Original_CLobbyManager_Construct,
          CLobbyManager_Construct);

#if S3RE_WITH_TESTS
// ---- tests

namespace {

using kit::kThis;

// The two member strings' allocator bytes (uninitialized frame bytes in the
// original): cleared after both runs.
void ClearAllocatorBytes(std::uintptr_t base) {
    *reinterpret_cast<std::uint8_t*>(base + kThis + ctor::kPlayerName) = 0;  // raw-ok: test buffer
    *reinterpret_cast<std::uint8_t*>(base + kThis + ctor::kText) = 0;        // raw-ok: test buffer
}

void NoSetup(test::Rng&, std::uint8_t*) {}

int CompareConstruct(test::Context& ctx, ConstructFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<ctor::kStringTidy, 1>()
        .ThisOut<ctor::kStringFromCString, 2>()
        .ThisOut<ctor::kStringSubstr, 4>()
        .ThisOut<ctor::kStringAssign, 3>()
        .This<ctor::kStringErase, 2>()
        .This<ctor::kEntryConstruct, 0>()
        .This<ctor::kGroupFull, 8>()
        .This<ctor::kGroupConstruct, 0>()
        .This<ctor::kGroupVectorBase, 2>()
        .This<ctor::kChatVectorBase, 2>()
        .This<ctor::kUIntVectorBase, 2>()
        .This<ctor::kSkipListBase, 3>()
        .This<ctor::kStringEmpty, 0>()
        .This<ctor::kTextListsConstruct, 2>();
    auto run = [](ConstructFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t client = r.Next32();
            const std::uintptr_t result = fn(base + kThis, nullptr, client);
            ClearAllocatorBytes(base);
            return static_cast<std::uint32_t>(result);
        };
    };
    return kit::Compare(ctx, "Construct", cases, NoSetup, run(Original_CLobbyManager_Construct), run(ours)) ? 0
                                                                                                            : 1;
}

// Wrong: leaves the selected key unset.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uint32_t client) {
    const std::uint32_t key = Field<std::uint32_t>(self, ctor::kSelectedKey);
    CLobbyManager_Construct(self, edx, client);
    Field<std::uint32_t>(self, ctor::kSelectedKey) = key;
    return self;
}

}  // namespace

S3RE_TEST(LobbyManagerConstruct_MatchOriginal) {
    CompareConstruct(ctx, &CLobbyManager_Construct, 300);
}

S3RE_TEST(LobbyManagerConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareConstruct(probe, &WrongConstruct, 30) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
